#ifndef CURVE_TYPE_H
#define CURVE_TYPE_H

// Only the types of curve.h, for vector.h, which can't include curve.h: that one needs math_asm.h, and math_asm.h needs vector.h.

// How a curve gets from its first number to its last.
enum CurveType {
    CURVE_LINEAR,
    CURVE_HALF_SINE, // quick at both ends, slow in the middle
    CURVE_SINE_OUT, // OUT: slow at the end, IN: slow at the start
    CURVE_COSINE_IN_OUT,
    CURVE_COSINE_IN,
    CURVE_SQRT, // slow at the end
    CURVE_SQUARE, // slow at the start
    CURVE_QUAD_IN_OUT, // two halves of a parabola
    CURVE_ACCELERATED, // speeds up during the first half, slows down during the second
    CURVE_CUSTOM // the caller's own shape function
};

// A value that moves from one number to another in a given time.
struct Curve {
    float from;
    float to;
    float value;
    float progress; // how much of the time is over, 0 to 1
    float speed; // progress per second
    float velocity; // of value, per second; CURVE_ACCELERATED only
    union {
        float acceleration; // CURVE_ACCELERATED
        float (*shape)(float progress); // all other types
    } u;
    int type;
};

#endif
