// scalbn: x * 2^n, by changing the exponent.

#include "fdlibm.h"

extern "C" {

static const double two54 = 1.80143985094819840000e+16;
static const double twom54 = 5.55111512312578270212e-17; // 2^-54
static const double huge = 1.0e+300;
static const double tiny = 1.0e-300;

double fn_7F62AC18(double x, int n)
{
    int k, hx, lx;

    EXTRACT_WORDS(hx, lx, x);
    k = (hx & 0x7ff00000) >> 20; // exponent
    if (k == 0) { // 0, or smaller than normal numbers
        if ((lx | (hx & 0x7fffffff)) == 0)
            return x;
        x *= two54;
        GET_HIGH_WORD(hx, x);
        k = ((hx & 0x7ff00000) >> 20) - 54;
        if (n < -50000)
            return tiny * x;
    }
    if (k == 0x7ff)
        return x + x; // infinite or not a number
    k = k + n;
    if (k > 0x7fe)
        return huge * fn_7F62BB8C(huge, x); // too large
    if (k > 0) {
        SET_HIGH_WORD(x, (hx & 0x800fffff) | (k << 20));
        return x;
    }
    if (k <= -54) {
        if (n > 50000) // n + k was too large for an int
            return huge * fn_7F62BB8C(huge, x);
        else
            return tiny * fn_7F62BB8C(tiny, x); // too small
    }
    k += 54;
    SET_HIGH_WORD(x, (hx & 0x800fffff) | (k << 20));
    return x * twom54;
}

}
