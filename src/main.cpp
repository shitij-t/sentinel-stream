#include "bounded_queue.hpp"
#include "spdlog/spdlog.h"

#include "aggregator.hpp"
#include "cleaner.hpp"
#include "ingestor.hpp"
#include "reporter.hpp"
#include "types.hpp"

#include <fstream>
#include <optional>
#include <regex>
#include <string>

namespace {

std::optional<std::size_t> parse_nonzero_size(const char *value,
                                              const char *flag_name) {
  try {
    auto parsed = std::stoull(value);
    if (parsed == 0) {
      spdlog::error("{} must be greater than 0", flag_name);
      return std::nullopt;
    }
    return parsed;
  } catch (const std::exception &) {
    spdlog::error("Invalid value for {}: {}", flag_name, value);
    return std::nullopt;
  }
}

int validate_pattern(const Config &cfg) {
  try {
    std::regex pattern(cfg.custom_pattern);
    std::ifstream file(cfg.input_file);
    if (!file.is_open()) {
      spdlog::error("Unable to open input file: {}", cfg.input_file);
      return 1;
    }

    std::string line;
    std::size_t inspected = 0;
    std::size_t matched = 0;
    while (inspected < 5 && std::getline(file, line)) {
      ++inspected;
      if (std::regex_match(line, pattern)) {
        ++matched;
      }
    }

    if (inspected == 0) {
      spdlog::error("Input file is empty: {}", cfg.input_file);
      return 1;
    }
    if (matched == 0) {
      spdlog::error("Pattern did not match any of the first {} sample lines",
                    inspected);
      return 1;
    }

    spdlog::info("Pattern matched {}/{} sample lines", matched, inspected);
    return 0;
  } catch (const std::regex_error &e) {
    spdlog::error("Pattern is not a valid std::regex (ECMAScript): {}",
                  e.what());
    return 1;
  }
}

} // namespace

int main(int argc, char *argv[]) {
  spdlog::info("Sentinel-Stream starting");
  Config cfg;
  bool validate_only = false;
  for (int i = 1; i < argc; ++i) {
    std::string arg = argv[i];
    if (arg == "--input" && i + 1 < argc) {
      cfg.input_file = argv[++i];
    } else if (arg == "--json" && i + 1 < argc) {
      cfg.output_json = argv[++i];
    } else if (arg == "--csv" && i + 1 < argc) {
      cfg.output_csv = argv[++i];
    } else if (arg == "--chunk" && i + 1 < argc) {
      auto parsed = parse_nonzero_size(argv[++i], "--chunk");
      if (!parsed) {
        return 1;
      }
      cfg.chunk_size = *parsed;
    } else if (arg == "--cleaners" && i + 1 < argc) {
      auto parsed = parse_nonzero_size(argv[++i], "--cleaners");
      if (!parsed) {
        return 1;
      }
      cfg.num_cleaners = *parsed;
      cfg.queue_cap = 2 * cfg.num_cleaners;
    } else if (arg == "--pattern" && i + 1 < argc) {
      cfg.custom_pattern = argv[++i];
    } else if (arg == "--validate-pattern") {
      validate_only = true;
    } else {
      spdlog::warn("Unknown or incomplete argument: {}", arg);
    }
  }

  if (validate_only) {
    return validate_pattern(cfg);
  }

  BoundedQueue<RawChunk> input_queue(cfg.queue_cap);
  BoundedQueue<CleanChunk> output_queue(cfg.queue_cap);
  Ingestor ingestor(cfg, input_queue);
  Cleaner cleaner(cfg, input_queue, output_queue);
  Aggregator aggregator(output_queue);

  ingestor.start();
  cleaner.start();
  aggregator.start();

  ingestor.wait();
  cleaner.wait();
  aggregator.wait();

  reporter::generate_report(cfg, aggregator, cleaner.junk_count());

  return 0;
}
