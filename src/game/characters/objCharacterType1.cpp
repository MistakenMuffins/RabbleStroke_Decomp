// The classes OBJcharacterType1, AIMOVEcharacterType1, OBJstormTrooperCharacter, OBJstormCommandoCharacter and OBJstormTrooperPadCharacter.

class type_info;
#pragma implementation "OBJcharacterType1"
#pragma implementation "AIMOVEcharacterType1"
#pragma implementation "OBJstormTrooperCharacter"
#pragma implementation "OBJstormCommandoCharacter"
#pragma implementation "OBJstormTrooperPadCharacter"
#pragma implementation "OBJtrooperCharacter"

#include "animation/animation.h"
#include "characters/character.h"
#include "characters/character_arms.h"
#include "globals.h"
#include "objects/object.h"
#include "player/player.h"

extern const AnimationSet type1_animations;
extern const int type1_aim_node; // the node that others aim at: TYPE1_NODE_AIM
extern const NodeNames type1_node_names;
extern unsigned char type1_other_death_next; // after the next explosion it plays: 0: TYPE1_ANIMATION_BLOWN_UP_1, 1: TYPE1_ANIMATION_BLOWN_UP_2

// Its animations, in type1_animation_names. The second one for standing is TYPE1_ANIMATION_IDLE_2.
enum {
    TYPE1_ANIMATION_IDLE_1 = 0,
    TYPE1_ANIMATION_WALK = 1,
    TYPE1_ANIMATION_WALK_BACK = 2,
    TYPE1_ANIMATION_JOG_BACK = 3,
    TYPE1_ANIMATION_JOG = 4,
    TYPE1_ANIMATION_STRAFE_LEFT = 5,
    TYPE1_ANIMATION_STRAFE_RIGHT = 6,
    TYPE1_ANIMATION_TURN_LEFT = 8,
    TYPE1_ANIMATION_TURN_RIGHT = 9,
    TYPE1_ANIMATION_CROUCH_DOWN = 10,
    TYPE1_ANIMATION_CROUCH = 11,
    TYPE1_ANIMATION_CROUCH_UP = 12,
    TYPE1_ANIMATION_ROLL_LEFT = 13,
    TYPE1_ANIMATION_ROLL_RIGHT = 14,
    TYPE1_ANIMATION_ROLL_FORWARD = 15,
    TYPE1_ANIMATION_GRENADE = 16,
    TYPE1_ANIMATION_BLOWN_UP_1 = 17,
    TYPE1_ANIMATION_BLOWN_UP_2 = 18,
    TYPE1_ANIMATION_DEATH_1 = 19, // from here to the last one: ways to fall down dead
    TYPE1_ANIMATION_DEATH_2 = 20,
    TYPE1_ANIMATION_LAST_DEATH = 29
};

// The parts of its model that it needs, in type1_node_names.
enum {
    TYPE1_NODE_MUZZLE = 0,
    TYPE1_NODE_HEAD = 1,
    TYPE1_NODE_AIM = 2,
    TYPE1_NODE_HAND = 3, // where it holds its weapon
    TYPE1_PART_BODY_YAW = 4,
    TYPE1_PART_HEAD_YAW = 7,
    TYPE1_PART_MOVE_X = 9, // how far the animation has moved it
    TYPE1_PART_MOVE_Y = 10,
    TYPE1_PART_MOVE_Z = 11
};

// Updates a character of the kind OBJcharacterType1 for one frame: the parts of its model that turn when it aims and looks, and what OBJcharacter::RS_update
// does for all characters. model_distance_factor goes to 0 while it falls down dead, and back to 1 once it lies there.
void OBJcharacterType1::RS_update()
{
    Transform place; // does nothing
    if (action == CHARACTER_IS_DEAD) {
        RS_MOVE_TOWARDS(gun_yaw, 0.0f, frame_seconds)
        if (character_flags & CHARACTER_FLAG_DEATH_OVER) {
            if (model_distance_factor < 1.0f) {
                model_distance_factor += frame_seconds * 10.0f;
                if (model_distance_factor > 1.0f)
                    model_distance_factor = 1.0f;
            }
        } else {
            if (model_distance_factor > 0.0f) {
                model_distance_factor -= frame_seconds * 5.0f;
                if (model_distance_factor < 0.0f)
                    model_distance_factor = 0.0f;
            }
        }
    } else if (model_state != CHARACTER_HIDDEN) {
        AstHandler &animation = *this;
        RS_astSetPartValue(animation, TYPE1_PART_BODY_YAW, gun_yaw);
        RS_astSetPartValue(animation, TYPE1_PART_HEAD_YAW, head_yaw);
    }
    OBJcharacter::RS_update();
}

// Chooses the animation for how a character moves now: up to 45 degrees off, ahead or back, slowly or fast, else to one of the sides.
int OBJcharacterType1::RS_getMoveAnimation(int *flags)
{
    const Transform &place = transform;
    *flags = 0;
    if (place.speed == 0.0f)
        return TYPE1_ANIMATION_IDLE_1;

    float turn = RS_angleDifference(RS_directionGetHeading(place.velocity.u.values[0], place.velocity.u.values[2]),
        RS_directionGetHeading(place.rotation[2].u.values[0], place.rotation[2].u.values[2]));
    if (RS_abs(turn) < 0.7853982f) {
        *flags = ANIMATION_SPEED_AHEAD;
        if (place.speed < 2.5f)
            return TYPE1_ANIMATION_WALK;
        return TYPE1_ANIMATION_JOG;
    }
    if (RS_abs(turn) > 2.3561945f) {
        *flags = ANIMATION_SPEED_AHEAD;
        if (place.speed < 2.5f)
            return TYPE1_ANIMATION_WALK_BACK;
        return TYPE1_ANIMATION_JOG_BACK;
    }
    if (turn > 0.0f) {
        *flags = ANIMATION_SPEED_SIDEWAYS;
        return TYPE1_ANIMATION_STRAFE_LEFT;
    }
    *flags = ANIMATION_SPEED_SIDEWAYS;
    return TYPE1_ANIMATION_STRAFE_RIGHT;
}

// What the animation of a character shows, FIGURE_...: walking (going back fast, too), running (to the sides, too), dying, or standing for all others.
int OBJcharacterType1::RS_getAnimationKind()
{
    int animation = current_animation;
    if (animation != RS_getStandAnimation()) {
        if (animation == RS_getWalkAnimation() || animation == TYPE1_ANIMATION_WALK_BACK || animation == TYPE1_ANIMATION_JOG_BACK)
            return FIGURE_WALKS;
        if (animation == RS_getRunAnimation() || animation == TYPE1_ANIMATION_STRAFE_LEFT || animation == TYPE1_ANIMATION_STRAFE_RIGHT)
            return FIGURE_RUNS;
        if ((animation >= TYPE1_ANIMATION_DEATH_1 && animation <= TYPE1_ANIMATION_LAST_DEATH) || animation == TYPE1_ANIMATION_BLOWN_UP_1
            || animation == TYPE1_ANIMATION_BLOWN_UP_2)
            return FIGURE_DIES;
    }
    return FIGURE_STANDS;
}

// A character looks at a place: turns its head there, bit by bit, up to 70 degrees to the sides. head_pitch is worked out, too, but RS_update does not
// give it to the model.
void OBJcharacterType1::RS_lookAt(const Vec3 &point)
{
    if (model_state == CHARACTER_HIDDEN)
        return;

    Transform head;
    RS_modelGetNodeTransform(&head, model_handle, &transform, TYPE1_NODE_HEAD);
    Vec3 way;
    way.RS_setDifference(point, head.position);
    RS_vec3Normalize(&way);
    head_yaw += way.RS_dot(head.rotation[0]) * frame_seconds * 5.0f;
    if (head_yaw > 1.2217305f)
        head_yaw = 1.2217305f;
    else if (head_yaw < -1.2217305f)
        head_yaw = -1.2217305f;
    head_pitch -= way.RS_dot(head.rotation[1]) * frame_seconds * 5.0f;
    if (head_pitch > 0.5235988f)
        head_pitch = 0.5235988f;
    else if (head_pitch < -0.5235988f)
        head_pitch = -0.5235988f;
}

// Gives a character its animations, those for how it holds its weapon, the parts that say how they move it, and the node that others aim at.
void OBJcharacterType1::RS_initHighAnimation()
{
    const int clips[TYPE1_COUNT] = {36, 37, 38};
    const char *const class_names[TYPE1_COUNT] = {"type12handed", "type11handed", "type1unarmed"};
    AstHandler &animation = *this;
    const AnimationSet *set = &type1_animations;
    RS_astLoadAnimations(animation, clips[weapon_grip], set, class_names[weapon_grip], type1_animation_names[weapon_grip], set->name_count, 0);
    RS_astSetVelocityParts(animation, TYPE1_PART_MOVE_X, TYPE1_PART_MOVE_Y, TYPE1_PART_MOVE_Z);
    RS_astSetEventCallback(animation, RS_characterStepCallback);
    RS_setAimNodes(&type1_aim_node, 1);
}

// Plays a footstep at the character, or at the node of its model that RS_getFootNode gives, walking or running after its animation. Storm troopers
// and storm commandos sound different from other characters.
void OBJcharacterType1::RS_playFootstep(int foot, int, int is_down)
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

    bool is_trooper = this
        && (dynamic_cast<OBJstormTrooperCharacter<TrooperCharacter> *>(this)
            || dynamic_cast<OBJstormCommandoCharacter<TrooperCharacter> *>(this)
            || dynamic_cast<OBJstormTrooperPadCharacter<TrooperCharacter> *>(this));

    switch (current_animation) {
    case TYPE1_ANIMATION_WALK:
    case TYPE1_ANIMATION_WALK_BACK:
    case TYPE1_ANIMATION_ROLL_LEFT:
    case TYPE1_ANIMATION_ROLL_RIGHT:
    case TYPE1_ANIMATION_ROLL_FORWARD:
        if (!is_trooper)
            RS_footstepPlay(place, 0, 0, 1);
        else
            RS_footstepPlay(place, 0, 1, 1);
        break;
    case TYPE1_ANIMATION_JOG_BACK:
    case TYPE1_ANIMATION_JOG:
    case TYPE1_ANIMATION_STRAFE_LEFT:
    case TYPE1_ANIMATION_STRAFE_RIGHT:
        if (!is_trooper)
            RS_footstepPlay(place, 0, 0, 0);
        else
            RS_footstepPlay(place, 0, 1, 0);
        break;
    }
}

void OBJcharacterType1::RS_playWeaponSound(int, void *, int)
{
}

// Sets up what all characters of the kind OBJcharacterType1 share.
void OBJcharacterType1::RS_init()
{
    weapon_grip = TYPE1_TWO_HANDED;
    OBJcharacter::RS_init();
    unk_250 = 0.0f;
    aims_weapon = 1;
    node_names = &type1_node_names;
    model_distance_factor = 1.0f;
}

int OBJcharacterType1::RS_getStandAnimation()
{
    return TYPE1_ANIMATION_IDLE_2;
}

int OBJcharacterType1::RS_getReadyAnimation()
{
    return TYPE1_ANIMATION_IDLE_1;
}

int OBJcharacterType1::RS_getWalkAnimation()
{
    return TYPE1_ANIMATION_WALK;
}

int OBJcharacterType1::RS_getRunAnimation()
{
    return TYPE1_ANIMATION_JOG;
}

// The animation with which it falls down dead: after an explosion two in turn, else one of eleven at random.
int OBJcharacterType1::RS_getDeathAnimation(Message *message)
{
    if (message->type == MESSAGE_EXPLOSION) {
        int animation = !type1_other_death_next ? TYPE1_ANIMATION_BLOWN_UP_1 : TYPE1_ANIMATION_BLOWN_UP_2;
        type1_other_death_next ^= 1;
        return animation;
    }
    return RS_randIntRange(TYPE1_ANIMATION_DEATH_1, TYPE1_ANIMATION_LAST_DEATH);
}

int OBJcharacterType1::RS_getUsualDeathAnimation()
{
    return TYPE1_ANIMATION_DEATH_1;
}

// The animation for a hit: the start of one of two in which it falls down dead, at random. It only plays as long as OBJcharacter::hit_time says.
int OBJcharacterType1::RS_getHitAnimation(Message *)
{
    int chance = RS_randInt() & 0xff;
    return chance <= 127 ? TYPE1_ANIMATION_DEATH_1 : TYPE1_ANIMATION_DEATH_2;
}

int OBJcharacterType1::RS_getCrouchAnimation()
{
    return TYPE1_ANIMATION_CROUCH_DOWN;
}

int OBJcharacterType1::RS_getCrouchedAnimation()
{
    return TYPE1_ANIMATION_CROUCH;
}

int OBJcharacterType1::RS_getStandUpAnimation()
{
    return TYPE1_ANIMATION_CROUCH_UP;
}

// To dodge it rolls over the ground.
int OBJcharacterType1::RS_getDodgeLeftAnimation()
{
    return TYPE1_ANIMATION_ROLL_LEFT;
}

int OBJcharacterType1::RS_getDodgeForwardAnimation()
{
    return TYPE1_ANIMATION_ROLL_FORWARD;
}

int OBJcharacterType1::RS_getDodgeRightAnimation()
{
    return TYPE1_ANIMATION_ROLL_RIGHT;
}

int OBJcharacterType1::RS_getTurnLeftAnimation()
{
    return TYPE1_ANIMATION_TURN_LEFT;
}

int OBJcharacterType1::RS_getTurnRightAnimation()
{
    return TYPE1_ANIMATION_TURN_RIGHT;
}

int OBJcharacterType1::RS_getGrenadeThrowAnimation()
{
    return TYPE1_ANIMATION_GRENADE;
}

// From how far away the model of a character is shown: from farther while it falls down dead, else as usual.
float OBJcharacterType1::RS_getModelDistanceFactor()
{
    return model_distance_factor;
}

// A character begins to aim.
void OBJcharacterType1::RS_startAiming()
{
    aims_weapon = 1;
}

// Makes the weapon that a character is to get, in its hand.
void OBJcharacterType1::RS_makeWeapon()
{
    RS_characterMakeWeapon(this, TYPE1_NODE_HAND);
}

// A character aims, and looks, by two angles.
void OBJcharacterType1::RS_aimAngles(float yaw, float pitch)
{
    RS_lookAngles(yaw, pitch);
    yaw = 1.57079637f - yaw;
    gun_yaw = yaw;
    gun_pitch = pitch;
}

// A character aims at a place: its body turns there by up to 100 degrees in a second, or back to the front if the place is more than 50 degrees to one
// side or 30 degrees above or below. The body only turns to the sides, so gun_pitch is 0 again after that. The head turns to the place as well.
void OBJcharacterType1::RS_aimAt(const Vec3 &point)
{
    if (model_state == CHARACTER_HIDDEN)
        return;

    float old_yaw = gun_yaw;
    float old_pitch = gun_pitch;
    if (!RS_aimNodeAtPlace(TYPE1_NODE_MUZZLE, model_handle, &transform, &point, &gun_yaw, &gun_pitch, 0.87266463f, -0.87266463f, 0.5235988f, -0.5235988f,
                           1.7453293f, frame_seconds, 0)) {
        gun_yaw = old_yaw;
        gun_pitch = old_pitch;
        RS_relaxAim();
    }
    gun_pitch = 0.0f;
    RS_lookAt(point);
}

// A character looks by two angles.
void OBJcharacterType1::RS_lookAngles(float yaw, float pitch)
{
    head_yaw = -yaw;
    head_pitch = -pitch;
}

// Something hits a character: its AI handles the message, if it has one.
int OBJcharacterType1::RS_handleMessage(Message *message)
{
    AI *ai = RS_getAi();
    return ai ? ai->RS_takeHit(message, 0) : -1;
}

// Gives the transform of the first node of its model, or its own without a model.
void OBJcharacterType1::RS_getRootTransform(Transform *result)
{
    if (model_handle)
        RS_modelGetNodeTransform(result, model_handle, &transform, 0);
    else
        *result = transform;
}

// The AI of a character: the classes with one give it, this one has none.
AI *OBJcharacterType1::RS_getAi()
{
    return 0;
}

// The names of the animations of a character, by how it holds its weapon.
const char *const *OBJcharacterType1::RS_getAnimationNames()
{
    return type1_animation_names[weapon_grip];
}

// How a character holds its weapon, for the choice of its animations: this is the usual way.
int OBJcharacterType1::RS_getGrip()
{
    return TYPE1_TWO_HANDED;
}

OBJcharacter *AIMOVEcharacterType1::RS_getType1Character()
{
    return static_cast<OBJcharacter *>(object);
}
