// Copies memory, also when both places overlap: then it starts at the end.
// After newlib, written anew. Its license: licenses/newlib.txt

#include "newlib.h"
#include "string.h"

extern "C" {

void *memmove(void *to, const void *from, unsigned int length)
{
    char *out = (char *)to;
    const char *in = (const char *)from;
    int count = length;

    if (in < out && out < in + count) {
        in += count;
        out += count;
        while (count--)
            *--out = *--in;
    } else {
        if (length >= 4 * WORD_SIZE && !ARE_UNALIGNED(in, out)) {
            long *words_out = (long *)out;
            const long *words_in = (const long *)in;
            while (count >= 4 * WORD_SIZE) {
                *words_out++ = *words_in++;
                *words_out++ = *words_in++;
                *words_out++ = *words_in++;
                *words_out++ = *words_in++;
                count -= 4 * WORD_SIZE;
            }
            while (count >= WORD_SIZE) {
                *words_out++ = *words_in++;
                count -= WORD_SIZE;
            }
            out = (char *)words_out;
            in = (const char *)words_in;
        }
        while (count--)
            *out++ = *in++;
    }
    return to;
}

}
