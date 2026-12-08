#include "shared_ptr.h"

#include <gtest/gtest.h>
#include <memory>
#include <utility>

TEST(SharedPtrAssignment, MoveAssignmentAcceptsEmptyTarget) {
    //prepare
    SharedPtr<int> source = ::make_shared<int>(42);
    int *raw = source.get();
    SharedPtr<int> target;

    //act
    target = std::move(source);

    //assert
    EXPECT_EQ(target.get(), raw);
    EXPECT_EQ(source.get(), nullptr);
}

TEST(SharedPtrAssignment, MoveAssignmentReleasesPreviousObject) {
    //prepare
    SharedPtr<std::shared_ptr<int>> target =
        ::make_shared<std::shared_ptr<int>>(std::make_shared<int>(7));
    std::weak_ptr<int> old = *target;
    SharedPtr<std::shared_ptr<int>> source =
        ::make_shared<std::shared_ptr<int>>(std::make_shared<int>(42));

    //act
    target = std::move(source);

    //assert
    EXPECT_TRUE(old.expired());
}

TEST(SharedPtrAssignment, MoveAssignmentAcceptsEmptySource) {
    //prepare
    SharedPtr<int> source;
    SharedPtr<int> target = ::make_shared<int>(42);

    //act
    target = std::move(source);

    //assert
    EXPECT_EQ(target.get(), nullptr);
}

TEST(SharedPtrAssignment, SelfMovePreservesOwnership) {
    //prepare
    SharedPtr<int> target = ::make_shared<int>(42);
    SharedPtr<int> &source = target;
    int *raw = target.get();

    //act
    target = std::move(source);

    //assert
    EXPECT_EQ(target.get(), raw);
}

TEST(SharedPtrAssignment, MoveAssignmentFromOwnedChildKeepsChildObject) {
    //prepare
    struct Node {
        SharedPtr<Node> child;
    };
    SharedPtr<Node> root = ::make_shared<Node>();
    root->child = ::make_shared<Node>();
    Node *child = root->child.get();

    //act
    root = std::move(root->child);

    //assert
    EXPECT_EQ(root.get(), child);
}

TEST(SharedPtrAssignment, ConvertingMoveAssignmentKeepsBaseAddress) {
    //prepare
    struct Base {
        virtual ~Base() = default;
    };
    struct Derived : Base {};
    SharedPtr<Derived> source = ::make_shared<Derived>();
    SharedPtr<Base> target;
    const Base *expected = source.get();

    //act
    target = std::move(source);

    //assert
    EXPECT_EQ(target.get(), expected);
    EXPECT_EQ(source.get(), nullptr);
}

TEST(SharedPtrAssignment, CopyAssignmentAcceptsEmptyTarget) {
    //prepare
    const SharedPtr<int> source = ::make_shared<int>(42);
    SharedPtr<int> target;

    //act
    target = source;

    //assert
    EXPECT_EQ(target.get(), source.get());
}

TEST(SharedPtrAssignment, CopyAssignmentAcceptsEmptySource) {
    //prepare
    const SharedPtr<int> source;
    SharedPtr<int> target = ::make_shared<int>(42);

    //act
    target = source;

    //assert
    EXPECT_EQ(target.get(), nullptr);
}

TEST(SharedPtrAssignment, CopyAssignmentReleasesPreviousObject) {
    //prepare
    SharedPtr<std::shared_ptr<int>> target =
        ::make_shared<std::shared_ptr<int>>(std::make_shared<int>(7));
    std::weak_ptr<int> old = *target;
    const SharedPtr<std::shared_ptr<int>> source =
        ::make_shared<std::shared_ptr<int>>(std::make_shared<int>(42));

    //act
    target = source;

    //assert
    EXPECT_TRUE(old.expired());
}

TEST(SharedPtrAssignment, SelfCopyPreservesOwnership) {
    //prepare
    SharedPtr<int> target = ::make_shared<int>(42);
    const SharedPtr<int> &source = target;
    int *raw = target.get();

    //act
    target = source;

    //assert
    EXPECT_EQ(target.get(), raw);
}

TEST(SharedPtrAssignment, CopyAssignmentBetweenOwnersOfSameObject) {
    //prepare
    SharedPtr<int> target = ::make_shared<int>(42);
    const SharedPtr<int> source(target);
    int *raw = target.get();

    //act
    target = source;

    //assert
    EXPECT_EQ(target.get(), raw);
}

TEST(SharedPtrAssignment, ConvertingCopyAssignmentKeepsBaseAddress) {
    //prepare
    struct Base {};
    struct Derived : Base {};
    const SharedPtr<Derived> source = ::make_shared<Derived>();
    SharedPtr<Base> target;
    const Base *expected = source.get();

    //act
    target = source;

    //assert
    EXPECT_EQ(target.get(), expected);
}
