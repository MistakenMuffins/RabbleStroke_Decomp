#ifndef LEG_IK_H
#define LEG_IK_H

// Places the feet of walkers and characters on the ground: what the functions of LegIK (character.h) share.

#include "characters/character.h"
#include "globals.h"
#include "math_asm.h"
#include "tiles/tile_map.h"

// What the object does, for LegIK::RS_update.
enum LegMode {
    LEG_MODE_STAND = 0,
    LEG_MODE_FORWARD = 1, // it walks
    LEG_MODE_BACK = 2,
    LEG_MODE_RUN = 3, // forward
    LEG_MODE_FREE = 4, // it is in the air: the feet do not follow the ground
    LEG_MODE_LEFT = 5, // to the left, along its x axis
    LEG_MODE_RIGHT = 6, // to the right
    LEG_MODE_FREE_2 = 7 // it plays any other animation: the same as LEG_MODE_FREE
};

// When a foot touches the ground during an animation, and when it is lifted again. All times are in frames of the animation, 24 in a second.
struct FootTimes {
    unsigned char is_down; // at the start
    unsigned char count;
    float times[4]; // count of them, in their order: at each it is lifted or touches the ground
    float reach_delay; // so long after it was lifted, a foot begins to reach for the ground that it will step on (LegIK::RS_updateRunning)

    inline int RS_isDown(float time) const;
    inline int RS_findLift(float time) const;
    inline float RS_getTimeToTouch(float time, float length) const;
    inline float RS_getTimeSinceTouch(float time, float length) const;
    inline float RS_getTimeSinceLift(float time, float length) const;
};

extern "C" {

extern const float foot_lengths[2]; // by LegIK::leg_model: how long the foot is, from its node to the front

int RS_footTimesIsDown(const FootTimes *times, float time); // whether the foot is on the ground then
// Which of the times is the next one at which the foot is lifted. length is not used.
int RS_footTimesFindNextLift(const FootTimes *times, float time, float length);
int RS_footTimesFindLastLift(const FootTimes *times, float time, float length); // of the last one before

}

// Whether the foot is on the ground then: that changes at each of the times before it.
inline int FootTimes::RS_isDown(float time) const
{
    int down = is_down;
    int i = 0;
    const float *next = times;
    int is_last;

    do {
        if (time <= *next)
            break;
        is_last = i + 1 >= count;
        i++;
        down ^= 1;
        next++;
    } while (!is_last);
    return down == 1;
}

// Which of the times is the next one at which it is lifted: that is every second one. After the last one it is the first one of the next round.
inline int FootTimes::RS_findLift(float time) const
{
    int i = !is_down;
    int first = i;

    while (time > times[i] && i + 2 < count)
        i += 2;
    if (time > times[i])
        i = first;
    return i;
}

// How long it takes until the foot touches the ground; 0 while it is on the ground.
inline float FootTimes::RS_getTimeToTouch(float time, float length) const
{
    if (RS_footTimesIsDown(this, time))
        return 0.0f;

    int i = is_down ? 1 : 0;
    int first = i;

    while (time > times[i] && i + 2 < count)
        i += 2;
    if (time > times[i])
        return times[first] + length - time;
    return times[i] - time;
}

// How long ago the foot touched the ground for the last time.
inline float FootTimes::RS_getTimeSinceTouch(float time, float length) const
{
    int i = RS_footTimesFindNextLift(this, time, length);

    if (i == 0)
        i = count - 1;
    else
        i--;

    float passed = time - times[i];

    if (passed < 0.0f)
        passed += length;
    return passed;
}

// How long ago it was lifted for the last time.
inline float FootTimes::RS_getTimeSinceLift(float time, float length) const
{
    float passed = time - times[RS_footTimesFindLastLift(this, time, length)];

    if (passed < 0.0f)
        passed += length;
    return passed;
}

// Three ways to bring a number closer to another one by a step; they compare in different orders.
#define RS_STEP_TO(value, target, step) \
    if ((target) > (value)) { \
        (value) += (step); \
        if ((value) > (target)) \
            (value) = (target); \
    } else { \
        (value) -= (step); \
        if ((value) < (target)) \
            (value) = (target); \
    }

#define RS_STEP_UP_TO(value, target, step) \
    if ((target) > (value)) { \
        (value) += (step); \
        if ((value) > (target)) \
            (value) = (target); \
    } else if ((target) < (value)) { \
        (value) -= (step); \
        if ((value) < (target)) \
            (value) = (target); \
    }

#define RS_STEP_DOWN_TO(value, target, step) \
    if ((value) > (target)) { \
        (value) -= (step); \
        if ((value) < (target)) \
            (value) = (target); \
    } else if ((value) < (target)) { \
        (value) += (step); \
        if ((value) > (target)) \
            (value) = (target); \
    }

// How much the ground rises over a length of 1, from the height of a direction along it.
// BUG (probably): that would be height / sqrt(1 - height * height); without the root it is too much on steep ground.
inline float RS_getSlope(float height)
{
    float slope = 1.0f - height * height;

    if (slope != 0.0f)
        slope = height / slope;
    else
        slope = 1.0f;
    return slope;
}

// How high the node of the foot is above the sole of a walker (LegIK::leg_model 1) when the foot is turned.
inline float RS_getNodeHeight(float pitch)
{
    return RS_cos(pitch + -0.7853982f) * 0.9f; // a quarter of pi
}

// For ground that is too steep or too far away: as if it were level, as high as the object.
inline void RS_setLevelGround(const Transform *transform, float *heights, float *next_heights, GroundHit *hits, float *height_ahead)
{
    float height = transform->position.u.values[1];

    *height_ahead = height;
    heights[0] = heights[1] = height;
    next_heights[0] = next_heights[1] = height;
    hits[0].RS_setNoObject(transform->position);
    hits[1].RS_setNoObject(transform->position);
}

#endif
