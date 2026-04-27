#pragma once

#include "bounded_queue.hpp"
#include "spdlog/spdlog.h"
#include "types.hpp"
#include <cstddef>
#include <fstream>
#include <string>
#include <thread>

class Ingestor {
  Config &cfg_;
  BoundedQueue<RawChunk> &queue_;
  std::jthread thread_;
  void read_and_push(auto &file);
  void run();

public:
  Ingestor(Config &cfg, BoundedQueue<RawChunk> &q) : cfg_(cfg), queue_(q) {};
  void start() {
    thread_ = std::jthread([this] { run(); });
  }
  void wait() {
    if (thread_.joinable())
      thread_.join();
  }
};

inline void Ingestor::read_and_push(auto &file) {
  RawChunk chunk_read;
  chunk_read.reserve(cfg_.chunk_size);
  std::string line;
  std::size_t lines_read{0};
  while (std::getline(file, line)) {
    chunk_read.emplace_back(line);
    lines_read++;
    if (lines_read == cfg_.chunk_size) {
      queue_.push(std::move(chunk_read));
      chunk_read = RawChunk{};
      chunk_read.reserve(cfg_.chunk_size);
      lines_read = 0;
    }
  }
  if (!chunk_read.empty()) {
    queue_.push(std::move(chunk_read));
  }
}

inline void Ingestor::run() {
  std::ifstream file(cfg_.input_file);
  if (!file.is_open()) {
    spdlog::error("Unable to Open File");
    queue_.close();
    return;
  }
  spdlog::info("Reading File....:");
  read_and_push(file);
  spdlog::info("File Read Complete.");
  file.close();
  queue_.close();
}
