#pragma once

#include "pointer_access.h"
#include "smrt_ptr_control_block.h"

#include <cstddef>
#include <type_traits>
#include <utility>

template <class T> class UniquePtr : public PointerAccess<T> {
    using Element = std::remove_extent_t<T>;

  public:
    // Создаёт пустой указатель для единоличного владения.
    UniquePtr(std::nullptr_t = nullptr) {}

    // Принимает сырой адрес в единоличное владение.
    template <class U, class = EnableRawPointer<U, T>>
    explicit UniquePtr(U *pointer) : PointerAccess<T>(pointer) {
        if constexpr (!std::is_same_v<std::remove_cv_t<U>, std::remove_cv_t<Element>>) {
            static_assert(std::has_virtual_destructor_v<Element>,
                          "UniquePtr upcast requires a virtual destructor");
        }
    }

    // Запрещает копирование указателя с единоличным владением.
    UniquePtr(const UniquePtr &) = delete;
    // Переносит адрес и оставляет источник пустым.
    UniquePtr(UniquePtr &&) = default;

    // Забирает владение с преобразованием типа указателя.
    template <class U, class = EnableOwnerConversion<U, T>>
    UniquePtr(UniquePtr<U> &&other) : UniquePtr(other.release()) {}

    // Принимает новое владение и освобождает прежний ресурс.
    UniquePtr &operator=(UniquePtr other) {
        swap(other);
        other.reset();
        return *this;
    }

    // Обнуляет указатель и уничтожает текущий ресурс.
    void reset(std::nullptr_t = nullptr) {
        static_assert(sizeof(Element) > 0, "UniquePtr requires a complete type for deletion");
        ::destroy_owned(static_cast<T *>(nullptr), release());
    }

    // Заменяет ресурс при изменении его адреса.
    template <class U, class = EnableRawPointer<U, T>> void reset(U *value) {
        if (value != this->get()) {
            *this = UniquePtr(value);
        }
    }

    // Обменивает единоличное владение между двумя указателями.
    void swap(UniquePtr &other) { this->swap_pointer(other); }

    // Отдаёт сырой адрес без уничтожения ресурса.
    Element *release() { return std::exchange(this->pointer, nullptr); }

    // Освобождает ресурс при уничтожении самого указателя.
    ~UniquePtr() { reset(); }
};
