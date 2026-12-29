#include "animation/animation.h"
#include "objects/object_table.h"
#include "system/memory_heap.h"

// Makes a block for the animations of one kind of character, whose name must be new, and returns its number, or -1. The entries of the
// block are right behind it.
int RS_animDataMgrCreateGroup(AnimClipBlocks *blocks, const char *class_name, int count)
{
    u32 hash = RS_textChecksum(class_name);
    int i;

    for (i = 0; i < MAX_CLIP_BLOCKS; i++)
        if (blocks->blocks[i] && blocks->blocks[i]->name_hash == hash)
            return -1;
    for (i = 0; i < MAX_CLIP_BLOCKS; i++)
        if (!blocks->blocks[i])
            break;
    blocks->blocks[i] = (AnimClipBlock *)RS_memAlloc(sizeof(AnimClipBlock) + count * sizeof(AnimClipEntry), MEMORY_FLAG_CLEAR);
    blocks->blocks[i]->entries = ((AnimClipBlockMemory *)blocks->blocks[i])->entries;
    blocks->blocks[i]->name_hash = hash;
    blocks->blocks[i]->max_count = count;
    blocks->blocks[i]->used_count = 0;
    return i;
}

// Makes the table for the blocks of animations.
AnimClipBlocks *RS_animDataMgrCreate()
{
    return new AnimClipBlocks;
}

// Frees the table of the blocks of animations. The blocks have to be gone already.
void RS_animDataMgrDelete(AnimClipBlocks *blocks)
{
    blocks->RS_isEmpty();
    RS_memFree(blocks);
}

// Frees a block of animations if there is none left in it. Returns whether it has done so.
int RS_animDataMgrFreeGroup(AnimClipBlocks *blocks, int block)
{
    if (blocks->blocks[block]->used_count == 0) {
        RS_memFree(blocks->blocks[block]);
        blocks->blocks[block] = 0;
        return 1;
    }
    return 0;
}

// Empties a block of animations. Returns how many there were. The entries themselves stay as they are: the caller frees the block next.
int RS_animDataMgrEmptyGroup(AnimClipBlocks *blocks, int block)
{
    int count = 0;

    for (int i = 0; i < blocks->blocks[block]->max_count; i++) {
        if (blocks->blocks[block]->entries[i].size) {
            blocks->blocks[block]->used_count--;
            count++;
        }
    }
    return count;
}

// Adds an animation to a block and returns its id. Size 0: all of the memory that the file is in. If the block is full, the id gets
// the entry -1.
int RS_animDataMgrAddClip(AnimClipBlocks *blocks, int block, const void *file, int size)
{
    if (size == 0)
        size = RS_memGetSize((void *)file);

    int entry = blocks->RS_takeEntry(block);
    AnimClipEntry *new_entry = &blocks->blocks[block]->entries[entry];
    new_entry->size = size;
    new_entry->file = file;
    return block << 16 | entry;
}

// Returns the file of an animation.
const void *RS_animDataMgrGetFile(AnimClipBlocks *blocks, u32 clip_id)
{
    int block;
    int entry;

    RS_animDataMgrSplitClipId(blocks, clip_id, &block, &entry);
    return blocks->blocks[block]->RS_getEntry(entry)->file;
}

// Takes the id of an animation apart: which block it is in, and which entry of it.
void RS_animDataMgrSplitClipId(AnimClipBlocks *, u32 clip_id, int *block, int *entry)
{
    *block = clip_id >> 16;
    *entry = clip_id & 0xffff;
}
