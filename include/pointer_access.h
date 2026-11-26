#pragma once

#include <utility>

namespace pointer_detail {

template <class U> void delete_as(const void *address) { delete static_cast<const U *>(address); }

} // namespace pointer_detail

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
