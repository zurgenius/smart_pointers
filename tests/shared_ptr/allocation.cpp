#include "shared_ptr.h"
#include "unique_ptr.h"

#include <gtest/gtest.h>
#include <memory>
#include <stdlib.h>

// Подменяет выделение памяти только в отдельном исполняемом файле.
bool fail_next_allocation = false;
const int allocation_failure = 1;

void *operator new(std::size_t size) {
    if (fail_next_allocation) {
        fail_next_allocation = false;
        throw allocation_failure;
    }
    void *pointer = malloc(size == 0 ? 1 : size);
    if (pointer == nullptr) {
        abort();
    }
    return pointer;
}

void operator delete(void *pointer) noexcept { free(pointer); }

void operator delete(void *pointer, std::size_t) noexcept { free(pointer); }

TEST(SharedPtrAllocation, ConstructorFailureDeletesObject) {
    //prepare
    std::shared_ptr<int> *raw = new std::shared_ptr<int>(std::make_shared<int>(42));
    std::weak_ptr<int> observed = *raw;

    bool failed = false;
    fail_next_allocation = true;

    //act
    try {
        const SharedPtr<std::shared_ptr<int>> pointer(raw);
    } catch (int error) {
        failed = error == allocation_failure;
    }
    fail_next_allocation = false;

    //assert
    EXPECT_TRUE(failed);
    EXPECT_TRUE(observed.expired());
}

TEST(SharedPtrAllocation, ReplaceResourceFailurePreservesOldOwnership) {
    //prepare
    SharedPtr<int> owner(new int(7));
    int *old = owner.get();
    int *replacement = new int(42);

    bool failed = false;
    fail_next_allocation = true;

    //act
    try {
        owner.replace_resource(replacement);
    } catch (int error) {
        failed = error == allocation_failure;
    }
    fail_next_allocation = false;

    //assert
    EXPECT_TRUE(failed);
    EXPECT_EQ(owner.get(), old);
}

TEST(SharedPtrAllocation, ReplaceResourceFailureDeletesReplacement) {
    //prepare
    SharedPtr<std::shared_ptr<int>> owner(new std::shared_ptr<int>(std::make_shared<int>(7)));
    std::shared_ptr<int> *replacement = new std::shared_ptr<int>(std::make_shared<int>(42));
    std::weak_ptr<int> observed = *replacement;

    bool failed = false;
    fail_next_allocation = true;

    //act
    try {
        owner.replace_resource(replacement);
    } catch (int error) {
        failed = error == allocation_failure;
    }
    fail_next_allocation = false;

    //assert
    EXPECT_TRUE(failed);
    EXPECT_TRUE(observed.expired());
}

TEST(SharedPtrAllocation, ReplaceArrayFailurePreservesOldArray) {
    //prepare
    SharedPtr<int[]> owner(new int[1]{7});
    int *old = owner.get();
    int *replacement = new int[2]{42, 43};

    bool failed = false;
    fail_next_allocation = true;

    //act
    try {
        owner.replace_resource(replacement);
    } catch (int error) {
        failed = error == allocation_failure;
    }
    fail_next_allocation = false;

    //assert
    EXPECT_TRUE(failed);
    EXPECT_EQ(owner.get(), old);
}

TEST(SharedPtrAllocation, ReplaceArrayFailureDeletesReplacement) {
    //prepare
    SharedPtr<std::shared_ptr<int>[]> owner(new std::shared_ptr<int>[1]{});
    std::shared_ptr<int> *replacement =
        new std::shared_ptr<int>[2]{std::make_shared<int>(42), std::make_shared<int>(43)};
    std::weak_ptr<int> first = replacement[0];
    std::weak_ptr<int> last = replacement[1];

    bool failed = false;
    fail_next_allocation = true;

    //act
    try {
        owner.replace_resource(replacement);
    } catch (int error) {
        failed = error == allocation_failure;
    }
    fail_next_allocation = false;

    //assert
    EXPECT_TRUE(failed);
    EXPECT_TRUE(first.expired());
    EXPECT_TRUE(last.expired());
}

TEST(UniquePtrAllocation, ConstructorNeedsNoExtraAllocation) {
    //prepare
    int *raw = new int(42);
    fail_next_allocation = true;

    //act
    const UniquePtr<int> owner(raw);

    //assert
    const bool allocation_was_unused = fail_next_allocation;
    fail_next_allocation = false;
    EXPECT_TRUE(allocation_was_unused);
}
