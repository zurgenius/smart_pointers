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
#elif defined(REJECT_RESET)
    UniquePtr<Base> pointer;
    Derived *raw = nullptr;

    //act
    pointer.reset(raw);
#endif

    //assert
    //  CTest проверяет, что компилятор отклонил операцию.
}
