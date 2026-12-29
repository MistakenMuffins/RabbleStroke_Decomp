// x with the sign of y.

#include "fdlibm.h"

extern "C" {

float fn_7F62BBDC(float x, float y)
{
    u32 ix, iy;
    GET_FLOAT_WORD(ix, x);
    GET_FLOAT_WORD(iy, y);
    SET_FLOAT_WORD(x, (ix & 0x7fffffff) | (iy & 0x80000000));
    return x;
}

}
