#ifndef DLMALLOC_H
#define DLMALLOC_H

// The memory allocator of Doug Lea, version 2.7: the game's heaps are built on it (memory_heap.h). He put it into the public domain.
//
// The state is not a variable but a pointer (current_malloc_state), so that there can be several heaps. The first two bits of max_fast are flags. There are 95 bins,
// from 256 bytes on for sizes that are sorted.

#include "common.h"

// Memory is cut into chunks. Each starts with its size, in the lowest bits of which are flags; what is behind it is only used while the chunk is free.
struct malloc_chunk {
    unsigned int prev_size; // of the chunk before it, if that one is free
    unsigned int size;
    malloc_chunk *fd; // the lists of the free chunks
    malloc_chunk *bk;
};

typedef malloc_chunk *mchunkptr;

enum { NBINS = 96, NSMALLBINS = 32, SMALLBIN_WIDTH = 8, MIN_LARGE_SIZE = 256, NFASTBINS = 10, BINMAPSHIFT = 5, BINMAPSIZE = 3 };
enum { FASTBIN_CONSOLIDATION_THRESHOLD = 128 * 1024, FIRST_SORTED_BIN_SIZE = MIN_LARGE_SIZE };

struct malloc_state {
    unsigned int max_fast; // the largest size for the fast bins; the lowest two bits are ANYCHUNKS_BIT and FASTCHUNKS_BIT
    mchunkptr fastbins[NFASTBINS];
    mchunkptr top; // the chunk at the end of the heap
    mchunkptr last_remainder;
    mchunkptr bins[NBINS * 2];
    unsigned int binmap[4];
    unsigned int trim_threshold;
    unsigned int top_pad;
    unsigned int mmap_threshold;
    int n_mmaps;
    int n_mmaps_max;
    int max_n_mmaps;
    unsigned int pagesize;
    unsigned int morecore_properties;
    unsigned int mmapped_mem;
    unsigned int sbrked_mem;
    unsigned int max_sbrked_mem;
    unsigned int max_mmapped_mem;
    unsigned int max_total_mem;
};

typedef malloc_state *mstate;

struct mallinfo {
    int arena; // not mapped, from the system
    int ordblks; // how many free chunks
    int smblks; // how many of them in fast bins
    int hblks;
    int hblkhd;
    int usmblks;
    int fsmblks; // bytes in fast bins
    int uordblks; // bytes in use
    int fordblks; // free bytes
    int keepcost; // what is at the end
};

enum { ENOMEM = 12 };

#define SIZE_SZ (sizeof(unsigned int))
#define MALLOC_ALIGNMENT (2 * SIZE_SZ)
#define MALLOC_ALIGN_MASK (MALLOC_ALIGNMENT - 1)
#define MINSIZE sizeof(malloc_chunk)

#define chunk2mem(p) ((void *)((char *)(p) + 2 * SIZE_SZ))
#define mem2chunk(mem) ((mchunkptr)((char *)(mem) - 2 * SIZE_SZ))
#define aligned_OK(m) (((unsigned int)(m) & MALLOC_ALIGN_MASK) == 0)

#define REQUEST_OUT_OF_RANGE(req) ((unsigned int)(req) >= (unsigned int)(-2 * MINSIZE))
#define request2size(req) (((req) + SIZE_SZ + MALLOC_ALIGN_MASK < MINSIZE) ? MINSIZE : ((req) + SIZE_SZ + MALLOC_ALIGN_MASK) & ~MALLOC_ALIGN_MASK)
#define MALLOC_FAILURE_ACTION *fn_800196CC() = ENOMEM

#define PREV_INUSE 1
#define IS_MMAPPED 2
#define SIZE_BITS (PREV_INUSE | IS_MMAPPED)

#define prev_inuse(p) ((p)->size & PREV_INUSE)
#define chunk_is_mmapped(p) ((p)->size & IS_MMAPPED)
#define chunksize(p) ((p)->size & ~SIZE_BITS)
#define chunk_at_offset(p, s) ((mchunkptr)((char *)(p) + (s)))
#define set_head_size(p, s) ((p)->size = (((p)->size & PREV_INUSE) | (s)))
#define set_head(p, s) ((p)->size = (s))
#define set_foot(p, s) (chunk_at_offset(p, s)->prev_size = (s))
#define inuse_bit_at_offset(p, s) (chunk_at_offset(p, s)->size & PREV_INUSE)
#define set_inuse_bit_at_offset(p, s) (chunk_at_offset(p, s)->size |= PREV_INUSE)

// A bin is the head of a list, two pointers. This gives it as a chunk whose fd and bk they are.
#define bin_at(m, i) ((mchunkptr)((char *)&((m)->bins[(i) << 1]) - (SIZE_SZ << 1)))
#define next_bin(b) ((mchunkptr)((char *)(b) + (sizeof(mchunkptr) << 1)))
#define first(b) ((b)->fd)
#define last(b) ((b)->bk)
#define unlink(P, BK, FD) { \
    FD = P->fd; \
    BK = P->bk; \
    FD->bk = BK; \
    BK->fd = FD; \
}
#define in_smallbin_range(sz) ((unsigned int)(sz) < (unsigned int)MIN_LARGE_SIZE)
#define smallbin_index(sz) (((unsigned int)(sz)) >> 3)
#define bin_index(sz) (in_smallbin_range(sz) ? smallbin_index(sz) : largebin_index(sz))
#define unsorted_chunks(M) (bin_at(M, 1))
#define initial_top(M) (unsorted_chunks(M))

#define idx2block(i) ((i) >> BINMAPSHIFT)
#define idx2bit(i) ((1U << ((i) & ((1U << BINMAPSHIFT) - 1))))
#define mark_bin(m, i) ((m)->binmap[idx2block(i)] |= idx2bit(i))

#define fastbin_index(sz) ((((unsigned int)(sz)) >> 3) - 2)
#define ANYCHUNKS_BIT 1U
#define FASTCHUNKS_BIT 2U
#define have_anychunks(M) (((M)->max_fast & ANYCHUNKS_BIT))
#define set_anychunks(M) ((M)->max_fast |= ANYCHUNKS_BIT)
#define have_fastchunks(M) (((M)->max_fast & FASTCHUNKS_BIT))
#define set_fastchunks(M) ((M)->max_fast |= (FASTCHUNKS_BIT | ANYCHUNKS_BIT))
#define clear_fastchunks(M) ((M)->max_fast &= ~(FASTCHUNKS_BIT))
#define set_max_fast(M, s) (M)->max_fast = (((s) == 0) ? SMALLBIN_WIDTH : request2size(s)) | ((M)->max_fast & (FASTCHUNKS_BIT | ANYCHUNKS_BIT))

#define MORECORE_CONTIGUOUS_BIT 1U
#define contiguous(M) (((M)->morecore_properties & MORECORE_CONTIGUOUS_BIT))
#define set_contiguous(M) ((M)->morecore_properties |= MORECORE_CONTIGUOUS_BIT)
#define set_noncontiguous(M) ((M)->morecore_properties &= ~MORECORE_CONTIGUOUS_BIT)

#define DEFAULT_MXFAST 64
#define DEFAULT_TOP_PAD 0
#define DEFAULT_MMAP_THRESHOLD (256 * 1024)
#define DEFAULT_TRIM_THRESHOLD (256 * 1024)
#define DEFAULT_MMAP_MAX 0
#define malloc_getpagesize 4096

#define MORECORE RS_heapSbrk
#define MORECORE_FAILURE (-1)

#ifndef __MWERKS__
extern "C" {
#endif

extern mstate current_malloc_state; // the heap that is used now

void *dlmalloc(unsigned int bytes);
void dlfree(void *memory);
void *dlmemalign(unsigned int alignment, unsigned int bytes);
unsigned int dlmalloc_usable_size(void *memory);
void malloc_consolidate(mstate av);
void *sYSMALLOc(unsigned int nb, mstate av);
char *RS_heapSbrk(int increment); // gives a heap more of its memory or takes some back, and returns where the free part began; -1 if there is not enough

#ifndef __MWERKS__
}
#endif

mallinfo dlmallinfo() NAMED(dlmallinfo);

// The bin for a chunk of at least MIN_LARGE_SIZE bytes.
inline int largebin_index(unsigned int sz)
{
    unsigned int x = sz >> SMALLBIN_WIDTH;
    unsigned int m; // the position of its highest bit

    if (x >= 0x10000)
        return NBINS - 1;

    // from "Hacker's Delight" by Henry S. Warren, chapter 5
    unsigned int n = ((x - 0x100) >> 16) & 8;
    x <<= n;
    m = ((x - 0x1000) >> 16) & 4;
    n += m;
    x <<= m;
    m = ((x - 0x4000) >> 16) & 2;
    n += m;
    x = (x << m) >> 14;
    m = 13 - n + (x & ~(x >> 1));

    return NSMALLBINS + (m << 2) + ((sz >> (m + 6)) & 3);
}

#endif
