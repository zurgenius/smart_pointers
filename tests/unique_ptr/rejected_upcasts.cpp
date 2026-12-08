#include "unique_ptr.h"

int main() {
    //prepare
    struct Base {};
    struct Derived : Base {};

#if defined(REJECT_RAW)
    Derived *raw = nullptr;

    //act
    UniquePtr<Base> pointer(raw);
#elif defined(REJECT_MOVE)
    UniquePtr<Derived> source;

    //act
    UniquePtr<Base> pointer(std::move(source));
#elif defined(REJECT_REPLACE)
    UniquePtr<Base> pointer;
    UniquePtr<Derived> source;

    //act
    pointer.replace_resource(std::move(source));
#endif

    //assert
    //  CTest проверяет, что компилятор отклонил операцию.
}
