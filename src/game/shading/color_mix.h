#ifndef COLOR_MIX_H
#define COLOR_MIX_H

#include "common.h"

// Mixes two colors: part = 1 gives a, part = 0 gives b.
inline void RS_mixColors(Color *result, const Color *a, const Color *b, float part)
{
    float rest = 1.0f - part;

    result->r = (u8)(a->r * part + b->r * rest);
    result->g = (u8)(a->g * part + b->g * rest);
    result->b = (u8)(a->b * part + b->b * rest);
    result->a = (u8)(a->a * part + b->a * rest);
}

// The color between two others the other way round: part = 0 gives a, part = 1 gives b.
inline void RS_colorBetween(Color *result, const Color *a, const Color *b, float part)
{
    result->r = (u8)((float)a->r + ((float)b->r - (float)a->r) * part);
    result->g = (u8)((float)a->g + ((float)b->g - (float)a->g) * part);
    result->b = (u8)((float)a->b + ((float)b->b - (float)a->b) * part);
    result->a = (u8)((float)a->a + ((float)b->a - (float)a->a) * part);
}

#endif
