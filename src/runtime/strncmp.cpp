// Compares two texts up to a length: 0 if they are the same, else the difference of the first two characters that differ.
// After newlib, written anew. Its license: licenses/newlib.txt

#include "newlib.h"
#include "string.h"

extern "C" {

int strncmp(const char *a, const char *b, unsigned int length)
{
    if (length == 0)
        return 0;

    if (!ARE_UNALIGNED(a, b)) {
        unsigned long *words_a = (unsigned long *)a;
        unsigned long *words_b = (unsigned long *)b;
        while (length >= WORD_SIZE && *words_a == *words_b) {
            length -= WORD_SIZE;
            if (length == 0 || HAS_ZERO_BYTE(*words_a))
                return 0;
            words_a++;
            words_b++;
        }
        a = (const char *)words_a;
        b = (const char *)words_b;
    }

    while (length-- > 0 && *a == *b) {
        if (length == 0 || *a == '\0')
            return 0;
        a++;
        b++;
    }
    return *(const unsigned char *)a - *(const unsigned char *)b;
}

}
