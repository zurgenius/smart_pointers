#pragma once

#include <cstddef>
#include <utility>

template <class T> class PointerAccess {
  protected:
    T *pointer = nullptr;

    // Сохраняет адрес для доступа к объекту.
    explicit PointerAccess(T *value = nullptr) : pointer(value) {}
    // Копирует адрес доступа из другого экземпляра.
    PointerAccess(const PointerAccess &) = default;

    // Забирает адрес доступа и обнуляет источник.
    PointerAccess(PointerAccess &&other) : pointer(std::exchange(other.pointer, nullptr)) {}

    // Обменивает адреса доступа двух экземпляров местами.
    void swap_pointer(PointerAccess &other) { std::swap(pointer, other.pointer); }

    // Завершает работу оболочки доступа к объекту.
    ~PointerAccess() = default;

  public:
    // Возвращает заимствованный адрес объекта или элемента.
    T *get() const { return pointer; }
    // Возвращает ссылку на объект по адресу.
    T &operator*() const { return *pointer; }
    // Возвращает адрес объекта для доступа стрелкой.
    T *operator->() const { return pointer; }
    // Проверяет, есть ли адрес для доступа.
    explicit operator bool() const { return pointer != nullptr; }
};

template <class T> class PointerAccess<T[]> : protected PointerAccess<T> {
  protected:
    using PointerAccess<T>::pointer;
    using PointerAccess<T>::swap_pointer;

    // Сохраняет адрес первого элемента управляемого массива.
    explicit PointerAccess(T *value = nullptr) : PointerAccess<T>(value) {}
    // Копирует адрес первого элемента из источника.
    PointerAccess(const PointerAccess &) = default;
    // Переносит адрес массива и обнуляет источник.
    PointerAccess(PointerAccess &&) = default;
    // Завершает работу оболочки доступа к массиву.
    ~PointerAccess() = default;

  public:
    using PointerAccess<T>::get;
    using PointerAccess<T>::operator bool;

    // Возвращает ссылку на элемент по индексу.
    T &operator[](std::size_t index) const { return pointer[index]; }
};
