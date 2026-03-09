#include "perf_io_additional_4.h"
#include "perf_io.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <sstream>
#include <string_view>
#include <vector>

static inline bool is_ws(unsigned char c) {
    return std::isspace(c) != 0;
}

static inline void rstrip(std::string& s) {
    if (!s.empty() && s.back() == '\r') {
        s.pop_back();
    }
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

        if (pos == last) break;
        first = std::next(pos);
    }
}

ExitCode method_6_buffered(const std::string& path, std::vector<std::string>& output) {
    std::ifstream in(path, std::ios::binary);
    if (!in.is_open()) return CANT_OPEN_INPUT;

    output.clear();

    constexpr size_t BUFFER_SIZE = 65536;
    std::vector<char> buffer(BUFFER_SIZE);

    std::string leftover;
    leftover.reserve(256);

    std::string chunk;
    chunk.reserve(BUFFER_SIZE + 256);

    while (in.read(buffer.data(), static_cast<std::streamsize>(BUFFER_SIZE)) || in.gcount() > 0) {
        const std::streamsize count = in.gcount();

        chunk.assign(leftover);
        chunk.append(buffer.data(), static_cast<size_t>(count));

        const size_t last_space = chunk.find_last_of(" \n\t\r\f\v");

        if (last_space == std::string::npos) {
            leftover = std::move(chunk);
            chunk.clear();
        } else if (last_space + 1 < chunk.size()) {
            leftover.assign(chunk, last_space + 1, std::string::npos);
            chunk.resize(last_space + 1);
        } else {
            leftover.clear();
        }

        if (!chunk.empty()) {
            parse_buffer(std::string_view(chunk), output);
        }
    }

    if (!leftover.empty()) {
        parse_buffer(std::string_view(leftover), output);
    }

    if (in.bad()) return READ_ERROR;

    for (auto& s : output) rstrip(s);
    return OK;
}

ExitCode method_7_c_file(const std::string& path, std::vector<std::string>& output) {
    FILE* f = std::fopen(path.c_str(), "rb");
    if (!f) return CANT_OPEN_INPUT;

    if (std::fseek(f, 0, SEEK_END) != 0) {
        std::fclose(f);
        return READ_ERROR;
    }

    const long size_l = std::ftell(f);
    if (size_l < 0) {
        std::fclose(f);
        return READ_ERROR;
    }

    if (std::fseek(f, 0, SEEK_SET) != 0) {
        std::fclose(f);
        return READ_ERROR;
    }

    const size_t size = static_cast<size_t>(size_l);
    std::string data(size, '\0');

    if (size > 0) {
        const size_t read_count = std::fread(data.data(), 1, size, f);
        if (read_count != size) {
            std::fclose(f);
            return READ_ERROR;
        }
    }

    std::fclose(f);

    output.clear();
    if (!data.empty()) output.reserve(size);

    first_of(std::string_view(data), output);

    for (auto& s : output) rstrip(s);
    return OK;
}

ExitCode method_8_getline(const std::string& path, std::vector<std::string>& output) {
    std::ifstream in(path, std::ios::binary);
    if (!in.is_open()) return CANT_OPEN_INPUT;

    output.clear();
    std::string line;

    while (std::getline(in, line)) {
        rstrip(line);
        if (!line.empty()) {
            output.push_back(std::move(line));
        }
    }

    if (in.bad()) return READ_ERROR;

    return OK;
}
