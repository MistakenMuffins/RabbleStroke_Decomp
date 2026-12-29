// sprintf: writes a text with values in it to memory.
// After newlib, written anew. Its license: licenses/newlib.txt

#include "newlib.h"
#include "stdlib.h"

extern "C" {

int sprintf(char *result, const char *format, ...)
{
    int length;
    va_list arguments;
    FILE file;

    file._flags = __SWR | __SSTR;
    file._bf._base = file._p = (unsigned char *)result;
    file._bf._size = file._w = INT_MAX; // no limit
    file._data = lbl_800A1348;
    va_start(arguments, format);
    length = fn_8001A1C0(&file, format, arguments);
    va_end(arguments);
    *file._p = 0;
    return length;
}

}
