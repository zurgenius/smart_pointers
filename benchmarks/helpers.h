#pragma once

#include "dynamic_array.h"

#include <algorithm>
#include <chrono>
#include <new>
#include <utility>

constexpr int repeats = 7;
constexpr int copies_per_object = 10;

struct Object {
    unsigned long long value = 42;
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
    double samples[repeats]{};

  public:
    void start() { started = Clock::now(); }

    void stop(int run) {
        const Clock::time_point ended = Clock::now();
        if (run > 0) {
            samples[run - 1] =
                std::chrono::duration<double, std::milli>(ended - started).count() * 1000000;
        }
    }

    Timing result(int count) {
        std::sort(samples, samples + repeats);
        return {samples[repeats / 2] / count, samples[0] / count, samples[repeats - 1] / count};
    }
};

// Передаёт адрес в другую единицу трансляции, чтобы компилятор сохранял замеряемый код.
void keep_address(const void *address, const void *value = nullptr);

template <class T> void keep(const T &value) { keep_address(&value); }

template <class P, class T> P make_pointer() { return P(new T); }

Object *address(Object *pointer);

template <class P> Object *address(const P &pointer) { return pointer.get(); }

template <class T> T *move_from(T *&pointer) { return std::exchange(pointer, nullptr); }

template <class P> P &&move_from(P &pointer) { return std::move(pointer); }

template <class P> constexpr bool raw_pointer = false;
template <class T> constexpr bool raw_pointer<T *> = true;

template <class P> void reset(P &pointer) {
    if constexpr (raw_pointer<P>) {
        delete std::exchange(pointer, nullptr);
    } else {
        pointer.reset();
    }
}

template <class P> void replace(P &pointer, Object *object) {
    if constexpr (raw_pointer<P>) {
        delete std::exchange(pointer, object);
    } else {
        pointer.reset(object);
    }
}

template <class P> void copy_into(P &target, const P &source) {
    if constexpr (raw_pointer<P>) {
        reset(target);
    }
    target = source;
}

template <class P> void move_into(P &target, P &source) {
    if constexpr (raw_pointer<P>) {
        reset(target);
    }
    target = move_from(source);
}

template <class P> Object *release_address(P &pointer) {
    if constexpr (raw_pointer<P>) {
        return move_from(pointer);
    } else {
        return pointer.release();
    }
}

template <class P> void swap_pointers(P &first, P &second) {
    if constexpr (raw_pointer<P>) {
        first = std::exchange(second, first);
    } else {
        first.swap(second);
    }
}

// Хранит пакет указателей в заранее выделенных слотах для замеров.
// Добавляет указатели, даёт доступ по индексу и очищает пакет.
// clear(false) очищает заимствованные сырые указатели без удаления объектов.
template <class P> class Batch {
    DynamicArray<unsigned char> storage;
    DynamicArray<P *> slots;
    int size = 0;

  public:
    explicit Batch(int capacity) : storage(capacity * sizeof(P)), slots(capacity) {}
    Batch(const Batch &) = delete;
    Batch &operator=(const Batch &) = delete;

    template <class U> P &append(U &&value) {
        unsigned char *address = &storage.get(size * sizeof(P));
        P *pointer = new (address) P(static_cast<U &&>(value));
        slots.set(size++, pointer);
        return *pointer;
    }

    P &operator[](int index) { return *slots.get(index); }

    void fill(int count, P (*make)()) {
        for (int i = 0; i < count; ++i) {
            keep(append(make()));
        }
    }

    void fill_empty(int count) {
        for (int i = 0; i < count; ++i) {
            append(P{});
        }
    }

    void clear(bool owns_objects = true) {
        while (size != 0) {
            P *slot = slots.get(--size);
            if constexpr (raw_pointer<P>) {
                if (owns_objects) {
                    reset(*slot);
                }
            }
            slot->~P();
        }
    }

    ~Batch() { clear(); }
};

struct BenchmarkRun {
    DynamicArray<Measurement> &results;
    int count;

    void add(const char *operation, const char *model, Timing timing) {
        const int index = results.get_size();
        results.resize(index + 1);
        results.set(index, {operation, model, count, timing});
    }
};

DynamicArray<Measurement> run_benchmarks();
