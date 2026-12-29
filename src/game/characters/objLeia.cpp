// Princess Leia: OBJleiaCharacterIK is what all her versions share, in other clothes she is one of the classes made from it, and OBJleiaCharacterIKAI is a
// version that the computer controls. OBJLeiaWeapons are her weapons.

class type_info;
#pragma implementation "OBJleiaCharacterIKAI"
#pragma implementation "OBJLeiaWeapons"
#pragma implementation "OBJleiaCharacterIK"
#pragma implementation "OBJleiaDS1CharacterIK"
#pragma implementation "OBJleiaSlaveCharacterIK"
#pragma implementation "OBJleiaBespinCharacterIK"
#pragma implementation "OBJLeiaLaser"

#include "characters/character.h"
#include "globals.h"
#include "objects/object.h"
#include "objects/object_search.h"
#include "player/player.h"
#include "weapons/weapon.h"

extern const LaserParams leia_laser_params;
extern const LaserShotParams leia_laser_shot_params;
extern const float leia_laser_aim_limit;
extern const GrenadeShotParams leia_grenade_shot_params;
extern const char *const leia_animation_names[];
extern const char *const leia_ai_animation_names[];
extern const NodeNames leia_node_names;

template <class CHARACTER, class WEAPONS>
OBJleiaCharacterIK<CHARACTER, WEAPONS>::OBJleiaCharacterIK(int type) : CHARACTER(type)
{
}

template struct OBJleiaCharacterIKAI<OBJleiaDS1CharacterIK<LeiaCharacter>, AIMOVEcharacter>;
template struct OBJleiaCharacterIKAI<OBJleiaSlaveCharacterIK<LeiaCharacter>, AIMOVEcharacter>;
template struct OBJleiaCharacterIKAI<OBJleiaBespinCharacterIK<LeiaCharacter>, AIMOVEcharacter>;
template struct OBJleiaCharacterIK<OBJcharacterType2, OBJLeiaWeapons>;
template struct OBJleiaDS1CharacterIK<LeiaCharacter>;
template struct OBJleiaSlaveCharacterIK<LeiaCharacter>;
template struct OBJleiaBespinCharacterIK<LeiaCharacter>;

void OBJLeiaLaser::RS_setOwner(R3Object *owner)
{
    RS_laserSetOwner(this, owner);
    RS_resetSettings(0);
}

void OBJLeiaLaser::RS_resetSettings(int)
{
    RS_laserResetSettings(this, 0);
    fire_mode = 0;
    muzzle_handle = NO_HANDLE;
}

// Sets how her laser fires.
void OBJLeiaLaser::RS_setFireMode(int fire_mode)
{
    this->fire_mode = fire_mode;
}

// Sets up the weapons of Leia: the gun and the grenades.
void OBJLeiaWeapons::RS_initWeapons(R3Object *owner)
{
    RS_weaponsSetOwner(this, owner);
    RS_laserSetSettings(&laser, &leia_laser_params, &leia_laser_shot_params, &leia_laser_aim_limit);
    RS_grenadesSetSettings(&grenade, &leia_grenade_shot_params);
}

WPNCtrlBase *OBJLeiaWeapons::RS_getWeapon(int index)
{
    return index == 0 ? &laser : static_cast<WPNCtrlBase *>(&grenade);
}

unsigned int OBJLeiaWeapons::RS_getWeaponCount()
{
    return 2;
}

// Fires one shot from the object that holds her weapon. All three ways of firing are the same.
inline int OBJLeiaLaser::RS_fire()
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

// Fires one of Leia's hand weapons: 0 is the laser, 1 the grenades.
int OBJLeiaWeapons::RS_fireWeapon(int index)
{
    if (index == 0)
        return laser.RS_fire();
    if (index == 1)
        return grenade.RS_fire();
    return 0;
}

template <> const char *const *LeiaCharacter::RS_getAnimationNames()
{
    return leia_animation_names;
}

template <> const char *const *LeiaCharacter::RS_getAiAnimationNames()
{
    return leia_ai_animation_names;
}

template <> void LeiaCharacter::RS_getAnimationClass(const char **class_name, int *clips)
{
    *class_name = "leiaCharacterPly";
    *clips = 32;
}

template struct OBJleiaCharacterIKAI<LeiaCharacter, AIMOVEcharacter>;

// Sets up Leia: what all such characters share, her weapon and her object types.
template <> void LeiaCharacter::RS_init()
{
    OBJcharacterType2::RS_initShared();
    RS_initWeapons(this);
    RS_objectAddType(this, GRP_TARGET_CLASS_REBEL_TROOPER);
    RS_objectAddType(this, GRP_TARGET_CLASS_REBEL_GROUND_UNIT);
}

template <> void LeiaCharacter::RS_free()
{
    RS_weaponsRelease(*this);
    OBJcharacterType2::RS_free();
}

// Updates Leia for one frame when the computer does not control her: the character, then her weapons.
template <> void LeiaCharacter::RS_update()
{
    OBJcharacterType2::RS_updateShared();
    RS_weaponsUpdate(*this);
}

// Leia's foot touches the ground: plays a footstep at the node of her model that RS_getFootNode gives, or at herself if there is none, for walking or for
// running, by her animation.
template <> void LeiaCharacter::RS_playFootstep(int foot, int, int is_down)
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
    case 2: // 2 to 5: she walks
    case 3:
    case 4:
    case 5:
    case 11: // 11 and 12: she walks to a side
    case 12:
        RS_footstepPlay(place, 0, 0, 1);
        break;
    case 6: // 6 to 8: she runs
    case 7:
    case 8:
    case 13: // 13 and 14: she runs to a side
    case 14:
        RS_footstepPlay(place, 0, 0, 0);
        break;
    }
}

// Leia holds another weapon: her laser fires from the muzzle of that.
template <> void LeiaCharacter::RS_setMuzzleObject(int handle)
{
    OBJcharacterType2::RS_setMuzzleObject(handle);

    OBJLeiaLaser &laser = this->laser;
    laser.muzzle_handle = handle;
    laser.next_muzzle = 0;
}

template <> const NodeNames *LeiaCharacter::RS_getParts()
{
    return &leia_node_names;
}

template <class CHARACTER>
OBJleiaSlaveCharacterIK<CHARACTER>::~OBJleiaSlaveCharacterIK()
{
}

template <> void LeiaCharacterAI::RS_delete()
{
    RS_weaponsRelease(*this);
    OBJcharacterType2::RS_free();
    delete this;
}

// Updates Leia for one frame, without her AI: the character, then her weapons.
inline void RS_updateCharacter(LeiaCharacter *character)
{
    character->RS_updateShared();
    RS_weaponsUpdate(*character);
}

template <> void LeiaCharacterAI::RS_update()
{
    RS_updateCharacter(this);
    RS_aiUpdate(frame_seconds);
}

template <> int LeiaCharacterAI::RS_handleMessage(Message *message)
{
    return RS_takeHit(message, 0);
}

template <> void LeiaCharacterAI::RS_getAnimationClass(const char **class_name, int *clips)
{
    *class_name = "leiaCharacterAI";
    *clips = 34;
}

template <> const char *const *LeiaCharacterAI::RS_getAnimationNames()
{
    return RS_getAiAnimationNames();
}

template <> AIMOVE *LeiaCharacterAI::RS_getAi()
{
    return this;
}

template <> LeiaDS1CharacterAI *LeiaDS1CharacterAI::RS_create(int type)
{
    return new LeiaDS1CharacterAI(type);
}

template <> void LeiaDS1CharacterAI::RS_delete()
{
    RS_weaponsRelease(*this);
    OBJcharacterType2::RS_free();
    delete this;
}

// Sets up Leia as she looks on the Death Star when the computer controls her: her weapons, her AI, her animation and her first weapon, a rifle, unless she
// has a bot that says that she has none.
template <> void LeiaDS1CharacterAI::RS_initFromLevel(void *record)
{
    OBJcharacterType2::RS_initShared();
    RS_initWeapons(this);
    RS_objectAddType(this, GRP_TARGET_CLASS_REBEL_TROOPER);
    RS_objectAddType(this, GRP_TARGET_CLASS_REBEL_GROUND_UNIT);
    RS_aiInit(record, AI_SETS_ALL, 4);
    RS_modelInstanceUpdatePose(model_handle);
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
    RS_astStartPlaying(*this);

    if (!bot || bot->info->has_weapon != 0)
        RS_characterSetWeaponType(this, OBJcharacterWeapon::WEAPON_TYPE_RIFLE, 0);

    RS_aiCollisionAddFlags(nearby, NEARBY_CHARACTER | NEARBY_FRIEND);
    RS_createCape();
}

template <> void LeiaDS1CharacterAI::RS_update()
{
    RS_updateCharacter(this);
    RS_aiUpdate(frame_seconds);
}

template <> int LeiaDS1CharacterAI::RS_handleMessage(Message *message)
{
    return RS_takeHit(message, 0);
}

template <> void LeiaDS1CharacterAI::RS_getAnimationClass(const char **class_name, int *clips)
{
    *class_name = "leiaCharacterAI";
    *clips = 34;
}

template <> const char *const *LeiaDS1CharacterAI::RS_getAnimationNames()
{
    return RS_getAiAnimationNames();
}

template <> AIMOVE *LeiaDS1CharacterAI::RS_getAi()
{
    return this;
}

template <> LeiaSlaveCharacterAI *LeiaSlaveCharacterAI::RS_create(int type)
{
    return new LeiaSlaveCharacterAI(type);
}

template <> void LeiaSlaveCharacterAI::RS_delete()
{
    LeiaCharacter *character = this;

    RS_weaponsRelease(*this);
    OBJcharacterType2::RS_free();
    delete character;
}

// Sets up Leia as a slave when the computer controls her, like LeiaDS1CharacterAI::RS_initFromLevel.
template <> void LeiaSlaveCharacterAI::RS_initFromLevel(void *record)
{
    OBJcharacterType2::RS_initShared();
    RS_initWeapons(this);
    RS_objectAddType(this, GRP_TARGET_CLASS_REBEL_TROOPER);
    RS_objectAddType(this, GRP_TARGET_CLASS_REBEL_GROUND_UNIT);
    RS_aiInit(record, AI_SETS_ALL, 4);
    RS_modelInstanceUpdatePose(model_handle);
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
    RS_astStartPlaying(*this);

    if (!bot || bot->info->has_weapon != 0)
        RS_characterSetWeaponType(this, OBJcharacterWeapon::WEAPON_TYPE_RIFLE, 0);

    RS_aiCollisionAddFlags(nearby, NEARBY_CHARACTER | NEARBY_FRIEND);
    RS_createCape();
}

template <> void LeiaSlaveCharacterAI::RS_update()
{
    RS_updateCharacter(this);
    RS_aiUpdate(frame_seconds);
}

template <> int LeiaSlaveCharacterAI::RS_handleMessage(Message *message)
{
    return RS_takeHit(message, 0);
}

template <> void LeiaSlaveCharacterAI::RS_getAnimationClass(const char **class_name, int *clips)
{
    *class_name = "leiaCharacterAI";
    *clips = 34;
}

template <> const char *const *LeiaSlaveCharacterAI::RS_getAnimationNames()
{
    return RS_getAiAnimationNames();
}

template <> AIMOVE *LeiaSlaveCharacterAI::RS_getAi()
{
    return this;
}

template <> LeiaBespinCharacterAI *LeiaBespinCharacterAI::RS_create(int type)
{
    return new LeiaBespinCharacterAI(type);
}

template <> void LeiaBespinCharacterAI::RS_delete()
{
    RS_weaponsRelease(*this);
    OBJcharacterType2::RS_free();
    delete this;
}

// Sets up Leia as she looks on Bespin when the computer controls her, like LeiaDS1CharacterAI::RS_initFromLevel.
template <> void LeiaBespinCharacterAI::RS_initFromLevel(void *record)
{
    OBJcharacterType2::RS_initShared();
    RS_initWeapons(this);
    RS_objectAddType(this, GRP_TARGET_CLASS_REBEL_TROOPER);
    RS_objectAddType(this, GRP_TARGET_CLASS_REBEL_GROUND_UNIT);
    RS_aiInit(record, AI_SETS_ALL, 4);
    RS_modelInstanceUpdatePose(model_handle);
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
    RS_astStartPlaying(*this);

    if (!bot || bot->info->has_weapon != 0)
        RS_characterSetWeaponType(this, OBJcharacterWeapon::WEAPON_TYPE_RIFLE, 0);

    RS_aiCollisionAddFlags(nearby, NEARBY_CHARACTER | NEARBY_FRIEND);
    RS_createCape();
}

template <> void LeiaBespinCharacterAI::RS_update()
{
    RS_updateCharacter(this);
    RS_aiUpdate(frame_seconds);
}

template <> int LeiaBespinCharacterAI::RS_handleMessage(Message *message)
{
    return RS_takeHit(message, 0);
}

template <> void LeiaBespinCharacterAI::RS_getAnimationClass(const char **class_name, int *clips)
{
    *class_name = "leiaCharacterAI";
    *clips = 34;
}

template <> const char *const *LeiaBespinCharacterAI::RS_getAnimationNames()
{
    return RS_getAiAnimationNames();
}

template <> AIMOVE *LeiaBespinCharacterAI::RS_getAi()
{
    return this;
}
