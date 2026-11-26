#include "consumer.h"
#include "options.h"
#include "smrt_ptr.h"
#include "unique_ptr.h"

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <memory>
#include <new>
#include <type_traits>
#include <utility>
#include <vector>

struct BenchmarkObject {
    std::uint64_t value = 42;
};

template <class P> auto raw_address(const P &pointer) {
    if constexpr (std::is_pointer<P>::value) {
        return pointer;
    } else {
        return pointer.get();
    }
}

template <class P> void clear_pointer(P &pointer) {
    if constexpr (std::is_pointer<P>::value) {
        delete pointer;
        pointer = nullptr;
    } else {
        pointer.reset();
    }
}

template <class P> void replace_pointer(P &pointer, BenchmarkObject *replacement) {
    if constexpr (std::is_pointer<P>::value) {
        delete pointer;
        pointer = replacement;
    } else {
        pointer.reset(replacement);
    }
}

template <class P> class PointerStorage {
  private:
    using Slot = std::aligned_storage_t<sizeof(P), alignof(P)>;
    std::vector<Slot> slots;
    std::size_t count = 0;
    bool owns_raw;

  public:
    PointerStorage(std::size_t capacity, bool owns_raw) : slots(capacity), owns_raw(owns_raw) {}
    PointerStorage(const PointerStorage &) = delete;
    PointerStorage &operator=(const PointerStorage &) = delete;

    template <class U> void append(U &&value) {
        new (&slots[count]) P(std::forward<U>(value));
        count++;
    }

    P &get(std::size_t index) { return *std::launder(reinterpret_cast<P *>(&slots[index])); }

    void clear() {
        for (std::size_t index = 0; index < count; index++) {
            P &pointer = get(index);
            if constexpr (std::is_pointer<P>::value) {
                if (owns_raw) {
                    clear_pointer(pointer);
                }
            }
            pointer.~P();
        }
        count = 0;
    }

    ~PointerStorage() { clear(); }
};

class TimingResults {
  private:
    const BenchmarkOptions &options;
    std::ostream &output;

  public:
    TimingResults(const BenchmarkOptions &options, std::ostream &output)
        : options(options), output(output) {
        output << "implementation,operation,count,copies,repeats,median_ns,min_ns,max_ns,"
                  "ns_per_operation,status\n";
        output << std::fixed << std::setprecision(3);
    }

    void skipped(const std::string &name, const std::string &operation, std::size_t count,
                 const std::string &reason) {
        output << name << ',' << operation << ',' << count << ',' << options.copies << ','
               << options.repeats << ",,,,," << reason << '\n';
    }

    template <class Setup, class Work, class Cleanup>
    void measure(const std::string &name, const std::string &operation, std::size_t count,
                 Setup setup, Work work, Cleanup cleanup) {
        std::vector<double> samples;
        samples.reserve(options.repeats);
        for (std::size_t repeat = 0; repeat <= options.repeats; repeat++) {
            setup();
            auto start = std::chrono::steady_clock::now();
            try {
                work();
            } catch (...) {
                cleanup();
                throw;
            }
            auto end = std::chrono::steady_clock::now();
            cleanup();
            if (repeat != 0) {
                samples.push_back(std::chrono::duration<double, std::nano>(end - start).count());
            }
        }
        std::sort(samples.begin(), samples.end());
        double median = (samples[samples.size() / 2] + samples[(samples.size() - 1) / 2]) / 2;
        output << name << ',' << operation << ',' << count << ',' << options.copies << ','
               << options.repeats << ',' << median << ',' << samples.front() << ','
               << samples.back() << ',' << median / count << ','
               << (median == 0 ? "below_clock_resolution" : "ok") << '\n';
    }
};

template <class P, class Factory>
void run_creation(TimingResults &results, const BenchmarkOptions &options, const std::string &name,
                  std::size_t count, Factory make) {
    results.measure(
        name, "create_destroy", count, [] {},
        [&] {
            for (std::size_t index = 0; index < count; index++) {
                P pointer = make();
                keep_value(pointer);
                clear_pointer(pointer);
            }
        },
        [] {});

    if (count > options.max_batch) {
        results.skipped(name, "batch_create", count, "batch_limit");
        results.skipped(name, "batch_destroy", count, "batch_limit");
        return;
    }
    PointerStorage<P> pointers(count, true);
    auto fill = [&] {
        for (std::size_t index = 0; index < count; index++) {
            pointers.append(make());
            keep_value(pointers.get(index));
        }
    };
    results.measure(name, "batch_create", count, [] {}, fill, [&] { pointers.clear(); });
    results.measure(name, "batch_destroy", count, fill, [&] { pointers.clear(); }, [] {});
}

template <class P, class Factory>
void run_copies(TimingResults &results, const BenchmarkOptions &options, const std::string &name,
                std::size_t count, Factory make) {
    if constexpr (!std::is_copy_constructible<P>::value) {
        for (const char *operation : {"copy_construct", "copy_assign_empty", "copy_assign_replace",
                                      "copy_fanout_destroy"}) {
            results.skipped(name, operation, count, "not_applicable");
        }
    } else {
        const std::string copy_name = name == "raw" ? "raw_borrowed" : name;
        if (count > options.max_batch) {
            for (const char *operation :
                 {"copy_construct", "copy_assign_empty", "copy_assign_replace"}) {
                results.skipped(copy_name, operation, count, "batch_limit");
            }
        } else {
            P source = make();
            PointerStorage<P> copies(count, false);
            results.measure(
                copy_name, "copy_construct", count, [] {},
                [&] {
                    for (std::size_t index = 0; index < count; index++) {
                        copies.append(source);
                        keep_value(copies.get(index));
                    }
                },
                [&] { copies.clear(); });

            std::vector<P> targets(count);
            auto cleanup = [&] {
                for (P &target : targets) {
                    if constexpr (std::is_pointer<P>::value) {
                        target = nullptr;
                    } else {
                        target.reset();
                    }
                }
            };
            auto assign = [&] {
                for (P &target : targets) {
                    target = source;
                    keep_value(target);
                }
            };
            results.measure(copy_name, "copy_assign_empty", count, [] {}, assign, cleanup);
            if constexpr (!std::is_pointer<P>::value) {
                results.measure(
                    name, "copy_assign_replace", count,
                    [&] {
                        for (P &target : targets) {
                            target = make();
                            keep_value(target);
                        }
                    },
                    assign, cleanup);
            } else {
                results.measure(
                    copy_name, "copy_assign_replace", count,
                    [&] {
                        for (P &target : targets) {
                            target = make();
                            keep_value(target);
                        }
                    },
                    [&] {
                        for (P &target : targets) {
                            clear_pointer(target);
                            target = source;
                            keep_value(target);
                        }
                    },
                    cleanup);
            }
            clear_pointer(source);
        }

        PointerStorage<P> copies(options.copies, false);
        results.measure(
            copy_name, "copy_fanout_destroy", count, [] {},
            [&] {
                for (std::size_t index = 0; index < count; index++) {
                    P source = make();
                    for (std::size_t copy = 0; copy < options.copies; copy++) {
                        copies.append(source);
                        keep_value(copies.get(copy));
                    }
                    copies.clear();
                    clear_pointer(source);
                }
            },
            [] {});
    }
}

template <class P, class Factory>
void run_moves(TimingResults &results, const BenchmarkOptions &options, const std::string &name,
               std::size_t count, Factory make) {
    if (count > options.max_batch) {
        for (const char *operation : {"move_construct", "move_assign_empty", "move_assign_replace",
                                      "reset_empty", "release"}) {
            results.skipped(name, operation, count, "batch_limit");
        }
        return;
    }
    PointerStorage<P> sources(count, true);
    PointerStorage<P> targets(count, true);
    auto fill = [&] {
        for (std::size_t index = 0; index < count; index++) {
            sources.append(make());
            keep_value(sources.get(index));
        }
    };
    auto cleanup = [&] {
        sources.clear();
        targets.clear();
    };
    results.measure(
        name, "move_construct", count, fill,
        [&] {
            for (std::size_t index = 0; index < count; index++) {
                P &source = sources.get(index);
                if constexpr (std::is_pointer<P>::value) {
                    targets.append(std::exchange(source, nullptr));
                } else {
                    targets.append(std::move(source));
                }
                keep_value(targets.get(index));
            }
        },
        cleanup);

    for (bool replace : {false, true}) {
        results.measure(
            name, replace ? "move_assign_replace" : "move_assign_empty", count,
            [&] {
                fill();
                for (std::size_t index = 0; index < count; index++) {
                    targets.append(replace ? make() : P{});
                    keep_value(targets.get(index));
                }
            },
            [&] {
                for (std::size_t index = 0; index < count; index++) {
                    P &target = targets.get(index);
                    P &source = sources.get(index);
                    if constexpr (std::is_pointer<P>::value) {
                        clear_pointer(target);
                        target = std::exchange(source, nullptr);
                    } else {
                        target = std::move(source);
                    }
                    keep_value(target);
                }
            },
            cleanup);
    }
    results.measure(
        name, "reset_empty", count, fill,
        [&] {
            for (std::size_t index = 0; index < count; index++) {
                clear_pointer(sources.get(index));
                keep_value(sources.get(index));
            }
        },
        cleanup);

    if constexpr (std::is_pointer<P>::value || !std::is_copy_constructible<P>::value) {
        using Raw = decltype(raw_address(std::declval<P>()));
        std::vector<Raw> released(count, nullptr);
        results.measure(
            name, "release", count, fill,
            [&] {
                for (std::size_t index = 0; index < count; index++) {
                    if constexpr (std::is_pointer<P>::value) {
                        released[index] = std::exchange(sources.get(index), nullptr);
                    } else {
                        released[index] = sources.get(index).release();
                    }
                    keep_value(released[index]);
                }
            },
            [&] {
                for (Raw &pointer : released) {
                    delete pointer;
                    pointer = nullptr;
                }
                cleanup();
            });
    } else {
        results.skipped(name, "release", count, "not_applicable");
    }
}

template <class P, class Factory>
void run_access(TimingResults &results, const std::string &name, std::size_t count, Factory make) {
    P pointer = make();
    P other = make();
    for (const std::string operation :
         {"get", "dereference", "arrow", "bool", "swap", "use_count"}) {
        if (operation == "use_count" &&
            (std::is_pointer<P>::value || !std::is_copy_constructible<P>::value)) {
            results.skipped(name, operation, count, "not_applicable");
            continue;
        }
        // Select the operation outside the measured loop; no string dispatch per iteration.
        auto access = [&](auto read) {
            results.measure(
                name, operation, count, [] {},
                [&] {
                    std::uint64_t sum = 0;
                    for (std::size_t index = 0; index < count; index++) {
                        keep_value(pointer);
                        sum += read();
                    }
                    consume_result(sum);
                },
                [] {});
        };
        if (operation == "get") {
            access([&] { return reinterpret_cast<std::uintptr_t>(raw_address(pointer)); });
        } else if (operation == "dereference") {
            access([&] { return (*pointer).value; });
        } else if (operation == "arrow") {
            access([&] { return pointer->value; });
        } else if (operation == "bool") {
            access([&] { return static_cast<bool>(pointer); });
        } else if (operation == "swap") {
            access([&] {
                if constexpr (std::is_pointer<P>::value) {
                    std::swap(pointer, other);
                } else {
                    pointer.swap(other);
                }
                keep_value(other);
                return std::uint64_t{0};
            });
        } else if constexpr (!std::is_pointer<P>::value && std::is_copy_constructible<P>::value) {
            access([&] { return pointer.use_count(); });
        }
    }
    clear_pointer(other);
    clear_pointer(pointer);

    results.measure(
        name, "empty_construct_destroy", count, [] {},
        [&] {
            for (std::size_t index = 0; index < count; index++) {
                P empty{};
                keep_value(empty);
            }
        },
        [] {});

    results.measure(
        name, "reset_new", count, [&] { pointer = make(); },
        [&] {
            for (std::size_t index = 0; index < count; index++) {
                replace_pointer(pointer, new BenchmarkObject());
                keep_value(pointer);
            }
        },
        [&] { clear_pointer(pointer); });

    if constexpr (std::is_same<P, SmrtPtr<BenchmarkObject>>::value ||
                  std::is_same<P, UniquePtr<BenchmarkObject>>::value) {
        results.measure(
            name, "reset_current_guard", count, [&] { pointer = make(); },
            [&] {
                for (std::size_t index = 0; index < count; index++) {
                    keep_value(pointer);
                    pointer.reset(pointer.get());
                }
            },
            [&] { clear_pointer(pointer); });
    } else {
        results.skipped(name, "reset_current_guard", count, "not_applicable");
    }
}

template <class P, class Factory>
void run_type(TimingResults &results, const BenchmarkOptions &options, const std::string &name,
              std::size_t count, Factory make) {
    run_creation<P>(results, options, name, count, make);
    run_copies<P>(results, options, name, count, make);
    run_moves<P>(results, options, name, count, make);
    run_access<P>(results, name, count, make);
}

struct BenchmarkBase {
    std::uint64_t value = 42;
    virtual ~BenchmarkBase() = default;
};
struct BenchmarkDerived : BenchmarkBase {};

template <class D, class B>
void run_upcast(TimingResults &results, const BenchmarkOptions &options, const std::string &name,
                std::size_t count) {
    D source(new BenchmarkDerived());
    if constexpr (std::is_copy_constructible<D>::value) {
        results.measure(
            name == "raw" ? "raw_borrowed" : name, "upcast_copy_destroy", count, [] {},
            [&] {
                for (std::size_t index = 0; index < count; index++) {
                    B base(source);
                    keep_value(base);
                }
            },
            [] {});
    } else {
        results.skipped(name, "upcast_copy_destroy", count, "not_applicable");
    }
    // Reversible move assignments: two transfers per iteration, with no allocation.
    B first;
    if constexpr (std::is_pointer<D>::value) {
        first = std::exchange(source, nullptr);
    } else {
        first = std::move(source);
    }
    B second{};
    results.measure(
        name, "base_move_roundtrip", count, [] {},
        [&] {
            for (std::size_t index = 0; index < count; index++) {
                if constexpr (std::is_pointer<B>::value) {
                    second = std::exchange(first, nullptr);
                    keep_value(second);
                    first = std::exchange(second, nullptr);
                } else {
                    second = std::move(first);
                    keep_value(second);
                    first = std::move(second);
                }
                keep_value(first);
            }
        },
        [] {});
    clear_pointer(first);
    clear_pointer(source);

    if (count > options.max_batch) {
        results.skipped(name, "upcast_move_construct", count, "batch_limit");
        return;
    }
    PointerStorage<D> sources(count, true);
    PointerStorage<B> targets(count, true);
    results.measure(
        name, "upcast_move_construct", count,
        [&] {
            for (std::size_t index = 0; index < count; index++) {
                sources.append(D(new BenchmarkDerived()));
                keep_value(sources.get(index));
            }
        },
        [&] {
            for (std::size_t index = 0; index < count; index++) {
                if constexpr (std::is_pointer<D>::value) {
                    targets.append(std::exchange(sources.get(index), nullptr));
                } else {
                    targets.append(std::move(sources.get(index)));
                }
                keep_value(targets.get(index));
            }
        },
        [&] {
            sources.clear();
            targets.clear();
        });
}

int main(int argc, char **argv) {
    try {
        BenchmarkOptions options = parse_options(argc, argv);
        if (options.help) {
            std::cout << "pointer_benchmarks [--sizes 1,1000,100000] [--repeats 7] [--copies 10] "
                         "[--max-batch 1000000] [--output timings.csv]\n";
            return 0;
        }
        std::ofstream file;
        if (!options.output.empty()) {
            file.open(options.output);
            if (!file) {
                throw std::runtime_error("Cannot open output file");
            }
        }
        TimingResults results(options, options.output.empty() ? std::cout : file);
        for (std::size_t count : options.sizes) {
            results.measure(
                "control", "barrier_loop", count, [] {},
                [&] {
                    for (std::size_t index = 0; index < count; index++) {
                        keep_value(index);
                    }
                },
                [] {});
            run_type<BenchmarkObject *>(results, options, "raw", count,
                                        [] { return new BenchmarkObject(); });
            run_type<SmrtPtr<BenchmarkObject>>(results, options, "smrt_ptr", count, [] {
                return SmrtPtr<BenchmarkObject>(new BenchmarkObject());
            });
            run_type<std::shared_ptr<BenchmarkObject>>(results, options, "std_shared", count, [] {
                return std::shared_ptr<BenchmarkObject>(new BenchmarkObject());
            });
            run_creation<std::shared_ptr<BenchmarkObject>>(
                results, options, "std_make_shared", count,
                [] { return std::make_shared<BenchmarkObject>(); });
            run_type<UniquePtr<BenchmarkObject>>(results, options, "unique_ptr", count, [] {
                return UniquePtr<BenchmarkObject>(new BenchmarkObject());
            });
            run_type<std::unique_ptr<BenchmarkObject>>(results, options, "std_unique", count, [] {
                return std::unique_ptr<BenchmarkObject>(new BenchmarkObject());
            });

            run_upcast<BenchmarkDerived *, BenchmarkBase *>(results, options, "raw", count);
            run_upcast<SmrtPtr<BenchmarkDerived>, SmrtPtr<BenchmarkBase>>(results, options,
                                                                          "smrt_ptr", count);
            run_upcast<std::shared_ptr<BenchmarkDerived>, std::shared_ptr<BenchmarkBase>>(
                results, options, "std_shared", count);
            run_upcast<UniquePtr<BenchmarkDerived>, UniquePtr<BenchmarkBase>>(results, options,
                                                                              "unique_ptr", count);
            run_upcast<std::unique_ptr<BenchmarkDerived>, std::unique_ptr<BenchmarkBase>>(
                results, options, "std_unique", count);
        }
        if (file.is_open()) {
            file.flush();
            if (!file) {
                throw std::runtime_error("Failed to write benchmark output");
            }
        }
        return 0;
    } catch (const std::exception &error) {
        std::cerr << "Benchmark failed: " << error.what() << '\n';
        return 1;
    }
}
