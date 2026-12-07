#pragma once

#include <cstddef>
#include <type_traits>

template <class T> class UniquePtr {
  private:
    T *pointer = nullptr;

    // Можно ли инициализировать T* из U*?
    template <class U> using Compatible = std::enable_if_t<std::is_convertible_v<U *, T *>>;

    // Запрещает владеть наследником через базу с невиртуальным деструктором.
    template <class U,
              std::enable_if_t<std::is_same_v<const volatile U, const volatile T>, int> = 0>
    void check_deletion();
    template <class U,
              std::enable_if_t<!std::is_same_v<const volatile U, const volatile T>, int> = 0>
    void check_deletion();

  public:
    // Конструкторы и деструктор
    UniquePtr() = default;
    template <class U, class = Compatible<U>> explicit UniquePtr(U *value);
    UniquePtr(const UniquePtr &) = delete;
    UniquePtr(UniquePtr &&other);
    template <class U, class = Compatible<U>> UniquePtr(UniquePtr<U> &&other);
    ~UniquePtr();

    // Доступ
    T *get() const;
    T &operator*() const;
    T *operator->() const;
    explicit operator bool() const;

    // Операции владения
    UniquePtr &operator=(UniquePtr other);
    void destroy_resource();
    template <class U, class = Compatible<U>, std::size_t = sizeof(U)>
    void replace_resource(U *value);
    void swap(UniquePtr &other);
    T *release();
};

template <class T> class UniquePtr<T[]> {
  private:
    T *pointer = nullptr;

    // Можно ли инициализировать T (*)[] из U (*)[]?
    template <class U> using Compatible = std::enable_if_t<std::is_convertible_v<U (*)[], T (*)[]>>;

  public:
    // Конструкторы и деструктор
    UniquePtr() = default;
    template <class U, class = Compatible<U>> explicit UniquePtr(U *value);
    UniquePtr(const UniquePtr &) = delete;
    UniquePtr(UniquePtr &&other);
    template <class U, class = Compatible<U>> UniquePtr(UniquePtr<U[]> &&other);
    ~UniquePtr();

    // Доступ
    T *get() const;
    T &operator[](std::size_t index) const;
    explicit operator bool() const;

    // Операции владения
    UniquePtr &operator=(UniquePtr other);
    void destroy_resource();
    template <class U, class = Compatible<U>, std::size_t = sizeof(U)>
    void replace_resource(U *value);
    void swap(UniquePtr &other);
    T *release();
};

#include "detail/unique_ptr.tpp"
