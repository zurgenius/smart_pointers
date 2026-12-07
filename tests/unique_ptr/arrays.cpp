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

TEST(UniquePtrArrays, RawConstructorStoresFirstElementAddress) {
    //prepare
    int *raw = new int[2]{7, 42};

    //act
    const UniquePtr<int[]> pointer(raw);

    //assert
    EXPECT_EQ(pointer.get(), raw);
}

TEST(UniquePtrArrays, RawConstructorAcceptsTypedNull) {
    //prepare
    int *raw = nullptr;

    //act
    const UniquePtr<int[]> pointer(raw);

    //assert
    EXPECT_FALSE(pointer);
}

TEST(UniquePtrArrays, IndexReadsFirstElement) {
    //prepare
    const UniquePtr<int[]> pointer(new int[2]{7, 42});

    //act
    int value = pointer[0];

    //assert
    EXPECT_EQ(value, 7);
}

TEST(UniquePtrArrays, IndexReadsLastElement) {
    //prepare
    const UniquePtr<int[]> pointer(new int[2]{7, 42});

    //act
    int value = pointer[1];

    //assert
    EXPECT_EQ(value, 42);
}

TEST(UniquePtrArrays, IndexAllowsWriting) {
    //prepare
    int *raw = new int[2]{7, 8};
    const UniquePtr<int[]> pointer(raw);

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
    int *raw = new int[2]{7, 42};
    const UniquePtr<int[]> pointer(raw);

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
    const UniquePtr<int[]> pointer(new int[2]{7, 42});

    //act
    const bool has_value = static_cast<bool>(pointer);

    //assert
    EXPECT_TRUE(has_value);
}

TEST(UniquePtrArrays, MoveConstructorTransfersArray) {
    //prepare
    int *raw = new int[2]{7, 42};
    UniquePtr<int[]> source(raw);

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
    UniquePtr<int[]> source(new int[2]{7, 42});
    int *raw = source.get();

    //act
    const UniquePtr<const int[]> result(std::move(source));

    //assert
    EXPECT_EQ(result.get(), raw);
    EXPECT_EQ(source.get(), nullptr);
}

TEST(UniquePtrArrays, MoveAssignmentAcceptsEmptyTarget) {
    //prepare
    int *raw = new int[2]{7, 42};
    UniquePtr<int[]> source(raw);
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
    UniquePtr<int[]> target(new int[2]{7, 42});

    //act
    target = std::move(source);

    //assert
    EXPECT_EQ(target.get(), nullptr);
}

TEST(UniquePtrArrays, SelfMovePreservesArray) {
    //prepare
    UniquePtr<int[]> target(new int[2]{7, 42});
    UniquePtr<int[]> &source = target;
    int *raw = target.get();

    //act
    target = std::move(source);

    //assert
    EXPECT_EQ(target.get(), raw);
}

TEST(UniquePtrArrays, DestroyResourceClearsArrayAddress) {
    //prepare
    UniquePtr<int[]> pointer(new int[2]{7, 42});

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

TEST(UniquePtrArrays, ReplaceResourceWithCurrentAddressPreservesArray) {
    //prepare
    UniquePtr<int[]> pointer(new int[2]{7, 42});
    int *raw = pointer.get();

    //act
    pointer.replace_resource(raw);

    //assert
    EXPECT_EQ(pointer.get(), raw);
    EXPECT_EQ(pointer[1], 42);
}

TEST(UniquePtrArrays, ReplaceResourceReplacesArray) {
    //prepare
    UniquePtr<int[]> pointer(new int[1]{7});
    int *replacement = new int[2]{42, 43};

    //act
    pointer.replace_resource(replacement);

    //assert
    EXPECT_EQ(pointer.get(), replacement);
}

TEST(UniquePtrArrays, SwapWithEmptyMovesArrayAddress) {
    //prepare
    UniquePtr<int[]> first(new int[2]{7, 42});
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
    UniquePtr<int[]> first(new int[1]{7});
    UniquePtr<int[]> second(new int[2]{42, 43});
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
    UniquePtr<std::shared_ptr<int>[]> *pointer = new UniquePtr<std::shared_ptr<int>[]>(
        new std::shared_ptr<int>[2]{std::make_shared<int>(7), std::make_shared<int>(42)});
    std::weak_ptr<int> first = (*pointer)[0];
    std::weak_ptr<int> last = (*pointer)[1];

    //act
    delete pointer;

    //assert
    EXPECT_TRUE(first.expired());
    EXPECT_TRUE(last.expired());
}

TEST(UniquePtrArrays, RawConstructorRejectsArrayUpcast) {
    //prepare
    struct Base {
        virtual ~Base() = default;
    };
    struct Derived : Base {};

    //act
    const bool allowed = can_construct<UniquePtr<Base[]>, Derived *>(0);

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
    UniquePtr<std::shared_ptr<int>[]> pointer(
        new std::shared_ptr<int>[1]{std::make_shared<int>(42)});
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
    const bool allowed = can_replace_resource<UniquePtr<Base[]>, Derived *>(0);

    //assert
    EXPECT_FALSE(allowed);
}
