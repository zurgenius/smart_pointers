#include "shared_ptr.h"

#include "../can_use.h"

#include <gtest/gtest.h>
#include <memory>
#include <utility>

TEST(SharedPtrArrays, DefaultConstructorIsEmpty) {
    //prepare

    //act
    const SharedPtr<int[]> pointer;

    //assert
    EXPECT_EQ(pointer.get(), nullptr);
}

TEST(SharedPtrArrays, FactoryValueInitializesElements) {
    //prepare
    const std::size_t size = 2;

    //act
    const SharedPtr<int[]> pointer = make_shared_array<int>(size);

    //assert
    EXPECT_EQ(pointer.get()[0], 0);
    EXPECT_EQ(pointer.get()[1], 0);
}

TEST(SharedPtrArrays, RawConstructorRejectsMatchingType) {
    //prepare

    //act
    const bool allowed = can_construct<SharedPtr<int[]>, int *>(0);

    //assert
    EXPECT_FALSE(allowed);
}

TEST(SharedPtrArrays, IndexReadsFirstElement) {
    //prepare
    const SharedPtr<int[]> pointer = make_shared_array<int>(2);
    pointer.get()[0] = 7;
    pointer.get()[1] = 42;

    //act
    int value = pointer[0];

    //assert
    EXPECT_EQ(value, 7);
}

TEST(SharedPtrArrays, IndexReadsLastElement) {
    //prepare
    const SharedPtr<int[]> pointer = make_shared_array<int>(2);
    pointer.get()[0] = 7;
    pointer.get()[1] = 42;

    //act
    int value = pointer[1];

    //assert
    EXPECT_EQ(value, 42);
}

TEST(SharedPtrArrays, IndexAllowsWriting) {
    //prepare
    const SharedPtr<int[]> pointer = make_shared_array<int>(2);
    int *raw = pointer.get();

    //act
    pointer[1] = 42;

    //assert
    EXPECT_EQ(raw[1], 42);
}

TEST(SharedPtrArrays, GetReturnsNullForEmptyPointer) {
    //prepare
    const SharedPtr<int[]> pointer;

    //act
    int *result = pointer.get();

    //assert
    EXPECT_EQ(result, nullptr);
}

TEST(SharedPtrArrays, GetReturnsFirstElementAddress) {
    //prepare
    const SharedPtr<int[]> pointer = make_shared_array<int>(2);
    int *raw = &pointer[0];

    //act
    int *result = pointer.get();

    //assert
    EXPECT_EQ(result, raw);
}

TEST(SharedPtrArrays, BoolIsFalseForEmptyPointer) {
    //prepare
    const SharedPtr<int[]> pointer;

    //act
    const bool has_value = static_cast<bool>(pointer);

    //assert
    EXPECT_FALSE(has_value);
}

TEST(SharedPtrArrays, BoolIsTrueForOwnedArray) {
    //prepare
    const SharedPtr<int[]> pointer = make_shared_array<int>(2);

    //act
    const bool has_value = static_cast<bool>(pointer);

    //assert
    EXPECT_TRUE(has_value);
}

TEST(SharedPtrArrays, MoveConstructorTransfersArray) {
    //prepare
    SharedPtr<int[]> source = make_shared_array<int>(2);
    int *raw = source.get();

    //act
    const SharedPtr<int[]> result(std::move(source));

    //assert
    EXPECT_EQ(result.get(), raw);
    EXPECT_EQ(source.get(), nullptr);
}

TEST(SharedPtrArrays, MoveConstructorAcceptsEmptySource) {
    //prepare
    SharedPtr<int[]> source;

    //act
    const SharedPtr<int[]> result(std::move(source));

    //assert
    EXPECT_EQ(result.get(), nullptr);
}

TEST(SharedPtrArrays, ConvertingMoveAddsConst) {
    //prepare
    SharedPtr<int[]> source = make_shared_array<int>(2);
    int *raw = source.get();

    //act
    const SharedPtr<const int[]> result(std::move(source));

    //assert
    EXPECT_EQ(result.get(), raw);
    EXPECT_EQ(source.get(), nullptr);
}

TEST(SharedPtrArrays, MoveAssignmentAcceptsEmptyTarget) {
    //prepare
    SharedPtr<int[]> source = make_shared_array<int>(2);
    int *raw = source.get();
    SharedPtr<int[]> target;

    //act
    target = std::move(source);

    //assert
    EXPECT_EQ(target.get(), raw);
    EXPECT_EQ(source.get(), nullptr);
}

TEST(SharedPtrArrays, MoveAssignmentAcceptsEmptySource) {
    //prepare
    SharedPtr<int[]> source;
    SharedPtr<int[]> target = make_shared_array<int>(2);

    //act
    target = std::move(source);

    //assert
    EXPECT_EQ(target.get(), nullptr);
}

TEST(SharedPtrArrays, SelfMovePreservesArray) {
    //prepare
    SharedPtr<int[]> target = make_shared_array<int>(2);
    SharedPtr<int[]> &source = target;
    int *raw = target.get();

    //act
    target = std::move(source);

    //assert
    EXPECT_EQ(target.get(), raw);
}

TEST(SharedPtrArrays, DeleteOwnershipClearsArrayAddress) {
    //prepare
    SharedPtr<int[]> pointer = make_shared_array<int>(2);

    //act
    pointer.delete_ownership();

    //assert
    EXPECT_EQ(pointer.get(), nullptr);
}

TEST(SharedPtrArrays, DeleteOwnershipAcceptsEmptyPointer) {
    //prepare
    SharedPtr<int[]> pointer;

    //act
    pointer.delete_ownership();

    //assert
    EXPECT_EQ(pointer.get(), nullptr);
}

TEST(SharedPtrArrays, ReplaceResourceWithSelfPreservesArray) {
    //prepare
    SharedPtr<int[]> pointer = make_shared_array<int>(2);
    pointer.get()[0] = 7;
    pointer.get()[1] = 42;
    int *raw = pointer.get();

    //act
    pointer.replace_resource(pointer);

    //assert
    EXPECT_EQ(pointer.get(), raw);
    EXPECT_EQ(pointer[1], 42);
}

TEST(SharedPtrArrays, ReplaceResourceReplacesArray) {
    //prepare
    SharedPtr<int[]> pointer = make_shared_array<int>(1);
    SharedPtr<int[]> incoming = make_shared_array<int>(2);
    int *replacement = incoming.get();

    //act
    pointer.replace_resource(std::move(incoming));

    //assert
    EXPECT_EQ(pointer.get(), replacement);
}

TEST(SharedPtrArrays, SwapWithEmptyMovesArrayAddress) {
    //prepare
    SharedPtr<int[]> first = make_shared_array<int>(2);
    SharedPtr<int[]> second;
    int *raw = first.get();

    //act
    first.swap(second);

    //assert
    EXPECT_EQ(first.get(), nullptr);
    EXPECT_EQ(second.get(), raw);
}

TEST(SharedPtrArrays, SwapExchangesTwoArrays) {
    //prepare
    SharedPtr<int[]> first = make_shared_array<int>(1);
    SharedPtr<int[]> second = make_shared_array<int>(2);
    int *first_address = first.get();
    int *second_address = second.get();

    //act
    first.swap(second);

    //assert
    EXPECT_EQ(first.get(), second_address);
    EXPECT_EQ(second.get(), first_address);
}

TEST(SharedPtrArrays, DestructorDestroysEveryElement) {
    //prepare
    SharedPtr<std::shared_ptr<int>[]> *pointer =
        new SharedPtr<std::shared_ptr<int>[]>(make_shared_array<std::shared_ptr<int>>(2));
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

TEST(SharedPtrArrays, ReplaceResourceRejectsRawAddress) {
    //prepare

    //act
    const bool allowed = can_replace_resource<SharedPtr<int[]>, int *>(0);

    //assert
    EXPECT_FALSE(allowed);
}

TEST(SharedPtrArrays, ConvertingMoveRejectsArrayUpcast) {
    //prepare
    struct Base {
        virtual ~Base() = default;
    };
    struct Derived : Base {};

    //act
    const bool allowed = can_construct<SharedPtr<Base[]>, SharedPtr<Derived[]>>(0);

    //assert
    EXPECT_FALSE(allowed);
}

TEST(SharedPtrArrays, ArrayCannotBecomeScalarOwner) {
    //prepare

    //act
    const bool allowed = can_construct<SharedPtr<int>, SharedPtr<int[]>>(0);

    //assert
    EXPECT_FALSE(allowed);
}

TEST(SharedPtrArrays, ScalarCannotBecomeArrayOwner) {
    //prepare

    //act
    const bool allowed = can_construct<SharedPtr<int[]>, SharedPtr<int>>(0);

    //assert
    EXPECT_FALSE(allowed);
}

TEST(SharedPtrArrays, CopyConstructorSharesArray) {
    //prepare
    const SharedPtr<int[]> source = make_shared_array<int>(2);

    //act
    const SharedPtr<int[]> copy(source);

    //assert
    EXPECT_EQ(copy.get(), source.get());
}

TEST(SharedPtrArrays, CopyConstructorAcceptsEmptySource) {
    //prepare
    const SharedPtr<int[]> source;

    //act
    const SharedPtr<int[]> copy(source);

    //assert
    EXPECT_EQ(copy.get(), nullptr);
}

TEST(SharedPtrArrays, ConvertingCopyAddsConst) {
    //prepare
    const SharedPtr<int[]> source = make_shared_array<int>(2);

    //act
    const SharedPtr<const int[]> copy = source;

    //assert
    EXPECT_EQ(copy.get(), source.get());
}

TEST(SharedPtrArrays, CopyAssignmentSharesArray) {
    //prepare
    const SharedPtr<int[]> source = make_shared_array<int>(2);
    SharedPtr<int[]> target;

    //act
    target = source;

    //assert
    EXPECT_EQ(target.get(), source.get());
}

TEST(SharedPtrArrays, CopyAssignmentAcceptsEmptySource) {
    //prepare
    const SharedPtr<int[]> source;
    SharedPtr<int[]> target = make_shared_array<int>(2);

    //act
    target = source;

    //assert
    EXPECT_EQ(target.get(), nullptr);
}

TEST(SharedPtrArrays, DeleteOwnershipOfOneOwnerKeepsArrayAlive) {
    //prepare
    SharedPtr<std::shared_ptr<int>[]> pointer = make_shared_array<std::shared_ptr<int>>(1);
    pointer[0] = std::make_shared<int>(42);
    const SharedPtr<std::shared_ptr<int>[]> other(pointer);
    std::weak_ptr<int> observed = other[0];

    //act
    pointer.delete_ownership();

    //assert
    EXPECT_FALSE(observed.expired());
}

TEST(SharedPtrArrays, ReplaceResourceRejectsArrayUpcast) {
    //prepare
    struct Base {
        virtual ~Base() = default;
    };
    struct Derived : Base {};

    //act
    const bool allowed = can_replace_resource<SharedPtr<Base[]>, SharedPtr<Derived[]>>(0);

    //assert
    EXPECT_FALSE(allowed);
}
