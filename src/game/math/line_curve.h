#ifndef LINE_CURVE_H
#define LINE_CURVE_H

// What the functions for places on a line (path_line.h) share: the curve is a cubic B-spline through the line's points, and for each part of it a row of
// Chebyshev numbers gives how far along the part a distance is.

#include "math_asm.h"
#include "math/path_line.h"

#define LINE_CURVE_SIZE 15 // how many of these numbers each part has

// The value of a Chebyshev row at x, from 0 to end: chebev of the book Numerical Recipes.
inline float RS_getChebyshev(const float *numbers, float end, float x)
{
    float d = 0.0f;
    float dd = 0.0f;
    float y = (2.0f * x - end) / end;
    float y2 = 2.0f * y;
    for (int i = LINE_CURVE_SIZE - 1; i >= 1; i--) {
        float old = d;
        d = y2 * d - dd + numbers[i];
        dd = old;
    }
    return y * d - dd + 0.5f * numbers[0];
}

// How far along a part a distance is, from 0 to 1.
inline float RS_getPartTime(const LinePlace *place, int part, float distance)
{
    const float *numbers = &place->curves[part * LINE_CURVE_SIZE];
    float start = place->distances[part];
    return RS_getChebyshev(numbers, place->distances[part + 1] - start, distance - start);
}

// Which part of the line a distance is on.
inline int RS_findPart(const LinePlace *place, float distance)
{
    unsigned int low = 0;
    unsigned int high = place->point_count - 3;
    while (low != high - 1) {
        unsigned int middle = low + (high - low) / 2;
        if (distance >= place->distances[middle])
            low = middle;
        else
            high = middle;
    }
    return low;
}

#define LINE_SIXTH (1.0f / 6.0f)

// One number of the place on the curve between b and c. time: from 0 to 1, times LINE_SIXTH.
inline float RS_getCurvePlace(float a, float b, float c, float d, float time)
{
    float cubic = 3.0f * b - a - 3.0f * c + d;
    float square = 3.0f * a - 6.0f * b + 3.0f * c;
    float linear = -3.0f * a + 3.0f * c;
    float start = a + 4.0f * b + c;

    float value = time * cubic;
    square += value * 6.0f;
    value = time * square;
    return time * (value * 6.0f + linear) + start * LINE_SIXTH;
}

// The same for the way that it goes there.
inline float RS_getCurveWay(float a, float b, float c, float d, float time)
{
    float cubic = (3.0f * b - a - 3.0f * c + d) * 3.0f;
    float square = 3.0f * a - 6.0f * b + 3.0f * c;
    float linear = -3.0f * a + 3.0f * c;

    return 2.0f * time * (time * cubic * 3.0f + square) + linear * LINE_SIXTH;
}

// The place and the way for one of the three axes. points: the first of the four that the curve is made from there.
#define RS_CURVE_PLACE(points, axis, time) \
    RS_getCurvePlace((points)[0].u.values[axis], (points)[1].u.values[axis], (points)[2].u.values[axis], (points)[3].u.values[axis], time)
#define RS_CURVE_WAY(points, axis, time) \
    RS_getCurveWay((points)[0].u.values[axis], (points)[1].u.values[axis], (points)[2].u.values[axis], (points)[3].u.values[axis], time)

#endif
