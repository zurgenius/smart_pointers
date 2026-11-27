#pragma once

#include <cstddef>
#include <type_traits>
#include <utility>

template <class T> class PointerAccess {
  protected:
    T *pointer = nullptr;

    explicit PointerAccess(T *value = nullptr) : pointer(value) {}
    PointerAccess(const PointerAccess &) = default;

    PointerAccess(PointerAccess &&other) : pointer(std::exchange(other.pointer, nullptr)) {}

    void swap_pointer(PointerAccess &other) { std::swap(pointer, other.pointer); }

    ~PointerAccess() = default;

    template <class U> using Compatible = std::is_convertible<U *, T *>;

    template <class U> static T *unique_pointer(U *pointer) {
        if constexpr (!std::is_same_v<std::remove_cv_t<U>, std::remove_cv_t<T>>) {
            static_assert(std::has_virtual_destructor_v<T>,
                          "UniquePtr upcast requires a virtual destructor");
        }
        return pointer;
    }

    template <class U> static void destroy(U *pointer) { delete pointer; }

  public:
    T *get() const { return pointer; }
    T &operator*() const { return *pointer; }
    T *operator->() const { return pointer; }
    explicit operator bool() const { return pointer != nullptr; }
};

template <class T> class PointerAccess<T[]> : protected PointerAccess<T> {
  protected:
    using PointerAccess<T>::pointer;
    using PointerAccess<T>::swap_pointer;

    // Comparing pointers to arrays rejects Derived[] -> Base[].
    template <class U> using Compatible = std::is_convertible<U (*)[], T (*)[]>;

    template <class U> static T *unique_pointer(U *pointer) { return pointer; }

    template <class U> static void destroy(U *pointer) { delete[] pointer; }

    explicit PointerAccess(T *value = nullptr) : PointerAccess<T>(value) {}
    PointerAccess(const PointerAccess &) = default;
    PointerAccess(PointerAccess &&) = default;
    ~PointerAccess() = default;

  public:
    using PointerAccess<T>::get;
    using PointerAccess<T>::operator bool;

    T &operator[](std::size_t index) const { return pointer[index]; }
};
