// malloc_usable_size of Doug Lea's allocator, version 2.7 (public domain): how many bytes a piece of memory really has. 0 if it is not in use.

#include "dlmalloc.h"

#define inuse(p) ((((mchunkptr)(((char *)(p)) + ((p)->size & ~PREV_INUSE)))->size) & PREV_INUSE)

extern "C" {

unsigned int dlmalloc_usable_size(void *memory)
{
    mchunkptr p;

    if (memory != 0) {
        p = mem2chunk(memory);
        if (chunk_is_mmapped(p))
            return chunksize(p) - 2 * SIZE_SZ;
        else if (inuse(p))
            return chunksize(p) - SIZE_SZ;
    }
    return 0;
}

}
