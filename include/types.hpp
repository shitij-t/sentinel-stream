#pragma once

#include <string>
#include <vector>

enum class LogLevel {
  INFO,
  WARN,
  ERROR,
  DEBUG,
};

enum class Method { GET, POST, PUT, PATCH, DELETE };

struct LogRecord {
  LogLevel level;
  Method method;
  int status_code;
  double response_ms;
  std::string ip;
  std::string endpoint;
};

using RawChunk = std::vector<std::string>;

using CleanChunk = std::vector<LogRecord>;

struct Config {};