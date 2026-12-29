#include "cutscene/cutscene.h"
#include "data/data_manager.h"
#include "console.h"
#include "system/memory_heap.h"

extern "C" {

// Makes the game's two heaps. Their memory is given by the caller; here only what describes them is set up.
void RS_heapsInit(Heap **physical, char *start, unsigned int size, Heap **virtual_heap, char *virtual_start, unsigned int virtual_size)
{
    RS_heapInit(&all_heaps[MEMORY_PHYSICAL], start, size, true);
    RS_heapInit(&all_heaps[MEMORY_VIRTUAL], virtual_start, virtual_size, false);
    *physical = &all_heaps[MEMORY_PHYSICAL];
    *virtual_heap = &all_heaps[MEMORY_VIRTUAL];
}

// Makes a heap in memory that the caller has. *result stays as it was if there are too many already. is_aligned: every block begins at a multiple of 32.
void RS_heapCreate(Heap **result, void *memory, unsigned int size, int is_aligned)
{
    for (unsigned int i = 0; i < OWN_HEAP_COUNT; i++) {
        if (!used_own_heaps[i]) {
            RS_heapInit(&all_heaps[MEMORY_REGION_COUNT + i], (char *)memory, size, is_aligned);
            *result = &all_heaps[MEMORY_REGION_COUNT + i];
            used_own_heaps[i] = true;
            return;
        }
    }
}

// Removes a heap that RS_heapCreate made.
void RS_heapRemove(Heap *heap)
{
    for (unsigned int i = 0; i < OWN_HEAP_COUNT; i++) {
        if (&all_heaps[MEMORY_REGION_COUNT + i] == heap) {
            used_own_heaps[i] = false;
            return;
        }
    }
}

// Returns whether memory is from this heap.
int RS_heapContains(Heap *heap, void *memory)
{
    return heap->start <= (char *)memory && (char *)memory < heap->start + heap->size;
}

// Takes memory from a heap. Returns 0 if there is not enough.
//
// In virtual memory it is not enough that the heap has room: the whole pages of the block must fit into what is still free there. If they don't, the block is given back.
void *RS_heapAlloc(Heap *heap, int size)
{
    void *memory;

    RS_useHeap(heap);
    if (heap->is_aligned)
        memory = dlmemalign(32, ALIGN_UP(size, 32));
    else
        memory = dlmalloc(size);

    if (RS_isVirtual(heap)) {
        unsigned int first = ALIGN_UP((unsigned int)memory, VIRTUAL_PAGE_SIZE);
        unsigned int end = ((unsigned int)memory + size) & ~(VIRTUAL_PAGE_SIZE - 1);
        int whole_pages = end - first;

        if (whole_pages > 0 && whole_pages > (int)RS_vmGetFreeSize()) {
            RS_vmDiscard(memory, size);
            dlfree(memory);
            memory = 0;
        }
    }
    return memory;
}

// Gives memory back to the heap that it is from.
void RS_heapGiveBack(Heap *heap, void *memory)
{
    RS_useHeap(heap);
    dlfree(memory);
}

// Returns how many bytes of a heap are free: what dlmalloc has and what it has not taken yet.
unsigned int RS_heapGetFreeSize(Heap *heap)
{
    RS_useHeap(heap);
    mallinfo info = dlmallinfo();
    return info.fordblks + (heap->size - heap->used);
}

// Returns the size of a block of a heap.
unsigned int RS_heapGetBlockSize(Heap *heap, void *memory)
{
    RS_useHeap(heap);
    return dlmalloc_usable_size(memory);
}

// Gives the heap that is used now more of its memory, or takes some back if increment is below 0. Returns where the part that was still free began, or in the second
// case where the free part begins now; -1 if there is not enough. For dlmalloc, where a system's sbrk would be.
char *RS_heapSbrk(int increment)
{
    Heap *heap = current_heap;
    char *result;

    if (increment < 0) {
        heap->used += increment;
        if (((unsigned int)heap->start & 0xf0000000) != OS_BASE_CACHED) // virtual memory
            RS_vmDiscard(heap->start + heap->used, -increment);
        result = heap->start + heap->used;
    } else {
        unsigned int used = heap->used;

        if (used + increment > heap->size) {
            result = (char *)MORECORE_FAILURE;
        } else {
            heap->used = used + increment;
            result = heap->start + used;
        }
    }
    return result;
}

}
