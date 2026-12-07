#include "array_sequence.h"
#include "shared_ptr.h"

#include <gtest/gtest.h>
#include <memory>

TEST(SharedPtrOwnership, ResetAcceptsEmptyPointer) {
    //prepare
    SharedPtr<int> pointer;

    //act
    pointer.reset();

    //assert
    EXPECT_EQ(pointer.get(), nullptr);
}

TEST(SharedPtrOwnership, ResetDestroysOwnedObject) {
    //prepare
    SharedPtr<std::shared_ptr<int>> pointer(new std::shared_ptr<int>(std::make_shared<int>(42)));
    std::weak_ptr<int> observed = *pointer;

    //act
    pointer.reset();

    //assert
    EXPECT_TRUE(observed.expired());
    EXPECT_EQ(pointer.get(), nullptr);
}

TEST(SharedPtrOwnership, ResetNullptrClearsAddress) {
    //prepare
    SharedPtr<int> pointer(new int(42));

    //act
    pointer.reset(nullptr);

    //assert
    EXPECT_EQ(pointer.get(), nullptr);
}

TEST(SharedPtrOwnership, ResetTypedNullClearsAddress) {
    //prepare
    SharedPtr<int> pointer(new int(42));
    int *raw = nullptr;

    //act
    pointer.reset(raw);

    //assert
    EXPECT_EQ(pointer.get(), nullptr);
}

TEST(SharedPtrOwnership, ResetWithNewAddressAcceptsEmptyPointer) {
    //prepare
    SharedPtr<int> pointer;
    int *raw = new int(42);

    //act
    pointer.reset(raw);

    //assert
    EXPECT_EQ(pointer.get(), raw);
}

TEST(SharedPtrOwnership, ResetWithNewAddressDestroysPreviousObject) {
    //prepare
    SharedPtr<std::shared_ptr<int>> pointer(new std::shared_ptr<int>(std::make_shared<int>(7)));
    std::weak_ptr<int> old = *pointer;
    std::shared_ptr<int> *replacement = new std::shared_ptr<int>(std::make_shared<int>(42));

    //act
    pointer.reset(replacement);

    //assert
    EXPECT_TRUE(old.expired());
    EXPECT_EQ(pointer.get(), replacement);
}

TEST(SharedPtrOwnership, ResetCurrentAddressKeepsObject) {
    //prepare
    SharedPtr<std::shared_ptr<int>> pointer(new std::shared_ptr<int>(std::make_shared<int>(42)));
    std::shared_ptr<int> *raw = pointer.get();
    std::weak_ptr<int> observed = *raw;

    //act
    pointer.reset(raw);

    //assert
    EXPECT_FALSE(observed.expired());
    EXPECT_EQ(pointer.get(), raw);
}

TEST(SharedPtrOwnership, SwapWithEmptyMovesAddress) {
    //prepare
    SharedPtr<int> first(new int(42));
    SharedPtr<int> second;
    int *raw = first.get();

    //act
    first.swap(second);

    //assert
    EXPECT_EQ(first.get(), nullptr);
    EXPECT_EQ(second.get(), raw);
}

TEST(SharedPtrOwnership, SwapExchangesTwoAddresses) {
    //prepare
    SharedPtr<int> first(new int(7));
    SharedPtr<int> second(new int(42));
    int *first_address = first.get();
    int *second_address = second.get();

    //act
    first.swap(second);

    //assert
    EXPECT_EQ(first.get(), second_address);
    EXPECT_EQ(second.get(), first_address);
}

TEST(SharedPtrOwnership, SwapWithSelfPreservesAddress) {
    //prepare
    SharedPtr<int> pointer(new int(42));
    int *raw = pointer.get();

    //act
    pointer.swap(pointer);

    //assert
    EXPECT_EQ(pointer.get(), raw);
}

TEST(SharedPtrOwnership, DestructorDestroysOwnedObject) {
    //prepare
    SharedPtr<std::shared_ptr<int>> *pointer =
        new SharedPtr<std::shared_ptr<int>>(new std::shared_ptr<int>(std::make_shared<int>(42)));
    std::weak_ptr<int> observed = **pointer;

    //act
    delete pointer;

    //assert
    EXPECT_TRUE(observed.expired());
}

TEST(SharedPtrOwnership, DestructorAcceptsEmptyPointer) {
    //prepare
    SharedPtr<int> *pointer = new SharedPtr<int>();

    //act
    delete pointer;

    //assert
    SUCCEED();
}

TEST(SharedPtrOwnership, ResetOfOneOwnerKeepsObjectAlive) {
    //prepare
    SharedPtr<std::shared_ptr<int>> pointer(new std::shared_ptr<int>(std::make_shared<int>(42)));
    const SharedPtr<std::shared_ptr<int>> other(pointer);
    std::weak_ptr<int> observed = *other;

    //act
    pointer.reset();

    //assert
    EXPECT_FALSE(observed.expired());
}

TEST(SharedPtrOwnership, ResetOfExternalOwnerKeepsSequenceElementAlive) {
    //prepare
    SharedPtr<Sequence<SharedPtr<int>>> sequence(new MutableArraySequence<SharedPtr<int>>());
    SharedPtr<int> owner(new int(42));
    sequence->append(owner);

    //act
    owner.reset();

    //assert
    EXPECT_EQ(*sequence->get(0), 42);
}

TEST(SharedPtrOwnership, DestructorOfOneOwnerKeepsObjectAlive) {
    //prepare
    SharedPtr<std::shared_ptr<int>> *pointer =
        new SharedPtr<std::shared_ptr<int>>(new std::shared_ptr<int>(std::make_shared<int>(42)));
    const SharedPtr<std::shared_ptr<int>> other(*pointer);
    std::weak_ptr<int> observed = *other;

    //act
    delete pointer;

    //assert
    EXPECT_FALSE(observed.expired());
}

TEST(SharedPtrOwnership, LastBaseOwnerDestroysDerivedObject) {
    //prepare
    struct Base {};
    struct Derived : Base {
        std::shared_ptr<int> value = std::make_shared<int>(42);
    };
    Derived *raw = new Derived();
    std::weak_ptr<int> observed = raw->value;
    SharedPtr<Base> pointer(raw);

    //act
    pointer.reset();

    //assert
    EXPECT_TRUE(observed.expired());
}
