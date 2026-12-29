
class type_info;
#pragma implementation "OBJdummy"

#include "characters/character.h"
#include "globals.h"

OBJdummy *OBJdummy::RS_create(int type)
{
    return new OBJdummy(type);
}

void OBJdummy::RS_delete()
{
    delete this;
}

// Sets up an OBJdummy, an object without a model of its own: only its AI.
int OBJdummy::RS_initFromLevel(L3Dobject *l3d_obj)
{
    RS_aiInit(l3d_obj, AI_SETS_SIDE, 0);
    model_handle = 0;
    return 1;
}

// Updates an OBJdummy for one frame: only its AI.
void OBJdummy::RS_update()
{
    RS_aiUpdate(frame_seconds);
}

void OBJdummy::RS_draw(int)
{
}
