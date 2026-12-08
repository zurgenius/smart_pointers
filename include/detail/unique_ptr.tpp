#include <utility>

// UniquePtr для одиночных объектов.

// Конструкторы и деструктор

template <class T> template <class U, class> UniquePtr<T>::UniquePtr(U *value) : pointer(value) {}

template <class T> UniquePtr<T>::UniquePtr(UniquePtr &&other) : pointer(other.release()) {}

template <class T>
template <class U, class>
UniquePtr<T>::UniquePtr(UniquePtr<U> &&other) : UniquePtr(other.release()) {}

template <class T> UniquePtr<T>::~UniquePtr() { destroy_resource(); }

// Доступ

template <class T> T *UniquePtr<T>::get() const { return pointer; }

template <class T> T &UniquePtr<T>::operator*() const { return *pointer; }

template <class T> T *UniquePtr<T>::operator->() const { return pointer; }

template <class T> UniquePtr<T>::operator bool() const { return pointer != nullptr; }

// Операции владения

template <class T> UniquePtr<T> &UniquePtr<T>::operator=(UniquePtr other) {
    swap(other);
    other.destroy_resource();
    return *this;
}

template <class T> void UniquePtr<T>::destroy_resource() {
    // заставляет компилятор проверить, что полное определение T уже известно в месте, где компилируется удаление.
    static_cast<void>(sizeof(T));
    delete release();
}

template <class T>
template <class U, class, std::size_t>
void UniquePtr<T>::replace_resource(U *value) {
    if (pointer != value) {
        UniquePtr incoming(value);
        swap(incoming);
    }
}

template <class T> void UniquePtr<T>::swap(UniquePtr &other) {
    pointer = std::exchange(other.pointer, pointer);
}

template <class T> T *UniquePtr<T>::release() {
    T *old = pointer;
    pointer = nullptr;
    return old;
}

// UniquePtr для массивов.

// Конструкторы и деструктор

template <class T> template <class U, class> UniquePtr<T[]>::UniquePtr(U *value) : pointer(value) {}

template <class T> UniquePtr<T[]>::UniquePtr(UniquePtr &&other) : pointer(other.release()) {}

template <class T>
template <class U, class>
UniquePtr<T[]>::UniquePtr(UniquePtr<U[]> &&other) : UniquePtr(other.release()) {}

template <class T> UniquePtr<T[]>::~UniquePtr() { destroy_resource(); }

// Доступ

template <class T> T *UniquePtr<T[]>::get() const { return pointer; }

template <class T> T &UniquePtr<T[]>::operator[](std::size_t index) const { return pointer[index]; }

template <class T> UniquePtr<T[]>::operator bool() const { return pointer != nullptr; }

// Операции владения

template <class T> UniquePtr<T[]> &UniquePtr<T[]>::operator=(UniquePtr other) {
    swap(other);
    other.destroy_resource();
    return *this;
}

template <class T> void UniquePtr<T[]>::destroy_resource() {
    static_cast<void>(sizeof(T));
    delete[] release();
}

template <class T>
template <class U, class, std::size_t>
void UniquePtr<T[]>::replace_resource(U *value) {
    if (pointer != value) {
        UniquePtr incoming(value);
        swap(incoming);
    }
}

template <class T> void UniquePtr<T[]>::swap(UniquePtr &other) {
    pointer = std::exchange(other.pointer, pointer);
}

template <class T> T *UniquePtr<T[]>::release() {
    T *old = pointer;
    pointer = nullptr;
    return old;
}
