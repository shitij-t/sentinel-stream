#pragma once

#include "bounded_queue.hpp"
#include "spdlog/spdlog.h"
#include "types.hpp"
#include <atomic>
#include <cstddef>
#include <optional>
#include <regex>
#include <string>
#include <thread>
#include <vector>

class Cleaner {
  Config &cfg_;
  BoundedQueue<RawChunk> &raw_queue_;
  BoundedQueue<CleanChunk> &clean_queue_;
  std::vector<std::jthread> threads_;
  std::atomic<long long> junk_count_{0};
  std::atomic<int> countdown_;
  std::regex pattern_;

  void run();
  std::optional<LogRecord> parse_line(const std::string &line) const;

public:
  Cleaner(Config &cfg, BoundedQueue<RawChunk> &q, BoundedQueue<CleanChunk> &cq)
      : cfg_(cfg), raw_queue_(q), clean_queue_(cq),
        countdown_(cfg_.num_cleaners), pattern_(cfg_.custom_pattern) {};
  void start() {
    spdlog::info("Starting Cleaners...");
    for (std::size_t i = 0; i < cfg_.num_cleaners; i++) {
      threads_.emplace_back(std::jthread([this] { run(); }));
    }
  }
  long long junk_count() const { return junk_count_.load(); }
  void wait() {
    for (auto &t : threads_) {
      if (t.joinable())
        t.join();
    }
  }
};

inline std::optional<LogRecord>
Cleaner::parse_line(const std::string &line) const {

  std::smatch matches;
  LogRecord record;
  if (std::regex_match(line, matches, pattern_)) {
    auto method = parse_method(matches[4].str());
    if (method) {
      record.method = *method;
    } else {
      return std::nullopt;
    }
    record.timestamp = matches[1].str();
    record.level = parse_level(matches[2].str());
    record.ip = matches[3].str();
    record.endpoint = matches[5].str();
    try {
      record.status_code = std::stoi(matches[6].str());
      record.response_ms = std::stod(matches[7].str());
    } catch (const std::exception &e) {
      return std::nullopt;
    }

  } else {
    return std::nullopt;
  }
  return record;
}

inline void Cleaner::run() {
  spdlog::debug("Cleaner Thread Started");
  while (auto chunk_opt = raw_queue_.pop()) {
    auto &raw_chunk = *chunk_opt;
    CleanChunk clean_chunk;

    for (const auto &line : raw_chunk) {
      auto cleaned_record = parse_line(line);
      if (cleaned_record) {
        clean_chunk.emplace_back(*cleaned_record);
      } else {
        spdlog::debug("Junk Line Skipped: {}", line);
        junk_count_.fetch_add(1, std::memory_order_relaxed);
      }
    }
    if (!clean_chunk.empty())
      clean_queue_.push(std::move(clean_chunk));
  }
  if (--countdown_ == 0) {
    spdlog::info("All cleaners done. Junk lines: {}", junk_count_.load());
    clean_queue_.close();
  }
}