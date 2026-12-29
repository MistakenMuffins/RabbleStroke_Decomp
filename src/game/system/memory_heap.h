#ifndef MEMORY_HEAP_H
#define MEMORY_HEAP_H

// The memory of the game.
//
// There are two heaps: one in the memory that is always there, and one in virtual memory, whose pages are moved out to the sound chip's memory when room is
// needed. Each is a heap of Doug Lea's allocator (dlmalloc.h) in a fixed region. Cutscenes make up to two more for themselves.

#include "system/disc_file.h"
#include "dlmalloc.h"
#include "objects/object_table.h"
#include "system/thread.h"

struct Heap {
    malloc_state state;
    char *start;
    unsigned int used; // how many bytes dlmalloc has taken so far
    unsigned int size;
    int is_aligned; // whether everything from it begins at a multiple of 32

    Heap() {}
};

// A region that memory comes from.
struct MemoryRegion {
    char *start;
    char *end;
    int unk_8; // 0
    Heap *heap; // 0: there is none
};

enum { OWN_HEAP_COUNT = 2 }; // how many heaps RS_heapCreate can make
enum { MEMORY_PHYSICAL = 0, MEMORY_VIRTUAL = 1, MEMORY_REGION_COUNT = 2 };

// The flags of RS_memAlloc. Without MEMORY_FLAG_PHYSICAL it tries the virtual memory first, then the other.
enum {
    MEMORY_FLAG_UNUSED_1 = 1, // these two are given by many callers, but nothing reads them
    MEMORY_FLAG_UNUSED_4 = 4,
    MEMORY_FLAG_PHYSICAL = 2, // not from virtual memory
    MEMORY_FLAG_FLUSH = 8, // takes it out of the cache
    MEMORY_FLAG_CLEAR = 0x100, // fills it with zeros
    MEMORY_FLAG_QUIET = 0x800, // no message if there is not enough
    MEMORY_FLAG_PRIORITY = 0x1000 // in virtual memory: its pages stay in main memory for longer than others (RS_vmSetPriority with 128)
};

// Memory that is freed some frames later, when the graphics chip is done with it.
struct DelayedFree {
    int unk_0;
    void *memory;
    int unk_8;
    unsigned short unk_c;
    unsigned short frames; // how many are left until then
    DelayedFree *next;
};

enum { DELAYED_FREE_COUNT = 64 };

struct MemorySystem {
    char *arena_start;
    char *arena_end;
    MemoryRegion regions[MEMORY_REGION_COUNT];
    OSMessageQueue queue; // with a single message, which whoever uses the heaps takes out
    void *messages[1];
    DelayedFree *delayed; // what waits to be freed
    DelayedFree *unused; // those of delayed_frees that aren't in use
    DelayedFree delayed_frees[DELAYED_FREE_COUNT];
    int is_ready;
    void *linked_data; // a copy of what the program has at program_linked_data
    void *restart_memory; // these two: see RS_restartMemorySet
    unsigned int restart_memory_size;
};

extern "C" {

extern MemorySystem memory_system;
extern Heap all_heaps[MEMORY_REGION_COUNT + OWN_HEAP_COUNT]; // the two of the game, then those that RS_heapCreate makes
extern unsigned char used_own_heaps[OWN_HEAP_COUNT]; // which of the latter are in use
extern Heap *current_heap; // the same as current_malloc_state, for RS_heapSbrk

int RS_memInit(); // sets up the memory; returns whether that worked
void *RS_restartMemoryGet(unsigned int *size); // these two get and set MemorySystem::restart_memory and restart_memory_size
void RS_restartMemorySet(void *memory, unsigned int size);
void RS_restartMemorySave(); // copies that memory to where it is found again after a restart
void *RS_memMove(void *destination, const void *source, unsigned int size); // memmove

// Heaps
void RS_heapsInit(Heap **physical, char *start, unsigned int size, Heap **virtual_heap, char *virtual_start, unsigned int virtual_size); // makes the two heaps
unsigned int RS_heapGetFreeSize(Heap *heap); // how much is free
unsigned int RS_heapGetBlockSize(Heap *heap, void *memory); // the size of a block

// Of the virtual memory
void RS_vmSetPriority(void *memory, unsigned int size, int priority); // how long its pages stay in main memory: 0 like any other page, 255 for as long as possible
void RS_vmDiscard(void *memory, unsigned int size); // its whole pages are not needed any more
void RS_vmGetHeapRange(unsigned int *start, unsigned int *end); // the part of it that is left for a heap
// Sets it up. unk_r3 is not used; the next two: the part of the sound chip's memory for its pages; main_memory_size: how much main memory they get.
void RS_vmInit(const char *unk_r3, unsigned int aram_start, unsigned int aram_size, unsigned int main_memory_size);

extern unsigned char program_linked_data_end[]; // the end of program_linked_data (data_manager.h)

}

// Only one thread at a time may use the heaps.
inline void RS_lockMemory() { OSReceiveMessage(&memory_system.queue, 0, OS_MESSAGE_BLOCK); }
inline void RS_unlockMemory() { OSSendMessage(&memory_system.queue, 0, OS_MESSAGE_NOBLOCK); }

// An empty heap: dlmalloc sets up the rest when it is used for the first time.
inline void RS_heapInit(Heap *heap, char *start, unsigned int size, int is_aligned)
{
    heap->start = start;
    heap->size = size;
    heap->used = 0;
    heap->is_aligned = is_aligned;
    RS_memClear(&heap->state, sizeof(malloc_state));
}

// Which heap dlmalloc works with from now on.
inline void RS_useHeap(Heap *heap)
{
    current_malloc_state = &heap->state;
    current_heap = heap;
}

// The next multiple of size, which is a power of two.
#define ALIGN_UP(value, size) (((value) + (size) - 1) & ~((size) - 1))

// Whether a heap is in virtual memory, whose addresses start with 7.
inline int RS_isVirtual(const Heap *heap) { return ((unsigned int)heap->start & 0xf0000000) == 0x70000000; }

inline int RS_isInRegion(const MemoryRegion *region, const void *memory)
{
    return region->start <= (const char *)memory && (const char *)memory < region->end;
}

// The region that a block is from. What is not in the first one counts as virtual memory.
inline MemoryRegion *RS_findRegion(const void *memory)
{
    MemoryRegion *region = &memory_system.regions[MEMORY_PHYSICAL];

    if (RS_isInRegion(region, memory))
        return region;
    return region + 1;
}

// Counts one frame down for all that waits to be freed, and frees what is due.
inline void RS_freeDelayed()
{
    DelayedFree *entry = memory_system.delayed;
    DelayedFree *previous = 0;
    DelayedFree *next;

    while (entry) {
        next = entry->next;
        if (--entry->frames == 0) {
            if (entry == memory_system.delayed)
                memory_system.delayed = next;
            else
                previous->next = next;
            entry->next = memory_system.unused;
            memory_system.unused = entry;
            RS_memFree(entry->memory);
            entry = next;
        } else {
            previous = entry;
            entry = next;
        }
    }
}

#endif
