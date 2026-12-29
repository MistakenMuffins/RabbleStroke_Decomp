#include "cutscene/cutscene.h"
#include "data/data_manager.h"
#include "console.h"
#include "landscape/landscape.h"
#include "main/main_loop.h"
#include "main/program_settings.h"
#include "models/model.h"
#include "objects/object_table.h"
#include "system/memory_heap.h"
#include "system/program_start.h"
#include "system/resource.h"

// How much main memory the console has, and where it ends on the console and on the developers' machines
enum { NORMAL_MEMORY_SIZE = 0x1800000, NORMAL_MEMORY_END = 0x81800000, DEVELOPER_MEMORY_END = 0x83000000 };

#define SAVE_REGION ((char *)OSPhysicalToCached(0x01100000))

// Fills in a region.
static inline void RS_setRegion(MemoryRegion *region, char *start, char *end, Heap *heap)
{
    region->start = start;
    region->end = end;
    region->unk_8 = 0;
    region->heap = heap;
}

extern "C" {

// Sets up the game's memory, once: the virtual memory first, then the two heaps. Returns 0 if the program's settings for it cannot be read, else 1.
//
// The heap that is not virtual gets everything that is left behind the program. The linker has put something into its middle, at program_linked_data: that moves to
// the end, and later into a block of its own (MemorySystem::linked_data).
//
// Main memory starts at 0x80000000 for the processor. The console has 24 MB of it, which end at 0x81800000; the developers' machines had up to 48 MB, which end
// at 0x83000000. Where there is more than 24 MB, the heap still ends where it would on a normal console: what is reserved between the end of the arena and the
// end of the 48 MB is left free before the end of the 24 MB instead. RS_vmInit runs before that and still uses all of the memory.
int RS_memInit()
{
    if (!memory_system.is_ready) {
        MemorySettings settings;

        if (RS_programGetSetting(SETTING_MEMORY, &settings, sizeof(settings)) == sizeof(settings)) {

            OSInitMessageQueue(&memory_system.queue, memory_system.messages, 1);
            RS_unlockMemory();
            RS_vmInit(settings.unk_8, settings.virtual_start, settings.virtual_size, settings.main_memory_size);

            if (fn_80023A7C() > NORMAL_MEMORY_SIZE) {
                int used = DEVELOPER_MEMORY_END - (unsigned int)fn_800215FC();
                if (used < 0)
                    used = 0;
                fn_8002160C((void *)(NORMAL_MEMORY_END - used));
            }

            memory_system.arena_start = (char *)fn_80021604();
            memory_system.arena_end = (char *)fn_800215FC();

            char *linked_data;
            unsigned int linked_size;
            if (program_linked_data != program_linked_data_end) {
                linked_size = program_linked_data_end - program_linked_data;
                linked_data = memory_system.arena_end - linked_size;
                RS_memCopy(linked_data, program_linked_data, linked_size);
                RS_memClear((void *)program_linked_data, linked_size);
            } else {
                linked_data = 0;
                linked_size = 0;
            }

            unsigned int virtual_start;
            unsigned int virtual_end;
            RS_vmGetHeapRange(&virtual_start, &virtual_end);
            fn_80021614(memory_system.arena_start);
            memory_system.arena_start = (char *)ALIGN_UP((unsigned int)memory_system.arena_start, 32);
            memory_system.arena_end = (char *)((unsigned int)memory_system.arena_end & ~31);
            fn_80021614(memory_system.arena_end);

            Heap *physical;
            Heap *virtual_heap;
            RS_heapsInit(&physical, memory_system.arena_start, memory_system.arena_end - memory_system.arena_start, &virtual_heap, (char *)virtual_start, virtual_end - virtual_start);

            RS_setRegion(&memory_system.regions[MEMORY_PHYSICAL], memory_system.arena_start, memory_system.arena_end, physical);
            if (virtual_heap)
                RS_setRegion(&memory_system.regions[MEMORY_VIRTUAL], (char *)virtual_start, (char *)virtual_end, virtual_heap);
            else
                memory_system.regions[MEMORY_VIRTUAL].heap = 0;

            memory_system.is_ready = true;
            memory_system.delayed = 0;
            memory_system.unused = memory_system.delayed_frees;
            unsigned int i;
            for (i = 0; i < DELAYED_FREE_COUNT - 1; i++)
                memory_system.delayed_frees[i].next = &memory_system.delayed_frees[i + 1];
            memory_system.delayed_frees[i].next = 0;

            if (linked_size) {
                void *copy = RS_memAlloc(linked_size, 6);
                memory_system.linked_data = copy;
                RS_memCopy(copy, linked_data, linked_size);
                RS_memClear(linked_data, linked_size);
            } else {
                memory_system.linked_data = 0;
            }
        } else {
            goto failed;
        }
    }
    return 1;
failed:
    return 0;
}

}

// Takes memory from a region, and does with it what the flags say. Returns 0 if the region hasn't enough, for virtual memory also if main memory and ARAM
// together have no room for it.
static inline void *RS_allocateFrom(MemoryRegion *region, unsigned int size, int flags)
{
    if (region == &memory_system.regions[MEMORY_VIRTUAL] && RS_vmGetFreeSize() < size)
        return 0;

    void *memory = RS_heapAlloc(region->heap, size);
    if (!memory) {
        if (region == &memory_system.regions[MEMORY_VIRTUAL])
            return 0;
        if (!(flags & MEMORY_FLAG_QUIET)) {
            unsigned int free = RS_heapGetFreeSize(memory_system.regions[MEMORY_PHYSICAL].heap);
            const char *kind = flags & MEMORY_FLAG_PHYSICAL ? "PHY" : "VM";
            RS_debugPrint("\x1b[31mOUT OF MEMORY: \x1b[30mtrying to allocate %d (%s), free %d (PHY) %d (VM)!\n", size, kind, free, RS_vmGetFreeSize());
        }
        return 0;
    }

    if (flags & MEMORY_FLAG_PRIORITY && region == &memory_system.regions[MEMORY_VIRTUAL])
        RS_vmSetPriority(memory, size, 128);
    if (flags & MEMORY_FLAG_FLUSH) {
        if (flags & MEMORY_FLAG_CLEAR)
            RS_memClear(memory, size);
        DCFlushRange(memory, size);
    } else if (flags & MEMORY_FLAG_CLEAR) {
        RS_memClear(memory, size);
    }
    return memory;
}

extern "C" {

// Allocates memory; returns 0 if there is not enough. flags: MEMORY_FLAG_...
//
// Virtual memory is tried first, unless the flags forbid it. A message for the developers says when there is not enough.
void *RS_memAlloc(unsigned int size, int flags)
{
    void *memory;

    if (!size)
        return 0;

    RS_lockMemory();
    if (!(flags & MEMORY_FLAG_PHYSICAL) && memory_system.regions[MEMORY_VIRTUAL].heap) {
        memory = RS_allocateFrom(&memory_system.regions[MEMORY_VIRTUAL], size, flags);
        if (!memory)
            memory = RS_allocateFrom(&memory_system.regions[MEMORY_PHYSICAL], size, flags);
    } else {
        memory = RS_allocateFrom(&memory_system.regions[MEMORY_PHYSICAL], size, flags);
    }
    RS_unlockMemory();
    return memory;
}

// Takes blocks that stand together from a pool. Returns 0 if there is none.
//
// Only the first free run is ever used as it should be, see the bug below; that is enough for one block at a time. The rest of the run becomes a free run of its own.
void *RS_blockPoolTake(BlockPool *pool, unsigned short count)
{
    void *result = 0;

    if (count && count <= pool->free_count) {
        BlockRun *runs = pool->runs;
        int block = pool->first_free;
        BlockRun *run = &runs[block];

        // BUG: block stays at the first free run while run goes on, and the end of the list is never seen. If the first run is too short, the caller gets its
        // blocks though they are not enough, and the run that was found is changed instead of it.
        while (block != BLOCK_NONE && run->count < count)
            run = &runs[run->next];

        if (block != BLOCK_NONE) {
            int rest = block + count;
            BlockRun *other; // what is left of the run, or the next one

            if (block == pool->first_free) {
                if (run->count > count) {
                    // BUG: the prev of the run after this one still says block, not rest
                    pool->first_free = rest;
                    other = &runs[pool->first_free];
                    other->prev = BLOCK_NONE;
                    other->next = run->next;
                    other->count = run->count - count;
                } else {
                    pool->first_free = run->next;
                    if (pool->first_free != BLOCK_NONE) {
                        other = &runs[pool->first_free];
                        other->prev = BLOCK_NONE;
                    }
                }
            } else {
                // UNUSED: never runs, because block is always the first free one
                BlockRun *previous = &runs[run->prev];
                other = &runs[rest];

                if (run->count > count) {
                    previous->next = rest;
                    other->prev = run->prev;
                    other->count = run->count - count;
                } else if (run->next == BLOCK_NONE) {
                    previous->next = BLOCK_NONE;
                } else {
                    previous->next = run->next;
                    other->prev = run->prev;
                }
            }

            char *memory = (char *)pool->runs; // the runs, and behind them the blocks
            result = memory + pool->blocks_offset + block * pool->block_size;
            pool->free_count -= count;
            run->count = count;
        }
    }
    return result;
}

// Gives blocks back to a pool: all that were taken with the first of them. The free runs stand in the order of their numbers, and those that touch become one.
void RS_blockPoolGiveBack(BlockPool *pool, void *memory)
{
    if (!memory)
        return;

    BlockRun *runs = pool->runs;
    char *blocks = (char *)runs;
    blocks += pool->blocks_offset; // different for each pool: behind the runs
    int block = ((char *)memory - blocks) / pool->block_size;
    BlockRun *run = &runs[block];
    int first = pool->first_free;
    BlockRun *after;
    BlockRun *before = 0;

    if (first == BLOCK_NONE) {
        pool->first_free = block;
        run->next = BLOCK_NONE;
        run->prev = BLOCK_NONE;
        pool->free_count += run->count;
    } else if (block < first) {
        after = &runs[first];
        if (block + run->count == first) {
            pool->first_free = block;
            pool->free_count += run->count;
            run->count += after->count;
            run->prev = BLOCK_NONE;
            run->next = after->next;
            if (run->next != BLOCK_NONE) {
                before = &runs[run->next];
                before->prev = pool->first_free;
            }
        } else {
            run->next = pool->first_free;
            pool->free_count += run->count;
            pool->first_free = block;
            after->prev = block;
            run->prev = BLOCK_NONE;
        }
    } else {
        int next = first;
        int previous = -1;
        after = &runs[next];
        if (block > next) {
            do {
                previous = next;
                next = after->next;
                before = after;
                after = &runs[next];
            } while (next != BLOCK_NONE && block > next);
        }
        pool->free_count += run->count;

        if (next == BLOCK_NONE) {
            if (previous + before->count == block) {
                before->count += run->count;
            } else {
                run->prev = previous;
                run->next = BLOCK_NONE;
                before->next = block;
            }
        } else {
            if (block + run->count == next) {
                run->count += after->count;
                run->next = after->next;
                // BUG: the run before that one is block's now. previous is only right if those two become one below. It does no harm: only the part of
                // RS_blockPoolTake that never runs uses prev.
                if (run->next != BLOCK_NONE)
                    runs[run->next].prev = previous;
            } else {
                run->next = next;
                after->prev = block;
            }
            if (previous + before->count == block) {
                before->count += run->count;
                before->next = run->next;
                if (before->next != BLOCK_NONE)
                    runs[run->next].prev = previous;
            } else {
                before->next = block;
                run->prev = previous;
            }
        }
    }
}

}

// operator new: memory for an object.
void *operator new(unsigned int size)
{
    return RS_memAlloc(size, 0);
}

// operator new[]: memory for an array of objects.
void *operator new[](unsigned int size)
{
    return RS_memAlloc(size, 0);
}

// operator delete: frees the memory of an object. 0 is allowed.
void operator delete(void *memory)
{
    if (memory)
        RS_memFree(memory);
}

// operator delete[]: frees the memory of an array of objects. 0 is allowed.
void operator delete[](void *memory)
{
    if (memory)
        RS_memFree(memory);
}

extern "C" {

// Frees what has waited long enough. Once for each frame.
void RS_memFreeDue()
{
    RS_freeDelayed();
}

// Frees all that still waits for it.
void RS_memFreeAllDelayed()
{
    while (memory_system.delayed)
        RS_freeDelayed();
}

// Frees memory that RS_memAlloc returned. 0 is allowed.
//
// The pages of virtual memory that nothing uses any more are made free too.
void RS_memFree(void *memory)
{
    if (memory) {
        RS_lockMemory();
        MemoryRegion *region = RS_findRegion(memory);
        Heap *heap = region->heap;

        if (region == &memory_system.regions[MEMORY_VIRTUAL]) {
            unsigned int size = RS_heapGetBlockSize(heap, memory);
            RS_vmSetPriority(memory, size, 0);
            RS_vmDiscard(memory, size);
        }
        RS_heapGiveBack(heap, memory);
        RS_unlockMemory();
    }
}

// Frees memory after so many frames, when the graphics chip does not need it any more.
void RS_memFreeLater(void *memory, int frames)
{
    if (memory) {
        RS_lockMemory();
        // BUG: not checked for 0, which it is when DELAYED_FREE_COUNT are waiting already.
        DelayedFree *entry = memory_system.unused;
        memory_system.unused = entry->next;
        entry->memory = memory;
        entry->frames = frames;
        entry->next = memory_system.delayed;
        memory_system.delayed = entry;
        RS_unlockMemory();
    }
}

// Returns the size of a block that RS_memAlloc returned.
unsigned int RS_memGetSize(void *block)
{
    RS_lockMemory();
    unsigned int size = RS_heapGetBlockSize(RS_findRegion(block)->heap, block);
    RS_unlockMemory();
    return size;
}

// Returns how much is free of the memory that is not virtual, in bytes.
unsigned int RS_memGetFreePhysical()
{
    RS_lockMemory();
    unsigned int size = RS_heapGetFreeSize(memory_system.regions[MEMORY_PHYSICAL].heap);
    RS_unlockMemory();
    return size;
}

// memcpy: copies whole words if both places and the size allow it, else bytes.
void *RS_memCopy(void *destination, const void *source, unsigned int size)
{
    if ((unsigned int)destination & 3 || (unsigned int)source & 3 || size & 3) {
        unsigned char *to = (unsigned char *)destination;
        const unsigned char *from = (const unsigned char *)source;

        while (size--)
            *to++ = *from++;
    } else {
        unsigned int *to = (unsigned int *)destination;
        const unsigned int *from = (const unsigned int *)source;

        size /= 4;
        while (size--)
            *to++ = *from++;
    }
    // BUG: nothing is returned. Nobody uses the result.
}

// memmove: copies bytes from places that may overlap, so in the direction that reads each before it is overwritten.
void *RS_memMove(void *destination, const void *source, unsigned int size)
{
    const unsigned char *from = (const unsigned char *)source;

    if (source > destination) {
        unsigned char *to = (unsigned char *)destination;

        while (size--)
            *to++ = *from++;
    } else {
        unsigned char *to = (unsigned char *)destination;

        from += size;
        to += size;
        while (size--)
            *--to = *--from;
    }
    return destination;
}

// memset, a byte at a time.
void *RS_memSet(void *memory, int value, unsigned int size)
{
    unsigned char *bytes = (unsigned char *)memory;

    while (size--)
        *bytes++ = value;
    return memory;
}

// Fills memory with a word. size is in bytes; what is left beyond whole words stays as it is.
void *RS_memSetWords(void *memory, int value, unsigned int size)
{
    int *words = (int *)memory;

    for (unsigned int count = size / 4; count > 0; count--)
        *words++ = value;
    return memory;
}

// memcmp: compares bytes. Returns 0 if they are the same, else -1 or 1: whether the first byte that differs is smaller or larger in a.
int RS_memCompare(const void *a, const void *b, unsigned int size)
{
    const unsigned char *bytes_a = (const unsigned char *)a;
    const unsigned char *bytes_b = (const unsigned char *)b;

    while (size--) {
        if (*bytes_a < *bytes_b)
            return -1;
        if (*bytes_a > *bytes_b)
            return 1;
        bytes_a++;
        bytes_b++;
    }
    return 0;
}

// Does nothing and returns 0.
int fn_80004F1C()
{
    return 0;
}

// Returns the copy of what the program has at program_linked_data: the heap needed that place.
void *RS_memGetLinkedData()
{
    return memory_system.linked_data;
}

// Returns what RS_restartMemorySet has set.
void *RS_restartMemoryGet(unsigned int *size)
{
    *size = memory_system.restart_memory_size;
    return memory_system.restart_memory;
}

// Sets the memory that RS_restartMemorySave copies.
void RS_restartMemorySet(void *memory, unsigned int size)
{
    memory_system.restart_memory_size = size;
    memory_system.restart_memory = memory;
}

}

// Copies whole words if the source and the size allow it, else bytes. The destination has to be at a multiple of 4.
static inline void RS_copyWords(void *destination, const void *source, unsigned int size)
{
    if (((unsigned int)source & 3) || (size & 3)) {
        char *to = (char *)destination;
        const char *from = (const char *)source;

        while (size--)
            *to++ = *from++;
    } else {
        int *to = (int *)destination;
        const int *from = (const int *)source;

        size >>= 2;
        while (size--)
            *to++ = *from++;
    }
}

extern "C" {

// Puts what has to stay when the console is restarted to the place in main memory where the start of the next program does not overwrite it.
//
// 0x01100000 is a place in main memory, 17 MB from its start, and the processor sees it at 0x81100000 (OSPhysicalToCached). fn_80024308 tells the system to
// leave it alone.
void RS_restartMemorySave()
{
    fn_80024308(SAVE_REGION, SAVE_REGION + memory_system.restart_memory_size);
    RS_copyWords(SAVE_REGION, memory_system.restart_memory, memory_system.restart_memory_size);
    DCFlushRange(SAVE_REGION, memory_system.restart_memory_size);
}

}

// Makes a pool of blocks: one piece of memory for all of them, in which everything is one free run at first.
BlockPool::BlockPool(int count, int size, int alignment)
{
    size = (size + (alignment - 1)) & -alignment;
    int offset = (count * sizeof(BlockRun) + (alignment - 1)) & -alignment;

    runs = 0;
    this->count = count;
    blocks_offset = offset;
    block_size = size;
    BlockRun *first = (BlockRun *)RS_memAlloc(offset + size * count, 0);
    runs = first;
    free_count = this->count;
    first_free = 0;
    first->prev = BLOCK_NONE;
    first->next = BLOCK_NONE;
    first->count = count;
    first->unk_6 = 0;
}
