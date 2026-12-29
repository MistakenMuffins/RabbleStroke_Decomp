// The classes OBJrebelSecurityTrooperCharacter, AIMOVErebelSecurityTrooperCharacter and OBJrebelSecurityTrooperCharacterAI.

class type_info;
#pragma implementation "OBJrebelSecurityTrooperCharacter"
#pragma implementation "AIMOVErebelSecurityTrooperCharacter"
#pragma implementation "OBJrebelSecurityTrooperCharacterAI"

#include "audio/events.h"
#include "characters/character.h"
#include "globals.h"
#include "level_data/level_data.h"

// Sets up a computer-controlled security trooper of the rebels: the character itself, his AI, his model and his weapon, a blaster. Without a bot his AI
// fires it by itself.
void OBJrebelSecurityTrooperCharacterAI::RS_initFromLevel(L3Dobject *l3d_obj)
{
    RS_init();
    RS_aiInit(l3d_obj, AI_SETS_SIDE, 4);
    RS_objectSetModelByName(this, RS_getModelName(), 4, 0);
    RS_initHighAnimation();
    RS_characterLoadModel(this);
    if (!bot) {
        weapon.RS_set(this, -1, l3d_obj, 0);
        RS_addWeapon(&weapon);
    }
    RS_modelInstanceUpdatePose(model_handle);
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
    RS_characterSetWeaponType(this, OBJcharacterWeapon::WEAPON_TYPE_TROOPER_BLASTER, 0);
}

OBJrebelSecurityTrooperCharacter::OBJrebelSecurityTrooperCharacter(int type) : OBJcharacterType1(type)
{
}

// Sets up a rebel security trooper: what all such characters share, his weapon and his object types.
void OBJrebelSecurityTrooperCharacter::RS_init()
{
    OBJcharacterType1::RS_init();
    RS_initWeapon(this);
    picture_kind = BLOKE_REBEL_SNOW_TROOPER;
    RS_objectAddType(this, GRP_TARGET_CLASS_REBEL_TROOPER);
    RS_objectAddType(this, GRP_TARGET_CLASS_REBEL_GROUND_UNIT);
}

// Removes what belongs to a rebel security trooper, then goes through his weapons. The other troopers do it in the opposite order (OBJbattleDroidCharacter::RS_free).
void OBJrebelSecurityTrooperCharacter::RS_free()
{
    OBJcharacter::RS_free();
    RS_weaponsRelease(*this);
}

// Updates a rebel security trooper for one frame when the computer does not control him: his weapon and his state.
void OBJrebelSecurityTrooperCharacter::RS_update()
{
    RS_weaponsUpdate(*this);
    OBJcharacterType1::RS_update();
}

OBJcharacter *AIMOVErebelSecurityTrooperCharacter::RS_getCharacter()
{
    return static_cast<OBJcharacter *>(object);
}

AIfire *AIMOVErebelSecurityTrooperCharacter::RS_getMainWeapon()
{
    return &static_cast<OBJrebelSecurityTrooperCharacterAI *>(object)->weapon;
}

void OBJrebelSecurityTrooperCharacter::RS_playWeaponSound(int weapon, void *sound_object, int)
{
    RS_eventPlayAtPlace(sound_object, "blaster_laser");
}

int OBJrebelSecurityTrooperCharacter::RS_destroyed(Message *message)
{
    RS_eventPlayFromHitAtObject(this, message, "stormtrooper_die");
    return 1;
}

OBJrebelSecurityTrooperCharacterAI *OBJrebelSecurityTrooperCharacterAI::RS_create(int type)
{
    return new OBJrebelSecurityTrooperCharacterAI(type);
}

void OBJrebelSecurityTrooperCharacterAI::RS_delete()
{
    RS_free();
    delete this;
}

// Updates a computer-controlled rebel security trooper for one frame: his weapon, his state and his AI.
void OBJrebelSecurityTrooperCharacterAI::RS_update()
{
    RS_updateDetail();
    RS_weaponsUpdate(*this);
    OBJcharacterType1::RS_update();
    RS_aiUpdate(frame_seconds);
}

// The name of his model in the level data: the record of a bloke that can become a security trooper has it at another place than the others.
const char *OBJrebelSecurityTrooperCharacterAI::RS_getLevelModelName()
{
    return static_cast<L3DofficerCharacter *>(l3d_obj)->RS_getModelName(L3D_CLASS_BLOKE_REBEL_SNOW_TROOPER);
}

// The name of his model, or 0 if the level data has none.
const char *OBJrebelSecurityTrooperCharacterAI::RS_getModelName()
{
    L3Dcommon *common = l3d_obj->RS_getCommon();

    if (common && common->vrml)
        return common->vrml;
    return 0;
}

int OBJrebelSecurityTrooperCharacterAI::RS_handleMessage(Message *message)
{
    return RS_takeHit(message, 0);
}
