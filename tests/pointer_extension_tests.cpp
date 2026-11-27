#include "smrt_ptr.h"
#include "unique_ptr.h"

#include <gtest/gtest.h>
#include <type_traits>
#include <utility>

struct CountedElement {
    inline static int destroyed = 0;
    int value = 42;

    ~CountedElement() { destroyed++; }
};

TEST(PointerExtensionTest, SharedResetToCurrentAddressPreservesAllOwners) {
    CountedElement::destroyed = 0;
    SmrtPtr<CountedElement> owner(new CountedElement());
    SmrtPtr<CountedElement> copy(owner);

    owner.reset(owner.get());

    EXPECT_EQ(owner.get(), copy.get());
    owner.reset();
    ASSERT_EQ(CountedElement::destroyed, 0);
    EXPECT_EQ(copy->value, 42);
    copy.reset();
    EXPECT_EQ(CountedElement::destroyed, 1);
}

TEST(PointerExtensionTest, UniqueMoveReleasesOldObjectAndEmptiesSource) {
    CountedElement::destroyed = 0;
    UniquePtr<CountedElement> source(new CountedElement());
    UniquePtr<CountedElement> target(new CountedElement());
    CountedElement *raw = source.get();

    target = std::move(source);

    EXPECT_FALSE(source);
    EXPECT_EQ(target.get(), raw);
    EXPECT_EQ(target->value, 42);
    EXPECT_EQ(CountedElement::destroyed, 1);
    target.reset();
    EXPECT_EQ(CountedElement::destroyed, 2);
}

TEST(PointerExtensionTest, UniqueSelfMoveAndResetToCurrentAddressPreserveObject) {
    UniquePtr<int> owner(new int(42));
    UniquePtr<int> &alias = owner;
    owner = std::move(alias);
    owner.reset(owner.get());

    ASSERT_TRUE(owner);
    EXPECT_EQ(*owner, 42);
}

TEST(PointerExtensionTest, UniqueReleaseTransfersCleanupToCaller) {
    CountedElement::destroyed = 0;
    UniquePtr<CountedElement> owner(new CountedElement());
    CountedElement *raw = owner.release();

    EXPECT_EQ(owner.get(), nullptr);
    EXPECT_EQ(CountedElement::destroyed, 0);
    delete raw;
    EXPECT_EQ(CountedElement::destroyed, 1);
}

struct ExtensionLeft {
    int padding = 1;
    virtual ~ExtensionLeft() = default;
};

struct ExtensionBase {
    int value = 7;
    virtual ~ExtensionBase() = default;
};

struct ExtensionDerived : ExtensionLeft, ExtensionBase {
    int &destroyed;

    explicit ExtensionDerived(int &destroyed) : destroyed(destroyed) {}
    ~ExtensionDerived() override { destroyed++; }
};

TEST(PointerExtensionTest, UniqueUpcastCallsVirtualDestructor) {
    int destroyed = 0;
    {
        UniquePtr<ExtensionDerived> derived(new ExtensionDerived(destroyed));
        ExtensionBase *expected = static_cast<ExtensionBase *>(derived.get());
        UniquePtr<ExtensionBase> base(std::move(derived));

        EXPECT_FALSE(derived);
        EXPECT_EQ(base.get(), expected);
        EXPECT_EQ(base->value, 7);
    }
    EXPECT_EQ(destroyed, 1);
}

TEST(PointerExtensionTest, UniqueConvertingAssignmentAndResetDeleteDerived) {
    int destroyed = 0;
    UniquePtr<ExtensionBase> base(new ExtensionDerived(destroyed));
    UniquePtr<ExtensionDerived> derived(new ExtensionDerived(destroyed));
    base = std::move(derived);
    EXPECT_EQ(destroyed, 1);
    EXPECT_FALSE(derived);
    base.reset(new ExtensionDerived(destroyed));
    EXPECT_EQ(destroyed, 2);
    base.reset();
    EXPECT_EQ(destroyed, 3);
}

TEST(PointerExtensionTest, UniqueEmptyAndReplacementAreConsistent) {
    UniquePtr<int> empty;
    UniquePtr<int> null = nullptr;
    EXPECT_FALSE(null);
    EXPECT_FALSE(empty);
    empty.reset(new int(7));
    EXPECT_TRUE(empty);
    UniquePtr<const int> target;
    target = std::move(empty);
    EXPECT_FALSE(empty);
    EXPECT_EQ(*target, 7);
    target.reset(nullptr);
    target.reset();
    EXPECT_FALSE(target);
}

struct SharedParent {
    SmrtPtr<SharedParent> child;
    int value = 42;
};

TEST(PointerExtensionTest, SharedMoveFromOwnedChildSurvivesParentDeletion) {
    SmrtPtr<SharedParent> root(new SharedParent());
    root->child.reset(new SharedParent());
    SharedParent *child = root->child.get();

    root = std::move(root->child);

    EXPECT_EQ(root.get(), child);
    EXPECT_EQ(root->value, 42);
}

struct UniqueParent {
    UniquePtr<UniqueParent> child;
    int value = 42;
};

TEST(PointerExtensionTest, UniqueMoveFromOwnedChildSurvivesParentDeletion) {
    UniquePtr<UniqueParent> root(new UniqueParent());
    root->child.reset(new UniqueParent());
    UniqueParent *child = root->child.get();

    root = std::move(root->child);

    EXPECT_EQ(root.get(), child);
    EXPECT_EQ(root->value, 42);
}

static_assert(!std::is_copy_constructible<UniquePtr<int>>::value);
static_assert(!std::is_copy_assignable<UniquePtr<int>>::value);
static_assert(std::is_constructible<UniquePtr<ExtensionBase>, UniquePtr<ExtensionDerived>>::value);
static_assert(
    !std::is_constructible<UniquePtr<ExtensionBase>, const UniquePtr<ExtensionDerived> &>::value);
static_assert(!std::is_constructible<UniquePtr<ExtensionDerived>, UniquePtr<ExtensionBase>>::value);

static_assert(sizeof(UniquePtr<int>) == sizeof(int *));

TEST(PointerExtensionTest, UniqueArrayMovesAndDestroysAllElements) {
    CountedElement::destroyed = 0;
    UniquePtr<CountedElement[]> source(new CountedElement[3]);
    source[1].value = 7;

    UniquePtr<const CountedElement[]> target(std::move(source));

    EXPECT_FALSE(source);
    EXPECT_EQ(target[1].value, 7);
    EXPECT_EQ(CountedElement::destroyed, 0);
    target.reset();
    EXPECT_EQ(CountedElement::destroyed, 3);
}

TEST(PointerExtensionTest, UniqueArrayResetAndReleaseTransferCleanup) {
    CountedElement::destroyed = 0;
    UniquePtr<CountedElement[]> owner(new CountedElement[2]);
    owner.reset(owner.get());
    EXPECT_EQ(CountedElement::destroyed, 0);
    owner.reset(new CountedElement[3]);
    EXPECT_EQ(CountedElement::destroyed, 2);

    CountedElement *raw = owner.release();

    EXPECT_FALSE(owner);
    EXPECT_EQ(CountedElement::destroyed, 2);
    delete[] raw;
    EXPECT_EQ(CountedElement::destroyed, 5);
}

TEST(PointerExtensionTest, SharedArrayKeepsElementsAliveUntilLastOwner) {
    CountedElement::destroyed = 0;
    SmrtPtr<CountedElement[]> owner(new CountedElement[3]);
    owner[2].value = 9;
    SmrtPtr<const CountedElement[]> copy = owner;
    SmrtPtr<const CountedElement[]> moved = std::move(owner);
    EXPECT_FALSE(owner);
    copy.reset();
    ASSERT_EQ(CountedElement::destroyed, 0);
    EXPECT_EQ(moved[2].value, 9);

    moved.reset();

    EXPECT_EQ(CountedElement::destroyed, 3);
}

template <class Owner, class Value, class = void> struct CanResetWith : std::false_type {};

template <class Owner, class Value>
struct CanResetWith<Owner, Value,
                    std::void_t<decltype(std::declval<Owner &>().reset(std::declval<Value *>()))>>
    : std::true_type {};

static_assert(!std::is_constructible_v<UniquePtr<ExtensionBase[]>, ExtensionDerived *>);
static_assert(!std::is_constructible_v<SmrtPtr<ExtensionBase[]>, ExtensionDerived *>);
static_assert(!CanResetWith<UniquePtr<ExtensionBase[]>, ExtensionDerived>::value);
static_assert(!CanResetWith<SmrtPtr<ExtensionBase[]>, ExtensionDerived>::value);
static_assert(!std::is_constructible_v<UniquePtr<ExtensionBase[]>, UniquePtr<ExtensionDerived[]>>);
static_assert(!std::is_constructible_v<SmrtPtr<ExtensionBase[]>, SmrtPtr<ExtensionDerived[]>>);
static_assert(!std::is_constructible_v<UniquePtr<int>, UniquePtr<int[]>>);
static_assert(!std::is_constructible_v<SmrtPtr<int>, SmrtPtr<int[]>>);
static_assert(!std::is_constructible_v<UniquePtr<int[]>, UniquePtr<int>>);
static_assert(!std::is_constructible_v<SmrtPtr<int[]>, SmrtPtr<int>>);
static_assert(!std::is_copy_constructible_v<UniquePtr<int[]>>);
