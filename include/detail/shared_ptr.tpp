// Создаёт блок и освобождает ресурс при ошибке выделения.
template <class T, class U> SharedPtrControlBlockBase *make_shared_ptr_block(U *value) {
    if (!value) {
        return nullptr;
    }
    try {
        return new SharedPtrControlBlock<T>(value);
    } catch (...) {
        SharedPtrControlBlock<T> cleanup(value);
        throw;
    }
}

// SharedPtr для одиночных объектов.

// Конструкторы и деструктор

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
    other.delete_ownership();
}

template <class T> SharedPtr<T>::~SharedPtr() { delete_ownership(); }

// Доступ

template <class T> T *SharedPtr<T>::get() const { return pointer; }

template <class T> T &SharedPtr<T>::operator*() const { return *pointer; }

template <class T> T *SharedPtr<T>::operator->() const { return pointer; }

template <class T> SharedPtr<T>::operator bool() const { return pointer != nullptr; }

// Операции владения

template <class T> SharedPtr<T> &SharedPtr<T>::operator=(SharedPtr other) {
    swap(other);
    other.delete_ownership();
    return *this;
}

template <class T> void SharedPtr<T>::delete_ownership() {
    pointer = nullptr;
    replace_block(nullptr);
}

template <class T> void SharedPtr<T>::create_resource() {
    T *value = new T{};
    SharedPtrControlBlockBase *replacement = make_shared_ptr_block<T>(value);
    pointer = value;
    replace_block(replacement);
}

template <class T> void SharedPtr<T>::create_resource(const T &value) {
    T *object = new T(value);
    SharedPtrControlBlockBase *replacement = make_shared_ptr_block<T>(object);
    pointer = object;
    replace_block(replacement);
}

template <class T> void SharedPtr<T>::replace_resource(SharedPtr other) {
    *this = std::move(other);
}

template <class T> void SharedPtr<T>::swap(SharedPtr &other) {
    pointer = std::exchange(other.pointer, pointer);
    swap_blocks(other);
}

// SharedPtr для массивов.

// Конструкторы и деструктор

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
    other.delete_ownership();
}

template <class T> SharedPtr<T[]>::~SharedPtr() { delete_ownership(); }

// Доступ

template <class T> T *SharedPtr<T[]>::get() const { return pointer; }

template <class T> T &SharedPtr<T[]>::operator[](std::size_t index) const { return pointer[index]; }

template <class T> SharedPtr<T[]>::operator bool() const { return pointer != nullptr; }

// Операции владения

template <class T> SharedPtr<T[]> &SharedPtr<T[]>::operator=(SharedPtr other) {
    swap(other);
    other.delete_ownership();
    return *this;
}

template <class T> void SharedPtr<T[]>::delete_ownership() {
    pointer = nullptr;
    replace_block(nullptr);
}

template <class T> void SharedPtr<T[]>::create_resource(std::size_t size) {
    T *value = new T[size]{};
    SharedPtrControlBlockBase *replacement = make_shared_ptr_block<T[]>(value);
    pointer = value;
    replace_block(replacement);
}

template <class T> void SharedPtr<T[]>::replace_resource(SharedPtr other) {
    *this = std::move(other);
}

template <class T> void SharedPtr<T[]>::swap(SharedPtr &other) {
    pointer = std::exchange(other.pointer, pointer);
    swap_blocks(other);
}

// фабрика

template <class T> SharedPtr<T> make_shared() {
    SharedPtr<T> result;
    result.create_resource();
    return result;
}

template <class T> SharedPtr<T> make_shared(const T &value) {
    SharedPtr<T> result;
    result.create_resource(value);
    return result;
}

template <class T> SharedPtr<T[]> make_shared_array(std::size_t size) {
    SharedPtr<T[]> result;
    result.create_resource(size);
    return result;
}
