#include "unique_ptr.h"

#include <gtest/gtest.h>

TEST(UniquePtrAccess, GetReturnsNullForEmptyPointer) {
    //prepare
    const UniquePtr<int> pointer;

    //act
    int *address = pointer.get();

    //assert
    EXPECT_EQ(address, nullptr);
}

TEST(UniquePtrAccess, GetReturnsOwnedAddress) {
    //prepare
    const UniquePtr<int> pointer = ::make_unique<int>(42);
    int *raw = &*pointer;

    //act
    int *address = pointer.get();

    //assert
    EXPECT_EQ(address, raw);
}

TEST(UniquePtrAccess, DereferenceReadsValue) {
    //prepare
    const UniquePtr<int> pointer = ::make_unique<int>(42);

    //act
    int value = *pointer;

    //assert
    EXPECT_EQ(value, 42);
}

TEST(UniquePtrAccess, DereferenceAllowsWriting) {
    //prepare
    const UniquePtr<int> pointer = ::make_unique<int>(7);
    int *raw = pointer.get();

    //act
    *pointer = 42;

    //assert
    EXPECT_EQ(*raw, 42);
}

TEST(UniquePtrAccess, ArrowReadsMember) {
    //prepare
    struct Point {
        int x;
    };
    const UniquePtr<Point> pointer = ::make_unique<Point>(Point{42});

    //act
    int value = pointer->x;

    //assert
    EXPECT_EQ(value, 42);
}

TEST(UniquePtrAccess, ArrowAllowsWriting) {
    //prepare
    struct Point {
        int x;
    };
    const UniquePtr<Point> pointer = ::make_unique<Point>(Point{7});
    Point *raw = pointer.get();

    //act
    pointer->x = 42;

    //assert
    EXPECT_EQ(raw->x, 42);
}

TEST(UniquePtrAccess, BoolIsFalseForEmptyPointer) {
    //prepare
    const UniquePtr<int> pointer;

    //act
    const bool has_value = static_cast<bool>(pointer);

    //assert
    EXPECT_FALSE(has_value);
}

TEST(UniquePtrAccess, BoolIsTrueForOwnedObject) {
    //prepare
    const UniquePtr<int> pointer = ::make_unique<int>(42);

    //act
    const bool has_value = static_cast<bool>(pointer);

    //assert
    EXPECT_TRUE(has_value);
}
