// Whether x is a number and not infinite.

#include "fdlibm.h"

extern "C" {

int fn_7F62ABF4(double x)
{
    int hx;
    GET_HIGH_WORD(hx, x);
    return (int)((u32)((hx & 0x7fffffff) - 0x7ff00000) >> 31);
}

}
