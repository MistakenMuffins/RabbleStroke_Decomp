// Copies a text up to a length, and fills the rest with zeros. There is no zero at the end if the text is as long as that.
// After newlib, written anew. Its license: licenses/newlib.txt

#include "newlib.h"
#include "string.h"

extern "C" {

char *strncpy(char *to, const char *from, unsigned int length)
{
    char *out = to;
    const char *in = from;
    long *words_out;
    const long *words_in;

    if (!ARE_UNALIGNED(in, out) && !IS_TOO_SMALL(length)) {
        words_out = (long *)out;
        words_in = (const long *)in;
        while (!IS_TOO_SMALL(length) && !HAS_ZERO_BYTE(*words_in)) {
            length -= WORD_SIZE;
            *words_out++ = *words_in++;
        }
        out = (char *)words_out;
        in = (const char *)words_in;
    }

    while (length > 0) {
        --length;
        if ((*out++ = *in++) == '\0')
            break;
    }
    while (length-- > 0)
        *out++ = '\0';
    return to;
}

}
