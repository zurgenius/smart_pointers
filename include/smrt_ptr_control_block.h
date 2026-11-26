#pragma once

struct SmrtPtrControlBlock {
    int strong_refs = 1;
    const void *managed;
    void (*destroy)(const void *);

    void add_ref() { ++strong_refs; }

    static void release_ref(SmrtPtrControlBlock *block) {
        if (block && --block->strong_refs == 0) {
            block->destroy(block->managed);
            delete block;
        }
    }
};
