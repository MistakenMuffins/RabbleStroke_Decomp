// The length of a text.
// After newlib, written anew. Its license: licenses/newlib.txt

#include "newlib.h"
#include "string.h"

extern "C" {

unsigned int strlen(const char *text)
{
    const char *start = text;

    if (!IS_UNALIGNED(text)) {
        unsigned long *words = (unsigned long *)text;
        while (!HAS_ZERO_BYTE(*words))
            words++;
        text = (const char *)words;
    }

    while (*text)
        text++;
    return text - start;
}

}
