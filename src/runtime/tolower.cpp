// The small letter for a capital; any other character as it is.
// After newlib, written anew. Its license: licenses/newlib.txt

#include "newlib.h"

extern "C" {

int tolower(int character)
{
    return (lbl_80043870 + 1)[character] & CTYPE_UPPER ? character + ('a' - 'A') : character;
}

}
