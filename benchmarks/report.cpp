#include "report_template.h"
#include "results.h"

#include <ctime>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <stdexcept>
#include <string_view>
#include <sys/utsname.h>

namespace {

void write_json_string(std::ostream &output, std::string_view text) {
    static constexpr char hex[] = "0123456789abcdef";
    output << '"';
    for (unsigned char character : text) {
        if (character == '"' || character == '\\') {
            output << '\\' << character;
        } else if (character < 32 || character == '<') {
            output << "\\u00" << hex[character >> 4] << hex[character & 15];
        } else {
            output << character;
        }
    }
    output << '"';
}

void write_json_rows(std::ostream &output, const ResultRows &rows) {
    output << '[';
    bool first_row = true;
    for (const auto &row : rows) {
        if (!first_row) {
            output << ',';
        }
        first_row = false;
        output << '{';
        bool first_column = true;
        for (const auto &[name, value] : row) {
            if (!first_column) {
                output << ',';
            }
            first_column = false;
            write_json_string(output, name);
            output << ':';
            write_json_string(output, value);
        }
        output << '}';
    }
    output << ']';
}

void write_report(std::ostream &output, const ResultRows &timings, const ResultRows &memory) {
    utsname environment{};
    std::string system = "unknown";
    if (uname(&environment) == 0) {
        system = std::string(environment.sysname) + " " + environment.release + " / " +
                 environment.machine;
    }

    auto now = std::time(nullptr);
    output << report_start << "{\"timings\":";
    write_json_rows(output, timings);
    output << ",\"memory\":";
    write_json_rows(output, memory);
    output << ",\"environment\":";
    write_json_string(output, system);
    output << ",\"generated\":\"";
    if (const auto *utc = std::gmtime(&now)) {
        output << std::put_time(utc, "%Y-%m-%dT%H:%M:%SZ");
    }
    output << "\"}" << report_end << '\n';
}

} // namespace

int main(int argc, char **argv) {
    constexpr char usage[] = "pointer_benchmark_report --timings CSV --memory CSV --output HTML";
    if (argc == 2 && std::string_view(argv[1]) == "--help") {
        std::cout << usage << '\n';
        return 0;
    }
    try {
        std::map<std::string, std::string> options;
        for (int index = 1; index < argc; ++index) {
            std::string name = argv[index];
            if (name != "--timings" && name != "--memory" && name != "--output") {
                throw std::invalid_argument("Unknown option: " + name);
            }
            if (++index == argc || std::string_view(argv[index]).empty()) {
                throw std::invalid_argument("Missing value for " + name);
            }
            if (!options.emplace(name, argv[index]).second) {
                throw std::invalid_argument("Duplicate option: " + name);
            }
        }
        if (options.size() != 3) {
            throw std::invalid_argument(usage);
        }
        const auto timings = read_results(options.at("--timings"), ResultKind::timing);
        const auto memory = read_results(options.at("--memory"), ResultKind::memory);
        std::ofstream output(options.at("--output"));
        if (!output) {
            throw std::runtime_error("Cannot open report: " + options.at("--output"));
        }
        write_report(output, timings, memory);
        output.close();
        if (!output) {
            throw std::runtime_error("Cannot write report: " + options.at("--output"));
        }
        std::cout << options.at("--output") << ": " << timings.size() << " timing rows, "
                  << memory.size() << " memory rows\n";
    } catch (const std::exception &error) {
        std::cerr << "Report failed: " << error.what() << '\n';
        return 1;
    }
}
