#include "shared_ptr.h"

#include <gtest/gtest.h>

TEST(SharedPtrAccess, GetReturnsNullForEmptyPointer) {
    //prepare
    const SharedPtr<int> pointer;

    //act
    int *address = pointer.get();

    //assert
    EXPECT_EQ(address, nullptr);
}

TEST(SharedPtrAccess, GetReturnsOwnedAddress) {
    //prepare
    const SharedPtr<int> pointer = ::make_shared<int>(42);
    int *raw = &*pointer;

    //act
    int *address = pointer.get();

    //assert
    EXPECT_EQ(address, raw);
}

TEST(SharedPtrAccess, DereferenceReadsValue) {
    //prepare
    const SharedPtr<int> pointer = ::make_shared<int>(42);

    //act
    int value = *pointer;

    //assert
    EXPECT_EQ(value, 42);
}

TEST(SharedPtrAccess, DereferenceAllowsWriting) {
    //prepare
    const SharedPtr<int> pointer = ::make_shared<int>(7);
    int *raw = pointer.get();

    //act
    *pointer = 42;

    //assert
    EXPECT_EQ(*raw, 42);
}

TEST(SharedPtrAccess, ArrowReadsMember) {
    //prepare
    struct Point {
        int x;
    };
    const SharedPtr<Point> pointer = ::make_shared<Point>(Point{42});

    //act
    int value = pointer->x;

    //assert
    EXPECT_EQ(value, 42);
}

TEST(SharedPtrAccess, ArrowAllowsWriting) {
    //prepare
    struct Point {
        int x;
    };
    const SharedPtr<Point> pointer = ::make_shared<Point>(Point{7});
    Point *raw = pointer.get();

    //act
    pointer->x = 42;

    //assert
    EXPECT_EQ(raw->x, 42);
}

TEST(SharedPtrAccess, BoolIsFalseForEmptyPointer) {
    //prepare
    const SharedPtr<int> pointer;

    //act
    const bool has_value = static_cast<bool>(pointer);

    //assert
    EXPECT_FALSE(has_value);
}

TEST(SharedPtrAccess, BoolIsTrueForOwnedObject) {
    //prepare
    const SharedPtr<int> pointer = ::make_shared<int>(42);

    //act
    const bool has_value = static_cast<bool>(pointer);

    //assert
    EXPECT_TRUE(has_value);
}
