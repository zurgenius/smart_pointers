#pragma once

#include "pointer_access.h"
#include "smrt_ptr_control_block.h"

#include <cstddef>
#include <type_traits>
#include <utility>

template <class T> class SmrtPtr : public PointerAccess<T> {
    template <class> friend class SmrtPtr;

    using Element = std::remove_extent_t<T>;

    SmrtPtrControlBlock *block = nullptr;

    // Подключает нового владельца к существующему блоку.
    SmrtPtr(Element *pointer, SmrtPtrControlBlock *shared)
        : PointerAccess<T>(pointer), block(shared) {
        if (block) {
            block->add_ref();
        }
    }

    // Создаёт блок и сохраняет способ удаления.
    template <class U> static SmrtPtrControlBlock *make_block(U *pointer) {
        if (!pointer) {
            return nullptr;
        }
        // Восстанавливает исходный тип и удаляет ресурс.
        auto destroy = [](const void *address) {
            ::destroy_owned(static_cast<T *>(nullptr), static_cast<const U *>(address));
        };
        try {
            return new SmrtPtrControlBlock{1, pointer, destroy};
        } catch (...) {
            destroy(pointer);
            throw;
        }
    }

  public:
    // Создаёт пустой указатель без управляющего блока.
    SmrtPtr(std::nullptr_t = nullptr) {}

    // Принимает сырой указатель и создаёт блок.
    template <class U, class = EnableRawPointer<U, T>>
    explicit SmrtPtr(U *pointer) : PointerAccess<T>(pointer), block(make_block(pointer)) {}

    // Копирует владение и увеличивает счётчик блока.
    SmrtPtr(const SmrtPtr &other) : SmrtPtr(other.get(), other.block) {}
    // Забирает адрес и блок, обнуляя источник.
    SmrtPtr(SmrtPtr &&other)
        : PointerAccess<T>(std::move(other)), block(std::exchange(other.block, nullptr)) {}

    // Копирует владение с преобразованием адреса доступа.
    template <class U, class = EnableOwnerConversion<U, T>>
    SmrtPtr(const SmrtPtr<U> &other) : SmrtPtr(other.get(), other.block) {}

    // Переносит владение с преобразованием адреса доступа.
    template <class U, class = EnableOwnerConversion<U, T>>
    SmrtPtr(SmrtPtr<U> &&other)
        : PointerAccess<T>(std::exchange(other.pointer, nullptr)),
          block(std::exchange(other.block, nullptr)) {}

    // Принимает новое владение и снимает прежнее.
    SmrtPtr &operator=(SmrtPtr other) {
        swap(other);
        other.reset();
        return *this;
    }

    // Обнуляет указатель и снимает сильную ссылку.
    void reset(std::nullptr_t = nullptr) {
        this->pointer = nullptr;
        SmrtPtrControlBlock::release_ref(std::exchange(block, nullptr));
    }

    // Заменяет ресурс при изменении его адреса.
    template <class U, class = EnableRawPointer<U, T>> void reset(U *value) {
        if (value != this->get()) {
            *this = SmrtPtr(value);
        }
    }

    // Обменивает адреса доступа и управляющие блоки.
    void swap(SmrtPtr &other) {
        this->swap_pointer(other);
        std::swap(block, other.block);
    }

    // Снимает сильную ссылку при уничтожении указателя.
    ~SmrtPtr() { reset(); }
};
