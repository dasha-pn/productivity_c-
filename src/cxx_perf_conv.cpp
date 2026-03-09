#include "timer.h"
#include "perf_io.h"
#include "perf_conv.h"

#include <cstdint>
#include <iostream>
#include <string>
#include <vector>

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

    std::vector<unsigned> out;

    const auto start = get_current_time_fenced();

    switch (method) {
        case 1:
            rc = method_1_stringstream(data, out);
            break;
        case 2:
            rc = method_2_atoi(data, out);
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
