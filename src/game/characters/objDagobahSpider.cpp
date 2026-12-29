// The classes OBJdagobahSpiderCharacter and OBJdagobahSpiderCharacterAI.

class type_info;
#pragma implementation "OBJdagobahSpiderCharacter"
#pragma implementation "OBJdagobahSpiderCharacterAI"

#include "ai/ai_collision.h"
#include "animation/animation.h"
#include "audio/events.h"
#include "characters/character.h"
#include "globals.h"

// Numbers of its animations, in the order of dagobah_spider_animation_names.
enum {
    SPIDER_STANDS = 0,
    SPIDER_WALKS = 1,
    SPIDER_ATTACKS = 4,
    SPIDER_DIES_5 = 5,
    SPIDER_DIES_6 = 6
};

extern const AnimationSet dagobah_spider_animations;
extern const char *const dagobah_spider_animation_names[];

// Sets up a spider of Dagobah that the computer controls from the level data.
void OBJdagobahSpiderCharacterAI::RS_initFromLevel(L3Dobject *l3d_obj)
{
    AstHandler &animation = *this;

    RS_init();
    last_speed = 0.0f;
    RS_setSoundOn(1);
    RS_aiInit(l3d_obj, AI_SETS_ALL, 4);
    RS_astLoadAnimations(animation, 47, &dagobah_spider_animations, "dagobahSpider", dagobah_spider_animation_names,
                         dagobah_spider_animations.name_count, 0);
    RS_astStartPlaying(animation);
    RS_objectAddType(this, GRP_TARGET_CLASS_IMPERIAL_TROOPER);
    RS_objectAddType(this, GRP_TARGET_CLASS_IMPERIAL_GROUND_UNIT);
    RS_modelInstanceUpdatePose(model_handle);
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
    RS_aiCollisionAddFlags(nearby, NEARBY_CHARACTER | NEARBY_ENEMY);
    RS_aiCollisionSetRadius(&nearby, 0.3f);
}

OBJdagobahSpiderCharacterAI *OBJdagobahSpiderCharacterAI::RS_create(int type)
{
    return new OBJdagobahSpiderCharacterAI(type);
}

void OBJdagobahSpiderCharacter::RS_showHit(Message *message)
{
    RS_eventPlayFromHitAtObject(this, message, "VFX_dagobahSpiderHit");
}

void OBJdagobahSpiderCharacterAI::RS_delete()
{
    RS_setSoundOn(0);
    RS_free();
    delete this;
}

// Updates a spider of Dagobah that the computer controls for one frame: its AI, what all characters do, and the sound that it makes only while it moves.
void OBJdagobahSpiderCharacterAI::RS_update()
{
    RS_aiUpdate(frame_seconds);
    OBJcharacter::RS_update();
    float speed = transform.speed;
    if (speed != 0.0f) {
        if (last_speed == 0.0f)
            RS_eventTurnOnAtObject(*this, "dagobah_spider_moving");
    } else if (last_speed != 0.0f) {
        RS_eventTurnOffAtObject(*this, "dagobah_spider_moving");
    }
    last_speed = speed;
}

int OBJdagobahSpiderCharacterAI::RS_getStandAnimation()
{
    return SPIDER_STANDS;
}

int OBJdagobahSpiderCharacterAI::RS_getWalkAnimation()
{
    return SPIDER_WALKS;
}

// It has none for running.
int OBJdagobahSpiderCharacterAI::RS_getRunAnimation()
{
    return SPIDER_WALKS;
}

// The animation of a spider of Dagobah for how it moves now: walking at any speed.
int OBJdagobahSpiderCharacterAI::RS_getMoveAnimation(int *flags)
{
    if (transform.speed == 0.0f) {
        *flags = 0;
        return SPIDER_STANDS;
    }
    *flags = ANIMATION_SPEED_AHEAD;
    return SPIDER_WALKS;
}

int OBJdagobahSpiderCharacterAI::RS_getMeleeAnimation()
{
    return SPIDER_ATTACKS;
}

int OBJdagobahSpiderCharacterAI::RS_getSecondMeleeAnimation()
{
    return SPIDER_ATTACKS;
}

// The animation with which a spider of Dagobah dies: one of two by chance.
int OBJdagobahSpiderCharacterAI::RS_getDeathAnimation(Message *)
{
    return (RS_randInt() & 0x80) == 0 ? SPIDER_DIES_6 : SPIDER_DIES_5;
}

int OBJdagobahSpiderCharacterAI::RS_handleMessage(Message *message)
{
    return RS_takeHit(message, 0);
}

OBJcharacter *OBJdagobahSpiderCharacterAI::RS_getCharacter()
{
    return this;
}

AstHandler *OBJdagobahSpiderCharacterAI::RS_aiGetAnimation()
{
    AstHandler &animation = *this;
    return &animation;
}

int OBJdagobahSpiderCharacterAI::RS_getBotKind()
{
    return BOT_TYPE_DAGOBAH_SPIDER;
}

int OBJdagobahSpiderCharacterAI::RS_getBotFlags()
{
    return BOT_FIGHTS_CLOSE | BOT_NEVER_GIVES_WAY | BOT_NEVER_CROUCHES;
}

// How much damage it does when it hits from close by.
int OBJdagobahSpiderCharacterAI::RS_getCloseDamage()
{
    return 12;
}

// Starts or stops the sound that a spider of Dagobah always makes.
void OBJdagobahSpiderCharacterAI::RS_setSoundOn(int is_on)
{
    if (is_on)
        RS_eventTurnOnAtObject(*this, "dagobah_spider_engine");
    else
        RS_eventTurnOffAtObject(*this, "dagobah_spider_engine");
}
