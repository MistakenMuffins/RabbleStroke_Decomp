// sinf: takes away quarter turns until at most an eighth is left, then uses the sine or cosine of that.

#include "fdlibm.h"

extern "C" {

float sinf(float x)
{
    float y[2], z = 0.0f;
    int n, ix;

    GET_FLOAT_WORD(ix, x);

    ix &= 0x7fffffff;
    if (ix <= 0x3f490fd8) // |x| <= pi/4
        return fn_7F62B57C(x, z, 0);
    else if (ix >= 0x7f800000) // infinite or not a number
        return x - x;
    else {
        n = fn_7F62B83C(x, y);
        switch (n & 3) {
        case 0:
            return fn_7F62B57C(y[0], y[1], 1);
        case 1:
            return fn_7F62B490(y[0], y[1]);
        case 2:
            return -fn_7F62B57C(y[0], y[1], 1);
        default:
            return -fn_7F62B490(y[0], y[1]);
        }
    }
}

}
