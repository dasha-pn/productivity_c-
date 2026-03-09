import argparse
import os
import random


def generate_file(path, n_lines, max_value, chunk_lines):
    rnd = random.Random()

    with open(path, "w", encoding="utf-8", buffering=1024 * 1024) as f:
        remaining = n_lines
        while remaining > 0:
            k = min(chunk_lines, remaining)
            chunk = "".join(f"{rnd.randint(0, max_value)}\n" for _ in range(k))
            f.write(chunk)
            remaining -= k


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("output")
    parser.add_argument("--lines", type=int, default=50_000_000)
    parser.add_argument("--max", dest="max_value", type=int, default=100_000_000)
    parser.add_argument("--chunk", type=int, default=200_000)
    args = parser.parse_args()

    generate_file(args.output, args.lines, args.max_value, args.chunk)


if __name__ == "__main__":
    main()
