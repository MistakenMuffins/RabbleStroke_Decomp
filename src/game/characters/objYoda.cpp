// The classes OBJyodaCharacter and OBJyodaCharacterAI.

class type_info;
#pragma implementation "OBJyodaCharacter"
#pragma implementation "OBJyodaCharacterAI"
#pragma implementation "R3instCallback"

#include "animation/animation.h"
#include "characters/character.h"
#include "globals.h"

// His animations. From YODA_ANIMATION_SPEAKS_270 on they are those with which he speaks a line.
enum {
    YODA_ANIMATION_STAND = 0,
    YODA_ANIMATION_WALK = 2,
    YODA_ANIMATION_LEVITATE = 6, // he holds something in the air
    YODA_ANIMATION_SPEAKS_270 = 7,
    YODA_ANIMATION_SPEAKS_283 = 8,
    YODA_ANIMATION_SPEAKS_296 = 9,
    YODA_ANIMATION_SPEAKS_297 = 10,
    YODA_ANIMATION_SPEAKS_298 = 11,
    YODA_ANIMATION_SPEAKS_304 = 12,
    YODA_ANIMATION_SPEAKS_305 = 13,
    YODA_ANIMATION_SPEAKS_306 = 14,
    YODA_ANIMATION_SPEAKS_309 = 15
};

extern const AnimationSet yoda_animations;
extern const char *const yoda_animation_names[];

void OBJyodaCharacter::RS_delete()
{
    RS_free();
    delete this;
}

int OBJyodaCharacter::RS_getStandAnimation()
{
    return YODA_ANIMATION_STAND;
}

int OBJyodaCharacter::RS_getWalkAnimation()
{
    return YODA_ANIMATION_WALK;
}

int OBJyodaCharacter::RS_getRunAnimation()
{
    return YODA_ANIMATION_WALK;
}

// The animation of Yoda for moving as fast as he does now: the one for walking, or that for standing.
int OBJyodaCharacter::RS_getMoveAnimation(int *flags)
{
    if (transform.speed == 0.0f) {
        *flags = 0;
        return YODA_ANIMATION_STAND;
    }
    *flags = ANIMATION_SPEED_AHEAD;
    return YODA_ANIMATION_WALK;
}

// The animation that he plays when he turns to an object (BOT_FACE_OBJECT): he levitates something.
int OBJyodaCharacter::RS_getFaceObjectAnimation()
{
    return YODA_ANIMATION_LEVITATE;
}

// From which speed on Yoda counts as moving.
float OBJyodaCharacter::RS_getLeastWalkSpeed()
{
    return 0.1f;
}

// Yoda has another model: which of its parts the animations on top of others move is loaded for that.
void OBJyodaCharacter::RS_onModelChanged()
{
    RS_astLoadPartWeights(*this, model_handle);
}

OBJyodaCharacterAI *OBJyodaCharacterAI::RS_create(int type)
{
    return new OBJyodaCharacterAI(type);
}

// Sets up Yoda: his AI, his model and his animations.
void OBJyodaCharacterAI::RS_initFromLevel(L3Dobject *l3d_obj)
{
    RS_objectAddCallback(this, this);
    RS_init();
    RS_aiInit(l3d_obj, AI_SETS_ALL, 4);
    RS_astLoadAnimations(*this, 52, &yoda_animations, "yoda", yoda_animation_names, yoda_animations.name_count, AST_HAS_OVERLAY | AST_FADES_OVERLAY);
    RS_astStartPlaying(*this);
    RS_modelInstanceUpdatePose(model_handle);
    RS_objectAddType(this, GRP_DESTRUCTIBLE); // other characters, like the ewoks, get this type too
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
    RS_aiCollisionAddFlags(nearby, NEARBY_CHARACTER | NEARBY_FRIEND);
}

// Updates the Yoda of the computer for one frame: first what he wants to do, then the character.
void OBJyodaCharacterAI::RS_update()
{
    is_yoda_updating = 1; // nothing reads this
    RS_aiUpdate(frame_seconds);
    OBJcharacter::RS_update();
    is_yoda_updating = 0;
}

int OBJyodaCharacterAI::RS_getBotKind()
{
    return BOT_TYPE_YODA;
}

int OBJyodaCharacterAI::RS_handleMessage(Message *message)
{
    return RS_takeHit(message, 0);
}

// An event of the level's script for Yoda: he moves as he speaks one of his lines, on top of what he plays. event: the number of the line.
void OBJyodaCharacterAI::RS_userEvent(unsigned int, int event, float)
{
    int animation;

    switch (event) {
    case 270:
        animation = YODA_ANIMATION_SPEAKS_270;
        break;
    case 283:
        animation = YODA_ANIMATION_SPEAKS_283;
        break;
    case 296:
        animation = YODA_ANIMATION_SPEAKS_296;
        break;
    case 297:
        animation = YODA_ANIMATION_SPEAKS_297;
        break;
    case 298:
        animation = YODA_ANIMATION_SPEAKS_298;
        break;
    case 304:
        animation = YODA_ANIMATION_SPEAKS_304;
        break;
    case 305:
        animation = YODA_ANIMATION_SPEAKS_305;
        break;
    case 306:
        animation = YODA_ANIMATION_SPEAKS_306;
        break;
    case 309:
        animation = YODA_ANIMATION_SPEAKS_309;
        break;
    default:
        return;
    }
    RS_astStartOverlay(*this, animation, 1.0f, 0, 1.0f);
}
