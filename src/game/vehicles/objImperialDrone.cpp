// The classes OBJimperialDroneAI and OBJimperialDrone.

class type_info;
#pragma implementation "OBJimperialDroneAI"
#pragma implementation "OBJimperialDrone"
#pragma implementation "WPNimperialDrone"
#pragma implementation "OBJcraftAI"

#include "audio/events.h"
#include "characters/character.h"
#include "globals.h"
#include "models/model.h"
#include "objects/object.h"

extern const NodeNames imperial_drone_node_names;
extern const LaserParams imperial_drone_laser_params;
extern const SalvoShotParams imperial_drone_salvo_params;
extern const float imperial_drone_aim_limit; // how far a shot turns towards its target
extern const int imperial_drone_muzzles[2]; // the muzzles: nodes of its model
extern const RocketShotParams imperial_drone_rocket_params;
extern const RocketHomingParams imperial_drone_homing_params;

// The version that all ships share.

template <class BASE, class WEAPONS>
OBJimperialDrone<BASE, WEAPONS>::OBJimperialDrone(int type) : BASE(type)
{
}

template OBJimperialDrone<OBJcraft, WPNimperialDrone>::OBJimperialDrone(int type);

inline void WPNimperialDrone::RS_setUpWeapons(R3Object *owner)
{
    RS_weaponsSetOwner(this, owner);

    WPNCtrlSalvoLaser &salvo = laser;
    WPNCtrlRocket &missiles = rocket;
    const float no_turning = 0.0f; // the turn_speed of rockets that fly straight

    RS_laserSalvoSetSettings(&salvo, &imperial_drone_laser_params, &imperial_drone_salvo_params, &imperial_drone_aim_limit);
    RS_laserSalvoSetMuzzles(&salvo, 2, imperial_drone_muzzles);
    salvo.weapon_type = WEAPON_ID_LASER;

    missiles.RS_setKind(&imperial_drone_rocket_params, &imperial_drone_homing_params);
    missiles.RS_setMuzzleNode(2);
    if (missiles.homing.turn_speed > no_turning)
        missiles.is_unguided = 0;
    missiles.flight_pattern = 2;
}

// Sets up a probe droid of the Empire: what all ships share, its laser and its rockets, and its sound.
template <> void ImperialDrone::RS_init()
{
    node_names = &imperial_drone_node_names;
    OBJcraft::RS_init();
    RS_setUpWeapons(this);
    RS_setSoundOn(1);
}

template struct OBJimperialDrone<OBJcraft, WPNimperialDrone>;
template struct OBJcraftAI<OBJimperialDroneAI, ImperialDrone, AIMOVE>;

// Updates the weapons of the imperial drone for one frame.
template <> void ImperialDrone::RS_update()
{
    RS_weaponsUpdate(*this);
}

// Starts an object's own effect for being hit, then does the shared part (RS_hitPlaySound).
template <> void ImperialDrone::RS_showHit(Message *message)
{
    RS_eventPlayFromHitAtObject(this, message, "VFX_imperialDroneHit");
    RS_hitPlaySound(message);
}

extern "C" {

int RS_imperialDroneDestroyed(R3Object *object, Message *message)
{
    RS_eventPlayFromHitAtObject(object, message, "VFX_imperialDroneXplo");
    RS_eventPlayFromHitAtObject(object, message, "imperial_drone_xplo");
    return 1;
}

void RS_imperialDroneSetEngineEffect(ImperialDrone *object, int is_on)
{
    if (is_on)
        RS_eventTurnOnAtObject(*object, "imperial_drone_engine");
    else
        RS_eventTurnOffAtObject(*object, "imperial_drone_engine");
}

}

// The sound of a shot of the imperial drone.
template <> void ImperialDrone::RS_playWeaponSound(int weapon, void *source, int)
{
    if (weapon == 0)
        RS_eventPlayAtPlace(source, "imperial_drone_laser");
    else
        RS_eventPlayAtPlace(source, "imperial_drone_missile");
}

// Sets up the AI of the imperial drone: as for all ships, and its weapon.
void OBJimperialDroneAI::RS_initFromLevel(L3Dobject *unk_record)
{
    RS_initCraftAI(unk_record);
    weapon.RS_set(this, 2, unk_record, 1);
    RS_addWeapon(&weapon);
    weapon.fire_flags |= AI_FIRE_NEEDS_VIEW;
    if (!(current_game->flags & 0x8000))
        RS_modelInstanceSetCounterScale(model_handle, 25.0f);
}

template <> void ImperialDrone::RS_free()
{
    RS_setSoundOn(0);
    RS_weaponsRelease(*this);
    OBJcraft::RS_free();
}
