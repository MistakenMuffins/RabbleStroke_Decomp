// The class FLAPsimple.

class type_info;
#pragma implementation "FLAPsimple"

#include "objects/object.h"
#include "physics/physics.h"
#include "vehicles/flap.h"

// Hands the curve's current value, kept between the two limits, to the one or two parts of the object that move.
void FLAPsimple::RS_apply()
{
    float value = curve.value;

    if (RS_isNearZero(value))
        value = 0.0f;

    RS_clampEitherOrder(value, first_limit, second_limit);

    int *parts = this->parts;
    RS_simaSetPart(*handler, parts[0], value);
    if (parts[1] != -1)
        RS_simaSetPart(*handler, parts[1], value);
}

// Starts moving the flaps to a point between their two limits (0 to 1).
void FLAPsimple::RS_moveToFraction(float fraction)
{
    float value = RS_lerp(first_limit, second_limit, RS_clamp(fraction, 0.0f, 1.0f));

    if (RS_isNearZero(value))
        value = 0.0f;

    Curve &curve = this->curve;
    RS_curveStart(&curve, curve.value, value, RS_abs(curve.value - value) * time_per_unit, 7, 0);
}

// Constructor for flaps with one moving part: from -1 to 1, 0 at the start, 0.2 seconds for each unit.
FLAPsimple::FLAPsimple(R3Object *object, int part)
{
    parts[0] = part;
    parts[1] = -1;
    this->object = object;
    handler = dynamic_cast<SIMAhandler *>(object);
    time_per_unit = 0.2f;
    first_limit = -1.0f;
    second_limit = 1.0f;
    start_value = 0.0f;
    RS_reset();
}

// Constructor for flaps with two moving parts: from -1 to 1, 0 at the start, 0.2 seconds for each unit.
FLAPsimple::FLAPsimple(R3Object *object, int first_part, int second_part)
{
    parts[0] = first_part;
    parts[1] = second_part;
    this->object = object;
    handler = dynamic_cast<SIMAhandler *>(object);
    time_per_unit = 0.2f;
    first_limit = -1.0f;
    second_limit = 1.0f;
    start_value = 0.0f;
    RS_reset();
}

FLAPsimple::~FLAPsimple()
{
}

// Puts the flaps back at their start value.
void FLAPsimple::RS_reset()
{
    RS_curveStart(&curve, start_value, start_value, 0.5f, 7, 0);
    RS_apply();
}

// Starts moving the flaps to a value, which is kept between their two limits.
void FLAPsimple::RS_moveTo(float value)
{
    RS_clampEitherOrder(value, first_limit, second_limit);

    Curve &curve = this->curve;
    RS_curveStart(&curve, curve.value, value, RS_abs(curve.value - value) * time_per_unit, 7, 0);
}

// Puts the flaps at a value right away. The value is kept between their two limits.
int FLAPsimple::RS_set(float value)
{
    RS_clampEitherOrder(value, first_limit, second_limit);

    if (RS_isNearZero(value))
        value = 0.0f;

    RS_curveStart(&curve, value, value, 0.5f, 7, 0);
    RS_apply();
    return 1;
}

// Moves the flaps on by one time step.
int FLAPsimple::RS_update(float time)
{
    RS_curveStep(&curve, time);
    RS_apply();
    return 1;
}

// Starts moving the flaps to a value and does the first step.
int FLAPsimple::RS_updateTowards(float time, float value)
{
    RS_moveTo(value);
    return RS_update(time);
}

// Starts moving the flaps to a point between their two limits (0 to 1) and does the first step.
void FLAPsimple::RS_updateTowardsFraction(float time, float fraction)
{
    RS_updateTowards(time, RS_lerp(first_limit, second_limit, RS_clamp(fraction, 0.0f, 1.0f)));
}
