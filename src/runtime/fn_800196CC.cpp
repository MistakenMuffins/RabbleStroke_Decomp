// __errno: where the number of the last error is.
// After newlib, written anew. Its license: licenses/newlib.txt

#include "newlib.h"

extern "C" {

int *fn_800196CC()
{
    return &lbl_800A1348->_errno;
}

}
