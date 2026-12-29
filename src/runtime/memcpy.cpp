// memcpy: copies memory. If both places are at a multiple of 4, in steps of 16 and 4 bytes first.
// After newlib, written anew. Its license: licenses/newlib.txt

#include "newlib.h"
#include "string.h"

#define BIG_BLOCK_SIZE (WORD_SIZE * 4)

extern "C" {

void *memcpy(void *to, const void *from, size_t size)
{
    char *dst = (char *)to;
    const char *src = (const char *)from;
    long *aligned_dst;
    const long *aligned_src;

    if (size >= BIG_BLOCK_SIZE && !ARE_UNALIGNED(src, dst)) {
        aligned_dst = (long *)dst;
        aligned_src = (const long *)src;
        while (size >= BIG_BLOCK_SIZE) {
            *aligned_dst++ = *aligned_src++;
            *aligned_dst++ = *aligned_src++;
            *aligned_dst++ = *aligned_src++;
            *aligned_dst++ = *aligned_src++;
            size -= BIG_BLOCK_SIZE;
        }
        while (size >= WORD_SIZE) {
            *aligned_dst++ = *aligned_src++;
            size -= WORD_SIZE;
        }
        dst = (char *)aligned_dst;
        src = (const char *)aligned_src;
    }
    while (size--)
        *dst++ = *src++;
    return to;
}

}
