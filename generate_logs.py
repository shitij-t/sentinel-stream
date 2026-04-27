import random
import datetime


def generate_logs(num_lines, filename):
    endpoints = [
        "/api/users",
        "/api/products",
        "/api/orders",
        "/api/checkout",
        "/api/login",
        "/api/search",
    ]
    methods = ["GET", "POST", "PUT", "DELETE", "PATCH"]
    levels = ["INFO", "WARN", "ERROR", "DEBUG"]
    statuses = [200, 201, 400, 401, 403, 404, 500, 502, 503]

    print(f"Generating {num_lines:,} log lines into '{filename}'...")

    with open(filename, "w") as f:
        for i in range(num_lines):
            if random.random() < 0.01:
                f.write("THIS IS A JUNK LINE THAT SHOULD BE SKIPPED\n")
                continue

            timestamp = datetime.datetime.now().isoformat() + "Z"
            level = random.choice(levels)
            ip = f"{random.randint(10, 192)}.{random.randint(0, 255)}.{random.randint(0, 255)}.{random.randint(1, 254)}"
            method = random.choice(methods)
            endpoint = random.choice(endpoints)

            status = random.choices(statuses, weights=[70, 5, 5, 5, 2, 5, 5, 2, 1])[0]
            response_ms = round(random.uniform(5.0, 800.0), 1)

            f.write(
                f"{timestamp}  {level}  {ip}  {method}  {endpoint}  {status}  {response_ms}ms\n"
            )

            if (i + 1) % 100000 == 0:
                print(f"Generated {i + 1:,} lines...")

    print("Done!")


if __name__ == "__main__":
    # will generate 1 million lines (around 90MB)
    generate_logs(1_000_000, "big_logs.log")
