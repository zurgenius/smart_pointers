#pragma once

#include "pointer_access.h"
#include "smrt_ptr_control_block.h"

#include <cstddef>
#include <type_traits>
#include <utility>

template <class T> class SmrtPtr : public PointerAccess<T> {
    template <class> friend class SmrtPtr;

    SmrtPtrControlBlock *block = nullptr;

    SmrtPtr(T *pointer, SmrtPtrControlBlock *shared) : PointerAccess<T>(pointer), block(shared) {
        if (block) {
            block->add_ref();
        }
    }

    template <class U> static SmrtPtrControlBlock *make_block(U *pointer) {
        if (!pointer) {
            return nullptr;
        }
        auto destroy = [](const void *address) { delete static_cast<const U *>(address); };
        try {
            return new SmrtPtrControlBlock{1, pointer, destroy};
        } catch (...) {
            delete pointer;
            throw;
        }
    }

  public:
    SmrtPtr(std::nullptr_t = nullptr) {}

    template <class U, class = std::enable_if_t<std::is_convertible_v<U *, T *>>>
    explicit SmrtPtr(U *pointer) : PointerAccess<T>(pointer), block(make_block(pointer)) {}

    SmrtPtr(const SmrtPtr &other) : SmrtPtr(other.get(), other.block) {}
    SmrtPtr(SmrtPtr &&other)
        : PointerAccess<T>(std::move(other)), block(std::exchange(other.block, nullptr)) {}

    template <class U, class = std::enable_if_t<std::is_convertible_v<U *, T *>>>
    SmrtPtr(const SmrtPtr<U> &other) : SmrtPtr(other.get(), other.block) {}

    template <class U, class = std::enable_if_t<std::is_convertible_v<U *, T *>>>
    SmrtPtr(SmrtPtr<U> &&other)
        : PointerAccess<T>(std::exchange(other.pointer, nullptr)),
          block(std::exchange(other.block, nullptr)) {}

    SmrtPtr &operator=(SmrtPtr other) {
        swap(other);
        other.reset();
        return *this;
    }

    void reset(std::nullptr_t = nullptr) {
        this->pointer = nullptr;
        SmrtPtrControlBlock::release_ref(std::exchange(block, nullptr));
    }

    template <class U> void reset(U *value) {
        if (value != this->get()) {
            *this = SmrtPtr(value);
        }
    }

    void swap(SmrtPtr &other) {
        this->swap_pointer(other);
        std::swap(block, other.block);
    }

    std::size_t use_count() const { return block ? block->strong_refs : 0; }

    ~SmrtPtr() { reset(); }
};
