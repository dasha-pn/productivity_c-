#ifndef PERF_CONV_H
#define PERF_CONV_H

#include "perf_io.h"  // ExitCode, OK/READ_ERROR/etc.

#include <cstdint>
#include <string>
#include <vector>

ExitCode method_1_stringstream(const std::vector<std::string>& in, std::vector<unsigned>& out);
ExitCode method_2_atoi(const std::vector<std::string>& in, std::vector<unsigned>& out);
ExitCode method_3_stod(const std::vector<std::string>& in, std::vector<unsigned>& out);
ExitCode method_4_from_chars(const std::vector<std::string>& in, std::vector<unsigned>& out);
ExitCode method_5_sscanf(const std::vector<std::string>& in, std::vector<unsigned>& out);

std::uint64_t sum_mod64(const std::vector<unsigned>& vec);

#endif
