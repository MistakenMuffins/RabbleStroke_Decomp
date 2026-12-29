#ifndef STRINGS_H
#define STRINGS_H

#include "cutscene/cutscene.h"
#include "models/model.h"
#include "player/player_config.h"
#include "movie/video.h"

// What the game's own functions for texts share.

// The capital letter for a small one from a to z; anything else stays as it is.
inline int RS_toUpper(const char &letter)
{
    if (letter >= 'a' && letter <= 'z')
        return letter - ('a' - 'A');
    return letter;
}

// How many letters a text has.
inline int RS_getLength(const char *text)
{
    int length = 0;

    while (*text++)
        length++;
    return length;
}

// Which of the first few letters of two texts comes first: -1 or 1; 0 if they are the same.
inline int RS_compare(const char *a, const char *b, int size)
{
    for (; size > 0; size--) {
        if (!*a && !*b)
            return 0;
        if (*a < *b)
            return -1;
        if (*a > *b)
            return 1;
        a++;
        b++;
    }
    return 0;
}

// The same, but small and capital letters count as the same.
inline int RS_compareNoCase(const char *a, const char *b, int size)
{
    for (; size > 0; size--) {
        if (!*a && !*b)
            return 0;
        if (*a != *b) {
            int capital_a = RS_toUpper(*a);
            int capital_b = RS_toUpper(*b);

            if (capital_a != capital_b)
                return capital_a < capital_b ? -1 : 1;
        }
        a++;
        b++;
    }
    return 0;
}

// Copies a text with the 0 at its end. Returns to.
inline char *RS_copyLetters(char *to, const char *from)
{
    char *letter = to;

    while ((*letter++ = *from++))
        ;
    return to;
}

#endif
