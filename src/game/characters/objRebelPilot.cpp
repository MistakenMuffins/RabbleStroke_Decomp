// The classes OBJrebelPilotCharacter, AIMOVErebelPilotCharacter and OBJrebelPilotCharacterAI.

class type_info;
#pragma implementation "OBJrebelPilotCharacter"
#pragma implementation "AIMOVErebelPilotCharacter"
#pragma implementation "OBJrebelPilotCharacterAI"

#include "characters/character.h"
#include "globals.h"
#include "models/model.h"
#include "objects/object.h"
#include "player/player.h"

// Numbers of his animations, in the order of both lists of names. The list has one more for standing, 2.
enum {
    PILOT_STANDS = 0,
    PILOT_RUNS = 1
};

extern AnimationSet rebel_pilot_low_animations;
extern const char *const rebel_pilot_low_animation_names[];
extern AnimationSet rebel_pilot_high_animations;
extern const char *const rebel_pilot_high_animation_names[];

// Sets up a rebel pilot without his model and his animations.
void OBJrebelPilotCharacter::RS_init()
{
    OBJcharacter::RS_init();
    node_names = reinterpret_cast<const NodeNames *>(rebel_pilot_node_names); // only the entry that ends the list
    picture_kind = BLOKE_REBEL_SNOW_TROOPER;
}

// Removes only his model, not what else OBJcharacter::RS_free removes.
void OBJrebelPilotCharacter::RS_free()
{
    if (model_handle) {
        RS_modelInstanceRemove(model_handle);
        model_handle = 0;
    }
}

void OBJrebelPilotCharacter::RS_update()
{
    OBJcharacter::RS_update();
}

int OBJrebelPilotCharacter::RS_getStandAnimation()
{
    return PILOT_STANDS;
}

int OBJrebelPilotCharacter::RS_getWalkAnimation()
{
    return PILOT_STANDS;
}

int OBJrebelPilotCharacter::RS_getRunAnimation()
{
    return PILOT_STANDS;
}

// He runs at any speed, even when he stands.
int OBJrebelPilotCharacter::RS_getMoveAnimation(int *flags)
{
    *flags = 0;
    return PILOT_RUNS;
}

// Gives a computer-controlled rebel pilot the animations for the model with little detail.
void OBJrebelPilotCharacter::RS_initLowAnimation()
{
    RS_astLoadAnimations(*this, 25, &rebel_pilot_low_animations, "rebelPilotCharacterLowDetailAI", rebel_pilot_low_animation_names,
                         rebel_pilot_low_animations.name_count, 0);
}

// Gives a computer-controlled rebel pilot the animations for the model with much detail.
void OBJrebelPilotCharacter::RS_initHighAnimation()
{
    RS_astLoadAnimations(*this, 26, &rebel_pilot_high_animations, "rebelPilotCharacterHighDetailAI", rebel_pilot_high_animation_names,
                         rebel_pilot_high_animations.name_count, 0);
}

// Gives a computer-controlled rebel pilot the animations for his second model, for that with little detail.
void OBJrebelPilotCharacter::RS_initSecondLowAnimation()
{
    RS_astAddSecondModel(*this, 25, "rebelPilotCharacterLowDetailAI", rebel_pilot_low_animation_names, rebel_pilot_low_animations.name_count,
                         &far_model_instance);
}

// Gives a computer-controlled rebel pilot the animations for his second model, for that with much detail.
void OBJrebelPilotCharacter::RS_initSecondHighAnimation()
{
    RS_astAddSecondModel(*this, 26, "rebelPilotCharacterHighDetailAI", rebel_pilot_high_animation_names, rebel_pilot_high_animations.name_count,
                         &far_model_instance);
}

const char *const *OBJrebelPilotCharacter::RS_getAnimationNames()
{
    return rebel_pilot_high_animation_names;
}

OBJcharacter *AIMOVErebelPilotCharacter::RS_getCharacter()
{
    return static_cast<OBJcharacter *>(object);
}

AIfire *AIMOVErebelPilotCharacter::RS_getMainWeapon()
{
    return &static_cast<OBJrebelPilotCharacterAI *>(object)->weapon;
}

OBJrebelPilotCharacterAI *OBJrebelPilotCharacterAI::RS_create(int type)
{
    return new OBJrebelPilotCharacterAI(type);
}

void OBJrebelPilotCharacterAI::RS_delete()
{
    RS_free();
    delete this;
}

// Sets up a computer-controlled rebel pilot: the character itself, his AI and his model. Without a bot his AI fires his weapon by
// itself.
void OBJrebelPilotCharacterAI::RS_initFromLevel(void *record)
{
    RS_init();
    RS_aiInit(record, AI_SETS_SIDE, 4);
    RS_characterLoadModel(this);
    if (!bot) {
        weapon.RS_set(this, -1, record, 0);
        RS_addWeapon(&weapon);
    }
    RS_modelInstanceUpdatePose(model_handle);
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
    character_flags |= CHARACTER_FLAG_1;
}

// Updates a computer-controlled rebel pilot for one frame: his state and his AI.
void OBJrebelPilotCharacterAI::RS_update()
{
    AI &ai = *this;

    RS_updateDetail();
    OBJcharacter::RS_update();
    RS_aiUpdate(frame_seconds);
    RS_debugTextPrintAt(&transform.position, 0, "POOOO %x", ai.l3d_obj);
}

const char *OBJrebelPilotCharacterAI::RS_getLevelModelName()
{
    return RS_getModelName();
}

// The name of his model, or 0 if the level data has none.
const char *OBJrebelPilotCharacterAI::RS_getModelName()
{
    L3Dcommon *common = l3d_obj->RS_getCommon();

    if (common && common->vrml)
        return common->vrml;
    return 0;
}

int OBJrebelPilotCharacterAI::RS_handleMessage(Message *message)
{
    return RS_takeHit(message, 0);
}
