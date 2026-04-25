#pragma once

#include "aggregator.hpp"
#include "json.hpp"
#include "spdlog/spdlog.h"
#include "types.hpp"
#include <fstream>

namespace reporter {

inline void generate_report(const Config &cfg, const Aggregator &agg,
                            long long junk_count) {
  spdlog::info("Generating final reports...");
  using json = nlohmann::json;
  double average_response_time{0.0};
  if (agg.get_total_records() <= 0) {
    spdlog::error("Total Records is 0");
  } else {
    average_response_time =
        agg.get_total_response_ms() / agg.get_total_records();
  }
  json j;
  j["total_records"] = agg.get_total_records();
  j["junk_records"] = junk_count;
  j["average_response_ms"] = average_response_time;
  j["endpoints"] = agg.get_endpoints_snapshot();
  j["status_codes"] = agg.get_status_snapshot();
  j["log_levels"] = agg.get_levels_snapshot();

  std::ofstream json_file(cfg.output_json);
  if (json_file.is_open()) {
    json_file << j.dump(4);
  } else {
    spdlog::error("Could not open json output file: {}", cfg.output_json);
  }

  std::ofstream csv_file(cfg.output_csv);
  if (csv_file.is_open()) {
    csv_file << "Endpoint, Count\n";
    for (const auto &[endpoint, count] : agg.get_endpoints_snapshot()) {
      csv_file << endpoint << ", " << count << "\n";
    }
  } else {
    spdlog::error("Could not open CSV output file: {}", cfg.output_csv);
  }

  spdlog::info("Reports generated successfully.");
}

} // namespace reporter
