#include "perf_conv.h"
#include <charconv>
#include <cstdio>
#include <cstdlib>
#include <sstream>
#include <string>

ExitCode method_1_stringstream(const std::vector<std::string>& in, std::vector<unsigned>& out) {
    out = std::vector<unsigned>();
    out.reserve(in.size());

    for (const auto& el : in) {
        std::stringstream stream(el);
        unsigned x = 0;
        stream >> x;
        if (!stream) {
            return READ_ERROR;
        }
        out.push_back(x);
    }
    return OK;
}

ExitCode method_2_atoi(const std::vector<std::string>& in, std::vector<unsigned>& out) {
    out = std::vector<unsigned>();
    out.reserve(in.size());

    for (const auto& el : in) {
        auto x = static_cast<unsigned>(std::atoi(el.c_str()));
        out.push_back(x);
    }
    return OK;
}

ExitCode method_3_stod(const std::vector<std::string>& in, std::vector<unsigned>& out) {
    out = std::vector<unsigned>();
    out.reserve(in.size());

    try {
        for (const auto& el : in) {
            out.push_back(static_cast<unsigned>(std::stod(el)));
        }
    } catch (...) {
        return READ_ERROR;
    }
    return OK;
}

ExitCode method_4_from_chars(const std::vector<std::string>& in, std::vector<unsigned>& out) {
    out = std::vector<unsigned>();
    out.reserve(in.size());

    for (const auto& el : in) {
        unsigned x = 0;
        const char* first = el.data();
        const char* last  = el.data() + el.size();

        auto res = std::from_chars(first, last, x);
        if (res.ec != std::errc{} || res.ptr != last) {
            return READ_ERROR;
        }
        out.push_back(x);
    }
    return OK;
}

ExitCode method_5_sscanf(const std::vector<std::string>& in, std::vector<unsigned>& out) {
    out = std::vector<unsigned>();
    out.reserve(in.size());

    for (const auto& el : in) {
        unsigned x = 0;
        if (std::sscanf(el.c_str(), "%u", &x) != 1) {
            return READ_ERROR;
        }
        out.push_back(x);
    }
    return OK;
}

std::uint64_t sum_mod64(const std::vector<unsigned>& vec) {
    std::uint64_t sum = 0;
    for (unsigned el : vec) {
        sum += static_cast<std::uint64_t>(el);
    }
    return sum % 64;
}
