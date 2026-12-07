#include "shared_ptr.h"

#include "../can_use.h"

#include <gtest/gtest.h>
#include <utility>

TEST(SharedPtrConstructors, DefaultConstructorIsEmpty) {
    //prepare

    //act
    const SharedPtr<int> pointer;

    //assert
    EXPECT_EQ(pointer.get(), nullptr);
}

TEST(SharedPtrConstructors, NullptrConstructorIsEmpty) {
    //prepare

    //act
    const SharedPtr<int> pointer = nullptr;

    //assert
    EXPECT_EQ(pointer.get(), nullptr);
}

TEST(SharedPtrConstructors, RawConstructorIsEmptyForTypedNull) {
    //prepare
    int *raw = nullptr;

    //act
    const SharedPtr<int> pointer(raw);

    //assert
    EXPECT_EQ(pointer.get(), nullptr);
}

TEST(SharedPtrConstructors, RawConstructorStoresAddress) {
    //prepare
    int *raw = new int(42);

    //act
    const SharedPtr<int> pointer(raw);

    //assert
    EXPECT_EQ(pointer.get(), raw);
}

TEST(SharedPtrConstructors, MoveConstructorTransfersAddress) {
    //prepare
    int *raw = new int(42);
    SharedPtr<int> source(raw);

    //act
    const SharedPtr<int> result(std::move(source));

    //assert
    EXPECT_EQ(result.get(), raw);
    EXPECT_EQ(source.get(), nullptr);
}

TEST(SharedPtrConstructors, MoveConstructorAcceptsEmptySource) {
    //prepare
    SharedPtr<int> source;

    //act
    const SharedPtr<int> result(std::move(source));

    //assert
    EXPECT_EQ(result.get(), nullptr);
}

TEST(SharedPtrConstructors, ConvertingMoveAdjustsBaseAddress) {
    //prepare
    struct Left {
        virtual ~Left() = default;
    };
    struct Base {
        virtual ~Base() = default;
    };
    struct Derived : Left, Base {};
    SharedPtr<Derived> source(new Derived());
    Base *raw = source.get();

    //act
    const SharedPtr<Base> result(std::move(source));

    //assert
    EXPECT_EQ(result.get(), raw);
    EXPECT_EQ(source.get(), nullptr);
}

TEST(SharedPtrConstructors, ConvertingMoveAcceptsEmptySource) {
    //prepare
    struct Base {
        virtual ~Base() = default;
    };
    struct Derived : Base {};
    SharedPtr<Derived> source;

    //act
    const SharedPtr<Base> result(std::move(source));

    //assert
    EXPECT_EQ(result.get(), nullptr);
}

TEST(SharedPtrConstructors, RawConstructorAcceptsDerivedAddress) {
    //prepare
    struct Base {
        virtual ~Base() = default;
    };
    struct Derived : Base {};
    Derived *raw = new Derived();
    Base *base = raw;

    //act
    const SharedPtr<Base> result(raw);

    //assert
    EXPECT_EQ(result.get(), base);
}

TEST(SharedPtrConstructors, ConvertingConstructorRejectsDowncast) {
    //prepare
    struct Base {
        virtual ~Base() = default;
    };
    struct Derived : Base {};

    //act
    const bool allowed = can_construct<SharedPtr<Derived>, SharedPtr<Base>>(0);

    //assert
    EXPECT_FALSE(allowed);
}

TEST(SharedPtrConstructors, RawConstructorRejectsUnrelatedType) {
    //prepare

    //act
    const bool allowed = can_construct<SharedPtr<int>, double *>(0);

    //assert
    EXPECT_FALSE(allowed);
}

TEST(SharedPtrConstructors, CopyConstructorSharesAddress) {
    //prepare
    int *raw = new int(42);
    const SharedPtr<int> source(raw);

    //act
    const SharedPtr<int> copy(source);

    //assert
    EXPECT_EQ(copy.get(), raw);
}

TEST(SharedPtrConstructors, CopyConstructorAcceptsEmptySource) {
    //prepare
    const SharedPtr<int> source;

    //act
    const SharedPtr<int> copy(source);

    //assert
    EXPECT_EQ(copy.get(), nullptr);
}

TEST(SharedPtrConstructors, ConvertingCopySharesBaseSubobject) {
    //prepare
    struct Base {};
    struct Derived : Base {};
    const SharedPtr<Derived> source(new Derived());
    Base *expected = source.get();

    //act
    const SharedPtr<Base> result = source;

    //assert
    EXPECT_EQ(result.get(), expected);
}

TEST(SharedPtrConstructors, ConvertingCopyAcceptsEmptySource) {
    //prepare
    struct Base {};
    struct Derived : Base {};
    const SharedPtr<Derived> source;

    //act
    const SharedPtr<Base> result = source;

    //assert
    EXPECT_EQ(result.get(), nullptr);
}

TEST(SharedPtrConstructors, ConvertingCopyAddsConst) {
    //prepare
    const SharedPtr<int> source(new int(42));

    //act
    const SharedPtr<const int> result = source;

    //assert
    EXPECT_EQ(result.get(), source.get());
}

TEST(SharedPtrConstructors, ConvertingCopyRejectsUnrelatedOwner) {
    //prepare

    //act
    const bool allowed = can_construct<SharedPtr<int>, const SharedPtr<double> &>(0);

    //assert
    EXPECT_FALSE(allowed);
}

TEST(SharedPtrConstructors, ConvertingCopyRejectsPrivateBase) {
    //prepare
    struct Base {};
    class Derived : Base {};

    //act
    const bool allowed = can_construct<SharedPtr<Base>, const SharedPtr<Derived> &>(0);

    //assert
    EXPECT_FALSE(allowed);
}
