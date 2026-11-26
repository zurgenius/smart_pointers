#include "array_sequence.h"
#include "smrt_ptr.h"

#include <gtest/gtest.h>
#include <type_traits>
#include <utility>

struct Tracked {
    int &destroyed;
    int value;

    explicit Tracked(int &destroyed, int value = 42) : destroyed(destroyed), value(value) {}
    ~Tracked() { destroyed++; }
};

TEST(SmrtPtrTest, LastOwnerDestroysObject) {
    int destroyed = 0;
    {
        SmrtPtr<Tracked> owner(new Tracked(destroyed));

        EXPECT_EQ(owner.use_count(), 1u);
        EXPECT_EQ(destroyed, 0);
    }

    EXPECT_EQ(destroyed, 1);
}

TEST(SmrtPtrTest, EmptyPointersHaveNoOwners) {
    SmrtPtr<int> empty;
    SmrtPtr<int> null = nullptr;
    int *raw = nullptr;
    SmrtPtr<int> typed_null(raw);
    SmrtPtr<int> copy(empty);
    SmrtPtr<int> moved(std::move(copy));

    EXPECT_FALSE(empty);
    EXPECT_FALSE(null);
    EXPECT_FALSE(typed_null);
    EXPECT_FALSE(copy);
    EXPECT_FALSE(moved);
    EXPECT_EQ(empty.get(), nullptr);
    EXPECT_EQ(typed_null.use_count(), 0u);
    EXPECT_EQ(moved.use_count(), 0u);
}

TEST(SmrtPtrTest, CopiesShareObjectUntilLastOwnerResets) {
    int destroyed = 0;
    SmrtPtr<Tracked> owner(new Tracked(destroyed));
    {
        SmrtPtr<Tracked> copy(owner);

        EXPECT_EQ(copy.get(), owner.get());
        EXPECT_EQ(owner.use_count(), 2u);
        copy->value = 99;
        EXPECT_EQ((*owner).value, 99);

        owner.reset();
        EXPECT_FALSE(owner);
        EXPECT_EQ(copy.use_count(), 1u);
        EXPECT_EQ(destroyed, 0);
    }
    EXPECT_EQ(destroyed, 1);
}

TEST(SmrtPtrTest, DestroyingCopyLeavesOriginalAlive) {
    int destroyed = 0;
    SmrtPtr<Tracked> owner(new Tracked(destroyed));
    {
        SmrtPtr<Tracked> copy(owner);
        EXPECT_EQ(copy.use_count(), 2u);
    }

    EXPECT_EQ(owner.use_count(), 1u);
    EXPECT_EQ(owner->value, 42);
    EXPECT_EQ(destroyed, 0);
}

TEST(SmrtPtrTest, MoveTransfersOwnershipWithoutAddingOwner) {
    int destroyed = 0;
    SmrtPtr<Tracked> source(new Tracked(destroyed));
    Tracked *raw = source.get();

    SmrtPtr<Tracked> target(std::move(source));

    EXPECT_FALSE(source);
    EXPECT_EQ(source.use_count(), 0u);
    EXPECT_EQ(target.get(), raw);
    EXPECT_EQ(target.use_count(), 1u);
    EXPECT_EQ(destroyed, 0);
}

TEST(SmrtPtrTest, CopyAssignmentReleasesOldObject) {
    int destroyed = 0;
    SmrtPtr<Tracked> source(new Tracked(destroyed, 10));
    SmrtPtr<Tracked> target(new Tracked(destroyed, 20));

    target = source;

    EXPECT_EQ(destroyed, 1);
    EXPECT_EQ(target.get(), source.get());
    EXPECT_EQ(target.use_count(), 2u);
    EXPECT_EQ(target->value, 10);
}

TEST(SmrtPtrTest, MoveAssignmentReleasesOldObject) {
    int destroyed = 0;
    SmrtPtr<Tracked> source(new Tracked(destroyed, 10));
    SmrtPtr<Tracked> target(new Tracked(destroyed, 20));
    Tracked *raw = source.get();

    target = std::move(source);

    EXPECT_EQ(destroyed, 1);
    EXPECT_FALSE(source);
    EXPECT_EQ(target.get(), raw);
    EXPECT_EQ(target.use_count(), 1u);
}

TEST(SmrtPtrTest, AssignmentFromEmptyReleasesOwnership) {
    int destroyed = 0;
    SmrtPtr<Tracked> empty;
    SmrtPtr<Tracked> target(new Tracked(destroyed));
    target = empty;

    EXPECT_FALSE(target);
    EXPECT_EQ(destroyed, 1);

    target.reset(new Tracked(destroyed));
    target = std::move(empty);

    EXPECT_FALSE(target);
    EXPECT_EQ(destroyed, 2);
}

TEST(SmrtPtrTest, SelfAssignmentAndSelfMovePreserveObject) {
    int destroyed = 0;
    SmrtPtr<Tracked> owner(new Tracked(destroyed));
    SmrtPtr<Tracked> &alias = owner;
    Tracked *raw = owner.get();

    owner = alias;
    owner = std::move(alias);

    EXPECT_EQ(owner.get(), raw);
    EXPECT_EQ(owner.use_count(), 1u);
    EXPECT_EQ(destroyed, 0);
}

TEST(SmrtPtrTest, AssigningOwnersOfSameObjectKeepsCorrectCount) {
    int destroyed = 0;
    SmrtPtr<Tracked> first(new Tracked(destroyed));
    SmrtPtr<Tracked> second(first);

    first = second;
    EXPECT_EQ(first.use_count(), 2u);

    first = std::move(second);
    EXPECT_FALSE(second);
    EXPECT_EQ(first.use_count(), 1u);
    EXPECT_EQ(destroyed, 0);
}

TEST(SmrtPtrTest, ResetReplacesObjectAndCanBeRepeated) {
    int destroyed = 0;
    SmrtPtr<Tracked> owner(new Tracked(destroyed));

    owner.reset(new Tracked(destroyed, 99));

    EXPECT_EQ(destroyed, 1);
    EXPECT_EQ(owner->value, 99);
    EXPECT_EQ(owner.use_count(), 1u);

    owner.reset(nullptr);
    owner.reset();
    EXPECT_FALSE(owner);
    EXPECT_EQ(owner.use_count(), 0u);
    EXPECT_EQ(destroyed, 2);
}

TEST(SmrtPtrTest, SwapExchangesOwnersWithoutDeletingObjects) {
    int destroyed = 0;
    SmrtPtr<Tracked> first(new Tracked(destroyed, 10));
    SmrtPtr<Tracked> second;
    Tracked *raw = first.get();

    first.swap(second);
    second.swap(second);

    EXPECT_FALSE(first);
    EXPECT_EQ(second.get(), raw);
    EXPECT_EQ(second.use_count(), 1u);
    EXPECT_EQ(destroyed, 0);
}

struct Base {
    int value = 42;
};

// Base deliberately has no virtual destructor: deletion must retain the original type.
struct Derived : Base {
    int &destroyed;

    explicit Derived(int &destroyed) : destroyed(destroyed) {}
    ~Derived() { destroyed++; }
};

struct Unrelated {};
struct PrivateDerived : private Base {};

static_assert(std::is_convertible<SmrtPtr<Derived>, SmrtPtr<Base>>::value);
static_assert(std::is_constructible<SmrtPtr<Base>, Derived *>::value);
static_assert(!std::is_constructible<SmrtPtr<Derived>, SmrtPtr<Base>>::value);
static_assert(!std::is_constructible<SmrtPtr<Base>, SmrtPtr<Unrelated>>::value);
static_assert(!std::is_constructible<SmrtPtr<Base>, Unrelated *>::value);
static_assert(!std::is_constructible<SmrtPtr<Base>, SmrtPtr<PrivateDerived>>::value);
static_assert(!std::is_assignable<SmrtPtr<Derived> &, SmrtPtr<Base>>::value);
static_assert(std::is_constructible<SmrtPtr<const int>, SmrtPtr<int>>::value);
static_assert(!std::is_constructible<SmrtPtr<int>, SmrtPtr<const int>>::value);

TEST(SmrtPtrTest, UpcastSharesOwnershipAndRetainsDerivedDeleter) {
    int destroyed = 0;
    {
        SmrtPtr<Derived> derived(new Derived(destroyed));
        SmrtPtr<Base> base = derived;

        EXPECT_EQ(base.get(), static_cast<Base *>(derived.get()));
        EXPECT_EQ(base.use_count(), 2u);
        derived.reset();
        EXPECT_EQ(destroyed, 0);
        EXPECT_EQ(base->value, 42);
    }
    EXPECT_EQ(destroyed, 1);
}

TEST(SmrtPtrTest, RawDerivedPointerRetainsOriginalDeleter) {
    int destroyed = 0;
    {
        SmrtPtr<Base> base(new Derived(destroyed));
        EXPECT_EQ(base.use_count(), 1u);
        base.reset(new Derived(destroyed));
        EXPECT_EQ(destroyed, 1);
    }
    EXPECT_EQ(destroyed, 2);
}

TEST(SmrtPtrTest, ConvertingMoveTransfersSameOwnership) {
    int destroyed = 0;
    SmrtPtr<Derived> derived(new Derived(destroyed));
    Derived *raw = derived.get();

    SmrtPtr<Base> base(std::move(derived));

    EXPECT_FALSE(derived);
    EXPECT_EQ(base.get(), static_cast<Base *>(raw));
    EXPECT_EQ(base.use_count(), 1u);
    base.reset();
    EXPECT_EQ(destroyed, 1);
}

TEST(SmrtPtrTest, ConvertingAssignmentsReleaseOldOwnership) {
    int destroyed = 0;
    SmrtPtr<Derived> derived(new Derived(destroyed));
    SmrtPtr<Base> base(new Derived(destroyed));

    base = derived;
    EXPECT_EQ(destroyed, 1);
    EXPECT_EQ(base.use_count(), 2u);

    base = std::move(derived);
    EXPECT_FALSE(derived);
    EXPECT_EQ(base.use_count(), 1u);
    base.reset();
    EXPECT_EQ(destroyed, 2);
}

struct Left {
    int padding = 1;
};

struct Right {
    int value = 7;
};

struct Multiple : Left, Right {
    int &destroyed;

    explicit Multiple(int &destroyed) : destroyed(destroyed) {}
    ~Multiple() { destroyed++; }
};

TEST(SmrtPtrTest, MultipleInheritanceAdjustsAccessPointerButKeepsOriginalDeleter) {
    int destroyed = 0;
    SmrtPtr<Multiple> derived(new Multiple(destroyed));
    Right *expected = static_cast<Right *>(derived.get());
    SmrtPtr<Right> right = derived;

    EXPECT_EQ(right.get(), expected);
    EXPECT_EQ(right->value, 7);
    derived.reset();
    right.reset();
    EXPECT_EQ(destroyed, 1);
}

TEST(SmrtPtrTest, ConvertingMoveKeepsOtherOwnersAndAdjustedPointer) {
    int destroyed = 0;
    SmrtPtr<Multiple> source(new Multiple(destroyed));
    SmrtPtr<Multiple> peer(source);
    Right *expected = static_cast<Right *>(source.get());

    SmrtPtr<Right> target(std::move(source));

    EXPECT_EQ(source.get(), nullptr);
    EXPECT_EQ(source.use_count(), 0u);
    EXPECT_EQ(target.get(), expected);
    EXPECT_EQ(target.use_count(), 2u);
    peer.reset();
    EXPECT_EQ(target.use_count(), 1u);
    EXPECT_EQ(target->value, 7);
    EXPECT_EQ(destroyed, 0);
    target.reset();
    EXPECT_EQ(destroyed, 1);
}

TEST(SmrtPtrTest, EmptyConvertingCopyAndMoveStayEmpty) {
    SmrtPtr<Derived> source;
    SmrtPtr<Base> copy(source);
    SmrtPtr<Base> moved(std::move(source));

    EXPECT_FALSE(source);
    EXPECT_FALSE(copy);
    EXPECT_FALSE(moved);
    EXPECT_EQ(copy.use_count(), 0u);
    EXPECT_EQ(moved.use_count(), 0u);
}

TEST(SmrtPtrTest, ConstConversionSharesObject) {
    SmrtPtr<int> owner(new int(42));
    SmrtPtr<const int> observer = owner;

    *owner = 99;

    EXPECT_EQ(*observer, 99);
    EXPECT_EQ(observer.use_count(), 2u);
}

TEST(SmrtPtrTest, SequenceRetainsElementsAndReleasesThemOnDestruction) {
    int destroyed = 0;
    {
        SmrtPtr<Sequence<SmrtPtr<Tracked>>> sequence(new MutableArraySequence<SmrtPtr<Tracked>>());
        SmrtPtr<Tracked> value(new Tracked(destroyed));
        sequence->append(value);

        EXPECT_EQ(value.use_count(), 2u);
        value.reset();
        EXPECT_EQ(destroyed, 0);
        EXPECT_EQ(sequence->get(0)->value, 42);

        // Exercise DynamicArray reallocation with non-trivial element ownership.
        sequence->append(SmrtPtr<Tracked>(new Tracked(destroyed, 99)));
        EXPECT_EQ(sequence->get(0).use_count(), 1u);
        EXPECT_EQ(sequence->get(1).use_count(), 1u);

        SmrtPtr<Sequence<SmrtPtr<Tracked>>> copy = sequence;
        sequence.reset();
        EXPECT_EQ(copy->get_count(), 2);
        EXPECT_EQ(destroyed, 0);
    }
    EXPECT_EQ(destroyed, 2);
}
