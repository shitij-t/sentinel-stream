#pragma once

#include <algorithm>
#include <optional>
#include <string>
#include <string_view>
#include <thread>
#include <vector>

enum class LogLevel { Info, Warn, Error, Debug, Unknown };

enum class Method { Get, Post, Put, Patch, Delete };

struct LogRecord {
  LogLevel level;
  Method method;
  int status_code;
  double response_ms;
  std::string ip;
  std::string endpoint;
  std::string timestamp;
};

using RawChunk = std::vector<std::string>;

using CleanChunk = std::vector<LogRecord>;

struct Config {
  std::string input_file = "sample_logs.log";
  std::string output_json = "report.json";
  std::string output_csv = "metrics.csv";
  std::size_t chunk_size = 1000;
  std::size_t num_cleaners =
      std::max(1u, std::thread::hardware_concurrency() - 1);
  std::size_t queue_cap =
      2 * std::max(1u, std::thread::hardware_concurrency() - 1);
  std::string custom_pattern =
      R"(^(\S+)\s+(\w+)\s+(\S+)\s+(\w+)\s+(\S+)\s+(\d+)\s+([\d.]+)ms$)";
};

inline std::optional<Method> parse_method(std::string_view s) {
  if (s == "GET")
    return Method::Get;
  if (s == "POST")
    return Method::Post;
  if (s == "PUT")
    return Method::Put;
  if (s == "PATCH")
    return Method::Patch;
  if (s == "DELETE")
    return Method::Delete;
  return std::nullopt;
}

inline LogLevel parse_level(std::string_view s) {
  if (s == "INFO")
    return LogLevel::Info;
  if (s == "WARN")
    return LogLevel::Warn;
  if (s == "ERROR")
    return LogLevel::Error;
  if (s == "DEBUG")
    return LogLevel::Debug;
  return LogLevel::Unknown;
}

inline std::string level_to_string(LogLevel s) {
  if (s == LogLevel::Info)
    return "Info";
  if (s == LogLevel::Warn)
    return "Warn";
  if (s == LogLevel::Error)
    return "Error";
  if (s == LogLevel::Debug)
    return "Debug";
  return "Unknown";
}