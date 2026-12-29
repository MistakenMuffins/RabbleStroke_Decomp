#ifndef SELECT_CRAFT_H
#define SELECT_CRAFT_H

// What the players can choose in the craft selection.

#include "level_data/level_data.h"
#include "objects/multiplayer.h"
#include "player_craft/player_walker.h"

// The part that all of them share.
struct OBJcraftSelectCraft {
    float health_share; // of the player who left it: 1 is all of it
    int unk_4; // 3 at first
    PlayerSavedState state; // of that player
    R3Object *object; // the craft itself
    int unk_d0; // PLAYER_TYPE_COUNT at first
    L3Dobject *l3d_obj; // the craft that is shown, or the one that is loading
    unsigned char unk_d8; // 1 at first
    unsigned char unk_d9;
    unsigned char unk_da;
    unsigned char is_loading;
    unsigned char needs_setup; // 1 at first
    unsigned char unk_dd[0xe0 - 0xdd];
    int unk_e0;

    OBJcraftSelectCraft(R3Object *object)
    {
        needs_setup = 1;
        this->object = object;
        is_loading = 0;
        l3d_obj = 0;
    }
    virtual ~OBJcraftSelectCraft();
    virtual int RS_getType(); // the PLAYER::PLAYER_TYPE of what it is
    int RS_updateLoading(L3Dobject *l3d_obj) NAMED(OBJcraftSelectCraft__RS_updateLoading); // loads the craft's model; 0 for l3d_obj: the current one
    int RS_putAtPlace(L3Dobject *l3d_obj) NAMED(OBJcraftSelectCraft__RS_putAtPlace); // places the object as l3d_obj says
    static int RS_loadOpkg(int object_class, int is_async) NAMED(OBJcraftSelectCraft__RS_loadOpkg); // loads the models for an object class if they are not there yet
    static int RS_load(L3Dobject *l3d_obj) NAMED(OBJcraftSelectCraft__RS_load); // gets the level data of a craft ready for its object
    static int RS_loadResources(L3Dobject *unk_r3) NAMED(OBJcraftSelectCraft__RS_loadResources); // loads the models of what the players start as
};

struct OBJcraftSelectCraftAWing : OBJaWing, OBJcraftSelectCraft {
    OBJcraftSelectCraftAWing(int type) : OBJaWing(type), OBJcraftSelectCraft(this) {}
    virtual int RS_getType();
    virtual void RS_delete();
    void RS_initFromLevel(L3Dobject *l3d_obj) NAMED(OBJcraftSelectCraftAWing__RS_initFromLevel);
    virtual void RS_update();
};

struct OBJcraftSelectCraftBWing : OBJbWing, OBJcraftSelectCraft {
    OBJcraftSelectCraftBWing(int type) NAMED(OBJcraftSelectCraftBWing__ctor);
    virtual int RS_getType();
    virtual void RS_delete();
    void RS_initFromLevel(L3Dobject *l3d_obj) NAMED(OBJcraftSelectCraftBWing__RS_initFromLevel);
    virtual void RS_update();
};

struct OBJcraftSelectCraftJSF : OBJjSF, OBJcraftSelectCraft {
    OBJcraftSelectCraftJSF(int type) : OBJjSF(type), OBJcraftSelectCraft(this) {}
    virtual int RS_getType();
    virtual void RS_delete();
    void RS_initFromLevel(L3Dobject *l3d_obj) NAMED(OBJcraftSelectCraftJSF__RS_initFromLevel);
    virtual void RS_update();
};

struct OBJcraftSelectCraftNSF : OBJnSF, OBJcraftSelectCraft {
    OBJcraftSelectCraftNSF(int type) : OBJnSF(type), OBJcraftSelectCraft(this) {}
    virtual int RS_getType();
    virtual void RS_delete();
    void RS_initFromLevel(L3Dobject *l3d_obj) NAMED(OBJcraftSelectCraftNSF__RS_initFromLevel);
    virtual void RS_update();
};

struct OBJcraftSelectCraftXWing : OBJxWing, OBJcraftSelectCraft {
    OBJcraftSelectCraftXWing(int type) : OBJxWing(type), OBJcraftSelectCraft(this) {}
    virtual int RS_getType();
    virtual void RS_delete();
    void RS_initFromLevel(L3Dobject *l3d_obj) NAMED(OBJcraftSelectCraftXWing__RS_initFromLevel);
    virtual void RS_update();
};

struct OBJcraftSelectCraftYWing : OBJyWing, OBJcraftSelectCraft {
    OBJcraftSelectCraftYWing(int type) : OBJyWing(type), OBJcraftSelectCraft(this) {}
    virtual int RS_getType();
    virtual void RS_delete();
    void RS_initFromLevel(L3Dobject *l3d_obj) NAMED(OBJcraftSelectCraftYWing__RS_initFromLevel);
    virtual void RS_update();
};

struct OBJcraftSelectCraftSnowspeeder : OBJsnowSpeeder, OBJcraftSelectCraft {
    OBJcraftSelectCraftSnowspeeder(int type) : OBJsnowSpeeder(type), OBJcraftSelectCraft(this) {}
    virtual int RS_getType();
    virtual void RS_delete();
    void RS_initFromLevel(L3Dobject *l3d_obj) NAMED(OBJcraftSelectCraftSnowspeeder__RS_initFromLevel);
    virtual void RS_update();
};

struct OBJcraftSelectCraftCloudcar : OBJcloudCar, OBJcraftSelectCraft {
    OBJcraftSelectCraftCloudcar(int type) : OBJcloudCar(type), OBJcraftSelectCraft(this) {}
    virtual int RS_getType();
    virtual void RS_delete();
    void RS_initFromLevel(L3Dobject *l3d_obj) NAMED(OBJcraftSelectCraftCloudcar__RS_initFromLevel);
    virtual void RS_update();
};

struct OBJcraftSelectCraftTieFighter : OBJtieFighter, OBJcraftSelectCraft {
    OBJcraftSelectCraftTieFighter(int type) : OBJtieFighter(type), OBJcraftSelectCraft(this) {}
    virtual int RS_getType();
    void RS_initFromLevel(L3Dobject *l3d_obj) NAMED(OBJcraftSelectCraftTieFighter__RS_initFromLevel);
    virtual void RS_delete();
    virtual void RS_update();
};

struct OBJcraftSelectCraftTieHunter : OBJtieHunter, OBJcraftSelectCraft {
    OBJcraftSelectCraftTieHunter(int type) NAMED(OBJcraftSelectCraftTieHunter__ctor);
    virtual int RS_getType();
    void RS_initFromLevel(L3Dobject *l3d_obj) NAMED(OBJcraftSelectCraftTieHunter__RS_initFromLevel);
    virtual void RS_delete();
    virtual void RS_update();
};

struct OBJcraftSelectCraftATPT : OBJaTPT, OBJcraftSelectCraft {
    OBJcraftSelectCraftATPT(int type) NAMED(OBJcraftSelectCraftATPT__ctor);
    virtual int RS_getType();
    virtual void RS_delete();
    void RS_initFromLevel(L3Dobject *l3d_obj) NAMED(OBJcraftSelectCraftATPT__RS_initFromLevel);
    virtual void RS_update();
};

struct OBJcraftSelectCraftATST : OBJaTST, OBJcraftSelectCraft {
    OBJcraftSelectCraftATST(int type) : OBJaTST(type), OBJcraftSelectCraft(this) {}
    virtual int RS_getType();
    virtual void RS_delete();
    void RS_initFromLevel(L3Dobject *l3d_obj) NAMED(OBJcraftSelectCraftATST__RS_initFromLevel);
    virtual void RS_update();
};

struct OBJcraftSelectCraftShuttle : OBJimperialShuttle, OBJcraftSelectCraft {
    OBJcraftSelectCraftShuttle(int type) : OBJimperialShuttle(type), OBJcraftSelectCraft(this) {}
    virtual void RS_delete();
    void RS_initFromLevel(L3Dobject *l3d_obj) NAMED(OBJcraftSelectCraftShuttle__RS_initFromLevel);
    virtual void RS_update();
    virtual int RS_getType();
};

struct OBJcraftSelectCraftTaunTaun : OBJtaunTaunCharacter, OBJcraftSelectCraft {
    OBJcraftSelectCraftTaunTaun(int type) : OBJtaunTaunCharacter(type), OBJcraftSelectCraft(this) {}
    virtual int RS_getType();
    virtual void RS_delete();
    void RS_initFromLevel(L3Dobject *l3d_obj) NAMED(OBJcraftSelectCraftTaunTaun__RS_initFromLevel);
    virtual void RS_update();
};

struct OBJcraftSelectCraftTripod : R3Object, OBJcraftSelectCraft {
    OBJcraftSelectCraftTripod(int type) : R3Object(type), OBJcraftSelectCraft(this) {}
    virtual int RS_getType();
    virtual void RS_delete();
    virtual void RS_update();
};

struct OBJcraftSelectCraftCharacter : R3Object, OBJcraftSelectCraft {
    OBJcraftSelectCraftCharacter(int type) : R3Object(type), OBJcraftSelectCraft(this) {}
    virtual void RS_delete();
    void RS_initFromLevel(L3Dobject *l3d_obj) NAMED(OBJcraftSelectCraftCharacter__RS_initFromLevel);
    virtual void RS_update();
    virtual int RS_getType();
};

// What OBJcraftSelectCraft::RS_updateLoading returns.
enum { CRAFT_SHOWN = 0, CRAFT_LOADING = 1, CRAFT_LOADED = 2 };

extern "C" {

// How large a craft is: what fits a place for an old craft.
struct CraftSize {
    int type; // a PLAYER::PLAYER_TYPE; PLAYER_TYPE_COUNT ends the list
    unsigned char size; // from 0 to 3
};

extern const CraftSize craft_sizes[];

int RS_craftSelectFreeModels(L3Dobject *); // frees all models of the craft selection
void RS_craftSelectInitSymbol(OBJcraftSelect *select); // gives a symbol its first values
OBJcraftSelectCraft *RS_craftSelectGetCraft(OBJcraftSelectAI *select); // the craft that is there, or 0
int RS_craftSelectGetClass(int type); // the object class for a PLAYER::PLAYER_TYPE, or L3D_CLASS_COUNT
int RS_l3dSelectCharacterGetType(const L3DselectCharacter *l3d_obj); // the PLAYER::PLAYER_TYPE of a character
// Takes the craft that is there away, and puts another one there: the type is a PLAYER::PLAYER_TYPE. With a place the new craft goes there,
// and the place to where the craft was. Returns the new craft, or 0.
OBJcraftSelectCraft *RS_craftSelectReplaceCraft(OBJcraftSelectCraft *select, int type, L3DcraftPlace *place);
// Makes a copy of the level data of a handle, and an object from that. It is where the first one is as seen from old_place, but from
// new_place. Returns the number of the copy, or 0.
int RS_l3dCopyToPlace(unsigned int handle, const Transform *old_place, const Transform *new_place);

}

inline PLAYER *OBJcraftSelectAI::RS_getPlayer()
{
    return player_manager->RS_getPlayer(slots[slot].player);
}

inline int RS_craftSelectSetModel(OBJcraftSelect *select, const char *model_name, int unk_r5, int unk_r6)
{
    RS_objectSetModelByName(select, model_name, unk_r5, unk_r6);
    if (select->model_handle)
        RS_modelInstanceUseDisplayList(select->model_handle);
    return select->model_handle ? 1 : 0;
}

inline void RS_craftSelectInit(OBJcraftSelect *select)
{
    select->is_change = 1;
    select->symbol_colors = 0;
    for (unsigned int i = 0; i < 2; i++) {
        select->opacity[i] = 1.0f;
        select->symbol_angle[i] = 0.0f;
    }
    if (current_game->has_no_landscape) {
        select->symbol_size = 1.0f;
        select->far_distance = 300.0f;
        select->near_distance = 150.0f;
        select->far_growth = 1.0f;
        select->far_height = 27.5f;
    } else {
        // BUG: far_growth is left as it is.
        select->symbol_size = 0.25f;
        select->far_distance = 100.0f;
        select->near_distance = 50.0f;
        select->far_height = 20.0f;
    }
}

// Takes it off the list of what was made from its level data.
inline void RS_craftSelectForget(OBJcraftSelectCraft &select)
{
    RS_l3dRemoveObject(select.l3d_obj, select.object->handle);
    if (select.l3d_obj->number >> 15)
        RS_l3dOnObjectRemoved(select.l3d_obj);
}

#endif
