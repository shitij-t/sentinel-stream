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

  void run() {
    std::ifstream file(cfg_.input_file);
    if (!file.is_open()) {
      spdlog::error("Unable to Open File");
      return;
    }
    spdlog::info("Reading File....:");
    RawChunk chunk_read;
    std::string line;
    std::size_t lines_read{0};
    while (std::getline(file, line)) {
      chunk_read.emplace_back(line);
      lines_read++;
      if (lines_read == cfg_.chunk_size) {
        queue_.push(std::move(chunk_read));
        lines_read = 0;
      }
    }
    if (!chunk_read.empty()) {
      queue_.push(std::move(chunk_read));
    }
    spdlog::info("File Read Complete.");
    queue_.close();
  }

public:
  Ingestor(Config &cfg, BoundedQueue<RawChunk> &q) : cfg_(cfg), queue_(q) {};
  void start() {
    thread_ = std::jthread([this] { run(); });
  }
};