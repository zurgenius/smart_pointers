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
    int *raw = new int(42);
    const SharedPtr<int> pointer(raw);

    //act
    int *address = pointer.get();

    //assert
    EXPECT_EQ(address, raw);
}

TEST(SharedPtrAccess, DereferenceReadsValue) {
    //prepare
    const SharedPtr<int> pointer(new int(42));

    //act
    int value = *pointer;

    //assert
    EXPECT_EQ(value, 42);
}

TEST(SharedPtrAccess, DereferenceAllowsWriting) {
    //prepare
    const SharedPtr<int> pointer(new int(7));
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
    const SharedPtr<Point> pointer(new Point{42});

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
    const SharedPtr<Point> pointer(new Point{7});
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
    const SharedPtr<int> pointer(new int(42));

    //act
    const bool has_value = static_cast<bool>(pointer);

    //assert
    EXPECT_TRUE(has_value);
}
