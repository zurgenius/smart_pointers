#pragma once

#include <cstddef>
#include <type_traits>
#include <utility>

// Объявляет источник для проверки преобразования компилятором.
template <class T> T shared_ptr_source();

// Проверяет, принимает ли параметр указатель источника.
template <class T> char shared_ptr_accept(T);

// Сравнивает тип аргумента с типом значения.
template <class T, class U> constexpr bool shared_ptr_same_type(U) { return std::is_same_v<T, U>; }

struct SharedPtrControlBlock {
    int owners = 1;

    // Вызывает деструктор блока с нужным ресурсом.
    virtual ~SharedPtrControlBlock() = default;
};

template <class T> struct SharedPtrObjectBlock : SharedPtrControlBlock {
    T *object;

    // Запоминает объект вместе с исходным типом.
    explicit SharedPtrObjectBlock(T *value) : object(value) {}

    // Уничтожает объект через указатель исходного типа.
    ~SharedPtrObjectBlock() override { delete object; }
};

template <class T> struct SharedPtrArrayBlock : SharedPtrControlBlock {
    T *array;

    // Запоминает адрес первого элемента управляемого массива.
    explicit SharedPtrArrayBlock(T *value) : array(value) {}

    // Уничтожает все элементы и освобождает массив.
    ~SharedPtrArrayBlock() override { delete[] array; }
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

    // Снимает долю владения при уничтожении указателя.
    ~SharedPtrOwner() { release_block(); }
};

template <class T> class SharedPtr : public SharedPtrOwner {
    T *pointer = nullptr;

    template <class U>
    using Compatible = char[sizeof(shared_ptr_accept<T *>(shared_ptr_source<U *>()))];

  public:
    // Создаёт пустой указатель без управляющего блока.
    SharedPtr() = default;

    // Создаёт пустой указатель из значения nullptr.
    template <class Null, class = std::enable_if_t<shared_ptr_same_type<Null>(nullptr)>>
    SharedPtr(Null) {}

    // Принимает объект и создаёт управляющий блок.
    template <class U, class = Compatible<U>> explicit SharedPtr(U *value) : pointer(value) {
        if (value) {
            try {
                block = new SharedPtrObjectBlock<U>(value);
            } catch (...) {
                delete value;
                throw;
            }
        }
    }

    // Копирует адрес и добавляет владельца блока.
    SharedPtr(const SharedPtr &other) : SharedPtrOwner(other), pointer(other.pointer) {}

    // Забирает адрес и блок, обнуляя источник.
    SharedPtr(SharedPtr &&other) : SharedPtrOwner(std::move(other)), pointer(other.pointer) {
        other.pointer = nullptr;
    }

    // Копирует владение с преобразованием адреса доступа.
    template <class U, class = Compatible<U>>
    SharedPtr(const SharedPtr<U> &other) : SharedPtrOwner(other), pointer(other.get()) {}

    // Переносит владение с преобразованием адреса доступа.
    template <class U, class = Compatible<U>>
    SharedPtr(SharedPtr<U> &&other) : SharedPtrOwner(std::move(other)), pointer(other.get()) {
        other.reset();
    }

    // Принимает новую долю владения и снимает прежнюю.
    SharedPtr &operator=(SharedPtr other) {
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

    // Проверяет, есть ли объект во владении.
    explicit operator bool() const { return pointer != nullptr; }

    // Обнуляет адрес и снимает долю владения.
    void reset() {
        pointer = nullptr;
        release_block();
    }

    // Сбрасывает владение при явной передаче nullptr.
    template <class Null, class = std::enable_if_t<shared_ptr_same_type<Null>(nullptr)>>
    void reset(Null) {
        reset();
    }

    // Принимает новый объект и освобождает прежнюю долю.
    template <class U, class = Compatible<U>> void reset(U *value) {
        if (value != pointer) {
            SharedPtr incoming(value);
            swap(incoming);
        }
    }

    // Обменивает адреса доступа и управляющие блоки.
    void swap(SharedPtr &other) {
        pointer = std::exchange(other.pointer, pointer);
        swap_blocks(other);
    }

    // Снимает долю владения при уничтожении указателя.
    ~SharedPtr() { reset(); }
};

template <class T> class SharedPtr<T[]> : public SharedPtrOwner {
    T *pointer = nullptr;

    template <class U>
    using Compatible = char[sizeof(shared_ptr_accept<T (*)[]>(shared_ptr_source<U (*)[]>()))];

  public:
    // Создаёт пустой указатель на массив элементов.
    SharedPtr() = default;

    // Создаёт пустой указатель из значения nullptr.
    template <class Null, class = std::enable_if_t<shared_ptr_same_type<Null>(nullptr)>>
    SharedPtr(Null) {}

    // Принимает массив и создаёт управляющий блок.
    template <class U, class = Compatible<U>> explicit SharedPtr(U *value) : pointer(value) {
        if (value) {
            try {
                block = new SharedPtrArrayBlock<U>(value);
            } catch (...) {
                delete[] value;
                throw;
            }
        }
    }

    // Копирует адрес массива и добавляет владельца.
    SharedPtr(const SharedPtr &other) : SharedPtrOwner(other), pointer(other.pointer) {}

    // Забирает массив и оставляет источник пустым.
    SharedPtr(SharedPtr &&other) : SharedPtrOwner(std::move(other)), pointer(other.pointer) {
        other.pointer = nullptr;
    }

    // Копирует владение с допустимым преобразованием элементов.
    template <class U, class = Compatible<U>>
    SharedPtr(const SharedPtr<U[]> &other) : SharedPtrOwner(other), pointer(other.get()) {}

    // Переносит массив с допустимым преобразованием элементов.
    template <class U, class = Compatible<U>>
    SharedPtr(SharedPtr<U[]> &&other) : SharedPtrOwner(std::move(other)), pointer(other.get()) {
        other.reset();
    }

    // Принимает новую долю владения и снимает прежнюю.
    SharedPtr &operator=(SharedPtr other) {
        swap(other);
        other.reset();
        return *this;
    }

    // Возвращает сырой адрес первого элемента массива.
    T *get() const { return pointer; }

    // Возвращает ссылку на элемент по индексу.
    T &operator[](std::size_t index) const { return pointer[index]; }

    // Проверяет, есть ли массив во владении.
    explicit operator bool() const { return pointer != nullptr; }

    // Обнуляет адрес массива и снимает долю владения.
    void reset() {
        pointer = nullptr;
        release_block();
    }

    // Сбрасывает владение при явной передаче nullptr.
    template <class Null, class = std::enable_if_t<shared_ptr_same_type<Null>(nullptr)>>
    void reset(Null) {
        reset();
    }

    // Принимает новый массив и освобождает прежнюю долю.
    template <class U, class = Compatible<U>> void reset(U *value) {
        if (value != pointer) {
            SharedPtr incoming(value);
            swap(incoming);
        }
    }

    // Обменивает адреса массивов и управляющие блоки.
    void swap(SharedPtr &other) {
        pointer = std::exchange(other.pointer, pointer);
        swap_blocks(other);
    }

    // Снимает долю владения при уничтожении указателя.
    ~SharedPtr() { reset(); }
};
