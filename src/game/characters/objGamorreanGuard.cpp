// The classes OBJgamorreanGuardCharacter and OBJgamorreanGuardCharacterAI.

class type_info;
#pragma implementation "OBJgamorreanGuardCharacter"
#pragma implementation "OBJgamorreanGuardCharacterAI"

#include "animation/animation.h"
#include "audio/events.h"
#include "characters/character.h"
#include "globals.h"

// Numbers of his animations, in the order of gamorrean_guard_animation_names.
enum {
    GUARD_STANDS = 0,
    GUARD_WALKS = 1,
    GUARD_CHOPS_LEFT = 2,
    GUARD_CHOPS_RIGHT = 3,
    GUARD_DIES_FORWARDS = 4,
    GUARD_DIES_BACKWARDS = 5,
    GUARD_TURNS_LEFT = 6,
    GUARD_TURNS_RIGHT = 7
};

extern AnimationSet gamorrean_guard_animations;
extern const char *const gamorrean_guard_animation_names[];

int OBJgamorreanGuardCharacter::RS_getStandAnimation()
{
    return GUARD_STANDS;
}

int OBJgamorreanGuardCharacter::RS_getWalkAnimation()
{
    return GUARD_WALKS;
}

// He has none for running.
int OBJgamorreanGuardCharacter::RS_getRunAnimation()
{
    return GUARD_WALKS;
}

// The animation of a Gamorrean guard for how he moves now: he walks at any speed.
int OBJgamorreanGuardCharacter::RS_getMoveAnimation(int *flags)
{
    *flags = ANIMATION_SPEED_AHEAD;
    return transform.speed != 0.0f ? GUARD_WALKS : GUARD_STANDS;
}

int OBJgamorreanGuardCharacter::RS_getMeleeAnimation()
{
    return GUARD_CHOPS_LEFT;
}

int OBJgamorreanGuardCharacter::RS_getSecondMeleeAnimation()
{
    return GUARD_CHOPS_RIGHT;
}

// The animation for the death of a Gamorrean guard: he falls forwards or backwards, at random.
int OBJgamorreanGuardCharacter::RS_getDeathAnimation(Message *)
{
    return RS_randInt() & 0x80 ? GUARD_DIES_FORWARDS : GUARD_DIES_BACKWARDS;
}

int OBJgamorreanGuardCharacter::RS_getTurnLeftAnimation()
{
    return GUARD_TURNS_LEFT;
}

int OBJgamorreanGuardCharacter::RS_getTurnRightAnimation()
{
    return GUARD_TURNS_RIGHT;
}

// He dies: plays the same sound as for a stormtrooper.
int OBJgamorreanGuardCharacter::RS_destroyed(Message *message)
{
    RS_eventPlayFromHitAtObject(this, message, "stormtrooper_die");
    return 1;
}

OBJgamorreanGuardCharacterAI *OBJgamorreanGuardCharacterAI::RS_create(int type)
{
    return new OBJgamorreanGuardCharacterAI(type);
}

void OBJgamorreanGuardCharacterAI::RS_delete()
{
    RS_free();
    delete this;
}

// Sets up a Gamorrean guard: his model, his AI, his animations and what may aim at him.
void OBJgamorreanGuardCharacterAI::RS_initFromLevel(L3Dobject *l3d_obj)
{
    AstHandler &animation = *this;

    RS_init();
    RS_aiInit(l3d_obj, AI_SETS_ALL, 4);
    RS_astLoadAnimations(animation, 48, &gamorrean_guard_animations, "gamorreanGuard", gamorrean_guard_animation_names,
                         gamorrean_guard_animations.name_count, 0);
    RS_astStartPlaying(animation);
    RS_objectAddType(this, GRP_TARGET_CLASS_IMPERIAL_TROOPER);
    RS_objectAddType(this, GRP_TARGET_CLASS_IMPERIAL_GROUND_UNIT);
    RS_modelInstanceUpdatePose(model_handle);
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
    RS_aiCollisionAddFlags(nearby, NEARBY_CHARACTER | NEARBY_ENEMY);
}

void OBJgamorreanGuardCharacterAI::RS_update()
{
    RS_aiUpdate(frame_seconds);
    OBJcharacter::RS_update();
}

int OBJgamorreanGuardCharacterAI::RS_handleMessage(Message *message)
{
    return RS_takeHit(message, 0);
}

OBJcharacter *OBJgamorreanGuardCharacterAI::RS_getCharacter()
{
    return this;
}

AstHandler *OBJgamorreanGuardCharacterAI::RS_aiGetAnimation()
{
    AstHandler &animation = *this;
    return &animation;
}

int OBJgamorreanGuardCharacterAI::RS_getBotKind()
{
    return BOT_TYPE_GAMORREAN_GUARD;
}

int OBJgamorreanGuardCharacterAI::RS_getBotFlags()
{
    return BOT_FIGHTS_CLOSE | BOT_NEVER_GIVES_WAY | BOT_NEVER_CROUCHES;
}

// How much damage it does when it hits from close by.
int OBJgamorreanGuardCharacterAI::RS_getCloseDamage()
{
    return 100;
}
