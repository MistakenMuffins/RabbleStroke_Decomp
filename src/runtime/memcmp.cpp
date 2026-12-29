// Compares memory: 0 if it is the same, else the difference of the first two bytes that differ.
// After newlib, written anew. Its license: licenses/newlib.txt

#include "newlib.h"
#include "string.h"

extern "C" {

int memcmp(const void *a, const void *b, unsigned int length)
{
    unsigned char *bytes_a = (unsigned char *)a;
    unsigned char *bytes_b = (unsigned char *)b;

    if (!IS_TOO_SMALL(length) && !ARE_UNALIGNED(bytes_a, bytes_b)) {
        unsigned long *words_a = (unsigned long *)bytes_a;
        unsigned long *words_b = (unsigned long *)bytes_b;
        while (!IS_TOO_SMALL(length)) {
            if (*words_a != *words_b)
                break;
            words_a++;
            words_b++;
            length -= WORD_SIZE;
        }
        bytes_a = (unsigned char *)words_a;
        bytes_b = (unsigned char *)words_b;
    }

    while (length--) {
        if (*bytes_a != *bytes_b)
            return *bytes_a - *bytes_b;
        bytes_a++;
        bytes_b++;
    }
    return 0;
}

}
