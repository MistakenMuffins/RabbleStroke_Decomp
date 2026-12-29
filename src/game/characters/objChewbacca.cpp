// Chewbacca: the classes OBJchewbaccaCharacter, OBJchewbaccaCuffsCharacter (in cuffs) and OBJchewbaccaC3POCharacter (with C-3PO), and for each of them the one
// that the computer controls, whose name ends in AI.

class type_info;
#pragma implementation "OBJchewbaccaCuffsCharacterAI"
#pragma implementation "OBJchewbaccaCharacter"
#pragma implementation "OBJchewbaccaCuffsCharacter"
#pragma implementation "OBJchewbaccaCharacterAITemplate"
#pragma implementation "OBJchewbaccaC3POCharacterAI"
#pragma implementation "OBJchewbaccaC3POCharacter"
#pragma implementation "OBJchewbaccaCharacterAI"

#include "animation/animation.h"
#include "characters/character.h"
#include "globals.h"

// Numbers of his animations, in the order of the lists of names.
enum {
    CHEWBACCA_STANDS = 0,
    CHEWBACCA_WALKS = 1,
    CHEWBACCA_WALKS_BACK = 2,
    CHEWBACCA_RUNS = 3,
    CHEWBACCA_TURNS_LEFT = 4,
    CHEWBACCA_TURNS_RIGHT = 5,
    CHEWBACCA_DIES = 6 // two of them
};

extern const NodeNames chewbacca_parts;
extern AnimationSet chewbacca_animations;
extern const char *const chewbacca_animation_names[];
extern const char *const chewbacca_cuffs_animation_names[];
extern const char *const chewbacca_c3po_animation_names[];

// Sets up Chewbacca: loads his animations and gives him his object types. RS_getAnimationNames gives those of the kind that he is.
void OBJchewbaccaCharacter::RS_init()
{
    AstHandler &animation = *this;

    node_names = &chewbacca_parts;
    OBJcharacter::RS_init();
    picture_kind = BLOKE_STORMTROOPER;
    RS_astLoadAnimations(animation, 35, &chewbacca_animations, "chewbacca", RS_getAnimationNames(), chewbacca_animations.name_count, 0);
    RS_astSetEventCallback(animation, RS_characterStepCallback);
    RS_objectAddType(this, GRP_TARGET_CLASS_REBEL_TROOPER);
    RS_objectAddType(this, GRP_TARGET_CLASS_REBEL_GROUND_UNIT);
}

// Removes what belongs to Chewbacca.
void OBJchewbaccaCharacter::RS_free()
{
    OBJcharacter::RS_free();
}

// Updates Chewbacca for one frame.
void OBJchewbaccaCharacter::RS_update()
{
    OBJcharacter::RS_update();
}

int OBJchewbaccaCharacter::RS_getStandAnimation()
{
    return CHEWBACCA_STANDS;
}

int OBJchewbaccaCharacter::RS_getWalkAnimation()
{
    return CHEWBACCA_WALKS;
}

int OBJchewbaccaCharacter::RS_getRunAnimation()
{
    return CHEWBACCA_RUNS;
}

// The number of Chewbacca's animation for moving as fast as he does now: he stands, walks, or runs from 4 metres per second on.
int OBJchewbaccaCharacter::RS_getMoveAnimation(int *flags)
{
    *flags = ANIMATION_SPEED_AHEAD;
    if (transform.speed == 0.0f)
        return CHEWBACCA_STANDS;
    return transform.speed < 4.0f ? CHEWBACCA_WALKS : CHEWBACCA_RUNS;
}

// The animation with which Chewbacca falls down dead: one of two at random.
int OBJchewbaccaCharacter::RS_getDeathAnimation(Message *message)
{
    return RS_randIntMax(1) + CHEWBACCA_DIES;
}

const char *const *OBJchewbaccaCharacter::RS_getAnimationNames()
{
    return chewbacca_animation_names;
}

// Chewbacca's foot touches the ground: plays a footstep at the node of his model that RS_getFootNode gives, or at himself if there is none. It is the one for
// running while he runs, and else the one for walking. When he falls down dead he makes no footsteps.
void OBJchewbaccaCharacter::RS_playFootstep(int foot, int unused, int is_down)
{
    if (is_down) {
        Transform node_transform;
        const Transform *place;
        int node = RS_getFootNode(foot);
        if (node == -1) {
            place = &transform;
        } else {
            RS_modelGetNodeTransform(&node_transform, model_handle, &transform, node);
            place = &node_transform;
        }
        switch (current_animation) {
        case CHEWBACCA_STANDS:
        case CHEWBACCA_WALKS:
        case CHEWBACCA_WALKS_BACK:
        case CHEWBACCA_TURNS_LEFT:
        case CHEWBACCA_TURNS_RIGHT:
            RS_footstepPlay(place, 0, 0, 1);
            break;
        case CHEWBACCA_RUNS:
            RS_footstepPlay(place, 0, 0, 0);
            break;
        }
    }
}

const char *const *OBJchewbaccaCuffsCharacter::RS_getAnimationNames()
{
    return chewbacca_cuffs_animation_names;
}

const char *const *OBJchewbaccaC3POCharacter::RS_getAnimationNames()
{
    return chewbacca_c3po_animation_names;
}

template <class SELF, class CHARACTER>
OBJchewbaccaCharacterAITemplate<SELF, CHARACTER>::OBJchewbaccaCharacterAITemplate(int type)
    : CHARACTER(type), AIMOVEcharacter(this)
{
}

template <class AI_CLASS, class CHARACTER>
OBJchewbaccaCharacterAITemplate<AI_CLASS, CHARACTER>::~OBJchewbaccaCharacterAITemplate()
{
}

OBJchewbaccaCharacterAI *OBJchewbaccaCharacterAI::RS_create(int type)
{
    return new OBJchewbaccaCharacterAI(type);
}

void OBJchewbaccaCharacterAI::RS_delete()
{
    RS_free();
    delete this;
}

// Sets up Chewbacca from the level data: his AI, his first animation and the pose of his model, then his place in the collisions and the rooms that
// he is in.
void OBJchewbaccaCharacterAI::RS_initFromLevel(void *record)
{
    RS_init();
    RS_aiInit(record, AI_SETS_ALL, 4);
    RS_astStartPlaying(*this);
    RS_modelInstanceUpdatePose(model_handle);
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
}

void OBJchewbaccaCharacterAI::RS_update()
{
    RS_aiUpdate(frame_seconds);
    OBJcharacter::RS_update();
}

int OBJchewbaccaCharacterAI::RS_handleMessage(Message *message)
{
    return RS_takeHit(message, 0);
}

AIMOVE *OBJchewbaccaCharacterAI::RS_getAi()
{
    return this;
}

OBJchewbaccaCuffsCharacterAI *OBJchewbaccaCuffsCharacterAI::RS_create(int type)
{
    return new OBJchewbaccaCuffsCharacterAI(type);
}

void OBJchewbaccaCuffsCharacterAI::RS_delete()
{
    RS_free();
    delete this;
}

// Sets up Chewbacca in cuffs, like OBJchewbaccaCharacterAI::RS_initFromLevel.
void OBJchewbaccaCuffsCharacterAI::RS_initFromLevel(void *record)
{
    RS_init();
    RS_aiInit(record, AI_SETS_ALL, 4);
    RS_astStartPlaying(*this);
    RS_modelInstanceUpdatePose(model_handle);
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
}

void OBJchewbaccaCuffsCharacterAI::RS_update()
{
    RS_aiUpdate(frame_seconds);
    OBJcharacter::RS_update();
}

int OBJchewbaccaCuffsCharacterAI::RS_handleMessage(Message *message)
{
    return RS_takeHit(message, 0);
}

AIMOVE *OBJchewbaccaCuffsCharacterAI::RS_getAi()
{
    return this;
}

OBJchewbaccaC3POCharacterAI *OBJchewbaccaC3POCharacterAI::RS_create(int type)
{
    return new OBJchewbaccaC3POCharacterAI(type);
}

void OBJchewbaccaC3POCharacterAI::RS_delete()
{
    RS_free();
    delete this;
}

// Sets up Chewbacca with C-3PO, like OBJchewbaccaCharacterAI::RS_initFromLevel.
void OBJchewbaccaC3POCharacterAI::RS_initFromLevel(void *record)
{
    RS_init();
    RS_aiInit(record, AI_SETS_ALL, 4);
    RS_astStartPlaying(*this);
    RS_modelInstanceUpdatePose(model_handle);
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
}

void OBJchewbaccaC3POCharacterAI::RS_update()
{
    RS_aiUpdate(frame_seconds);
    OBJcharacter::RS_update();
}

int OBJchewbaccaC3POCharacterAI::RS_handleMessage(Message *message)
{
    return RS_takeHit(message, 0);
}

AIMOVE *OBJchewbaccaC3POCharacterAI::RS_getAi()
{
    return this;
}
