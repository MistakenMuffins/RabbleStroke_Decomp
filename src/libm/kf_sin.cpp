// __kernel_sinf: the sine up to pi/4, from a polynomial in x * x. y is the end of x; iy is 0 if there is none.

#include "fdlibm.h"

extern "C" {

static const float half = 5.0000000000e-01f;
static const float S1 = -1.6666667163e-01f;
static const float S2 = 8.3333337680e-03f;
static const float S3 = -1.9841270114e-04f;
static const float S4 = 2.7557314297e-06f;
static const float S5 = -2.5050759689e-08f;
static const float S6 = 1.5896910177e-10f;

float fn_7F62B57C(float x, float y, int iy)
{
    float z, r, v;
    int ix;

    GET_FLOAT_WORD(ix, x);
    ix &= 0x7fffffff;
    if (ix < 0x32000000) { // |x| < 2^-27
        if ((int)x == 0)
            return x;
    }
    z = x * x;
    v = z * x;
    r = S2 + z * (S3 + z * (S4 + z * (S5 + z * S6)));
    if (iy == 0)
        return x + v * (S1 + z * r);
    else
        return x - ((z * (half * y - v * r) - y) - v * S1);
}

}
