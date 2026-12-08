#pragma once

#include "dynamic_array.h"

#include <algorithm>
#include <chrono>
#include <memory>
#include <new>
#include <utility>

const int repeats = 7;
const int copies_per_object = 10;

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

template <class T> class SharedPtr;

template <class P> Object *address(const P &pointer) { return pointer.get(); }

template <class T> T *move_from(T *&pointer) { return std::exchange(pointer, nullptr); }

template <class P> P &&move_from(P &pointer) { return std::move(pointer); }

template <class P> void clear_pointer(P &pointer) { pointer.destroy_resource(); }
template <class T> void clear_pointer(SharedPtr<T> &pointer) { pointer.delete_ownership(); }
template <class T> void clear_pointer(std::shared_ptr<T> &pointer) { pointer.reset(); }
template <class T, class D> void clear_pointer(std::unique_ptr<T, D> &pointer) { pointer.reset(); }
template <class T> void clear_pointer(T *&pointer) { delete std::exchange(pointer, nullptr); }

template <class P> void replace(P &pointer, P value) { pointer.replace_resource(std::move(value)); }
template <class T> void replace(std::shared_ptr<T> &pointer, std::shared_ptr<T> value) {
    pointer = std::move(value);
}
template <class T> void replace(std::unique_ptr<T> &pointer, std::unique_ptr<T> value) {
    pointer = std::move(value);
}
template <class T> void replace(T *&pointer, T *object) {
    delete std::exchange(pointer, object);
}

template <class P> void copy_into(P &target, const P &source) { target = source; }
template <class T> void copy_into(T *&target, T *const &source) {
    clear_pointer(target);
    target = source;
}

template <class P> void move_into(P &target, P &source) { target = move_from(source); }
template <class T> void move_into(T *&target, T *&source) {
    clear_pointer(target);
    target = move_from(source);
}

template <class P> Object *release_address(P &pointer) { return pointer.release(); }
template <class T> Object *release_address(T *&pointer) { return move_from(pointer); }

template <class P> void swap_pointers(P &first, P &second) { first.swap(second); }
template <class T> void swap_pointers(T *&first, T *&second) {
    first = std::exchange(second, first);
}

template <class P> void clear_raw_pointer(P &, bool) {}
template <class T> void clear_raw_pointer(T *&pointer, bool owns_object) {
    if (owns_object) {
        clear_pointer(pointer);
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
    Batch(int capacity) : storage(capacity * sizeof(P)), slots(capacity) {}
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
            clear_raw_pointer(*slot, owns_objects);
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
