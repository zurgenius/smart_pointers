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

// SharedPtr для одиночных объектов.

// Конструкторы и деструктор

template <class T> template <class U, class> SharedPtr<T>::SharedPtr(U *value) : pointer(value) {
    if (value) {
        try {
            block = new SharedPtrObjectBlock<U>(value);
        } catch (...) {
            delete value;
            throw;
        }
    }
}

template <class T>
SharedPtr<T>::SharedPtr(const SharedPtr &other) : SharedPtrOwner(other), pointer(other.pointer) {}

template <class T>
SharedPtr<T>::SharedPtr(SharedPtr &&other)
    : SharedPtrOwner(std::move(other)), pointer(other.pointer) {
    other.pointer = nullptr;
}

template <class T>
template <class U, class>
SharedPtr<T>::SharedPtr(const SharedPtr<U> &other) : SharedPtrOwner(other), pointer(other.get()) {}

template <class T>
template <class U, class>
SharedPtr<T>::SharedPtr(SharedPtr<U> &&other)
    : SharedPtrOwner(std::move(other)), pointer(other.get()) {
    other.reset();
}

template <class T> SharedPtr<T>::~SharedPtr() { reset(); }

// Доступ

template <class T> T *SharedPtr<T>::get() const { return pointer; }

template <class T> T &SharedPtr<T>::operator*() const { return *pointer; }

template <class T> T *SharedPtr<T>::operator->() const { return pointer; }

template <class T> SharedPtr<T>::operator bool() const { return pointer != nullptr; }

// Операции владения

template <class T> SharedPtr<T> &SharedPtr<T>::operator=(SharedPtr other) {
    swap(other);
    other.reset();
    return *this;
}

template <class T> void SharedPtr<T>::reset() {
    pointer = nullptr;
    release_block();
}

template <class T> template <class U, class> void SharedPtr<T>::reset(U *value) {
    if (value != pointer) {
        SharedPtr incoming(value);
        swap(incoming);
    }
}

template <class T> void SharedPtr<T>::swap(SharedPtr &other) {
    pointer = std::exchange(other.pointer, pointer);
    swap_blocks(other);
}

// SharedPtr для массивов.

// Конструкторы и деструктор

template <class T> template <class U, class> SharedPtr<T[]>::SharedPtr(U *value) : pointer(value) {
    if (value) {
        try {
            block = new SharedPtrArrayBlock<U>(value);
        } catch (...) {
            delete[] value;
            throw;
        }
    }
}

template <class T>
SharedPtr<T[]>::SharedPtr(const SharedPtr &other) : SharedPtrOwner(other), pointer(other.pointer) {}

template <class T>
SharedPtr<T[]>::SharedPtr(SharedPtr &&other)
    : SharedPtrOwner(std::move(other)), pointer(other.pointer) {
    other.pointer = nullptr;
}

template <class T>
template <class U, class>
SharedPtr<T[]>::SharedPtr(const SharedPtr<U[]> &other)
    : SharedPtrOwner(other), pointer(other.get()) {}

template <class T>
template <class U, class>
SharedPtr<T[]>::SharedPtr(SharedPtr<U[]> &&other)
    : SharedPtrOwner(std::move(other)), pointer(other.get()) {
    other.reset();
}

template <class T> SharedPtr<T[]>::~SharedPtr() { reset(); }

// Доступ

template <class T> T *SharedPtr<T[]>::get() const { return pointer; }

template <class T> T &SharedPtr<T[]>::operator[](std::size_t index) const { return pointer[index]; }

template <class T> SharedPtr<T[]>::operator bool() const { return pointer != nullptr; }

// Операции владения

template <class T> SharedPtr<T[]> &SharedPtr<T[]>::operator=(SharedPtr other) {
    swap(other);
    other.reset();
    return *this;
}

template <class T> void SharedPtr<T[]>::reset() {
    pointer = nullptr;
    release_block();
}

template <class T> template <class U, class> void SharedPtr<T[]>::reset(U *value) {
    if (value != pointer) {
        SharedPtr incoming(value);
        swap(incoming);
    }
}

template <class T> void SharedPtr<T[]>::swap(SharedPtr &other) {
    pointer = std::exchange(other.pointer, pointer);
    swap_blocks(other);
}
