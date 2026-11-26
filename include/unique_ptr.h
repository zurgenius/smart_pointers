#pragma once

#include "pointer_access.h"

#include <cstddef>
#include <type_traits>
#include <utility>

template <class T> class UniquePtr : public PointerAccess<T> {
    template <class> friend class UniquePtr;

    const void *address = nullptr;
    void (*destroy)(const void *) = nullptr;

  public:
    UniquePtr(std::nullptr_t = nullptr) {}

    template <class U, class = std::enable_if_t<std::is_convertible_v<U *, T *>>>
    explicit UniquePtr(U *pointer)
        : PointerAccess<T>(pointer), address(pointer), destroy(pointer_detail::delete_as<U>) {}

    UniquePtr(const UniquePtr &) = delete;
    UniquePtr(UniquePtr &&other)
        : PointerAccess<T>(std::move(other)), address(std::exchange(other.address, nullptr)),
          destroy(std::exchange(other.destroy, nullptr)) {}

    template <class U, class = std::enable_if_t<std::is_convertible_v<U *, T *>>>
    UniquePtr(UniquePtr<U> &&other)
        : PointerAccess<T>(std::exchange(other.pointer, nullptr)),
          address(std::exchange(other.address, nullptr)),
          destroy(std::exchange(other.destroy, nullptr)) {}

    UniquePtr &operator=(UniquePtr other) {
        swap(other);
        other.reset();
        return *this;
    }

    void reset(std::nullptr_t = nullptr) {
        const void *previous = address;
        auto delete_object = destroy;
        release();
        if (previous) {
            delete_object(previous);
        }
    }

    template <class U> void reset(U *value) {
        if (value != this->get()) {
            *this = UniquePtr(value);
        }
    }

    void swap(UniquePtr &other) {
        this->swap_pointer(other);
        std::swap(address, other.address);
        std::swap(destroy, other.destroy);
    }

    T *release() {
        address = nullptr;
        destroy = nullptr;
        return std::exchange(this->pointer, nullptr);
    }

    ~UniquePtr() { reset(); }
};
