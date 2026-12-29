// The square root of a float, one bit after the other with whole numbers.

#include "fdlibm.h"

extern "C" {

static const float one = 1.0f;
static const float tiny = 1.0e-30f;

float fn_7F62A690(float x)
{
    float z;
    u32 r;
    int ix, s, q, m, t, i;

    GET_FLOAT_WORD(ix, x);

    if ((ix & 0x7f800000) == 0x7f800000) // infinite or not a number
        return x * x + x;
    if (ix <= 0) {
        if ((ix & 0x7fffffff) == 0)
            return x; // +-0
        else if (ix < 0)
            return (x - x) / (x - x);
    }
    // The exponent
    m = (ix >> 23);
    if (m == 0) { // x is smaller than normal numbers
        for (i = 0; (ix & 0x00800000) == 0; i++)
            ix <<= 1;
        m -= i - 1;
    }
    m -= 127;
    ix = (ix & 0x007fffff) | 0x00800000;
    if (m & 1) // odd: double x to make it even
        ix += ix;
    m >>= 1;

    ix += ix;
    q = s = 0; // q is the root
    r = 0x01000000; // the bit that is tried

    while (r != 0) {
        t = s + r;
        if (t <= ix) {
            s = t + r;
            ix -= t;
            q += r;
        }
        ix += ix;
        r >>= 1;
    }

    // Something is left: round
    if (ix != 0) {
        z = one - tiny;
        if (z >= one) {
            z = one + tiny;
            if (z > one)
                q += 2;
            else
                q += (q & 1);
        }
    }
    ix = (q >> 1) + 0x3f000000;
    ix += (m << 23);
    SET_FLOAT_WORD(z, ix);
    return z;
}

}
