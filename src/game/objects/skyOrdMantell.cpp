// The class SKYordMantellSpace.

class type_info;
#pragma implementation "SKYordMantellSpace"

#include "sky/sky.h"

void SKYordMantellSpace::RS_delete()
{
    RS_skyFree(this);
    delete this;
}
