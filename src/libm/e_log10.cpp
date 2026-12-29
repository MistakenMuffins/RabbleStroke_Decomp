// log10: x = 2^k * y, with y near 1. The logarithm is k * log10(2) + log(y) / log(10), where log10(2) has two parts so that no bits get lost.

#include "fdlibm.h"

extern "C" {

static const double two54 = 1.80143985094819840000e+16;
static const double ivln10 = 4.34294481903251816668e-01; // 1 / log(10)
static const double log10_2hi = 3.01029995663611771306e-01;
static const double log10_2lo = 3.69423907715893078616e-13;
static const double zero = 0.0;

double log10(double x)
{
    double y, z;
    int i, k, hx;
    u32 lx;

    EXTRACT_WORDS(hx, lx, x);

    k = 0;
    if (hx < 0x00100000) { // x < 2^-1022
        if (((hx & 0x7fffffff) | lx) == 0)
            return -two54 / zero;
        if (hx < 0)
            return (x - x) / zero;
        k -= 54;
        x *= two54;
        GET_HIGH_WORD(hx, x);
    }
    if (hx >= 0x7ff00000)
        return x + x; // infinite or not a number
    k += (hx >> 20) - 1023;
    i = ((u32)k & 0x80000000) >> 31; // 1 if k is negative
    hx = (hx & 0x000fffff) | ((0x3ff - i) << 20);
    y = (double)(k + i);
    SET_HIGH_WORD(x, hx);
    z = y * log10_2lo + ivln10 * log(x);
    return z + y * log10_2hi;
}

}
