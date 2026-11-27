#include "smrt_ptr.h"
#include "unique_ptr.h"

#include <cstdlib>
#include <gtest/gtest.h>
#include <new>

// This executable alone replaces allocation, so other tests are unaffected.
static bool fail_next_allocation = false;

void *operator new(std::size_t size) {
    if (fail_next_allocation) {
        fail_next_allocation = false;
        throw std::bad_alloc();
    }
    void *pointer = std::malloc(size == 0 ? 1 : size);
    if (pointer == nullptr) {
        throw std::bad_alloc();
    }
    return pointer;
}

void operator delete(void *pointer) noexcept { std::free(pointer); }

void operator delete(void *pointer, std::size_t) noexcept { std::free(pointer); }

struct AllocationTracked {
    int &destroyed;

    explicit AllocationTracked(int &destroyed) : destroyed(destroyed) {}
    ~AllocationTracked() { destroyed++; }
};

TEST(SmrtPtrAllocationTest, FailedControlBlockAllocationDeletesObject) {
    int destroyed = 0;
    AllocationTracked *raw = new AllocationTracked(destroyed);
    bool failed = false;
    fail_next_allocation = true;

    try {
        SmrtPtr<AllocationTracked> owner(raw);
    } catch (const std::bad_alloc &) {
        failed = true;
    }

    EXPECT_TRUE(failed);
    EXPECT_EQ(destroyed, 1);
}

TEST(SmrtPtrAllocationTest, FailedResetPreservesOldOwnershipAndDeletesNewObject) {
    int old_destroyed = 0;
    int new_destroyed = 0;
    SmrtPtr<AllocationTracked> owner(new AllocationTracked(old_destroyed));
    AllocationTracked *old = owner.get();
    AllocationTracked *replacement = new AllocationTracked(new_destroyed);
    bool failed = false;
    fail_next_allocation = true;

    try {
        owner.reset(replacement);
    } catch (const std::bad_alloc &) {
        failed = true;
    }

    EXPECT_TRUE(failed);
    EXPECT_EQ(owner.get(), old);
    EXPECT_EQ(old_destroyed, 0);
    EXPECT_EQ(new_destroyed, 1);
    owner.reset();
    EXPECT_EQ(old_destroyed, 1);
}

TEST(SmrtPtrAllocationTest, UniqueOwnershipRequiresNoControlBlockAllocation) {
    int destroyed = 0;
    AllocationTracked *raw = new AllocationTracked(destroyed);
    fail_next_allocation = true;
    {
        UniquePtr<AllocationTracked> owner(raw);
        UniquePtr<AllocationTracked> moved(std::move(owner));
    }
    bool no_allocation = fail_next_allocation;
    fail_next_allocation = false;
    EXPECT_TRUE(no_allocation);
    EXPECT_EQ(destroyed, 1);
}

TEST(SmrtPtrAllocationTest, FailedArrayResetPreservesOldArrayAndDeletesReplacement) {
    int old_destroyed = 0;
    int new_destroyed = 0;
    SmrtPtr<AllocationTracked[]> owner(new AllocationTracked[2]{AllocationTracked(old_destroyed),
                                                                AllocationTracked(old_destroyed)});
    AllocationTracked *old = owner.get();
    AllocationTracked *replacement =
        new AllocationTracked[3]{AllocationTracked(new_destroyed), AllocationTracked(new_destroyed),
                                 AllocationTracked(new_destroyed)};
    fail_next_allocation = true;

    EXPECT_THROW(owner.reset(replacement), std::bad_alloc);

    EXPECT_EQ(owner.get(), old);
    EXPECT_EQ(old_destroyed, 0);
    EXPECT_EQ(new_destroyed, 3);
    owner.reset();
    EXPECT_EQ(old_destroyed, 2);
}
