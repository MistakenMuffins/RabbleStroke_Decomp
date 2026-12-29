// atan2: the angle of the point (x, y), from -pi to pi. The arc tangent of |y/x|, moved to the right quarter of the circle by the signs.

#include "fdlibm.h"

extern "C" {

static const double tiny = 1.0e-300;
static const double zero = 0.0;
static const double pi_o_4 = 7.8539816339744827900E-01;
static const double pi_o_2 = 1.5707963267948965580E+00;
static const double pi = 3.1415926535897931160E+00;
static const double pi_lo = 1.2246467991473531772E-16; // the bits of pi behind those of `pi`

double atan2(double y, double x)
{
    double z;
    int k, m, hx, hy, ix, iy;
    u32 lx, ly;

    EXTRACT_WORDS(hx, lx, x);
    ix = hx & 0x7fffffff;
    EXTRACT_WORDS(hy, ly, y);
    iy = hy & 0x7fffffff;
    if (((ix | ((lx | -lx) >> 31)) > 0x7ff00000) || ((iy | ((ly | -ly) >> 31)) > 0x7ff00000)) // x or y is not a number
        return x + y;
    if (((hx - 0x3ff00000) | lx) == 0) // x = 1
        return atan(y);
    m = ((hy >> 31) & 1) | ((hx >> 30) & 2); // 2 * sign of x + sign of y

    if ((iy | ly) == 0) { // y = 0
        switch (m) {
        case 0:
        case 1:
            return y;
        case 2:
            return pi + tiny;
        case 3:
            return -pi - tiny;
        }
    }
    if ((ix | lx) == 0) // x = 0
        return (hy < 0) ? -pi_o_2 - tiny : pi_o_2 + tiny;

    if (ix == 0x7ff00000) { // x is infinite
        if (iy == 0x7ff00000) {
            switch (m) {
            case 0:
                return pi_o_4 + tiny;
            case 1:
                return -pi_o_4 - tiny;
            case 2:
                return 3.0 * pi_o_4 + tiny;
            case 3:
                return -3.0 * pi_o_4 - tiny;
            }
        } else {
            switch (m) {
            case 0:
                return zero;
            case 1:
                return -zero;
            case 2:
                return pi + tiny;
            case 3:
                return -pi - tiny;
            }
        }
    }
    if (iy == 0x7ff00000) // y is infinite
        return (hy < 0) ? -pi_o_2 - tiny : pi_o_2 + tiny;

    k = (iy - ix) >> 20;
    if (k > 60) // |y/x| > 2^60
        z = pi_o_2 + 0.5 * pi_lo;
    else if (hx < 0 && k < -60) // |y|/x < -2^60
        z = 0.0;
    else
        z = atan(fn_7F629738(y / x));
    switch (m) {
    case 0:
        return z;
    case 1: {
        u32 zh;
        GET_HIGH_WORD(zh, z);
        SET_HIGH_WORD(z, zh ^ 0x80000000);
        return z;
    }
    case 2:
        return pi - (z - pi_lo);
    default: // case 3
        return (z - pi_lo) - pi;
    }
}

}
