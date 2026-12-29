// Sorts a list, as Bentley and McIlroy describe it ("Engineering a sort function"): quicksort that puts items equal to the middle one at both ends first
// and into the middle at last, and insertion for up to 6 items or a list that seems to be sorted.
// After newlib, written anew. Its license: licenses/newlib.txt

#include "stdlib.h"

#define MIN(a, b) ((a) < (b) ? (a) : (b))

// Exchanges count bytes of two items, in pieces of a type.
#define SWAP_CODE(TYPE, a, b, count) \
    { \
        long i = (count) / sizeof(TYPE); \
        TYPE *pi = (TYPE *)(a); \
        TYPE *pj = (TYPE *)(b); \
        do { \
            TYPE t = *pi; \
            *pi++ = *pj; \
            *pj++ = t; \
        } while (--i > 0); \
    }

#define FIRST ((char *)base) // the first item

// How to exchange items
enum {
    SWAP_ONE_LONG, // each is one long
    SWAP_LONGS, // each is some longs
    SWAP_BYTES,
};

#define SWAP_INIT(a, size) \
    swap_type = ((char *)(a) - (char *)0) % sizeof(long) || (size) % sizeof(long) ? SWAP_BYTES : (size) == sizeof(long) ? SWAP_ONE_LONG : SWAP_LONGS

static inline void swapfunc(char *a, char *b, int count, int swap_type)
{
    if (swap_type <= SWAP_LONGS)
        SWAP_CODE(long, a, b, count)
    else
        SWAP_CODE(char, a, b, count)
}

#define SWAP(a, b) \
    if (swap_type == SWAP_ONE_LONG) { \
        long t = *(long *)(a); \
        *(long *)(a) = *(long *)(b); \
        *(long *)(b) = t; \
    } else \
        swapfunc(a, b, size, swap_type)

#define SWAP_MANY(a, b, count) \
    if ((count) > 0) \
    swapfunc((a), (b), count, swap_type)

typedef int AnyFunction(...);
#define COMPARE(a, b) ((AnyFunction *)compare)(a, b)

// The middle one of three items
static inline char *med3(char *a, char *b, char *c, AnyFunction *compare)
{
    return compare(a, b) < 0 ? (compare(b, c) < 0 ? b : (compare(a, c) < 0 ? c : a)) : (compare(b, c) > 0 ? b : (compare(a, c) < 0 ? a : c));
}

extern "C" {

void qsort(void *base, unsigned int count, unsigned int size, int (*compare)(const void *, const void *))
{
    char *pa, *pb, *pc, *pd, *pl, *pm, *pn;
    int d, r, swap_type, swap_count;

loop:
    SWAP_INIT(base, size);
    swap_count = 0;
    if (count < 7) {
        for (pm = FIRST + size; pm < FIRST + count * size; pm += size)
            for (pl = pm; pl > FIRST && COMPARE(pl - size, pl) > 0; pl -= size)
                SWAP(pl, pl - size);
        return;
    }
    pm = FIRST + (count / 2) * size;
    if (count > 7) {
        pl = FIRST;
        pn = FIRST + (count - 1) * size;
        if (count > 40) {
            d = (count / 8) * size;
            pl = med3(pl, pl + d, pl + 2 * d, (AnyFunction *)compare);
            pm = med3(pm - d, pm, pm + d, (AnyFunction *)compare);
            pn = med3(pn - 2 * d, pn - d, pn, (AnyFunction *)compare);
        }
        pm = med3(pl, pm, pn, (AnyFunction *)compare);
    }
    SWAP(FIRST, pm);
    pa = pb = FIRST + size;

    pc = pd = FIRST + (count - 1) * size;
    for (;;) {
        while (pb <= pc && (r = COMPARE(pb, base)) <= 0) {
            if (r == 0) {
                swap_count = 1;
                SWAP(pa, pb);
                pa += size;
            }
            pb += size;
        }
        while (pb <= pc && (r = COMPARE(pc, base)) >= 0) {
            if (r == 0) {
                swap_count = 1;
                SWAP(pc, pd);
                pd -= size;
            }
            pc -= size;
        }
        if (pb > pc)
            break;
        SWAP(pb, pc);
        swap_count = 1;
        pb += size;
        pc -= size;
    }
    if (swap_count == 0) { // nothing moved: the list seems to be sorted
        for (pm = FIRST + size; pm < FIRST + count * size; pm += size)
            for (pl = pm; pl > FIRST && COMPARE(pl - size, pl) > 0; pl -= size)
                SWAP(pl, pl - size);
        return;
    }

    pn = FIRST + count * size;
    r = MIN(pa - FIRST, pb - pa);
    SWAP_MANY(FIRST, pb - r, r);
    r = MIN((unsigned int)(pd - pc), pn - pd - size);
    SWAP_MANY(pb, pn - r, r);
    if ((r = pb - pa) > size)
        qsort(base, r / size, size, compare);
    if ((r = pd - pc) > size) {
        // the right part without a call
        base = pn - r;
        count = r / size;
        goto loop;
    }
}

}
