// Writes a text with arguments to the standard output.
// After newlib, written anew. Its license: licenses/newlib.txt

#include "newlib.h"

extern "C" {

int vprintf(const char *format, va_list arguments)
{
    return fn_8001A1C0(lbl_800A1348->_stdout, format, arguments);
}

}
