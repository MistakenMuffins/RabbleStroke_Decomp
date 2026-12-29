// The C library's locale.
// After newlib, written anew. Its license: licenses/newlib.txt

#include "newlib.h"

extern "C" {

// How numbers are written: there is only the locale "C".
const lconv *_localeconv_r(_reent *) // UNUSED: the parameter
{
    return &lbl_80043724;
}

// How numbers are written.
const lconv *localeconv()
{
    return _localeconv_r(lbl_800A1348);
}

}
