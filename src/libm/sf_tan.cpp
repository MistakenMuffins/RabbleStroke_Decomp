// tanf: takes away quarter turns until at most an eighth is left. After an odd number of them the result is -1 / tan.

#include "fdlibm.h"

extern "C" {

float tanf(float x)
{
    float y[2], z = 0.0f;
    int n, ix;

    GET_FLOAT_WORD(ix, x);

    ix &= 0x7fffffff;
    if (ix <= 0x3f490fda) // |x| <= pi/4
        return fn_7F62B628(x, z, 1);
    else if (ix >= 0x7f800000) // infinite or not a number
        return x - x;
    else {
        n = fn_7F62B83C(x, y);
        return fn_7F62B628(y[0], y[1], 1 - ((n & 1) << 1)); // 1: n is even, -1: n is odd
    }
}

}
