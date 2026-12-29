// fabs: takes the sign away.

#include "fdlibm.h"

extern "C" {

double fn_7F629738(double x)
{
    u32 high;
    GET_HIGH_WORD(high, x);
    SET_HIGH_WORD(x, high & 0x7fffffff);
    return x;
}

}
