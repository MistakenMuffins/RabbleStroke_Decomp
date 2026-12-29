// The classes OBJsarkliCharacterIKAI and OBJsarkliCharacterIK.

class type_info;
#pragma implementation "OBJsarkliCharacterIKAI"
#pragma implementation "OBJsarkliCharacterIK"
#pragma implementation "OBJlukeCharacterIK"

#include "characters/character.h"
#include "characters/wedge_ai.h"
#include "globals.h"

// Sarkli has the animations of Luke when the computer controls him.
template <> void OBJsarkliCharacterIK<LukeCharacter>::RS_getAnimationClass(const char **class_name, int *clips)
{
    RS_lukeGetAiAnimationClass(this, class_name, clips);
}

template <> const char *const *OBJsarkliCharacterIK<LukeCharacter>::RS_getAnimationNames()
{
    return sarkli_animation_names;
}

OBJsarkliCharacterIKAI *OBJsarkliCharacterIKAI::RS_create(int type)
{
    return new OBJsarkliCharacterIKAI(type);
}

void OBJsarkliCharacterIKAI::RS_delete()
{
    RS_free();
    delete this;
}

// Sets up Sarkli when the computer controls him: the character itself, his AI, his animation and his weapon, a rifle.
void OBJsarkliCharacterIKAI::RS_initFromLevel(void *record)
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

// Updates Sarkli for one frame when the computer controls him: the same as for Luke, then his AI.
void OBJsarkliCharacterIKAI::RS_update()
{
    RS_lukeUpdate(*this);
    RS_aiUpdate(frame_seconds);
}

AIMOVE *OBJsarkliCharacterIKAI::RS_getAi()
{
    return this;
}

int OBJsarkliCharacterIKAI::RS_handleMessage(Message *message)
{
    return RS_takeHit(message, 0);
}

template <class CHARACTER>
OBJsarkliCharacterIK<CHARACTER>::OBJsarkliCharacterIK(int type) : CHARACTER(type)
{
}

template <class CHARACTER>
OBJsarkliCharacterIK<CHARACTER>::~OBJsarkliCharacterIK()
{
}
