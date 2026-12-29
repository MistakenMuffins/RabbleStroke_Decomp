// scalbnf: x * 2^n, by changing the exponent.

#include "fdlibm.h"

extern "C" {

static const float two25 = 3.355443200e+07f;
static const float twom25 = 2.9802322388e-08f; // 2^-25
static const float huge = 1.0e+30f;
static const float tiny = 1.0e-30f;

float fn_7F62AD6C(float x, int n)
{
    int k, ix;

    GET_FLOAT_WORD(ix, x);
    k = (ix & 0x7f800000) >> 23; // exponent
    if (k == 0) { // 0, or smaller than normal numbers
        if ((ix & 0x7fffffff) == 0)
            return x;
        x *= two25;
        GET_FLOAT_WORD(ix, x);
        k = ((ix & 0x7f800000) >> 23) - 25;
        if (n < -50000)
            return tiny * x;
    }
    if (k == 0xff)
        return x + x; // infinite or not a number
    k = k + n;
    if (k > 0xfe)
        return huge * fn_7F62BBDC(huge, x); // too large
    if (k > 0) {
        SET_FLOAT_WORD(x, (ix & 0x807fffff) | (k << 23));
        return x;
    }
    if (k <= -25) {
        if (n > 50000) // n + k was too large for an int
            return huge * fn_7F62BBDC(huge, x);
        else
            return tiny * fn_7F62BBDC(tiny, x); // too small
    }
    k += 25;
    SET_FLOAT_WORD(x, (ix & 0x807fffff) | (k << 23));
    return x * twom25;
}

}
