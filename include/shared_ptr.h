#pragma once

#include <cstddef>
#include <type_traits>
#include <utility>

struct SharedPtrControlBlock {
    int owners = 1;

    virtual ~SharedPtrControlBlock() = default;
};

class SharedPtrOwner {
  protected:
    SharedPtrControlBlock *block = nullptr;

    // Конструкторы и деструктор
    SharedPtrOwner() = default;

    SharedPtrOwner(SharedPtrControlBlock *value) : block(value) {}

    SharedPtrOwner(const SharedPtrOwner &other) : block(other.block) {
        if (block) {
            ++block->owners;
        }
    }

    SharedPtrOwner(SharedPtrOwner &&other) : block(other.block) { other.block = nullptr; }

    ~SharedPtrOwner() { release_block(); }

    // Операции владения
    void swap_blocks(SharedPtrOwner &other) { block = std::exchange(other.block, block); }

    void release_block() {
        SharedPtrControlBlock *old = block;
        block = nullptr;
        if (old && --old->owners == 0) {
            delete old;
        }
    }
};

template <class T> class SharedPtr : public SharedPtrOwner {
  private:
    T *pointer = nullptr;

    // Можно ли инициализировать T* из U*?
    // Управляющий блок уничтожает объект по исходному типу U.
    template <class U> using Compatible = std::enable_if_t<std::is_convertible_v<U *, T *>>;

  public:
    // Конструкторы и деструктор
    SharedPtr() = default;
    template <class U, class = Compatible<U>> SharedPtr(U *value);
    SharedPtr(const SharedPtr &other);
    SharedPtr(SharedPtr &&other);
    template <class U, class = Compatible<U>> SharedPtr(const SharedPtr<U> &other);
    template <class U, class = Compatible<U>> SharedPtr(SharedPtr<U> &&other);
    ~SharedPtr();

    // Доступ
    T *get() const;
    T &operator*() const;
    T *operator->() const;
    operator bool() const;

    // Операции владения
    SharedPtr &operator=(SharedPtr other);
    void delete_ownership();
    template <class U, class = Compatible<U>> void replace_resource(U *value);
    void swap(SharedPtr &other);
};

template <class T> class SharedPtr<T[]> : public SharedPtrOwner {
  private:
    T *pointer = nullptr;

    // Можно ли инициализировать T (*)[] из U (*)[]?
    template <class U> using Compatible = std::enable_if_t<std::is_convertible_v<U (*)[], T (*)[]>>;

  public:
    // Конструкторы и деструктор
    SharedPtr() = default;
    template <class U, class = Compatible<U>> SharedPtr(U *value);
    SharedPtr(const SharedPtr &other);
    SharedPtr(SharedPtr &&other);
    template <class U, class = Compatible<U>> SharedPtr(const SharedPtr<U[]> &other);
    template <class U, class = Compatible<U>> SharedPtr(SharedPtr<U[]> &&other);
    ~SharedPtr();

    // Доступ
    T *get() const;
    T &operator[](std::size_t index) const;
    operator bool() const;

    // Операции владения
    SharedPtr &operator=(SharedPtr other);
    void delete_ownership();
    template <class U, class = Compatible<U>> void replace_resource(U *value);
    void swap(SharedPtr &other);
};

#include "detail/shared_ptr.tpp"
