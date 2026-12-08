#include "array_sequence.h"
#include "shared_ptr.h"

#include <gtest/gtest.h>
#include <memory>

TEST(SharedPtrOwnership, DeleteOwnershipAcceptsEmptyPointer) {
    //prepare
    SharedPtr<int> pointer;

    //act
    pointer.delete_ownership();

    //assert
    EXPECT_EQ(pointer.get(), nullptr);
}

TEST(SharedPtrOwnership, DeleteOwnershipByLastOwnerDestroysObject) {
    //prepare
    SharedPtr<std::shared_ptr<int>> pointer =
        ::make_shared<std::shared_ptr<int>>(std::make_shared<int>(42));
    std::weak_ptr<int> observed = *pointer;

    //act
    pointer.delete_ownership();

    //assert
    EXPECT_TRUE(observed.expired());
    EXPECT_EQ(pointer.get(), nullptr);
}

TEST(SharedPtrOwnership, ReplaceResourceWithEmptyOwnerClearsAddress) {
    //prepare
    SharedPtr<int> pointer = ::make_shared<int>(42);

    //act
    pointer.replace_resource({});

    //assert
    EXPECT_EQ(pointer.get(), nullptr);
}

TEST(SharedPtrOwnership, ReplaceResourceAcceptsEmptyPointer) {
    //prepare
    SharedPtr<int> pointer;
    SharedPtr<int> replacement = ::make_shared<int>(42);
    int *raw = replacement.get();

    //act
    pointer.replace_resource(std::move(replacement));

    //assert
    EXPECT_EQ(pointer.get(), raw);
}

TEST(SharedPtrOwnership, ReplaceResourceDestroysPreviousObject) {
    //prepare
    SharedPtr<std::shared_ptr<int>> pointer =
        ::make_shared<std::shared_ptr<int>>(std::make_shared<int>(7));
    std::weak_ptr<int> old = *pointer;
    SharedPtr<std::shared_ptr<int>> incoming =
        ::make_shared<std::shared_ptr<int>>(std::make_shared<int>(42));
    std::shared_ptr<int> *replacement = incoming.get();

    //act
    pointer.replace_resource(std::move(incoming));

    //assert
    EXPECT_TRUE(old.expired());
    EXPECT_EQ(pointer.get(), replacement);
}

TEST(SharedPtrOwnership, ReplaceResourceWithSelfKeepsObject) {
    //prepare
    SharedPtr<std::shared_ptr<int>> pointer =
        ::make_shared<std::shared_ptr<int>>(std::make_shared<int>(42));
    std::shared_ptr<int> *raw = pointer.get();
    std::weak_ptr<int> observed = *raw;

    //act
    pointer.replace_resource(pointer);

    //assert
    EXPECT_FALSE(observed.expired());
    EXPECT_EQ(pointer.get(), raw);
}

TEST(SharedPtrOwnership, SwapWithEmptyMovesAddress) {
    //prepare
    SharedPtr<int> first = ::make_shared<int>(42);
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
    SharedPtr<int> first = ::make_shared<int>(7);
    SharedPtr<int> second = ::make_shared<int>(42);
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
    SharedPtr<int> pointer = ::make_shared<int>(42);
    int *raw = pointer.get();

    //act
    pointer.swap(pointer);

    //assert
    EXPECT_EQ(pointer.get(), raw);
}

TEST(SharedPtrOwnership, DestructorDestroysOwnedObject) {
    //prepare
    SharedPtr<std::shared_ptr<int>> *pointer = new SharedPtr<std::shared_ptr<int>>(
        ::make_shared<std::shared_ptr<int>>(std::make_shared<int>(42)));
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

TEST(SharedPtrOwnership, DeleteOwnershipOfOneOwnerKeepsObjectAlive) {
    //prepare
    SharedPtr<std::shared_ptr<int>> pointer =
        ::make_shared<std::shared_ptr<int>>(std::make_shared<int>(42));
    const SharedPtr<std::shared_ptr<int>> other(pointer);
    std::weak_ptr<int> observed = *other;

    //act
    pointer.delete_ownership();

    //assert
    EXPECT_FALSE(observed.expired());
}

TEST(SharedPtrOwnership, DeleteOwnershipOfExternalOwnerKeepsSequenceElementAlive) {
    //prepare
    SharedPtr<Sequence<SharedPtr<int>>> sequence =
        ::make_shared<MutableArraySequence<SharedPtr<int>>>();
    SharedPtr<int> owner = ::make_shared<int>(42);
    sequence->append(owner);

    //act
    owner.delete_ownership();

    //assert
    EXPECT_EQ(*sequence->get(0), 42);
}

TEST(SharedPtrOwnership, DestructorOfOneOwnerKeepsObjectAlive) {
    //prepare
    SharedPtr<std::shared_ptr<int>> *pointer = new SharedPtr<std::shared_ptr<int>>(
        ::make_shared<std::shared_ptr<int>>(std::make_shared<int>(42)));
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
    SharedPtr<Derived> source = ::make_shared<Derived>();
    std::weak_ptr<int> observed = source->value;
    SharedPtr<Base> pointer(std::move(source));

    //act
    pointer.delete_ownership();

    //assert
    EXPECT_TRUE(observed.expired());
}
