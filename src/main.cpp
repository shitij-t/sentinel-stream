#include "bounded_queue.hpp"
#include "spdlog/spdlog.h"

#include "aggregator.hpp"
#include "cleaner.hpp"
#include "ingestor.hpp"
#include "reporter.hpp"
#include "types.hpp"

int main() {
  spdlog::info("Sentinel-Stream starting");
  Config cfg;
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