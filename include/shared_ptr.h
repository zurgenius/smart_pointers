#pragma once

#include <cstddef>
#include <type_traits>
#include <utility>

struct SharedPtrControlBlock {
    int owners = 1;

    // Вызывает деструктор блока с нужным ресурсом.
    virtual ~SharedPtrControlBlock() = default;
};

class SharedPtrOwner {
  protected:
    SharedPtrControlBlock *block = nullptr;

    // Создаёт владельца без связи с блоком.
    SharedPtrOwner() = default;

    // Подключается к блоку и добавляет владельца.
    SharedPtrOwner(const SharedPtrOwner &other) : block(other.block) {
        if (block) {
            ++block->owners;
        }
    }

    // Забирает блок и обнуляет связь источника.
    SharedPtrOwner(SharedPtrOwner &&other) : block(other.block) { other.block = nullptr; }

    // Снимает долю владения при уничтожении указателя.
    ~SharedPtrOwner() { release_block(); }

    // Обменивает блоки без изменения числа владельцев.
    void swap_blocks(SharedPtrOwner &other) { block = std::exchange(other.block, block); }

    // Отсоединяется от блока и удаляет его при нуле.
    void release_block() {
        SharedPtrControlBlock *old = block;
        block = nullptr;
        if (old && --old->owners == 0) {
            delete old;
        }
    }
};

template <class T> class SharedPtr : public SharedPtrOwner {
    T *pointer = nullptr;

    // Можно ли инициализировать T* из U*?
    template <class U> using Compatible = std::enable_if_t<std::is_convertible_v<U *, T *>>;

  public:
    // Конструкторы и деструктор

    // Создаёт пустой указатель без управляющего блока.
    SharedPtr() = default;

    // Принимает объект и создаёт управляющий блок.
    template <class U, class = Compatible<U>> explicit SharedPtr(U *value);

    // Копирует адрес и добавляет владельца блока.
    SharedPtr(const SharedPtr &other);

    // Забирает адрес и блок, обнуляя источник.
    SharedPtr(SharedPtr &&other);

    // Копирует владение с преобразованием адреса доступа.
    template <class U, class = Compatible<U>> SharedPtr(const SharedPtr<U> &other);

    // Переносит владение с преобразованием адреса доступа.
    template <class U, class = Compatible<U>> SharedPtr(SharedPtr<U> &&other);

    // Снимает долю владения при уничтожении указателя.
    ~SharedPtr();

    // Доступ

    // Возвращает сырой адрес без передачи владения.
    T *get() const;

    // Возвращает ссылку на объект по адресу.
    T &operator*() const;

    // Возвращает адрес для доступа к членам объекта.
    T *operator->() const;

    // Проверяет, есть ли объект во владении.
    explicit operator bool() const;

    // Операции владения

    // Принимает новую долю владения и снимает прежнюю.
    SharedPtr &operator=(SharedPtr other);

    // Обнуляет адрес и снимает долю владения.
    void reset();

    // Принимает новый объект и освобождает прежнюю долю.
    template <class U, class = Compatible<U>> void reset(U *value);

    // Обменивает адреса доступа и управляющие блоки.
    void swap(SharedPtr &other);
};

template <class T> class SharedPtr<T[]> : public SharedPtrOwner {
    T *pointer = nullptr;

    // Можно ли инициализировать T (*)[] из U (*)[]?
    template <class U> using Compatible = std::enable_if_t<std::is_convertible_v<U (*)[], T (*)[]>>;

  public:
    // Конструкторы и деструктор

    // Создаёт пустой указатель на массив элементов.
    SharedPtr() = default;

    // Принимает массив и создаёт управляющий блок.
    template <class U, class = Compatible<U>> explicit SharedPtr(U *value);

    // Копирует адрес массива и добавляет владельца.
    SharedPtr(const SharedPtr &other);

    // Забирает массив и оставляет источник пустым.
    SharedPtr(SharedPtr &&other);

    // Копирует владение с допустимым преобразованием элементов.
    template <class U, class = Compatible<U>> SharedPtr(const SharedPtr<U[]> &other);

    // Переносит массив с допустимым преобразованием элементов.
    template <class U, class = Compatible<U>> SharedPtr(SharedPtr<U[]> &&other);

    // Снимает долю владения при уничтожении указателя.
    ~SharedPtr();

    // Доступ

    // Возвращает сырой адрес первого элемента массива.
    T *get() const;

    // Возвращает ссылку на элемент по индексу.
    T &operator[](std::size_t index) const;

    // Проверяет, есть ли массив во владении.
    explicit operator bool() const;

    // Операции владения

    // Принимает новую долю владения и снимает прежнюю.
    SharedPtr &operator=(SharedPtr other);

    // Обнуляет адрес массива и снимает долю владения.
    void reset();

    // Принимает новый массив и освобождает прежнюю долю.
    template <class U, class = Compatible<U>> void reset(U *value);

    // Обменивает адреса массивов и управляющие блоки.
    void swap(SharedPtr &other);
};

#include "detail/shared_ptr.tpp"
