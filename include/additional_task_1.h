#include <cstdint>
#include <string>
#include <vector>

#include "perf_io.h"

std::uint64_t sum_mod_64(const std::vector<unsigned>& v);

ExitCode read_whole_file_binary(const std::string& path, std::string& data_out);

ExitCode method_1_manual_parse(std::string_view buffer, std::vector<unsigned>& out);
ExitCode method_2_boost_split_from_chars(std::string_view buffer, std::vector<unsigned>& out);
ExitCode method_3_boost_split_lexical_cast(std::string_view buffer, std::vector<unsigned>& out);
