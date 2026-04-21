#pragma once

#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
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
  std::string input_file;
  std::string output_json;
  std::string output_csv;
  size_t chunk_size;
  size_t num_cleaners;
  size_t queue_cap;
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