
class type_info;
#pragma implementation "OBJDecomposeChild"

#include "characters/character.h"
#include "objects/decompose.h"
#include "objects/object.h"

OBJDecomposeChild *OBJDecomposeChild::RS_create(int type)
{
    return new OBJDecomposeChild(type);
}

// Sets up a piece of an object that breaks into pieces. Returns 0 if there is no model with that name.
int OBJDecomposeChild::RS_init(const char *model_name, int part)
{
    if (!RS_objectSetModelByName(this, model_name, 0, 0))
        return 0;
    this->part = part;
    RS_transformReset(&RS_changeTransform());
    RS_applyTransform();
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    RS_objectAddType(this, GRP_WALKABLE);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
    return 1;
}

// Releases what the object holds in model_handle, then deletes it.
void OBJDecomposeChild::RS_delete()
{
    if (model_handle)
        RS_modelInstanceRemove(model_handle);
    delete this;
}
