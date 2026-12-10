#pragma once

#include <cstddef>
#include <type_traits>
#include <utility>

struct SharedPtrControlBlockBase {
    int owners = 1;

    virtual ~SharedPtrControlBlockBase() = default;
};

template <class T> struct SharedPtrControlBlock : SharedPtrControlBlockBase {
    T *object;

    SharedPtrControlBlock(T *value) : object(value) {}

    ~SharedPtrControlBlock() override { delete object; }
};

template <class T> struct SharedPtrControlBlock<T[]> : SharedPtrControlBlockBase {
    T *array;

    SharedPtrControlBlock(T *value) : array(value) {}

    ~SharedPtrControlBlock() override { delete[] array; }
};

class SharedPtrOwner {
  protected:
    SharedPtrControlBlockBase *block = nullptr;

    // Конструкторы и деструктор
    SharedPtrOwner() = default;

    SharedPtrOwner(const SharedPtrOwner &other) : block(other.block) {
        if (block) {
            ++block->owners;
        }
    }

    SharedPtrOwner(SharedPtrOwner &&other) : block(other.block) { other.block = nullptr; }

    ~SharedPtrOwner() { replace_block(nullptr); }

    // Операции владения
    void swap_blocks(SharedPtrOwner &other) { block = std::exchange(other.block, block); }

    void replace_block(SharedPtrControlBlockBase *replacement) {
        SharedPtrControlBlockBase *old = block;
        block = replacement;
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
    void create_resource();
    void create_resource(const T &value);
    void replace_resource(SharedPtr other);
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
    void create_resource(std::size_t size);
    void replace_resource(SharedPtr other);
    void swap(SharedPtr &other);
};

#include "detail/shared_ptr.tpp"
