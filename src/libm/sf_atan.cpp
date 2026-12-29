// atanf: brings x near one of four points whose arc tangent is known, and adds the polynomial for the rest.

#include "fdlibm.h"

extern "C" {

static const float atanhi[] = {
    4.6364760399e-01f, // atan(0.5)
    7.8539812565e-01f, // atan(1.0)
    9.8279368877e-01f, // atan(1.5)
    1.5707962513e+00f, // atan(infinite)
};

static const float atanlo[] = {
    5.0121582440e-09f,
    3.7748947079e-08f,
    3.4473217170e-08f,
    7.5497894159e-08f,
};

static const float aT[] = {
    3.3333334327e-01f,
    -2.0000000298e-01f,
    1.4285714924e-01f,
    -1.1111110449e-01f,
    9.0908870101e-02f,
    -7.6918758452e-02f,
    6.6610731184e-02f,
    -5.8335702866e-02f,
    4.9768779427e-02f,
    -3.6531571299e-02f,
    1.6285819933e-02f,
};

static const float one = 1.0f;
static const float huge = 1.0e30f;

float atanf(float x)
{
    float w, s1, s2, z;
    int ix, hx, id;

    GET_FLOAT_WORD(hx, x);
    ix = hx & 0x7fffffff;
    if (ix >= 0x50800000) { // |x| >= 2^34
        if (ix > 0x7f800000)
            return x + x; // not a number
        if (hx > 0)
            return atanhi[3] + atanlo[3];
        else
            return -atanhi[3] - atanlo[3];
    }
    if (ix < 0x3ee00000) { // |x| < 0.4375
        if (ix < 0x31000000) { // |x| < 2^-29
            if (huge + x > one)
                return x;
        }
        id = -1;
    } else {
        x = fn_7F62AA74(x);
        if (ix < 0x3f980000) { // |x| < 1.1875
            if (ix < 0x3f300000) { // |x| < 11/16
                id = 0;
                x = (2.0f * x - one) / (2.0f + x);
            } else {
                id = 1;
                x = (x - one) / (x + one);
            }
        } else {
            if (ix < 0x401c0000) { // |x| < 2.4375
                id = 2;
                x = (x - 1.5f) / (one + 1.5f * x);
            } else {
                id = 3;
                x = -1.0f / x;
            }
        }
    }
    z = x * x;
    w = z * z;
    s1 = z * (aT[0] + w * (aT[2] + w * (aT[4] + w * (aT[6] + w * (aT[8] + w * aT[10])))));
    s2 = w * (aT[1] + w * (aT[3] + w * (aT[5] + w * (aT[7] + w * aT[9]))));
    if (id < 0)
        return x - x * (s1 + s2);
    else {
        z = atanhi[id] - ((x * (s1 + s2) - atanlo[id]) - x);
        return (hx < 0) ? -z : z;
    }
}

}
