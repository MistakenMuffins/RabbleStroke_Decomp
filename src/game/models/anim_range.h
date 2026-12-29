#ifndef ANIM_RANGE_H
#define ANIM_RANGE_H

#include "math/vector.h"

struct AnimClip; // model.h

// The part of a clip to play.
struct AnimRange {
    AnimClip *clip;
    float first_frame;
    float last_frame;
};

#endif
