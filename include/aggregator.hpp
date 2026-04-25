#pragma once

#include "bounded_queue.hpp"
#include "sharded_map.hpp"
#include "types.hpp"
#include <cstddef>
#include <string>
#include <thread>
#include <unordered_map>

class Aggregator {
  BoundedQueue<CleanChunk> &queue_;
  std::jthread thread_;
  ShardedMap endpoint_counts_;
  ShardedMap status_counts_;
  ShardedMap level_counts_;
  double total_response_ms_{0.0};
  long long total_records_{0};

  void run();

public:
  Aggregator(BoundedQueue<CleanChunk> &q) : queue_(q) {};
  void start() {
    thread_ = std::jthread([this] { run(); });
  }
  std::unordered_map<std::string, long long> get_endpoints_snapshot() const {
    return endpoint_counts_.snapshot();
  }
  std::unordered_map<std::string, long long> get_status_snapshot() const {
    return status_counts_.snapshot();
  }
  std::unordered_map<std::string, long long> get_levels_snapshot() const {
    return level_counts_.snapshot();
  }
  double get_total_response_ms() const { return total_response_ms_; }
  long long get_total_records() const { return total_records_; }
  void wait() {
    if (thread_.joinable())
      thread_.join();
  }
};

inline void Aggregator::run() {
  while (auto chunk_opt = queue_.pop()) {
    auto records_ = *chunk_opt;
    for (auto &record : records_) {
      endpoint_counts_.increment(record.endpoint);
      status_counts_.increment(std::to_string(record.status_code));
      level_counts_.increment(level_to_string(record.level));
      total_records_++;
      total_response_ms_ += record.response_ms;
    }
  }
}