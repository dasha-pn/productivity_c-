# Lab work 1: Comparing the performance of different C++ tools
Authors (team):

Daryna Shevchuk: https://github.com/dasha-pn

Marharyta Paduchak: https://github.com/marharytapaduchak

Arsenii Stratiuk: https://github.com/ArseniiStratiuk

Google Drive with test files and plots for the main and additional tasks

https://drive.google.com/drive/folders/1E7Y0kbyGYV7d8V-SpxVJQ5lVczN-Jbt1?usp=sharing

## Prerequisites

- C++ compiler with C++17 support (recommended: g++ or clang++). Check: `g++ --version or clang++ --version`.
- CMake (version 3.10+). Check: `cmake --version`.
- Python 3. Check: python3 --version.

### Compilation

```bash
sudo apt install dos2unix
dos2unix compile.sh
chmod +x compile.sh
./compile.sh --optimize-build
```

### Installation

All installations needed are in the `dependencies` -> `apt.txt`

```bash
python3 -m venv venv
source venv/bin/activate
pip install -r requirements.txt
```

### Usage
##### The first program and additional task 4 (methods_id for the additional task - 6, 7, 8)

`./bin/cxx_perf_io <input_file> <method_id>`

##### The second program

`./bin/cxx_perf_conv <input_file> <method_id>`

##### Python-runner

For automating the benchmarks, we created two Python scripts that run each C++ program multiple times and collect statistics.

**I/O Runner (`io_runner.py`)**

This script benchmarks all file reading methods (cxx_perf_io program) and supports cache flushing:

```bash
python3 io_runner.py <datafile> <runs> <flush_cache> <output_csv>
```

Arguments:
- `datafile` - path to test file
- `runs` - how many times to run each method
- `flush_cache` - set to 1 for flushing disk cache (needs sudo), 0 to skip
- `output_csv` - where to save Wilcoxon p-value table

The script outputs min/mean/std time for each method to console and generates:
- CSV file with Wilcoxon test results (compares all method pairs)
- PNG plot showing performance comparison

Cache flushing is important for I/O benchmarks because it forces reading from actual disk instead of RAM buffers. Without flushing, the OS keeps file in memory after first read, making all methods look faster than they really are.

**Conversion runner (`conv_runner.py`)**

This script benchmarks all conversion methods (cxx_perf_conv program):

```bash
python3 conv_runner.py <datafile> <runs> <output_csv>
```

Arguments:
- `datafile` - path to test file
- `runs` - how many times to run each method
- `output_csv` - where to save Wilcoxon p-value table

Similar output as io_runner: console statistics + CSV table + PNG plot. No cache flushing here because conversion is CPU-bound operation, not i/o.

Both scripts verify that all runs produce same control sum (to check correctness) and use Wilcoxon signed-rank test for statistical comparison between methods.

### Results

#### Program 1: Reading file data into memory
This program implements and compares five different methods for reading file contents from disk and converting them into
`std::vector<std::string>`.
Each method represents a distinct file input and tokenization strategy.
The goal is to analyze correctness, memory behavior, and performance characteristics of various C and C++ file-reading approaches, particularly for large datasets.

##### Method 1: Standard C++ Stream Idiom

```bash
while (in >> word) {
    output.push_back(std::move(word));
}
```

This approach uses the classical C++ formatted extraction operator (operator>>).
Key properties:
- simple and idiomatic C++ solution
- automatic whitespace handling
- safe and readable implementation
- no need for manual parsing logic

However, it is relatively slow due to:
- repeated I/O calls
- locale handling
- formatted extraction overhead
- dynamic memory reallocations during token growth

This method is convenient but not optimal for high-performance data loading.

##### Method 2: Single read via stringstream

```bash
std::ostringstream ss;
ss << in.rdbuf();
std::istringstream iss(ss.str());

while (iss >> token) {
    output.push_back(token);
}
```
This method reads the entire file into memory in one operation using rdbuf() and then parses it via std::istringstream.

Main characteristics:
- reduces disk I/O calls (single bulk read)
- leverages C++ stream parsing
- simpler tokenization logic

Drawbacks:
- duplicates memory (file buffer + stringstream buffer)
- still uses formatted extraction
- inherits locale and abstraction overhead from streams

Thus, it is typically faster than Method 1 in I/O but still limited by stream parsing costs.

##### Method 3: Single read + manual parsing

```bash
read_whole_file_binary(path, data);
parse_buffer(std::string_view(data), output);
```

This method improves Method 2 by:
- Reading the entire file into a single binary buffer.
- Performing manual tokenization without streams.
- Tokenization is implemented via pointer/iterator traversal.

Key advantages:
- no formatted extraction
- no locale handling
- no intermediate stringstream
- minimal abstraction overhead

Memory allocations occur only when pushing tokens into the vector.
This makes the method significantly faster and more cache-friendly than stream-based approaches.

##### Method 4: optimized large-file solution

```bash
in.read(word.data(), size);
first_of(std::string_view(word), output);
```

Workflow:
- Determine file size via `seekg()`.
- Allocate a buffer of exact size.
- Read file in a single binary operation.
- Split tokens using `std::find_first_of`.

Key properties:
- single disk read
- exact buffer allocation
- no stream parsing
- efficient delimiter search

Compared to Method 3, it replaces manual loops with STL algorithms, which may benefit from library optimizations.
This approach is highly scalable for multi-gigabyte inputs.

##### Method 5: iterator-based file read

```bash
std::string data(
    std::istreambuf_iterator<char>(in),
    std::istreambuf_iterator<char>()
);
```

This method loads the file using stream buffer iterators.

Characteristics:
- concise STL-style implementation
- automatic buffer growth
- no manual size calculation

After loading, tokenization is performed using the same first_of() splitter as in Method 4.

Advantages:
- cleaner syntax than manual reads
- avoids stringstream overhead

Disadvantages:
- repeated reallocations during string growth
- slower than pre-allocated bulk reads
- less predictable memory behavior

#### Program 2: Conversion of In-Memory File Data
This program implements and compares five different methods for converting file contents already loaded into memory from ```std::vector<std::string>``` into ```std::vector<unsigned>```.
Each method applies a different string-to-integer conversion approach, while the file input/output stage is explicitly excluded from the measured execution time.<br>
The goal is to analyze correctness and performance characteristics of various conversion techniques available in C and C++.

##### Method 1: ```std::stringstream```
```bash
std::stringstream stream(el);
unsigned x = 0;
stream >> x;
```
This approach relies on C++ stream-based formatted extraction.<br>
It is easy to use and integrates well with C++ abstractions, but it is relatively slow due to:
- internal locale handling
- dynamic memory usage
- multiple layers of abstraction

Error detection is performed by checking the stream state after extraction. If parsing fails, the method returns ```READ_ERROR```.

##### Method 2: ```std::atoi```
```bash
auto x = static_cast<unsigned>(std::atoi(el.c_str()));
```
This method uses C function atoi, which converts a C-style string to an integer.<br>
Its main characteristics:
- very fast
- minimal overhead
- no error reporting

If the input string is invalid, ```atoi``` silently returns zero, which makes this method unsafe for general-purpose parsing.<br>
However, given the controlled test data in this laboratory work, it is acceptable for performance comparison.

##### Method 3: ```std::stod```
```bash
out.push_back(static_cast<unsigned>(std::stod(el)));
```
This method parses the string as a floating-point number and then casts it to unsigned.<br>
Important properties:
- throws exceptions (```std::invalid_argument```, ```std::out_of_range```) on failure
- uses locale-aware parsing
- significantly slower than integer-specific methods

A try–catch block is used to convert any parsing exception into a ```READ_ERROR``` return code.

##### Method 4: ```std::from_chars```
```bash
auto res = std::from_chars(first, last, x);
if (res.ec != std::errc{} || res.ptr != last) {
    return READ_ERROR;
}
```
This is the most low-level and performance-oriented method:
- does not allocate memory
- does not use locales
- does not throw exceptions
- provides explicit error reporting

The check ```res.ptr != last``` ensures that the entire string was successfully parsed and no extra characters remain, making this method the most robust among all implemented approaches.

##### Method 5: ```std::sscanf```
```bash
if (std::sscanf(el.c_str(), "%u", &x) != 1) {
    return READ_ERROR;
}
```
This method uses C-style formatted input. The format specifier ```"%u"``` indicates an unsigned decimal integer.<br>
While ```sscanf``` provides basic error detection via its return value, it may accept partially valid strings (e.g., ```"123abc"```), which makes it less strict than ```std::from_chars```.

# Additional tasks

### 1. Parsing an in-memory buffer into integers
Author: Marharyta Paduchak

#### General processing
All implemented methods follow that:
- the entire input file is read into memory as a contiguous buffer (```std::string```);
- the buffer is interpreted as a sequence of unsigned decimal integers separated by whitespace;
- the integers are stored in a ```std::vector<unsigned>```;

A control value (sum mod 64) is computed to verify correctness. The key difference between methods lies in how tokenization and conversion are performed.

#### Input handling and preprocessing
The file is read in binary mode using: 
```bash
ExitCode read_whole_file_binary(const std::string& path, std::string& data_out);
```
This function:
- opens the file in binary mode;
- determines its size using seekg / tellg;
- reads the entire content into a single contiguous memory buffer;
- performs basic error checking;

#### Method 1: Manual parse
The first method implements manual tokenization directly over the input buffer using ```std::string_view```.
The algorithm performs a single linear pass over the buffer:
- skip leading whitespace using ```std::isspace```;
- identify a contiguous sequence of digit characters;
- convert the digit range into an integer using ```std::from_chars```;
- store the result in the output vector;
- validate that tokens are properly separated by whitespace;

A key property of this method is that it does not allocate intermediate strings and does not perform a split operation.

```bash
const size_t start = i;
while (i < n && buffer[i] >= '0' && buffer[i] <= '9') {
    ++i;
}

unsigned value = 0;
auto res = std::from_chars(buffer.data() + start,
                           buffer.data() + i,
                           value);
```

#### Method 2: ```boost::split``` + ```std::from_chars```
The second method uses Boost string algorithms for tokenization: 
- the buffer is copied into a ```std::string```;
- ```boost::split``` is used to separate the input into tokens based on whitespace;
- each token is converted to an integer using ```std::from_chars```;

```bash
boost::split(tokens, s, boost::is_space(), boost::token_compress_on);

for (const std::string& tok : tokens) {
    unsigned value = 0;
    auto res = std::from_chars(tok.data(),
                               tok.data() + tok.size(),
                               value);
}
```

#### Method 3: ```boost::split``` + ```boost::lexical_cast```
The third method is similar to Method 2 but replaces ```std::from_chars``` with ```boost::lexical_cast```.

```bash
unsigned value = boost::lexical_cast<unsigned>(tok);
```

#### Summary
We did not have enough time to fully complete all parts of this task, and therefore the work remains partially unfinished. 
In particular, no systematic performance measurements were conducted.

Additionally, the automated runner required for multiple executions of each method was not implemented. 

### Microanalysis with perf
Author: Arsenii Stratiuk

### 4. Investigate additional methods of reading data from a file.
Author: Daryna Shevchuk

### 5. Study how the performance of different methods depends on the file size and on the maximum number of digits in the numbers.
Author: Daryna Shevchuk

## Division of work:
Daryna Shevchuk: 
- Program 1: read data from disk, convert file to ```std::vector<std::string>```;
- Additional rask 3: double version
- Additional task 4: investigate additional methods of reading data from file;
- Additional task 5: study how performance depends on file size and number of digits;

Marharyta Paduchak:
- Program 2: Conversion of file contents stored in memory from ```std::vector<std::string>``` to ```std::vector<unsigned>``` using five different methods;
- Additional task 1: Parsing an in-memory buffer into integers

Arsenii Stratiuk:
- Writing Python scripts for automated benchmarking (io_runner.py, conv_runner.py);
- Statistical comparison of methods using Wilcoxon test;
- Performance analysis with perf profiler;
