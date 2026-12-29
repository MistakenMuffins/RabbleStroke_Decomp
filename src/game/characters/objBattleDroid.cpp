// The classes OBJbattleDroidCharacter and OBJbattleDroidCharacterAI.

class type_info;
#pragma implementation "OBJbattleDroidCharacter"
#pragma implementation "OBJbattleDroidCharacterAI"

#include "animation/animation.h"
#include "audio/events.h"
#include "characters/battle_droid.h"
#include "characters/character.h"
#include "graphics/side_pictures.h"
#include "player/player.h"

extern const NodeNames battle_droid_node_names;
extern AnimationSet battle_droid_animations;
extern const char *const battle_droid_animation_names[];
extern const int battle_droid_aim_node[1]; // the node of its model to aim at

// Its animations in battle_droid_animation_names, besides DROID_ANIMATION_DEATH_1 and DROID_ANIMATION_DEATH_2.
enum {
    DROID_ANIMATION_STAND = 0,
    DROID_ANIMATION_READY = 1, // it stands and is ready to shoot
    DROID_ANIMATION_WALK = 2,
    DROID_ANIMATION_RUN = 3,
    DROID_ANIMATION_WALK_BACK = 4,
    DROID_ANIMATION_TURN_LEFT = 5,
    DROID_ANIMATION_TURN_RIGHT = 6
};

// Updates a battle droid that the computer controls for one frame.
void OBJbattleDroidCharacterAI::RS_update()
{
    RS_updateDetail();
    RS_updateBattleDroid(this);
    RS_aiUpdate(frame_seconds);
}

// Constructor of the character.
OBJbattleDroidCharacter::OBJbattleDroidCharacter(int type) : OBJcharacter(type)
{
}

// Sets up a battle droid: loads its animations and sets up its weapon.
void OBJbattleDroidCharacter::RS_init()
{
    node_names = &battle_droid_node_names;
    OBJcharacter::RS_init();
    RS_astLoadAnimations(*this, 51, &battle_droid_animations, "OBJbattleDroid", battle_droid_animation_names, battle_droid_animations.name_count, 0);
    RS_astSetEventCallback(*this, RS_characterStepCallback);
    picture_kind = BLOKE_STORMTROOPER;
    RS_initWeapon(this);
    RS_setAimNodes(battle_droid_aim_node, 1);
    death_animation = -1;
    is_death_chosen = -1;
    model_distance_factor = 1.0f;
}

int OBJbattleDroidCharacter::RS_getPicture()
{
    return CHARACTER_PICTURE_BATTLE_DROID;
}

// What a battle droid's animation shows, for the pictures that stand for its model: FIGURE_...
int OBJbattleDroidCharacter::RS_getAnimationKind()
{
    int animation = current_animation;

    if (animation == RS_getStandAnimation())
        return FIGURE_STANDS;
    if (animation == RS_getWalkAnimation() || animation == DROID_ANIMATION_WALK_BACK)
        return FIGURE_WALKS;
    if (animation == RS_getRunAnimation())
        return FIGURE_RUNS;
    if (animation == DROID_ANIMATION_DEATH_1 || animation == DROID_ANIMATION_DEATH_2)
        return FIGURE_DIES;
    return FIGURE_STANDS;
}

// How much the distance counts for whether a battle droid gets its model or a picture, from 0 to 1: see RS_updateBattleDroid.
float OBJbattleDroidCharacter::RS_getModelDistanceFactor()
{
    return model_distance_factor;
}

void OBJbattleDroidCharacter::RS_free()
{
    RS_weaponsRelease(*this);
    OBJcharacter::RS_free();
}

// Updates a battle droid for one frame, without its AI.
void OBJbattleDroidCharacter::RS_update()
{
    RS_updateBattleDroid(this);
}

// A battle droid is destroyed: starts generic_xplo_tiny and the event that goes with the animation it dies with.
int OBJbattleDroidCharacter::RS_destroyed(Message *message)
{
    RS_getDroidDeathAnimation(this);

    RS_eventPlayFromHitAtObject(this, message, "generic_xplo_tiny");
    switch (death_animation) {
    default:
        RS_eventPlayFromHitAtObject(this, message, "VFX_battleDroidKill");
        break;
    case DROID_ANIMATION_DEATH_1:
        RS_eventPlayFromHitAtObject(this, message, "battledroid_death1");
        break;
    case DROID_ANIMATION_DEATH_2:
        RS_eventPlayFromHitAtObject(this, message, "battledroid_death2");
        break;
    }
    // BUG: this one starts after every death: twice with that animation, and besides the event of the others.
    RS_eventPlayFromHitAtObject(this, message, "battledroid_death2");
    return 1;
}

void OBJbattleDroidCharacter::RS_playWeaponSound(int weapon, void *sound_object, int)
{
    RS_eventPlayAtPlace(sound_object, "battledroid_laser");
}

// The sound of a battle droid's step, when the foot touches the ground.
void OBJbattleDroidCharacter::RS_playFootstep(int foot, int, int is_down)
{
    if (is_down) {
        Transform node_transform;
        Transform *place;
        int node = RS_getFootNode(foot);

        if (node == -1) {
            place = &transform;
        } else {
            RS_modelGetNodeTransform(&node_transform, model_handle, &transform, node);
            place = &node_transform;
        }

        int is_gritty = place->position.u.values[1] > -158.0f; // higher up the ground sounds different
        switch (current_animation) {
        case DROID_ANIMATION_STAND:
        case DROID_ANIMATION_WALK:
        case DROID_ANIMATION_WALK_BACK:
        case DROID_ANIMATION_TURN_LEFT:
        case DROID_ANIMATION_TURN_RIGHT:
        case DROID_ANIMATION_DEATH_1:
        case DROID_ANIMATION_DEATH_2:
            if (is_gritty)
                RS_eventPlayAtPlace(place, "footstep_nonplayer_bd_walk_gritty");
            else
                RS_eventPlayAtPlace(place, "footstep_nonplayer_bd_walk_dirt");
            break;
        case DROID_ANIMATION_RUN:
            if (is_gritty)
                RS_eventPlayAtPlace(place, "footstep_nonplayer_bd_run_gritty");
            else
                RS_eventPlayAtPlace(place, "footstep_nonplayer_bd_run_dirt");
            break;
        }
    }
}

// Where a battle droid's first node is; without a model: a little above its place.
void OBJbattleDroidCharacter::RS_getMuzzleTransform(Transform *result)
{
    if (model_handle) {
        RS_modelGetNodeTransform(result, model_handle, &transform, 0);
    } else {
        *result = transform;
        result->position.u.values[1] += 0.7f;
    }
}

OBJbattleDroidCharacterAI *OBJbattleDroidCharacterAI::RS_create(int type)
{
    return new OBJbattleDroidCharacterAI(type);
}

void OBJbattleDroidCharacterAI::RS_delete()
{
    RS_free();
    delete this;
}

// Sets up a battle droid that the computer controls: its model, its AI and what may aim at it.
void OBJbattleDroidCharacterAI::RS_initFromLevel(void *record)
{
    RS_init();
    RS_aiInit(record, AI_SETS_SIDE, 4);
    RS_characterLoadModel(this);
    RS_modelInstanceUpdatePose(model_handle);
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
    if (affiliation == SIDE_REBEL) {
        RS_objectAddType(this, GRP_TARGET_CLASS_REBEL_TROOPER);
        RS_objectAddType(this, GRP_TARGET_CLASS_REBEL_GROUND_UNIT);
    } else if (affiliation == SIDE_IMPERIAL) {
        RS_objectAddType(this, GRP_TARGET_CLASS_IMPERIAL_TROOPER);
        RS_objectAddType(this, GRP_TARGET_CLASS_IMPERIAL_GROUND_UNIT);
    } else if (affiliation == SIDE_TEAM_2) {
        RS_objectAddType(this, GRP_TARGET_CLASS_TEAM1_GROUND_UNIT);
    }
    RS_characterLoadPictures(this);
}

int OBJbattleDroidCharacterAI::RS_getBotFlags()
{
    return BOT_NEVER_RUNS_AWAY;
}

AIMOVE *OBJbattleDroidCharacterAI::RS_getAi()
{
    return this;
}

int OBJbattleDroidCharacterAI::RS_getStandAnimation()
{
    return DROID_ANIMATION_STAND;
}

int OBJbattleDroidCharacterAI::RS_getReadyAnimation()
{
    return DROID_ANIMATION_READY;
}

int OBJbattleDroidCharacterAI::RS_getWalkAnimation()
{
    return DROID_ANIMATION_WALK;
}

int OBJbattleDroidCharacterAI::RS_getRunAnimation()
{
    return DROID_ANIMATION_RUN;
}

// Which animation fits the way a battle droid moves. To the side it always walks, however fast it is. flags: gets those for RS_astPlay.
int OBJbattleDroidCharacterAI::RS_getMoveAnimation(int *flags)
{
    const Transform &transform = this->transform;

    *flags = 0;
    if (transform.speed == 0.0f)
        return DROID_ANIMATION_STAND;

    float way = RS_directionGetHeading(transform.velocity.u.values[0], transform.velocity.u.values[2]);
    float forward = RS_directionGetHeading(transform.rotation[2].u.values[0], transform.rotation[2].u.values[2]);
    float angle = RS_abs(RS_angleDifference(way, forward));
    if (angle < 0.7853982f) { // 45 degrees
        *flags = ANIMATION_SPEED_AHEAD;
        if (transform.speed < 2.5f)
            return DROID_ANIMATION_WALK;
        return DROID_ANIMATION_RUN;
    }
    if (angle > 2.3561945f) { // 135 degrees
        *flags = ANIMATION_SPEED_AHEAD;
        return DROID_ANIMATION_WALK_BACK;
    } else {
        *flags = ANIMATION_SPEED_AHEAD;
        return DROID_ANIMATION_WALK;
    }
}

// The number of a battle droid's animation for dying, or -1. It is chosen at random the first time.
int OBJbattleDroidCharacterAI::RS_getDeathAnimation(Message *)
{
    return RS_getDroidDeathAnimation(this);
}

int OBJbattleDroidCharacterAI::RS_getUsualDeathAnimation()
{
    return DROID_ANIMATION_DEATH_2;
}

int OBJbattleDroidCharacterAI::RS_getTurnLeftAnimation()
{
    return DROID_ANIMATION_TURN_LEFT;
}

int OBJbattleDroidCharacterAI::RS_getTurnRightAnimation()
{
    return DROID_ANIMATION_TURN_RIGHT;
}

int OBJbattleDroidCharacterAI::RS_handleMessage(Message *message)
{
    return RS_takeHit(message, 0);
}

const char *OBJbattleDroidCharacterAI::RS_getModelName()
{
    L3Dcommon *common = l3d_obj->RS_getCommon();

    if (common && common->vrml)
        return common->vrml;
    return 0;
}
