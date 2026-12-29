// The Imperial officers in black, in tan and of the security: OBJimperialOfficerBlackCharacter, OBJimperialOfficerTanCharacter,
// OBJimperialOfficerSecurityCharacter, and for each of them the class that the computer controls, whose name ends in AI. They differ in their class in
// the level data and in the sound of their weapon.

class type_info;
#pragma implementation "OBJimperialOfficerBlackCharacter"
#pragma implementation "OBJimperialOfficerBlackCharacterAI"
#pragma implementation "OBJimperialOfficerTanCharacter"
#pragma implementation "OBJimperialOfficerTanCharacterAI"
#pragma implementation "OBJimperialOfficerSecurityCharacter"
#pragma implementation "OBJimperialOfficerSecurityCharacterAI"

#include "audio/events.h"
#include "characters/character.h"
#include "globals.h"
#include "level_data/level_data.h"
#include "objects/object.h"
#include "player/player.h"

// Sets up an officer in black that the computer controls: his model, his AI, his animations and his first weapon, a rifle. Without a bot his AI fires his
// weapon by itself; with one he can also be drawn as a picture from far away.
void OBJimperialOfficerBlackCharacterAI::RS_initFromLevel(void *record)
{
    RS_init();
    RS_aiInit(record, AI_SETS_SIDE, 4);
    RS_objectSetModelByName(this, RS_getModelName(), 4, 0);
    RS_initHighAnimation();
    RS_characterLoadModel(this);

    if (!bot) {
        weapon.RS_set(this, -1, record, 0);
        RS_addWeapon(&weapon);
    }

    RS_modelInstanceUpdatePose(model_handle);
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
    RS_characterSetWeaponType(this, OBJcharacterWeapon::WEAPON_TYPE_RIFLE, 0);

    if (bot)
        RS_characterLoadPictures(this);
}

// Sets up an officer in tan, like the one in black.
void OBJimperialOfficerTanCharacterAI::RS_initFromLevel(void *record)
{
    RS_init();
    RS_aiInit(record, AI_SETS_SIDE, 4);
    RS_objectSetModelByName(this, RS_getModelName(), 4, 0);
    RS_initHighAnimation();
    RS_characterLoadModel(this);

    if (!bot) {
        weapon.RS_set(this, -1, record, 0);
        RS_addWeapon(&weapon);
    }

    RS_modelInstanceUpdatePose(model_handle);
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
    RS_characterSetWeaponType(this, OBJcharacterWeapon::WEAPON_TYPE_RIFLE, 0);

    if (bot)
        RS_characterLoadPictures(this);
}

// Sets up an officer of the security, like the one in black.
void OBJimperialOfficerSecurityCharacterAI::RS_initFromLevel(void *record)
{
    RS_init();
    RS_aiInit(record, AI_SETS_SIDE, 4);
    RS_objectSetModelByName(this, RS_getModelName(), 4, 0);
    RS_initHighAnimation();
    RS_characterLoadModel(this);

    if (!bot) {
        weapon.RS_set(this, -1, record, 0);
        RS_addWeapon(&weapon);
    }

    RS_modelInstanceUpdatePose(model_handle);
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
    RS_characterSetWeaponType(this, OBJcharacterWeapon::WEAPON_TYPE_RIFLE, 0);

    if (bot)
        RS_characterLoadPictures(this);
}

OBJimperialOfficerBlackCharacter::OBJimperialOfficerBlackCharacter(int type) : OBJcharacterType1(type)
{
}

OBJimperialOfficerTanCharacter::OBJimperialOfficerTanCharacter(int type) : OBJcharacterType1(type)
{
}

OBJimperialOfficerSecurityCharacter::OBJimperialOfficerSecurityCharacter(int type) : OBJcharacterType1(type)
{
}

// Sets up the officer without an AI: what all such characters share, his weapon and his object types.
void OBJimperialOfficerBlackCharacter::RS_init()
{
    OBJcharacterType1::RS_init();
    picture_kind = BLOKE_STORMTROOPER;
    RS_initWeapon(this);
    RS_objectAddType(this, GRP_TARGET_CLASS_IMPERIAL_OFFICER);
    RS_objectAddType(this, GRP_TARGET_CLASS_IMPERIAL_GROUND_UNIT);
}

void OBJimperialOfficerBlackCharacter::RS_free()
{
    RS_weaponsRelease(*this);
    OBJcharacter::RS_free();
}

// Without an AI: updates only his state and his weapon.
void OBJimperialOfficerBlackCharacter::RS_update()
{
    OBJcharacterType1::RS_update();
    RS_weaponsUpdate(*this);
}

// The sound of a shot: that of the weapon in his hand, or without one that of a rifle.
void OBJimperialOfficerBlackCharacter::RS_playWeaponSound(int weapon, void *sound_object, int kind)
{
    OBJcharacterWeapon *held = weapon == 0 ? RS_characterGetWeapon(this) : RS_characterGetSecondWeapon(this);

    if (held)
        held->RS_playWeaponSound(weapon, sound_object, kind);
    else
        RS_eventPlayAtPlace(sound_object, "rifle_laser");
}

int OBJimperialOfficerBlackCharacter::RS_destroyed(Message *message)
{
    RS_eventPlayFromHitAtObject(this, message, "stormtrooper_die");
    return 1;
}

OBJimperialOfficerBlackCharacterAI *OBJimperialOfficerBlackCharacterAI::RS_create(int type)
{
    return new OBJimperialOfficerBlackCharacterAI(type);
}

void OBJimperialOfficerBlackCharacterAI::RS_delete()
{
    RS_free();
    delete this;
}

void OBJimperialOfficerBlackCharacterAI::RS_update()
{
    RS_updateDetail();
    OBJcharacterType1::RS_update();
    RS_weaponsUpdate(*this);
    RS_aiUpdate(frame_seconds);
}

// The name of his model in the level data: the record of a bloke that can become an officer has it at another place than the others.
const char *OBJimperialOfficerBlackCharacterAI::RS_getLevelModelName()
{
    return static_cast<L3DofficerCharacter *>(l3d_obj)->RS_getModelName(L3D_CLASS_BLOKE_STORMTROOPER_150);
}

// The name of his model, or 0 if the level data has none.
const char *OBJimperialOfficerBlackCharacterAI::RS_getModelName()
{
    L3Dcommon *common = l3d_obj->RS_getCommon();

    if (common && common->vrml)
        return common->vrml;
    return 0;
}

int OBJimperialOfficerBlackCharacterAI::RS_handleMessage(Message *message)
{
    return RS_takeHit(message, 0);
}

AIfire *OBJimperialOfficerBlackCharacterAI::RS_getMainWeapon()
{
    return &weapon;
}

int OBJimperialOfficerBlackCharacterAI::RS_getBotFlags()
{
    return BOT_HAS_GRENADES | BOT_HIDES;
}

// Sets up the officer without an AI: what all such characters share, his weapon and his object types.
void OBJimperialOfficerTanCharacter::RS_init()
{
    OBJcharacterType1::RS_init();
    picture_kind = BLOKE_STORMTROOPER;
    RS_initWeapon(this);
    RS_objectAddType(this, GRP_TARGET_CLASS_IMPERIAL_OFFICER);
    RS_objectAddType(this, GRP_TARGET_CLASS_IMPERIAL_GROUND_UNIT);
}

void OBJimperialOfficerTanCharacter::RS_free()
{
    RS_weaponsRelease(*this);
    OBJcharacter::RS_free();
}

// Without an AI: updates only his state and his weapon.
void OBJimperialOfficerTanCharacter::RS_update()
{
    OBJcharacterType1::RS_update();
    RS_weaponsUpdate(*this);
}

// The sound of a shot: that of the weapon in his hand, or without one that of a rifle.
void OBJimperialOfficerTanCharacter::RS_playWeaponSound(int weapon, void *sound_object, int kind)
{
    OBJcharacterWeapon *held = weapon == 0 ? RS_characterGetWeapon(this) : RS_characterGetSecondWeapon(this);

    if (held)
        held->RS_playWeaponSound(weapon, sound_object, kind);
    else
        RS_eventPlayAtPlace(sound_object, "rifle_laser");
}

int OBJimperialOfficerTanCharacter::RS_destroyed(Message *message)
{
    RS_eventPlayFromHitAtObject(this, message, "stormtrooper_die");
    return 1;
}

OBJimperialOfficerTanCharacterAI *OBJimperialOfficerTanCharacterAI::RS_create(int type)
{
    return new OBJimperialOfficerTanCharacterAI(type);
}

void OBJimperialOfficerTanCharacterAI::RS_delete()
{
    RS_free();
    delete this;
}

void OBJimperialOfficerTanCharacterAI::RS_update()
{
    RS_updateDetail();
    OBJcharacterType1::RS_update();
    RS_weaponsUpdate(*this);
    RS_aiUpdate(frame_seconds);
}

const char *OBJimperialOfficerTanCharacterAI::RS_getLevelModelName()
{
    return static_cast<L3DofficerCharacter *>(l3d_obj)->RS_getModelName(L3D_CLASS_BLOKE_STORMTROOPER_151);
}

const char *OBJimperialOfficerTanCharacterAI::RS_getModelName()
{
    L3Dcommon *common = l3d_obj->RS_getCommon();

    if (common && common->vrml)
        return common->vrml;
    return 0;
}

int OBJimperialOfficerTanCharacterAI::RS_handleMessage(Message *message)
{
    return RS_takeHit(message, 0);
}

AIfire *OBJimperialOfficerTanCharacterAI::RS_getMainWeapon()
{
    return &weapon;
}

int OBJimperialOfficerTanCharacterAI::RS_getBotFlags()
{
    return BOT_HAS_GRENADES | BOT_HIDES;
}

// Sets up the officer without an AI: what all such characters share, his weapon and his object types.
void OBJimperialOfficerSecurityCharacter::RS_init()
{
    OBJcharacterType1::RS_init();
    picture_kind = BLOKE_STORMTROOPER;
    RS_initWeapon(this);
    RS_objectAddType(this, GRP_TARGET_CLASS_IMPERIAL_OFFICER);
    RS_objectAddType(this, GRP_TARGET_CLASS_IMPERIAL_GROUND_UNIT);
}

void OBJimperialOfficerSecurityCharacter::RS_free()
{
    RS_weaponsRelease(*this);
    OBJcharacter::RS_free();
}

// Without an AI: updates only his state and his weapon.
void OBJimperialOfficerSecurityCharacter::RS_update()
{
    OBJcharacterType1::RS_update();
    RS_weaponsUpdate(*this);
}

// The sound of a shot is always that of a blaster, whatever weapon is in his hand.
void OBJimperialOfficerSecurityCharacter::RS_playWeaponSound(int weapon, void *sound_object, int)
{
    if (weapon == 0)
        RS_eventPlayAtPlace(sound_object, "blaster_laser");
}

int OBJimperialOfficerSecurityCharacter::RS_destroyed(Message *message)
{
    RS_eventPlayFromHitAtObject(this, message, "stormtrooper_die");
    return 1;
}

OBJimperialOfficerSecurityCharacterAI *OBJimperialOfficerSecurityCharacterAI::RS_create(int type)
{
    return new OBJimperialOfficerSecurityCharacterAI(type);
}

void OBJimperialOfficerSecurityCharacterAI::RS_delete()
{
    RS_free();
    delete this;
}

void OBJimperialOfficerSecurityCharacterAI::RS_update()
{
    RS_updateDetail();
    OBJcharacterType1::RS_update();
    RS_weaponsUpdate(*this);
    RS_aiUpdate(frame_seconds);
}

const char *OBJimperialOfficerSecurityCharacterAI::RS_getLevelModelName()
{
    return static_cast<L3DofficerCharacter *>(l3d_obj)->RS_getModelName(L3D_CLASS_BLOKE_STORMTROOPER_152);
}

const char *OBJimperialOfficerSecurityCharacterAI::RS_getModelName()
{
    L3Dcommon *common = l3d_obj->RS_getCommon();

    if (common && common->vrml)
        return common->vrml;
    return 0;
}

int OBJimperialOfficerSecurityCharacterAI::RS_handleMessage(Message *message)
{
    return RS_takeHit(message, 0);
}

AIfire *OBJimperialOfficerSecurityCharacterAI::RS_getMainWeapon()
{
    return &weapon;
}

int OBJimperialOfficerSecurityCharacterAI::RS_getBotFlags()
{
    return BOT_HAS_GRENADES | BOT_HIDES;
}
