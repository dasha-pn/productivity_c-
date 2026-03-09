#ifndef IO_METHODS_H
#define IO_METHODS_H

#include <cstdint>
#include <string>
#include <vector>

enum ExitCode : int {
    OK = 0,
    BAD_ARGS = 1,
    BAD_METHOD = 2,
    CANT_OPEN_INPUT = 3,
    CANT_OPEN_OUTPUT = 4,
    READ_ERROR = 5,
    WRITE_ERROR = 6,
    OTHER_ERROR = 64
};

bool parse_method_number(const char* input, unsigned& output);

std::uint64_t total_chars(const std::vector<std::string>& vec);

ExitCode method_1_idiom(const std::string& path, std::vector<std::string>& output);
ExitCode method_2_single_op(const std::string& path, std::vector<std::string>& output);
ExitCode method_3_single(const std::string& path, std::vector<std::string>& output);
ExitCode method_4_solution(const std::string& path, std::vector<std::string>& output);
ExitCode method_5_iter(const std::string& path, std::vector<std::string>& output);

#endif