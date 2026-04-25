# Sentinel-Stream

Sentinel-Stream is a high-performance, multi-stage, multi-threaded log processing pipeline built from scratch in C++20. It demonstrates advanced concurrency patterns, efficient memory management, and modern C++ system programming techniques.

## Architecture

The project is structured as a 4-stage pipeline connected by thread-safe bounded queues:

1. **Ingestor (I/O Bound - 1 Thread)**
   Reads raw log files in chunks and pushes them to a thread-safe `BoundedQueue<RawChunk>`.
2. **Cleaners (CPU Bound - N Threads)**
   A pool of worker threads that pop raw chunks, parse and validate lines using regular expressions, and push valid `LogRecord` objects to a `BoundedQueue<CleanChunk>`. Malformed lines are gracefully dropped and tallied.
3. **Aggregator (State Management - 1 Thread)**
   Pops clean chunks and continuously aggregates statistics (counts by endpoint, status codes, log levels, and total response times) into a highly concurrent `ShardedMap`.
4. **Reporter (Main Thread)**
   Runs after the pipeline drains. Extracts the final statistics and generates formatted JSON and CSV reports.

## Key Technical Implementations

- **C++20 `std::jthread`**: Utilizes modern C++ auto-joining threads for safe concurrent execution and simplified lifecycle management.
- **Thread-Safe Bounded Queues**: Custom-built `BoundedQueue` using `std::mutex` and `std::condition_variable` to safely pass data between pipeline stages and prevent memory explosion on large files.
- **Sharded Map (Lock Striping)**: A custom `ShardedMap` implementation that splits a single `std::unordered_map` into 16 independent shards, each with its own mutex. This dramatically reduces thread contention when the Aggregator updates statistics.
- **Atomic Operations**: Utilizes `std::atomic` with `std::memory_order_relaxed` for high-throughput, lock-free statistical counting (e.g., junk lines).
- **CMake `FetchContent`**: Seamlessly integrates third-party dependencies (`nlohmann/json` and `spdlog`) without external package managers.

## Log Format

The pipeline expects log lines in the following format:
```text
[TIMESTAMP] [LEVEL] [IP] [METHOD] [ENDPOINT] [STATUS] [RESPONSE_MS]
```

*Example:*
```text
2024-06-15T12:34:56.789Z  INFO  192.168.1.42  GET  /api/users  200  145.3ms
```

## Dependencies

All dependencies are automatically managed and downloaded by CMake at configure time:
- [nlohmann/json](https://github.com/nlohmann/json) - JSON generation
- [spdlog](https://github.com/gabime/spdlog) - Fast, thread-safe console logging

## Building & Running

### Requirements
- CMake 3.14 or higher
- A C++20 compatible compiler (GCC 10+, Clang 10+, Apple Clang 13+)

### Build Steps

```bash
# Clone the repository
git clone https://github.com/shitij-t/sentinel_stream.git
cd sentinel_stream

# Generate build files and compile
mkdir build && cd build
cmake ..
make -j

# Create a sample log file (if you haven't already)
# ...

# Run the pipeline
./sentinel_stream
```

*(Note: The executable expects a `sample_logs.log` file in the directory it is run from. You can modify the `Config` struct in `include/types.hpp` to change the default file paths).*

## Outputs

Upon successful execution, the pipeline generates two files in the execution directory:
- **`report.json`**: A comprehensive JSON report containing total records, average response times, and aggregated counts (status codes, log levels, endpoints).
- **`metrics.csv`**: A CSV file containing a detailed breakdown of total hits per endpoint.
