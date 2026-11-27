#pragma once

#include <type_traits>

struct SmrtPtrControlBlock {
    int strong_refs = 1;
    const void *managed;
    void (*destroy)(const void *);

    // Увеличивает счётчик сильных владельцев на единицу.
    void add_ref() { ++strong_refs; }

    // Снимает ссылку и при нуле освобождает ресурс.
    static void release_ref(SmrtPtrControlBlock *block) {
        if (block && --block->strong_refs == 0) {
            block->destroy(block->managed);
            delete block;
        }
    }
};

// Проверяет преобразование указателя на одиночный объект.
template <class U, class T> constexpr bool accepts_pointer(T *) {
    return std::is_convertible_v<U *, T *>;
}

// Проверяет совпадение элементов массива с учётом квалификаторов.
template <class U, class T> constexpr bool accepts_pointer(T (*)[]) {
    return std::is_same_v<std::remove_cv_t<U>, std::remove_cv_t<T>> &&
           std::is_convertible_v<U *, T *>;
}

template <class U, class T>
using EnableRawPointer = std::enable_if_t<::accepts_pointer<U>(static_cast<T *>(nullptr))>;

template <class U, class T>
using EnableOwnerConversion = std::enable_if_t<std::is_convertible_v<U *, T *>>;

// Уничтожает одиночный объект и освобождает память.
template <class T, class U> void destroy_owned(T *, U *pointer) { delete pointer; }

// Уничтожает все элементы и освобождает массив.
template <class T, class U> void destroy_owned(T (*)[], U *pointer) { delete[] pointer; }
