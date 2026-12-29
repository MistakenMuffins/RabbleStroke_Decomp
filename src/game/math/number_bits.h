#ifndef NUMBER_BITS_H
#define NUMBER_BITS_H

#include "math/vector.h"

#define FLOAT_EXPONENT 0x7f800000 // the bits of a float's exponent

// Whether a number is infinite or not a number at all: all bits of its exponent are set then.
inline int RS_isInvalid(float value)
{
    return (*(unsigned int *)&value & FLOAT_EXPONENT) == FLOAT_EXPONENT;
}

#endif
