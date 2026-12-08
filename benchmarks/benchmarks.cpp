#include "helpers.h"
#include "shared_ptr.h"
#include "unique_ptr.h"

#include <memory>

Object *address(Object *pointer) { return pointer; }

template <> SharedPtr<Object> make_pointer<SharedPtr<Object>, Object>() {
    return ::make_shared<Object>();
}

template <> SharedPtr<Derived> make_pointer<SharedPtr<Derived>, Derived>() {
    return ::make_shared<Derived>();
}

template <> UniquePtr<Object> make_pointer<UniquePtr<Object>, Object>() {
    return ::make_unique<Object>();
}

template <> UniquePtr<Derived> make_pointer<UniquePtr<Derived>, Derived>() {
    return ::make_unique<Derived>();
}

Timing barrier_loop(int count) {
    Timer time;
    for (int run = 0; run <= repeats; ++run) {
        time.start();
        for (int i = 0; i < count; ++i) {
            keep(i);
        }
        time.stop(run);
    }
    return time.result(count);
}

template <class P> Timing create_destroy(int count, P (*make)()) {
    Timer time;
    for (int run = 0; run <= repeats; ++run) {
        time.start();
        for (int i = 0; i < count; ++i) {
            P pointer = make();
            keep(pointer);
            clear_pointer(pointer);
        }
        time.stop(run);
    }
    return time.result(count);
}

template <class P> Timing batch_create(int count, P (*make)()) {
    Batch<P> batch(count);
    Timer time;
    for (int run = 0; run <= repeats; ++run) {
        time.start();
        for (int i = 0; i < count; ++i) {
            keep(batch.append(make()));
        }
        time.stop(run);
        batch.clear();
    }
    return time.result(count);
}

template <class P> Timing batch_destroy(int count, P (*make)()) {
    Batch<P> batch(count);
    Timer time;
    for (int run = 0; run <= repeats; ++run) {
        batch.fill(count, make);
        time.start();
        batch.clear();
        time.stop(run);
    }
    return time.result(count);
}

template <class P> Timing copy_construct(int count, P (*make)()) {
    Batch<P> copies(count);
    P source = make();
    Timer time;
    for (int run = 0; run <= repeats; ++run) {
        time.start();
        for (int i = 0; i < count; ++i) {
            keep(copies.append(source));
        }
        time.stop(run);
        copies.clear(false);
    }
    clear_pointer(source);
    return time.result(count);
}

template <class P> Timing copy_assign_empty(int count, P (*make)()) {
    Batch<P> targets(count);
    P source = make();
    Timer time;
    for (int run = 0; run <= repeats; ++run) {
        targets.fill_empty(count);
        time.start();
        for (int i = 0; i < count; ++i) {
            keep(targets[i] = source);
        }
        time.stop(run);
        targets.clear(false);
    }
    clear_pointer(source);
    return time.result(count);
}

template <class P> Timing copy_assign_replace(int count, P (*make)()) {
    Batch<P> original(1), targets(count);
    original.fill(1, make);
    Timer time;
    for (int run = 0; run <= repeats; ++run) {
        targets.fill(count, make);
        time.start();
        for (int i = 0; i < count; ++i) {
            P &target = targets[i];
            copy_into(target, original[0]);
            keep(target);
        }
        time.stop(run);
        targets.clear(false); // Raw targets borrow the original address after assignment.
    }
    return time.result(count);
}

template <class P> Timing copy_fanout_destroy(int count, P (*make)()) {
    Batch<P> copies(copies_per_object);
    Timer time;
    for (int run = 0; run <= repeats; ++run) {
        time.start();
        for (int i = 0; i < count; ++i) {
            P source = make();
            for (int copy = 0; copy < copies_per_object; ++copy) {
                keep(copies.append(source));
            }
            copies.clear(false);
            clear_pointer(source);
        }
        time.stop(run);
    }
    return time.result(count);
}

template <class P> Timing move_construct(int count, P (*make)()) {
    Batch<P> sources(count), targets(count);
    Timer time;
    for (int run = 0; run <= repeats; ++run) {
        sources.fill(count, make);
        time.start();
        for (int i = 0; i < count; ++i) {
            keep(targets.append(move_from(sources[i])));
        }
        time.stop(run);
        sources.clear();
        targets.clear();
    }
    return time.result(count);
}

template <class P> Timing move_assign_empty(int count, P (*make)()) {
    Batch<P> sources(count), targets(count);
    Timer time;
    for (int run = 0; run <= repeats; ++run) {
        sources.fill(count, make);
        targets.fill_empty(count);
        time.start();
        for (int i = 0; i < count; ++i) {
            move_into(targets[i], sources[i]);
            keep(targets[i]);
        }
        time.stop(run);
        sources.clear();
        targets.clear();
    }
    return time.result(count);
}

template <class P> Timing move_assign_replace(int count, P (*make)()) {
    Batch<P> sources(count), targets(count);
    Timer time;
    for (int run = 0; run <= repeats; ++run) {
        sources.fill(count, make);
        targets.fill(count, make);
        time.start();
        for (int i = 0; i < count; ++i) {
            move_into(targets[i], sources[i]);
            keep(targets[i]);
        }
        time.stop(run);
        sources.clear();
        targets.clear();
    }
    return time.result(count);
}

template <class P> Timing measure_clear_pointer(int count, P (*make)()) {
    Batch<P> sources(count);
    Timer time;
    for (int run = 0; run <= repeats; ++run) {
        sources.fill(count, make);
        time.start();
        for (int i = 0; i < count; ++i) {
            clear_pointer(sources[i]);
            keep(sources[i]);
        }
        time.stop(run);
        sources.clear();
    }
    return time.result(count);
}

template <class P> Timing release(int count, P (*make)()) {
    Batch<P> sources(count);
    Batch<Object *> released(count);
    Timer time;
    for (int run = 0; run <= repeats; ++run) {
        sources.fill(count, make);
        time.start();
        for (int i = 0; i < count; ++i) {
            keep(released.append(release_address(sources[i])));
        }
        time.stop(run);
        released.clear();
        sources.clear();
    }
    return time.result(count);
}

template <class P> Timing get(int count, P (*make)()) {
    P pointer = make();
    Timer time;
    for (int run = 0; run <= repeats; ++run) {
        time.start();
        for (int i = 0; i < count; ++i) {
            keep_address(&pointer, address(pointer));
        }
        time.stop(run);
    }
    clear_pointer(pointer);
    return time.result(count);
}

template <class P> Timing dereference(int count, P (*make)()) {
    P pointer = make();
    Timer time;
    for (int run = 0; run <= repeats; ++run) {
        unsigned long long sum = 0;
        time.start();
        for (int i = 0; i < count; ++i) {
            keep(pointer);
            sum += (*pointer).value;
        }
        keep(sum);
        time.stop(run);
    }
    clear_pointer(pointer);
    return time.result(count);
}

template <class P> Timing arrow(int count, P (*make)()) {
    P pointer = make();
    Timer time;
    for (int run = 0; run <= repeats; ++run) {
        unsigned long long sum = 0;
        time.start();
        for (int i = 0; i < count; ++i) {
            keep(pointer);
            sum += pointer->value;
        }
        keep(sum);
        time.stop(run);
    }
    clear_pointer(pointer);
    return time.result(count);
}

template <class P> Timing to_bool(int count, P (*make)()) {
    P pointer = make();
    Timer time;
    for (int run = 0; run <= repeats; ++run) {
        int nonempty = 0;
        time.start();
        for (int i = 0; i < count; ++i) {
            keep(pointer);
            nonempty += static_cast<bool>(pointer);
        }
        keep(nonempty);
        time.stop(run);
    }
    clear_pointer(pointer);
    return time.result(count);
}

template <class P> Timing swap(int count, P (*make)()) {
    Batch<P> pair(2);
    pair.fill(2, make);
    P &first = pair[0];
    P &second = pair[1];
    Timer time;
    for (int run = 0; run <= repeats; ++run) {
        time.start();
        for (int i = 0; i < count; ++i) {
            keep(first);
            swap_pointers(first, second);
            keep(second);
        }
        time.stop(run);
    }
    return time.result(count);
}

template <class P> Timing empty_construct_destroy(int count) {
    Timer time;
    for (int run = 0; run <= repeats; ++run) {
        time.start();
        for (int i = 0; i < count; ++i) {
            P pointer{};
            keep(pointer);
        }
        time.stop(run);
    }
    return time.result(count);
}

template <class P> Timing replace_resource(int count, P (*make)()) {
    Batch<P> owner(1);
    Timer time;
    for (int run = 0; run <= repeats; ++run) {
        owner.fill(1, make);
        P &pointer = owner[0];
        time.start();
        for (int i = 0; i < count; ++i) {
            replace(pointer, make());
            keep(pointer);
        }
        time.stop(run);
        owner.clear();
    }
    return time.result(count);
}

template <class P> Timing replace_current_resource(int count, P (*make)()) {
    P pointer = make();
    Timer time;
    for (int run = 0; run <= repeats; ++run) {
        time.start();
        for (int i = 0; i < count; ++i) {
            keep(pointer);
            pointer.replace_resource(move_from(pointer));
        }
        time.stop(run);
    }
    return time.result(count);
}

template <class D, class B> Timing upcast_copy_destroy(int count) {
    D source = make_pointer<D, Derived>();
    Timer time;
    for (int run = 0; run <= repeats; ++run) {
        time.start();
        for (int i = 0; i < count; ++i) {
            B copy(source);
            keep(copy);
        }
        time.stop(run);
    }
    clear_pointer(source);
    return time.result(count);
}

template <class D, class B> Timing base_move_roundtrip(int count) {
    B first{make_pointer<D, Derived>()}, second{};
    Timer time;
    for (int run = 0; run <= repeats; ++run) {
        time.start();
        for (int i = 0; i < count; ++i) {
            second = move_from(first);
            keep(second);
            first = move_from(second);
            keep(first);
        }
        time.stop(run);
    }
    clear_pointer(first);
    return time.result(count);
}

template <class D, class B> Timing upcast_move_construct(int count) {
    Batch<D> sources(count);
    Batch<B> targets(count);
    Timer time;
    for (int run = 0; run <= repeats; ++run) {
        sources.fill(count, make_pointer<D, Derived>);
        time.start();
        for (int i = 0; i < count; ++i) {
            keep(targets.append(move_from(sources[i])));
        }
        time.stop(run);
        sources.clear();
        targets.clear();
    }
    return time.result(count);
}

template <class P> void copy_benchmarks(BenchmarkRun &bench, const char *model, P (*make)()) {
    int count = bench.count;
    bench.add("copy_construct", model, copy_construct<P>(count, make));
    bench.add("copy_assign_empty", model, copy_assign_empty<P>(count, make));
    bench.add("copy_assign_replace", model, copy_assign_replace<P>(count, make));
    bench.add("copy_fanout_destroy", model, copy_fanout_destroy<P>(count, make));
}

template <class P> struct OptionalBenchmarks {
    void (*copy)(BenchmarkRun &, const char *, P (*)()) = nullptr;
    Timing (*release)(int, P (*)()) = nullptr;
    Timing (*replace_current)(int, P (*)()) = nullptr;
    Timing (*upcast_copy)(int) = nullptr;
    const char *copy_model = nullptr;
};

template <class P, class D, class B>
void run_model(BenchmarkRun &bench, const char *model, OptionalBenchmarks<P> optional) {
    int count = bench.count;
    P (*make)() = make_pointer<P, Object>;
    const char *copy_model = optional.copy_model ? optional.copy_model : model;

    bench.add("create_destroy", model, create_destroy<P>(count, make));
    bench.add("batch_create", model, batch_create<P>(count, make));
    bench.add("batch_destroy", model, batch_destroy<P>(count, make));
    if (optional.copy) {
        optional.copy(bench, copy_model, make);
    }
    bench.add("move_construct", model, move_construct<P>(count, make));
    bench.add("move_assign_empty", model, move_assign_empty<P>(count, make));
    bench.add("move_assign_replace", model, move_assign_replace<P>(count, make));
    bench.add("clear_pointer", model, measure_clear_pointer<P>(count, make));
    if (optional.release) {
        bench.add("release", model, optional.release(count, make));
    }
    bench.add("get", model, get<P>(count, make));
    bench.add("dereference", model, dereference<P>(count, make));
    bench.add("arrow", model, arrow<P>(count, make));
    bench.add("bool", model, to_bool<P>(count, make));
    bench.add("swap", model, swap<P>(count, make));
    bench.add("empty_construct_destroy", model, empty_construct_destroy<P>(count));
    bench.add("replace_resource", model, replace_resource<P>(count, make));
    if (optional.replace_current) {
        bench.add("replace_current_resource", model, optional.replace_current(count, make));
    }
    if (optional.upcast_copy) {
        bench.add("upcast_copy_destroy", copy_model, optional.upcast_copy(count));
    }
    bench.add("base_move_roundtrip", model, base_move_roundtrip<D, B>(count));
    bench.add("upcast_move_construct", model, upcast_move_construct<D, B>(count));
}

std::shared_ptr<Object> make_shared_pointer() { return std::make_shared<Object>(); }

DynamicArray<Measurement> run_benchmarks() {
    DynamicArray<Measurement> results;
    for (int count : {1, 1000, 100000}) {
        BenchmarkRun bench{results, count};
        bench.add("barrier_loop", "control", barrier_loop(count));

        run_model<Object *, Derived *, Base *>(bench, "raw",
                                               {copy_benchmarks<Object *>, release<Object *>,
                                                nullptr, upcast_copy_destroy<Derived *, Base *>,
                                                "raw_borrowed"});
        run_model<SharedPtr<Object>, SharedPtr<Derived>, SharedPtr<Base>>(
            bench, "smrt_ptr",
            {copy_benchmarks<SharedPtr<Object>>, nullptr,
             replace_current_resource<SharedPtr<Object>>,
             upcast_copy_destroy<SharedPtr<Derived>, SharedPtr<Base>>});
        run_model<std::shared_ptr<Object>, std::shared_ptr<Derived>, std::shared_ptr<Base>>(
            bench, "std_shared",
            {copy_benchmarks<std::shared_ptr<Object>>, nullptr, nullptr,
             upcast_copy_destroy<std::shared_ptr<Derived>, std::shared_ptr<Base>>});
        bench.add("create_destroy", "std_make_shared",
                  create_destroy<std::shared_ptr<Object>>(count, make_shared_pointer));
        bench.add("batch_create", "std_make_shared",
                  batch_create<std::shared_ptr<Object>>(count, make_shared_pointer));
        bench.add("batch_destroy", "std_make_shared",
                  batch_destroy<std::shared_ptr<Object>>(count, make_shared_pointer));
        run_model<UniquePtr<Object>, UniquePtr<Derived>, UniquePtr<Base>>(
            bench, "unique_ptr",
            {nullptr, release<UniquePtr<Object>>, replace_current_resource<UniquePtr<Object>>});
        run_model<std::unique_ptr<Object>, std::unique_ptr<Derived>, std::unique_ptr<Base>>(
            bench, "std_unique", {nullptr, release<std::unique_ptr<Object>>});
    }
    return results;
}
