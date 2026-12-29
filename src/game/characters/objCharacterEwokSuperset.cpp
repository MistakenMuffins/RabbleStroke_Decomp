// The Ewoks, Jawas and Ugnaughts: the classes OBJcharacterEwokSuperset, OBJcharacterEwokSupersetAI, and those of the three with an AI.

class type_info;
#pragma implementation "OBJjawaCharacterAI"
#pragma implementation "OBJcharacterEwokSuperset"
#pragma implementation "OBJjawaCharacter"
#pragma implementation "OBJcharacterEwokSupersetAI"
#pragma implementation "OBJugnaughtCharacterAI"
#pragma implementation "OBJugnaughtCharacter"

#include "animation/animation.h"
#include "characters/character.h"
#include "globals.h"
#include "player/player.h"

// Their animations, in ewok_animation_names.
enum {
    EWOK_ANIMATION_STAND = 0,
    EWOK_ANIMATION_RUN = 1, // for walking, too
    EWOK_ANIMATION_DEATH_1 = 2,
    EWOK_ANIMATION_DEATH_2 = 3
};

template <> void OBJcharacterEwokSuperset<OBJcharacter>::RS_init();

extern const AnimationSet ewok_animations;
extern const char *const ewok_animation_names[]; // "grndEwoks_stand", "grndEwoks_run" and two deaths
extern const NodeNames ewok_node_names;

// Sets up an Ewok, a Jawa or an Ugnaught from the level data: its AI, its model, its animations, and the types by which others find it as a target.
// CHARACTER is one of the three classes with an AI.
template <class CHARACTER>
inline void RS_initEwokFromLevel(CHARACTER *character, void *record)
{
    character->RS_init();
    character->RS_aiInit(record, AI_SETS_SIDE, 4);
    RS_objectSetModelByName(character, character->RS_getOwnModelName(), 4, 0);

    if (character->affiliation == SIDE_REBEL) {
        RS_objectAddType(character, GRP_TARGET_CLASS_REBEL_TROOPER);
        RS_objectAddType(character, GRP_TARGET_CLASS_REBEL_GROUND_UNIT);
    } else if (character->affiliation == SIDE_IMPERIAL) {
        RS_objectAddType(character, GRP_TARGET_CLASS_IMPERIAL_TROOPER);
        RS_objectAddType(character, GRP_TARGET_CLASS_IMPERIAL_GROUND_UNIT);
    }

    RS_astLoadAnimations(*character, 39, &ewok_animations, "ewokCharacter", ewok_animation_names, ewok_animations.name_count, 1);
    RS_characterLoadModel(character);
    RS_objectAddDrawFlags(character, SHADOW_FAR_DETAIL, 0);
    RS_modelInstanceUpdatePose(character->model_handle);
    RS_objectAddType(character, GRP_DESTRUCTIBLE);
    character->tree_item = RS_collideAddObject(character);
    RS_objectFindRooms(character);
    RS_characterLoadPictures(character);
}

void OBJewokCharacterAI::RS_initFromLevel(void *record)
{
    RS_initEwokFromLevel(this, record);
}

void OBJjawaCharacterAI::RS_initFromLevel(void *record)
{
    RS_initEwokFromLevel(this, record);
}

void OBJugnaughtCharacterAI::RS_initFromLevel(void *record)
{
    RS_initEwokFromLevel(this, record);
}

template <> int OBJcharacterEwokSuperset<OBJcharacter>::RS_getStandAnimation()
{
    return EWOK_ANIMATION_STAND;
}

template <> int OBJcharacterEwokSuperset<OBJcharacter>::RS_getWalkAnimation()
{
    return EWOK_ANIMATION_RUN;
}

template <> int OBJcharacterEwokSuperset<OBJcharacter>::RS_getRunAnimation()
{
    return EWOK_ANIMATION_RUN;
}

// It always runs ahead, as fast as it moves.
template <> int OBJcharacterEwokSuperset<OBJcharacter>::RS_getMoveAnimation(int *flags)
{
    *flags = ANIMATION_SPEED_AHEAD;
    return EWOK_ANIMATION_RUN;
}

// The animation with which an Ewok, a Jawa or an Ugnaught falls down dead: one of two at random.
template <> int OBJcharacterEwokSuperset<OBJcharacter>::RS_getDeathAnimation(Message *message)
{
    return (RS_randInt() & 1) | EWOK_ANIMATION_DEATH_1;
}

template <> int OBJcharacterEwokSuperset<OBJcharacter>::RS_getUsualDeathAnimation()
{
    return EWOK_ANIMATION_DEATH_1;
}

template <> const char *const *OBJcharacterEwokSuperset<OBJcharacter>::RS_getAnimationNames()
{
    return ewok_animation_names;
}

// What the animation of an Ewok, a Jawa or an Ugnaught shows, for the pictures that stand for its model. Walking and running are the same animation, so that
// it never says FIGURE_RUNS.
template <> int OBJcharacterEwokSuperset<OBJcharacter>::RS_getAnimationKind()
{
    int animation = current_animation;
    if (animation == RS_getStandAnimation())
        return FIGURE_STANDS;
    else if (animation == RS_getWalkAnimation())
        return FIGURE_WALKS;
    else if (animation == RS_getRunAnimation())
        return FIGURE_RUNS;
    else if (animation == EWOK_ANIMATION_DEATH_1 || animation == EWOK_ANIMATION_DEATH_2)
        return FIGURE_DIES;
    else
        return FIGURE_STANDS;
}

template <class CHARACTER>
OBJcharacterEwokSuperset<CHARACTER>::OBJcharacterEwokSuperset(int type) : CHARACTER(type)
{
}

template <class CHARACTER>
OBJcharacterEwokSuperset<CHARACTER>::~OBJcharacterEwokSuperset()
{
}

template <class SELF, class CHARACTER, class MOVE>
OBJcharacterEwokSupersetAI<SELF, CHARACTER, MOVE>::OBJcharacterEwokSupersetAI(int type) : CHARACTER(type), MOVE(this)
{
}

template <class AI_CLASS, class CHARACTER, class MOVE>
OBJcharacterEwokSupersetAI<AI_CLASS, CHARACTER, MOVE>::~OBJcharacterEwokSupersetAI()
{
}

// Gives an Ewok, a Jawa or an Ugnaught the values it starts with.
template <> void OBJcharacterEwokSuperset<OBJcharacter>::RS_init()
{
    OBJcharacter::RS_init();
    node_names = &ewok_node_names;
}

// Updates an Ewok, a Jawa or an Ugnaught without an AI for one frame.
template <> void OBJcharacterEwokSuperset<OBJcharacter>::RS_update()
{
    OBJcharacter::RS_update();
}

OBJewokCharacterAI *OBJewokCharacterAI::RS_create(int type)
{
    return new OBJewokCharacterAI(type);
}

void OBJewokCharacterAI::RS_delete()
{
    RS_free();
    delete this;
}

// The name of its model, from the level data, or 0.
const char *OBJewokCharacterAI::RS_getOwnModelName()
{
    L3Dcommon *common = l3d_obj->RS_getCommon();

    if (common && common->vrml)
        return common->vrml;
    return 0;
}

void OBJewokCharacterAI::RS_update()
{
    RS_updateDetail();
    OBJcharacter::RS_update();
    RS_aiUpdate(frame_seconds);
}

int OBJewokCharacterAI::RS_handleMessage(Message *message)
{
    return RS_takeHit(message, 0);
}

OBJcharacter *OBJewokCharacterAI::RS_getCharacter()
{
    return static_cast<OBJcharacter *>(object);
}

int OBJewokCharacterAI::RS_getBotKind()
{
    return BOT_TYPE_SMALL;
}

const char *OBJewokCharacterAI::RS_getModelName()
{
    return RS_getOwnModelName();
}

OBJjawaCharacterAI *OBJjawaCharacterAI::RS_create(int type)
{
    return new OBJjawaCharacterAI(type);
}

void OBJjawaCharacterAI::RS_delete()
{
    RS_free();
    delete this;
}

// The name of its model, from the level data, or 0.
const char *OBJjawaCharacterAI::RS_getOwnModelName()
{
    L3Dcommon *common = l3d_obj->RS_getCommon();

    if (common && common->vrml)
        return common->vrml;
    return 0;
}

void OBJjawaCharacterAI::RS_update()
{
    RS_updateDetail();
    OBJcharacter::RS_update();
    RS_aiUpdate(frame_seconds);
}

int OBJjawaCharacterAI::RS_handleMessage(Message *message)
{
    return RS_takeHit(message, 0);
}

OBJcharacter *OBJjawaCharacterAI::RS_getCharacter()
{
    return static_cast<OBJcharacter *>(object);
}

int OBJjawaCharacterAI::RS_getBotKind()
{
    return BOT_TYPE_SMALL;
}

const char *OBJjawaCharacterAI::RS_getModelName()
{
    return RS_getOwnModelName();
}

OBJugnaughtCharacterAI *OBJugnaughtCharacterAI::RS_create(int type)
{
    return new OBJugnaughtCharacterAI(type);
}

void OBJugnaughtCharacterAI::RS_delete()
{
    RS_free();
    delete this;
}

// The name of its model, from the level data, or 0.
const char *OBJugnaughtCharacterAI::RS_getOwnModelName()
{
    L3Dcommon *common = l3d_obj->RS_getCommon();

    if (common && common->vrml)
        return common->vrml;
    return 0;
}

void OBJugnaughtCharacterAI::RS_update()
{
    RS_updateDetail();
    OBJcharacter::RS_update();
    RS_aiUpdate(frame_seconds);
}

int OBJugnaughtCharacterAI::RS_handleMessage(Message *message)
{
    return RS_takeHit(message, 0);
}

OBJcharacter *OBJugnaughtCharacterAI::RS_getCharacter()
{
    return static_cast<OBJcharacter *>(object);
}

int OBJugnaughtCharacterAI::RS_getBotKind()
{
    return BOT_TYPE_SMALL;
}

const char *OBJugnaughtCharacterAI::RS_getModelName()
{
    return RS_getOwnModelName();
}
