#include "results.h"

#include <charconv>
#include <cmath>
#include <fstream>
#include <locale>
#include <set>
#include <sstream>
#include <stdexcept>
#include <tuple>
#include <utility>

namespace {

std::vector<std::string> read_columns(std::string line) {
    if (!line.empty() && line.back() == '\r') {
        line.pop_back();
    }
    std::vector<std::string> columns;
    std::size_t first = 0;
    while (true) {
        std::size_t comma = line.find(',', first);
        columns.push_back(line.substr(first, comma - first));
        if (comma == std::string::npos) {
            return columns;
        }
        first = comma + 1;
    }
}

double read_duration(const std::string &text) {
    std::istringstream input(text);
    input.imbue(std::locale::classic());
    double value;
    if (!(input >> std::noskipws >> value) || !input.eof() || !std::isfinite(value) || value < 0) {
        throw std::runtime_error("Invalid duration: " + text);
    }
    return value;
}

void validate_measurements(const ResultRow &row, ResultKind kind) {
    if (kind == ResultKind::memory) {
        auto total = read_unsigned(row.at("total_requested_bytes"));
        auto peak = read_unsigned(row.at("peak_requested_bytes"));
        if (read_unsigned(row.at("live_after_cleanup")) != 0) {
            throw std::runtime_error("Allocation leak after cleanup");
        }
        if (peak > total) {
            throw std::runtime_error("Peak requested bytes exceed total");
        }
        read_unsigned(row.at("allocations"));
        read_unsigned(row.at("handle_bytes"));
        read_unsigned(row.at("handle_storage_bytes"));
        return;
    }

    double minimum = read_duration(row.at("min_ns"));
    double median = read_duration(row.at("median_ns"));
    double maximum = read_duration(row.at("max_ns"));
    if (minimum > median || median > maximum) {
        throw std::runtime_error("Timing samples are out of order");
    }
    read_duration(row.at("ns_per_operation"));
}

} // namespace

bool is_measured(const ResultRow &row) {
    const auto &status = row.at("status");
    return status == "ok" || status == "below_clock_resolution";
}

std::uint64_t read_unsigned(const std::string &text) {
    std::uint64_t value = 0;
    const char *end = text.data() + text.size();
    auto parsed = std::from_chars(text.data(), end, value);
    if (parsed.ec != std::errc{} || parsed.ptr != end) {
        throw std::runtime_error("Invalid unsigned integer: " + text);
    }
    return value;
}

ResultRows read_results(const std::filesystem::path &path, ResultKind kind) {
    std::ifstream input(path);
    if (!input) {
        throw std::runtime_error("Cannot open CSV: " + path.string());
    }
    std::string line;
    if (!std::getline(input, line)) {
        throw std::runtime_error("Empty CSV: " + path.string());
    }
    const auto header = read_columns(line);
    auto column_names = std::set<std::string>(header.begin(), header.end());
    auto required =
        std::vector<std::string>{"implementation", "operation", "count", "copies", "status"};
    if (kind == ResultKind::memory) {
        required.insert(required.end(),
                        {"allocations", "total_requested_bytes", "peak_requested_bytes",
                         "live_after_cleanup", "handle_bytes", "handle_storage_bytes"});
    } else {
        required.insert(required.end(),
                        {"repeats", "median_ns", "min_ns", "max_ns", "ns_per_operation"});
    }
    if (column_names.size() != header.size() || column_names.count("") != 0) {
        throw std::runtime_error("Invalid CSV header: " + path.string());
    }
    for (const auto &name : required) {
        if (column_names.count(name) == 0) {
            throw std::runtime_error(path.string() + ": missing CSV column " + name);
        }
    }

    ResultRows rows;
    std::set<std::tuple<std::string, std::string, std::uint64_t>> seen;
    std::size_t line_number = 1;
    while (std::getline(input, line)) {
        ++line_number;
        if (line.empty() || line == "\r") {
            continue;
        }
        try {
            auto columns = read_columns(line);
            if (columns.size() != header.size()) {
                throw std::runtime_error("Wrong number of CSV fields");
            }
            ResultRow row;
            for (std::size_t index = 0; index < header.size(); ++index) {
                row.emplace(header[index], std::move(columns[index]));
            }
            auto count = read_unsigned(row.at("count"));
            if (count == 0 ||
                !seen.emplace(row.at("implementation"), row.at("operation"), count).second) {
                throw std::runtime_error("Duplicate case or zero workload size");
            }
            if (is_measured(row)) {
                validate_measurements(row, kind);
            } else if (row.at("status") != "not_applicable" && row.at("status") != "batch_limit") {
                throw std::runtime_error("Unknown status: " + row.at("status"));
            }
            rows.push_back(std::move(row));
        } catch (const std::runtime_error &error) {
            throw std::runtime_error(path.string() + ":" + std::to_string(line_number) + ": " +
                                     error.what());
        }
    }

    if (input.bad() || rows.empty()) {
        throw std::runtime_error("Cannot read CSV results: " + path.string());
    }
    return rows;
}
