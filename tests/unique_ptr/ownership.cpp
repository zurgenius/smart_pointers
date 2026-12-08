#include "unique_ptr.h"

#include <gtest/gtest.h>
#include <memory>

TEST(UniquePtrOwnership, DestroyResourceAcceptsEmptyPointer) {
    //prepare
    UniquePtr<int> pointer;

    //act
    pointer.destroy_resource();

    //assert
    EXPECT_EQ(pointer.get(), nullptr);
}

TEST(UniquePtrOwnership, DestroyResourceDestroysOwnedObject) {
    //prepare
    UniquePtr<std::shared_ptr<int>> pointer =
        ::make_unique<std::shared_ptr<int>>(std::make_shared<int>(42));
    std::weak_ptr<int> observed = *pointer;

    //act
    pointer.destroy_resource();

    //assert
    EXPECT_TRUE(observed.expired());
    EXPECT_EQ(pointer.get(), nullptr);
}

TEST(UniquePtrOwnership, ReplaceResourceWithEmptyOwnerClearsAddress) {
    //prepare
    UniquePtr<int> pointer = ::make_unique<int>(42);

    //act
    pointer.replace_resource({});

    //assert
    EXPECT_EQ(pointer.get(), nullptr);
}

TEST(UniquePtrOwnership, ReplaceResourceAcceptsEmptyPointer) {
    //prepare
    UniquePtr<int> pointer;
    UniquePtr<int> replacement = ::make_unique<int>(42);
    int *raw = replacement.get();

    //act
    pointer.replace_resource(std::move(replacement));

    //assert
    EXPECT_EQ(pointer.get(), raw);
}

TEST(UniquePtrOwnership, ReplaceResourceDestroysPreviousObject) {
    //prepare
    UniquePtr<std::shared_ptr<int>> pointer =
        ::make_unique<std::shared_ptr<int>>(std::make_shared<int>(7));
    std::weak_ptr<int> old = *pointer;
    UniquePtr<std::shared_ptr<int>> incoming =
        ::make_unique<std::shared_ptr<int>>(std::make_shared<int>(42));
    std::shared_ptr<int> *replacement = incoming.get();

    //act
    pointer.replace_resource(std::move(incoming));

    //assert
    EXPECT_TRUE(old.expired());
    EXPECT_EQ(pointer.get(), replacement);
}

TEST(UniquePtrOwnership, ReplaceResourceWithSelfKeepsObject) {
    //prepare
    UniquePtr<std::shared_ptr<int>> pointer =
        ::make_unique<std::shared_ptr<int>>(std::make_shared<int>(42));
    std::shared_ptr<int> *raw = pointer.get();
    std::weak_ptr<int> observed = *raw;

    //act
    pointer.replace_resource(std::move(pointer));

    //assert
    EXPECT_FALSE(observed.expired());
    EXPECT_EQ(pointer.get(), raw);
}

TEST(UniquePtrOwnership, SwapWithEmptyMovesAddress) {
    //prepare
    UniquePtr<int> first = ::make_unique<int>(42);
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
    UniquePtr<int> first = ::make_unique<int>(7);
    UniquePtr<int> second = ::make_unique<int>(42);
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
    UniquePtr<int> pointer = ::make_unique<int>(42);
    int *raw = pointer.get();

    //act
    pointer.swap(pointer);

    //assert
    EXPECT_EQ(pointer.get(), raw);
}

TEST(UniquePtrOwnership, DestructorDestroysOwnedObject) {
    //prepare
    UniquePtr<std::shared_ptr<int>> *pointer = new UniquePtr<std::shared_ptr<int>>(
        ::make_unique<std::shared_ptr<int>>(std::make_shared<int>(42)));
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
    UniquePtr<std::shared_ptr<int>> pointer =
        ::make_unique<std::shared_ptr<int>>(std::make_shared<int>(42));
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

TEST(UniquePtrOwnership, DestroyResourceThroughBaseCallsDerivedDestructor) {
    //prepare
    struct Base {
        virtual ~Base() = default;
    };
    struct Derived : Base {
        std::shared_ptr<int> value = std::make_shared<int>(42);
    };
    UniquePtr<Derived> source = ::make_unique<Derived>();
    std::weak_ptr<int> observed = source->value;
    UniquePtr<Base> pointer(std::move(source));

    //act
    pointer.destroy_resource();

    //assert
    EXPECT_TRUE(observed.expired());
}
