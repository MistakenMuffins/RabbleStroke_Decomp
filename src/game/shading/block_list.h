#ifndef BLOCK_LIST_H
#define BLOCK_LIST_H

#include "common.h"

// Keeps track of which parts of something (memory, numbers) are free. Each free part is one number: where it starts in the lower bits, and how long
// it is, less 1, in the ones above.
struct BlockAllocator {
    unsigned short count; // of the free parts
    unsigned short capacity;
    unsigned int *parts; // not sorted
    unsigned int size;
    unsigned int free_size;
    int start_bits; // so many of the lower bits are for the start
    unsigned int start_mask;

    // capacity 0: enough for every second one to be free.
    BlockAllocator(int start_bits, unsigned int size, int capacity) NAMED(BlockAllocator__ctor);
    ~BlockAllocator();
    int RS_take(unsigned int length) NAMED(BlockAllocator__RS_take); // returns where it starts, or -1
    void RS_giveBack(unsigned int start, unsigned int length) NAMED(BlockAllocator__RS_giveBack);
    void RS_reset(unsigned int size) NAMED(BlockAllocator__RS_reset); // everything is free
    int RS_hasRoom(unsigned int length) NAMED(BlockAllocator__RS_hasRoom); // whether one part is long enough

    unsigned int RS_getStart(int number) const { return parts[number] & start_mask; }
    unsigned int RS_getLength(int number) const { return (parts[number] >> start_bits) + 1; }
};

#endif
