// x with the sign of y.

#include "fdlibm.h"

extern "C" {

double fn_7F62BB8C(double x, double y)
{
    u32 hx, hy;
    GET_HIGH_WORD(hx, x);
    GET_HIGH_WORD(hy, y);
    SET_HIGH_WORD(x, (hx & 0x7fffffff) | (hy & 0x80000000));
    return x;
}

}
