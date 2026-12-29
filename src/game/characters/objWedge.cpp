// The classes OBJwedgeCharacterIKAI, OBJlukeCharacterIK and OBJwedgeCharacterIK.

class type_info;
#pragma implementation "OBJwedgeCharacterIKAI"
#pragma implementation "OBJlukeCharacterIK"
#pragma implementation "OBJwedgeCharacterIK"

#include "characters/character.h"
#include "characters/wedge_ai.h"
#include "globals.h"

OBJwedgeCharacterIKAI *OBJwedgeCharacterIKAI::RS_create(int type)
{
    return new OBJwedgeCharacterIKAI(type);
}

void OBJwedgeCharacterIKAI::RS_delete()
{
    RS_free();
    delete this;
}

// Sets up Wedge when the computer controls him: the character itself, his AI, his animation and his weapon.
void OBJwedgeCharacterIKAI::RS_initFromLevel(void *record)
{
    RS_init();
    RS_aiInit(record, AI_SETS_ALL, 4);
    RS_modelInstanceUpdatePose(model_handle);
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
    RS_astStartPlaying(*this);
    RS_characterSetWeaponType(this, OBJcharacterWeapon::WEAPON_TYPE_RIFLE, 0);
    RS_aiCollisionAddFlags(nearby, NEARBY_CHARACTER | NEARBY_FRIEND);
}

// Updates Wedge on foot for one frame when the computer controls him: his AI, then the version that he shares with Luke.
void OBJwedgeCharacterIKAI::RS_update()
{
    RS_aiUpdate(frame_seconds);
    RS_lukeUpdate(*this);
}

AIMOVE *OBJwedgeCharacterIKAI::RS_getAi()
{
    return this;
}

int OBJwedgeCharacterIKAI::RS_handleMessage(Message *message)
{
    return RS_takeHit(message, 0);
}

int OBJwedgeCharacterIKAI::RS_getBotFlags()
{
    return BOT_GROUND_LIKE_PLAYER;
}

// Wedge has the animations of Luke when the computer controls him.
void OBJwedgeCharacterIKAI::RS_getAnimationClass(const char **class_name, int *clips)
{
    RS_lukeGetAiAnimationClass(this, class_name, clips);
}

const char *const *OBJwedgeCharacterIKAI::RS_getAnimationNames()
{
    return sarkli_animation_names;
}
