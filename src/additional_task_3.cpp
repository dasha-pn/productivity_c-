#include "perf_conv.h"
#include  "timer.h"

#include <cerrno>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <sstream>
#include <vector>
#include <cstdint>
#include <iostream>

ExitCode method_1_stringstream(const std::vector<std::string>& in, std::vector<double>& out) {
    out = std::vector<double>();
    out.reserve(in.size());

    for (const auto& el : in) {
        std::stringstream stream(el);
        double x = 0.0;
        stream >> x;
        if (!stream) {
            return READ_ERROR;
        }
        out.push_back(x);
    }
    return OK;
}

ExitCode method_2_strtod(const std::vector<std::string>& in, std::vector<double>& out) {
    out = std::vector<double>();
    out.reserve(in.size());

    for (const auto& el : in) {
        const char* s = el.c_str();
        char* end = nullptr;

        errno = 0;
        double x = std::strtod(s, &end);

        if (end == s || end != s + el.size() || errno == ERANGE) {
            return READ_ERROR;
        }
        out.push_back(x);
    }
    return OK;
}

ExitCode method_3_stod(const std::vector<std::string>& in, std::vector<double>& out) {
    out = std::vector<double>();
    out.reserve(in.size());

    try {
        for (const auto& el : in) {
            out.push_back(std::stod(el));
        }
    } catch (...) {
        return READ_ERROR;
    }
    return OK;
}

ExitCode method_4_from_chars(const std::vector<std::string>&,
                             std::vector<double>&) {
    // std::from_chars for double is not supported
    // by this standard library implementation
    return READ_ERROR;
}

ExitCode method_5_sscanf(const std::vector<std::string>& in, std::vector<double>& out) {
    out = std::vector<double>();
    out.reserve(in.size());

    for (const auto& el : in) {
        double x = 0.0;
        if (std::sscanf(el.c_str(), "%lf", &x) != 1) {
            return READ_ERROR;
        }
        out.push_back(x);
    }
    return OK;
}

std::uint64_t sum_mod64(const std::vector<double>& vec) {
    std::uint64_t sum = 0;
    for (double el : vec) {
        const auto scaled = static_cast<long long>(std::llround(el * 1'000'000.0));
        sum += static_cast<std::uint64_t>(scaled);
    }
    return sum % 64;
}

int main(const int argc, char** argv) {
    if (argc != 3) {
        return BAD_ARGS;
    }

    const std::string path = argv[1];

    unsigned method = 0;
    if (!parse_method_number(argv[2], method)) {
        return BAD_ARGS;
    }

    std::vector<std::string> data;
    ExitCode rc = method_4_solution(path, data);
    if (rc != OK) {
        return rc;
    }

    std::vector<double> out;

    const auto start = get_current_time_fenced();

    switch (method) {
        case 1:
            rc = method_1_stringstream(data, out);
            break;
        case 2:
            rc = method_2_strtod(data, out);
            break;
        case 3:
            rc = method_3_stod(data, out);
            break;
        case 4:
            rc = method_4_from_chars(data, out);
            break;
        case 5:
            rc = method_5_sscanf(data, out);
            break;
        default:
            return BAD_METHOD;
    }

    const auto finish = get_current_time_fenced();

    if (rc != OK) {
        return rc;
    }

    const long long time_ms = to_ms(finish - start);
    const std::uint64_t control = sum_mod64(out);

    std::cout << time_ms << "\n" << control << "\n";
    if (!std::cout.good()) {
        return WRITE_ERROR;
    }

    return OK;
}
