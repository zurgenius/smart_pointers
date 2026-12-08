#include "unique_ptr.h"

#include "../can_use.h"

#include <gtest/gtest.h>
#include <memory>
#include <utility>

TEST(UniquePtrArrays, DefaultConstructorIsEmpty) {
    //prepare

    //act
    const UniquePtr<int[]> pointer;

    //assert
    EXPECT_EQ(pointer.get(), nullptr);
}

TEST(UniquePtrArrays, FactoryValueInitializesElements) {
    //prepare
    const std::size_t size = 2;

    //act
    const UniquePtr<int[]> pointer = make_unique_array<int>(size);

    //assert
    EXPECT_EQ(pointer.get()[0], 0);
    EXPECT_EQ(pointer.get()[1], 0);
}

TEST(UniquePtrArrays, RawConstructorRejectsMatchingType) {
    //prepare

    //act
    const bool allowed = can_construct<UniquePtr<int[]>, int *>(0);

    //assert
    EXPECT_FALSE(allowed);
}

TEST(UniquePtrArrays, IndexReadsFirstElement) {
    //prepare
    const UniquePtr<int[]> pointer = make_unique_array<int>(2);
    pointer.get()[0] = 7;
    pointer.get()[1] = 42;

    //act
    int value = pointer[0];

    //assert
    EXPECT_EQ(value, 7);
}

TEST(UniquePtrArrays, IndexReadsLastElement) {
    //prepare
    const UniquePtr<int[]> pointer = make_unique_array<int>(2);
    pointer.get()[0] = 7;
    pointer.get()[1] = 42;

    //act
    int value = pointer[1];

    //assert
    EXPECT_EQ(value, 42);
}

TEST(UniquePtrArrays, IndexAllowsWriting) {
    //prepare
    const UniquePtr<int[]> pointer = make_unique_array<int>(2);
    int *raw = pointer.get();

    //act
    pointer[1] = 42;

    //assert
    EXPECT_EQ(raw[1], 42);
}

TEST(UniquePtrArrays, GetReturnsNullForEmptyPointer) {
    //prepare
    const UniquePtr<int[]> pointer;

    //act
    int *result = pointer.get();

    //assert
    EXPECT_EQ(result, nullptr);
}

TEST(UniquePtrArrays, GetReturnsFirstElementAddress) {
    //prepare
    const UniquePtr<int[]> pointer = make_unique_array<int>(2);
    int *raw = &pointer[0];

    //act
    int *result = pointer.get();

    //assert
    EXPECT_EQ(result, raw);
}

TEST(UniquePtrArrays, BoolIsFalseForEmptyPointer) {
    //prepare
    const UniquePtr<int[]> pointer;

    //act
    const bool has_value = static_cast<bool>(pointer);

    //assert
    EXPECT_FALSE(has_value);
}

TEST(UniquePtrArrays, BoolIsTrueForOwnedArray) {
    //prepare
    const UniquePtr<int[]> pointer = make_unique_array<int>(2);

    //act
    const bool has_value = static_cast<bool>(pointer);

    //assert
    EXPECT_TRUE(has_value);
}

TEST(UniquePtrArrays, MoveConstructorTransfersArray) {
    //prepare
    UniquePtr<int[]> source = make_unique_array<int>(2);
    int *raw = source.get();

    //act
    const UniquePtr<int[]> result(std::move(source));

    //assert
    EXPECT_EQ(result.get(), raw);
    EXPECT_EQ(source.get(), nullptr);
}

TEST(UniquePtrArrays, MoveConstructorAcceptsEmptySource) {
    //prepare
    UniquePtr<int[]> source;

    //act
    const UniquePtr<int[]> result(std::move(source));

    //assert
    EXPECT_EQ(result.get(), nullptr);
}

TEST(UniquePtrArrays, ConvertingMoveAddsConst) {
    //prepare
    UniquePtr<int[]> source = make_unique_array<int>(2);
    int *raw = source.get();

    //act
    const UniquePtr<const int[]> result(std::move(source));

    //assert
    EXPECT_EQ(result.get(), raw);
    EXPECT_EQ(source.get(), nullptr);
}

TEST(UniquePtrArrays, MoveAssignmentAcceptsEmptyTarget) {
    //prepare
    UniquePtr<int[]> source = make_unique_array<int>(2);
    int *raw = source.get();
    UniquePtr<int[]> target;

    //act
    target = std::move(source);

    //assert
    EXPECT_EQ(target.get(), raw);
    EXPECT_EQ(source.get(), nullptr);
}

TEST(UniquePtrArrays, MoveAssignmentAcceptsEmptySource) {
    //prepare
    UniquePtr<int[]> source;
    UniquePtr<int[]> target = make_unique_array<int>(2);

    //act
    target = std::move(source);

    //assert
    EXPECT_EQ(target.get(), nullptr);
}

TEST(UniquePtrArrays, SelfMovePreservesArray) {
    //prepare
    UniquePtr<int[]> target = make_unique_array<int>(2);
    UniquePtr<int[]> &source = target;
    int *raw = target.get();

    //act
    target = std::move(source);

    //assert
    EXPECT_EQ(target.get(), raw);
}

TEST(UniquePtrArrays, DestroyResourceClearsArrayAddress) {
    //prepare
    UniquePtr<int[]> pointer = make_unique_array<int>(2);

    //act
    pointer.destroy_resource();

    //assert
    EXPECT_EQ(pointer.get(), nullptr);
}

TEST(UniquePtrArrays, DestroyResourceAcceptsEmptyPointer) {
    //prepare
    UniquePtr<int[]> pointer;

    //act
    pointer.destroy_resource();

    //assert
    EXPECT_EQ(pointer.get(), nullptr);
}

TEST(UniquePtrArrays, ReplaceResourceWithSelfPreservesArray) {
    //prepare
    UniquePtr<int[]> pointer = make_unique_array<int>(2);
    pointer.get()[0] = 7;
    pointer.get()[1] = 42;
    int *raw = pointer.get();

    //act
    pointer.replace_resource(std::move(pointer));

    //assert
    EXPECT_EQ(pointer.get(), raw);
    EXPECT_EQ(pointer[1], 42);
}

TEST(UniquePtrArrays, ReplaceResourceReplacesArray) {
    //prepare
    UniquePtr<int[]> pointer = make_unique_array<int>(1);
    UniquePtr<int[]> incoming = make_unique_array<int>(2);
    int *replacement = incoming.get();

    //act
    pointer.replace_resource(std::move(incoming));

    //assert
    EXPECT_EQ(pointer.get(), replacement);
}

TEST(UniquePtrArrays, SwapWithEmptyMovesArrayAddress) {
    //prepare
    UniquePtr<int[]> first = make_unique_array<int>(2);
    UniquePtr<int[]> second;
    int *raw = first.get();

    //act
    first.swap(second);

    //assert
    EXPECT_EQ(first.get(), nullptr);
    EXPECT_EQ(second.get(), raw);
}

TEST(UniquePtrArrays, SwapExchangesTwoArrays) {
    //prepare
    UniquePtr<int[]> first = make_unique_array<int>(1);
    UniquePtr<int[]> second = make_unique_array<int>(2);
    int *first_address = first.get();
    int *second_address = second.get();

    //act
    first.swap(second);

    //assert
    EXPECT_EQ(first.get(), second_address);
    EXPECT_EQ(second.get(), first_address);
}

TEST(UniquePtrArrays, DestructorDestroysEveryElement) {
    //prepare
    UniquePtr<std::shared_ptr<int>[]> *pointer =
        new UniquePtr<std::shared_ptr<int>[]>(make_unique_array<std::shared_ptr<int>>(2));
    (*pointer)[0] = std::make_shared<int>(7);
    (*pointer)[1] = std::make_shared<int>(42);
    std::weak_ptr<int> first = (*pointer)[0];
    std::weak_ptr<int> last = (*pointer)[1];

    //act
    delete pointer;

    //assert
    EXPECT_TRUE(first.expired());
    EXPECT_TRUE(last.expired());
}

TEST(UniquePtrArrays, ReplaceResourceRejectsRawAddress) {
    //prepare

    //act
    const bool allowed = can_replace_resource<UniquePtr<int[]>, int *>(0);

    //assert
    EXPECT_FALSE(allowed);
}

TEST(UniquePtrArrays, ConvertingMoveRejectsArrayUpcast) {
    //prepare
    struct Base {
        virtual ~Base() = default;
    };
    struct Derived : Base {};

    //act
    const bool allowed = can_construct<UniquePtr<Base[]>, UniquePtr<Derived[]>>(0);

    //assert
    EXPECT_FALSE(allowed);
}

TEST(UniquePtrArrays, ArrayCannotBecomeScalarOwner) {
    //prepare

    //act
    const bool allowed = can_construct<UniquePtr<int>, UniquePtr<int[]>>(0);

    //assert
    EXPECT_FALSE(allowed);
}

TEST(UniquePtrArrays, ScalarCannotBecomeArrayOwner) {
    //prepare

    //act
    const bool allowed = can_construct<UniquePtr<int[]>, UniquePtr<int>>(0);

    //assert
    EXPECT_FALSE(allowed);
}

TEST(UniquePtrArrays, CopyConstructorIsUnavailable) {
    //prepare

    //act
    const bool allowed = can_construct<UniquePtr<int[]>, const UniquePtr<int[]> &>(0);

    //assert
    EXPECT_FALSE(allowed);
}

TEST(UniquePtrArrays, CopyAssignmentIsUnavailable) {
    //prepare

    //act
    const bool allowed = can_assign<UniquePtr<int[]>, const UniquePtr<int[]> &>(0);

    //assert
    EXPECT_FALSE(allowed);
}

TEST(UniquePtrArrays, ReleaseReturnsNullForEmptyPointer) {
    //prepare
    UniquePtr<int[]> pointer;

    //act
    int *result = pointer.release();

    //assert
    EXPECT_EQ(result, nullptr);
}

TEST(UniquePtrArrays, ReleaseTransfersCleanupToCaller) {
    //prepare
    UniquePtr<std::shared_ptr<int>[]> pointer = make_unique_array<std::shared_ptr<int>>(1);
    pointer[0] = std::make_shared<int>(42);
    std::shared_ptr<int> *raw = pointer.get();
    std::weak_ptr<int> observed = raw[0];

    //act
    std::shared_ptr<int> *result = pointer.release();

    //assert
    EXPECT_EQ(result, raw);
    EXPECT_EQ(pointer.get(), nullptr);
    EXPECT_FALSE(observed.expired());
    delete[] result;
}

TEST(UniquePtrArrays, ReplaceResourceRejectsArrayUpcast) {
    //prepare
    struct Base {
        virtual ~Base() = default;
    };
    struct Derived : Base {};

    //act
    const bool allowed = can_replace_resource<UniquePtr<Base[]>, UniquePtr<Derived[]>>(0);

    //assert
    EXPECT_FALSE(allowed);
}
