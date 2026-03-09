# Lab 1: C++ performance comparison results

- Arsenii Stratiuk (Python scripts + comparison)

## Test environment

- OS: Debian Linux (Trixie)
- Compiler: GCC 14.2.0
- Build: Release (-O3 optimization via compile.sh -o)
- Test file: 50M lines, 424MB

## Data file link

[TODO: Add Google Drive link to test file]

---

# PROGRAM 1: i/o methods (cxx_perf_io)

## Methods description

1. Method 1: `while(filestream >> word)` - standard C++ idiom
2. Method 2: `rdbuf()` + stringstream parsing
3. Method 3: `rdbuf()` + string + manual split
4. Method 4: `seekg/read` - direct file read to buffer
5. Method 5: `istreambuf_iterator` - byte-by-byte reading

---

## Benchmark eesults (NO cache flush)

File already in OS RAM buffers - measures pure parsing speed.

### Command:

```bash
python3 io_runner.py data/test_large.txt 10 0 results/io_pvalues_nocache.csv
```

### Output (min / avg / std in ms):

```
Method 1: 370 / 377 / 5    (stream >>)
Method 2: 488 / 502 / 10   (rdbuf + stringstream)
Method 3: 535 / 539 / 6    (rdbuf + string split)
Method 4: 270 / 276 / 6    (seekg/read) <-- FASTEST
Method 5: 464 / 478 / 9    (istreambuf_iterator)
```

---

## Benchmark results (WITH cache flush)

Each run reads from actual SSD/HDD - measures real disk I/O.

### Command:

```bash
sudo .venv/bin/python3 io_runner.py data/test_large.txt 5 1 results/io_pvalues_cache.csv
```

### Output (min / avg / std in ms):

```
Method 1: 2008 / 2024 / 20  (stream >>)
Method 2: 2560 / 2599 / 31  (rdbuf + stringstream)
Method 3: 2765 / 2827 / 40  (rdbuf + string split)
Method 4: 1640 / 1687 / 61  (seekg/read) <-- FASTEST
Method 5: 2222 / 2242 / 19  (istreambuf_iterator)
```

### Key observation:

- NO cache: ~276-539 ms (from RAM)
- WITH cache flush: ~1687-2827 ms (from disk)
- **Disk read is ~5-6 times slower than RAM buffers**
- Method 4 (seekg/read) is fastest in both cases - direct buffer read, minimal copies

---

## Wilcoxon p-value table (i/o, no cache)

All pairs p < 0.05 = statistically significant difference.


|    | M1   | M2   | M3   | M4   | M5   |
| ---- | ------ | ------ | ------ | ------ | ------ |
| M1 |      | 0.00 | 0.00 | 0.00 | 0.00 |
| M2 | 0.00 |      | 0.03 | 0.00 | 0.02 |
| M3 | 0.00 | 0.03 |      | 0.00 | 0.00 |
| M4 | 0.00 | 0.00 | 0.00 |      | 0.00 |
| M5 | 0.00 | 0.02 | 0.00 | 0.00 |      |

All methods are statistically different from each other (p < 0.05).

---

## Perf analysis - i/o methods

Command: `perf stat -e cycles,instructions,cache-references,cache-misses,branches,branch-misses`


| Method | Cycles (B) | Instructions (B) | IPC  | Cache Refs (M) | Cache Miss % | Branches (B) | Branch Miss % |
| -------- | ------------ | ------------------ | ------ | ---------------- | -------------- | -------------- | --------------- |
| M1     | 6.44       | 18.63            | 2.89 | 480            | 7.29         | 4.28         | 0.29          |
| M2     | 7.36       | 18.34            | 2.49 | 699            | 8.30         | 4.35         | 0.46          |
| M3     | 8.20       | 11.38            | 1.39 | 533            | 8.01         | 3.51         | 0.29          |
| M4     | 4.53       | 7.84             | 1.73 | 529            | 7.95         | 2.31         | 0.46          |
| M5     | 7.55       | 15.62            | 2.07 | 586            | 7.66         | 3.68         | 0.39          |

### Analysis:

- **Method 4 is fastest**: fewest cycles (4.53B), fewest instructions (7.84B), fewest branches (2.31B)
- Method 4 does direct read into buffer with seekg/read - minimal overhead
- Method 2 has highest cache refs (699M) - rdbuf creates extra copy
- Method 3 has lowest IPC (1.39) - string manipulation is slow, memory-bound
- All methods have similar cache miss rate (7-8%) - memory access pattern similar

---

# PROGRAM 2: Conversion methods (cxx_perf_conv)

## Methods description

1. Method 1: `std::stringstream` - C++ stream-based conversion
2. Method 2: `std::atoi()` - C library function
3. Method 3: `std::stod()` - C++ string to double
4. Method 4: `std::from_chars()` - C++17 low-level conversion
5. Method 5: `sscanf()` - C library formatted input

---

## Benchmark results

### Command:

```bash
python3 conv_runner.py data/test_large.txt 10 results/conv_pvalues.csv
```

### Output (min / avg / std in ms):

```
Method 1: 7282 / 7395 / 88   (stringstream) <-- SLOWEST
Method 2: 858  / 867  / 11   (atoi)
Method 3: 2006 / 2023 / 17   (stod)
Method 4: 377  / 381  / 7    (from_chars) <-- FASTEST
Method 5: 4105 / 4120 / 11   (sscanf)
```

### Speed ranking (fastest to slowest):

1. **from_chars** (377ms) - C++17, zero overhead
2. **atoi** (858ms) - simple C function, 2.3x slower
3. **stod** (2006ms) - parses as double, 5.3x slower
4. **sscanf** (4105ms) - format string parsing overhead, 10.9x slower
5. **stringstream** (7282ms) - full stream machinery, 19.3x slower

---

## Wilcoxon p-value table (conversion)


|    | M1   | M2   | M3   | M4   | M5   |
| ---- | ------ | ------ | ------ | ------ | ------ |
| M1 |      | 0.00 | 0.00 | 0.00 | 0.00 |
| M2 | 0.00 |      | 0.00 | 0.00 | 0.00 |
| M3 | 0.00 | 0.00 |      | 0.00 | 0.00 |
| M4 | 0.00 | 0.00 | 0.00 |      | 0.00 |
| M5 | 0.00 | 0.00 | 0.00 | 0.00 |      |

All pairs have p < 0.05 - every method is statistically different from every other.

---

## Perf analysis - conversion methods

Command: `perf stat -e cycles,instructions,cache-references,cache-misses,branches,branch-misses`


| Method | Cycles (B) | Instructions (B) | IPC  | Cache Refs (M) | Cache Miss % | Branches (B) | Branch Miss % |
| -------- | ------------ | ------------------ | ------ | ---------------- | -------------- | -------------- | --------------- |
| M1     | 28.26      | 81.36            | 2.88 | 563            | 8.18         | 19.28        | 0.09          |
| M2     | 7.17       | 20.51            | 2.86 | 557            | 7.87         | 5.79         | 0.27          |
| M3     | 10.92      | 35.98            | 3.29 | 556            | 8.16         | 8.40         | 0.19          |
| M4     | 5.60       | 13.58            | 2.43 | 557            | 7.84         | 3.75         | 0.41          |
| M5     | 17.82      | 63.21            | 3.55 | 564            | 8.09         | 13.81        | 0.11          |

### Analysis:

- **Method 4 (from_chars) is fastest**: fewest cycles (5.6B), fewest instructions (13.6B)
- **Method 1 (stringstream) is slowest**: 28.26B cycles, 81.36B instructions - very big overhead
- stringstream executes 6 times more instructions than from_chars
- Cache refs/misses almost the same (556-564M, 8%) - same data, different processing
- sscanf (M5) has highest IPC (3.55) but executes too many instructions (63B)
- from_chars has lower IPC (2.43) but does less total work = faster

### So why from_chars wins:

- No stream state management
- Direct pointer arithmetic
- Designed specifically for this use case (C++17)

### Why stringstream is so slow:

- Stream object construction/destruction
- Locale facet (specialized classes that handle specific tasks like formatting numbers or converting case) lookup for each conversion
- Internal buffering overhead
- Virtual function calls

---

# Analysis summary

## i/o methods conclusions

1. **Method 4 (seekg/read) is fastest** - reads file directly into buffer, then splits
2. **Cache matters a lot**: 276ms (RAM) vs 1687ms (disk) = 6x difference
3. Stream-based methods (1, 2,5) have more overhead than direct buffer methods (3,4)
4. istreambuf_iterator (M5) reads byte-by-byte = unnecessary overhead

## Conversion methods conclusions

1. **from_chars is 19x faster than stringstream** (377ms vs 7282ms)
2. C functions (atoi, sscanf) are between - no locale overhead but not optimized
3. stod parses as floating point = extra work for integers
4. **convenience vs performance tradeoff is real**:
   - stringstream: easy to use, extremely slow
   - from_chars: requires more code, extremely fast

## Key takeaways

- Disk I/O is the bottleneck for file reading - method choice matters less when reading from disk
- For CPU-bound tasks (conversion), algorithm choice makes huge difference
- Modern C++ (from_chars) can be faster than old C (atoi)
- Wilcoxon test confirms all differences are statistically significant (p < 0.05)

## Number of copies analysis


| i/o method      | copies of data                         |
| ----------------- | ---------------------------------------- |
| M1 (stream >>)  | 2: disk->stream buffer->vector         |
| M2 (rdbuf+ss)   | 3: disk->rdbuf->stringstream->vector   |
| M3 (rdbuf+str)  | 3: disk->rdbuf->string->vector         |
| M4 (seekg/read) | 2: disk->buffer->vector                |
| M5 (istreambuf) | 2: disk->buffer->vector (byte by byte) |

Method 4 wins because: fewer copies + no stream overhead + direct memory access
