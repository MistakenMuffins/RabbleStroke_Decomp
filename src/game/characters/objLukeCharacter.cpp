// Luke Skywalker: OBJlukeCharacterIK is what all his versions share, and in other clothes he is one of the classes made from it. The riders sit on a bike, and
// Wedge is one of these versions, too. OBJLukeWeapons are his weapons.

class type_info;
#pragma implementation "OBJlukeDantooineRiderCharacterIK"
#pragma implementation "OBJLukeWeapons"
#pragma implementation "OBJlukeCharacterIK"
#pragma implementation "OBJlukeEndorJediRiderCharacterIK"
#pragma implementation "OBJLukeLaser"
#pragma implementation "OBJlukeDantooineCharacterIK"
#pragma implementation "OBJlukeDagobahCharacterIK"
#pragma implementation "OBJlukeEndorJediCharacterIK"
#pragma implementation "OBJlukeFarmboyCharacterIK"
#pragma implementation "OBJlukeFarmboyRegBeltCharacterIK"
#pragma implementation "OBJlukeFarmboyRiderCharacterIK"
#pragma implementation "OBJlukeJediCharacterIK"
#pragma implementation "OBJlukeSnowSpeederCharacterIK"
#pragma implementation "OBJlukeStormTrooperNHCharacterIK"
#pragma implementation "OBJlukeStormTrooperCharacterIK"
#pragma implementation "OBJlukeYavinCharacterIK"
#pragma implementation "OBJlukeEndorCharacterIK"
#pragma implementation "OBJlukeRalltiirCharacterIK"
#pragma implementation "OBJlukePilotCharacterIK"
#pragma implementation "OBJwedgeCharacterIK"

#include "audio/events.h"
#include "characters/character.h"
#include "objects/object.h"
#include "objects/object_search.h"
#include "player/player_rider.h"
#include "weapons/weapon.h"

extern const LaserParams luke_laser_params;
extern const LaserShotParams luke_laser_shot_params;
extern const float luke_laser_aim_limit;
extern const GrenadeShotParams luke_grenade_shot_params;
extern const char *const luke_speeder_bike_animation_names[];
extern const char *const luke_swoop_bike_animation_names[];

template <class CHARACTER, class WEAPONS>
OBJlukeCharacterIK<CHARACTER, WEAPONS>::OBJlukeCharacterIK(int type) : CHARACTER(type)
{
}

template OBJlukeCharacterIK<OBJcharacterType2, OBJLukeWeapons>::OBJlukeCharacterIK(int type);

template struct OBJlukeDantooineRiderCharacterIK<OBJlukeEndorJediRiderCharacterIK<LukeCharacter> >;
template struct OBJlukeCharacterIK<OBJcharacterType2, OBJLukeWeapons>;
template struct OBJlukeEndorJediRiderCharacterIK<LukeCharacter>;

void OBJLukeLaser::RS_setOwner(R3Object *owner)
{
    RS_laserSetOwner(this, owner);
    RS_resetSettings(0);
}

void OBJLukeLaser::RS_resetSettings(int)
{
    RS_laserResetSettings(this, 0);
    fire_mode = 0;
    muzzle_handle = NO_HANDLE;
}

// Sets how his laser fires.
void OBJLukeLaser::RS_setFireMode(int fire_mode)
{
    this->fire_mode = fire_mode;
}

// Sets up the weapons of Luke: the gun and the grenades.
void OBJLukeWeapons::RS_initWeapons(R3Object *owner)
{
    RS_weaponsSetOwner(this, owner);
    RS_laserSetSettings(&laser, &luke_laser_params, &luke_laser_shot_params, &luke_laser_aim_limit);
    RS_grenadesSetSettings(&grenade, &luke_grenade_shot_params);
}

// From now on Luke fires from this object, the weapon in his hand, beginning with its first muzzle. -1: from none, then he can't shoot.
void RS_lukeWeaponsSetMuzzleObject(OBJLukeWeapons *weapons, int handle)
{
    weapons->laser.RS_setMuzzleHandle(handle);
}

WPNCtrlBase *OBJLukeWeapons::RS_getWeapon(int index)
{
    return index == 0 ? &laser : static_cast<WPNCtrlBase *>(&grenade);
}

unsigned int OBJLukeWeapons::RS_getWeaponCount()
{
    return 2;
}

// Fires one shot from the object that holds his weapon. All three ways of firing are the same.
inline int OBJLukeLaser::RS_fire()
{
    switch (fire_mode) {
    case 0:
    case 1:
    case 2:
        RS_laserSetMuzzleOfObject(this, next_muzzle, muzzle_handle);
        return RS_projectileFire(this);
    }
    return 0;
}

// Fires one of Luke's hand weapons: 0 is the laser, 1 the grenades.
int OBJLukeWeapons::RS_fireWeapon(int index)
{
    if (index == 0)
        return laser.RS_fire();
    if (index == 1)
        return grenade.RS_fire();
    return 0;
}

template struct OBJlukeDantooineCharacterIK<LukeCharacter>;
template struct OBJlukeDagobahCharacterIK<LukeCharacter>;
template struct OBJlukeEndorJediCharacterIK<LukeCharacter>;
template struct OBJlukeFarmboyCharacterIK<LukeCharacter>;
template struct OBJlukeFarmboyRegBeltCharacterIK<LukeCharacter>;
template struct OBJlukeFarmboyRiderCharacterIK<LukeCharacter>;
template struct OBJlukeJediCharacterIK<LukeCharacter>;
template struct OBJlukeSnowSpeederCharacterIK<LukeCharacter>;
template struct OBJlukeStormTrooperNHCharacterIK<LukeCharacter>;
template struct OBJlukeStormTrooperCharacterIK<LukeCharacter>;
template struct OBJlukeYavinCharacterIK<LukeCharacter>;
template struct OBJlukeEndorCharacterIK<LukeCharacter>;
template struct OBJlukeRalltiirCharacterIK<LukeCharacter>;
template struct OBJlukePilotCharacterIK<LukeCharacter>;

// On a bike he has only one animation, for sitting: it stands there in place of all others.
template <> const char *const *OBJlukeEndorJediRiderCharacterIK<LukeCharacter>::RS_getAnimationNames()
{
    return luke_speeder_bike_animation_names;
}

template <> const char *const *OBJlukeFarmboyRiderCharacterIK<LukeCharacter>::RS_getAnimationNames()
{
    return luke_swoop_bike_animation_names;
}

// The light saber of Luke, for those of his versions that have one.
template <> LightSaber *OBJlukeDagobahCharacterIK<LukeCharacter>::RS_getSaberBlock()
{
    LightSaber &saber = *this;
    return &saber;
}

template <> LightSaber *OBJlukeEndorJediCharacterIK<LukeCharacter>::RS_getSaberBlock()
{
    LightSaber &saber = *this;
    return &saber;
}

template <> LightSaber *OBJlukeJediCharacterIK<LukeCharacter>::RS_getSaberBlock()
{
    LightSaber &saber = *this;
    return &saber;
}

template <class CHARACTER>
OBJwedgeCharacterIK<CHARACTER>::OBJwedgeCharacterIK(int type) : CHARACTER(type)
{
}

template OBJwedgeCharacterIK<LukeCharacter>::OBJwedgeCharacterIK(int type);

template <class CHARACTER>
OBJwedgeCharacterIK<CHARACTER>::~OBJwedgeCharacterIK()
{
}

template struct OBJwedgeCharacterIK<LukeCharacter>;

// Sets up Luke: what all such characters share, his weapon and his object types.
template <> void LukeCharacter::RS_init()
{
    OBJcharacterType2::RS_initShared();
    RS_initWeapons(this);
    RS_objectAddType(this, GRP_TARGET_CLASS_REBEL_TROOPER);
    RS_objectAddType(this, GRP_TARGET_CLASS_REBEL_GROUND_UNIT);
    uses_leg_ik = 1;
}

template <> void LukeCharacter::RS_free()
{
    RS_weaponsRelease(*this);
    OBJcharacterType2::RS_free();
}

// Updates Luke for one frame when the computer does not control him: the shared version, then his weapons.
void RS_lukeUpdate(OBJcharacter &character)
{
    LukeCharacter &luke = static_cast<LukeCharacter &>(character);

    luke.RS_updateShared();
    RS_weaponsUpdate(luke);
}

template <> int LukeCharacter::RS_isMovedByAnimation(unsigned char)
{
    return 0;
}

// Luke's foot touches the ground: plays a footstep at the node of his model that RS_getFootNode gives, or at himself if there is none, for walking or for
// running, by his animation. It is one of the sounds for a player's character.
template <> void LukeCharacter::RS_playFootstep(int foot, int, int is_down)
{
    if (!is_down)
        return;

    Transform node_transform;
    const Transform *place;
    int node = RS_getFootNode(foot);
    if (node == -1) {
        place = &transform;
    } else {
        RS_modelGetNodeTransform(&node_transform, model_handle, &transform, node);
        place = &node_transform;
    }

    switch (current_animation) {
    case 2: // 2 to 5: he walks
    case 3:
    case 4:
    case 5:
    case 11: // 11 and 12: he walks to a side
    case 12:
        RS_footstepPlay(place, 1, 0, 1);
        break;
    case 6: // 6 to 8: he runs
    case 7:
    case 8:
    case 13: // 13 and 14: he runs to a side
    case 14:
        RS_footstepPlay(place, 1, 0, 0);
        break;
    }
}

template <> void LukeCharacter::RS_playWeaponSound(int weapon, void *sound_object, int)
{
    RS_eventPlayAtPlace(sound_object, "blaster_laser");
}

// Luke's foot touches the ground: the same as for all characters with leg IK.
template <> void LukeCharacter::RS_leaveFootprint(int foot, int is_down)
{
    OBJcharacterType2::RS_leaveFootprint(foot, is_down);
}

// Luke holds another weapon: his laser fires from the muzzle of that.
template <> void LukeCharacter::RS_setMuzzleObject(int handle)
{
    OBJcharacterType2::RS_setMuzzleObject(handle);

    laser.RS_setMuzzleHandle(handle);
}

template <> int OBJlukeEndorJediRiderCharacterIK<LukeCharacter>::RS_isMovedByAnimation(unsigned char)
{
    return 0;
}
