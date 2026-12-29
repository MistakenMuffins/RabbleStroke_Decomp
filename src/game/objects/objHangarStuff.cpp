
class type_info;
#pragma implementation "OBJhangarDecoration"

#include "globals.h"
#include "level_data/level_data.h"
#include "levels/level.h"
#include "objects/object.h"
#include "vehicles/hangar_craft.h"

// Whether something in the hangar is there: the ships at the two places that its level data names decide it.
int RS_hangarDecorationIsThere(OBJhangarDecoration *decoration)
{
    int is_there = 1;

    if (decoration->flags & OBJECT_NEW) {
        for (unsigned int i = 0; i < 2; i++) {
            unsigned int handle;
            if (i == 0)
                handle = decoration->l3d_decoration->places[0];
            else
                handle = decoration->l3d_decoration->places[1];

            L3DhangarCraft *l3d_craft = (L3DhangarCraft *)RS_l3dFromHandle(handle);
            if (!l3d_craft)
                continue;

            switch (decoration->l3d_decoration->condition) {
            case HANGAR_SHOW_ALWAYS:
                is_there = 1;
                break;
            case HANGAR_SHOW_THERE:
                if (!RS_hangarCraftIsThere(l3d_craft, 1))
                    is_there = 0;
                break;
            case HANGAR_SHOW_FLYABLE:
                if (!RS_hangarCraftIsFlyable(l3d_craft, 1))
                    is_there = 0;
                break;
            case HANGAR_SHOW_NOT_FLYABLE:
                if (!RS_hangarCraftIsThere(l3d_craft, 1) || RS_hangarCraftIsFlyable(l3d_craft, 1))
                    is_there = 0;
                break;
            case HANGAR_SHOW_NOT_THERE:
                if (RS_hangarCraftIsThere(l3d_craft, 1))
                    is_there = 0;
                break;
            case HANGAR_SHOW_NEVER_FLYABLE:
                if (RS_hangarCraftIsFlyable(l3d_craft, 1))
                    is_there = 0;
                break;
            }
        }
    }
    return is_there;
}

OBJhangarDecoration *OBJhangarDecoration::RS_create(int type)
{
    return new OBJhangarDecoration(type);
}

void OBJhangarDecoration::RS_delete()
{
    OBJsimple::RS_free();
    delete this;
}

// Sets up something that stands in the hangar. It can be walked on, and it gets the shadows of others if the level data does not say
// otherwise.
void OBJhangarDecoration::RS_init(L3Dobject *l3d_obj)
{
    L3DhangarDecoration *l3d_decoration = static_cast<L3DhangarDecoration *>(l3d_obj);

    this->l3d_decoration = l3d_decoration;
    RS_simpleObjectInit(this, l3d_decoration);
    if (!(current_game->flags & GAME_NO_SHADOWS_ON_DECORATIONS)) {
        if (!this->l3d_decoration->unk_5c) {
            RS_objectAddDrawFlags(this, SHADOW_FAR_DETAIL | SHADOW_ONLY_ON_GROUND | SHADOW_ON_OBJECTS, 0);
            RS_objectAddType(this, GRP_FX_SHADOW_RECEIVER);
        }
    } else {
        RS_objectClearDrawFlags(this, SHADOW_ALL, 0);
    }
    if (!RS_objectHasType(this, GRP_WALKABLE))
        RS_objectAddType(this, GRP_WALKABLE);
}

int OBJhangarDecoration::RS_handleMessage(Message *)
{
    return -1;
}

// Updates something in the hangar that is there only with certain ships: it goes away when they don't fit.
void OBJhangarDecoration::RS_update()
{
    if (!RS_hangarDecorationIsThere(this))
        RS_objectRemove(this);
}
