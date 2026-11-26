#pragma once

#include <algorithm>
#include <cstddef>
#include <stdexcept>
#include <string>
#include <vector>

struct BenchmarkOptions {
    std::vector<std::size_t> sizes = {1, 1000, 100000};
    std::size_t repeats = 7;
    std::size_t copies = 10;
    std::size_t max_batch = 1000000;
    std::string output;
    bool help = false;
};

inline std::size_t parse_number(const std::string &text, std::size_t limit) {
    std::size_t value = 0;
    if (text.empty()) {
        throw std::invalid_argument("Empty number");
    }
    for (char digit : text) {
        if (digit < '0' || digit > '9' || value > (limit - (digit - '0')) / 10) {
            throw std::invalid_argument("Invalid number or value exceeds limit: " + text);
        }
        value = value * 10 + (digit - '0');
    }
    if (value == 0 || value > limit) {
        throw std::invalid_argument("Value must be positive and within limit: " + text);
    }
    return value;
}

inline BenchmarkOptions parse_options(int argc, char **argv) {
    BenchmarkOptions options;
    for (int index = 1; index < argc; index++) {
        std::string name = argv[index];
        if (name == "--help") {
            options.help = true;
            continue;
        }
        if (++index == argc) {
            throw std::invalid_argument("Missing value for " + name);
        }
        std::string value = argv[index];
        if (name == "--sizes") {
            options.sizes.clear();
            std::size_t start = 0;
            do {
                std::size_t end = value.find(',', start);
                std::size_t size = parse_number(value.substr(start, end - start), 100000000);
                if (std::find(options.sizes.begin(), options.sizes.end(), size) !=
                    options.sizes.end()) {
                    throw std::invalid_argument("Duplicate workload size");
                }
                options.sizes.push_back(size);
                if (end == std::string::npos) {
                    break;
                }
                start = end + 1;
            } while (true);
        } else if (name == "--repeats") {
            options.repeats = parse_number(value, 31);
        } else if (name == "--copies") {
            options.copies = parse_number(value, 1000);
        } else if (name == "--max-batch") {
            options.max_batch = parse_number(value, 100000000);
        } else if (name == "--output") {
            options.output = value;
        } else {
            throw std::invalid_argument("Unknown option: " + name);
        }
    }
    return options;
}
