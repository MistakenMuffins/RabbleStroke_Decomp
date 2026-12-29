// OBJcharacterType2: the characters whose arms and legs the program can move as well as the animation, Luke and Wedge.

class type_info;
#pragma implementation "OBJwedgeCharacterIK"
#pragma implementation "OBJcharacterType2"
#pragma implementation "OBJlukeCharacterIK"
#pragma implementation "LegIK"
#pragma implementation "R3instCallback"

#include "animation/animation.h"
#include "audio/events.h"
#include "characters/character.h"
#include "characters/character_arms.h"
#include "characters/leg_ik.h"
#include "globals.h"
#include "levels/level_numbers.h"
#include "models/model.h"
#include "objects/object.h"
#include "objects/object_table.h"
#include "player/player.h"

extern const AnimationSet type2_animations;
extern const int type2_aim_nodes[]; // the node that others aim at: only one, TYPE2_NODE_AIM
extern const NodeNames type2_parts;
extern const FootTimes type2_foot_times[]; // two for each animation, see OBJcharacterType2::RS_getFootTimes
extern const char *const type2_animation_names[];

// The animations in type2_animation_names.
enum {
    TYPE2_ANIMATION_STAND = 0,
    TYPE2_ANIMATION_READY = 1, // the same as the one before
    TYPE2_ANIMATION_SHUFFLE = 2,
    TYPE2_ANIMATION_SHUFFLE_BACK = 3,
    TYPE2_ANIMATION_WALK = 4,
    TYPE2_ANIMATION_WALK_BACK = 5,
    TYPE2_ANIMATION_JOG = 6,
    TYPE2_ANIMATION_JOG_BACK = 7,
    TYPE2_ANIMATION_RUN = 8,
    TYPE2_ANIMATION_TURN_LEFT = 9, // the same as the next one: it only stands
    TYPE2_ANIMATION_TURN_RIGHT = 10,
    TYPE2_ANIMATION_WALK_LEFT = 11, // these four: to the side, looking ahead
    TYPE2_ANIMATION_WALK_RIGHT = 12,
    TYPE2_ANIMATION_RUN_LEFT = 13,
    TYPE2_ANIMATION_RUN_RIGHT = 14,
    TYPE2_ANIMATION_DIVE_LEFT = 15,
    TYPE2_ANIMATION_DIVE_FORWARD = 16,
    TYPE2_ANIMATION_DIVE_RIGHT = 17,
    TYPE2_ANIMATION_CROUCH_DOWN = 18,
    TYPE2_ANIMATION_CROUCH_UP = 19,
    TYPE2_ANIMATION_CROUCH = 20,
    TYPE2_ANIMATION_JUMP = 22,
    TYPE2_ANIMATION_FALL = 24,
    TYPE2_ANIMATION_LAND = 25,
    TYPE2_ANIMATION_JUMP_DOUBLE = 26,
    TYPE2_ANIMATION_JUMP_FORWARD = 27,
    TYPE2_ANIMATION_RISE_FORWARD = 28,
    TYPE2_ANIMATION_FALL_FORWARD = 29,
    TYPE2_ANIMATION_LAND_FORWARD = 30,
    TYPE2_ANIMATION_JUMP_BACK = 31,
    TYPE2_ANIMATION_GRENADE_START = 34,
    TYPE2_ANIMATION_GRENADE_HOLD = 35,
    TYPE2_ANIMATION_GRENADE_THROW = 36,
    TYPE2_ANIMATION_DEATH_BELLY = 37,
    TYPE2_ANIMATION_DEATH_HEAD = 38,
    TYPE2_ANIMATION_AIM_ONE_HAND = 39,
    TYPE2_ANIMATION_AIM_TWO_HANDS = 40, // with a rifle
    TYPE2_ANIMATION_ATTACK_1 = 41, // the first of those with the light saber
    TYPE2_ANIMATION_ATTACK_3 = 42,
    TYPE2_ANIMATION_BLOCK_READY = 45,
    TYPE2_ANIMATION_FIRST_BLOCK = 46, // 11 of them, one for each strike from SABER_FIRST_BLOCK on
    TYPE2_ANIMATION_ATTACK_CENTER_HIGH = 57, // these four play while he moves, on top of the animation for that
    TYPE2_ANIMATION_ATTACK_CENTER_MIDDLE_1 = 58,
    TYPE2_ANIMATION_ATTACK_CENTER_MIDDLE_2 = 59,
    TYPE2_ANIMATION_ATTACK_CENTER_LOW = 60,
    TYPE2_ANIMATION_ATTACK_HIGH = 61,
    TYPE2_ANIMATION_ATTACK_LOW = 62,
    TYPE2_ANIMATION_ATTACK_MIDDLE_1 = 63,
    TYPE2_ANIMATION_ATTACK_MIDDLE_2 = 64,
    TYPE2_ANIMATION_PLACE_BOMB = 67 // the same as TYPE2_ANIMATION_STAND
};

// The named nodes and parts of the model, in type2_parts. arms[0] is the left arm, arms[1] the right one.
enum {
    TYPE2_NODE_WEAPON = 0, // in the right hand
    TYPE2_NODE_AIM = 2,
    TYPE2_NODE_HEAD = 7,
    TYPE2_PART_BODY_YAW = 12,
    TYPE2_PART_LEFT_SHOULDER_X = 15,
    TYPE2_PART_LEFT_SHOULDER_Y = 16,
    TYPE2_PART_LEFT_SHOULDER_Z = 17,
    TYPE2_PART_RIGHT_SHOULDER_Y = 19,
    TYPE2_PART_RIGHT_SHOULDER_Z = 20,
    TYPE2_PART_RIGHT_SHOULDER_X = 21,
    TYPE2_PART_RIGHT_ELBOW = 22,
    TYPE2_PART_RIGHT_WRIST_X = 23,
    TYPE2_PART_RIGHT_WRIST_Y = 24,
    TYPE2_PART_RIGHT_WRIST_Z = 25,
    TYPE2_PART_LEFT_ANGLES = 26, // these four: see CharacterArm::parts
    TYPE2_PART_LEFT_REACH = 27,
    TYPE2_PART_RIGHT_ANGLES = 28,
    TYPE2_PART_RIGHT_REACH = 29,
    TYPE2_PART_LEFT_ELBOW_DIRECTION = 31,
    TYPE2_NODE_LEFT_SHOULDER = 32,
    TYPE2_NODE_LEFT_HAND = 33, // what the arm reaches for
    TYPE2_PART_RIGHT_ELBOW_DIRECTION = 35,
    TYPE2_NODE_RIGHT_HAND = 37,
    TYPE2_PART_MOVE_X = 41, // how far the animation has moved it
    TYPE2_PART_MOVE_Y = 42,
    TYPE2_PART_MOVE_Z = 43,
    TYPE2_PART_LOOK_WEIGHT = 44, // 0: the animation turns the head, 1: the next two parts do
    TYPE2_PART_HEAD_YAW = 45,
    TYPE2_PART_HEAD_PITCH = 46,
    TYPE2_NODE_GRENADE = 57,
    TYPE2_NODE_CHARGE = 58
};

// Sets up what all characters of the kind OBJcharacterType2 share: their animations, and how they hold their body, arms and legs at first.
void OBJcharacterType2::RS_initShared()
{
    RS_objectAddCallback(this, this);
    OBJcharacter::RS_init();
    cape = 0;
    node_names = RS_getParts();
    RS_setAimNodes(type2_aim_nodes, 1);

    const char *class_name;
    int clips;
    RS_getAnimationClass(&class_name, &clips);
    AstHandler &animation = *this;
    RS_astLoadAnimations(animation, clips, &type2_animations, class_name, RS_getAnimationNames(), type2_animations.name_count, 2);
    RS_astSetVelocityParts(animation, TYPE2_PART_MOVE_X, TYPE2_PART_MOVE_Y, TYPE2_PART_MOVE_Z);
    RS_astSetEventCallback(animation, RS_characterStepCallback);

    aim_state = AIM_NONE;
    is_weapon_up = 0;
    is_looking = 0;
    arm_angles[0] = 0.0f;
    arm_angles[1] = 0.0f;
    arm_angles[2] = 0.0f;
    arm_angles[3] = 0.0f;
    arm_angles[4] = 0.0f;
    body_turn = 0.0f;
    wanted_turn = 0.0f;
    rifle_pitch = 0.0f;
    unk_320 = 0.0f;
    look_weight = 0.0f;
    for (int i = 0; i < 2; i++) {
        arms[i].place.u.values[0] = 0.0f;
        arms[i].place.u.values[1] = 0.0f;
        arms[i].place.u.values[2] = 0.0f;
        arms[i].elbow_direction.u.values[0] = 0.0f;
        arms[i].elbow_direction.u.values[1] = -0.5f;
        arms[i].elbow_direction.u.values[2] = -0.5f;
        arms[i].state = ARM_FREE;
        arms[i].next_state = ARM_NO_CHANGE;
        arms[i].values[0] = 0.0f;
        arms[i].values[1] = 0.0f;
        arms[i].is_beside = 0;
    }
    arms[0].hand = TYPE2_NODE_LEFT_HAND;
    arms[0].direction_part = TYPE2_PART_LEFT_ELBOW_DIRECTION;
    arms[0].parts[0] = TYPE2_PART_LEFT_ANGLES;
    arms[0].parts[1] = TYPE2_PART_LEFT_REACH;
    arms[1].hand = TYPE2_NODE_RIGHT_HAND;
    arms[1].direction_part = TYPE2_PART_RIGHT_ELBOW_DIRECTION;
    arms[1].parts[0] = TYPE2_PART_RIGHT_ANGLES;
    arms[1].parts[1] = TYPE2_PART_RIGHT_REACH;
    speed_factor = 1.0f;
    last_height = transform.position.u.values[1];
    is_blocking = 0;
    uses_leg_ik = 0;
    unk_338 = 0.0f;
    is_wedge = dynamic_cast<OBJwedgeCharacterIK<LukeCharacter> *>(this) ? 1 : 0;
}

// Updates a character with leg IK for one frame: its light saber, how it holds its weapon, how the body, the arms and the legs are turned, its cape, and
// what OBJcharacter::RS_update does for all characters.
void OBJcharacterType2::RS_updateShared()
{
    LightSaber *saber = RS_getSaberBlock();
    if (saber)
        saber->RS_updateInHand(this);

    switch (aim_state) {
    case AIM_BEGINS:
        RS_raiseWeapon();
        aim_state = AIM_STAYS;
        break;
    case AIM_ENDS:
        RS_lowerWeapon();
        aim_state = AIM_ENDED;
        break;
    case AIM_ENDED:
        aim_state = AIM_NONE;
        break;
    }
    OBJcharacterWeapon *weapon = RS_characterGetWeapon(this);
    if (weapon) {
        if (is_weapon_up) {
            if (!is_wedge)
                weapon->hold_style = 1;
            else
                weapon->hold_style = 2;
        } else {
            weapon->hold_style = 0;
        }
    }

    if (body_turn != wanted_turn) {
        if (body_turn >= wanted_turn) {
            body_turn -= frame_seconds * 4.0f;
            if (body_turn < wanted_turn)
                body_turn = wanted_turn;
        } else {
            body_turn += frame_seconds * 4.0f;
            if (body_turn > wanted_turn)
                body_turn = wanted_turn;
        }
    }
    switch (is_looking) {
    case 0:
        if (look_weight > 0.0f) {
            look_weight -= frame_seconds * 5.0f;
            if (look_weight < 0.0f)
                look_weight = 0.0f;
        }
        break;
    case 1:
        if (look_weight < 1.0f) {
            look_weight += frame_seconds * 5.0f;
            if (look_weight > 1.0f)
                look_weight = 1.0f;
        }
        break;
    }

    RS_astSetPartValue(*this, TYPE2_PART_BODY_YAW, body_turn);
    wanted_turn = 0.0f;
    RS_astSetPartValue(*this, TYPE2_PART_RIGHT_SHOULDER_Y, -gun_pitch + unk_338);
    RS_astSetPartValue(*this, TYPE2_PART_RIGHT_SHOULDER_Z, gun_yaw);
    RS_astSetPartValue(*this, TYPE2_PART_RIGHT_SHOULDER_X, arm_angles[0]);
    RS_astSetPartValue(*this, TYPE2_PART_RIGHT_ELBOW, arm_angles[1]);
    RS_astSetPartValue(*this, TYPE2_PART_RIGHT_WRIST_X, arm_angles[2] + 1.5707964f);
    RS_astSetPartValue(*this, TYPE2_PART_RIGHT_WRIST_Y, arm_angles[3]);
    RS_astSetPartValue(*this, TYPE2_PART_RIGHT_WRIST_Z, arm_angles[4]);
    RS_astSetPartValue(*this, TYPE2_PART_LOOK_WEIGHT, look_weight);
    RS_astSetPartValue(*this, TYPE2_PART_HEAD_YAW, head_yaw);
    RS_astSetPartValue(*this, TYPE2_PART_HEAD_PITCH, head_pitch);
    RS_astSetPartValue(*this, TYPE2_PART_LEFT_SHOULDER_X, -1.5707964f);
    RS_astSetPartValue(*this, TYPE2_PART_LEFT_SHOULDER_Y, rifle_pitch);
    RS_astSetPartValue(*this, TYPE2_PART_LEFT_SHOULDER_Z, -1.5707964f);
    unk_338 = 0.0f;

    if (uses_leg_ik) {
        int kind = RS_getLegMode();
        const FootTimes *times = RS_getFootTimes();
        LegIK::RS_update(*this, &RS_changeTransform(), model_handle, kind, &speed_factor, times, ground_height);
    }

    ModelInstance *instance = RS_modelInstance(model_handle);
    if (instance) {
        int node = RS_modelNamedNode(model_handle, TYPE2_NODE_LEFT_SHOULDER);
        Matrix34 from_node; // does nothing
        Matrix34 to_model;
        Vec3 places[2]; // of the hands, in the model
        int hands[2]; // their nodes
        RS_mtxInverse(from_node, instance->node_matrices[node]);
        const Transform &place = transform;
        Mtx43ToMtxScaled(&place, to_model);
        RS_mtxInverse(to_model, to_model);

        int i;
        for (i = 0; i < 2; i++) {
            if (arms[i].next_state != ARM_NO_CHANGE)
                arms[i].state = arms[i].next_state;
            switch (arms[i].state) {
            case ARM_FREE:
                RS_astSetPartValue(*this, arms[i].parts[0], 0.0f);
                RS_astSetPartValue(*this, arms[i].parts[1], 0.0f);
                break;
            case ARM_SABER:
                RS_astSetPartValue(*this, arms[i].parts[0], 1.0f);
                RS_astSetPartValue(*this, arms[i].parts[1], 0.0f);
                break;
            case ARM_AIMS:
                RS_astSetPartValue(*this, arms[i].parts[0], 0.5f);
                RS_astSetPartValue(*this, arms[i].parts[1], 0.0f);
                break;
            case ARM_CHANGES: {
                float wanted_0;
                float wanted_1;
                switch (arms[i].wanted_state) {
                case ARM_FREE:
                    wanted_0 = 0.0f;
                    wanted_1 = arms[i].values[1];
                    break;
                case ARM_SABER:
                    wanted_0 = 1.0f;
                    wanted_1 = 0.0f;
                    break;
                case ARM_REACHES:
                    wanted_0 = wanted_1 = 1.0f;
                    break;
                case ARM_AIMS:
                    wanted_0 = 0.5f;
                    wanted_1 = 0.0f;
                    break;
                default:
                    wanted_0 = wanted_1 = 0.0f;
                    break;
                }
                float step;
                if (arms[i].wanted_state == ARM_FREE)
                    step = frame_seconds * 2.0f;
                else
                    step = frame_seconds * 4.0f;
                RS_RAISE_TOWARDS(arms[i].values[0], wanted_0, step)
                RS_RAISE_TOWARDS(arms[i].values[1], wanted_1, step)
                RS_astSetPartValue(*this, arms[i].parts[0], arms[i].values[0]);
                RS_astSetPartValue(*this, arms[i].parts[1], arms[i].values[1]);
                if (arms[i].values[0] == wanted_0 && arms[i].values[1] == wanted_1)
                    arms[i].state = arms[i].wanted_state;
                if (arms[i].wanted_state != ARM_REACHES)
                    break;
                if (arms[i].is_beside)
                    arms[i].place.RS_setSum(arms[i].offset, place.position);
                if (arms[i].state != ARM_REACHES)
                    goto reach;
            }
            case ARM_REACHES:
                RS_astSetPartValue(*this, arms[i].parts[0], 1.0f);
                RS_astSetPartValue(*this, arms[i].parts[1], 1.0f);
            reach:
                hands[i] = RS_modelNamedNode(model_handle, arms[i].hand);
                PSMTXMultVec(&places[i], to_model, &arms[i].place);
                RS_astSetPartVector(*this, arms[i].direction_part, &arms[i].elbow_direction);
                break;
            }
        }

        int used = RS_animGetUsedTracks(&instance->animation);
        for (i = 0; i < MAX_MODEL_TRACKS; i++) {
            if (used >> i & 1) {
                AnimNode *nodes = RS_animGetTrackNodes(&instance->animation, i);
                if (nodes) {
                    for (int arm = 0; arm < 2; arm++) {
                        if (arms[arm].state == ARM_REACHES || (arms[arm].state == ARM_CHANGES && arms[arm].wanted_state == ARM_REACHES))
                            nodes[hands[arm]].place = places[arm];
                    }
                }
            }
        }
    }
    OBJcharacter::RS_update();
    if (cape)
        cape->RS_update(frame_seconds);
}

// Chooses the animation for how a character moves now: up to 45 degrees off, ahead or back, by its speed, else to one of the sides.
int OBJcharacterType2::RS_getMoveAnimation(int *flags)
{
    const Transform &place = transform;
    *flags = 0;
    if (place.speed != 0.0f) {
        float turn = RS_angleDifference(RS_directionGetHeading(place.velocity.u.values[0], place.velocity.u.values[2]),
                                        RS_directionGetHeading(place.rotation[2].u.values[0], place.rotation[2].u.values[2]));
        if (RS_abs(turn) < 0.7853982f) {
            *flags = ANIMATION_SPEED_AHEAD;
            if (place.speed < 1.7f)
                return TYPE2_ANIMATION_WALK;
            if (place.speed < 3.0f)
                return TYPE2_ANIMATION_JOG;
            return TYPE2_ANIMATION_RUN;
        }
        if (RS_abs(turn) > 2.3561945f) {
            *flags = ANIMATION_SPEED_AHEAD;
            if (place.speed < 2.5f)
                return TYPE2_ANIMATION_WALK_BACK;
            return TYPE2_ANIMATION_JOG_BACK;
        }
        if (turn > 0.0f) {
            *flags = ANIMATION_SPEED_SIDEWAYS;
            return TYPE2_ANIMATION_RUN_LEFT;
        }
        *flags = ANIMATION_SPEED_SIDEWAYS;
        return TYPE2_ANIMATION_RUN_RIGHT;
    }
    return TYPE2_ANIMATION_STAND;
}

// Finds when the feet touch the ground in the animation that plays. For one without such times it gives those of TYPE2_ANIMATION_SHUFFLE.
const FootTimes *OBJcharacterType2::RS_getFootTimes()
{
    int index;
    switch (current_animation) {
    case TYPE2_ANIMATION_WALK:
        index = 1;
        break;
    case TYPE2_ANIMATION_JOG:
        index = 2;
        break;
    case TYPE2_ANIMATION_RUN:
        index = 3;
        break;
    case TYPE2_ANIMATION_WALK_LEFT:
        index = 4;
        break;
    case TYPE2_ANIMATION_WALK_RIGHT:
        index = 5;
        break;
    case TYPE2_ANIMATION_RUN_LEFT:
        index = 6;
        break;
    case TYPE2_ANIMATION_RUN_RIGHT:
        index = 7;
        break;
    case TYPE2_ANIMATION_WALK_BACK:
        index = 8;
        break;
    case TYPE2_ANIMATION_JOG_BACK:
        index = 9;
        break;
    case TYPE2_ANIMATION_SHUFFLE:
        index = 0;
        break;
    default:
        index = 0;
        break;
    }
    return &RS_getAllFootTimes()[index << 1];
}

// A character aims at a place, bit by bit. With a weapon for one hand the right arm turns there, and the body only as far as the place is more than 45 degrees
// off, by up to 55 degrees. With a rifle the body turns, and both arms go up and down together. With a light saber no arm aims. The head turns there, too.
void OBJcharacterType2::RS_aimAt(const Vec3 &point)
{
    if (aim_state != AIM_STAYS)
        return;

    OBJcharacterWeapon *weapon = (OBJcharacterWeapon *)RS_handleToObject(weapon_handle);
    if (weapon) {
        const Transform &place = weapon->transform;
        if (!RS_weaponTypeIsLightSaber(weapon_type)) {
            if (!RS_weaponTypeIsRifle(weapon_type)) {
                RS_changeArm<ARM_AIMS>(this, 1);
                RS_changeArm<ARM_FREE>(this, 0);
                AstHandler &animation = *this;
                if (animation.overlay != TYPE2_ANIMATION_AIM_ONE_HAND)
                    RS_astStartOverlay(animation, TYPE2_ANIMATION_AIM_ONE_HAND, 1.0f, 1, 0.1f);

                float turn = RS_directionGetHeading(point.u.values[0] - place.position.u.values[0], point.u.values[2] - place.position.u.values[2]);
                const Transform &own_place = transform;
                turn = RS_angleDifference(turn, RS_directionGetHeading(own_place.rotation[2].u.values[0], own_place.rotation[2].u.values[2]));
                if (turn > 0.7853982f) {
                    wanted_turn = turn - 0.7853982f;
                    if (wanted_turn > 0.9599311f)
                        wanted_turn = 0.9599311f;
                } else if (turn < -0.7853982f) {
                    wanted_turn = turn + 0.7853982f;
                    if (wanted_turn < -0.9599311f)
                        wanted_turn = -0.9599311f;
                }

                Transform upright = place;
                RS_transformSetUpright(&upright);
                Vec3 way; // from the place to the weapon
                way.RS_setDifference(place.position, point);
                RS_vec3Normalize(&way);
                float step = frame_seconds * 20.0f;
                if (gun_pitch != 3.6651914f) // the arm is not yet as far up as it can go
                    gun_yaw -= way.RS_dot(upright.rotation[0]) * step;
                else
                    RS_MOVE_TOWARDS(gun_yaw, 1.5707964f, frame_seconds * 10.0f)
                if (gun_yaw > 3.1415927f)
                    gun_yaw = 3.1415927f;
                else if (gun_yaw < -0.7853982f)
                    gun_yaw = -0.7853982f;
                gun_pitch -= way.RS_dot(upright.rotation[1]) * step;
                if (gun_pitch > 3.6651914f)
                    gun_pitch = 3.6651914f;
                else if (gun_pitch < -1.5707964f)
                    gun_pitch = -1.5707964f;
                RS_RAISE_TOWARDS(arm_angles[0], 1.5707964f, frame_seconds * 10.0f)
            } else {
                RS_changeArm<ARM_AIMS>(this, 0);
                RS_changeArm<ARM_AIMS>(this, 1);
                AstHandler &animation = *this;
                if (animation.overlay != TYPE2_ANIMATION_AIM_TWO_HANDS)
                    RS_astStartOverlay(animation, TYPE2_ANIMATION_AIM_TWO_HANDS, 1.0f, 2, 0.1f);

                gun_yaw = 1.5707964f;
                Transform upright = place;
                RS_transformSetUpright(&upright);
                Vec3 way; // from the place to the weapon
                way.RS_setDifference(place.position, point);
                RS_vec3Normalize(&way);
                wanted_turn = body_turn - way.RS_dot(upright.rotation[0]);
                float limit = character_flags & CHARACTER_FLAG_HAS_AI ? 0.87266463f : 1.5707964f;
                if (wanted_turn < -limit)
                    wanted_turn = -limit;
                else if (wanted_turn > limit)
                    wanted_turn = limit;
                if (way.RS_dot(place.rotation[2]) <= 0.0f) { // the place is ahead of the weapon
                    float turn = way.RS_dot(upright.rotation[1]);
                    float step = frame_seconds * 20.0f;
                    gun_pitch -= turn * step;
                } else {
                    gun_pitch *= 0.9f;
                }
                if (gun_pitch > 3.6651914f)
                    gun_pitch = 3.6651914f;
                else if (gun_pitch < -1.5707964f)
                    gun_pitch = -1.5707964f;
                rifle_pitch = -gun_pitch;
                RS_RAISE_TOWARDS(arm_angles[0], 1.5707964f, frame_seconds * 10.0f)
            }
        } else {
            is_weapon_up = 0;
            RS_changeArm<ARM_FREE>(this, 0);
            RS_changeArm<ARM_SABER>(this, 1);
        }
    }
    is_looking = 1;
    RS_lookAt(point);
}

// A character looks at a place: turns its head there, bit by bit, up to 55 degrees to the sides and 10 up or down. If the place is too far to one side the head
// is level.
void OBJcharacterType2::RS_lookAt(const Vec3 &point)
{
    Transform head;
    RS_modelGetNodeTransform(&head, model_handle, &transform, TYPE2_NODE_HEAD);
    Vec3 way;
    way.RS_setDifference(point, head.position);
    RS_vec3Normalize(&way);
    head_yaw += way.RS_dot(head.rotation[0]) * frame_seconds * 5.0f;
    if (head_yaw > 0.9599311f) {
        head_yaw = 0.9599311f;
        head_pitch = 0.0f;
    } else if (head_yaw < -0.9599311f) {
        head_yaw = -0.9599311f;
        head_pitch = 0.0f;
    } else {
        head_pitch -= way.RS_dot(head.rotation[1]) * frame_seconds * 5.0f;
        if (head_pitch > 0.17453292f)
            head_pitch = 0.17453292f;
        else if (head_pitch < -0.17453292f)
            head_pitch = -0.17453292f;
    }
}

// A character begins a strike with its light saber, or a way to block: chooses the animation, and starts the sound. animation: the number of the strike, see
// OBJcharacter::strike. If it aims or if another animation plays on top the strike waits for the end of that.
void OBJcharacterType2::RS_startStrike(int animation, int is_on_top)
{
    if (strike_state)
        return;

    float speed = RS_levelHistoryGet(0, 0) == LEVEL_NUMBER_B_04_DAGOBAH ? 1.5f : 2.3f;
    int plays_once = 1;
    int number;
    strike_outlasts_animation = 0;
    has_struck = 1;
    switch (animation) {
    case STRIKE_FIRST:
        number = TYPE2_ANIMATION_ATTACK_1;
        break;
    case 1:
        number = TYPE2_ANIMATION_ATTACK_3;
        break;
    case STRIKE_MOVING_HIGH:
        number = TYPE2_ANIMATION_ATTACK_CENTER_HIGH;
        break;
    case STRIKE_MOVING_MIDDLE_1:
        number = TYPE2_ANIMATION_ATTACK_CENTER_MIDDLE_1;
        break;
    case STRIKE_MOVING_MIDDLE_2:
        number = TYPE2_ANIMATION_ATTACK_CENTER_MIDDLE_2;
        break;
    case STRIKE_LOW:
        number = TYPE2_ANIMATION_ATTACK_CENTER_LOW;
        break;
    case STRIKE_STANDING_HIGH:
        number = TYPE2_ANIMATION_ATTACK_HIGH;
        break;
    case STRIKE_STANDING_MIDDLE_1:
        number = TYPE2_ANIMATION_ATTACK_MIDDLE_1;
        break;
    case STRIKE_STANDING_MIDDLE_2:
        number = TYPE2_ANIMATION_ATTACK_MIDDLE_2;
        break;
    case STRIKE_STANDING_LOW:
        number = TYPE2_ANIMATION_ATTACK_LOW;
        break;
    case STRIKE_READY_TO_BLOCK:
        number = TYPE2_ANIMATION_BLOCK_READY;
        strike_outlasts_animation = 1;
        break;
    case SABER_FIRST_BLOCK:
    case 8:
    case 9:
    case 10:
    case 11:
    case 12:
    case 13:
    case 14:
    case 15:
    case 16:
    case SABER_FIRST_BLOCK + SABER_POSES - 1:
        strike_outlasts_animation = 1;
        speed = 4.0f;
        number = TYPE2_ANIMATION_FIRST_BLOCK + animation - SABER_FIRST_BLOCK;
        break;
    default:
        return;
    }

    if (RS_playerGetCraftType(0) == PLAYER::PLAYER_TYPE_LUKE_DAGOBAH)
        RS_eventPlayAtPlace(&transform, "player_lightsaber_wave_500");
    else
        RS_eventPlayAtPlace(&transform, "player_lightsaber_wave");

    strike_is_on_top = is_on_top;
    strike = animation;
    if (aim_state == AIM_STAYS) {
        RS_stopAiming();
        strike_state = STRIKE_WAITS;
    } else {
        AstHandler &handler = *this;
        if (RS_astHasOverlay(handler)) {
            strike_state = STRIKE_WAITS;
        } else {
            strike = animation;
            if (strike_is_on_top)
                RS_astStartOverlay(handler, number, speed, 0, 0.1f);
            else
                RS_astPlay(handler, number, speed, !plays_once);
            strike_state = STRIKE_PLAYS;
        }
    }
}

// Updates the strike of a character with its light saber for one frame: ends it when its animation is over, or nearly over if it plays on the whole body.
// BUG: of the strikes that had to wait only number 0 is started; all others end here without an animation.
void OBJcharacterType2::RS_updateStrike()
{
    if (strike_state == STRIKE_NONE)
        return;

    if (strike_state == STRIKE_WAITS) {
        AstHandler &animation = *this;
        if (!RS_astHasOverlay(animation) && aim_state == AIM_NONE) {
            if (strike) {
                strike_state = STRIKE_NONE;
            } else {
                float speed = 2.0f;
                if (strike_is_on_top)
                    RS_astStartOverlay(animation, TYPE2_ANIMATION_ATTACK_1, speed, 0, 0.1f);
                else
                    RS_astPlay(animation, TYPE2_ANIMATION_ATTACK_1, speed, ANIMATION_SPEED_AHEAD);
                strike_state = STRIKE_PLAYS;
            }
        }
    } else if (strike_state == STRIKE_PLAYS) {
        if (!strike_outlasts_animation) {
            if (strike_is_on_top) {
                if (RS_astGetOverlayProgress(this) >= 1.0f)
                    RS_endStrike();
            } else {
                if (RS_astGetProgress(this) >= 0.8f)
                    RS_endStrike();
            }
        }
    }
}

template struct OBJlukeCharacterIK<OBJcharacterType2, OBJLukeWeapons>;
template struct OBJwedgeCharacterIK<LukeCharacter>;

// The animations for a jump forwards: it begins, goes up, goes down, and ends.
int OBJcharacterType2::RS_getForwardJumpAnimation()
{
    return TYPE2_ANIMATION_JUMP_FORWARD;
}

int OBJcharacterType2::RS_getForwardRiseAnimation()
{
    return TYPE2_ANIMATION_RISE_FORWARD;
}

int OBJcharacterType2::RS_getForwardFallAnimation()
{
    return TYPE2_ANIMATION_FALL_FORWARD;
}

int OBJcharacterType2::RS_getForwardLandAnimation()
{
    return TYPE2_ANIMATION_LAND_FORWARD;
}

// The animation for a jump backwards.
int OBJcharacterType2::RS_getBackwardJumpAnimation()
{
    return TYPE2_ANIMATION_JUMP_BACK;
}

int OBJcharacterType2::RS_getCrouchAnimation()
{
    return TYPE2_ANIMATION_CROUCH_DOWN;
}

int OBJcharacterType2::RS_getStandUpAnimation()
{
    return TYPE2_ANIMATION_CROUCH_UP;
}

int OBJcharacterType2::RS_getCrouchedAnimation()
{
    return TYPE2_ANIMATION_CROUCH;
}

// The animations for rolling to one side or ahead.
int OBJcharacterType2::RS_getRollLeftAnimation()
{
    return TYPE2_ANIMATION_DIVE_LEFT;
}

int OBJcharacterType2::RS_getRollForwardAnimation()
{
    return TYPE2_ANIMATION_DIVE_FORWARD;
}

int OBJcharacterType2::RS_getRollRightAnimation()
{
    return TYPE2_ANIMATION_DIVE_RIGHT;
}

int OBJcharacterType2::RS_getGrenadeStartAnimation()
{
    return TYPE2_ANIMATION_GRENADE_START;
}

int OBJcharacterType2::RS_getGrenadeHoldAnimation()
{
    return TYPE2_ANIMATION_GRENADE_HOLD;
}

int OBJcharacterType2::RS_getGrenadeThrowAnimation()
{
    return TYPE2_ANIMATION_GRENADE_THROW;
}

// The animation for putting down a bomb, which PLAYER::RS_startCameraShot plays for its kind 2.
int OBJcharacterType2::RS_getPlaceBombAnimation()
{
    return TYPE2_ANIMATION_PLACE_BOMB;
}

// The node of its model that holds a detonator charge (OBJdetonatorChargeAI::RS_place).
int OBJcharacterType2::RS_getChargeNode()
{
    return TYPE2_NODE_CHARGE;
}

// Whether a character holds its light saber up against lasers.
int OBJcharacterType2::RS_isActive()
{
    return is_blocking ? 1 : 0;
}

// The cape of a character, or 0.
CLOTHmanager *OBJcharacterType2::RS_getCape()
{
    return cape;
}

CLOTHmanager *OBJcharacterType2::RS_getCapeConst()
{
    return cape;
}

const NodeNames *OBJcharacterType2::RS_getParts()
{
    return &type2_parts;
}

void OBJcharacterType2::RS_getAnimationClass(const char **class_name, int *clips)
{
    *class_name = "lukeCharacterPly";
    *clips = 13;
}

void RS_lukeGetAiAnimationClass(OBJcharacterType2 *character, const char **class_name, int *clips)
{
    *class_name = "lukeCharacterAI";
    *clips = 14;
}

// Removes what belongs to a character with leg IK: what all characters have, and what RS_freeCape deletes.
void OBJcharacterType2::RS_free()
{
    OBJcharacter::RS_free();
    RS_freeCape();
}

// Makes the cape of a character.
void OBJcharacterType2::RS_createCape()
{
    cape = CLOTHmanager::RS_create(this);
}

// The cape of a character hangs as at first again.
void OBJcharacterType2::RS_resetCape()
{
    if (cape)
        cape->RS_reset();
}

// Deletes the cape of a character.
void OBJcharacterType2::RS_freeCape()
{
    if (cape) {
        delete cape;
        cape = 0;
    }
}

int OBJcharacterType2::RS_getStandAnimation()
{
    return TYPE2_ANIMATION_STAND;
}

int OBJcharacterType2::RS_getReadyAnimation()
{
    return TYPE2_ANIMATION_READY;
}

int OBJcharacterType2::RS_getWalkAnimation()
{
    return TYPE2_ANIMATION_WALK;
}

int OBJcharacterType2::RS_getRunAnimation()
{
    return TYPE2_ANIMATION_RUN;
}

int OBJcharacterType2::RS_getTurnLeftAnimation()
{
    return TYPE2_ANIMATION_TURN_LEFT;
}

int OBJcharacterType2::RS_getTurnRightAnimation()
{
    return TYPE2_ANIMATION_TURN_RIGHT;
}

int OBJcharacterType2::RS_getJumpAnimation()
{
    return TYPE2_ANIMATION_JUMP;
}

// The animation for jumping again in the air.
int OBJcharacterType2::RS_getDoubleJumpAnimation()
{
    return TYPE2_ANIMATION_JUMP_DOUBLE;
}

int OBJcharacterType2::RS_getFallAnimation()
{
    return TYPE2_ANIMATION_FALL;
}

int OBJcharacterType2::RS_getLandAnimation()
{
    return TYPE2_ANIMATION_LAND;
}

// The animation with which it falls down dead: one of two at random.
int OBJcharacterType2::RS_getDeathAnimation(Message *)
{
    return RS_randFloat() < 0.5f ? TYPE2_ANIMATION_DEATH_BELLY : TYPE2_ANIMATION_DEATH_HEAD;
}

// The same animation as for falling down dead.
int OBJcharacterType2::RS_getHitAnimation(Message *message)
{
    return RS_getDeathAnimation(message);
}

// Whether bots hear a character: when it jogs or runs, not when it walks or goes back.
int OBJcharacterType2::RS_canBeHeard()
{
    return current_animation == TYPE2_ANIMATION_JOG || current_animation == TYPE2_ANIMATION_RUN || current_animation == TYPE2_ANIMATION_RUN_LEFT
        || current_animation == TYPE2_ANIMATION_RUN_RIGHT ? 1 : 0;
}

// A character begins to block with its light saber (is_blocking), if it has one.
void OBJcharacterType2::RS_startBlocking()
{
    is_blocking = 1;
    LightSaber *saber = RS_getSaberBlock();
    if (saber)
        RS_saberBlockStart(saber);
}

// A character no longer blocks with its light saber.
void OBJcharacterType2::RS_stopBlocking()
{
    is_blocking = 0;
    LightSaber *saber = RS_getSaberBlock();
    if (saber)
        RS_saberBlockStop(saber);
}

// A part of a character handles a message: there is none here.
int OBJcharacterType2::RS_partHandleMessage(Message *message, int *handled)
{
    *handled = 0;
    return -1;
}

// The light saber that a character can hold up against lasers: most have none.
LightSaber *OBJcharacterType2::RS_getSaberBlock()
{
    return 0;
}

// The place that the animation has moved the model to, from three parts of the model; zero if the model has no such parts.
Vec3 OBJcharacterType2::RS_getAnimationPlace()
{
    if (!RS_modelInstanceHasPart(model_handle, TYPE2_PART_MOVE_X))
        return zero_vector;
    AstHandler &animation = *this;
    Vec3 place;
    place.u.values[0] = RS_astGetPartValue(animation, TYPE2_PART_MOVE_X);
    place.u.values[1] = RS_astGetPartValue(animation, TYPE2_PART_MOVE_Y);
    place.u.values[2] = RS_astGetPartValue(animation, TYPE2_PART_MOVE_Z);
    return place;
}

// The legs of a character start again from the height that it has now, as if it had just gone down a little.
void OBJcharacterType2::RS_resetLegs()
{
    LegIK &legs = *this;
    legs.last_height = transform.position.u.values[1];
    legs.height_offset = 0.0f;
}

// How much faster it moves than its animations do: slower on slopes, see LegIK::RS_update.
float OBJcharacterType2::RS_getSpeedFactor()
{
    return speed_factor;
}

// Takes height_offset away from the height of a character again.
void OBJcharacterType2::RS_undoLegOffset()
{
    Transform &transform = RS_changeTransform();
    transform.position.u.values[1] -= height_offset;
}

// The legs of a character get the height that they stand at.
void OBJcharacterType2::RS_setGroundHeight(float height)
{
    last_height = height;
}

// Says how a character moves, for LegIK::RS_update, by the animation that plays: LEG_MODE_...
int OBJcharacterType2::RS_getLegMode()
{
    bool is_in_air = jump_state ? true : false;
    if (is_in_air)
        return LEG_MODE_FREE;
    switch (current_animation) {
    case TYPE2_ANIMATION_STAND:
    case TYPE2_ANIMATION_READY:
        return LEG_MODE_STAND;
    case TYPE2_ANIMATION_SHUFFLE:
    case TYPE2_ANIMATION_WALK:
        return LEG_MODE_FORWARD;
    case TYPE2_ANIMATION_JOG:
    case TYPE2_ANIMATION_RUN:
        return LEG_MODE_RUN;
    case TYPE2_ANIMATION_WALK_LEFT:
    case TYPE2_ANIMATION_RUN_LEFT:
        return LEG_MODE_LEFT;
    case TYPE2_ANIMATION_WALK_RIGHT:
    case TYPE2_ANIMATION_RUN_RIGHT:
        return LEG_MODE_RIGHT;
    case TYPE2_ANIMATION_SHUFFLE_BACK:
    case TYPE2_ANIMATION_WALK_BACK:
    case TYPE2_ANIMATION_JOG_BACK:
        return LEG_MODE_BACK;
    default:
        return LEG_MODE_FREE_2;
    }
}

// When the feet touch the ground in the animations of a character with leg IK.
const FootTimes *OBJcharacterType2::RS_getAllFootTimes()
{
    return type2_foot_times;
}

// A character begins to aim with its weapon, if it does not do so already.
void OBJcharacterType2::RS_startAiming()
{
    if (aim_state == AIM_NONE)
        aim_state = AIM_BEGINS;
}

// A character ends aiming with its weapon.
void OBJcharacterType2::RS_stopAiming()
{
    if (aim_state == AIM_STAYS)
        aim_state = AIM_ENDS;
}

// Does nothing: RS_lowerWeapon puts the arms back.
void OBJcharacterType2::RS_relaxAim()
{
}

// What all characters do here, and the head is turned by head_yaw and head_pitch, no longer by the animation.
void OBJcharacterType2::RS_startLooking()
{
    OBJcharacter::RS_startLooking();
    is_looking = 1;
}

// What all characters do here, and unless aims_weapon is set, the animation turns the head again.
void OBJcharacterType2::RS_stopLooking()
{
    OBJcharacter::RS_stopLooking();
    if (!aims_weapon)
        is_looking = 0;
}

// Whether the arm of a character aims with its weapon, so that it can fire.
int OBJcharacterType2::RS_canFire()
{
    return arms[1].state == ARM_AIMS;
}

// The model of a character has changed: its animations need to know that.
void OBJcharacterType2::RS_onModelChanged()
{
    RS_astLoadPartWeights(*this, model_handle);
}

// Whether the weapon of a character keeps the way that it points, which OBJcharacterWeapon::RS_moveToHand asks: it does while it is up.
int OBJcharacterType2::RS_keepsWeaponDirection()
{
    return is_weapon_up ? 1 : 0;
}

// Makes the weapon that a character is to get, in its usual hand.
void OBJcharacterType2::RS_makeWeapon()
{
    RS_characterMakeWeapon(this, TYPE2_NODE_WEAPON);
}

// A character raises the arm with its weapon.
void OBJcharacterType2::RS_raiseWeapon()
{
    arm_angles[0] = gun_yaw = 1.5707964f;
}

// A character lowers its weapon: the animation for that ends, and the arms move back to where the usual animation has them.
void OBJcharacterType2::RS_lowerWeapon()
{
    RS_astFadeOutOverlay(*this, 0.3f);
    RS_changeArm<ARM_FREE>(this, 0);
    RS_changeArm<ARM_FREE>(this, 1);
    is_weapon_up = 0;
    if (!(character_flags & CHARACTER_FLAG_LOOKS))
        is_looking = 0;
}

// A character has another weapon in its hand: the angles of the arm that holds it go back to 0.
void OBJcharacterType2::RS_setMuzzleObject(int handle)
{
    arm_angles[0] = 0.0f;
    arm_angles[1] = 0.0f;
    arm_angles[2] = 0.0f;
    arm_angles[3] = 0.0f;
    arm_angles[4] = 0.0f;
}

// Puts a grenade into the hand of a character that begins to throw, if it has none there yet.
void OBJcharacterType2::RS_takeGrenade()
{
    if (grenade_handle == NO_HANDLE || !RS_handleResolve(grenade_handle)) {
        OBJcharacterWeaponGrenadeDummy *grenade = OBJcharacterWeaponGrenadeDummy::RS_create(GRP_LASER_OBJECTS);
        grenade->RS_init(OBJcharacterWeapon::WEAPON_TYPE_GRENADE, 0, 0);
        RS_characterWeaponSetOwner(grenade, WObject::handle, TYPE2_NODE_GRENADE);
        grenade_handle = grenade->WObject::handle;
    }
}

// A character has got a light saber: starts the angles of the arm that holds it.
void OBJcharacterType2::RS_onGotSaber(OBJcharacterWeapon *weapon)
{
    RS_saberInitArm((OBJcharacterWeaponLightSaber *)weapon, &gun_yaw, &gun_pitch, &arm_angles[0], &arm_angles[1], &arm_angles[2], &arm_angles[3],
        &arm_angles[4]);
}

// Moves the arm with the light saber for one frame: with a strike, or as the saber says.
void OBJcharacterType2::RS_updateSaberArm(R3Object *saber)
{
    RS_updateStrike();
    if (!strike_state)
        RS_saberUpdateArm((OBJcharacterWeaponLightSaber *)saber, &gun_yaw, &gun_pitch, &arm_angles[0], &arm_angles[1], &arm_angles[2], &arm_angles[3],
            &arm_angles[4]);
}

const char *const *OBJcharacterType2::RS_getAnimationNames()
{
    return type2_animation_names;
}

// Plays a footstep at the character, or at the node of its model that RS_getFootNode gives: that of walking or that of running, after its animation.
void OBJcharacterType2::RS_playFootstep(int foot, int, int is_down)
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

    switch (current_animation) {
    case TYPE2_ANIMATION_SHUFFLE:
    case TYPE2_ANIMATION_SHUFFLE_BACK:
    case TYPE2_ANIMATION_WALK:
    case TYPE2_ANIMATION_WALK_BACK:
    case TYPE2_ANIMATION_WALK_LEFT:
    case TYPE2_ANIMATION_WALK_RIGHT:
        RS_footstepPlay(place, 0, 0, 1);
        break;
    case TYPE2_ANIMATION_JOG:
    case TYPE2_ANIMATION_JOG_BACK:
    case TYPE2_ANIMATION_RUN:
    case TYPE2_ANIMATION_RUN_LEFT:
    case TYPE2_ANIMATION_RUN_RIGHT:
        RS_footstepPlay(place, 0, 0, 0);
        break;
    }
}

// A foot of a character touches the ground: starts the effect for that, where the foot is.
void OBJcharacterType2::RS_leaveFootprint(int foot, int is_down)
{
    if (is_down) {
        Transform place;
        int node = RS_getFootNode(foot);
        if (node == -1) {
            place = transform;
        } else {
            RS_modelGetNodeTransform(&place, model_handle, &transform, node);
            RS_characterGetUprightAxes(this, place.rotation);
        }
        RS_eventPlayAtPlace(&place, "VFX_footprintCharacter");
    }
}
