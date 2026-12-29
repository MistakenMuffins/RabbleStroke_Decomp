#ifndef TILE_RAY_H
#define TILE_RAY_H

// Shared by the functions that look for what a line hits in the tile maps (tile_map.h).

#include "globals.h"
#include "math_asm.h"
#include "tiles/tile_map.h"

// Cuts off what is outside of the space between two sides of a box. place: where the line starts, from the middle between them; way: how far it goes
// towards the second one. first and last: the part of the line that is left, 0 to 1. Returns 0 if nothing is.
inline int RS_clipLine(float &first, float &last, float place, float way, float half_size)
{
    if (way == 0.0f)
        return place <= half_size && place >= -half_size;

    float scale = -1.0f / way;
    float fraction = (place - half_size) * scale;
    if (way <= 0.0f) {
        if (fraction >= last)
            return 0;
        if (fraction >= first)
            first = fraction;
        fraction = (half_size + place) * scale;
        if (fraction <= first)
            return 0;
        if (fraction <= last)
            last = fraction;
    } else {
        if (fraction <= first)
            return 0;
        if (fraction <= last)
            last = fraction;
        fraction = (half_size + place) * scale;
        if (fraction >= last)
            return 0;
        if (fraction >= first)
            first = fraction;
    }
    return 1;
}

#endif
