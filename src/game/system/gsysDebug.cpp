#include "models/model.h"
#include "stdlib.h"

extern "C" {

// Prints a message for the developers, like printf. Returns its length.
//
// BUG: the finished text goes to OSReport as a format, so that a % in it would be taken for a value that isn't there.
int RS_debugPrint(const char *format, ...)
{
    char text[512];
    va_list arguments;

    va_start(arguments, format);

    int length = vsprintf(text, format, arguments);
    int were_enabled = OSDisableInterrupts() != 0;

    va_end(arguments);
    OSReport(text);
    OSRestoreInterrupts(were_enabled);
    return length;
}

// Does nothing. main calls it once, while it sets up the console's parts.
void fn_7F200E74()
{
}

}
