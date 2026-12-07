#include "unique_ptr.h"

#include "../can_use.h"

#include <gtest/gtest.h>
#include <memory>
#include <utility>

TEST(UniquePtrAssignment, MoveAssignmentAcceptsEmptyTarget) {
    //prepare
    int *raw = new int(42);
    UniquePtr<int> source(raw);
    UniquePtr<int> target;

    //act
    target = std::move(source);

    //assert
    EXPECT_EQ(target.get(), raw);
    EXPECT_EQ(source.get(), nullptr);
}

TEST(UniquePtrAssignment, MoveAssignmentReleasesPreviousObject) {
    //prepare
    UniquePtr<std::shared_ptr<int>> target(new std::shared_ptr<int>(std::make_shared<int>(7)));
    std::weak_ptr<int> old = *target;
    UniquePtr<std::shared_ptr<int>> source(new std::shared_ptr<int>(std::make_shared<int>(42)));

    //act
    target = std::move(source);

    //assert
    EXPECT_TRUE(old.expired());
}

TEST(UniquePtrAssignment, MoveAssignmentAcceptsEmptySource) {
    //prepare
    UniquePtr<int> source;
    UniquePtr<int> target(new int(42));

    //act
    target = std::move(source);

    //assert
    EXPECT_EQ(target.get(), nullptr);
}

TEST(UniquePtrAssignment, SelfMovePreservesOwnership) {
    //prepare
    UniquePtr<int> target(new int(42));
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
    UniquePtr<Node> root(new Node());
    Node *child = new Node();
    root->child.replace_resource(child);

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
    UniquePtr<Derived> source(new Derived());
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
