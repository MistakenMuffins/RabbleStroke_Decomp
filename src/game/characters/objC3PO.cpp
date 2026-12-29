// The classes OBJc3POCharacter, OBJc3POCharacterAI and AIMOVEc3POCharacter.

class type_info;
#pragma implementation "OBJc3POCharacter"
#pragma implementation "OBJc3POCharacterAI"
#pragma implementation "AIMOVEc3POCharacter"

#include "characters/character.h"
#include "globals.h"
#include "models/model.h"
#include "objects/object.h"
#include "player/player.h"

extern const ModelNameEntry c3po_node_names[1];
extern AnimationSet c3po_animations;
extern const char *const c3po_animation_names[]; // 0 to 2: he stands, 3: he is hit

void OBJc3POCharacter::RS_init()
{
    OBJcharacter::RS_init();
    node_names = reinterpret_cast<const NodeNames *>(c3po_node_names); // only the entry that ends the list
    picture_kind = BLOKE_REBEL_SNOW_TROOPER;
}

void OBJc3POCharacter::RS_free()
{
    if (model_handle) {
        RS_modelInstanceRemove(model_handle);
        model_handle = 0;
    }
}

void OBJc3POCharacter::RS_update()
{
    OBJcharacter::RS_update();
}

int OBJc3POCharacter::RS_getStandAnimation()
{
    return 0;
}

int OBJc3POCharacter::RS_getWalkAnimation()
{
    return 0;
}

int OBJc3POCharacter::RS_getRunAnimation()
{
    return 0;
}

int OBJc3POCharacter::RS_getMoveAnimation(int *flags)
{
    *flags = 0;
    return 1;
}

void OBJc3POCharacter::RS_initLowAnimation()
{
}

void OBJc3POCharacter::RS_initHighAnimation()
{
}

const char *const *OBJc3POCharacter::RS_getAnimationNames()
{
    return 0;
}

OBJc3POCharacterAI *OBJc3POCharacterAI::RS_create(int type)
{
    return new OBJc3POCharacterAI(type);
}

void OBJc3POCharacterAI::RS_delete()
{
    RS_free();
    delete this;
}

void OBJc3POCharacterAI::RS_initFromLevel(L3Dobject *l3d_obj)
{
    AstHandler &animation = *this;

    RS_init();
    RS_aiInit(l3d_obj, AI_SETS_ALL, 4);
    RS_astLoadAnimations(animation, 49, &c3po_animations, "c3POAI", c3po_animation_names, c3po_animations.name_count, 0);
    RS_astStartPlaying(animation);
    RS_objectAddDrawFlags(this, SHADOW_FAR_DETAIL, 0);
    RS_modelInstanceUpdatePose(model_handle);
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
    character_flags |= CHARACTER_FLAG_1;
}

// Updates C-3PO for one frame. When his animation is over, he starts one of the three for standing, by chance.
void OBJc3POCharacterAI::RS_update()
{
    AstHandler &animation = *this;

    OBJcharacter::RS_update();
    if (RS_astGetProgress(&animation) >= 1.0f)
        RS_astPlay(animation, RS_randIntMax(2), 1.0f, 0);
}

const char *OBJc3POCharacterAI::RS_getLevelModelName()
{
    return RS_getModelName();
}

const char *OBJc3POCharacterAI::RS_getModelName()
{
    L3Dcommon *common = l3d_obj->RS_getCommon();

    if (common && common->vrml)
        return common->vrml;
    return 0;
}

// C-3PO gets a message, such as a hit: he plays his animation for a hit, whatever the message says.
int OBJc3POCharacterAI::RS_handleMessage(Message *message)
{
    RS_astPlay(*this, 3, 1.0f, 0);
    return RS_takeHit(message, 0);
}
