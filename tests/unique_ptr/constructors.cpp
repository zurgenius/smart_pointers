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

TEST(UniquePtrConstructors, RawConstructorRejectsMatchingType) {
    //prepare

    //act
    const bool allowed = can_construct<UniquePtr<int>, int *>(0);

    //assert
    EXPECT_FALSE(allowed);
}

TEST(UniquePtrConstructors, FactoryCreatesObjectWithGivenValue) {
    //prepare
    const int value = 42;

    //act
    const UniquePtr<int> pointer = ::make_unique<int>(value);

    //assert
    EXPECT_EQ(*pointer, value);
}

TEST(UniquePtrConstructors, MoveConstructorTransfersAddress) {
    //prepare
    UniquePtr<int> source = ::make_unique<int>(42);
    int *raw = source.get();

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
    UniquePtr<Derived> source = ::make_unique<Derived>();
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

TEST(UniquePtrConstructors, FactoryOwnerConvertsToBase) {
    //prepare
    struct Base {
        virtual ~Base() = default;
    };
    struct Derived : Base {};
    UniquePtr<Derived> source = ::make_unique<Derived>();
    Base *base = source.get();

    //act
    const UniquePtr<Base> result(std::move(source));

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

TEST(UniquePtrConstructors, ReplaceResourceRejectsRawAddress) {
    //prepare

    //act
    const bool allowed = can_replace_resource<UniquePtr<int>, int *>(0);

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
    UniquePtr<int> source = ::make_unique<int>(42);
    int *raw = source.get();

    //act
    const UniquePtr<const int> result = std::move(source);

    //assert
    EXPECT_EQ(result.get(), raw);
}
