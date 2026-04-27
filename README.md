# Sentinel-Stream

Sentinel-Stream is a multi-threaded C++20 log processing pipeline for large structured log files. It reads logs in bounded chunks, parses them concurrently, aggregates metrics, and writes JSON and CSV reports.

The repo also includes a Python helper, `auto_sentinel.py`, which can ask the OpenAI API for a matching `std::regex` pattern, validate that pattern through the C++ binary, and then run the full pipeline.

## Architecture

The pipeline has 4 stages:

1. `Ingestor`
   Reads the input file in chunks and pushes `RawChunk` batches into a bounded queue.
2. `Cleaner`
   Uses a pool of worker threads to parse log lines into `LogRecord` values and count junk lines.
3. `Aggregator`
   Consumes cleaned records and aggregates endpoint, status-code, log-level, and response-time metrics.
4. `Reporter`
   Writes the final JSON and CSV outputs after the pipeline drains.

## Log Format

The default parser expects log lines like:

```text
2024-06-15T12:34:56.789Z  INFO  192.168.1.42  GET  /api/users  200  145.3ms
```

Default capture groups:

1. Timestamp
2. Log level
3. IP address
4. HTTP method
5. Endpoint
6. Status code
7. Response time in milliseconds

Default regex:

```text
^(\S+)\s+(\w+)\s+(\S+)\s+(\w+)\s+(\S+)\s+(\d+)\s+([\d.]+)ms$
```

## Dependencies

Build dependencies are fetched automatically by CMake:

- [nlohmann/json](https://github.com/nlohmann/json)
- [spdlog](https://github.com/gabime/spdlog)

The helper script uses Python 3 and the standard library only.

## Build

Requirements:

- CMake 3.14+
- A C++20 compiler
- Python 3 if you want to use `auto_sentinel.py`

Build commands:

```bash
cmake -S . -B build
cmake --build build
```

## Running The C++ Binary

Basic usage:

```bash
./build/sentinel_stream --input big_logs.log --json big_report.json --csv big_metrics.csv --chunk 5000 --cleaners 8
```

Supported flags:

| Flag | Default | Description |
|------|---------|-------------|
| `--input` | `sample_logs.log` | Input log file |
| `--json` | `report.json` | Output JSON report path |
| `--csv` | `metrics.csv` | Output CSV report path |
| `--chunk` | `1000` | Number of lines per ingested chunk |
| `--cleaners` | `hardware_concurrency - 1` | Number of cleaner threads |
| `--pattern` | built-in default regex | Custom regex used by the cleaners |
| `--validate-pattern` | off | Validate the supplied regex against the first sample lines and exit |

Notes:

- `--chunk` must be greater than `0`.
- `--cleaners` must be greater than `0`.
- `--validate-pattern` compiles the regex with C++ `std::regex` and checks it against the first few lines of the input file.

Example validation-only run:

```bash
./build/sentinel_stream --input big_logs.log --pattern '^(\S+)\s+(\w+)\s+(\S+)\s+(\w+)\s+(\S+)\s+(\d+)\s+([\d.]+)ms$' --validate-pattern
```

## Running The Python Helper

The helper is useful when the log format is unknown and you want the regex generated automatically.

Example:

```bash
python3 auto_sentinel.py --input big_logs.log --executable ./build/sentinel_stream --json big_report.json --csv big_metrics.csv --chunk 5000 --cleaners 8 --api-key "$OPENAI_API_KEY"
```

What it does:

1. Reads a few sample lines from the input file
2. Sends them to the OpenAI API
3. Requests an ECMAScript-compatible regex for C++ `std::regex`
4. Validates that regex by calling `./build/sentinel_stream --validate-pattern`
5. Runs the full processing pipeline if validation succeeds

Helper flags:

| Flag | Required | Description |
|------|----------|-------------|
| `--input` | yes | Input log file |
| `--api-key` | no | OpenAI API key, or use `OPENAI_API_KEY` |
| `--executable` | no | Path to the compiled binary, default `./build/sentinel_stream` |
| `--json` | no | Output JSON report path |
| `--csv` | no | Output CSV report path |
| `--chunk` | no | Chunk size passed through to the C++ binary |
| `--cleaners` | no | Cleaner count passed through to the C++ binary |

Notes:

- The helper requires OpenAI API billing/quota; ChatGPT subscription access does not automatically enable API usage.
- The helper validates patterns using the C++ binary, not Python's regex engine.

## Outputs

After a successful run, Sentinel-Stream writes:

- `report.json`: summary metrics and grouped counts
- `metrics.csv`: endpoint hit counts

The JSON report includes:

- `total_records`
- `junk_records`
- `average_response_ms`
- `endpoints`
- `status_codes`
- `log_levels`

## Generating A Large Test File

You can generate a synthetic dataset with:

```bash
python3 generate_logs.py
```

By default, this creates `big_logs.log` with 1,000,000 lines.

## Suggested Test Commands

Run directly with the binary:

```bash
./build/sentinel_stream --input big_logs.log --json big_report.json --csv big_metrics.csv --chunk 5000 --cleaners 8
```

Run through the helper:

```bash
python3 auto_sentinel.py --input big_logs.log --executable ./build/sentinel_stream --json big_report.json --csv big_metrics.csv --chunk 5000 --cleaners 8 --api-key "$OPENAI_API_KEY"
```
