// logf: x = 2^k * (1 + f), with 1 + f between sqrt(2) / 2 and sqrt(2). The logarithm of 1 + f comes from a polynomial in s = f / (2 + f).

#include "fdlibm.h"

extern "C" {

static const float ln2_hi = 6.9313812256e-01f;
static const float ln2_lo = 9.0580006145e-06f;
static const float two25 = 3.355443200e+07f;
static const float Lg1 = 6.6666668653e-01f;
static const float Lg2 = 4.0000000596e-01f;
static const float Lg3 = 2.8571429849e-01f;
static const float Lg4 = 2.2222198546e-01f;
static const float Lg5 = 1.8183572590e-01f;
static const float Lg6 = 1.5313838422e-01f;
static const float Lg7 = 1.4798198640e-01f;
static const float zero = 0.0f;

float logf(float x)
{
    float hfsq, f, s, z, R, w, t1, t2, dk;
    int k, ix, i, j;

    GET_FLOAT_WORD(ix, x);

    k = 0;
    if (ix < 0x00800000) { // x < 2^-126
        if ((ix & 0x7fffffff) == 0)
            return -two25 / zero;
        if (ix < 0)
            return (x - x) / zero;
        k -= 25;
        x *= two25;
        GET_FLOAT_WORD(ix, x);
    }
    if (ix >= 0x7f800000)
        return x + x;
    k += (ix >> 23) - 127;
    ix &= 0x007fffff;
    i = (ix + (0x95f64 << 3)) & 0x800000;
    SET_FLOAT_WORD(x, ix | (i ^ 0x3f800000)); // x or x / 2
    k += (i >> 23);
    f = x - 1.0f;
    if ((0x007fffff & (15 + ix)) < 16) { // |f| < 2^-20
        if (f == zero) {
            if (k == 0)
                return zero;
            else {
                dk = (float)k;
                return dk * ln2_hi + dk * ln2_lo;
            }
        }
        R = f * f * (0.5f - 0.33333333333333333f * f);
        if (k == 0)
            return f - R;
        else {
            dk = (float)k;
            return dk * ln2_hi - ((R - dk * ln2_lo) - f);
        }
    }
    s = f / (2.0f + f);
    dk = (float)k;
    z = s * s;
    i = ix - (0x6147a << 3);
    w = z * z;
    j = (0x6b851 << 3) - ix;
    t1 = w * (Lg2 + w * (Lg4 + w * Lg6));
    t2 = z * (Lg1 + w * (Lg3 + w * (Lg5 + w * Lg7)));
    i |= j;
    R = t2 + t1;
    if (i > 0) {
        hfsq = 0.5f * f * f;
        if (k == 0)
            return f - (hfsq - s * (hfsq + R));
        else
            return dk * ln2_hi - ((hfsq - (s * (hfsq + R) + dk * ln2_lo)) - f);
    } else {
        if (k == 0)
            return f - s * (f - R);
        else
            return dk * ln2_hi - ((s * (f - R) - dk * ln2_lo) - f);
    }
}

}
