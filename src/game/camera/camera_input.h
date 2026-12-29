#ifndef CAMERA_INPUT_H
#define CAMERA_INPUT_H

#include "player/input.h"

// The value of an axis, turned round if the player has inverted it. It doesn't obey Input::axis_off, is_axis_round and is_axis_smooth.
inline float RS_getAxisWithSign(Input *input, int axis)
{
    float value = input->RS_getAxis(axis);
    if (input->RS_isAxisInverted(axis))
        value = -value;
    return value;
}

// The value of an axis, which obeys these three: 0 while the axis is off. It is not turned round.
inline float RS_readAxis(Input *input, int axis) { return input->RS_getAxisValue(axis); }

#endif
