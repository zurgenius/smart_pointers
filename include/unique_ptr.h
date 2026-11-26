#pragma once

#include "pointer_access.h"

#include <cstddef>
#include <type_traits>
#include <utility>

template <class T> class UniquePtr : public PointerAccess<T> {
    template <class U>
    using EnableOwnership = std::enable_if_t<
        std::conjunction_v<std::is_convertible<U *, T *>,
                           std::disjunction<std::is_same<std::remove_cv_t<U>, std::remove_cv_t<T>>,
                                            std::has_virtual_destructor<T>>>>;

  public:
    UniquePtr(std::nullptr_t = nullptr) {}

    template <class U, class = EnableOwnership<U>>
    explicit UniquePtr(U *pointer) : PointerAccess<T>(pointer) {}

    UniquePtr(const UniquePtr &) = delete;
    UniquePtr(UniquePtr &&) = default;

    template <class U, class = EnableOwnership<U>>
    UniquePtr(UniquePtr<U> &&other) : PointerAccess<T>(other.release()) {}

    UniquePtr &operator=(UniquePtr other) {
        swap(other);
        other.reset();
        return *this;
    }

    void reset(std::nullptr_t = nullptr) {
        static_assert(sizeof(T) > 0, "UniquePtr requires a complete type for deletion");
        delete release();
    }

    template <class U, class = EnableOwnership<U>> void reset(U *value) {
        if (value != this->get()) {
            *this = UniquePtr(value);
        }
    }

    void swap(UniquePtr &other) { this->swap_pointer(other); }

    T *release() { return std::exchange(this->pointer, nullptr); }

    ~UniquePtr() { reset(); }
};
