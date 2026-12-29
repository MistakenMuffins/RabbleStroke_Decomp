// cbrtf: the cube root. A third of the exponent gives 5 bits of it, one step of an iteration the others.

#include "fdlibm.h"

extern "C" {

static const u32 B1 = 709958130; // (127 - 127.0 / 3 - 0.03306235651) * 2^23
static const u32 B2 = 642849266; // (127 - 24 - 127.0 / 3 - 0.03306235651) * 2^23

static const float C = 5.4285717010e-01f; // 19/35
static const float D = -7.0530611277e-01f; // -864/1225
static const float E = 1.4142856598e+00f; // 99/70
static const float F = 1.6071428061e+00f; // 45/28
static const float G = 3.5714286566e-01f; // 5/14

float cbrtf(float x)
{
    int hx;
    float r, s, t;
    u32 sign;
    u32 high;

    GET_FLOAT_WORD(hx, x);
    sign = hx & 0x80000000;
    hx ^= sign;
    if (hx >= 0x7f800000)
        return (x + x); // infinite or not a number
    if (hx == 0)
        return (x);

    SET_FLOAT_WORD(x, hx); // |x|
    if (hx < 0x00800000) { // smaller than normal numbers
        SET_FLOAT_WORD(t, 0x4b800000); // 2^24
        t *= x;
        GET_FLOAT_WORD(high, t);
        SET_FLOAT_WORD(t, high / 3 + B2);
    } else {
        SET_FLOAT_WORD(t, hx / 3 + B1);
    }

    r = t * t / x;
    s = C + r * t;
    t *= G + F / (s + E + D / s);

    // The sign again
    GET_FLOAT_WORD(high, t);
    SET_FLOAT_WORD(t, high | sign);
    return (t);
}

}
