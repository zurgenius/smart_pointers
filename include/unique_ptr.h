#pragma once

#include <cstddef>
#include <type_traits>
#include <utility>

// Объявляет источник для проверки преобразования компилятором.
template <class T> T unique_ptr_source();

// Проверяет, принимает ли параметр указатель источника.
template <class T> char unique_ptr_accept(T);

// Сравнивает тип аргумента с типом значения.
template <class T, class U> constexpr bool unique_ptr_same_type(U) { return std::is_same_v<T, U>; }

template <class T> struct UniquePtrDestructorCheck : T {
    // Требует виртуального деструктора у базового типа.
    ~UniquePtrDestructorCheck() override = default;
};

template <class T> class UniquePtr {
    T *pointer = nullptr;

    template <class U>
    using CanOwn = char[sizeof(unique_ptr_accept<T *>(unique_ptr_source<U *>()))];

    // Проверяет виртуальный деструктор при смене типа.
    template <class U> static void check_deletion() {
        if constexpr (!std::is_same_v<const volatile U, const volatile T>) {
            static_cast<void>(sizeof(UniquePtrDestructorCheck<T>));
        }
    }

  public:
    // Создаёт пустой указатель для единоличного владения.
    UniquePtr() = default;

    // Создаёт пустой указатель из значения nullptr.
    template <class Null, class = std::enable_if_t<unique_ptr_same_type<Null>(nullptr)>>
    UniquePtr(Null) {}

    // Принимает сырой адрес в единоличное владение.
    template <class U, class = CanOwn<U>> explicit UniquePtr(U *value) : pointer(value) {
        check_deletion<U>();
    }

    // Запрещает копировать указатель с единоличным владением.
    UniquePtr(const UniquePtr &) = delete;

    // Забирает адрес и оставляет источник пустым.
    UniquePtr(UniquePtr &&other) : pointer(other.release()) {}

    // Переносит владение и преобразует адрес доступа.
    template <class U, class = CanOwn<U>>
    UniquePtr(UniquePtr<U> &&other) : UniquePtr(other.release()) {}

    // Принимает новый ресурс и освобождает старый.
    UniquePtr &operator=(UniquePtr other) {
        swap(other);
        other.reset();
        return *this;
    }

    // Возвращает сырой адрес без передачи владения.
    T *get() const { return pointer; }

    // Возвращает ссылку на объект по адресу.
    T &operator*() const { return *pointer; }

    // Возвращает адрес для доступа к членам объекта.
    T *operator->() const { return pointer; }

    // Проверяет, владеет ли указатель каким-нибудь объектом.
    explicit operator bool() const { return pointer != nullptr; }

    // Обнуляет адрес и уничтожает прежний объект.
    void reset() {
        T *empty = nullptr;
        reset(empty);
    }

    // Сбрасывает владение при явной передаче nullptr.
    template <class Null, class = std::enable_if_t<unique_ptr_same_type<Null>(nullptr)>>
    void reset(Null) {
        reset();
    }

    // Принимает новый адрес и уничтожает прежний объект.
    template <class U, class = CanOwn<U>, std::size_t = sizeof(U)> void reset(U *value) {
        check_deletion<U>();
        if (pointer != value) {
            T *old = pointer;
            pointer = value;
            delete old;
        }
    }

    // Обменивает адреса двух указателей без удаления.
    void swap(UniquePtr &other) { pointer = std::exchange(other.pointer, pointer); }

    // Отдаёт сырой адрес без уничтожения объекта.
    T *release() {
        T *old = pointer;
        pointer = nullptr;
        return old;
    }

    // Уничтожает объект при завершении единоличного владения.
    ~UniquePtr() { reset(); }
};

template <class T> class UniquePtr<T[]> {
    T *pointer = nullptr;

    template <class U>
    using CanOwn = char[sizeof(unique_ptr_accept<T (*)[]>(unique_ptr_source<U (*)[]>()))];

  public:
    // Создаёт пустой указатель на массив элементов.
    UniquePtr() = default;

    // Создаёт пустой указатель из значения nullptr.
    template <class Null, class = std::enable_if_t<unique_ptr_same_type<Null>(nullptr)>>
    UniquePtr(Null) {}

    // Принимает адрес первого элемента массива во владение.
    template <class U, class = CanOwn<U>> explicit UniquePtr(U *value) : pointer(value) {}

    // Запрещает копировать указатель с единоличным владением.
    UniquePtr(const UniquePtr &) = delete;

    // Забирает массив и оставляет источник пустым.
    UniquePtr(UniquePtr &&other) : pointer(other.release()) {}

    // Переносит массив с допустимым преобразованием элементов.
    template <class U, class = CanOwn<U>>
    UniquePtr(UniquePtr<U[]> &&other) : pointer(other.release()) {}

    // Принимает новый массив и освобождает старый.
    UniquePtr &operator=(UniquePtr other) {
        swap(other);
        other.reset();
        return *this;
    }

    // Возвращает сырой адрес первого элемента массива.
    T *get() const { return pointer; }

    // Возвращает ссылку на элемент по индексу.
    T &operator[](std::size_t index) const { return pointer[index]; }

    // Проверяет, владеет ли указатель каким-нибудь массивом.
    explicit operator bool() const { return pointer != nullptr; }

    // Обнуляет адрес и уничтожает прежний массив.
    void reset() {
        T *empty = nullptr;
        reset(empty);
    }

    // Сбрасывает владение при явной передаче nullptr.
    template <class Null, class = std::enable_if_t<unique_ptr_same_type<Null>(nullptr)>>
    void reset(Null) {
        reset();
    }

    // Принимает новый массив и освобождает прежний.
    template <class U, class = CanOwn<U>, std::size_t = sizeof(U)> void reset(U *value) {
        if (pointer != value) {
            T *old = pointer;
            pointer = value;
            delete[] old;
        }
    }

    // Обменивает адреса двух указателей без удаления.
    void swap(UniquePtr &other) { pointer = std::exchange(other.pointer, pointer); }

    // Отдаёт сырой адрес без уничтожения массива.
    T *release() {
        T *old = pointer;
        pointer = nullptr;
        return old;
    }

    // Уничтожает массив при завершении единоличного владения.
    ~UniquePtr() { reset(); }
};
