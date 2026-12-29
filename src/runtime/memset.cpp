// memset: fills memory with a byte. If the place is at a multiple of 4, in steps of 16 and 4 bytes first.
// After newlib, written anew. Its license: licenses/newlib.txt

#include "newlib.h"
#include "string.h"

extern "C" {

void *memset(void *to, int value, size_t size)
{
    char *s = (char *)to;
    unsigned int i;
    unsigned long buffer;
    unsigned long *aligned_addr;

    if (!IS_TOO_SMALL(size) && !IS_UNALIGNED(to)) {
        aligned_addr = (unsigned long *)to;
        value &= 0xff;
        if (WORD_SIZE == 4) {
            buffer = (value << 8) | value; // the byte four times
            buffer |= (buffer << 16);
        } else {
            buffer = 0;
            for (i = 0; i < WORD_SIZE; i++)
                buffer = (buffer << 8) | value;
        }
        while (size >= WORD_SIZE * 4) {
            *aligned_addr++ = buffer;
            *aligned_addr++ = buffer;
            *aligned_addr++ = buffer;
            *aligned_addr++ = buffer;
            size -= 4 * WORD_SIZE;
        }
        while (size >= WORD_SIZE) {
            *aligned_addr++ = buffer;
            size -= WORD_SIZE;
        }
        s = (char *)aligned_addr;
    }
    while (size--)
        *s++ = (char)value;
    return to;
}

}
