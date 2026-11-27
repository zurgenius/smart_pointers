#pragma once

#include <algorithm>
#include <array>
#include <chrono>
#include <cstdint>
#include <type_traits>
#include <utility>
#include <vector>

inline constexpr int repeats = 7;
inline constexpr int copies_per_object = 10;

struct Object {
    std::uint64_t value = 42;
};

struct Base {
    virtual ~Base() = default;
};

struct Derived : Base {};

struct Timing {
    double median;
    double minimum;
    double maximum;
};

struct Measurement {
    const char *operation;
    const char *model;
    int count;
    Timing timing;
};

class Timer {
    using Clock = std::chrono::steady_clock;
    Clock::time_point started;
    std::array<double, repeats> samples{};

  public:
    void start() { started = Clock::now(); }

    void stop(int run) {
        const auto ended = Clock::now();
        if (run > 0) {
            samples[run - 1] = std::chrono::duration<double, std::nano>(ended - started).count();
        }
    }

    Timing result(int count) {
        std::sort(samples.begin(), samples.end());
        return {samples[repeats / 2] / count, samples.front() / count, samples.back() / count};
    }
};

// Keeps measured values visible to GCC and Clang in optimized builds.
template <class T> void keep(const T &value) { asm volatile("" : : "g"(&value) : "memory"); }

template <class P> auto address(const P &pointer) {
    if constexpr (std::is_pointer_v<P>) {
        return pointer;
    } else {
        return pointer.get();
    }
}

template <class P> decltype(auto) move_from(P &pointer) {
    if constexpr (std::is_pointer_v<P>) {
        return std::exchange(pointer, nullptr);
    } else {
        return std::move(pointer);
    }
}

template <class P> void reset(P &pointer) {
    if constexpr (std::is_pointer_v<P>) {
        delete std::exchange(pointer, nullptr);
    } else {
        pointer.reset();
    }
}

template <class P> void replace(P &pointer, Object *object) {
    if constexpr (std::is_pointer_v<P>) {
        delete std::exchange(pointer, object);
    } else {
        pointer.reset(object);
    }
}

template <class P> void copy_into(P &target, const P &source) {
    if constexpr (std::is_pointer_v<P>) {
        reset(target);
    }
    target = source;
}

template <class P> void move_into(P &target, P &source) {
    if constexpr (std::is_pointer_v<P>) {
        reset(target);
    }
    target = move_from(source);
}

template <class P> auto release_address(P &pointer) {
    if constexpr (std::is_pointer_v<P>) {
        return move_from(pointer);
    } else {
        return pointer.release();
    }
}

template <class P> void swap_pointers(P &first, P &second) {
    if constexpr (std::is_pointer_v<P>) {
        std::swap(first, second);
    } else {
        first.swap(second);
    }
}

template <class P> struct Batch {
    std::vector<P> items;

    explicit Batch(int capacity) { items.reserve(capacity); }
    Batch(const Batch &) = delete;
    Batch &operator=(const Batch &) = delete;

    template <class Make> void fill(int count, Make make) {
        for (int i = 0; i < count; ++i) {
            keep(items.emplace_back(make()));
        }
    }

    void clear() {
        if constexpr (std::is_pointer_v<P>) {
            for (auto &pointer : items) {
                reset(pointer);
            }
        }
        items.clear();
    }

    ~Batch() { clear(); }
};

template <class P, class D, class B> struct Model {
    using Pointer = P;
    using DerivedPointer = D;
    using BasePointer = B;
};

std::vector<Measurement> run_benchmarks();
