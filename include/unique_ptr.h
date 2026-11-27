#pragma once

#include "pointer_access.h"

#include <cstddef>
#include <type_traits>
#include <utility>

template <class T> class UniquePtr : public PointerAccess<T> {
    using Element = std::remove_extent_t<T>;

    template <class U>
    using EnableRawPointer = std::enable_if_t<PointerAccess<T>::template Compatible<U>::value>;

    template <class U> using EnableConversion = std::enable_if_t<std::is_convertible_v<U *, T *>>;

  public:
    UniquePtr(std::nullptr_t = nullptr) {}

    template <class U, class = EnableRawPointer<U>>
    explicit UniquePtr(U *pointer) : PointerAccess<T>(PointerAccess<T>::unique_pointer(pointer)) {}

    UniquePtr(const UniquePtr &) = delete;
    UniquePtr(UniquePtr &&) = default;

    template <class U, class = EnableConversion<U>>
    UniquePtr(UniquePtr<U> &&other) : UniquePtr(other.release()) {}

    UniquePtr &operator=(UniquePtr other) {
        swap(other);
        other.reset();
        return *this;
    }

    void reset(std::nullptr_t = nullptr) {
        static_assert(sizeof(Element) > 0, "UniquePtr requires a complete type for deletion");
        PointerAccess<T>::destroy(release());
    }

    template <class U, class = EnableRawPointer<U>> void reset(U *value) {
        if (value != this->get()) {
            *this = UniquePtr(value);
        }
    }

    void swap(UniquePtr &other) { this->swap_pointer(other); }

    Element *release() { return std::exchange(this->pointer, nullptr); }

    ~UniquePtr() { reset(); }
};
