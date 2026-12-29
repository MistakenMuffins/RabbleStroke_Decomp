#include "console.h"
#include "stdlib.h"
#include "system/strings.h"

extern "C" {

// Finds the first place of a text in another; small and capital letters count as the same. Returns 0 if it is not there.
char *RS_gsysStrstrNoCase(const char *text, const char *part)
{
    int length = RS_getLength(part);

    for (; *text; text++) {
        if (!RS_compareNoCase(text, part, length))
            return (char *)text;
    }
    return 0;
}

// Returns how many letters a text has.
int RS_gsysStrlen(const char *text)
{
    return RS_getLength(text);
}

// Copies a text. Returns destination.
char *RS_gsysStrcpy(char *destination, const char *source)
{
    return RS_copyLetters(destination, source);
}

// The C runtime's strncmp: compares at most so many letters of two texts. Returns 0 if they are the same, else -1 or 1.
int RS_gsysStrncmp(const char *a, const char *b, int length)
{
    return RS_compare(a, b, length);
}

// Compares at most so many letters of two texts; small and capital letters count as the same. Returns 0 if they are the same, else -1 or 1.
int RS_gsysStrncmpNoCase(const char *a, const char *b, int size)
{
    return RS_compareNoCase(a, b, size);
}

// Adds a text to the end of another, which must have room for it. Returns text.
char *RS_gsysStrcat(char *text, const char *end)
{
    char *letter = text;

    while (*letter)
        letter++;
    RS_copyLetters(letter, end);
    return text;
}

// Finds the first place of a letter in a text; returns 0 if it is not there.
char *RS_gsysStrchr(const char *text, int letter)
{
    do {
        if (*text == letter)
            return (char *)text;
    } while (*text++);
    return 0;
}

// Finds the last place of a letter in a text; returns 0 if it is not there.
char *RS_gsysStrrchr(const char *text, int letter)
{
    int length = RS_getLength(text);

    if (length > 0) {
        const char *place = text + (length - 1);

        do {
            if (*place == letter)
                return (char *)place;
        } while (place-- != text);
    }
    return 0;
}

// Copies a text up to the 0 at its end, but at most so many letters. If it has size letters or more, there is no 0 behind them. Returns to.
char *RS_gsysStrncpy(char *to, const char *from, int size)
{
    char *letter = to;

    while (size > 0) {
        *letter = *from ? *from++ : 0;
        if (!*letter)
            break;
        letter++;
        size--;
    }
    return to;
}

// Finds the first place of a text in another; returns 0 if it is not there.
char *RS_gsysStrstr(const char *text, const char *part)
{
    int length = RS_getLength(part);

    for (; *text; text++) {
        if (!RS_compare(text, part, length))
            return (char *)text;
    }
    return 0;
}

// Copies memory through the locked cache, in pieces of at most 4 KB. The size must be a multiple of 32, else it never ends.
void RS_lockedCacheCopy(u8 *to, const u8 *from, unsigned int size)
{
    if (!size)
        return;
    while (size) {
        unsigned int count = size > CACHE_COPY_BLOCKS * CACHE_BLOCK_SIZE ? CACHE_COPY_BLOCKS : size / CACHE_BLOCK_SIZE;
        LCQueueWait(0); // the piece before has to be out of the locked cache
        LCLoadBlocks(LOCKED_CACHE, from, count % CACHE_COPY_BLOCKS);
        from += count * CACHE_BLOCK_SIZE;
        LCStoreBlocks(to, LOCKED_CACHE, count % CACHE_COPY_BLOCKS);
        to += count * CACHE_BLOCK_SIZE;
        size -= count * CACHE_BLOCK_SIZE;
    }
    LCQueueWait(0);
}

}
