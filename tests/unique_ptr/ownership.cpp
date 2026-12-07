#include "unique_ptr.h"

#include <gtest/gtest.h>
#include <memory>

TEST(UniquePtrOwnership, ResetAcceptsEmptyPointer) {
    //prepare
    UniquePtr<int> pointer;

    //act
    pointer.reset();

    //assert
    EXPECT_EQ(pointer.get(), nullptr);
}

TEST(UniquePtrOwnership, ResetDestroysOwnedObject) {
    //prepare
    UniquePtr<std::shared_ptr<int>> pointer(new std::shared_ptr<int>(std::make_shared<int>(42)));
    std::weak_ptr<int> observed = *pointer;

    //act
    pointer.reset();

    //assert
    EXPECT_TRUE(observed.expired());
    EXPECT_EQ(pointer.get(), nullptr);
}

TEST(UniquePtrOwnership, ResetNullptrClearsAddress) {
    //prepare
    UniquePtr<int> pointer(new int(42));

    //act
    pointer.reset(nullptr);

    //assert
    EXPECT_EQ(pointer.get(), nullptr);
}

TEST(UniquePtrOwnership, ResetTypedNullClearsAddress) {
    //prepare
    UniquePtr<int> pointer(new int(42));
    int *raw = nullptr;

    //act
    pointer.reset(raw);

    //assert
    EXPECT_EQ(pointer.get(), nullptr);
}

TEST(UniquePtrOwnership, ResetWithNewAddressAcceptsEmptyPointer) {
    //prepare
    UniquePtr<int> pointer;
    int *raw = new int(42);

    //act
    pointer.reset(raw);

    //assert
    EXPECT_EQ(pointer.get(), raw);
}

TEST(UniquePtrOwnership, ResetWithNewAddressDestroysPreviousObject) {
    //prepare
    UniquePtr<std::shared_ptr<int>> pointer(new std::shared_ptr<int>(std::make_shared<int>(7)));
    std::weak_ptr<int> old = *pointer;
    std::shared_ptr<int> *replacement = new std::shared_ptr<int>(std::make_shared<int>(42));

    //act
    pointer.reset(replacement);

    //assert
    EXPECT_TRUE(old.expired());
    EXPECT_EQ(pointer.get(), replacement);
}

TEST(UniquePtrOwnership, ResetCurrentAddressKeepsObject) {
    //prepare
    UniquePtr<std::shared_ptr<int>> pointer(new std::shared_ptr<int>(std::make_shared<int>(42)));
    std::shared_ptr<int> *raw = pointer.get();
    std::weak_ptr<int> observed = *raw;

    //act
    pointer.reset(raw);

    //assert
    EXPECT_FALSE(observed.expired());
    EXPECT_EQ(pointer.get(), raw);
}

TEST(UniquePtrOwnership, SwapWithEmptyMovesAddress) {
    //prepare
    UniquePtr<int> first(new int(42));
    UniquePtr<int> second;
    int *raw = first.get();

    //act
    first.swap(second);

    //assert
    EXPECT_EQ(first.get(), nullptr);
    EXPECT_EQ(second.get(), raw);
}

TEST(UniquePtrOwnership, SwapExchangesTwoAddresses) {
    //prepare
    UniquePtr<int> first(new int(7));
    UniquePtr<int> second(new int(42));
    int *first_address = first.get();
    int *second_address = second.get();

    //act
    first.swap(second);

    //assert
    EXPECT_EQ(first.get(), second_address);
    EXPECT_EQ(second.get(), first_address);
}

TEST(UniquePtrOwnership, SwapWithSelfPreservesAddress) {
    //prepare
    UniquePtr<int> pointer(new int(42));
    int *raw = pointer.get();

    //act
    pointer.swap(pointer);

    //assert
    EXPECT_EQ(pointer.get(), raw);
}

TEST(UniquePtrOwnership, DestructorDestroysOwnedObject) {
    //prepare
    UniquePtr<std::shared_ptr<int>> *pointer =
        new UniquePtr<std::shared_ptr<int>>(new std::shared_ptr<int>(std::make_shared<int>(42)));
    std::weak_ptr<int> observed = **pointer;

    //act
    delete pointer;

    //assert
    EXPECT_TRUE(observed.expired());
}

TEST(UniquePtrOwnership, DestructorAcceptsEmptyPointer) {
    //prepare
    UniquePtr<int> *pointer = new UniquePtr<int>();

    //act
    delete pointer;

    //assert
    SUCCEED();
}

TEST(UniquePtrOwnership, ReleaseReturnsNullForEmptyPointer) {
    //prepare
    UniquePtr<int> pointer;

    //act
    int *result = pointer.release();

    //assert
    EXPECT_EQ(result, nullptr);
}

TEST(UniquePtrOwnership, ReleaseTransfersCleanupToCaller) {
    //prepare
    UniquePtr<std::shared_ptr<int>> pointer(new std::shared_ptr<int>(std::make_shared<int>(42)));
    std::shared_ptr<int> *raw = pointer.get();
    std::weak_ptr<int> observed = *raw;

    //act
    std::shared_ptr<int> *result = pointer.release();

    //assert
    EXPECT_EQ(result, raw);
    EXPECT_EQ(pointer.get(), nullptr);
    EXPECT_FALSE(observed.expired());
    delete result;
}

TEST(UniquePtrOwnership, ResetThroughBaseCallsDerivedDestructor) {
    //prepare
    struct Base {
        virtual ~Base() = default;
    };
    struct Derived : Base {
        std::shared_ptr<int> value = std::make_shared<int>(42);
    };
    Derived *raw = new Derived();
    std::weak_ptr<int> observed = raw->value;
    UniquePtr<Base> pointer(raw);

    //act
    pointer.reset();

    //assert
    EXPECT_TRUE(observed.expired());
}
