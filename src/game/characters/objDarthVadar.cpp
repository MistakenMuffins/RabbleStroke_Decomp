// The classes OBJdarthVadarCharacter and OBJdarthVadarCharacterAI.

class type_info;
#pragma implementation "OBJdarthVadarCharacter"
#pragma implementation "OBJdarthVadarCharacterAI"

#include "animation/animation.h"
#include "audio/events.h"
#include "characters/character.h"
#include "globals.h"
#include "objects/cloth.h"
#include "player/player_kinds.h"
#include "sky/sky.h"
#include "system/array_code.h"

// Numbers of his animations, in the order of darth_vader_animation_names.
enum {
    VADER_STANDS = 0,
    VADER_WALKS = 1
};

extern const NodeNames darth_vader_parts;

// The cape of Darth Vader, or 0.
CLOTHmanager *OBJdarthVadarCharacter::RS_getCape()
{
    return cape;
}

// The cape of Darth Vader, or 0.
CLOTHmanager *OBJdarthVadarCharacter::RS_getCapeConst()
{
    return cape;
}

// Sets up Darth Vader without his animations: he can't be locked on to, and his sound starts.
void OBJdarthVadarCharacter::RS_init()
{
    node_names = &darth_vader_parts;
    cape = 0;
    OBJcharacter::RS_init();
    picture_kind = BLOKE_STORMTROOPER;
    RS_objectAddType(this, GRP_TARGET_CLASS_IMPERIAL_TROOPER);
    RS_objectAddType(this, GRP_TARGET_CLASS_IMPERIAL_GROUND_UNIT);
    object_flags |= OBJECT_NO_LOCK_ON;
    RS_setSoundOn(1);
}

// Sets up Darth Vader without an AI, with his animations.
void OBJdarthVadarCharacter::RS_initModel()
{
    AstHandler &animation = *this;

    RS_init();
    RS_astLoadAnimations(animation, 45, &darth_vader_animations, "DarthVadarCharacterAI", darth_vader_animation_names,
                         darth_vader_animations.name_count, 0);
    RS_astSetEventCallback(animation, RS_characterStepCallback);
}

// Removes what belongs to Darth Vader: what all characters have, and what RS_freeCape deletes.
void OBJdarthVadarCharacter::RS_free()
{
    RS_setSoundOn(0);
    OBJcharacter::RS_free();
    RS_freeCape();
}

// Makes the cape of Darth Vader. Its cloth is taken along at once when he moves, and no point of it gets further than 0.25 from its place in the
// animation.
void OBJdarthVadarCharacter::RS_createCape()
{
    cape = CLOTHmanager::RS_create(this);
    if (cape) {
        for (unsigned int i = 0; i < cape->cloths.RS_getCount(); i++) {
            CLOTH *cloth = cape->cloths[i];
            cloth->limits_hold = 0;
            cloth->hold = 0.25f;
            cloth->moves_along = 1;
        }
    }
}

// Lets the cape of Darth Vader hang as it does at first.
void OBJdarthVadarCharacter::RS_resetCape()
{
    if (cape)
        cape->RS_reset();
}

// Deletes the cape of Darth Vader.
void OBJdarthVadarCharacter::RS_freeCape()
{
    if (cape) {
        delete cape;
        cape = 0;
    }
}

// Updates Darth Vader for one frame: what all characters do, and his cape.
void OBJdarthVadarCharacter::RS_update()
{
    OBJcharacter::RS_update();
    if (cape)
        cape->RS_update(frame_seconds);
}

// Starts or stops the sound that Darth Vader always makes.
void OBJdarthVadarCharacter::RS_setSoundOn(int is_on)
{
    if (is_on)
        RS_eventTurnOnAtObject(*this, "vader_engine");
    else
        RS_eventTurnOffAtObject(*this, "vader_engine");
}

// Darth Vader's foot touches the ground: plays a footstep at the node of his model that RS_getFootNode gives, or at himself if there is none, but only while he
// walks.
void OBJdarthVadarCharacter::RS_playFootstep(int foot, int, int is_down)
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
    if (current_animation == VADER_WALKS)
        RS_footstepPlay(place, 1, 1, 1);
}

int OBJdarthVadarCharacter::RS_getStandAnimation()
{
    return VADER_STANDS;
}

int OBJdarthVadarCharacter::RS_getWalkAnimation()
{
    return VADER_WALKS;
}

// He has none for running.
int OBJdarthVadarCharacter::RS_getRunAnimation()
{
    return VADER_WALKS;
}

// The animation of Darth Vader for how he moves now: he walks at any speed.
int OBJdarthVadarCharacter::RS_getMoveAnimation(int *flags)
{
    *flags = ANIMATION_SPEED_AHEAD;
    return transform.speed != 0.0f ? VADER_WALKS : VADER_STANDS;
}

OBJdarthVadarCharacterAI *OBJdarthVadarCharacterAI::RS_create(int type)
{
    return new OBJdarthVadarCharacterAI(type);
}

void OBJdarthVadarCharacterAI::RS_delete()
{
    RS_free();
    delete this;
}

// Sets up a Darth Vader that the computer controls from the level data.
void OBJdarthVadarCharacterAI::RS_initFromLevel(L3Dobject *l3d_obj)
{
    AstHandler &animation = *this;

    RS_init();
    RS_aiInit(l3d_obj, AI_SETS_ALL, 4);
    RS_astLoadAnimations(animation, 45, &darth_vader_animations, "DarthVadarCharacterAI", darth_vader_animation_names,
                         darth_vader_animations.name_count, 0);
    RS_astStartPlaying(animation);
    RS_astSetEventCallback(animation, RS_characterStepCallback);
    RS_modelInstanceUpdatePose(model_handle);
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
}

// Updates a Darth Vader that the computer controls for one frame. After the AI it does the same as OBJdarthVadarCharacter::RS_update.
void OBJdarthVadarCharacterAI::RS_update()
{
    RS_aiUpdate(frame_seconds);
    OBJcharacter::RS_update();
    if (cape)
        cape->RS_update(frame_seconds);
}

int OBJdarthVadarCharacterAI::RS_getBotFlags()
{
    return BOT_NEVER_RUNS_AWAY;
}

AIMOVE *OBJdarthVadarCharacterAI::RS_getAi()
{
    return this;
}

int OBJdarthVadarCharacterAI::RS_handleMessage(Message *message)
{
    return RS_takeHit(message, 0);
}

const char *const *OBJdarthVadarCharacterAI::RS_getAnimationNames()
{
    return darth_vader_animation_names;
}
