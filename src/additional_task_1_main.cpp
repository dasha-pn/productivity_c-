#include "additional_task_1.h"
#include "timer.h"
#include "perf_io.h"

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

    std::string buffer;
    ExitCode rc = read_whole_file_binary(path, buffer);
    if (rc != OK) {
        return rc;
    }

    std::vector<unsigned> nums;

    const auto start = get_current_time_fenced();

    switch (method) {
        case 1:
            rc = method_1_manual_parse(std::string_view(buffer), nums);
            break;
        case 2:
            rc = method_2_boost_split_from_chars(std::string_view(buffer), nums);
            break;
        case 3:
            rc = method_3_boost_split_lexical_cast(std::string_view(buffer), nums);
            break;
        default:
            return BAD_METHOD;
    }

    const auto finish = get_current_time_fenced();

    if (rc != OK) {
        return rc;
    }

    const long long time_ms = to_ms(finish - start);
    const std::uint64_t control = sum_mod_64(nums);

    std::cout << time_ms << "\n" << control << "\n";
    if (!std::cout.good()) {
        return WRITE_ERROR;
    }
    return OK;
}
