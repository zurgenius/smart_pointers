#include <utility>

// UniquePtr для одиночных объектов.

// Конструкторы и деструктор

template <class T> template <class U, class> UniquePtr<T>::UniquePtr(U *value) : pointer(value) {
    check_deletion<U>();
}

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
    T *empty = nullptr;
    replace_resource(empty);
}

template <class T>
template <class U, class, std::size_t>
void UniquePtr<T>::replace_resource(U *value) {
    check_deletion<U>();
    if (pointer != value) {
        T *old = pointer;
        pointer = value;
        delete old;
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

// Приватные хелперы

template <class T>
template <class U, std::enable_if_t<std::is_same_v<const volatile U, const volatile T>, int>>
void UniquePtr<T>::check_deletion() {}

template <class T>
template <class U, std::enable_if_t<!std::is_same_v<const volatile U, const volatile T>, int>>
void UniquePtr<T>::check_deletion() {
    // при несовпадении типов проверяем что базового T виртуальный деструктор
    struct Check : T {
        ~Check() override = default;
    };
    static_cast<void>(sizeof(Check));
}

// UniquePtr для массивов.

// Конструкторы и деструктор

template <class T> template <class U, class> UniquePtr<T[]>::UniquePtr(U *value) : pointer(value) {}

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
    T *empty = nullptr;
    replace_resource(empty);
}

template <class T>
template <class U, class, std::size_t>
void UniquePtr<T[]>::replace_resource(U *value) {
    if (pointer != value) {
        T *old = pointer;
        pointer = value;
        delete[] old;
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
