#include "unique_ptr.h"

#include "../can_use.h"

#include <gtest/gtest.h>
#include <memory>
#include <utility>

TEST(UniquePtrAssignment, MoveAssignmentAcceptsEmptyTarget) {
    //prepare
    UniquePtr<int> source = ::make_unique<int>(42);
    int *raw = source.get();
    UniquePtr<int> target;

    //act
    target = std::move(source);

    //assert
    EXPECT_EQ(target.get(), raw);
    EXPECT_EQ(source.get(), nullptr);
}

TEST(UniquePtrAssignment, MoveAssignmentReleasesPreviousObject) {
    //prepare
    UniquePtr<std::shared_ptr<int>> target =
        ::make_unique<std::shared_ptr<int>>(std::make_shared<int>(7));
    std::weak_ptr<int> old = *target;
    UniquePtr<std::shared_ptr<int>> source =
        ::make_unique<std::shared_ptr<int>>(std::make_shared<int>(42));

    //act
    target = std::move(source);

    //assert
    EXPECT_TRUE(old.expired());
}

TEST(UniquePtrAssignment, MoveAssignmentAcceptsEmptySource) {
    //prepare
    UniquePtr<int> source;
    UniquePtr<int> target = ::make_unique<int>(42);

    //act
    target = std::move(source);

    //assert
    EXPECT_EQ(target.get(), nullptr);
}

TEST(UniquePtrAssignment, SelfMovePreservesOwnership) {
    //prepare
    UniquePtr<int> target = ::make_unique<int>(42);
    UniquePtr<int> &source = target;
    int *raw = target.get();

    //act
    target = std::move(source);

    //assert
    EXPECT_EQ(target.get(), raw);
}

TEST(UniquePtrAssignment, MoveAssignmentFromOwnedChildKeepsChildObject) {
    //prepare
    struct Node {
        UniquePtr<Node> child;
    };
    UniquePtr<Node> root = ::make_unique<Node>();
    root->child = ::make_unique<Node>();
    Node *child = root->child.get();

    //act
    root = std::move(root->child);

    //assert
    EXPECT_EQ(root.get(), child);
}

TEST(UniquePtrAssignment, ConvertingMoveAssignmentKeepsBaseAddress) {
    //prepare
    struct Base {
        virtual ~Base() = default;
    };
    struct Derived : Base {};
    UniquePtr<Derived> source = ::make_unique<Derived>();
    UniquePtr<Base> target;
    const Base *expected = source.get();

    //act
    target = std::move(source);

    //assert
    EXPECT_EQ(target.get(), expected);
    EXPECT_EQ(source.get(), nullptr);
}

TEST(UniquePtrAssignment, CopyAssignmentIsUnavailable) {
    //prepare

    //act
    const bool allowed = can_assign<UniquePtr<int>, const UniquePtr<int> &>(0);

    //assert
    EXPECT_FALSE(allowed);
}
