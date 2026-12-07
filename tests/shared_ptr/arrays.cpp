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

TEST(SharedPtrArrays, RawConstructorStoresFirstElementAddress) {
    //prepare
    int *raw = new int[2]{7, 42};

    //act
    const SharedPtr<int[]> pointer(raw);

    //assert
    EXPECT_EQ(pointer.get(), raw);
}

TEST(SharedPtrArrays, RawConstructorAcceptsTypedNull) {
    //prepare
    int *raw = nullptr;

    //act
    const SharedPtr<int[]> pointer(raw);

    //assert
    EXPECT_FALSE(pointer);
}

TEST(SharedPtrArrays, IndexReadsFirstElement) {
    //prepare
    const SharedPtr<int[]> pointer(new int[2]{7, 42});

    //act
    int value = pointer[0];

    //assert
    EXPECT_EQ(value, 7);
}

TEST(SharedPtrArrays, IndexReadsLastElement) {
    //prepare
    const SharedPtr<int[]> pointer(new int[2]{7, 42});

    //act
    int value = pointer[1];

    //assert
    EXPECT_EQ(value, 42);
}

TEST(SharedPtrArrays, IndexAllowsWriting) {
    //prepare
    int *raw = new int[2]{7, 8};
    const SharedPtr<int[]> pointer(raw);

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
    int *raw = new int[2]{7, 42};
    const SharedPtr<int[]> pointer(raw);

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
    const SharedPtr<int[]> pointer(new int[2]{7, 42});

    //act
    const bool has_value = static_cast<bool>(pointer);

    //assert
    EXPECT_TRUE(has_value);
}

TEST(SharedPtrArrays, MoveConstructorTransfersArray) {
    //prepare
    int *raw = new int[2]{7, 42};
    SharedPtr<int[]> source(raw);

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
    SharedPtr<int[]> source(new int[2]{7, 42});
    int *raw = source.get();

    //act
    const SharedPtr<const int[]> result(std::move(source));

    //assert
    EXPECT_EQ(result.get(), raw);
    EXPECT_EQ(source.get(), nullptr);
}

TEST(SharedPtrArrays, MoveAssignmentAcceptsEmptyTarget) {
    //prepare
    int *raw = new int[2]{7, 42};
    SharedPtr<int[]> source(raw);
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
    SharedPtr<int[]> target(new int[2]{7, 42});

    //act
    target = std::move(source);

    //assert
    EXPECT_EQ(target.get(), nullptr);
}

TEST(SharedPtrArrays, SelfMovePreservesArray) {
    //prepare
    SharedPtr<int[]> target(new int[2]{7, 42});
    SharedPtr<int[]> &source = target;
    int *raw = target.get();

    //act
    target = std::move(source);

    //assert
    EXPECT_EQ(target.get(), raw);
}

TEST(SharedPtrArrays, DeleteOwnershipClearsArrayAddress) {
    //prepare
    SharedPtr<int[]> pointer(new int[2]{7, 42});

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

TEST(SharedPtrArrays, ReplaceResourceWithCurrentAddressPreservesArray) {
    //prepare
    SharedPtr<int[]> pointer(new int[2]{7, 42});
    int *raw = pointer.get();

    //act
    pointer.replace_resource(raw);

    //assert
    EXPECT_EQ(pointer.get(), raw);
    EXPECT_EQ(pointer[1], 42);
}

TEST(SharedPtrArrays, ReplaceResourceReplacesArray) {
    //prepare
    SharedPtr<int[]> pointer(new int[1]{7});
    int *replacement = new int[2]{42, 43};

    //act
    pointer.replace_resource(replacement);

    //assert
    EXPECT_EQ(pointer.get(), replacement);
}

TEST(SharedPtrArrays, SwapWithEmptyMovesArrayAddress) {
    //prepare
    SharedPtr<int[]> first(new int[2]{7, 42});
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
    SharedPtr<int[]> first(new int[1]{7});
    SharedPtr<int[]> second(new int[2]{42, 43});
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
    SharedPtr<std::shared_ptr<int>[]> *pointer = new SharedPtr<std::shared_ptr<int>[]>(
        new std::shared_ptr<int>[2]{std::make_shared<int>(7), std::make_shared<int>(42)});
    std::weak_ptr<int> first = (*pointer)[0];
    std::weak_ptr<int> last = (*pointer)[1];

    //act
    delete pointer;

    //assert
    EXPECT_TRUE(first.expired());
    EXPECT_TRUE(last.expired());
}

TEST(SharedPtrArrays, RawConstructorRejectsArrayUpcast) {
    //prepare
    struct Base {
        virtual ~Base() = default;
    };
    struct Derived : Base {};

    //act
    const bool allowed = can_construct<SharedPtr<Base[]>, Derived *>(0);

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
    const SharedPtr<int[]> source(new int[2]{7, 42});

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
    const SharedPtr<int[]> source(new int[2]{7, 42});

    //act
    const SharedPtr<const int[]> copy = source;

    //assert
    EXPECT_EQ(copy.get(), source.get());
}

TEST(SharedPtrArrays, CopyAssignmentSharesArray) {
    //prepare
    const SharedPtr<int[]> source(new int[2]{7, 42});
    SharedPtr<int[]> target;

    //act
    target = source;

    //assert
    EXPECT_EQ(target.get(), source.get());
}

TEST(SharedPtrArrays, CopyAssignmentAcceptsEmptySource) {
    //prepare
    const SharedPtr<int[]> source;
    SharedPtr<int[]> target(new int[2]{7, 42});

    //act
    target = source;

    //assert
    EXPECT_EQ(target.get(), nullptr);
}

TEST(SharedPtrArrays, DeleteOwnershipOfOneOwnerKeepsArrayAlive) {
    //prepare
    SharedPtr<std::shared_ptr<int>[]> pointer(
        new std::shared_ptr<int>[1]{std::make_shared<int>(42)});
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
    const bool allowed = can_replace_resource<SharedPtr<Base[]>, Derived *>(0);

    //assert
    EXPECT_FALSE(allowed);
}
