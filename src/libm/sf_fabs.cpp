// fabsf: takes the sign away.

#include "fdlibm.h"

extern "C" {

float fn_7F62AA74(float x)
{
    u32 ix;
    GET_FLOAT_WORD(ix, x);
    SET_FLOAT_WORD(x, ix & 0x7fffffff);
    return x;
}

}
