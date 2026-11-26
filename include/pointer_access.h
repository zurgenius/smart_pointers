#pragma once

#include <utility>

template <class T> class PointerAccess {
  protected:
    T *pointer = nullptr;

    explicit PointerAccess(T *value = nullptr) : pointer(value) {}
    PointerAccess(const PointerAccess &) = default;

    PointerAccess(PointerAccess &&other) : pointer(std::exchange(other.pointer, nullptr)) {}

    void swap_pointer(PointerAccess &other) { std::swap(pointer, other.pointer); }

    ~PointerAccess() = default;

  public:
    T *get() const { return pointer; }
    T &operator*() const { return *pointer; }
    T *operator->() const { return pointer; }
    explicit operator bool() const { return pointer != nullptr; }
};
