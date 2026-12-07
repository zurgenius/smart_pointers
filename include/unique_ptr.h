#pragma once

#include <cstddef>
#include <type_traits>

template <class T> class UniquePtr {
    T *pointer = nullptr;

    // Можно ли инициализировать T* из U*?
    template <class U> using Compatible = std::enable_if_t<std::is_convertible_v<U *, T *>>;

  public:
    // Конструкторы и деструктор

    // Создаёт пустой указатель для единоличного владения.
    UniquePtr() = default;

    // Принимает сырой адрес в единоличное владение.
    template <class U, class = Compatible<U>> explicit UniquePtr(U *value);

    // Запрещает копировать указатель с единоличным владением.
    UniquePtr(const UniquePtr &) = delete;

    // Забирает адрес и оставляет источник пустым.
    UniquePtr(UniquePtr &&other);

    // Переносит владение и преобразует адрес доступа.
    template <class U, class = Compatible<U>> UniquePtr(UniquePtr<U> &&other);

    // Уничтожает объект при завершении единоличного владения.
    ~UniquePtr();

    // Доступ

    // Возвращает сырой адрес без передачи владения.
    T *get() const;

    // Возвращает ссылку на объект по адресу.
    T &operator*() const;

    // Возвращает адрес для доступа к членам объекта.
    T *operator->() const;

    // Проверяет, владеет ли указатель каким-нибудь объектом.
    explicit operator bool() const;

    // Операции владения

    // Принимает новый ресурс и освобождает старый.
    UniquePtr &operator=(UniquePtr other);

    // Обнуляет адрес и уничтожает прежний объект.
    void reset();

    // Принимает новый адрес и уничтожает прежний объект.
    template <class U, class = Compatible<U>, std::size_t = sizeof(U)> void reset(U *value);

    // Обменивает адреса двух указателей без удаления.
    void swap(UniquePtr &other);

    // Отдаёт сырой адрес без уничтожения объекта.
    T *release();

  private:
    // Совпадающие типы допускают удаление через указатель.
    template <class U,
              std::enable_if_t<std::is_same_v<const volatile U, const volatile T>, int> = 0>
    void check_deletion();

    // Требует виртуального деструктора при смене типа.
    template <class U,
              std::enable_if_t<!std::is_same_v<const volatile U, const volatile T>, int> = 0>
    void check_deletion();
};

template <class T> class UniquePtr<T[]> {
    T *pointer = nullptr;

    // Можно ли инициализировать T (*)[] из U (*)[]?
    template <class U> using Compatible = std::enable_if_t<std::is_convertible_v<U (*)[], T (*)[]>>;

  public:
    // Конструкторы и деструктор

    // Создаёт пустой указатель на массив элементов.
    UniquePtr() = default;

    // Принимает адрес первого элемента массива во владение.
    template <class U, class = Compatible<U>> explicit UniquePtr(U *value);

    // Запрещает копировать указатель с единоличным владением.
    UniquePtr(const UniquePtr &) = delete;

    // Забирает массив и оставляет источник пустым.
    UniquePtr(UniquePtr &&other);

    // Переносит массив с допустимым преобразованием элементов.
    template <class U, class = Compatible<U>> UniquePtr(UniquePtr<U[]> &&other);

    // Уничтожает массив при завершении единоличного владения.
    ~UniquePtr();

    // Доступ

    // Возвращает сырой адрес первого элемента массива.
    T *get() const;

    // Возвращает ссылку на элемент по индексу.
    T &operator[](std::size_t index) const;

    // Проверяет, владеет ли указатель каким-нибудь массивом.
    explicit operator bool() const;

    // Операции владения

    // Принимает новый массив и освобождает старый.
    UniquePtr &operator=(UniquePtr other);

    // Обнуляет адрес и уничтожает прежний массив.
    void reset();

    // Принимает новый массив и освобождает прежний.
    template <class U, class = Compatible<U>, std::size_t = sizeof(U)> void reset(U *value);

    // Обменивает адреса двух указателей без удаления.
    void swap(UniquePtr &other);

    // Отдаёт сырой адрес без уничтожения массива.
    T *release();
};

#include "detail/unique_ptr.tpp"
