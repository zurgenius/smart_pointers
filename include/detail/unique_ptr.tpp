#include <utility>

// UniquePtr для одиночных объектов.

// Конструкторы и деструктор

template <class T> UniquePtr<T>::UniquePtr(UniquePtr &&other) : pointer(other.release()) {}

template <class T>
template <class U, class>
UniquePtr<T>::UniquePtr(UniquePtr<U> &&other) : pointer(other.release()) {}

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

template <class T> void UniquePtr<T>::create_resource() {
    T *replacement = new T{};
    T *old = pointer;
    pointer = replacement;
    delete old;
}

template <class T> void UniquePtr<T>::create_resource(const T &value) {
    T *replacement = new T(value);
    T *old = pointer;
    pointer = replacement;
    delete old;
}

template <class T> void UniquePtr<T>::replace_resource(UniquePtr other) {
    *this = std::move(other);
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

template <class T> UniquePtr<T[]>::UniquePtr(UniquePtr &&other) : pointer(other.release()) {}

template <class T>
template <class U, class>
UniquePtr<T[]>::UniquePtr(UniquePtr<U[]> &&other) : pointer(other.release()) {}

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

template <class T> void UniquePtr<T[]>::create_resource(std::size_t size) {
    T *replacement = new T[size]{};
    T *old = pointer;
    pointer = replacement;
    delete[] old;
}

template <class T> void UniquePtr<T[]>::replace_resource(UniquePtr other) {
    *this = std::move(other);
}

template <class T> void UniquePtr<T[]>::swap(UniquePtr &other) {
    pointer = std::exchange(other.pointer, pointer);
}

template <class T> T *UniquePtr<T[]>::release() {
    T *old = pointer;
    pointer = nullptr;
    return old;
}

// фабрика

template <class T> UniquePtr<T> make_unique() {
    UniquePtr<T> result;
    result.create_resource();
    return result;
}

template <class T> UniquePtr<T> make_unique(const T &value) {
    UniquePtr<T> result;
    result.create_resource(value);
    return result;
}

template <class T> UniquePtr<T[]> make_unique_array(std::size_t size) {
    UniquePtr<T[]> result;
    result.create_resource(size);
    return result;
}
