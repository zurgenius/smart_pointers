#include "unique_ptr.h"

#include "../can_use.h"

#include <gtest/gtest.h>
#include <utility>

TEST(UniquePtrConstructors, DefaultConstructorIsEmpty) {
    //prepare

    //act
    const UniquePtr<int> pointer;

    //assert
    EXPECT_EQ(pointer.get(), nullptr);
}

TEST(UniquePtrConstructors, NullptrConstructorIsEmpty) {
    //prepare

    //act
    const UniquePtr<int> pointer = nullptr;

    //assert
    EXPECT_EQ(pointer.get(), nullptr);
}

TEST(UniquePtrConstructors, RawConstructorIsEmptyForTypedNull) {
    //prepare
    int *raw = nullptr;

    //act
    const UniquePtr<int> pointer(raw);

    //assert
    EXPECT_EQ(pointer.get(), nullptr);
}

TEST(UniquePtrConstructors, RawConstructorStoresAddress) {
    //prepare
    int *raw = new int(42);

    //act
    const UniquePtr<int> pointer(raw);

    //assert
    EXPECT_EQ(pointer.get(), raw);
}

TEST(UniquePtrConstructors, MoveConstructorTransfersAddress) {
    //prepare
    int *raw = new int(42);
    UniquePtr<int> source(raw);

    //act
    const UniquePtr<int> result(std::move(source));

    //assert
    EXPECT_EQ(result.get(), raw);
    EXPECT_EQ(source.get(), nullptr);
}

TEST(UniquePtrConstructors, MoveConstructorAcceptsEmptySource) {
    //prepare
    UniquePtr<int> source;

    //act
    const UniquePtr<int> result(std::move(source));

    //assert
    EXPECT_EQ(result.get(), nullptr);
}

TEST(UniquePtrConstructors, ConvertingMoveAdjustsBaseAddress) {
    //prepare
    struct Left {
        virtual ~Left() = default;
    };
    struct Base {
        virtual ~Base() = default;
    };
    struct Derived : Left, Base {};
    UniquePtr<Derived> source(new Derived());
    Base *raw = source.get();

    //act
    const UniquePtr<Base> result(std::move(source));

    //assert
    EXPECT_EQ(result.get(), raw);
    EXPECT_EQ(source.get(), nullptr);
}

TEST(UniquePtrConstructors, ConvertingMoveAcceptsEmptySource) {
    //prepare
    struct Base {
        virtual ~Base() = default;
    };
    struct Derived : Base {};
    UniquePtr<Derived> source;

    //act
    const UniquePtr<Base> result(std::move(source));

    //assert
    EXPECT_EQ(result.get(), nullptr);
}

TEST(UniquePtrConstructors, RawConstructorAcceptsDerivedAddress) {
    //prepare
    struct Base {
        virtual ~Base() = default;
    };
    struct Derived : Base {};
    Derived *raw = new Derived();
    Base *base = raw;

    //act
    const UniquePtr<Base> result(raw);

    //assert
    EXPECT_EQ(result.get(), base);
}

TEST(UniquePtrConstructors, ConvertingConstructorRejectsDowncast) {
    //prepare
    struct Base {
        virtual ~Base() = default;
    };
    struct Derived : Base {};

    //act
    const bool allowed = can_construct<UniquePtr<Derived>, UniquePtr<Base>>(0);

    //assert
    EXPECT_FALSE(allowed);
}

TEST(UniquePtrConstructors, RawConstructorRejectsUnrelatedType) {
    //prepare

    //act
    const bool allowed = can_construct<UniquePtr<int>, double *>(0);

    //assert
    EXPECT_FALSE(allowed);
}

TEST(UniquePtrConstructors, CopyConstructorIsUnavailable) {
    //prepare

    //act
    const bool allowed = can_construct<UniquePtr<int>, const UniquePtr<int> &>(0);

    //assert
    EXPECT_FALSE(allowed);
}

TEST(UniquePtrConstructors, ConvertingMoveAddsConst) {
    //prepare
    UniquePtr<int> source(new int(42));
    int *raw = source.get();

    //act
    const UniquePtr<const int> result = std::move(source);

    //assert
    EXPECT_EQ(result.get(), raw);
}
