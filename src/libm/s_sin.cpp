// sin: takes away quarter turns until at most an eighth is left, then uses the sine or cosine of that.

#include "fdlibm.h"

extern "C" {

double sin(double x)
{
    double y[2], z = 0.0;
    int n, ix;

    GET_HIGH_WORD(ix, x);

    ix &= 0x7fffffff;
    if (ix <= 0x3fe921fb) // |x| <= pi/4
        return fn_7F62B080(x, z, 0);
    else if (ix >= 0x7ff00000) // infinite or not a number
        return x - x;
    else {
        n = fn_7F62B12C(x, y);
        switch (n & 3) {
        case 0:
            return fn_7F62B080(y[0], y[1], 1);
        case 1:
            return fn_7F62AF8C(y[0], y[1]);
        case 2:
            return -fn_7F62B080(y[0], y[1], 1);
        default:
            return -fn_7F62AF8C(y[0], y[1]);
        }
    }
}

}
