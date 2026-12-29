#include "common.h"
#include "objects/object_table.h"
#include "shading/block_list.h"

// Takes the beginning of the last free part that is long enough. Returns where it starts, or -1 if there is none.
int BlockAllocator::RS_take(unsigned int length)
{
    if (count && free_size >= length) {
        unsigned int start = size;
        unsigned int none = start;
        unsigned int found = 0;
        unsigned int found_length = 0;

        for (unsigned int i = 0; i < count; i++) {
            unsigned int part_length = RS_getLength(i);
            if (part_length >= length) {
                found_length = part_length;
                found = i;
                start = RS_getStart(i);
            }
        }
        if (start != none) {
            found_length -= length;
            if (found_length) {
                parts[found] = (start + length) | (found_length - 1) << start_bits;
            } else {
                count--;
                parts[found] = parts[count];
            }
            free_size -= length;
            return start;
        }
    }
    return -1;
}

// Makes a part free again, and puts it together with the free ones right before and after it.
void BlockAllocator::RS_giveBack(unsigned int start, unsigned int length)
{
    unsigned int end = start + length;
    int old_count = count;
    unsigned int part_count = (u16)old_count;
    unsigned int before_start = 0;
    int after = -1;
    int before = -1;
    unsigned int after_length = 0;
    unsigned int before_length = 0;

    for (unsigned int i = 0; i < part_count; i++) {
        unsigned int part_length = (parts[i] >> start_bits) + 1;
        unsigned int part_start = RS_getStart(i);
        if (part_start + part_length == start) {
            before = i;
            before_length = part_length;
            before_start = part_start;
            if (after != -1)
                break;
        }
        if (part_start == end) {
            after_length = part_length;
            after = i;
            if (before != -1)
                break;
        }
    }

    if (before == -1) {
        if (after == -1) {
            count = old_count + 1;
            parts[part_count] = start | (length - 1) << start_bits;
        } else {
            parts[after] = start | (after_length + length - 1) << start_bits;
        }
    } else if (after == -1) {
        parts[before] = before_start | (before_length + length - 1) << start_bits;
    } else {
        parts[before] = before_start | (before_length + after_length + length - 1) << start_bits;
        count--;
        parts[after] = parts[count];
    }
    free_size += length;
}

// Makes a list in which everything is free.
BlockAllocator::BlockAllocator(int start_bits, unsigned int size, int capacity)
{
    RS_memClear(this, sizeof(*this));
    int part_count = capacity;
    if (part_count == 0)
        part_count = size / 2 + 1;
    parts = (unsigned int *)RS_memAlloc(part_count * sizeof(unsigned int), 0);
    this->capacity = part_count;
    this->start_bits = start_bits;
    start_mask = (1 << start_bits) - 1;
    RS_reset(size);
}

// Removes the list.
BlockAllocator::~BlockAllocator()
{
    RS_memFree(parts);
}

// Makes everything free again, in one part.
void BlockAllocator::RS_reset(unsigned int size)
{
    this->size = free_size = size;
    parts[0] = (size - 1) << start_bits;
    count = 1;
}

// Returns whether there is a free part that is long enough.
int BlockAllocator::RS_hasRoom(unsigned int length)
{
    for (unsigned int i = 0; i < count; i++) {
        if (RS_getLength(i) >= length)
            return 1;
    }
    return 0;
}
