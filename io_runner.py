#!/usr/bin/env python3
"""
Runner script for cxx_perf_io program.
Benchmarks I/O methods with optional disk cache flushing.

Usage:
    python3 io_runner.py <datafile> <runs> <flush_cache> <output_csv>

Arguments:
    datafile    - Path to input data file
    runs        - Number of runs per method
    flush_cache - 1 to flush disk cache before each run, 0 to skip
    output_csv  - Output CSV file for Wilcoxon p-value table

Arsenii Stratiuk
"""

import subprocess
import sys
import os
import csv
import platform
from pathlib import Path
from statistics import mean, stdev
from scipy import stats
import matplotlib.pyplot as plt
import numpy as np


# Number of methods implemented in cxx_perf_io
NUM_METHODS = 5

# Build directory (cmake-build-release created by compile.sh -o)
BUILD_DIR = "cmake-build-release"
EXECUTABLE = "cxx_perf_io"


def flush_disk_cache():
    """
    Flush OS disk cache to ensure reads come from disk.
    Requires sudo privileges on Linux.
    """
    system = platform.system()
    
    if system == "Linux":
        try:
            # Sync filesystem buffers
            subprocess.run(["sync"], check=True)
            # Drop caches (requires sudo)
            subprocess.run(
                ["sudo", "sh", "-c", "echo 3 > /proc/sys/vm/drop_caches"],
                check=True
            )
        except subprocess.CalledProcessError as e:
            print(f"Warning: Failed to flush cache: {e}", file=sys.stderr)
        except Exception as e:
            print(f"Warning: Cache flush error: {e}", file=sys.stderr)
    
    elif system == "Darwin":  # macOS
        try:
            subprocess.run(["sync"], check=True)
            subprocess.run(["sudo", "purge"], check=True)
        except subprocess.CalledProcessError as e:
            print(f"Warning: Failed to flush cache: {e}", file=sys.stderr)
    
    elif system == "Windows":
        # Windows doesn't have a simple cache flush command
        print("Warning: Cache flushing not implemented for Windows", file=sys.stderr)
    
    else:
        print(f"Warning: Unknown OS '{system}', skipping cache flush", file=sys.stderr)


def run_program(executable: Path, datafile: str, method: int) -> tuple[int, int]:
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
            timeout=600  # 10 minute timeout
        )
        
        lines = result.stdout.strip().split('\n')
        if len(lines) >= 2:
            time_ms = int(lines[0])
            control = int(lines[1])
            return time_ms, control
        else:
            print(f"Error: Unexpected output format", file=sys.stderr)
            return None, None
            
    except subprocess.CalledProcessError as e:
        print(f"Error running method {method}: {e.stderr}", file=sys.stderr)
        return None, None
    except subprocess.TimeoutExpired:
        print(f"Error: Timeout running method {method}", file=sys.stderr)
        return None, None
    except Exception as e:
        print(f"Error: {e}", file=sys.stderr)
        return None, None


def benchmark_method(executable: Path, datafile: str, method: int, 
                     runs: int, do_flush: bool) -> tuple[list[int], int]:
    """
    Run benchmark for a single method multiple times.
    Returns (list of times, control sum) or (None, None) on error.
    """
    times = []
    control = None
    
    for _ in range(runs):
        if do_flush:
            flush_disk_cache()
        
        time_ms, current_control = run_program(executable, datafile, method)
        
        if time_ms is None:
            return None, None
        
        # Verify control sum consistency
        if control is None:
            control = current_control
        elif control != current_control:
            print(f"Error: Control sum mismatch for method {method}", file=sys.stderr)
            return None, None
        
        times.append(time_ms)
    
    return times, control


def wilcoxon_test(data1: list[int], data2: list[int]) -> float:
    """
    Perform Wilcoxon signed-rank test.
    Returns p-value or None on error.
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
    
    # Create output directory if it doesn't exist
    output_path = Path(output_file)
    output_path.parent.mkdir(parents=True, exist_ok=True)
    
    with open(output_file, 'w', newline='') as f:
        writer = csv.writer(f)
        
        # Header row: empty cell + method names
        header = [''] + [f'method{m}' for m in methods]
        writer.writerow(header)
        
        # Data rows
        for method1 in methods:
            row = [f'method{method1}']
            for method2 in methods:
                if method1 == method2:
                    row.append('')  # No comparison with itself
                elif method1 < method2:
                    # Calculate p-value
                    p_value = wilcoxon_test(results[method1], results[method2])
                    row.append(f'{p_value:.2f}' if p_value is not None else '')
                else:
                    # Mirror value (already calculated)
                    p_value = wilcoxon_test(results[method2], results[method1])
                    row.append(f'{p_value:.2f}' if p_value is not None else '')
            writer.writerow(row)


# Method names for I/O program (matching C++ implementation)
METHOD_NAMES = {
    1: 'Method 1\n(stream >>)',
    2: 'Method 2\n(rdbuf + stream)',
    3: 'Method 3\n(rdbuf + string)',
    4: 'Method 4\n(seekg/read)',
    5: 'Method 5\n(istreambuf_iterator)'
}


def generate_plot(results: dict, statistics: dict, output_file: str):
    """
    Generate a bar plot showing minimal and average time with std deviation whiskers.
    Matches the example diagram from the lab guidelines.
    """
    methods = sorted(results.keys())
    method_labels = [METHOD_NAMES.get(m, f'Method {m}') for m in methods]
    
    min_times = [statistics[m]['min'] for m in methods]
    avg_times = [statistics[m]['avg'] for m in methods]
    std_times = [statistics[m]['std'] for m in methods]
    
    x = np.arange(len(methods))
    width = 0.35
    
    fig, ax = plt.subplots(figsize=(12, 6))
    
    # Average time bars (black) with std deviation whiskers (cyan)
    bars_avg = ax.bar(x - width/2, avg_times, width, label='Average time', 
                      color='black', yerr=std_times, capsize=5, 
                      error_kw={'ecolor': 'cyan', 'elinewidth': 2, 'capthick': 2})
    
    # Minimal time bars (red)
    bars_min = ax.bar(x + width/2, min_times, width, label='Minimal time', 
                      color='red')
    
    ax.set_ylabel('Time, ms')
    ax.set_xlabel('Method')
    ax.set_title('I/O Methods Performance Comparison')
    ax.set_xticks(x)
    ax.set_xticklabels(method_labels)
    ax.legend()
    ax.set_ylim(bottom=0)  # Start from zero
    ax.grid(True, alpha=0.3, axis='y')
    
    plt.tight_layout()
    
    # Create output directory if needed
    output_path = Path(output_file)
    output_path.parent.mkdir(parents=True, exist_ok=True)
    
    plt.savefig(output_file, dpi=150)
    plt.close()


def main():
    # Check arguments
    if len(sys.argv) != 5:
        print("Usage: python3 io_runner.py <datafile> <runs> <flush_cache> <output_csv>", 
              file=sys.stderr)
        print("  datafile    - Input data file path", file=sys.stderr)
        print("  runs        - Number of runs per method", file=sys.stderr)
        print("  flush_cache - 1 to flush cache, 0 to skip", file=sys.stderr)
        print("  output_csv  - Output file for Wilcoxon p-value table", file=sys.stderr)
        return 1
    
    datafile = sys.argv[1]
    
    try:
        runs = int(sys.argv[2])
        flush_cache = int(sys.argv[3])
    except ValueError:
        print("Error: runs and flush_cache must be integers", file=sys.stderr)
        return 1
    
    output_csv = sys.argv[4]
    do_flush = flush_cache != 0
    
    # Check if data file exists
    if not os.path.exists(datafile):
        print(f"Error: Data file '{datafile}' not found", file=sys.stderr)
        return 3
    
    # Find executable
    base_dir = Path(__file__).parent
    executable = base_dir / BUILD_DIR / EXECUTABLE
    
    if not executable.exists():
        print(f"Error: Executable '{executable}' not found", file=sys.stderr)
        print(f"Please compile the program first with: cmake -DCMAKE_BUILD_TYPE=Release", 
              file=sys.stderr)
        return 1
    
    # Run benchmarks for all methods
    all_results = {}
    all_statistics = {}
    control_sum = None
    
    for method in range(1, NUM_METHODS + 1):
        times, control = benchmark_method(executable, datafile, method, runs, do_flush)
        
        if times is None:
            print(f"Error: Benchmarking failed for method {method}", file=sys.stderr)
            return 1
        
        # Verify all methods produce the same control sum
        if control_sum is None:
            control_sum = control
        elif control_sum != control:
            print(f"Error: Control sum mismatch between methods", file=sys.stderr)
            return 1
        
        all_results[method] = times
        
        # Calculate and store statistics for this method
        min_time = min(times)
        avg_time = mean(times)
        std_time = stdev(times) if len(times) > 1 else 0.0
        
        all_statistics[method] = {
            'min': min_time,
            'avg': avg_time,
            'std': std_time
        }
        
        # Output statistics to console
        print(int(min_time))
        print(int(round(avg_time)))
        print(int(round(std_time)))
        
        # Empty line between methods (except after the last one)
        if method < NUM_METHODS:
            print()
    
    # Save Wilcoxon p-value table
    save_wilcoxon_table(all_results, output_csv)
    
    # Generate plot (save next to CSV file)
    output_path = Path(output_csv)
    plot_file = output_path.parent / (output_path.stem + '_plot.png')
    generate_plot(all_results, all_statistics, str(plot_file))
    
    return 0


if __name__ == '__main__':
    sys.exit(main())
