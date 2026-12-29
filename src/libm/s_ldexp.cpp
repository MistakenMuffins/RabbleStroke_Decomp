// ldexp: value * 2^exp. Sets errno if the result is too large or too small.

#include "fdlibm.h"

#define ERANGE 34

extern "C" {

double fn_7F629988(double value, int exp)
{
    if (!fn_7F62ABF4(value) || value == 0.0)
        return value;
    value = fn_7F62AC18(value, exp);
    if (!fn_7F62ABF4(value) || value == 0.0)
        *fn_800196CC() = ERANGE;
    return value;
}

}
