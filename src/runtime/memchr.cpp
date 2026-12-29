// Finds the first byte with a value in memory; NULL if there is none.
// After newlib, written anew. Its license: licenses/newlib.txt

#include "newlib.h"
#include "string.h"

extern "C" {

void *memchr(const void *memory, int value, unsigned int length)
{
    const unsigned char *at = (const unsigned char *)memory;
    unsigned char wanted = value;

    if (!IS_TOO_SMALL(length) && !IS_UNALIGNED(at)) {
        unsigned int *words = (unsigned int *)at;
        unsigned int all = 0; // the byte 4 times
        unsigned int i;
        for (i = 0; i < WORD_SIZE; i++)
            all = (all << 8) + wanted;

        while (!IS_TOO_SMALL(length)) {
            unsigned int word = *words;
            word ^= all;
            if (HAS_ZERO_BYTE(word)) {
                at = (const unsigned char *)words;
                for (i = 0; i < WORD_SIZE; i++) {
                    if (*at == wanted)
                        return (void *)at;
                    at++;
                }
            }
            length -= WORD_SIZE;
            words++;
        }
        at = (const unsigned char *)words;
    }

    while (length--) {
        if (*at == wanted)
            return (void *)at;
        at++;
    }
    return NULL;
}

}
