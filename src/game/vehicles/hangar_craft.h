#ifndef HANGAR_CRAFT_H
#define HANGAR_CRAFT_H

// The ships that stand in the hangar.

#include "level_data/level_data.h"
#include "objects/object.h"

// How a ship sways in its place, or how fast, or how far.
struct HangarSway {
    float yaw;
    float pitch;
    float roll;
    float height;
};

// What all ships in the hangar have in common.
struct HangarCraft {
    int is_swaying;
    Transform start_transform; // where the ship is when it does not sway
    HangarSway phase; // from -1 to 1
    HangarSway speed; // how much is added to phase in a second
    HangarSway amount; // in degrees, and in metres for the height
    L3DhangarCraft *l3d_obj; // the level data that it was made from, or 0
    R3Object *object; // the ship itself, or 0
    int object_handle; // of its OBJcockpitPilot, which goes away with it, or -1

    HangarCraft() NAMED(HangarCraft__ctor);
    virtual ~HangarCraft();
    virtual void RS_setEnginesOn(int is_on); // tells the ship's engines

    void RS_setShip(L3DhangarCraft *l3d_craft, R3Object *ship)
    {
        object = ship;
        l3d_obj = l3d_craft;
    }

    // Updates the pilot, if he still exists.
    void RS_updatePilot()
    {
        if (object_handle != -1) {
            R3Object *pilot = RS_handleToObject(object_handle);
            if (pilot)
                pilot->RS_update();
            else
                object_handle = -1;
        }
    }
};

struct OBJhangarCraft : HangarCraft {
    virtual ~OBJhangarCraft();
};

// The empty place of a ship.
struct OBJhangarCraftPlaceholder : OBJsimple, HangarCraft {
    OBJhangarCraftPlaceholder(int type) : OBJsimple(type) {}
    virtual ~OBJhangarCraftPlaceholder() {}
    virtual void RS_init(L3Dobject *l3d_obj); // the ships have RS_hangarCraftInit for this
    virtual void RS_applyTransform();
    virtual void RS_delete();
    virtual void RS_update();
};

// A pilot in the cockpit of a ship in the hangar.
struct OBJcockpitPilot : R3Object {
    int ship_handle; // the ship that he sits in

    OBJcockpitPilot(int type) : R3Object(type) {}
    virtual void RS_delete();
    virtual void RS_update();
};

struct OBJaWingHangar : OBJaWing, OBJhangarCraft {
    OBJaWingHangar(int type) : OBJaWing(type) {}
    virtual const char *RS_getEngineNodeName();
    virtual void RS_applyTransform();
    static OBJaWingHangar *RS_create(int type) NAMED(OBJaWingHangar__RS_create);
    virtual void RS_delete();
    void RS_initFromLevel(L3DhangarCraft *l3d_craft) NAMED(OBJaWingHangar__RS_initFromLevel);
    virtual void RS_update();
};

struct OBJbWingHangar : OBJbWing, OBJhangarCraft {
    OBJbWingHangar(int type) NAMED(OBJbWingHangar__ctor);
    virtual const char *RS_getEngineNodeName();
    virtual void RS_applyTransform();
    static OBJbWingHangar *RS_create(int type) NAMED(OBJbWingHangar__RS_create);
    virtual void RS_delete();
    void RS_initFromLevel(L3DhangarCraft *l3d_craft) NAMED(OBJbWingHangar__RS_initFromLevel);
    virtual void RS_update();
};

struct OBJxWingHangar : OBJxWing, OBJhangarCraft {
    OBJxWingHangar(int type) : OBJxWing(type) {}
    virtual const char *RS_getEngineNodeName();
    virtual void RS_applyTransform();
    static OBJxWingHangar *RS_create(int type) NAMED(OBJxWingHangar__RS_create);
    virtual void RS_delete();
    void RS_initFromLevel(L3DhangarCraft *l3d_craft);
    virtual void RS_update();
};

struct OBJyWingHangar : OBJyWing, OBJhangarCraft {
    OBJyWingHangar(int type) : OBJyWing(type) {}
    virtual const char *RS_getEngineNodeName();
    virtual void RS_applyTransform();
    static OBJyWingHangar *RS_create(int type) NAMED(OBJyWingHangar__RS_create);
    virtual void RS_delete();
    void RS_initFromLevel(L3DhangarCraft *l3d_craft);
    virtual void RS_update();
};

struct OBJsnowSpeederHangar : OBJsnowSpeeder, OBJhangarCraft {
    OBJsnowSpeederHangar(int type) : OBJsnowSpeeder(type) {}
    virtual void RS_applyTransform();
    static OBJsnowSpeederHangar *RS_create(int type) NAMED(OBJsnowSpeederHangar__RS_create);
    virtual void RS_delete();
    void RS_initFromLevel(L3DhangarCraft *l3d_craft);
    virtual void RS_update();
};

struct OBJmilleniumFalconHangar : OBJmilleniumFalcon, OBJhangarCraft {
    OBJmilleniumFalconHangar(int type) : OBJmilleniumFalcon(type) {}
    virtual const char *RS_getEngineNodeName();
    virtual void RS_applyTransform();
    static OBJmilleniumFalconHangar *RS_create(int type) NAMED(OBJmilleniumFalconHangar__RS_create);
    virtual void RS_delete();
    void RS_initFromLevel(L3DhangarCraft *l3d_craft);
    virtual void RS_update();
};

struct OBJtieFighterHangar : OBJtieFighter, OBJhangarCraft {
    OBJtieFighterHangar(int type) : OBJtieFighter(type) {}
    static OBJtieFighterHangar *RS_create(int type) NAMED(OBJtieFighterHangar__RS_create);
    void RS_initFromLevel(L3DhangarCraft *l3d_craft);
    virtual void RS_setEnginesOn(int is_on);
    virtual void RS_applyTransform();
    virtual void RS_delete();
    virtual void RS_update();
};

struct OBJtieVaderHangar : OBJtieVader, OBJhangarCraft {
    OBJtieVaderHangar(int type) : OBJtieVader(type) {}
    void RS_initFromLevel(L3DhangarCraft *l3d_craft);
    virtual void RS_setEnginesOn(int is_on);
    virtual void RS_applyTransform();
    virtual void RS_delete();
    virtual void RS_update();
};

struct OBJtieBomberHangar : OBJtieBomber, OBJhangarCraft {
    OBJtieBomberHangar(int type) NAMED(OBJtieBomberHangar__ctor);
    void RS_initFromLevel(L3DhangarCraft *l3d_craft);
    virtual void RS_setEnginesOn(int is_on);
    virtual void RS_applyTransform();
    virtual void RS_delete();
    virtual void RS_update();
};

struct OBJtieHunterHangar : OBJtieHunter, OBJhangarCraft {
    OBJtieHunterHangar(int type) NAMED(OBJtieHunterHangar__ctor);
    void RS_initFromLevel(L3DhangarCraft *l3d_craft);
    virtual void RS_setEnginesOn(int is_on);
    virtual void RS_applyTransform();
    virtual void RS_delete();
    virtual void RS_update();
};

struct OBJjsfHangar : OBJjSF, OBJhangarCraft {
    OBJjsfHangar(int type) : OBJjSF(type) {}
    virtual void RS_applyTransform();
    virtual void RS_delete();
    void RS_initFromLevel(L3DhangarCraft *l3d_craft);
    virtual void RS_update();
};

struct OBJcloudCarHangar : OBJcloudCar, OBJhangarCraft {
    OBJcloudCarHangar(int type) : OBJcloudCar(type) {}
    virtual void RS_applyTransform();
    static OBJcloudCarHangar *RS_create(int type) NAMED(OBJcloudCarHangar__RS_create);
    virtual void RS_delete();
    void RS_initFromLevel(L3DhangarCraft *l3d_craft);
    virtual void RS_update();
};

struct OBJNSFHangar : OBJnSF, OBJhangarCraft {
    OBJNSFHangar(int type) : OBJnSF(type) {}
    virtual void RS_applyTransform();
    static OBJNSFHangar *RS_create(int type) NAMED(OBJNSFHangar__RS_create);
    virtual void RS_delete();
    void RS_initFromLevel(L3DhangarCraft *l3d_craft);
    virtual void RS_update();
};

struct OBJSlave1Hangar : OBJslave, OBJhangarCraft {
    OBJSlave1Hangar(int type) : OBJslave(type) {}
    virtual const char *RS_getEngineNodeName();
    virtual void RS_applyTransform();
    static OBJSlave1Hangar *RS_create(int type) NAMED(OBJSlave1Hangar__RS_create);
    virtual void RS_delete();
    void RS_initFromLevel(L3DhangarCraft *l3d_craft);
    virtual void RS_update();
};

struct OBJImperialShuttleHangar : OBJimperialShuttle, OBJhangarCraft {
    OBJImperialShuttleHangar(int type) : OBJimperialShuttle(type) {}
    virtual const char *RS_getEngineNodeName();
    virtual void RS_applyTransform();
    static OBJImperialShuttleHangar *RS_create(int type) NAMED(OBJImperialShuttleHangar__RS_create);
    virtual void RS_delete();
    void RS_initFromLevel(L3DhangarCraft *l3d_craft);
    virtual void RS_update();
};

struct OBJrudisCarHangar : OBJrudisCar, OBJhangarCraft {
    OBJrudisCarHangar(int type) : OBJrudisCar(type) {}
    virtual void RS_applyTransform();
    virtual void RS_delete();
    void RS_initFromLevel(L3DhangarCraft *l3d_craft);
    virtual void RS_update();
};

extern "C" {

void RS_hangarCraftUpdatePilot(HangarCraft &hangar); // moves the pilot in it for one frame
Transform *RS_craftGetPilotPlace(OBJcraft *ship, Transform *result, int pilot); // where a pilot of a ship sits; returns result, or 0
void RS_hangarCraftUpdateSway(HangarCraft &hangar, float frame_time); // moves the ship: it sways a little in its place

int RS_hangarCraftIsThere(const L3DhangarCraft *l3d_craft, int is_other_ok); // whether it stands there; is_other_ok: or else the one of its other_handle
int RS_hangarCraftIsFlyable(const L3DhangarCraft *l3d_craft, int is_other_ok); // whether that one can be flown
int RS_hangarCraftGetPlayerType(const L3Dobject *l3d_obj); // the PLAYER_TYPE of the craft that it is for; PLAYER_TYPE_COUNT: none
int RS_hangarShipGetPlayerType(unsigned int ship); // the PLAYER_TYPE of a HangarShip
void RS_hangarCraftStartSwaying(HangarCraft &hangar, int is_chosen); // lets the ship sway: a little, or more when it is the one that a player looks at
void RS_hangarCraftInitShared(HangarCraft &hangar, OBJcraft *craft, L3DhangarCraft *l3d_craft); // what is the same for all ships
int RS_hangarPlaceGetPlayerType(const L3DhangarPlace *place, int is_other); // the PLAYER_TYPE of the craft that stands there, or of its other_handle; PLAYER_TYPE_COUNT: none
HangarCraft *RS_hangarCraftFromLevelData(L3Dobject *l3d_craft); // the object that was made from this level data, or 0
void RS_hangarCraftShowPilot(HangarCraft *hangar, int is_visible); // puts a pilot into the ship, or takes him away again
void RS_hangarCraftGetReady(HangarCraft *hangar); // stops it swaying and turns its engines on
int RS_hangarDecorationIsThere(OBJhangarDecoration *decoration); // whether it is there, by the ships that its level data names
void RS_tieSetEngineEffect(OBJtieFighter *craft, int is_on); // these four turn its engine effect on or off
void RS_vaderTieSetEngineEffect(OBJtieVader *craft, int is_on);
void RS_tiebomberSetEngineEffect(OBJtieBomber *craft, int is_on);
void RS_tiehunterSetEngineEffect(OBJtieHunter *craft, int is_on);
int RS_hangarIsCraftShown(int craft); // whether the players have it (a PLAYER_TYPE)

}

inline int RS_getHangarCraft(const L3DhangarCraft *l3d_craft)
{
    if (l3d_craft->object_class == L3D_CLASS_HANGAR_CRAFT)
        return RS_hangarShipGetPlayerType(l3d_craft->ship);
    return 50; // PLAYER::PLAYER_TYPE_COUNT
}

// Whether a ship is there, without a look at the other one for the same place.
inline int RS_isShipThere(const L3DhangarCraft *l3d_craft)
{
    int is_there;

    if (l3d_craft->is_always_there)
        is_there = 1;
    else
        is_there = RS_hangarIsCraftShown(RS_hangarCraftGetPlayerType(l3d_craft)) != 0;
    return is_there != 0;
}

#endif
