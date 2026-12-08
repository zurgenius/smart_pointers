#include "shared_ptr.h"
#include "unique_ptr.h"

#include <gtest/gtest.h>
#include <memory>
#include <stdlib.h>

// Подменяет выделение памяти только в отдельном исполняемом файле.
int allocations_before_failure = -1;
std::shared_ptr<int> array_value;
const int allocation_failure = 1;

void *operator new(std::size_t size) {
    if (allocations_before_failure == 0) {
        allocations_before_failure = -1;
        throw allocation_failure;
    }
    if (allocations_before_failure > 0) {
        --allocations_before_failure;
    }
    void *pointer = malloc(size == 0 ? 1 : size);
    if (pointer == nullptr) {
        abort();
    }
    return pointer;
}

void operator delete(void *pointer) noexcept { free(pointer); }

void operator delete(void *pointer, std::size_t) noexcept { free(pointer); }

TEST(SharedPtrAllocation, FactoryFailureDeletesObject) {
    //prepare
    std::shared_ptr<int> value = std::make_shared<int>(42);
    std::weak_ptr<int> observed = value;

    bool failed = false;
    allocations_before_failure = 1;

    //act
    try {
        const SharedPtr<std::shared_ptr<int>> pointer = ::make_shared<std::shared_ptr<int>>(value);
    } catch (int error) {
        failed = error == allocation_failure;
    }
    allocations_before_failure = -1;

    //assert
    value.reset();
    EXPECT_TRUE(failed);
    EXPECT_TRUE(observed.expired());
}

TEST(SharedPtrAllocation, CreateResourceFailurePreservesOldOwnership) {
    //prepare
    SharedPtr<int> owner = make_shared<int>(7);
    int *old = owner.get();

    bool failed = false;
    allocations_before_failure = 1;

    //act
    try {
        owner.create_resource(42);
    } catch (int error) {
        failed = error == allocation_failure;
    }
    allocations_before_failure = -1;

    //assert
    EXPECT_TRUE(failed);
    EXPECT_EQ(owner.get(), old);
}

TEST(SharedPtrAllocation, ReplaceResourceFailureDeletesReplacement) {
    //prepare
    SharedPtr<std::shared_ptr<int>> owner =
        ::make_shared<std::shared_ptr<int>>(std::make_shared<int>(7));
    std::shared_ptr<int> value = std::make_shared<int>(42);
    std::weak_ptr<int> observed = value;

    bool failed = false;
    allocations_before_failure = 1;

    //act
    try {
        owner.replace_resource(::make_shared<std::shared_ptr<int>>(value));
    } catch (int error) {
        failed = error == allocation_failure;
    }
    allocations_before_failure = -1;

    //assert
    value.reset();
    EXPECT_TRUE(failed);
    EXPECT_TRUE(observed.expired());
}

TEST(SharedPtrAllocation, CreateArrayFailurePreservesOldArray) {
    //prepare
    SharedPtr<int[]> owner = make_shared_array<int>(1);
    int *old = owner.get();

    bool failed = false;
    allocations_before_failure = 1;

    //act
    try {
        owner.create_resource(2);
    } catch (int error) {
        failed = error == allocation_failure;
    }
    allocations_before_failure = -1;

    //assert
    EXPECT_TRUE(failed);
    EXPECT_EQ(owner.get(), old);
}

TEST(SharedPtrAllocation, ReplaceArrayFailureDeletesReplacement) {
    //prepare
    struct Element {
        std::shared_ptr<int> value = array_value;
    };
    SharedPtr<Element[]> owner = make_shared_array<Element>(1);
    array_value = std::make_shared<int>(42);
    std::weak_ptr<int> observed = array_value;

    bool failed = false;
    allocations_before_failure = 1;

    //act
    try {
        owner.replace_resource(make_shared_array<Element>(2));
    } catch (int error) {
        failed = error == allocation_failure;
    }
    allocations_before_failure = -1;

    //assert
    EXPECT_TRUE(failed);
    array_value.reset();
    EXPECT_TRUE(observed.expired());
}

TEST(UniquePtrAllocation, FactoryNeedsOnlyOneAllocation) {
    //prepare
    allocations_before_failure = 1;

    //act
    const UniquePtr<int> owner = make_unique<int>(42);

    //assert
    const bool used_one_allocation = allocations_before_failure == 0;
    allocations_before_failure = -1;
    EXPECT_TRUE(used_one_allocation);
}
