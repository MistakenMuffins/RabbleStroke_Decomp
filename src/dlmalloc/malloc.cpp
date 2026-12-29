// Doug Lea's allocator, version 2.7 (public domain), which works on the heap that is used now. malloc_usable_size.cpp and dlmalloc.h belong to it.

#include "../libm/fdlibm.h" // fn_800196CC, where errno is
#include "dlmalloc.h"

// Makes the heap shorter, all but pad bytes and what is needed for whole pages. Returns whether it did.
static inline int sYSTRIm(unsigned int pad, mstate av)
{
    int top_size;
    int extra;
    int released;
    char *current_brk;
    char *new_brk;
    unsigned int pagesz;

    pagesz = av->pagesize;
    top_size = chunksize(av->top);
    extra = ((top_size - pad - MINSIZE + (pagesz - 1)) / pagesz - 1) * pagesz;

    if (extra > 0) {
        current_brk = (char *)MORECORE(0);
        if (current_brk == (char *)(av->top) + top_size) { // nobody else has taken memory since
            MORECORE(-extra);
            new_brk = (char *)MORECORE(0);

            if (new_brk != (char *)MORECORE_FAILURE) {
                released = current_brk - new_brk;
                if (released != 0) {
                    av->sbrked_mem -= released;
                    set_head(av->top, (top_size - released) | PREV_INUSE);
                    return 1;
                }
            }
        }
    }
    return 0;
}

static inline void malloc_init_state(mstate av)
{
    int i;
    mchunkptr bin;

    for (i = 1; i < NBINS; ++i) {
        bin = bin_at(av, i);
        bin->fd = bin->bk = bin;
    }

    av->top_pad = DEFAULT_TOP_PAD;
    av->n_mmaps_max = DEFAULT_MMAP_MAX;
    av->mmap_threshold = DEFAULT_MMAP_THRESHOLD;
    av->trim_threshold = DEFAULT_TRIM_THRESHOLD;
    set_contiguous(av);
    set_max_fast(av, DEFAULT_MXFAST);
    av->top = initial_top(av);
    av->pagesize = malloc_getpagesize;
}

extern "C" {

// A part of malloc: makes the heap larger when its end has no room for a chunk of nb bytes either, and cuts
// the chunk off there.
void *sYSMALLOc(unsigned int nb, mstate av)
{
    mchunkptr old_top;
    unsigned int old_size;
    char *old_end;
    int size; // how much more the heap gets
    char *brk; // where that is
    int correction; // what the second call asks for
    char *snd_brk; // what it returned
    unsigned int front_misalign;
    unsigned int end_misalign;
    char *aligned_brk;
    mchunkptr p;
    mchunkptr remainder;
    unsigned int remainder_size;
    unsigned int sum;
    unsigned int pagemask = av->pagesize - 1;

    // Joining the chunks in the fast bins may be enough
    if (have_fastchunks(av)) {
        malloc_consolidate(av);
        return dlmalloc(nb - MALLOC_ALIGN_MASK);
    }

    old_top = av->top;
    old_size = chunksize(old_top);
    old_end = (char *)chunk_at_offset(old_top, old_size);

    brk = snd_brk = (char *)MORECORE_FAILURE;

    size = nb + av->top_pad + MINSIZE;
    if (contiguous(av))
        size -= old_size;
    size = (size + pagemask) & ~pagemask;

    if (size > 0)
        brk = (char *)MORECORE(size);

    if (brk != (char *)MORECORE_FAILURE) {
        av->sbrked_mem += size;

        if (brk == old_end && snd_brk == (char *)MORECORE_FAILURE) {
            set_head(old_top, (size + old_size) | PREV_INUSE);
        } else {
            front_misalign = 0;
            end_misalign = 0;
            correction = 0;
            aligned_brk = brk;

            // Somebody else has changed where the heap's memory ends
            if (contiguous(av) && old_size != 0 && brk < old_end)
                set_noncontiguous(av);

            if (contiguous(av)) {
                if (old_size != 0)
                    av->sbrked_mem += brk - old_end;

                front_misalign = (unsigned int)chunk2mem(brk) & MALLOC_ALIGN_MASK;
                if (front_misalign > 0) {
                    correction = MALLOC_ALIGNMENT - front_misalign;
                    aligned_brk += correction;
                }

                correction += old_size;
                end_misalign = (unsigned int)(brk + size + correction);
                correction += ((end_misalign + pagemask) & ~pagemask) - end_misalign;

                snd_brk = (char *)MORECORE(correction);
                if (snd_brk == (char *)MORECORE_FAILURE) {
                    correction = 0;
                    snd_brk = (char *)MORECORE(0);
                } else if (snd_brk < brk) {
                    snd_brk = brk + size;
                    correction = 0;
                    set_noncontiguous(av);
                }
            } else if (snd_brk == (char *)MORECORE_FAILURE) {
                snd_brk = (char *)MORECORE(0);
                av->sbrked_mem += snd_brk - brk - size;
            }

            if (snd_brk != (char *)MORECORE_FAILURE) {
                av->top = (mchunkptr)aligned_brk;
                set_head(av->top, (snd_brk - aligned_brk + correction) | PREV_INUSE);
                av->sbrked_mem += correction;

                // Two small chunks that look used, so that nothing is joined across the gap
                if (old_size != 0) {
                    old_size = (old_size - 3 * SIZE_SZ) & ~MALLOC_ALIGN_MASK;
                    set_head(old_top, old_size | PREV_INUSE);
                    chunk_at_offset(old_top, old_size)->size = SIZE_SZ | PREV_INUSE;
                    chunk_at_offset(old_top, old_size + SIZE_SZ)->size = SIZE_SZ | PREV_INUSE;

                    if (old_size >= MINSIZE) {
                        unsigned int tt = av->trim_threshold;
                        av->trim_threshold = (unsigned int)(-1);
                        dlfree(chunk2mem(old_top));
                        av->trim_threshold = tt;
                    }
                }
            }
        }

        sum = av->sbrked_mem;
        if (sum > av->max_sbrked_mem)
            av->max_sbrked_mem = sum;
        sum += av->mmapped_mem;
        if (sum > av->max_total_mem)
            av->max_total_mem = sum;

        p = av->top;
        size = chunksize(p);
        if ((unsigned int)size >= nb + MINSIZE) {
            remainder_size = size - nb;
            remainder = chunk_at_offset(p, nb);
            av->top = remainder;
            set_head(p, nb | PREV_INUSE);
            set_head(remainder, remainder_size | PREV_INUSE);
            return chunk2mem(p);
        }
    }

    MALLOC_FAILURE_ACTION;
    return 0;
}

// malloc: takes memory from the heap that is used now.
//
// Tried in turn: a fast bin with just this size, the bin for this size, the chunks that were freed or cut off lately (which are sorted into their bins on the way),
// the best fit from the larger bins, the end of the heap, and at last more memory for the heap.
void *dlmalloc(unsigned int bytes)
{
    mstate av = current_malloc_state;
    unsigned int nb; // the size with what a chunk needs
    unsigned int idx;
    mchunkptr bin;
    mchunkptr *fb;
    mchunkptr victim;
    unsigned int size;
    int victim_index;
    mchunkptr remainder;
    unsigned int remainder_size;
    unsigned int block;
    unsigned int bit;
    unsigned int map;
    mchunkptr fwd;
    mchunkptr bck;

    if (REQUEST_OUT_OF_RANGE(bytes)) {
        MALLOC_FAILURE_ACTION;
        return 0;
    }
    nb = request2size(bytes);

    if (!have_anychunks(av)) {
        if (av->max_fast == 0) // not set up yet
            malloc_consolidate(av);
        goto use_top;
    }

    if (nb <= av->max_fast) {
        fb = &av->fastbins[fastbin_index(nb)];
        if ((victim = *fb) != 0) {
            *fb = victim->fd;
            return chunk2mem(victim);
        }
    }

    if (in_smallbin_range(nb)) {
        idx = smallbin_index(nb);
        bin = bin_at(av, idx);
        if ((victim = last(bin)) != bin) {
            bck = victim->bk;
            set_inuse_bit_at_offset(victim, nb);
            bin->bk = bck;
            bck->fd = bin;
            return chunk2mem(victim);
        }
    } else {
        idx = largebin_index(nb);
        if (have_fastchunks(av))
            malloc_consolidate(av);
    }

    while ((victim = unsorted_chunks(av)->bk) != unsorted_chunks(av)) {
        bck = victim->bk;
        size = chunksize(victim);

        // Small requests in a row are cut from the same chunk, so that they lie together
        if (in_smallbin_range(nb) && bck == unsorted_chunks(av) && victim == av->last_remainder && size > nb + MINSIZE) {
            remainder_size = size - nb;
            remainder = chunk_at_offset(victim, nb);
            unsorted_chunks(av)->bk = unsorted_chunks(av)->fd = remainder;
            av->last_remainder = remainder;
            remainder->bk = remainder->fd = unsorted_chunks(av);
            set_head(victim, nb | PREV_INUSE);
            set_head(remainder, remainder_size | PREV_INUSE);
            set_foot(remainder, remainder_size);
            return chunk2mem(victim);
        }

        unsorted_chunks(av)->bk = bck;
        bck->fd = unsorted_chunks(av);

        if (size == nb) {
            set_inuse_bit_at_offset(victim, size);
            return chunk2mem(victim);
        }

        if (in_smallbin_range(size)) {
            victim_index = smallbin_index(size);
            bck = bin_at(av, victim_index);
            fwd = bck->fd;
        } else {
            victim_index = largebin_index(size);
            bck = bin_at(av, victim_index);
            fwd = bck->fd;

            if (fwd != bck) {
                if (size < bck->bk->size) { // smaller than the smallest
                    fwd = bck;
                    bck = bck->bk;
                } else if (size >= FIRST_SORTED_BIN_SIZE) {
                    size |= PREV_INUSE; // the sizes in the bin have it too
                    while (size < fwd->size)
                        fwd = fwd->fd;
                    bck = fwd->bk;
                }
            }
        }

        mark_bin(av, victim_index);
        victim->bk = bck;
        victim->fd = fwd;
        fwd->bk = victim;
        bck->fd = victim;
    }

    if (!in_smallbin_range(nb)) {
        bin = bin_at(av, idx);

        for (victim = last(bin); victim != bin; victim = victim->bk) {
            size = chunksize(victim);

            if (size >= nb) {
                remainder_size = size - nb;
                unlink(victim, bck, fwd);

                if (remainder_size < MINSIZE) {
                    set_inuse_bit_at_offset(victim, size);
                    return chunk2mem(victim);
                } else {
                    remainder = chunk_at_offset(victim, nb);
                    unsorted_chunks(av)->bk = unsorted_chunks(av)->fd = remainder;
                    remainder->bk = remainder->fd = unsorted_chunks(av);
                    set_head(victim, nb | PREV_INUSE);
                    set_head(remainder, remainder_size | PREV_INUSE);
                    set_foot(remainder, remainder_size);
                    return chunk2mem(victim);
                }
            }
        }
    }

    // The next larger bin that has something. binmap has a bit for each bin, which may still be set though the bin is empty by now.
    ++idx;
    bin = bin_at(av, idx);
    block = idx2block(idx);
    map = av->binmap[block];
    bit = idx2bit(idx);

    for (;;) {
        if (bit > map || bit == 0) {
            do {
                if (++block >= BINMAPSIZE)
                    goto use_top;
            } while ((map = av->binmap[block]) == 0);

            bin = bin_at(av, (block << BINMAPSHIFT));
            bit = 1;
        }

        while ((bit & map) == 0) {
            bin = next_bin(bin);
            bit <<= 1;
        }

        victim = last(bin);
        if (victim == bin) {
            av->binmap[block] = map &= ~bit;
            bin = next_bin(bin);
            bit <<= 1;
        } else {
            size = chunksize(victim);
            remainder_size = size - nb;
            bck = victim->bk;
            bin->bk = bck;
            bck->fd = bin;

            if (remainder_size < MINSIZE) {
                set_inuse_bit_at_offset(victim, size);
                return chunk2mem(victim);
            } else {
                remainder = chunk_at_offset(victim, nb);
                unsorted_chunks(av)->bk = unsorted_chunks(av)->fd = remainder;
                remainder->bk = remainder->fd = unsorted_chunks(av);
                if (in_smallbin_range(nb))
                    av->last_remainder = remainder;
                set_head(victim, nb | PREV_INUSE);
                set_head(remainder, remainder_size | PREV_INUSE);
                set_foot(remainder, remainder_size);
                return chunk2mem(victim);
            }
        }
    }

use_top:
    victim = av->top;
    size = chunksize(victim);

    if (size >= nb + MINSIZE) {
        remainder_size = size - nb;
        remainder = chunk_at_offset(victim, nb);
        av->top = remainder;
        set_head(victim, nb | PREV_INUSE);
        set_head(remainder, remainder_size | PREV_INUSE);
        return chunk2mem(victim);
    }

    return sYSMALLOc(nb, av);
}

// free: gives memory back to the heap that is used now.
//
// Small chunks go into a fast bin as they are. Others are joined with free neighbours at once, and when that makes a large one, the end of the heap is made shorter.
void dlfree(void *memory)
{
    mstate av = current_malloc_state;
    mchunkptr p;
    unsigned int size;
    mchunkptr *fb;
    mchunkptr nextchunk;
    unsigned int nextsize;
    int nextinuse;
    unsigned int prevsize;
    mchunkptr bck;
    mchunkptr fwd;

    if (memory != 0) {
        p = mem2chunk(memory);
        size = chunksize(p);

        if (size <= av->max_fast) {
            set_fastchunks(av);
            fb = &av->fastbins[fastbin_index(size)];
            p->fd = *fb;
            *fb = p;
        } else if (!chunk_is_mmapped(p)) {
            set_anychunks(av);
            nextchunk = chunk_at_offset(p, size);
            nextsize = chunksize(nextchunk);

            if (!prev_inuse(p)) {
                prevsize = p->prev_size;
                size += prevsize;
                p = chunk_at_offset(p, -((int)prevsize));
                unlink(p, bck, fwd);
            }

            if (nextchunk != av->top) {
                nextinuse = inuse_bit_at_offset(nextchunk, nextsize);
                set_head(nextchunk, nextsize);

                if (!nextinuse) {
                    unlink(nextchunk, bck, fwd);
                    size += nextsize;
                }

                bck = unsorted_chunks(av);
                fwd = bck->fd;
                p->bk = bck;
                p->fd = fwd;
                bck->fd = p;
                fwd->bk = p;
                set_head(p, size | PREV_INUSE);
                set_foot(p, size);
            } else {
                size += nextsize;
                set_head(p, size | PREV_INUSE);
                av->top = p;
            }

            if (size >= FASTBIN_CONSOLIDATION_THRESHOLD) {
                if (have_fastchunks(av))
                    malloc_consolidate(av);
                if (chunksize(av->top) >= av->trim_threshold)
                    sYSTRIm(av->top_pad, av);
            }
        }
    }
}

// A part of malloc and free: empties the fast bins of a heap. Their chunks are joined with free neighbours.
// If the heap was never used, it is set up instead.
void malloc_consolidate(mstate av)
{
    mchunkptr *fb;
    mchunkptr *maxfb;
    mchunkptr p;
    mchunkptr nextp;
    mchunkptr unsorted_bin;
    mchunkptr first_unsorted;
    mchunkptr nextchunk;
    unsigned int size;
    unsigned int nextsize;
    unsigned int prevsize;
    int nextinuse;
    mchunkptr bck;
    mchunkptr fwd;

    if (av->max_fast != 0) {
        clear_fastchunks(av);
        unsorted_bin = unsorted_chunks(av);

        maxfb = &av->fastbins[fastbin_index(av->max_fast)];
        fb = &av->fastbins[0];
        do {
            if ((p = *fb) != 0) {
                *fb = 0;

                do {
                    nextp = p->fd;
                    size = p->size & ~PREV_INUSE;
                    nextchunk = chunk_at_offset(p, size);
                    nextsize = chunksize(nextchunk);

                    if (!prev_inuse(p)) {
                        prevsize = p->prev_size;
                        size += prevsize;
                        p = chunk_at_offset(p, -((int)prevsize));
                        unlink(p, bck, fwd);
                    }

                    if (nextchunk != av->top) {
                        nextinuse = inuse_bit_at_offset(nextchunk, nextsize);
                        set_head(nextchunk, nextsize);

                        if (!nextinuse) {
                            size += nextsize;
                            unlink(nextchunk, bck, fwd);
                        }

                        first_unsorted = unsorted_bin->fd;
                        unsorted_bin->fd = p;
                        first_unsorted->bk = p;

                        set_head(p, size | PREV_INUSE);
                        p->bk = unsorted_bin;
                        p->fd = first_unsorted;
                        set_foot(p, size);
                    } else {
                        size += nextsize;
                        set_head(p, size | PREV_INUSE);
                        av->top = p;
                    }
                } while ((p = nextp) != 0);
            }
        } while (fb++ != maxfb);
    } else {
        malloc_init_state(av);
    }
}

// memalign: takes memory whose address is a multiple of alignment.
//
// It takes more than it needs and gives back what is before and behind the right place.
void *dlmemalign(unsigned int alignment, unsigned int bytes)
{
    unsigned int nb;
    char *m;
    mchunkptr p;
    char *brk;
    mchunkptr newp;
    unsigned int newsize;
    unsigned int leadsize;
    mchunkptr remainder;
    unsigned int remainder_size;
    unsigned int size;

    if (alignment <= MALLOC_ALIGNMENT)
        return dlmalloc(bytes);
    if (alignment < MINSIZE)
        alignment = MINSIZE;

    // A power of two
    if ((alignment & (alignment - 1)) != 0) {
        unsigned int a = MALLOC_ALIGNMENT * 2;
        while (a < alignment)
            a <<= 1;
        alignment = a;
    }

    if (REQUEST_OUT_OF_RANGE(bytes)) {
        MALLOC_FAILURE_ACTION;
        return 0;
    }
    nb = request2size(bytes);

    m = (char *)(dlmalloc(nb + alignment + MINSIZE));
    if (m == 0)
        return 0;
    p = mem2chunk(m);

    if ((((unsigned int)m) % alignment) != 0) {
        // The first right place that leaves room for a free chunk before it
        brk = (char *)mem2chunk(((unsigned int)(m + alignment - 1)) & -((int)alignment));
        if ((unsigned int)(brk - (char *)(p)) < MINSIZE)
            brk += alignment;

        newp = (mchunkptr)brk;
        leadsize = brk - (char *)(p);
        newsize = chunksize(p) - leadsize;

        if (chunk_is_mmapped(p)) {
            newp->prev_size = p->prev_size + leadsize;
            set_head(newp, newsize | IS_MMAPPED);
            return chunk2mem(newp);
        }

        set_head(newp, newsize | PREV_INUSE);
        set_inuse_bit_at_offset(newp, newsize);
        set_head_size(p, leadsize);
        dlfree(chunk2mem(p));
        p = newp;
    }

    if (!chunk_is_mmapped(p)) {
        size = chunksize(p);
        if (size > nb + MINSIZE) {
            remainder_size = size - nb;
            remainder = chunk_at_offset(p, nb);
            set_head(remainder, remainder_size | PREV_INUSE);
            set_head_size(p, nb);
            dlfree(chunk2mem(remainder));
        }
    }

    return chunk2mem(p);
}

}

// mallinfo: how much of the heap that is used now is free, and in how many pieces.
mallinfo dlmallinfo()
{
    mstate av = current_malloc_state;
    mallinfo mi;
    int i;
    mchunkptr b;
    mchunkptr p;
    unsigned int avail;
    unsigned int fastavail;
    int nblocks;
    int nfastblocks;

    if (av->top == 0)
        malloc_consolidate(av);

    avail = chunksize(av->top);
    nblocks = 1;

    nfastblocks = 0;
    fastavail = 0;
    for (i = 0; i < NFASTBINS; ++i) {
        for (p = av->fastbins[i]; p != 0; p = p->fd) {
            ++nfastblocks;
            fastavail += chunksize(p);
        }
    }
    avail += fastavail;

    for (i = 1; i < NBINS; ++i) {
        b = bin_at(av, i);
        for (p = last(b); p != b; p = p->bk) {
            ++nblocks;
            avail += chunksize(p);
        }
    }

    mi.smblks = nfastblocks;
    mi.ordblks = nblocks;
    mi.fordblks = avail;
    mi.uordblks = av->sbrked_mem - avail;
    mi.arena = av->sbrked_mem;
    mi.hblks = av->n_mmaps;
    mi.hblkhd = av->mmapped_mem;
    mi.fsmblks = fastavail;
    mi.keepcost = chunksize(av->top);
    mi.usmblks = av->max_total_mem;
    return mi;
}
