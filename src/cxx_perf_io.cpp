#include "timer.h"
#include "perf_io.h"
#include "perf_io_additional_4.h"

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

    const auto start = get_current_time_fenced();

    ExitCode rc = OK;

    switch (method) {
        case 1:
            rc = method_1_idiom(path, data);
            break;
        case 2:
            rc = method_2_single_op(path, data);
            break;
        case 3:
            rc = method_3_single(path, data);
            break;
        case 4:
            rc = method_4_solution(path, data);
            break;
        case 5:
            rc = method_5_iter(path, data);
            break;

            // additional task 4
        case 6:
            rc = method_6_buffered(path, data);
            break;
        case 7:
            rc = method_7_c_file(path, data);
            break;
        case 8:
            rc = method_8_getline(path, data);
            break;

        default:
            return BAD_METHOD;
    }

    const auto finish = get_current_time_fenced();

    if (rc != OK) {
        return rc;
    }

    const long long time_ms = to_ms(finish - start);
    const std::uint64_t control = total_chars(data);

    std::cout << time_ms << "\n" << control << "\n";
    if (!std::cout.good()) {
        return WRITE_ERROR;
    }

    return OK;
}
