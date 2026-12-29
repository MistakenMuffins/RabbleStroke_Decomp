// floorf: clears the bits of the fraction, after one more for negative numbers.

#include "fdlibm.h"

extern "C" {

static const float huge = 1.0e30f;

float fn_7F62CD1C(float x)
{
    int i0, j0;
    u32 i;

    GET_FLOAT_WORD(i0, x);
    j0 = ((i0 >> 23) & 0xff) - 0x7f;
    if (j0 < 23) {
        if (j0 < 0) { // |x| < 1
            if (huge + x > 0.0f) {
                if (i0 >= 0)
                    i0 = 0;
                else if ((i0 & 0x7fffffff) != 0)
                    i0 = 0xbf800000; // -1
            }
        } else {
            i = (0x007fffff) >> j0; // the bits behind the point
            if ((i0 & i) == 0)
                return x;
            if (huge + x > 0.0f) {
                if (i0 < 0)
                    i0 += (0x00800000) >> j0;
                i0 &= (~i);
            }
        }
    } else {
        if (j0 == 0x80)
            return x + x; // infinite or not a number
        else
            return x;
    }
    SET_FLOAT_WORD(x, i0);
    return x;
}

}
