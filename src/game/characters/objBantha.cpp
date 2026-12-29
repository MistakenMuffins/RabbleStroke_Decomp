// The classes OBJbanthaCharacter and OBJbanthaCharacterAI.

class type_info;
#pragma implementation "OBJbanthaCharacter"
#pragma implementation "OBJbanthaCharacterAI"

#include "animation/animation.h"
#include "audio/events.h"
#include "characters/character.h"
#include "globals.h"

extern AnimationSet bantha_animations;
extern const char *const bantha_animation_names[]; // 0: it stands, 1: it walks, 2: it dies
extern const char *const bantha_tiles_animation_names[]; // the same three for a level without a landscape

// Sets up a bantha that the computer controls, with what the level says about it: its AI, its animations and the side that it is on.
void OBJbanthaCharacterAI::RS_initFromLevel(L3Dobject *l3d_obj)
{
    const char *const *names;

    RS_init();
    RS_aiInit(l3d_obj, AI_SETS_ALL, 4);
    if (current_game->has_no_landscape) {
        names = bantha_tiles_animation_names;
        RS_objectAddDrawFlags(this, SHADOW_FAR_DETAIL | SHADOW_ONLY_ON_GROUND, 0);
    } else {
        names = bantha_animation_names;
    }

    AstHandler &animation = *this;
    RS_astLoadAnimations(animation, 53, &bantha_animations, "bantha", names, bantha_animations.name_count, 0);
    RS_astStartPlaying(animation);
    if (affiliation == SIDE_REBEL) {
        RS_objectAddType(this, GRP_TARGET_CLASS_REBEL_TROOPER);
        RS_objectAddType(this, GRP_TARGET_CLASS_REBEL_GROUND_UNIT);
    } else if (affiliation == SIDE_IMPERIAL) {
        RS_objectAddType(this, GRP_TARGET_CLASS_IMPERIAL_TROOPER);
        RS_objectAddType(this, GRP_TARGET_CLASS_IMPERIAL_GROUND_UNIT);
    }
    RS_modelInstanceUpdatePose(model_handle);
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
    RS_aiCollisionAddFlags(nearby, NEARBY_CHARACTER | NEARBY_ENEMY);
    RS_setSoundOn(1);
}

int OBJbanthaCharacter::RS_getStandAnimation()
{
    return 0;
}

int OBJbanthaCharacter::RS_getWalkAnimation()
{
    return 1;
}

int OBJbanthaCharacter::RS_getRunAnimation()
{
    return 1;
}

// The animation of a bantha for how it moves now: it walks, as fast as it moves, or it stands.
int OBJbanthaCharacter::RS_getMoveAnimation(int *flags)
{
    if (transform.speed == 0.0f) {
        *flags = 0;
        return 0;
    }
    *flags = ANIMATION_SPEED_AHEAD;
    return 1;
}

int OBJbanthaCharacter::RS_getDeathAnimation(Message *)
{
    return 2;
}

OBJbanthaCharacterAI *OBJbanthaCharacterAI::RS_create(int type)
{
    return new OBJbanthaCharacterAI(type);
}

void OBJbanthaCharacterAI::RS_delete()
{
    RS_setSoundOn(0);
    RS_free();
    delete this;
}

void OBJbanthaCharacterAI::RS_update()
{
    RS_aiUpdate(frame_seconds);
    OBJcharacter::RS_update();
}

int OBJbanthaCharacterAI::RS_handleMessage(Message *message)
{
    return RS_takeHit(message, 0);
}

OBJcharacter *OBJbanthaCharacterAI::RS_getCharacter()
{
    return this;
}

AstHandler *OBJbanthaCharacterAI::RS_aiGetAnimation()
{
    AstHandler &animation = *this;
    return &animation;
}

int OBJbanthaCharacterAI::RS_getBotKind()
{
    return BOT_TYPE_BANTHA;
}

// Starts or stops the sound of a bantha.
void OBJbanthaCharacterAI::RS_setSoundOn(int is_on)
{
    if (is_on)
        RS_eventTurnOnAtObject(*this, "training_bantha_engine");
    else
        RS_eventTurnOffAtObject(*this, "training_bantha_engine");
}

// A bantha is destroyed: it explodes, and its sound stops.
int OBJbanthaCharacterAI::RS_destroyed(Message *message)
{
    RS_eventPlayFromHitAtObject(this, message, "training_bantha_xplo");
    RS_eventTurnOffAtObject(*this, "training_bantha_engine");
    return 1;
}
