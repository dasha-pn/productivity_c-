#ifndef IO_EXTRA_METHODS_H
#define IO_EXTRA_METHODS_H

#include "perf_io.h"
#include <string>
#include <vector>

ExitCode method_6_buffered(const std::string& path, std::vector<std::string>& output);
ExitCode method_7_c_file(const std::string& path, std::vector<std::string>& output);
ExitCode method_8_getline(const std::string& path, std::vector<std::string>& output);

#endif