// vsprintf: like sprintf (sprintf), for a function that has the list of values already.
// After newlib, written anew. Its license: licenses/newlib.txt

#include "newlib.h"
#include "stdlib.h"

extern "C" {

int vsprintf(char *result, const char *format, va_list arguments)
{
    int length;
    FILE file;

    file._flags = __SWR | __SSTR;
    file._bf._base = file._p = (unsigned char *)result;
    file._bf._size = file._w = INT_MAX; // no limit
    file._data = lbl_800A1348;
    length = fn_8001A1C0(&file, format, arguments);
    *file._p = 0;
    return length;
}

}
