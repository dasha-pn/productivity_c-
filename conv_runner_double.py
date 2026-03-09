#!/usr/bin/env python3
"""
Runner script for additional_task_3 (double conversion).
Benchmarks string-to-number conversion methods.

Usage:
    python3 conv_runner_double.py <datafile> <runs> <output_csv>

Arguments:
    datafile   - Path to input data file
    runs       - Number of runs per method
    output_csv - Output CSV file for Wilcoxon p-value table

Note: No cache flushing here because this benchmark measures CPU-bound
      conversion (file is read before timing starts in the C++ program).

(Adapted for double task: skips method 4 if from_chars(double) is unavailable.)
"""

import subprocess
import sys
import os
import csv
from pathlib import Path
from statistics import mean, stdev
from scipy import stats
import matplotlib.pyplot as plt
import numpy as np


# Build directory and executable name
BUILD_DIR = "cmake-build-release"
EXECUTABLE = "additional_task_3"

# Explicit list of methods to benchmark (skip 4 = from_chars(double))
METHODS = [1, 2, 3, 5]

METHOD_NAMES = {
    1: "stringstream",
    2: "strtod",
    3: "stod",
    4: "from_chars",
    5: "sscanf",
}


def run_program(executable: Path, datafile: str, method: int):
    """
    Run the program once and return (time_ms, control_sum).
    Returns (None, None) on error.
    """
    try:
        result = subprocess.run(
            [str(executable), datafile, str(method)],
            capture_output=True,
            text=True,
            check=True,
            timeout=600,
        )

        lines = result.stdout.strip().split("\n")
        if len(lines) >= 2:
            time_ms = int(lines[0])
            control = int(lines[1])
            return time_ms, control

        print("Error: Unexpected output format", file=sys.stderr)
        return None, None

    except subprocess.CalledProcessError as e:
        # Some programs may print errors to stdout; show both for debugging.
        if e.stdout:
            print(e.stdout, file=sys.stderr)
        if e.stderr:
            print(e.stderr, file=sys.stderr)
        print(f"Error running method {method}: exit code {e.returncode}", file=sys.stderr)
        return None, None
    except subprocess.TimeoutExpired:
        print(f"Error: Timeout running method {method}", file=sys.stderr)
        return None, None
    except Exception as e:
        print(f"Error: {e}", file=sys.stderr)
        return None, None


def benchmark_method(executable: Path, datafile: str, method: int, runs: int):
    """
    Run benchmark for a single method multiple times.
    Returns (list of times, control sum) or (None, None) on error.
    """
    times = []
    control = None

    for _ in range(runs):
        time_ms, current_control = run_program(executable, datafile, method)

        if time_ms is None:
            return None, None

        if control is None:
            control = current_control
        elif control != current_control:
            print(f"Error: Control sum mismatch for method {method}", file=sys.stderr)
            return None, None

        times.append(time_ms)

    return times, control


def wilcoxon_test(data1, data2):
    """
    Perform Wilcoxon signed-rank test. Returns p-value or None on error.
    """
    if len(data1) < 2 or len(data2) < 2:
        return None
    try:
        _, p_value = stats.wilcoxon(data1, data2)
        return p_value
    except Exception as e:
        print(f"Wilcoxon test error: {e}", file=sys.stderr)
        return None


def save_wilcoxon_table(results: dict, output_file: str):
    """
    Save Wilcoxon p-value comparison table to CSV.
    Table format: rows and columns are method names, cells are p-values.
    """
    methods = sorted(results.keys())

    output_path = Path(output_file)
    output_path.parent.mkdir(parents=True, exist_ok=True)

    with open(output_file, "w", newline="") as f:
        writer = csv.writer(f)

        header = [""] + [METHOD_NAMES.get(m, f"method{m}") for m in methods]
        writer.writerow(header)

        for m1 in methods:
            row = [METHOD_NAMES.get(m1, f"method{m1}")]
            for m2 in methods:
                if m1 == m2:
                    row.append("")
                else:
                    a, b = (m1, m2) if m1 < m2 else (m2, m1)
                    p_value = wilcoxon_test(results[a], results[b])
                    row.append(f"{p_value:.6g}" if p_value is not None else "")
            writer.writerow(row)


def generate_plot(results: dict, statistics: dict, output_file: str):
    """
    Bar plot: average time with std whiskers + minimal time (as separate bars).
    Axis starts from zero.
    """
    methods = sorted(results.keys())
    labels = [METHOD_NAMES.get(m, f"method{m}") for m in methods]

    min_times = [statistics[m]["min"] for m in methods]
    avg_times = [statistics[m]["avg"] for m in methods]
    std_times = [statistics[m]["std"] for m in methods]

    x = np.arange(len(methods))
    width = 0.35

    fig, ax = plt.subplots(figsize=(10, 6))

    ax.bar(
        x - width / 2,
        avg_times,
        width,
        label="Average time",
        yerr=std_times,
        capsize=5,
    )
    ax.bar(
        x + width / 2,
        min_times,
        width,
        label="Minimal time",
    )

    ax.set_ylabel("Time, ms")
    ax.set_xlabel("Method")
    ax.set_title("Conversion Methods Performance Comparison (double)")
    ax.set_xticks(x)
    ax.set_xticklabels(labels)
    ax.legend()
    ax.set_ylim(bottom=0)
    ax.grid(True, alpha=0.3, axis="y")

    plt.tight_layout()

    output_path = Path(output_file)
    output_path.parent.mkdir(parents=True, exist_ok=True)

    plt.savefig(output_file, dpi=150)
    plt.close()


def main():
    if len(sys.argv) != 4:
        print("Usage: python3 conv_runner_double.py <datafile> <runs> <output_csv>", file=sys.stderr)
        return 1

    datafile = sys.argv[1]
    try:
        runs = int(sys.argv[2])
    except ValueError:
        print("Error: runs must be an integer", file=sys.stderr)
        return 1

    output_csv = sys.argv[3]

    if not os.path.exists(datafile):
        print(f"Error: Data file '{datafile}' not found", file=sys.stderr)
        return 3

    base_dir = Path(__file__).parent
    executable = base_dir / BUILD_DIR / EXECUTABLE

    if not executable.exists():
        print(f"Error: Executable '{executable}' not found", file=sys.stderr)
        return 1

    all_results = {}
    all_statistics = {}
    control_sum = None

    for method in METHODS:
        times, control = benchmark_method(executable, datafile, method, runs)

        if times is None:
            print(f"Error: Benchmarking failed for method {method}", file=sys.stderr)
            return 1

        if control_sum is None:
            control_sum = control
        elif control_sum != control:
            print("Error: Control sum mismatch between methods", file=sys.stderr)
            return 1

        all_results[method] = times

        min_time = min(times)
        avg_time = mean(times)
        std_time = stdev(times) if len(times) > 1 else 0.0

        all_statistics[method] = {"min": min_time, "avg": avg_time, "std": std_time}

        # Console output exactly as required:
        print(int(min_time))
        print(int(round(avg_time)))
        print(int(round(std_time)))
        if method != METHODS[-1]:
            print()

    save_wilcoxon_table(all_results, output_csv)

    output_path = Path(output_csv)
    plot_file = output_path.parent / (output_path.stem + "_plot.png")
    generate_plot(all_results, all_statistics, str(plot_file))

    return 0


if __name__ == "__main__":
    sys.exit(main())
