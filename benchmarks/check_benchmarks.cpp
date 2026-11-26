#include "results.h"

#include <algorithm>
#include <cerrno>
#include <cstdlib>
#include <fcntl.h>
#include <fstream>
#include <iostream>
#include <iterator>
#include <spawn.h>
#include <stdexcept>
#include <string_view>
#include <sys/wait.h>
#include <system_error>
#include <unistd.h>

extern char **environ;

namespace {

namespace fs = std::filesystem;

class TemporaryDirectory {
    fs::path folder;

  public:
    TemporaryDirectory() {
        auto pattern = (fs::temp_directory_path() / "pointer-benchmarks-XXXXXX").string();
        if (!mkdtemp(pattern.data())) {
            throw std::system_error(errno, std::generic_category(), "mkdtemp");
        }
        folder = pattern;
    }

    const fs::path &path() const { return folder; }

    ~TemporaryDirectory() {
        std::error_code ignored;
        fs::remove_all(folder, ignored);
    }
};

void require(bool condition, const std::string &message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

int run(const fs::path &binary, std::vector<std::string> arguments, bool quiet = false) {
    std::string executable = binary.string();
    std::vector<char *> argv{executable.data()};
    for (auto &argument : arguments) {
        argv.push_back(argument.data());
    }
    argv.push_back(nullptr);

    posix_spawn_file_actions_t actions;
    int error = posix_spawn_file_actions_init(&actions);
    if (error) {
        throw std::system_error(error, std::generic_category(), "posix_spawn_file_actions_init");
    }
    if (quiet) {
        error = posix_spawn_file_actions_addopen(&actions, STDERR_FILENO, "/dev/null", O_WRONLY, 0);
    }
    pid_t child;
    if (!error) {
        error = posix_spawn(&child, executable.c_str(), &actions, nullptr, argv.data(), environ);
    }
    posix_spawn_file_actions_destroy(&actions);
    if (error) {
        throw std::system_error(error, std::generic_category(), executable);
    }

    int status;
    while (waitpid(child, &status, 0) == -1) {
        if (errno != EINTR) {
            throw std::system_error(errno, std::generic_category(), "waitpid");
        }
    }
    require(WIFEXITED(status), executable + " terminated by signal");
    return WEXITSTATUS(status);
}

const ResultRow &find_case(const ResultRows &rows, std::string_view model,
                           std::string_view operation, const std::string &size) {
    auto found = std::find_if(rows.begin(), rows.end(), [&](const ResultRow &row) {
        return row.at("implementation") == model && row.at("operation") == operation &&
               row.at("count") == size;
    });
    if (found == rows.end()) {
        throw std::runtime_error("Missing case: " + std::string(model) + "/" +
                                 std::string(operation) + "/" + size);
    }
    return *found;
}

void check_timing(const ResultRows &timing, const std::string &size) {
    for (const char *model : {"raw", "smrt_ptr", "std_shared", "unique_ptr", "std_unique"}) {
        for (const char *operation :
             {"create_destroy", "batch_create", "batch_destroy", "move_construct",
              "move_assign_empty", "move_assign_replace", "get", "dereference", "arrow", "bool",
              "swap", "reset_new", "reset_empty", "upcast_move_construct"}) {
            require(is_measured(find_case(timing, model, operation, size)),
                    std::string(model) + "/" + operation + " should be measured");
        }
    }
    for (const char *model : {"raw_borrowed", "smrt_ptr", "std_shared"}) {
        require(is_measured(find_case(timing, model, "copy_construct", size)),
                std::string(model) + " should be copyable");
    }
    for (const char *model : {"unique_ptr", "std_unique"}) {
        require(find_case(timing, model, "copy_construct", size).at("status") == "not_applicable",
                std::string(model) + " should not be copyable");
    }
}

void check_memory(const ResultRows &memory, const std::string &size) {
    auto count = read_unsigned(size);
    for (std::string_view model :
         {"raw", "smrt_ptr", "std_shared", "std_make_shared", "unique_ptr", "std_unique"}) {
        const auto &row = find_case(memory, model, "object_batch", size);
        require(is_measured(row), std::string(model) + " object_batch should be measured");
        auto multiplier = model == "smrt_ptr" || model == "std_shared" ? 2 : 1;
        require(read_unsigned(row.at("allocations")) == multiplier * count,
                "Wrong allocation count for " + std::string(model));
        if (model == "raw" || model == "unique_ptr" || model == "std_unique") {
            require(read_unsigned(row.at("peak_requested_bytes")) == sizeof(std::uint64_t) * count,
                    "Wrong peak allocation size for " + std::string(model));
        }
    }
}

void check_invalid_options(const fs::path &binary) {
    const std::vector<std::vector<std::string>> invalid = {
        {"--sizes", "0"},         {"--sizes", "1,"},  {"--sizes", "1,1"}, {"--sizes", "-1"},
        {"--sizes", "100000001"}, {"--repeats", "0"}, {"--unknown", "1"}, {"--output"}};
    for (const auto &arguments : invalid) {
        require(run(binary, arguments, true) == 1,
                binary.filename().string() + " accepted invalid arguments starting with " +
                    arguments.front());
    }
}

} // namespace

int main(int argc, char **argv) {
    if (argc != 2) {
        std::cerr << "Usage: pointer_benchmark_check BUILD_DIRECTORY\n";
        return 1;
    }
    try {
        auto build = fs::absolute(argv[1]);
        auto timing_binary = build / "pointer_benchmarks";
        auto memory_binary = build / "pointer_memory_benchmarks";
        auto report_binary = build / "pointer_benchmark_report";

        TemporaryDirectory temporary;
        auto timing_path = (temporary.path() / "timing.csv").string();
        auto memory_path = (temporary.path() / "memory.csv").string();
        auto report_path = (temporary.path() / "report.html").string();
        require(run(timing_binary, {"--sizes", "1,23", "--copies", "3", "--repeats", "3",
                                    "--output", timing_path}) == 0,
                "Timing benchmark failed");
        require(run(memory_binary, {"--sizes", "1,23", "--copies", "3", "--repeats", "3",
                                    "--output", memory_path}) == 0,
                "Memory benchmark failed");
        auto timing = read_results(timing_path, ResultKind::timing);
        auto memory = read_results(memory_path, ResultKind::memory);
        for (const std::string size : {"1", "23"}) {
            check_timing(timing, size);
            check_memory(memory, size);
        }

        require(run(report_binary, {"--timings", timing_path, "--memory", memory_path, "--output",
                                    report_path}) == 0,
                "Report generation failed");
        std::ifstream report(report_path);
        require(report.is_open(), "Report HTML missing");
        const std::string html{std::istreambuf_iterator<char>(report), {}};
        require(html.find("<svg") != std::string::npos &&
                    html.find("id=\"measurements\"") != std::string::npos,
                "Report HTML missing charts or measurements");

        check_invalid_options(timing_binary);
        check_invalid_options(memory_binary);
        require(run(timing_binary, {"--sizes", "23", "--max-batch", "1", "--repeats", "1",
                                    "--output", timing_path}) == 0,
                "Batch limit benchmark failed");
        auto limited = read_results(timing_path, ResultKind::timing);
        require(find_case(limited, "smrt_ptr", "batch_create", "23").at("status") == "batch_limit",
                "Batch creation must respect the batch limit");
        require(is_measured(find_case(limited, "smrt_ptr", "get", "23")),
                "Streaming get must run above the batch limit");

        std::cout << "Benchmark matrix and memory accounting checked: " << timing.size() << " + "
                  << memory.size() << " rows\n";
    } catch (const std::exception &error) {
        std::cerr << "Benchmark check failed: " << error.what() << '\n';
        return 1;
    }
}
