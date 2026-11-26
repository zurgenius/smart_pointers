#pragma once

#include <cstdint>
#include <filesystem>
#include <map>
#include <string>
#include <vector>

enum class ResultKind { timing, memory };

using ResultRow = std::map<std::string, std::string>;
using ResultRows = std::vector<ResultRow>;

bool is_measured(const ResultRow &row);
std::uint64_t read_unsigned(const std::string &text);
ResultRows read_results(const std::filesystem::path &path, ResultKind kind);
