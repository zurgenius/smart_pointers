#include "helpers.h"
#include "smrt_ptr.h"
#include "unique_ptr.h"

#include <memory>

namespace {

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

template <class Make> Timing create_destroy(int count, Make make) {
    Timer time;
    for (int run = 0; run <= repeats; ++run) {
        time.start();
        for (int i = 0; i < count; ++i) {
            auto pointer = make();
            keep(pointer);
            reset(pointer);
        }
        time.stop(run);
    }
    return time.result(count);
}

template <class Make> Timing batch_create(int count, Make make) {
    Batch<decltype(make())> batch(count);
    Timer time;
    for (int run = 0; run <= repeats; ++run) {
        time.start();
        for (int i = 0; i < count; ++i) {
            keep(batch.items.emplace_back(make()));
        }
        time.stop(run);
        batch.clear();
    }
    return time.result(count);
}

template <class Make> Timing batch_destroy(int count, Make make) {
    Batch<decltype(make())> batch(count);
    Timer time;
    for (int run = 0; run <= repeats; ++run) {
        batch.fill(count, make);
        time.start();
        batch.clear();
        time.stop(run);
    }
    return time.result(count);
}

template <class Make> Timing copy_construct(int count, Make make) {
    std::vector<decltype(make())> copies;
    copies.reserve(count);
    auto source = make();
    Timer time;
    for (int run = 0; run <= repeats; ++run) {
        time.start();
        for (int i = 0; i < count; ++i) {
            keep(copies.emplace_back(source));
        }
        time.stop(run);
        copies.clear();
    }
    reset(source);
    return time.result(count);
}

template <class Make> Timing copy_assign_empty(int count, Make make) {
    std::vector<decltype(make())> targets(count);
    auto source = make();
    Timer time;
    for (int run = 0; run <= repeats; ++run) {
        time.start();
        for (auto &target : targets) {
            keep(target = source);
        }
        time.stop(run);
        std::fill(targets.begin(), targets.end(), decltype(source){});
    }
    reset(source);
    return time.result(count);
}

template <class Make> Timing copy_assign_replace(int count, Make make) {
    Batch<decltype(make())> original(1), targets(count);
    original.fill(1, make);
    Timer time;
    for (int run = 0; run <= repeats; ++run) {
        targets.fill(count, make);
        time.start();
        for (auto &target : targets.items) {
            copy_into(target, original.items[0]);
            keep(target);
        }
        time.stop(run);
        targets.items.clear(); // Raw targets borrow the original address after assignment.
    }
    return time.result(count);
}

template <class Make> Timing copy_fanout_destroy(int count, Make make) {
    std::vector<decltype(make())> copies;
    copies.reserve(copies_per_object);
    Timer time;
    for (int run = 0; run <= repeats; ++run) {
        time.start();
        for (int i = 0; i < count; ++i) {
            auto source = make();
            for (int copy = 0; copy < copies_per_object; ++copy) {
                keep(copies.emplace_back(source));
            }
            copies.clear();
            reset(source);
        }
        time.stop(run);
    }
    return time.result(count);
}

template <class Make> Timing move_construct(int count, Make make) {
    Batch<decltype(make())> sources(count), targets(count);
    Timer time;
    for (int run = 0; run <= repeats; ++run) {
        sources.fill(count, make);
        time.start();
        for (auto &source : sources.items) {
            keep(targets.items.emplace_back(move_from(source)));
        }
        time.stop(run);
        sources.clear();
        targets.clear();
    }
    return time.result(count);
}

template <class Make> Timing move_assign_empty(int count, Make make) {
    Batch<decltype(make())> sources(count), targets(count);
    Timer time;
    for (int run = 0; run <= repeats; ++run) {
        sources.fill(count, make);
        targets.items.resize(count);
        time.start();
        for (int i = 0; i < count; ++i) {
            move_into(targets.items[i], sources.items[i]);
            keep(targets.items[i]);
        }
        time.stop(run);
        sources.clear();
        targets.clear();
    }
    return time.result(count);
}

template <class Make> Timing move_assign_replace(int count, Make make) {
    Batch<decltype(make())> sources(count), targets(count);
    Timer time;
    for (int run = 0; run <= repeats; ++run) {
        sources.fill(count, make);
        targets.fill(count, make);
        time.start();
        for (int i = 0; i < count; ++i) {
            move_into(targets.items[i], sources.items[i]);
            keep(targets.items[i]);
        }
        time.stop(run);
        sources.clear();
        targets.clear();
    }
    return time.result(count);
}

template <class Make> Timing reset_empty(int count, Make make) {
    Batch<decltype(make())> sources(count);
    Timer time;
    for (int run = 0; run <= repeats; ++run) {
        sources.fill(count, make);
        time.start();
        for (auto &source : sources.items) {
            reset(source);
            keep(source);
        }
        time.stop(run);
        sources.clear();
    }
    return time.result(count);
}

template <class Make> Timing release(int count, Make make) {
    Batch<decltype(make())> sources(count);
    Batch<decltype(address(sources.items.front()))> released(count);
    Timer time;
    for (int run = 0; run <= repeats; ++run) {
        sources.fill(count, make);
        time.start();
        for (auto &source : sources.items) {
            keep(released.items.emplace_back(release_address(source)));
        }
        time.stop(run);
        released.clear();
        sources.clear();
    }
    return time.result(count);
}

template <class Make> Timing get(int count, Make make) {
    auto pointer = make();
    Timer time;
    for (int run = 0; run <= repeats; ++run) {
        std::uintptr_t sum = 0;
        time.start();
        for (int i = 0; i < count; ++i) {
            keep(pointer);
            sum += reinterpret_cast<std::uintptr_t>(address(pointer));
        }
        keep(sum);
        time.stop(run);
    }
    reset(pointer);
    return time.result(count);
}

template <class Make> Timing dereference(int count, Make make) {
    auto pointer = make();
    Timer time;
    for (int run = 0; run <= repeats; ++run) {
        std::uint64_t sum = 0;
        time.start();
        for (int i = 0; i < count; ++i) {
            keep(pointer);
            sum += (*pointer).value;
        }
        keep(sum);
        time.stop(run);
    }
    reset(pointer);
    return time.result(count);
}

template <class Make> Timing arrow(int count, Make make) {
    auto pointer = make();
    Timer time;
    for (int run = 0; run <= repeats; ++run) {
        std::uint64_t sum = 0;
        time.start();
        for (int i = 0; i < count; ++i) {
            keep(pointer);
            sum += pointer->value;
        }
        keep(sum);
        time.stop(run);
    }
    reset(pointer);
    return time.result(count);
}

template <class Make> Timing to_bool(int count, Make make) {
    auto pointer = make();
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
    reset(pointer);
    return time.result(count);
}

template <class Make> Timing swap(int count, Make make) {
    Batch<decltype(make())> pair(2);
    pair.fill(2, make);
    auto &first = pair.items[0];
    auto &second = pair.items[1];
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

template <class Make> Timing reset_new(int count, Make make) {
    Batch<decltype(make())> owner(1);
    Timer time;
    for (int run = 0; run <= repeats; ++run) {
        owner.fill(1, make);
        auto &pointer = owner.items[0];
        time.start();
        for (int i = 0; i < count; ++i) {
            replace(pointer, new Object);
            keep(pointer);
        }
        time.stop(run);
        owner.clear();
    }
    return time.result(count);
}

template <class Make> Timing reset_current_guard(int count, Make make) {
    auto pointer = make();
    Timer time;
    for (int run = 0; run <= repeats; ++run) {
        time.start();
        for (int i = 0; i < count; ++i) {
            keep(pointer);
            pointer.reset(pointer.get());
        }
        time.stop(run);
    }
    return time.result(count);
}

template <class D, class B> Timing upcast_copy_destroy(int count) {
    D source(new Derived);
    Timer time;
    for (int run = 0; run <= repeats; ++run) {
        time.start();
        for (int i = 0; i < count; ++i) {
            B copy(source);
            keep(copy);
        }
        time.stop(run);
    }
    reset(source);
    return time.result(count);
}

template <class D, class B> Timing base_move_roundtrip(int count) {
    B first{D(new Derived)}, second{};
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
    reset(first);
    return time.result(count);
}

template <class D, class B> Timing upcast_move_construct(int count) {
    Batch<D> sources(count);
    Batch<B> targets(count);
    Timer time;
    for (int run = 0; run <= repeats; ++run) {
        sources.fill(count, [] { return D(new Derived); });
        time.start();
        for (auto &source : sources.items) {
            keep(targets.items.emplace_back(move_from(source)));
        }
        time.stop(run);
        sources.clear();
        targets.clear();
    }
    return time.result(count);
}

} // namespace

std::vector<Measurement> run_benchmarks() {
    std::vector<Measurement> results;
    for (int count : {1, 1000, 100000}) {
        auto add = [&](const char *operation, const char *model, Timing timing) {
            results.push_back({operation, model, count, timing});
        };
        add("barrier_loop", "control", barrier_loop(count));

        auto run = [&](const char *model, auto types) {
            using P = typename decltype(types)::Pointer;
            using D = typename decltype(types)::DerivedPointer;
            using B = typename decltype(types)::BasePointer;
            auto make = [] { return P(new Object); };
            const char *copy_model = std::is_pointer_v<P> ? "raw_borrowed" : model;

            add("create_destroy", model, create_destroy(count, make));
            add("batch_create", model, batch_create(count, make));
            add("batch_destroy", model, batch_destroy(count, make));
            if constexpr (std::is_copy_constructible_v<P>) {
                add("copy_construct", copy_model, copy_construct(count, make));
                add("copy_assign_empty", copy_model, copy_assign_empty(count, make));
                add("copy_assign_replace", copy_model, copy_assign_replace(count, make));
                add("copy_fanout_destroy", copy_model, copy_fanout_destroy(count, make));
            }
            add("move_construct", model, move_construct(count, make));
            add("move_assign_empty", model, move_assign_empty(count, make));
            add("move_assign_replace", model, move_assign_replace(count, make));
            add("reset_empty", model, reset_empty(count, make));
            if constexpr (std::is_pointer_v<P> || !std::is_copy_constructible_v<P>) {
                add("release", model, release(count, make));
            }
            add("get", model, get(count, make));
            add("dereference", model, dereference(count, make));
            add("arrow", model, arrow(count, make));
            add("bool", model, to_bool(count, make));
            add("swap", model, swap(count, make));
            add("empty_construct_destroy", model, empty_construct_destroy<P>(count));
            add("reset_new", model, reset_new(count, make));
            if constexpr (std::is_same_v<P, SmrtPtr<Object>> ||
                          std::is_same_v<P, UniquePtr<Object>>) {
                add("reset_current_guard", model, reset_current_guard(count, make));
            }
            if constexpr (std::is_copy_constructible_v<D>) {
                add("upcast_copy_destroy", copy_model, upcast_copy_destroy<D, B>(count));
            }
            add("base_move_roundtrip", model, base_move_roundtrip<D, B>(count));
            add("upcast_move_construct", model, upcast_move_construct<D, B>(count));
        };

        run("raw", Model<Object *, Derived *, Base *>{});
        run("smrt_ptr", Model<SmrtPtr<Object>, SmrtPtr<Derived>, SmrtPtr<Base>>{});
        run("std_shared",
            Model<std::shared_ptr<Object>, std::shared_ptr<Derived>, std::shared_ptr<Base>>{});
        auto make_shared = [] { return std::make_shared<Object>(); };
        add("create_destroy", "std_make_shared", create_destroy(count, make_shared));
        add("batch_create", "std_make_shared", batch_create(count, make_shared));
        add("batch_destroy", "std_make_shared", batch_destroy(count, make_shared));
        run("unique_ptr", Model<UniquePtr<Object>, UniquePtr<Derived>, UniquePtr<Base>>{});
        run("std_unique",
            Model<std::unique_ptr<Object>, std::unique_ptr<Derived>, std::unique_ptr<Base>>{});
    }
    return results;
}
