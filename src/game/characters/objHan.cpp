// Han Solo: OBJhanCharacterIK is what all his versions share, in other clothes he is one of the classes made from it, and OBJhanCharacterIKAI is a version
// that the computer controls. OBJHanWeapons are his weapons: he only has OBJHanLaser.

class type_info;
#pragma implementation "OBJhanCharacterIKAI"
#pragma implementation "OBJHanWeapons"
#pragma implementation "OBJhanCharacterIK"
#pragma implementation "OBJhanDS1CharacterIK"
#pragma implementation "OBJhanStormTrooper2CharacterIK"
#pragma implementation "OBJhanStormTrooperNHCharacterIK"
#pragma implementation "OBJHanLaser"
#pragma implementation "OBJhanEndorCharacterIK"
#pragma implementation "OBJhanEmpireCharacterIK"

#include "characters/character.h"
#include "globals.h"
#include "levels/level_numbers.h"
#include "objects/object.h"
#include "objects/object_search.h"
#include "player/player.h"
#include "weapons/weapon.h"

extern const LaserParams han_laser_params;
extern const LaserShotParams han_shot_params;
extern const float han_aim_limit;
extern const char *const han_animation_names[];
extern const char *const han_ai_animation_names[];
extern const FootTimes han_foot_times[];
extern const NodeNames han_node_names;

template <class CHARACTER>
OBJhanEndorCharacterIK<CHARACTER>::OBJhanEndorCharacterIK(int type) : CHARACTER(type)
{
}

template OBJhanEndorCharacterIK<HanCharacter>::OBJhanEndorCharacterIK(int type);

template <class CHARACTER>
OBJhanDS1CharacterIK<CHARACTER>::OBJhanDS1CharacterIK(int type) : CHARACTER(type)
{
}

template OBJhanDS1CharacterIK<HanCharacter>::OBJhanDS1CharacterIK(int type);

template <class CHARACTER>
OBJhanStormTrooper2CharacterIK<CHARACTER>::OBJhanStormTrooper2CharacterIK(int type) : CHARACTER(type)
{
}

template OBJhanStormTrooper2CharacterIK<HanCharacter>::OBJhanStormTrooper2CharacterIK(int type);

template <class CHARACTER>
OBJhanStormTrooperNHCharacterIK<CHARACTER>::OBJhanStormTrooperNHCharacterIK(int type) : CHARACTER(type)
{
}

template OBJhanStormTrooperNHCharacterIK<HanCharacter>::OBJhanStormTrooperNHCharacterIK(int type);

template <class CHARACTER>
OBJhanEmpireCharacterIK<CHARACTER>::OBJhanEmpireCharacterIK(int type) : CHARACTER(type)
{
}

template OBJhanEmpireCharacterIK<HanCharacter>::OBJhanEmpireCharacterIK(int type);

template struct OBJhanCharacterIKAI<OBJhanDS1CharacterIK<HanCharacter>, AIMOVEcharacter>;
template struct OBJhanCharacterIKAI<OBJhanStormTrooper2CharacterIK<HanCharacter>, AIMOVEcharacter>;
template struct OBJhanCharacterIKAI<OBJhanStormTrooperNHCharacterIK<HanCharacter>, AIMOVEcharacter>;
template struct OBJhanCharacterIK<OBJcharacterType2, OBJHanWeapons>;
template struct OBJhanDS1CharacterIK<HanCharacter>;
template struct OBJhanStormTrooper2CharacterIK<HanCharacter>;
template struct OBJhanStormTrooperNHCharacterIK<HanCharacter>;

void OBJHanLaser::RS_setOwner(R3Object *owner)
{
    RS_laserSetOwner(this, owner);
    RS_resetSettings(0);
}

void OBJHanLaser::RS_resetSettings(int)
{
    RS_laserResetSettings(this, 0);
    fire_mode = 0;
    muzzle_handle = NO_HANDLE;
}

// Fires one shot from the object that holds the blaster. All three ways of firing are the same.
static inline int RS_hanLaserFire(OBJHanLaser *laser)
{
    switch (laser->fire_mode) {
    case 0:
    case 1:
    case 2:
        RS_laserSetMuzzleOfObject(laser, laser->next_muzzle, laser->muzzle_handle);
        return RS_projectileFire(laser);
    }
    return 0;
}

int OBJHanLaser::RS_fire()
{
    return RS_hanLaserFire(this);
}

// Sets how his laser fires.
void OBJHanLaser::RS_setFireMode(int fire_mode)
{
    this->fire_mode = fire_mode;
}

void OBJHanWeapons::RS_initWeapons(R3Object *owner)
{
    RS_weaponsSetOwner(this, owner);
    RS_laserSetSettings(&laser, &han_laser_params, &han_shot_params, &han_aim_limit);
}

// From now on Han fires from this object, the weapon in his hand, beginning with its first muzzle. -1: from none, then he can't shoot.
void OBJHanWeapons::RS_setMuzzleObject(int handle)
{
    laser.RS_setMuzzleHandle(handle);
}

WPNCtrlBase *OBJHanWeapons::RS_getWeapon(int index)
{
    return &laser;
}

unsigned int OBJHanWeapons::RS_getWeaponCount()
{
    return 1;
}

// Fires one of Han's hand weapons: he only has the laser.
int OBJHanWeapons::RS_fireWeapon(int index)
{
    if (index != 0)
        return 0;
    return RS_hanLaserFire(&laser);
}

template <> const char *const *HanCharacter::RS_getAnimationNames()
{
    return han_animation_names;
}

template <> const char *const *HanCharacter::RS_getAiAnimationNames()
{
    return han_ai_animation_names;
}

template <> void HanCharacter::RS_getAnimationClass(const char **class_name, int *clips)
{
    *class_name = "hanCharacterPly";
    *clips = 15;
}

template <> const FootTimes *HanCharacter::RS_getAllFootTimes()
{
    return han_foot_times;
}

template struct OBJhanEndorCharacterIK<HanCharacter>;
template struct OBJhanEmpireCharacterIK<HanCharacter>;
template struct OBJhanCharacterIKAI<HanCharacter, AIMOVEcharacter>;

// Sets up Han: what all such characters share, his weapon and his object types.
template <> void HanCharacter::RS_init()
{
    OBJcharacterType2::RS_initShared();
    RS_initWeapons(this);
    RS_objectAddType(this, GRP_TARGET_CLASS_REBEL_TROOPER);
    RS_objectAddType(this, GRP_TARGET_CLASS_REBEL_GROUND_UNIT);
    uses_leg_ik = 1;
}

template <> void HanCharacter::RS_free()
{
    RS_weaponsRelease(*this);
    OBJcharacterType2::RS_free();
}

// Updates Han for one frame when the computer does not control him: the character, then his weapons.
template <> void HanCharacter::RS_update()
{
    OBJcharacterType2::RS_updateShared();
    RS_weaponsUpdate(*this);
}

// The model of the blaster of Han, for those of his versions that have none of their own.
template <> const char *HanCharacter::RS_getBlasterModelName()
{
    return RS_weaponTypeGetModelName(OBJcharacterWeapon::WEAPON_TYPE_HAN);
}

// Han holds another weapon: his laser fires from the muzzle of that.
template <> void HanCharacter::RS_setMuzzleObject(int handle)
{
    OBJcharacterType2::RS_setMuzzleObject(handle);

    laser.RS_setMuzzleHandle(handle);
}

template <> const NodeNames *HanCharacter::RS_getParts()
{
    return &han_node_names;
}

template <> void HanCharacterAI::RS_delete()
{
    RS_weaponsRelease(*this);
    OBJcharacterType2::RS_free();
    delete this;
}

template <> void HanCharacterAI::RS_update()
{
    RS_aiUpdate(frame_seconds);
    OBJcharacterType2::RS_updateShared();
    RS_weaponsUpdate(*this);
}

template <> int HanCharacterAI::RS_handleMessage(Message *message)
{
    return RS_takeHit(message, 0);
}

template <> void HanCharacterAI::RS_getAnimationClass(const char **class_name, int *clips)
{
    *class_name = "hanCharacterAI";
    *clips = 16;
}

template <> const char *const *HanCharacterAI::RS_getAnimationNames()
{
    return RS_getAiAnimationNames();
}

template <> AIMOVE *HanCharacterAI::RS_getAi()
{
    return this;
}

template <> HanDS1CharacterAI *HanDS1CharacterAI::RS_create(int type)
{
    return new HanDS1CharacterAI(type);
}

template <> void HanDS1CharacterAI::RS_delete()
{
    RS_weaponsRelease(*this);
    OBJcharacterType2::RS_free();
    delete this;
}

// Sets up Han as he looks on the Death Star when the computer controls him: his weapons, his AI, his animation and his first weapon, a rifle. His feet fit the
// ground (uses_leg_ik), except in part 1 of the escape from the Death Star.
template <> void HanDS1CharacterAI::RS_initFromLevel(void *record)
{
    int part;

    OBJcharacterType2::RS_initShared();
    RS_initWeapons(this);
    RS_objectAddType(this, GRP_TARGET_CLASS_REBEL_TROOPER);
    RS_objectAddType(this, GRP_TARGET_CLASS_REBEL_GROUND_UNIT);
    uses_leg_ik = 1;
    RS_aiInit(record, AI_SETS_ALL, 4);
    RS_modelInstanceUpdatePose(model_handle);
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
    RS_astStartPlaying(*this);
    RS_characterSetWeaponType(this, OBJcharacterWeapon::WEAPON_TYPE_RIFLE, 0);
    RS_aiCollisionAddFlags(nearby, NEARBY_CHARACTER | NEARBY_FRIEND);
    RS_createCape();
    if (RS_levelHistoryGet(&part, 0) == LEVEL_NUMBER_B_01_DEATH_STAR_ESCAPE && part == 1)
        uses_leg_ik = 0;
}

template <> void HanDS1CharacterAI::RS_update()
{
    RS_aiUpdate(frame_seconds);
    OBJcharacterType2::RS_updateShared();
    RS_weaponsUpdate(*this);
}

template <> int HanDS1CharacterAI::RS_handleMessage(Message *message)
{
    return RS_takeHit(message, 0);
}

template <> void HanDS1CharacterAI::RS_getAnimationClass(const char **class_name, int *clips)
{
    *class_name = "hanCharacterAI";
    *clips = 16;
}

template <> const char *const *HanDS1CharacterAI::RS_getAnimationNames()
{
    return RS_getAiAnimationNames();
}

template <> AIMOVE *HanDS1CharacterAI::RS_getAi()
{
    return this;
}

template <> HanStormTrooper2CharacterAI *HanStormTrooper2CharacterAI::RS_create(int type)
{
    return new HanStormTrooper2CharacterAI(type);
}

template <> void HanStormTrooper2CharacterAI::RS_delete()
{
    RS_weaponsRelease(*this);
    OBJcharacterType2::RS_free();
    delete this;
}

// Sets up Han as a stormtrooper when the computer controls him, like HanDS1CharacterAI::RS_initFromLevel.
template <> void HanStormTrooper2CharacterAI::RS_initFromLevel(void *record)
{
    int part;

    OBJcharacterType2::RS_initShared();
    RS_initWeapons(this);
    RS_objectAddType(this, GRP_TARGET_CLASS_REBEL_TROOPER);
    RS_objectAddType(this, GRP_TARGET_CLASS_REBEL_GROUND_UNIT);
    uses_leg_ik = 1;
    RS_aiInit(record, AI_SETS_ALL, 4);
    RS_modelInstanceUpdatePose(model_handle);
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
    RS_astStartPlaying(*this);
    RS_characterSetWeaponType(this, OBJcharacterWeapon::WEAPON_TYPE_RIFLE, 0);
    RS_aiCollisionAddFlags(nearby, NEARBY_CHARACTER | NEARBY_FRIEND);
    RS_createCape();
    if (RS_levelHistoryGet(&part, 0) == LEVEL_NUMBER_B_01_DEATH_STAR_ESCAPE && part == 1)
        uses_leg_ik = 0;
}

template <> void HanStormTrooper2CharacterAI::RS_update()
{
    RS_aiUpdate(frame_seconds);
    OBJcharacterType2::RS_updateShared();
    RS_weaponsUpdate(*this);
}

template <> int HanStormTrooper2CharacterAI::RS_handleMessage(Message *message)
{
    return RS_takeHit(message, 0);
}

template <> void HanStormTrooper2CharacterAI::RS_getAnimationClass(const char **class_name, int *clips)
{
    *class_name = "hanCharacterAI";
    *clips = 16;
}

template <> const char *const *HanStormTrooper2CharacterAI::RS_getAnimationNames()
{
    return RS_getAiAnimationNames();
}

template <> AIMOVE *HanStormTrooper2CharacterAI::RS_getAi()
{
    return this;
}

template <> HanStormTrooperNHCharacterAI *HanStormTrooperNHCharacterAI::RS_create(int type)
{
    return new HanStormTrooperNHCharacterAI(type);
}

template <> void HanStormTrooperNHCharacterAI::RS_delete()
{
    RS_weaponsRelease(*this);
    OBJcharacterType2::RS_free();
    delete this;
}

// Sets up the other Han as a stormtrooper when the computer controls him, like HanDS1CharacterAI::RS_initFromLevel.
template <> void HanStormTrooperNHCharacterAI::RS_initFromLevel(void *record)
{
    int part;

    OBJcharacterType2::RS_initShared();
    RS_initWeapons(this);
    RS_objectAddType(this, GRP_TARGET_CLASS_REBEL_TROOPER);
    RS_objectAddType(this, GRP_TARGET_CLASS_REBEL_GROUND_UNIT);
    uses_leg_ik = 1;
    RS_aiInit(record, AI_SETS_ALL, 4);
    RS_modelInstanceUpdatePose(model_handle);
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
    RS_astStartPlaying(*this);
    RS_characterSetWeaponType(this, OBJcharacterWeapon::WEAPON_TYPE_RIFLE, 0);
    RS_aiCollisionAddFlags(nearby, NEARBY_CHARACTER | NEARBY_FRIEND);
    RS_createCape();
    if (RS_levelHistoryGet(&part, 0) == LEVEL_NUMBER_B_01_DEATH_STAR_ESCAPE && part == 1)
        uses_leg_ik = 0;
}

template <> void HanStormTrooperNHCharacterAI::RS_update()
{
    RS_aiUpdate(frame_seconds);
    OBJcharacterType2::RS_updateShared();
    RS_weaponsUpdate(*this);
}

template <> int HanStormTrooperNHCharacterAI::RS_handleMessage(Message *message)
{
    return RS_takeHit(message, 0);
}

template <> void HanStormTrooperNHCharacterAI::RS_getAnimationClass(const char **class_name, int *clips)
{
    *class_name = "hanCharacterAI";
    *clips = 16;
}

template <> const char *const *HanStormTrooperNHCharacterAI::RS_getAnimationNames()
{
    return RS_getAiAnimationNames();
}

template <> AIMOVE *HanStormTrooperNHCharacterAI::RS_getAi()
{
    return this;
}
