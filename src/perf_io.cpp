#include "perf_io.h"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <iterator>
#include <limits>
#include <sstream>
#include <string_view>

static inline bool is_ws(unsigned char c) {
    return std::isspace(c) != 0;
}

static void parse_buffer(std::string_view buffer, std::vector<std::string>& vec) {
    const size_t n = buffer.size();
    size_t i = 0;

    while (i < n) {
        while (i < n && is_ws(static_cast<unsigned char>(buffer[i]))) {
            ++i;
        }
        if (i >= n) break;

        size_t j = i;
        while (j < n && !is_ws(static_cast<unsigned char>(buffer[j]))) {
            ++j;
        }

        vec.emplace_back(buffer.substr(i, j - i));
        i = j;
    }
}

static void first_of(std::string_view buffer, std::vector<std::string>& vec) {
    static constexpr char delims[] = " \n\t\r\f\v";

    auto first = buffer.begin();
    const auto last = buffer.end();

    while (first != last) {
        const auto pos = std::find_first_of(first, last, std::begin(delims), std::end(delims) - 1);

        if (first != pos) {
            vec.emplace_back(first, pos);
        }

        if (pos == last) {
            break;
        }
        first = std::next(pos);
    }
}

static ExitCode read_whole_file_binary(const std::string& path, std::string& data_out) {
    std::ifstream in(path, std::ios::binary);
    if (!in.is_open()) {
        return CANT_OPEN_INPUT;
    }

    in.seekg(0, std::ios::end);
    const std::streamoff size = in.tellg();
    if (size < 0) {
        return READ_ERROR;
    }
    in.seekg(0, std::ios::beg);

    data_out.clear();
    data_out.resize(static_cast<size_t>(size));

    if (size > 0) {
        if (!in.read(&data_out[0], size)) {
            return READ_ERROR;
        }
    }

    if (in.bad()) {
        return READ_ERROR;
    }
    return OK;
}

bool parse_method_number(const char* input, unsigned& output) {
    if (!input || *input == '\0') {
        return false;
    }

    unsigned long long value = 0;

    for (const char* p = input; *p; ++p) {
        if (*p < '0' || *p > '9') {
            return false;
        }

        value = value * 10 + static_cast<unsigned long long>(*p - '0');

        if (value > std::numeric_limits<unsigned>::max()) {
            return false;
        }
    }

    output = static_cast<unsigned>(value);
    return true;
}

std::uint64_t total_chars(const std::vector<std::string>& vec) {
    std::uint64_t total = 0;
    for (const std::string& s : vec) {
        total += static_cast<std::uint64_t>(s.length());
    }
    return total;
}

// Method 1: By means of a standard C++ idiom
ExitCode method_1_idiom(const std::string& path, std::vector<std::string>& output) {
    std::ifstream in(path, std::ios::binary);
    if (!in.is_open()) {
        return CANT_OPEN_INPUT;
    }

    output.clear();

    in.seekg(0, std::ios::end);
    const std::streamoff size = in.tellg();
    if (size < 0) {
        return READ_ERROR;
    }
    in.seekg(0, std::ios::beg);

    if (size > 0) {
        output.reserve(static_cast<size_t>(size));
    }

    std::string word;
    while (in >> word) {
        output.push_back(std::move(word));
        word.clear();
    }

    if (!in.eof() && in.fail()) {
        return READ_ERROR;
    }
    return OK;
}

// Method 2: After reading the entire file into memory in a single operation
ExitCode method_2_single_op(const std::string& path,
                            std::vector<std::string>& output)
{
    std::ifstream in(path, std::ios::binary);
    if (!in.is_open()) {
        return CANT_OPEN_INPUT;
    }

    std::ostringstream ss;
    ss << in.rdbuf();

    if (!in.good() && !in.eof()) {
        return READ_ERROR;
    }

    std::istringstream iss(ss.str());

    const std::string& buffer = iss.str();
    if (!buffer.empty()) {
        output.reserve(buffer.size());
    }

    output.emplace_back();
    while (iss >> output.back()) {
        if (!output.back().empty() && output.back().back() == '\r') {
            output.back().pop_back();
        }
        output.emplace_back();
    }

    if (!output.empty()) {
        output.pop_back();
    }

    return OK;
}

// Method 3: improved option 2 (single read + manual split without stringstream)
ExitCode method_3_single(const std::string& path, std::vector<std::string>& output) {
    std::string data;
    const ExitCode rc = read_whole_file_binary(path, data);
    if (rc != OK) {
        return rc;
    }

    output.clear();
    if (!data.empty()) {
        output.reserve(static_cast<size_t>(data.size()));
    }

    parse_buffer(std::string_view(data), output);

    return OK;
}

// Method 4: The solution (really large files)
ExitCode method_4_solution(const std::string& path, std::vector<std::string>& output) {
    std::ifstream in(path, std::ios::binary);
    if (!in.is_open()) {
        return CANT_OPEN_INPUT;
    }

    in.seekg(0, std::ios::end);
    const std::streamoff size = in.tellg();
    if (size < 0) {
        return READ_ERROR;
    }
    in.seekg(0, std::ios::beg);

    std::string word;
    word.resize(static_cast<size_t>(size));

    if (size > 0) {
        if (!in.read(word.data(), size)) {
            return READ_ERROR;
        }
    }
    if (in.bad()) {
        return READ_ERROR;
    }

    output.clear();
    if (!word.empty()) {
        output.reserve(static_cast<size_t>(word.size()));
    }

    first_of(std::string_view(word), output);
    return OK;
}

ExitCode method_5_iter(const std::string& path, std::vector<std::string>& output) {
    std::ifstream in(path, std::ios::binary);
    if (!in.is_open()) {
        return CANT_OPEN_INPUT;
    }

    std::string data((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    if (in.bad()) {
        return READ_ERROR;
    }

    output.clear();
    if (!data.empty()) {
        output.reserve(static_cast<size_t>(data.size()));
    }

    first_of(std::string_view(data), output);
    return OK;
}
