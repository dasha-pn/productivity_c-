#include "additional_task_1.h"

#include <cctype>
#include <charconv>
#include <fstream>
#include <string>
#include <string_view>
#include <vector>

#include <boost/algorithm/string.hpp>
#include <boost/lexical_cast.hpp>


std::uint64_t sum_mod_64(const std::vector<unsigned>& v) {
    std::uint64_t sum = 0;
    for (unsigned el : v) {
        sum += static_cast<std::uint64_t>(el);
    }
    return sum % 64;
}

ExitCode read_whole_file_binary(const std::string& path, std::string& data_out) {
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

ExitCode method_1_manual_parse(std::string_view buffer, std::vector<unsigned>& out) {
    out.clear();

    const size_t n = buffer.size();
    size_t i = 0;

    if (n > 0) {
        out.reserve(n);
    }

    while (i < n) {
        while (i < n && std::isspace(static_cast<unsigned char>(buffer[i])) != 0) {
            ++i;
        }
        if (i >= n) {
            break;
        }

        const size_t start = i;

        while (i < n) {
            const unsigned char c = static_cast<unsigned char>(buffer[i]);
            if (c < '0' || c > '9') {
                break;
            }
            ++i;
        }

        if (start == i) {
            return READ_ERROR;
        }

        unsigned value = 0;
        const char* first = buffer.data() + start;
        const char* last  = buffer.data() + i;

        auto res = std::from_chars(first, last, value);
        if (res.ec != std::errc() || res.ptr != last) {
            return READ_ERROR;
        }

        out.push_back(value);

        if (i < n && std::isspace(static_cast<unsigned char>(buffer[i])) == 0) {
            return READ_ERROR;
        }
    }

    return OK;
}

// Method 2: boost::split + std::from_chars
ExitCode method_2_boost_split_from_chars(std::string_view buffer, std::vector<unsigned>& out) {
    out.clear();

    std::string s(buffer);

    std::vector<std::string> tokens;
    if (!s.empty()) {
        tokens.reserve(s.size());
    }

    boost::split(tokens, s, boost::is_space(), boost::token_compress_on);

    out.reserve(tokens.size());

    for (const std::string& tok : tokens) {
        if (tok.empty()) {
            continue;
        }

        unsigned value = 0;
        const char* first = tok.data();
        const char* last = tok.data() + tok.size();

        auto res = std::from_chars(first, last, value);
        if (res.ec != std::errc() || res.ptr != last) {
            return READ_ERROR;
        }

        out.push_back(value);
    }

    return OK;
}

// Method 3: boost::split + boost::lexical_cast
ExitCode method_3_boost_split_lexical_cast(std::string_view buffer, std::vector<unsigned>& out) {
    out.clear();

    std::string s(buffer);

    std::vector<std::string> tokens;
    if (!s.empty()) {
        tokens.reserve(s.size());
    }

    boost::split(tokens, s, boost::is_space(), boost::token_compress_on);

    out.reserve(tokens.size());

    try {
        for (const std::string& tok : tokens) {
            if (tok.empty()) {
                continue;
            }
            const unsigned value = boost::lexical_cast<unsigned>(tok);
            out.push_back(value);
        }
    } catch (const boost::bad_lexical_cast&) {
        return READ_ERROR;
    }

    return OK;
}
