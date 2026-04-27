#include "bounded_queue.hpp"
#include "spdlog/spdlog.h"

#include "aggregator.hpp"
#include "cleaner.hpp"
#include "ingestor.hpp"
#include "reporter.hpp"
#include "types.hpp"

int main(int argc, char *argv[]) {
  spdlog::info("Sentinel-Stream starting");
  Config cfg;
  for (int i = 1; i < argc; ++i) {
    std::string arg = argv[i];
    if (arg == "--input" && i + 1 < argc) {
      cfg.input_file = argv[++i];
    } else if (arg == "--json" && i + 1 < argc) {
      cfg.output_json = argv[++i];
    } else if (arg == "--csv" && i + 1 < argc) {
      cfg.output_csv = argv[++i];
    } else if (arg == "--chunk" && i + 1 < argc) {
      cfg.chunk_size = std::stoull(argv[++i]);
    } else if (arg == "--cleaners" && i + 1 < argc) {
      cfg.num_cleaners = std::stoull(argv[++i]);
    } else if (arg == "--pattern" && i + 1 < argc) {
      cfg.custom_pattern = argv[++i];
    } else {
      spdlog::warn("Unknown or incomplete argument: {}", arg);
    }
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