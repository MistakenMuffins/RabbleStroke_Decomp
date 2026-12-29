#ifndef FLAP_H
#define FLAP_H

#include "common.h"
#include "animation/curve.h"
#include "math_asm.h"

struct R3Object;
struct SIMAhandler;

// Moves one or two parts of an object, such as wing flaps.
struct FLAPsimple {
    R3Object *object;
    SIMAhandler *handler;
    float first_limit;
    float second_limit;
    float start_value;
    float time_per_unit;
    Curve curve;
    int parts[2]; // the second is -1 without one

    FLAPsimple(R3Object *object, int part) NAMED(FLAPsimple__ctorOnePart);
    FLAPsimple(R3Object *object, int first_part, int second_part) NAMED(FLAPsimple__ctorTwoParts);
    virtual ~FLAPsimple();
    virtual void RS_reset() NAMED(FLAPsimple__RS_reset);
    virtual void RS_apply();
    virtual void RS_moveTo(float value) NAMED(FLAPsimple__RS_moveTo); // starts moving it to this value, which is kept between its limits
    virtual void RS_moveToFraction(float fraction) NAMED(FLAPsimple__RS_moveToFraction);
    virtual int RS_set(float value);
    virtual int RS_update(float time) NAMED(FLAPsimple__RS_update);
    virtual int RS_updateTowards(float time, float value);
    virtual void RS_updateTowardsFraction(float time, float fraction);

    void RS_setLimits(float first, float second)
    {
        first_limit = first;
        second_limit = second;
    }
};

// The two limits can be in either order.
inline void RS_clampEitherOrder(float &value, float low, float high)
{
    if (low < high) {
        value = RS_clamp(value, low, high);
    } else {
        float other = low;
        low = high;
        high = other;
        value = RS_clamp(value, low, high);
    }
}

#endif
