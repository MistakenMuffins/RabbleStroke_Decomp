// frexp: x = result * 2^*eptr, with a result from 0.5 to 1.

#include "fdlibm.h"

extern "C" {

static const double two54 = 1.80143985094819840000e+16;

double fn_7F6298D0(double x, int *eptr)
{
    int hx, ix, lx;

    EXTRACT_WORDS(hx, lx, x);
    ix = 0x7fffffff & hx;
    *eptr = 0;
    if (ix >= 0x7ff00000 || ((ix | lx) == 0)) // 0, infinite or not a number
        return x;
    if (ix < 0x00100000) { // smaller than normal numbers
        x *= two54;
        GET_HIGH_WORD(hx, x);
        ix = hx & 0x7fffffff;
        *eptr = -54;
    }
    *eptr += (ix >> 20) - 1022;
    hx = (hx & 0x800fffff) | 0x3fe00000;
    SET_HIGH_WORD(x, hx);
    return x;
}

}
