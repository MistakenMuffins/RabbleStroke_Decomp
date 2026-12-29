// expf: e^x = 2^k * e^r, where r is less than half of ln 2. e^r comes from a fraction with a polynomial in r * r.

#include "fdlibm.h"

extern "C" {

static const float one = 1.0f;
static const float halF[2] = { 0.5f, -0.5f };
static const float huge = 1.0e+30f;
static const float twom100 = 7.8886090522e-31f; // 2^-100
static const float o_threshold = 8.8721679688e+01f; // above it the result is too large
static const float u_threshold = -1.0397208405e+02f; // below it the result is 0
static const float ln2HI[2] = { 6.9313812256e-01f, -6.9313812256e-01f };
static const float ln2LO[2] = { 9.0580006145e-06f, -9.0580006145e-06f };
static const float invln2 = 1.4426950216e+00f;
static const float P1 = 1.6666667163e-01f;
static const float P2 = -2.7777778450e-03f;
static const float P3 = 6.6137559770e-05f;
static const float P4 = -1.6533901999e-06f;
static const float P5 = 4.1381369442e-08f;

float expf(float x)
{
    float y, hi, lo, c, t;
    int k, xsb;
    u32 hx;

    GET_FLOAT_WORD(hx, x);
    xsb = (hx >> 31) & 1; // sign of x
    hx &= 0x7fffffff;

    if (hx >= 0x42b17218) { // |x| >= 88.722
        if (hx > 0x7f800000)
            return x + x; // not a number
        if (hx == 0x7f800000)
            return (xsb == 0) ? x : 0.0f; // infinite
        if (x > o_threshold)
            return huge * huge;
        if (x < u_threshold)
            return twom100 * twom100;
    }

    if (hx > 0x3eb17218) { // |x| > 0.5 ln 2
        if (hx < 0x3F851592) { // and |x| < 1.5 ln 2
            hi = x - ln2HI[xsb];
            lo = ln2LO[xsb];
            k = 1 - xsb - xsb;
        } else {
            k = (int)(invln2 * x + halF[xsb]);
            t = k;
            hi = x - t * ln2HI[0];
            lo = t * ln2LO[0];
        }
        x = hi - lo;
    } else if (hx < 0x31800000) { // |x| < 2^-28
        if (huge + x > one)
            return one + x;
    } else {
        k = 0;
    }

    t = x * x;
    c = x - t * (P1 + t * (P2 + t * (P3 + t * (P4 + t * P5))));
    if (k == 0)
        return one - ((x * c) / (c - 2.0f) - x);
    else
        y = one - ((lo - (x * c) / (2.0f - c)) - hi);
    if (k >= -125) {
        u32 hy;
        GET_FLOAT_WORD(hy, y);
        SET_FLOAT_WORD(y, hy + (k << 23)); // y * 2^k
        return y;
    } else {
        u32 hy;
        GET_FLOAT_WORD(hy, y);
        SET_FLOAT_WORD(y, hy + ((k + 100) << 23));
        return y * twom100;
    }
}

}
