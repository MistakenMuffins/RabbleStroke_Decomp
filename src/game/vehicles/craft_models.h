#ifndef CRAFT_MODELS_H
#define CRAFT_MODELS_H

// How the models for the craft selection are loaded.

#include "cutscene/cutscene.h"
#include "levels/level.h"
#include "main/license_screen.h"
#include "models/model.h"
#include "vehicles/select_craft.h"

// The models that a craft or a character of the craft selection needs, in the order of the list below.
struct CraftSelectModel {
    int type; // a PLAYER::PLAYER_TYPE; PLAYER_TYPE_COUNT ends the list
    u16 object_class; // of what is shown for it
    const char *file; // or 0, if it needs none
    const char *name; // of the group of models that is made from the file
};

// What was left at a place that has a name, for the next time that the level is played.
struct RememberedCraft {
    char name[64]; // of the level data
    u16 object_class;
};

enum { REMEMBERED_CRAFT_COUNT = 4 };

extern "C" {

extern RememberedCraft remembered_crafts[];
extern int remembered_craft_count; // how many of them there are
extern const CraftSelectModel craft_select_models[];

int RS_craftSelectIsLoaded(int object_class); // whether they are there
}

// Where the models for an object class are in craft_select_models, or the end of it.
inline int RS_craftModelFind(int object_class)
{
    int i = 0;

    while (craft_select_models[i].object_class != L3D_CLASS_COUNT && craft_select_models[i].object_class != object_class)
        i++;
    return i;
}

inline int RS_craftModelIsLoaded(u16 object_class)
{
    int i = RS_craftModelFind(object_class);

    if (!craft_select_models[i].file)
        return 1;
    return RS_modelIsLoaded(RS_l3dGetClassModelName(object_class));
}

inline int RS_craftModelGetClass(int type)
{
    // All of Luke, Han and Wedge have one model.
    switch (type) {
    case PLAYER::PLAYER_TYPE_LUKE_SNOW_SPEEDER:
    case PLAYER::PLAYER_TYPE_LUKE_ENDOR:
    case PLAYER::PLAYER_TYPE_LUKE_STORM_TROOPER:
    case PLAYER::PLAYER_TYPE_LUKE_ENDOR_JEDI:
    case PLAYER::PLAYER_TYPE_LUKE_FARMBOY:
    case PLAYER::PLAYER_TYPE_LUKE_YAVIN:
    case PLAYER::PLAYER_TYPE_LUKE_DANTOOINE:
    case PLAYER::PLAYER_TYPE_LUKE_DAGOBAH:
    case PLAYER::PLAYER_TYPE_LUKE_JEDI:
    case PLAYER::PLAYER_TYPE_LUKE_RALLTIIR:
    case PLAYER::PLAYER_TYPE_HAN_ENDOR:
    case PLAYER::PLAYER_TYPE_WEDGE:
        type = PLAYER::PLAYER_TYPE_LUKE_SNOW_SPEEDER;
        break;
    }

    int i = 0;
    while (craft_select_models[i].type != PLAYER::PLAYER_TYPE_COUNT && craft_select_models[i].type != type)
        i++;
    return craft_select_models[i].object_class;
}

// If its level data has a name, a craft is remembered.
inline void RS_craftRemember(OBJcraftSelectCraft &select)
{
    if (select.l3d_obj->name) {
        for (int i = 0; i < remembered_craft_count; i++) {
            if (RS_stringCompareNoCase(remembered_crafts[i].name, select.l3d_obj->name) == 0) {
                remembered_crafts[i].object_class = select.l3d_obj->object_class;
                return;
            }
        }
        if (remembered_craft_count < REMEMBERED_CRAFT_COUNT) {
            RS_gsysStrcpy(remembered_crafts[remembered_craft_count].name, select.l3d_obj->name);
            remembered_crafts[remembered_craft_count].object_class = select.l3d_obj->object_class;
            remembered_craft_count++;
        }
    }
}

#endif
