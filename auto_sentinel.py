import argparse
import os
import sys
import subprocess
import json
import urllib.request
import urllib.error


def read_sample_lines(filepath, num_lines=5):
    lines = []
    try:
        with open(filepath, "r") as f:
            for _ in range(num_lines):
                line = f.readline()
                if not line:
                    break
                lines.append(line.strip())
    except Exception as e:
        print(f"Error reading {filepath}: {e}")
        sys.exit(1)
    return lines


def generate_regex_via_openai(api_key, sample_lines):
    url = "https://api.openai.com/v1/chat/completions"

    prompt = f"""
I have a high-performance C++ log parser. I need an ECMAScript-compatible regular expression for C++ std::regex to parse the following log lines:

{chr(10).join(sample_lines)}

The C++ code strictly expects EXACTLY 7 capture groups in this exact order:
Group 1: Timestamp (string)
Group 2: Log Level (string like INFO, WARN)
Group 3: IP Address (string)
Group 4: HTTP Method (string like GET, POST)
Group 5: Endpoint/Route (string like /api/users)
Group 6: Status Code (integer digits only)
Group 7: Response Time in ms (decimal digits only, do NOT capture the 'ms' text inside the group)

Return ONLY the raw regex string. Do not include markdown formatting, backticks, or explanations. Just the regex string.
"""

    data = {
        "model": "gpt-4o-mini",
        "messages": [{"role": "user", "content": prompt}],
        "temperature": 0.0,
    }

    req = urllib.request.Request(
        url,
        data=json.dumps(data).encode("utf-8"),
        headers={
            "Content-Type": "application/json",
            "Authorization": f"Bearer {api_key}",
        },
    )

    print("Calling OpenAI API to detect log pattern...")
    try:
        with urllib.request.urlopen(req) as response:
            result = json.loads(response.read().decode("utf-8"))
            text = (
                result.get("choices", [{}])[0]
                .get("message", {})
                .get("content", "")
                .strip()
            )

            # Clean up potential markdown backticks if the AI disobeys
            if text.startswith("```"):
                text = text.split("\n", 1)[-1]
            if text.endswith("```"):
                text = text.rsplit("\n", 1)[0]

            # Clean up language identifiers like 'regex' at the start of code block
            if text.startswith("regex\n"):
                text = text[6:]

            return text.strip()

    except urllib.error.HTTPError as e:
        print(f"OpenAI API Error: {e.code} - {e.read().decode('utf-8')}")
        sys.exit(1)
    except Exception as e:
        print(f"Failed to call OpenAI API: {e}")
        sys.exit(1)


def validate_regex(executable, input_path, regex_pattern):
    cmd = [
        executable,
        "--input",
        input_path,
        "--pattern",
        regex_pattern,
        "--validate-pattern",
    ]

    try:
        result = subprocess.run(cmd, capture_output=True, text=True, check=True)
    except subprocess.CalledProcessError as e:
        stderr = (e.stderr or "").strip()
        stdout = (e.stdout or "").strip()
        details = stderr or stdout or "unknown validation error"
        print(f"Error: Generated regex failed C++ validation: {details}")
        sys.exit(1)

    output = (result.stderr or result.stdout or "").strip()
    if output:
        print(output)


def main():
    parser = argparse.ArgumentParser(
        description="Auto-detect log format and run Sentinel-Stream"
    )
    parser.add_argument("--input", required=True, help="Input log file")
    parser.add_argument(
        "--api-key", help="OpenAI API Key (or set OPENAI_API_KEY env var)"
    )
    parser.add_argument(
        "--executable",
        default="./build/sentinel_stream",
        help="Path to sentinel_stream binary",
    )
    parser.add_argument("--json", help="Output JSON report path")
    parser.add_argument("--csv", help="Output CSV metrics path")
    parser.add_argument("--chunk", type=int, help="Chunk size")
    parser.add_argument("--cleaners", type=int, help="Number of cleaners")

    args = parser.parse_args()

    api_key = args.api_key or os.environ.get("OPENAI_API_KEY")
    if not api_key:
        print(
            "Error: Please provide an OpenAI API Key via --api-key or OPENAI_API_KEY environment variable."
        )
        print("You can get a key from https://platform.openai.com/")
        sys.exit(1)

    if not os.path.exists(args.input):
        print(f"Error: Input file '{args.input}' not found.")
        sys.exit(1)

    # Validate executable
    if not os.path.exists(args.executable):
        print(
            f"Error: Executable '{args.executable}' not found. Did you compile the C++ code?"
        )
        sys.exit(1)

    sample_lines = read_sample_lines(args.input)
    if not sample_lines:
        print("Error: Input file is empty.")
        sys.exit(1)

    regex_pattern = generate_regex_via_openai(api_key, sample_lines)
    print(f"\n[AI Detected Pattern]: {regex_pattern}")

    # Validate regex
    print("\n[Validating Pattern]:")
    validate_regex(args.executable, args.input, regex_pattern)
    print("  Pattern is valid for C++ std::regex ✓")

    # Construct the command for C++ executable
    cmd = [args.executable, "--input", args.input, "--pattern", regex_pattern]
    if args.json:
        cmd.extend(["--json", args.json])
    if args.csv:
        cmd.extend(["--csv", args.csv])
    if args.chunk:
        cmd.extend(["--chunk", str(args.chunk)])
    if args.cleaners:
        cmd.extend(["--cleaners", str(args.cleaners)])

    print(f"\nExecuting: {' '.join(cmd)}\n{'-' * 40}")

    try:
        subprocess.run(cmd, check=True)
        print("\n✓ Processing complete!")
    except subprocess.CalledProcessError as e:
        print(f"\nError: Sentinel-Stream failed with exit code {e.returncode}")
        sys.exit(e.returncode)


if __name__ == "__main__":
    main()
