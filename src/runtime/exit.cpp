// exit: ends the program. Calls the functions that wait for that, the newest first, then the one that closes the files.
// After newlib, written anew. Its license: licenses/newlib.txt

#include "newlib.h"

extern "C" {

void exit(int status)
{
    _atexit *part;
    int i;

    for (part = lbl_800A1348->_atexit; part; part = part->_next)
        for (i = part->_ind, i--; i >= 0; i--)
            (*part->_fns[i])();
    if (lbl_800A1348->__cleanup)
        (*lbl_800A1348->__cleanup)(lbl_800A1348);
    _exit(status);
}

}
