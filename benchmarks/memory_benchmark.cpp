#include "options.h"
#include "smrt_ptr.h"
#include "unique_ptr.h"

#include <cstddef>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <limits>
#include <memory>
#include <new>
#include <type_traits>
#include <vector>

// Replacement allocation is linked into this executable only, never into the timing program.
struct alignas(std::max_align_t) AllocationHeader {
    std::size_t size;
    bool tracked;
};

struct AllocationStats {
    std::size_t allocations = 0;
    std::size_t live = 0;
    std::size_t peak = 0;
    std::size_t total = 0;
};

static bool tracking = false;
static AllocationStats stats;

void *operator new(std::size_t size) {
    if (size > std::numeric_limits<std::size_t>::max() - sizeof(AllocationHeader)) {
        throw std::bad_alloc();
    }
    auto *header = static_cast<AllocationHeader *>(
        std::malloc(sizeof(AllocationHeader) + (size == 0 ? 1 : size)));
    if (header == nullptr) {
        throw std::bad_alloc();
    }
    header->size = size;
    header->tracked = tracking;
    if (tracking) {
        stats.allocations++;
        stats.total += size;
        stats.live += size;
        if (stats.live > stats.peak) {
            stats.peak = stats.live;
        }
    }
    return header + 1;
}

void operator delete(void *pointer) noexcept {
    if (pointer != nullptr) {
        auto *header = static_cast<AllocationHeader *>(pointer) - 1;
        if (header->tracked) {
            stats.live -= header->size;
        }
        std::free(header);
    }
}

void operator delete(void *pointer, std::size_t) noexcept { ::operator delete(pointer); }
template <class P> void clear_memory_pointer(P &pointer) {
    if constexpr (std::is_pointer<P>::value) {
        delete pointer;
        pointer = nullptr;
    } else {
        pointer.reset();
    }
}

class MemoryResults {
  private:
    const BenchmarkOptions &options;
    std::ostream &output;

  public:
    MemoryResults(const BenchmarkOptions &options, std::ostream &output)
        : options(options), output(output) {
        output
            << "implementation,operation,count,copies,handle_bytes,handle_storage_bytes,"
               "allocations,total_requested_bytes,peak_requested_bytes,live_after_cleanup,status\n";
    }

    void skipped(const std::string &name, const std::string &operation, std::size_t count,
                 std::size_t handle_bytes, const char *reason) {
        output << name << ',' << operation << ',' << count << ',' << options.copies << ','
               << handle_bytes << ",,,,,," << reason << '\n';
    }

    template <class Work, class Cleanup>
    void measure(const std::string &name, const std::string &operation, std::size_t count,
                 std::size_t handle_bytes, std::size_t handle_count, Work work, Cleanup cleanup) {
        stats = {};
        tracking = true;
        try {
            work();
        } catch (...) {
            cleanup();
            tracking = false;
            throw;
        }
        cleanup();
        tracking = false;
        AllocationStats result = stats;
        if (result.live != 0) {
            throw std::runtime_error("Owned allocations remain after cleanup");
        }
        output << name << ',' << operation << ',' << count << ',' << options.copies << ','
               << handle_bytes << ',' << handle_count * handle_bytes << ',' << result.allocations
               << ',' << result.total << ',' << result.peak << ',' << result.live << ",ok\n";
    }
};

template <class P, class Factory>
void run_memory_batch(MemoryResults &results, const BenchmarkOptions &options,
                      const std::string &name, std::size_t count, Factory make) {
    if (count > options.max_batch) {
        results.skipped(name, "object_batch", count, sizeof(P), "batch_limit");
        return;
    }
    // Container storage is outside tracking and is reported separately, not hidden in object bytes.
    std::vector<P> owners(count);
    results.measure(
        name, "object_batch", count, sizeof(P), count,
        [&] {
            for (P &owner : owners) {
                owner = make();
            }
        },
        [&] {
            for (P &owner : owners) {
                clear_memory_pointer(owner);
            }
        });
}

template <class P, class Factory>
void run_memory_fanout(MemoryResults &results, const BenchmarkOptions &options,
                       const std::string &name, std::size_t count, Factory make) {
    if constexpr (!std::is_copy_constructible<P>::value) {
        results.skipped(name, "fanout", count, sizeof(P), "not_applicable");
    } else {
        if (count > options.max_batch / options.copies) {
            results.skipped(name, "fanout", count, sizeof(P), "batch_limit");
            return;
        }
        std::size_t copies = count * options.copies;
        std::vector<P> handles(copies);
        P owner{};
        results.measure(
            name == "raw" ? "raw_borrowed" : name, "fanout", count, sizeof(P), copies + 1,
            [&] {
                owner = make();
                for (P &handle : handles) {
                    handle = owner;
                }
            },
            [&] {
                for (P &handle : handles) {
                    if constexpr (std::is_pointer<P>::value) {
                        handle = nullptr;
                    } else {
                        handle.reset();
                    }
                }
                clear_memory_pointer(owner);
            });
    }
}

int main(int argc, char **argv) {
    try {
        BenchmarkOptions options = parse_options(argc, argv);
        if (options.help) {
            std::cout << "pointer_memory_benchmarks [--sizes 1,1000,100000] [--copies 10] "
                         "[--max-batch 1000000] [--output memory.csv]\n";
            return 0;
        }
        std::ofstream file;
        if (!options.output.empty()) {
            file.open(options.output);
            if (!file) {
                throw std::runtime_error("Cannot open output file");
            }
        }
        MemoryResults results(options, options.output.empty() ? std::cout : file);
        for (std::size_t count : options.sizes) {
            auto raw = [] { return new std::uint64_t(42); };
            auto shared = [] { return SmrtPtr<std::uint64_t>(new std::uint64_t(42)); };
            auto standard = [] { return std::shared_ptr<std::uint64_t>(new std::uint64_t(42)); };
            auto combined = [] { return std::make_shared<std::uint64_t>(42); };
            auto unique = [] { return UniquePtr<std::uint64_t>(new std::uint64_t(42)); };
            auto std_unique = [] { return std::make_unique<std::uint64_t>(42); };
            run_memory_batch<std::uint64_t *>(results, options, "raw", count, raw);
            run_memory_batch<SmrtPtr<std::uint64_t>>(results, options, "smrt_ptr", count, shared);
            run_memory_batch<std::shared_ptr<std::uint64_t>>(results, options, "std_shared", count,
                                                             standard);
            run_memory_batch<std::shared_ptr<std::uint64_t>>(results, options, "std_make_shared",
                                                             count, combined);
            run_memory_batch<UniquePtr<std::uint64_t>>(results, options, "unique_ptr", count,
                                                       unique);
            run_memory_batch<std::unique_ptr<std::uint64_t>>(results, options, "std_unique", count,
                                                             std_unique);
            run_memory_fanout<std::uint64_t *>(results, options, "raw", count, raw);
            run_memory_fanout<SmrtPtr<std::uint64_t>>(results, options, "smrt_ptr", count, shared);
            run_memory_fanout<std::shared_ptr<std::uint64_t>>(results, options, "std_shared", count,
                                                              standard);
            run_memory_fanout<std::shared_ptr<std::uint64_t>>(results, options, "std_make_shared",
                                                              count, combined);
            run_memory_fanout<UniquePtr<std::uint64_t>>(results, options, "unique_ptr", count,
                                                        unique);
            run_memory_fanout<std::unique_ptr<std::uint64_t>>(results, options, "std_unique", count,
                                                              std_unique);
        }
        if (file.is_open()) {
            file.flush();
            if (!file) {
                throw std::runtime_error("Failed to write benchmark output");
            }
        }
        return 0;
    } catch (const std::exception &error) {
        tracking = false;
        std::cerr << "Memory benchmark failed: " << error.what() << '\n';
        return 1;
    }
}
