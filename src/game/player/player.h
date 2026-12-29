#ifndef PLAYER_H
#define PLAYER_H

#include "hud/hud_switches.h"
#include "models/model.h"
#include "player/player_config.h"
#include "system/array.h"
#include "system/list.h"
#include "characters/character.h"
#include "globals.h"
#include "player/ground.h"
#include "player/input.h"
#include "camera/player_camera.h"
#include "player/tag_point.h"
#include "weapons/weapon.h"

// The types of Message that weapons send.
enum {
    MESSAGE_LASER_HIT = 1,
    MESSAGE_ION_HIT = 2, // or the shot of a stun gun
    MESSAGE_ROCKET_HIT = 3,
    MESSAGE_EXPLOSION = 4, // something has exploded near it
    MESSAGE_FLAK = 5, // an explosion or smoke of a place in the level data is near it (explosion.h)
    MESSAGE_CLOSE_HIT = 6, // a bot has hit it from close by (RS_botUpdateAttackClose)
    MESSAGE_DESTROY = 7, // RS_objectDestroyByHandle sends it, with more damage than an object can stand
    MESSAGE_SELF_DESTRUCT = 8, // a probe droid sends it to itself when it blows itself up next to its target (AIMOVEprobeDroid::RS_aiUpdate). An AT-AT falls
                               // forward by it
    MESSAGE_COLLAPSE = 9, // an AT-AT falls in on itself
    MESSAGE_FROM_SCRIPT = 10 // the one that BOT_COMMAND_SEND_MESSAGE sends: an object that it destroys is
                             // removed at once
};

// PLAYER::damage_state: what has happened to a player without health.
enum {
    DAMAGE_NONE = 0,
    DAMAGE_DESTROYED_AT_ONCE = 1, // he does not fall first
    DAMAGE_FALLS = 2,
    DAMAGE_DESTROYED = 3
};

// PLAYERactor::actor_state: what a player on foot does.
enum ActorState {
    ACTOR_STANDS = 0, // he stands
    ACTOR_WALKS = 1,
    ACTOR_STATE_2 = 2,
    ACTOR_JUMPS = 3,
    ACTOR_CLIMBS = 4, // on a rope
    ACTOR_FALLS = 5,
    ACTOR_STATE_6 = 6, // nothing moves him
    ACTOR_CROUCHES = 7,
    ACTOR_ROLLS = 8,
    ACTOR_LOOKS_AROUND = 9, // the camera sees through his eyes
    ACTOR_IS_DESTROYED = 10,
    ACTOR_STRIKES = 11, // while is_jumping of his character is set
    ACTOR_IN_SHOT = 12, // see PLAYER_SHOT_ANIMATION
    ACTOR_STATE_COUNT = 13 // none of them yet
};

// PLAYERactor::way: which way a player on foot walks, seen from where he looks.
enum ActorWay {
    ACTOR_WAY_NONE = 0,
    ACTOR_WAY_FORWARD = 1,
    ACTOR_WAY_BACK = 2,
    ACTOR_WAY_MINUS_X = 3, // to the side
    ACTOR_WAY_X = 4, // to the other side
    ACTOR_WAY_COUNT = 5
};

struct PLAYERcraft;
struct LaserInfo;
struct L3DplayerStart;
struct GroundHit;
struct OBJbasicCable;
struct PLAYERclsnHandler;
struct CameraTargetFinder; // this and the next one are in player_camera.h
struct PLAYERcameraManager;

struct Message {
    int shot_handle; // the rocket or the like that has hit it, or -1
    int sender_handle; // who has hit it, or -1
    int side; // his side, SIDE_...; 0: none
    int type;
    int weapon; // which weapon it was, see WPNCtrlBase::weapon_type
    int damage;
    const Vec3 *direction; // of the shot; may be 0
    const GroundHit *hit; // where it was hit; may be 0
    const LaserInfo *(*get_laser_info)(int unk_r3); // only of lasers: call it with 0 (see laser.h)

    // For the shots of stun guns, the older rockets and falling TIEs.
    void RS_setHit(int shot_handle, int side, int sender_handle, int type, int damage, const Vec3 *direction, const GroundHit *hit)
    {
        this->shot_handle = shot_handle;
        this->sender_handle = sender_handle;
        this->side = side;
        this->type = type;
        weapon = 0;
        this->damage = damage;
        this->direction = direction;
        this->hit = hit;
        get_laser_info = 0;
    }

    // The same for the other rockets.
    void RS_set(int shot_handle, int sender_handle, int side, int type, int damage, const Vec3 *direction, const GroundHit *hit,
        const LaserInfo *(*get_laser_info)(int unk_r3) = 0)
    {
        this->shot_handle = shot_handle;
        this->sender_handle = sender_handle;
        this->side = side;
        this->type = type;
        weapon = 0;
        this->damage = damage;
        this->direction = direction;
        this->hit = hit;
        this->get_laser_info = get_laser_info;
    }
};

// PLAYERforce::kind.
enum {
    FORCE_KIND_TURN = 1, // it turns a craft away from something
    FORCE_KIND_FALL = 2, // that of a craft that falls because it was shot down
    FORCE_KIND_HOVER = 4
};

// What a PLAYERforce does, see PLAYERforce::RS_update.
enum {
    FORCE_IS_ENDLESS = 1, // it does not stop by itself
    FORCE_PUSHES = 2, // changes his velocity by push
    FORCE_TURNS = 4,
    FORCE_KEEPS_SPEED = 8, // these three set PLAYER_FLAG_KEEPS_SPEED, PLAYER_FLAG_NO_TURN and PLAYER_FLAG_KEEPS_LEVEL while it acts
    FORCE_NO_TURN = 0x10,
    FORCE_KEEPS_LEVEL = 0x20,
    FORCE_IS_ON = 0x40, // it works now
    FORCE_SPEEDS_UP = 0x80, // he gets faster the way he moves already
    FORCE_TURNS_BACK = 0x100, // his velocity becomes the opposite of what it was
    FORCE_HOVERS = 0x200, // PLAYERforce::RS_hover
    FORCE_WOBBLES = 0x400, // PLAYERforce::RS_wobble
    FORCE_LOOKS_AHEAD = 0x800, // turns him so that he looks where he moves to
    FORCE_1000 = 0x1000, // does nothing
    FORCE_ONCE = 0x2000 // it acts for one frame only
};

// A force that acts on a player's craft.
struct PLAYERforce {
    int kind; // 0 at first, see PLAYER::RS_countForces
    int flags; // FORCE_...
    Vec3 push; // the direction, and how strong it is
    float push_strength;
    Vec3 axis; // that he turns around
    float turn_speed; // in degrees per second
    int is_axis_local; // the axis is seen from him, not from the world
    float duration; // in seconds
    float time; // since it was started; not counted for an endless one
    float active_time; // for how long it has done something without a break
    float speed_up; // the part of his velocity that comes to it in a second
    float strength; // 1 at first, the other numbers 0; nothing reads it
    float spring_length; // these are for the two springs: how long they are when they don't pull
    float spring_strength;
    float damping;
    float last_seconds; // how long the last frame was
    Vec3 last_place; // where he was in the last frame, see PLAYERforce::RS_wobble
    Vec3 last_aim; // and where the spring pulled him to
    Vec3 wobble_size;
    Vec3 wobble_speed; // in degrees per second
    float wobble_time;

    int RS_hasFlag(int flag) const { return flags & flag; }
    void RS_clearFlag(int flag) { flags &= ~flag; }

    // Sets how long it acts, from its start, and takes back FORCE_IS_ENDLESS and FORCE_ONCE.
    void RS_setDuration(float new_duration)
    {
        flags &= ~(FORCE_IS_ENDLESS | FORCE_ONCE);
        duration = new_duration;
        time = 0.0f;
    }

    // The force of a spring from one place to another: strength more and more with its length, damped by the difference between the velocities.
    // Nothing changes if they are at the same place.
    void RS_pull(Vec3 &velocity, const Vec3 &place, const Vec3 &target, const Vec3 &own_velocity, const Vec3 &target_velocity, float seconds) const
    {
        Vec3 way;
        way.RS_setDifference(target, place);
        float length = RS_vec3Normalize(&way);

        if (!(RS_abs(length) < 0.00001f)) {
            Vec3 part;

            part.RS_setScaled(way, spring_strength * (length - spring_length));
            velocity = part;
            part.RS_setDifference(target_velocity, own_velocity);
            part.RS_scale(RS_clamp(seconds * damping, 0.0f, 1.0f));
            velocity.RS_add(part);
            velocity.RS_scale(seconds);
        }
    }

    void RS_setFlags(int new_flags) { flags |= new_flags; }
    // Something pulls him down: it has a direction, and changes how fast he is.
    void RS_setPull(const Vec3 &direction, float new_speed_up)
    {
        flags |= FORCE_SPEEDS_UP;
        speed_up = new_speed_up;
        push = direction;
    }
    void RS_setPush(const Vec3 &direction, float new_push_strength)
    {
        push = direction;
        push_strength = new_push_strength;
        flags |= FORCE_PUSHES;
    }
    void RS_setPushStrength(float new_push_strength)
    {
        push_strength = new_push_strength;
        flags |= FORCE_PUSHES;
    }
    void RS_setTurn(const Vec3 &new_axis, float speed, int new_is_axis_local)
    {
        axis = new_axis;
        turn_speed = speed;
        is_axis_local = new_is_axis_local;
        flags |= FORCE_TURNS;
    }
    void RS_setSpring(float new_length, float new_strength, float new_damping)
    {
        spring_length = new_length;
        spring_strength = new_strength;
        damping = new_damping;
    }
    // A spring holds him at some height above the ground.
    void RS_setHover(float new_strength, float new_damping)
    {
        flags |= FORCE_HOVERS;
        kind = FORCE_KIND_HOVER;
        RS_setSpring(0.0f, new_strength, new_damping);
    }
    // It lets him go up and down and to the sides all the time, by the pull of a spring.
    void RS_setWobble(float size_x, float size_y, float speed_x, float speed_y, float new_strength, float new_damping)
    {
        RS_setSpring(0.0f, new_strength, new_damping);
        wobble_size.u.values[0] = size_x;
        wobble_size.u.values[1] = size_y;
        wobble_speed.u.values[0] = speed_x;
        wobble_speed.u.values[1] = speed_y;
        flags |= FORCE_IS_ENDLESS | FORCE_WOBBLES;
    }
    float RS_getTurnSpeed() const
    {
        if (!(flags & FORCE_TURNS))
            return 0.0f;
        return turn_speed;
    }
    int RS_isOver() const
    {
        if (RS_hasFlag(FORCE_IS_ENDLESS) || RS_hasFlag(FORCE_ONCE))
            return 0;
        return time >= duration;
    }

    PLAYERforce() { RS_reset(); }
    virtual ~PLAYERforce();
    void RS_reset() NAMED(PLAYERforce__RS_reset);
    // What it does to the player in this frame. velocity and rotation: what it adds goes there, they can be 0. Returns whether it does something.
    int RS_update(float seconds, PLAYER *player, float unk_f2, Vec3 *velocity, Quaternion *rotation) NAMED(PLAYERforce__RS_update);
    // The parts of it for FORCE_HOVERS and FORCE_WOBBLES.
    int RS_hover(PLAYERcraft *craft, float seconds, Vec3 *velocity) NAMED(PLAYERforce__RS_hover);
    int RS_wobble(PLAYERcraft *craft, float seconds, Vec3 *velocity) NAMED(PLAYERforce__RS_wobble);
};

// Whether a force works now.
inline int RS_isForceOn(const PLAYERforce &force) { return force.flags & FORCE_IS_ON; }

struct FootTimes; // leg_ik.h
struct PLAYERcraft;

struct PLAYERWeaponManager;

extern "C" {

void RS_ownerBroadcastWeaponEvent(PLAYERWeaponManager *player, WeaponEvent event, WPNPlayerBase *weapon); // tells all of the player's weapons
void RS_messageInit(Message *message); // the handles become -1, the rest 0
int RS_objectSendMessage(Message *message, R3Object *object); // returns whether the object still exists
int RS_objectSendMessageByHandle(Message *message, int handle); // the same with the object's handle; -1 if it is gone already

}

inline void RS_initMessage(Message &message) { RS_messageInit(&message); }

// PLAYER::shot_state.
enum {
    PLAYER_SHOT_OBJECT = 0, // a camera shows an object, such as an AT-AT that falls
    PLAYER_SHOT_CUTSCENE = 1, // a camera of the level with black bars is on
                              // (PLAYERcameraZone::RS_onActivated)
    PLAYER_SHOT_ANIMATION = 2, // a player on foot does something, until his animation is over
    PLAYER_SHOT_START = 3, // he has just started again
    PLAYER_SHOT_NONE = 4
};

// PlayerStates::state: what a player does.
enum PlayerState {
    PLAYER_PLAYS = 0,
    PLAYER_FALLS = 1, // he has no health left
    PLAYER_IS_DESTROYED = 2,
    PLAYER_IN_SHOT = 3, // a camera shot shows him
    PLAYER_STARTS = 4,
    PLAYER_TURNS_BACK = 5, // his craft has left the area of the level: the autopilot flies it
    PLAYER_CHANGES_CRAFT = 6,
    PLAYER_TAKES_OFF = 7,
    PLAYER_WAITS = 8
};

struct PlayerStates {
    int state; // PLAYER_...
    int unk_4;
    int last_state; // the one before

    PlayerStates(int unk_r4, int unk_r5) NAMED(PlayerStates__ctor);
    ~PlayerStates();
};

extern "C" int RS_playerStateGet(PlayerStates *unk_r3);

enum { PLAYER_WEAPON_SLOTS = 4 };

struct PLAYERWeaponManager {
    WPNPlayerBase *weapons[PLAYER_WEAPON_SLOTS]; // set by RS_ownerSetWeaponSlot; may be 0

    PLAYERWeaponManager() NAMED(PLAYERWeaponManager__ctor);
    void RS_removeAllWeapons() NAMED(PLAYERWeaponManager__RS_removeAllWeapons);
    void RS_removeWeapon(WPNPlayerBase *weapon) NAMED(PLAYERWeaponManager__RS_removeWeapon);
    void RS_updateWeapons(float seconds) NAMED(PLAYERWeaponManager__RS_updateWeapons); // updates them for one frame
    void RS_setMuzzleObject(int object_handle) NAMED(PLAYERWeaponManager__RS_setMuzzleObject);
    void RS_ignoreObject(int object_handle) NAMED(PLAYERWeaponManager__RS_ignoreObject);
    WPNPlayerBase *RS_getWeapon(int slot) NAMED(PLAYERWeaponManager__RS_getWeapon); // may be 0
};

// Makes it no rotation at all.
inline void RS_clearRotation(Quaternion &rotation)
{
    rotation.vector = zero_vector;
    rotation.w = 1.0f;
}

// What is below a player, or below one of his points. PLAYERactor::RS_updateGround looks for it.
struct PlayerGround {
    int is_found;
    Vec3 normal; // of the ground
    Vec3 last_normal; // in the frame before; the same with the others
    float height; // of the ground
    float last_height;
    float distance; // how far above it he is
    float last_distance;
    Vec3 smooth_normal; // these follow the others slowly
    Vec3 last_smooth_normal;
    float smooth_height;
    float last_smooth_height;
    float smooth_distance;
    float last_smooth_distance;
    DirectionTurner turner; // turns smooth_normal
    int object_handle; // the object that he stands on
    int last_object_handle;

    void RS_reset()
    {
        RS_memClear(this, sizeof(*this));
        is_found = 0;
        object_handle = -1;
        last_object_handle = -1;
    }

    // Keeps the values of the last frame, for PLAYERactor::RS_takePointGround and PLAYERactor::RS_findGround.
    void RS_keepLast()
    {
        last_height = height;
        last_normal = normal;
        last_smooth_normal = smooth_normal;
        last_smooth_height = smooth_height;
        last_distance = distance;
        last_smooth_distance = smooth_distance;
        last_object_handle = object_handle;
    }

    // The ground is found for the first time: nothing to smooth yet.
    void RS_start(const Vec3 &up, float min_speed)
    {
        last_height = height;
        last_normal = normal;
        last_smooth_normal = smooth_normal;
        last_smooth_height = smooth_height;
        RS_directionTurnerStart(&turner, min_speed, &up, &up);
        smooth_height = height;
        last_distance = distance;
        last_smooth_distance = distance;
        smooth_distance = distance;
        smooth_normal = normal;
        last_object_handle = -1;
    }

    void RS_smooth(const Transform *transform, const Vec3 &up, float seconds)
    {
        const Vec3 &direction = turner.direction;
        float angle = RS_abs(RS_toDegrees(RS_acos(smooth_normal.RS_dot(direction))));

        if (angle > 1.0f) {
            RS_directionTurnerSetTarget(&turner, &smooth_normal);
            RS_directionTurnerSetMinSpeed(&turner, angle * 4.0f);
        }
        RS_directionTurnerUpdate(&turner, seconds);
        smooth_normal = direction;
        RS_vec3Normalize(&smooth_normal);

        float part = seconds * 4.0f;

        smooth_height += (height - smooth_height) * part;
        smooth_distance = transform->position.RS_dot(up) - smooth_height;
    }
};

struct PlayerPoint {
    PlayerGround ground;
    TAGpoint point;
};

// How a player flies over to another craft.
struct PlayerCraftSwitch {
    int object_handle; // or -1
    Transform transform;
    float start_speed;
    Vec3 start_position;
    Quaternion start_rotation;
    float time;
    Quaternion rotation;
    float turn_speed;

    // For a player who flies to another craft: time is for how many seconds he does.
    WObject *RS_getObject() { return RS_handleResolve(object_handle); }
    void RS_setStartSpeed(float value) { start_speed = value; }
    void RS_setTime(float seconds) { time = seconds; }
    void RS_setTurnSpeed(float value) { turn_speed = value; }
    void RS_addTime(float seconds) { time += seconds; }
    int RS_isOver(float seconds) { return time > seconds; }
    float RS_getPart(float seconds) { return RS_clamp(time / seconds, 0.0f, 1.0f); }

    // Gives everything its first values.
    void RS_init()
    {
        RS_memClear(this, sizeof(*this));
        object_handle = -1;
        RS_transformReset(&transform);
        start_speed = 0.0f;
        start_position.RS_clear();
        RS_clearRotation(start_rotation);
        time = 0.0f;
        RS_clearRotation(rotation);
        turn_speed = 0.0f;
    }
    void RS_reset()
    {
        object_handle = -1;
        RS_transformReset(&transform);
        start_speed = 0.0f;
        start_position.RS_clear();
        start_rotation.vector.RS_clear();
        start_rotation.w = 1.0f;
        time = 0.0f;
        rotation.vector.RS_clear();
        rotation.w = 1.0f;
        turn_speed = 0.0f;
    }
    void RS_stop()
    {
        start_speed = 0.0f;
        time = 0.0f;
    }
};

struct PLAYERcockpit;

struct PLAYERrumble;

enum {
    // PLAYERcraft::RS_updateCraftSwitch sets the first three while he flies to another craft.
    PLAYER_FLAG_NO_TURN = 1, // the controls do not turn him
    PLAYER_FLAG_STAYS = 2, // RS_moveWithCollision does not move him; PLAYER::RS_updateDeath sets it when he is destroyed
    PLAYER_FLAG_KEEPS_SPEED = 4, // his speed does not go towards the one that he wants
    PLAYER_FLAG_NEW_MASK = 15, // RS_startFrame clears these
    PLAYER_FLAG_IS_HIDDEN = 0x10, // his object is not shown, see RS_isVisible
    PLAYER_HEALTH_STEP_COUNT = 7,
    PLAYER_SPARKS_COUNT = 3, // so many ion sparks can be on his object, see RS_startIonSparks
    PLAYER_SPARKS_ION = 2, // those that he gets when an ion weapon has switched his ship off
    ALL_SPARKS = 3, // for RS_startIonSparks and RS_removeIonSparks
    PLAYER_FORCE_COUNT = 5, // the kinds of forces that act on a player
    AREA_WORD_COUNT = 4 // of PLAYER::inside
};

// PLAYER::player_flags of a PLAYERcraft.
enum {
    PLAYER_FLAG_LEVELS_PITCH = 0x10000, // his craft comes back to flying level by itself: these two are set while it does
    PLAYER_FLAG_LEVELS_ROLL = 0x20000,
    PLAYER_FLAG_TURNS_BACK = 0x40000, // he has left the area of the level: the autopilot turns him around
    PLAYER_FLAG_LEVELS_FAST = 0x100000, // its nose comes up four times as fast, whatever he does
    PLAYER_FLAG_ALIGNS = 0x200000, // it turns by itself to aligned_rotation
    PLAYER_FLAG_KEEPS_LEVEL = 0x400000, // it does not come back to level now
    PLAYER_FLAG_CRAFT_NEW_MASK = 0x3c00000, // PLAYERcraft's RS_startFrame clears these
    PLAYER_FLAG_MUST_LEVEL = 0x800000, // it comes back to level whatever he does
    PLAYER_FLAG_FOLLOWS_GROUND = 0x1000000, // its velocity follows the slope of the ground. A bike and the land speeder clear it in the first half of a speed-up
    PLAYER_FLAG_NO_PITCH = 0x2000000 // its nose does not go up or down
};

// The flags of PLAYER::RS_resetValues: what he gets first values for.
enum {
    PLAYER_RESET_SPEED = 1,
    PLAYER_RESET_STATE = 2, // his weapons and controls among others
    PLAYER_RESET_ROTATION = 4, // how he is turned
    PLAYER_RESET_PLACE = 8,
    PLAYER_RESET_10 = 0x10, // nothing here
    PLAYER_RESET_20 = 0x20,
    PLAYER_RESET_40 = 0x40,
    PLAYER_RESET_RUMBLE = 0x80,
    PLAYER_RESET_100 = 0x100,
    // all but where he is
    PLAYER_RESET_FOR_START = PLAYER_RESET_SPEED | PLAYER_RESET_STATE | PLAYER_RESET_10 | PLAYER_RESET_20 | PLAYER_RESET_40 | PLAYER_RESET_RUMBLE
};

// Its second argument: why.
enum {
    PLAYER_RESET_KEEPS_REST = 0,
    PLAYER_RESET_FIRST = 1, // he was made now
    PLAYER_RESET_IS_MOVED = 2, // he is put to another place
    PLAYER_RESET_AGAIN = 3 // he comes into the level, or starts again
};

struct PLAYER : PLAYERWeaponManager {
    int is_on_foot;
    int type;
    unsigned char pad_18[0x1c - 0x18];
    AstHandler *animation;
    R3Object *object; // the object that the player controls
    PLAYER *carrier;
    PLAYER *passenger;
    TAGpoint passenger_point;
    L3Dobject *l3d_obj; // the level data that his object was made from, or 0
    L3Dobject *other_l3d_obj; // stands in for it if there is none
    unsigned long long inside[AREA_WORD_COUNT]; // for l3d_obj: which areas he is in, see RS_areasRunTriggers. These align the class to 8 bytes
    unsigned long long other_inside[AREA_WORD_COUNT]; // the same for other_l3d_obj
    int player;
    int player_flags; // PLAYER_FLAG_...
    PlayerStates player_state;
    Quaternion current_rotation; // how he is turned
    Quaternion next_rotation;
    Vec3 velocity;
    Vec3 own_velocity;
    Vec3 last_own_velocity;
    Transform last_transform; // where he was in the last frame
    Transform relative_transform;
    Transform up_transform; // which way is up for him; in most cases only its axes count
    L3Dobject *align_target; // the place where he starts, or 0
    float align_radius; // comes with it
    Vec3 rotation_angles;
    Vec3 turn; // how fast he turns, in degrees per second
    Vec3 wanted_turn;
    Vec3 move_direction;
    float wanted_speed;
    float speed_factor; // for the three speeds in his settings, see RS_getMinSpeed
    float agility;
    float roll_agility;
    PlayerGround ground;
    float health_steps[PLAYER_HEALTH_STEP_COUNT]; // so much health he has at least at each step, see RS_initHealthSteps
    PLAYERcameraManager *camera_manager;
    PLAYERrumble *rumble; // shakes the controller
    Input *input; // his controls
    PLAYERforce *forces; // that act on him, or 0
    PLAYERclsnHandler *clsn_handler; // finds out where he ends up when he hits something
    int force_count; // how many of the forces are on
    PlayerCraftSwitch craft_switch;
    PLAYERconfigEntry *config; // how he handles. The next two are the same if it is one of those, or 0
    PLAYERconfigEntryCraft *craft_config;
    PLAYERconfigEntryActor *actor_config;
    Vec3 camera_offset;
    Vec3 last_way; // how far he has moved in the last frame
    Vec3 field_5d8;
    float play_time;
    float invulnerable_time;
    float health; // that he has left
    float death_time_left;
    float death_time;
    int damage_state; // DAMAGE_...
    int is_view_on; // whether his targeting computer is on
    int was_inside_view; // whether he looked out of the cockpit already when it came on
    int targeting_button_toggles; // its button switches it on and off; else it is on while he holds the button
    int targeting_kind; // what it is on for: 1: he looks at what is ahead, 2: he aims his bombs, 0: it is off
    int is_ion_on; // whether the ion cannon charges
    Array<PlayerPoint> points;
    int spark_handles[PLAYER_SPARKS_COUNT]; // the OBJfxIonSparks on his object, or -1
    float ion_off_time_left;
    int shot_state; // which special camera shot is on: PLAYER_SHOT_...
    float camera_shot_time_left; // how many seconds it goes on
    int shot_camera_id; // the id of the camera of that shot, or -1
    Transform shot_end; // where he is after the shot, if has_shot_end is set
    int has_shot_end;
    float body_turn_wait;
    float look_pitch_offset; // in degrees; is added to how far up he looks around

    // What a player flies, drives or is.
    enum PLAYER_TYPE {
        PLAYER_TYPE_XWING = 0, // PLAYERcraftXWing
        PLAYER_TYPE_BWING = 1, // PLAYERcraftBWing
        PLAYER_TYPE_AWING = 2, // PLAYERcraftAWing
        PLAYER_TYPE_CLOUD_CAR = 3, // PLAYERcraftCloudCar
        PLAYER_TYPE_SNOW_SPEEDER = 4, // PLAYERcraftSnowSpeeder
        PLAYER_TYPE_YWING = 5, // PLAYERcraftYWing
        PLAYER_TYPE_FALCON = 6, // PLAYERcraftMilleniumFalcon
        PLAYER_TYPE_FALCON_SMALL = 7, // OBJmilleniumFalconSmallPlayer
        PLAYER_TYPE_FALCON_GUN = 8, // PLAYERcraftMilleniumFalconGun
        PLAYER_TYPE_FALCON_MINI_GUN = 9, // PLAYERcraftMilleniumFalconMiniGun
        PLAYER_TYPE_TIE_FIGHTER = 10, // PLAYERcraftTieFighter
        PLAYER_TYPE_TIE_INTERCEPTOR = 11, // PLAYERcraftTieInterceptor
        PLAYER_TYPE_TIE_BOMBER = 12, // PLAYERcraftTieBomber
        PLAYER_TYPE_TIE_HUNTER = 13, // PLAYERcraftTieHunter
        PLAYER_TYPE_TIE_VADER = 14, // PLAYERcraftTieVader
        PLAYER_TYPE_SKY_HOPPER = 15, // PLAYERcraftSkyHopper
        PLAYER_TYPE_IMPERIAL_SHUTTLE = 16, // PLAYERcraftImperialShuttle
        PLAYER_TYPE_IMPERIAL_SHUTTLE_GUN = 17, // PLAYERcraftImperialShuttleGun
        PLAYER_TYPE_SLAVE = 18, // PLAYERcraftSlave
        PLAYER_TYPE_SLAVE_EP2 = 19, // OBJslaveEp2Player
        PLAYER_TYPE_NSF = 20, // PLAYERcraftNSF
        PLAYER_TYPE_RUDI = 21, // PLAYERcraftRudi
        PLAYER_TYPE_SPEEDER_BIKE = 22, // PLAYERcraftSpeederBike
        PLAYER_TYPE_DANTOOINE_BIKE = 23, // PLAYERcraftSpeederBike with the Dantooine rider
        PLAYER_TYPE_SWOOP_BIKE = 24, // PLAYERcraftSwoopBike
        PLAYER_TYPE_ATAT_GUN = 25, // PLAYERcraftATATGun
        PLAYER_TYPE_ATST = 26, // PLAYERcraftATST
        PLAYER_TYPE_ATPT = 27, // PLAYERcraftATPT
        PLAYER_TYPE_JSF = 28, // PLAYERcraftJSF
        PLAYER_TYPE_IMPERIAL_TRIPOD_GUN = 29, // PLAYERcraftImperialTripodGun
        PLAYER_TYPE_LAND_SPEEDER = 30, // PLAYERcraftLandSpeeder
        PLAYER_TYPE_LUKE_SNOW_SPEEDER = 31, // its character is OBJlukeSnowSpeederCharacterIK
        PLAYER_TYPE_TAUNTAUN = 32, // PLAYERactorTaunTaun
        PLAYER_TYPE_LUKE_ENDOR = 33, // its character is OBJlukeEndorCharacterIK
        PLAYER_TYPE_LUKE_STORM_TROOPER = 34, // its character is OBJlukeStormTrooperCharacterIK
        PLAYER_TYPE_LUKE_STORM_TROOPER_NH = 35, // its character is OBJlukeStormTrooperNHCharacterIK
        PLAYER_TYPE_LUKE_ENDOR_JEDI = 36, // its character is OBJlukeEndorJediCharacterIK
        PLAYER_TYPE_LUKE_FARMBOY = 37, // its character is OBJlukeFarmboyCharacterIK
        PLAYER_TYPE_LUKE_FARMBOY_REG_BELT = 38, // its character is OBJlukeFarmboyRegBeltCharacterIK
        PLAYER_TYPE_LUKE_YAVIN = 39, // its character is OBJlukeYavinCharacterIK
        PLAYER_TYPE_LUKE_DANTOOINE = 40, // its character is OBJlukeDantooineCharacterIK
        PLAYER_TYPE_LUKE_DAGOBAH = 41, // its character is OBJlukeDagobahCharacterIK
        PLAYER_TYPE_LUKE_JEDI = 42, // its character is OBJlukeJediCharacterIK
        PLAYER_TYPE_LUKE_RALLTIIR = 43, // its character is OBJlukeRalltiirCharacterIK
        PLAYER_TYPE_LUKE_PILOT = 44, // its character is OBJlukePilotCharacterIK
        PLAYER_TYPE_HAN_ENDOR = 45, // its character is OBJhanEndorCharacterIK
        PLAYER_TYPE_HAN_EMPIRE = 46, // its character is OBJhanEmpireCharacterIK
        PLAYER_TYPE_WEDGE = 47, // its character is OBJwedgeCharacterIK
        PLAYER_TYPE_LEIA_BESPIN = 48, // its character is OBJleiaBespinCharacterIK
        PLAYER_TYPE_DARTH_VADER = 49, // PLAYERactorDarthVader
        PLAYER_TYPE_COUNT = 50
    };

    // His object gets this type if it doesn't have it, or loses it.
    void RS_giveType(int type)
    {
        if (!RS_objectHasType(RS_getObject(), type))
            RS_objectAddType(RS_getObject(), type);
    }
    void RS_takeType(int type)
    {
        if (RS_objectHasType(RS_getObject(), type))
            RS_objectRemoveType(RS_getObject(), type);
    }

    PLAYER(R3Object *object) NAMED(PLAYER__ctor);
    void RS_reset() NAMED(PLAYER__RS_reset);
    virtual ~PLAYER();
    virtual int RS_setUpPlayer(int player) NAMED(PLAYER__RS_setUpPlayer); // starts as this player: makes all of his parts
    virtual void RS_free() NAMED(PLAYER__RS_free); // deletes them
    virtual void RS_initPlace() NAMED(PLAYER__RS_initPlace); // sets him up without a place, and nobody sits on his object
    virtual void RS_detachCarrierAndPassenger() NAMED(PLAYER__RS_detachCarrierAndPassenger); // he and the one who sits on his object, or the other way round, let go of each other
    virtual void RS_loadModel() NAMED(PLAYER__RS_loadModel); // gives his object the model of his craft
    virtual void RS_freeModel();
    virtual void RS_initControls() NAMED(PLAYER__RS_initControls); // sets which buttons he uses
    virtual void RS_freeControls() NAMED(PLAYER__RS_freeControls);
    virtual void RS_initClsnHandler() NAMED(PLAYER__RS_initClsnHandler); // makes what finds out where he ends up when he hits something
    virtual PLAYERclsnHandler *RS_createClsnHandler() NAMED(PLAYER__RS_createClsnHandler); // makes the one that fits this kind of player
    virtual void RS_freeClsnHandler() NAMED(PLAYER__RS_freeClsnHandler);
    virtual void RS_giveObjectTypes() NAMED(PLAYER__RS_giveObjectTypes); // gives his object the types that fit its side
    virtual void RS_takeObjectTypes(int keeps_player_type) NAMED(PLAYER__RS_takeObjectTypes); // takes them away
    virtual void RS_createCameraManager(); // makes the manager of his cameras
    virtual void RS_freeCameraManager() NAMED(PLAYER__RS_freeCameraManager);
    virtual void RS_createRumble() NAMED(PLAYER__RS_createRumble);
    virtual void RS_freeRumble() NAMED(PLAYER__RS_freeRumble);
    virtual void RS_initHealthSteps() NAMED(PLAYER__RS_initHealthSteps);
    virtual void RS_createForces() NAMED(PLAYER__RS_createForces);
    virtual void RS_freeForces() NAMED(PLAYER__RS_freeForces);
    virtual void RS_createParts(); // makes his weapons
   
    virtual void RS_freeParts() NAMED(PLAYER__RS_freeParts);
    virtual void RS_initAnimation() NAMED(PLAYER__RS_initAnimation); // finds the animation of its object
    virtual void RS_freeAnimation() NAMED(PLAYER__RS_freeAnimation);
    virtual void RS_initPoints() NAMED(PLAYER__RS_initPoints); // these two forget all of points
    virtual void RS_freePoints() NAMED(PLAYER__RS_freePoints);
    virtual R3Object *RS_getObjectConst();
    virtual R3Object *RS_getObject();
    virtual PLAYER *RS_getCarrierConst();
    virtual PLAYER *RS_getCarrier(); // the player whose object he sits on, or 0
    virtual void RS_setCarrier(PLAYER *other); // sets it
    virtual PLAYER *RS_getPassengerConst();
    virtual PLAYER *RS_getPassenger(); // the one who sits on his, or 0
    virtual void RS_setPassenger(PLAYER *other); // sets it
    virtual TAGpoint *RS_getPassengerPointConst();
    virtual TAGpoint &RS_getPassengerPoint();
    virtual L3Dobject *RS_getL3dObjectConst();
    virtual L3Dobject *RS_getL3dObject();
    virtual void RS_setL3dObject(L3Dobject *l3d_obj) NAMED(PLAYER__RS_setL3dObject); // sets it
    virtual L3Dobject *RS_getOtherL3dObjectConst();
    virtual L3Dobject *RS_getOtherL3dObject(); // stands in for it if there is none
    virtual void RS_setOtherL3dObject(L3Dobject *l3d_obj) NAMED(PLAYER__RS_setOtherL3dObject); // sets it
    virtual Input *RS_getInputConst();
    virtual Input *RS_getInput();
    virtual PLAYERconfigEntry *RS_getConfigConst();
    virtual PLAYERconfigEntry *RS_getConfig();
    virtual PLAYERconfigEntryCraft *RS_getCraftConfigConst();
    virtual PLAYERconfigEntryCraft *RS_getCraftConfig();
    virtual PLAYERconfigEntryActor *RS_getActorConfigConst();
    virtual PLAYERconfigEntryActor *RS_getActorConfig();
    virtual void RS_setConfig(PLAYERconfigEntry *config) NAMED(PLAYER__RS_setConfig); // gives him his settings
    virtual PLAYERforce *RS_getForcesConst();
    virtual PLAYERforce *RS_getForces(); // the forces that move him, or 0
   
    virtual void RS_setForces(PLAYERforce *forces); // sets them
    virtual unsigned int RS_getForceCount(); // how many of the forces are on
    virtual PLAYERcameraManager *RS_getCameraManagerConst();
    virtual PLAYERcameraManager *RS_getCameraManager();
    virtual PLAYERclsnHandler *RS_getClsnHandlerConst();
    virtual PLAYERclsnHandler *RS_getClsnHandler();
    virtual void RS_setClsnHandler(PLAYERclsnHandler *handler); // sets it
    virtual AstHandler *RS_playerGetAnimationConst() NAMED(PLAYER__RS_getAnimationConst);
    virtual AstHandler *RS_playerGetAnimation() NAMED(PLAYER__RS_getAnimation);
    virtual ActorState RS_getActorState(); // what a player on foot does; 0 for the others
    virtual void RS_changeActorState(ActorState state, const Transform *transform, int play_flags); // the same, and may start the animation for it; transform: its speed counts
    virtual void RS_setActorState(ActorState state); // sets it
    virtual void RS_setPlayerNumber(int player) NAMED(PLAYER__RS_setPlayerNumber); // makes him the player with this number
    virtual void RS_startFrame() NAMED(PLAYER__RS_startFrame); // clears PLAYER_FLAG_NEW_MASK
    virtual Transform *RS_getTransform() NAMED(PLAYER__RS_getTransform);
    virtual Transform *RS_getLastTransform(); // where he was in the last frame
   
    virtual Transform *RS_getLastTransformConst();
    virtual Transform *RS_getRelativeTransform(); // how he is turned as seen from up_transform
    virtual Transform *RS_getRelativeTransformConst();
    virtual Transform *RS_getUpTransform();
    virtual Transform *RS_getUpTransformConst(); // which way is up for him
    virtual Transform *RS_getCurrentUpTransform();
    virtual Transform *RS_getCurrentUpTransformConst();
    virtual void RS_setUpTransform(const Transform *transform, int is_at_once) NAMED(PLAYER__RS_setUpTransform); // sets which way is up for him; is_at_once: also for the last frame
    virtual void RS_setUpDirection(const Vec3 *up) NAMED(PLAYER__RS_setUpDirection); // the same from a direction
    virtual void RS_resetUpTransform() NAMED(PLAYER__RS_resetUpTransform); // puts up_transform at the place where he starts
    virtual L3Dobject *RS_getAlignTarget();
    virtual L3Dobject *RS_getAlignTargetConst();
    virtual float RS_getAlignRadius();
    virtual void RS_setAlignTarget(L3Dobject *l3d_obj, float radius) NAMED(PLAYER__RS_setAlignTarget); // sets the place where he starts, 0: none
    virtual Quaternion *RS_getRotation(); // how he is turned
    virtual Quaternion *RS_getRotationConst();
    virtual Quaternion *RS_getNextRotation();
    virtual Quaternion *RS_getNextRotationConst();
    virtual Vec3 *RS_getAngles(); // how he is turned as three angles, in degrees
    virtual Vec3 *RS_getAnglesConst();
    virtual Vec3 *RS_getVelocity(); // his velocity
    virtual Vec3 *RS_getVelocityConst();
    virtual Vec3 *RS_getOwnVelocity();
    virtual Vec3 *RS_getOwnVelocityConst();
    virtual Vec3 *RS_getLastOwnVelocity(); // own_velocity of the last frame
    virtual Vec3 *RS_getLastOwnVelocityConst();
    virtual Vec3 *RS_getTurn();
    virtual Vec3 *RS_getTurnConst(); // how fast he turns, in degrees per second
    virtual Vec3 *RS_getWantedTurn();
    virtual const Vec3 *RS_getWantedTurnConst();
    virtual void RS_stopTurning() NAMED(PLAYER__RS_stopTurning);
    virtual Vec3 *RS_getMoveDirectionConst();
    virtual Vec3 *RS_getMoveDirection();
    virtual PlayerGround *RS_getGround();
    virtual PlayerGround *RS_getGroundConst();
    // These turn his object, move it to a place and set its velocity.
    virtual int RS_setRotation(const Quaternion &rotation) NAMED(PLAYER__RS_setRotation); // returns 0 if it was turned like that already
    virtual void RS_setRotationFromMatrix(Matrix34 matrix) NAMED(PLAYER__RS_setRotationFromMatrix); // the same
    virtual void RS_setRotationFromTransform(const Transform *transform) NAMED(PLAYER__RS_setRotationFromTransform); // the same; RS_hintGrappleOnModeChange gives it RS_getTransform after a turn
    virtual void RS_setPosition(const Vec3 &place) NAMED(PLAYER__RS_setPosition);
    virtual void RS_setPositionFromTransform(const Transform &transform) NAMED(PLAYER__RS_setPositionFromTransform); // the same
    virtual void RS_setPositionFromMatrix(Matrix34 matrix) NAMED(PLAYER__RS_setPositionFromMatrix); // the same
    virtual void RS_setVelocity(const Vec3 &vector) NAMED(PLAYER__RS_setVelocity);
    virtual void RS_setVelocityAndSpeed(const Vec3 &direction, float speed) NAMED(PLAYER__RS_setVelocityAndSpeed);
    virtual float RS_getCameraDistance() NAMED(PLAYER__RS_getCameraDistance);
    virtual void unk_398();
    virtual int RS_isInCockpitView() NAMED(PLAYER__RS_isInCockpitView);
    virtual float RS_getSpeedFactor();
    virtual void RS_setSpeedFactor(float unk_f1);
    virtual float RS_getWantedSpeed(); // the speed that he wants to have
    virtual void RS_setWantedSpeed(float unk_f1);
    virtual float RS_getAgility();
    virtual void RS_setAgility(float unk_f1);
    virtual float RS_getRollAgility();
    virtual void RS_setRollAgility(float new_agility);
    virtual float RS_getMinSpeed() NAMED(PLAYER__RS_getMinSpeed); // his lowest speed, and the next one the highest
    virtual float RS_getMaxSpeed() NAMED(PLAYER__RS_getMaxSpeed);
    virtual float RS_getIdleSpeed() NAMED(PLAYER__RS_getIdleSpeed); // the speed that he comes back to when nobody changes it
    virtual float RS_getSpeedPart() NAMED(PLAYER__RS_getSpeedPart); // where his speed is between the first two, from 0 to 1
    virtual float RS_getYawScale() NAMED(PLAYER__RS_getYawScale);
    virtual float RS_getPitchScale() NAMED(PLAYER__RS_getPitchScale);
    virtual int RS_isSpecialButtonPressed() NAMED(PLAYER__RS_isSpecialButtonPressed);
    virtual float RS_playerGetMaxHealth() NAMED(PLAYER__RS_getMaxHealth); // the most health that he can have
    virtual float RS_getHealth();
    virtual void RS_setHealth(float health) NAMED(PLAYER__RS_setHealth); // sets it
    virtual void RS_syncHealth() NAMED(PLAYER__RS_syncHealth);
    virtual float RS_getHealthPart() NAMED(PLAYER__RS_getHealthPart); // the share of his health that is left, 1: all of it
    // In pairs: the first one gives it, the second one sets it.
    virtual float RS_getPlayTime(); // for how many seconds he has been in this craft
    virtual void RS_setPlayTime(float seconds);
    virtual float RS_getInvulnerableTime(); // for so many seconds nothing can harm him
    virtual void RS_setInvulnerableTime(float seconds);
    virtual float RS_getDeathTimeLeft(); // how long until he is destroyed while he falls, and how long he waits after that
    virtual void RS_setDeathTimeLeft(float seconds);
    virtual float RS_getDeathTime(); // how long he has been falling or destroyed
    virtual void RS_setDeathTime(float seconds);
    virtual float RS_getDefaultDeathTime(); // what RS_getDeathTimeLeft is at first
    virtual int RS_getDefaultDeathKind(); // what RS_getDeathKind answers if nothing else decides it
    virtual int RS_getDamageState();
    virtual void RS_setDamageState(int new_state); // and sets it
    virtual int RS_ignoresOwnSideBlasts() NAMED(PLAYER__RS_ignoresOwnSideBlasts); // whether PLAYERS_NO_OWN_BLASTS is set
    virtual int RS_canUseCockpit(); // whether he may look through the cockpit
    // Parts of RS_resetValues, which passes its second argument on.
    virtual void RS_resetState(int kind) NAMED(PLAYER__RS_resetState); // he plays, with all of his health
    virtual void RS_resetSpeed(int kind) NAMED(PLAYER__RS_resetSpeed); // he flies ahead with the speed of his settings
    virtual void RS_resetGround(int kind) NAMED(PLAYER__RS_resetGround); // he stands on nothing
    virtual void RS_resetMovement(int kind) NAMED(PLAYER__RS_resetMovement); // he has not moved in the last frame
    virtual void RS_resetDeath(int kind) NAMED(PLAYER__RS_resetDeath); // he does not fall or wait
    virtual void RS_resetActorState(int kind);
    virtual void RS_resetTargetingComputer(int kind);
    virtual void RS_resetCraftSwitch(int kind) NAMED(PLAYER__RS_resetCraftSwitch);
    virtual void RS_resetValues(int flags, int reason) NAMED(PLAYER__RS_resetValues); // gives the parts of him that flags (PLAYER_RESET_...) says their first values
    virtual float RS_getGroundHeight(int unk_r4, GroundHit *hit) NAMED(PLAYER__RS_getGroundHeight); // the height of the ground below the middle of his object
    virtual float RS_getHeightAboveGround(GroundHit *hit) NAMED(PLAYER__RS_getHeightAboveGround); // how high he is above the ground; below 0: he is in it
    virtual void RS_pushOutOfGround(float seconds); // pushes him out of the ground
    virtual void RS_findGround(float seconds, const Transform *transform, PlayerGround *ground); // looks for the ground below this place
    virtual void RS_updateGround(float seconds) NAMED(PLAYER__RS_updateGround); // looks for the ground, for one frame
    virtual float RS_putOnGround(int only_if_below, float height) NAMED(PLAYER__RS_putOnGround);
    virtual int RS_hasHeightLimits(); // whether he may only fly between the floor and the ceiling of the level
    virtual float RS_getCeilingHeight() NAMED(PLAYER__RS_getCeilingHeight); // the height of the ceiling
    virtual float RS_getFloorHeight(); // and of the floor
    virtual float RS_getCeilingMargin(); // this far from them they begin to push him back
    virtual float RS_getFloorMargin();
    virtual void RS_updateUpTransform() NAMED(PLAYER__RS_updateUpTransform);
    virtual void RS_applyGameSettings();
    virtual float RS_getCollisionDamageScale(const GroundHit *hit);
    virtual int RS_ignoresHit(const Message *message) NAMED(PLAYER__RS_ignoresHit); // whether this hit does nothing to him
    virtual float RS_getCollisionDamage(const Vec3 &direction, const GroundHit *hit);
    virtual void unk_580(Message *message);
    virtual int RS_playerHandleMessage(Message *message, int flags, int kind) NAMED(PLAYER__RS_handleMessage); // a hit; message 0: only does what flags say. Returns his health
    virtual int RS_onCarrierHit(Message *message, int flags, int kind) NAMED(PLAYER__RS_onCarrierHit); // the one that he sits on was hit
    virtual int RS_keepsFallingAfterHit(Message *message) NAMED(PLAYER__RS_keepsFallingAfterHit); // whether he goes on falling after this hit
    virtual void RS_destroy(const GroundHit *hit, Message *message) NAMED(PLAYER__RS_destroy); // he is destroyed
    virtual void RS_createFallForce() NAMED(PLAYER__RS_createFallForce); // makes the force that lets his craft fall down, and turn while it does
    virtual int RS_canSpinWhenFalling(); // whether his craft turns when it falls
    virtual int RS_canBounceWhenFalling(); // whether it can bounce off something then
    virtual void RS_startDeathFall(const GroundHit *hit) NAMED(PLAYER__RS_startDeathFall); // his health has run out: he falls, and the second time he is destroyed
    // What happens when he has no health left. 2: he falls, and place is on the ground below him; else he is destroyed at once. kind: 0, or the answer.
    virtual int RS_getDeathKind(const Message *message, int kind, Vec3 *place) NAMED(PLAYER__RS_getDeathKind);
    virtual void RS_die(Message *message, int kind) NAMED(PLAYER__RS_die); // he has no health left; kind: as for RS_getDeathKind
    virtual void RS_onCarrierDeath(const GroundHit *hit, int kind, const Vec3 *place) NAMED(PLAYER__RS_onCarrierDeath); // the one that he sits on has none left
    virtual void RS_endDeath() NAMED(PLAYER__RS_endDeath); // that is over: he can start again
    virtual void RS_destroyAtOnce(int unk_r4, int unk_r5) NAMED(PLAYER__RS_destroyAtOnce); // he is destroyed without falling, and so is the one who sits on his object
    virtual int RS_addForce(const PLAYERforce *force) NAMED(PLAYER__RS_addForce); // switches a force on: copies it. Returns 0 if there is no room
    virtual void RS_removeForce(int index) NAMED(PLAYER__RS_removeForce); // switches one of his forces off
    virtual void RS_removeAllForces() NAMED(PLAYER__RS_removeAllForces); // all of them
    virtual int RS_countForces(int kind) NAMED(PLAYER__RS_countForces); // how many of a kind are on
    virtual void unk_610();
    virtual void RS_limitTurn(float seconds) NAMED(PLAYER__RS_limitTurn); // he stops turning if he turns very slowly
    virtual void RS_updateWantedSpeed(float seconds); // which speed he wants, for one frame
    // When he hits something if he goes on like that for so many seconds, from 0 for now to 1: see CLSNhandler::RS_getTimeToHit, which gets all of these.
    virtual float RS_getTimeToHit(const Vec3 *acceleration, float drag, float seconds, GroundHit *hit, float step) NAMED(PLAYER__RS_getTimeToHit);
   
    virtual void RS_updateRotation(float seconds);
    virtual void RS_move(float seconds, const Vec3 *way);
    virtual void RS_updateMovement(float seconds); // moves him, for one frame
   
    virtual void RS_moveByVelocity(int unk_r4, float frame_time) NAMED(PLAYER__RS_moveByVelocity);
    virtual void RS_getWantedDirection(Vec3 *direction) NAMED(PLAYER__RS_getWantedDirection); // where he wants to go
    virtual void RS_getGroundVelocity(Vec3 *velocity) NAMED(PLAYER__RS_getGroundVelocity); // gives that of the object that he stands on, or 0
    virtual int RS_moveWithCollision(float seconds) NAMED(PLAYER__RS_moveWithCollision); // moves him, as far as nothing is in his way; these two return whether there is something
    virtual int RS_turnWithCollision() NAMED(PLAYER__RS_turnWithCollision); // turns him
    // For a craft that has run into something: a force that turns it around this axis; and one that turns it to where it flies. Nothing here.
    virtual int RS_addTurnForce(PLAYERforce *force, const Vec3 *axis, float angle);
    virtual void RS_turnToFlight(float max_angle, const Quaternion *rotation);
    virtual int RS_handleCollision(const Vec3 &direction, const GroundHit *hit, int is_fatal); // he has run into something: tells it, and gets the damage
    virtual float RS_getRammingDamage(const Vec3 &direction, const GroundHit *hit);
    virtual void RS_updateCameraOffset() NAMED(PLAYER__RS_updateCameraOffset); // keeps where he is as seen from his camera
    virtual void RS_setWeaponsInside(int is_inside); // nothing here
    virtual void RS_setInsideView(int is_inside) NAMED(PLAYER__RS_setInsideView);
    virtual void RS_updateActorState(const Transform *transform); // changes what he does, or his animation, by his speed
    virtual int RS_findAimTarget(int unk_r4, const Vec3 *place, const Vec3 *direction, float min_range, float range, float angle, int is_flat) NAMED(PLAYER__RS_findAimTarget); // the enemy that he is helped to aim at, or -1
    // where his line for aiming starts and points
    virtual TAGpoint &RS_playerGetAimPoint() NAMED(PLAYER__RS_getAimPoint);
        virtual TAGpoint *RS_getAimPointConst();
        virtual void RS_setAimPoint(const TAGpoint *aim);
    virtual int RS_isAimPointUsed(); // whether that line is shown
    virtual void RS_setAimPointUsed(int is_on);
    virtual TAGpoint &RS_getLookPoint();
    virtual TAGpoint *RS_getLookPointConst();
    virtual void RS_setLookPoint(const TAGpoint *point);
    virtual int RS_isLookPointUsed(); // whether the point of RS_setLookPoint is used
    virtual void RS_setLookPointUsed(int is_used);
    virtual void RS_stopPlaying() NAMED(PLAYER__RS_stopPlaying); // he stops: a shot shows him, the game is paused, or a versus mode is over
    virtual void RS_resumePlaying(int resets_state) NAMED(PLAYER__RS_resumePlaying); // he goes on again
    // Starts a special camera shot, such as that of a falling AT-AT. kind: PLAYER_SHOT_...; target_handle: the object that it shows, for the first one;
    // from somewhere around it that is picked at random. seconds: how long it lasts. place: where he is put after it (not for PLAYER_SHOT_ANIMATION), or 0.
    virtual void RS_startCameraShot(int kind, int target_handle, float seconds, const Transform *place) NAMED(PLAYER__RS_startCameraShot);
    virtual void RS_endCameraShot() NAMED(PLAYER__RS_endCameraShot); // ends it
    virtual void RS_updateCameraShot(float seconds) NAMED(PLAYER__RS_updateCameraShot); // the shot, for one frame
    virtual int RS_isAlive() NAMED(PLAYER__RS_isAlive); // he neither falls nor is destroyed
    virtual int RS_isSwitchingCraft() NAMED(PLAYER__RS_isSwitchingCraft); // whether he gets another craft now
    virtual void RS_prepareCraftSwitch() NAMED(PLAYER__RS_prepareCraftSwitch); // leaves the game for that: without the HUD, and his weapons are off
    virtual void RS_startCraftSwitch(int handle, const Transform *transform) NAMED(PLAYER__RS_startCraftSwitch); // he changes to another craft here
   
    virtual void RS_setCraftSwitchPlace(const Transform *transform); // where that craft is now
    virtual void RS_updateCraftSwitch(float seconds); // he flies there, for one frame
    virtual void RS_waitForCraftSwitch() NAMED(PLAYER__RS_waitForCraftSwitch); // he stands still and waits
    virtual void RS_finishCraftSwitch() NAMED(PLAYER__RS_finishCraftSwitch); // that is over: the HUD and his weapons are back
    virtual void RS_startFromCraftSwitch(int handle, const Transform *transform) NAMED(PLAYER__RS_startFromCraftSwitch); // the same, and he stands still
    virtual void RS_attachToCarrier(PLAYER *other) NAMED(PLAYER__RS_attachToCarrier);
    virtual void RS_joinPlayer(int player); // only for guns: another player is in the craft that the gun is on
    virtual int RS_canUseTargetingComputer() NAMED(PLAYER__RS_canUseTargetingComputer); // whether he may switch his targeting computer on
    // They switch his targeting computer on and off. kind: 1: he looks at what is ahead, 2: he aims his bombs.
    virtual void RS_startTargetingComputer(int kind) NAMED(PLAYER__RS_startTargetingComputer);
    virtual void RS_endTargetingComputer(int is_now, int looks_outside) NAMED(PLAYER__RS_endTargetingComputer);
    virtual void RS_updateTargetingComputer() NAMED(PLAYER__RS_updateTargetingComputer); // does that when he presses the button for it, for one frame
    virtual void RS_startBombView() NAMED(PLAYER__RS_startBombView); // starts the view for aiming bombs
    virtual void RS_endBombView() NAMED(PLAYER__RS_endBombView); // ends it
    // these four are for the ion cannon: starts something, after RS_getIonChargeDelay seconds of charging
    virtual void RS_startIonCharge() NAMED(PLAYER__RS_startIonCharge);
    virtual void RS_endIonCharge() NAMED(PLAYER__RS_endIonCharge); // ends it
    virtual int RS_isIonOn(); // whether it goes on
    virtual float RS_getIonChargeDelay();
    virtual int RS_isVisible() NAMED(PLAYER__RS_isVisible);
    virtual void RS_startIonSparks(int index) NAMED(PLAYER__RS_startIonSparks); // puts ion sparks on his object: PLAYER_SPARKS_ION, 0 or 1 (script commands), or ALL_SPARKS
    virtual void unk_7e8();
    virtual void RS_removeIonSparks(int index) NAMED(PLAYER__RS_removeIonSparks); // takes them away
    virtual int RS_applyForces(float seconds, Vec3 *way, Quaternion *rotation) NAMED(PLAYER__RS_applyForces); // what his forces do to him; returns whether they do anything
   
    virtual void RS_updateSpecialControls(float seconds); // the controls, for one frame
    virtual void RS_updateSpeedFactors(float seconds);
    virtual void RS_updateControls(float seconds);
    virtual void RS_updateHealth(float seconds) NAMED(PLAYER__RS_updateHealth); // his health, for one frame
    virtual int RS_keepInBounds(float seconds);
    virtual void RS_updateDeath(float seconds) NAMED(PLAYER__RS_updateDeath);
    virtual void RS_updatePlayer(float frame_time);

    int RS_getType()
    {
        int value = type;
        return value;
    }
    // The two small ships that fly in their own levels count as the usual ones.
    int RS_getCraftType()
    {
        int value = type;
        switch (value) {
        case PLAYER_TYPE_FALCON_SMALL:
            value = PLAYER_TYPE_FALCON;
            break;
        case PLAYER_TYPE_SLAVE_EP2:
            value = PLAYER_TYPE_SLAVE;
            break;
        }
        return value;
    }
    float RS_getAxis(int axis) { return RS_getInput()->RS_getAxis(axis); }
    float RS_getAxisValue(int axis) { return RS_getInput()->RS_getAxisValue(axis); }

    // Also in RS_playerSetShotEnd.
    void RS_setShotEnd(const Transform *place)
    {
        if (place) {
            shot_end = *place;
            has_shot_end = 1;
        } else {
            has_shot_end = 0;
        }
    }
    const Transform *RS_getShotEnd() { return has_shot_end ? &shot_end : 0; }
    // The health that he has left, 0 if it is less.
    int RS_getHealthLeft() { return RS_getHealth() > 0.0f ? (int)RS_getHealth() : 0; }
    float RS_getHoverCeilingExtra() { return RS_getCraftConfigConst()->hover_ceiling_extra; }
    float RS_getBaseHoverCeiling() { return RS_getCraftConfigConst()->hover_ceiling; }
    // How high above the ground it can hover; part: how much of RS_setPassenger comes to that, 0 or 1.
    float RS_getHoverCeiling(float part) { return RS_getBaseHoverCeiling() + RS_getHoverCeilingExtra() * part; }
    float RS_getGroundDistance() { return RS_getGround()->distance; }
    float RS_getBoostSpeedScale() { return RS_getCraftConfig()->boost_speed_scale; }
    float RS_getBoostAgilityScale() { return RS_getCraftConfig()->boost_agility_scale; }
    float RS_getConfigAgility() { return RS_getConfig()->agility; }
    float RS_getMaxHealth() { return RS_getConfig()->health; }
    float RS_getHealTime() { return RS_getConfig()->heal_time; }
    float RS_getConfigMinSpeed() { return RS_getConfig()->min_speed; }
    float RS_getConfigMaxSpeed() { return RS_getConfig()->max_speed; }
    float RS_getConfigIdleSpeed() { return RS_getConfig()->idle_speed; }
    float RS_getConfigIdleAccel() { return RS_getConfig()->idle_accel; }
    float RS_getConfigBrakeRate() { return RS_getConfig()->brake_rate; }
    float RS_getConfigYawSpeed() { return RS_getConfig()->yaw_speed; }
    float RS_getConfigPitchSpeed() { return RS_getConfig()->pitch_speed; }
    float RS_getMinPitch() { return RS_getConfig()->min_pitch; }
    float RS_getMaxPitch() { return RS_getConfig()->max_pitch; }
    float RS_getConfigRollSpeed() { return RS_getConfig()->roll_speed; }
    float RS_getMinRoll() { return RS_getConfig()->min_roll; }
    float RS_getMaxRoll() { return RS_getConfig()->max_roll; }
    float RS_getTightTurnRollScale() { return RS_getConfig()->tight_turn_roll_scale; }
    float RS_getTightTurnYawScale() { return RS_getConfig()->tight_turn_yaw_scale; }
    float RS_getTightTurnPitchScale() { return RS_getConfig()->tight_turn_pitch_scale; }
    float RS_getConfigCamDist() { return RS_getConfig()->cam_dist; }
};

extern "C" const int no_rumble; // -1

// The ways to rumble of a player (RS_rumbleStart). A higher one is not stopped by a lower one.
enum {
    RUMBLE_SHOT = 2, // a shot has hit him
    RUMBLE_CRASH_SMALL = 5, // these three for flak by how much damage it does, and for something near him that shakes the picture by its size
    RUMBLE_CRASH_MEDIUM = 6, // also any other hit
    RUMBLE_CRASH_BIG = 7,
    RUMBLE_SPECIAL = 8, // his craft moves its wings or speeds up
    RUMBLE_DESTROYED = 10 // his craft is destroyed, or he falls or dies
};

// Shakes the controller of a player.
struct PLAYERrumble {
    PLAYER *owner;
    int player; // the number of the controller
    int effect; // the handle of the rumble that he started last (RS_rumbleManagerStart), or -1
    int effect_number; // which way to shake that was: RUMBLE_...

    PLAYERrumble(PLAYER *owner) NAMED(PLAYERrumble__ctor);
    virtual ~PLAYERrumble();
};

extern "C" void RS_rumbleStop(PLAYERrumble *rumble); // stops it

struct PLAYERgunHandler; // in gun_handler.h

#define TURNBACK_TIME 4.0f // how many seconds a craft takes to turn back.

// How the autopilot turns a craft around that has left the area of the level.
struct CraftTurnback {
    float time; // in seconds since it started
    Vec3 center; // of the area
    Transform start; // where it was then
    Vec3 last_place; // the last one inside of the area
    int has_last_place;
    int had_view_on; // is_view_on, before it

    void RS_reset()
    {
        RS_memClear(this, sizeof(*this));
        time = 0.0f;
        center.RS_clear();
        RS_transformReset(&start);
        last_place.RS_clear();
        has_last_place = 0;
        had_view_on = 0;
    }
};

// What PLAYERcraft::RS_updateTightTurn keeps of the two buttons for a tight turn. Button 16 lets a craft with open wings turn more tightly while the
// stick is at its end; with button 24 as well, PLAYERcraft::RS_updateControls adds 0.35 to the scales for that
// (PLAYERconfigEntry::tight_turn_roll_scale and the two after it).
struct CraftTightTurn {
    int unk_0;
    int unk_4;
    int unk_8;
    int is_on; // he holds both buttons
    int was_16_down; // whether he held button 16 in the last frame
    int was_24_down;
};

// A player who flies, drives or shoots from something.
struct PLAYERcraft : PLAYER {
    Quaternion aligned_rotation;
    float level_delay; // how long until it comes back to level: auto_align_delay of its settings
    Vec3 level_turn; // how fast it turns back to level, in degrees per second: x for its nose, z for leaning
    PLAYERcockpit *cockpit;
    WINGbase *wings; // of its ship; may be 0
    int has_droid; // R2 is there and works
    int can_repair; // he can still repair the ship
    int auto_level; // these two are GAME_SETTING_AUTO_LEVEL and GAME_SETTING_AUTO_ROLL
    int auto_roll;
    int can_auto_align;
    int are_wings_open; // whether its wings are open
    int yaws_around_own_axis;
    int auto_level_and_roll; // both of them
    int turns_around_own_axes;
    int is_nose_vertical;
    int field_6e0;
    float time_beyond_height_limits;
    CraftTurnback turnback;
    CraftTightTurn tight_turn;
    float slide_brake_time;
    float slide_straight_time;
    float speedup_progress;
    float speedup_time;
    float speedup_wait_scale; // for boostRechargeTime, see RS_getSpeedupWait
    Array<PLAYERgunHandler *> guns;
    int has_played_flyby_sound;
    int field_790;
    int is_accelerating;

    PLAYERcraft(R3Object *craft) NAMED(PLAYERcraft__ctor);
    void RS_resetCraft() NAMED(PLAYERcraft__RS_resetCraft); // gives all fields their first values
    virtual ~PLAYERcraft();
    virtual void RS_initClsnHandler() NAMED(PLAYERcraft__RS_initClsnHandler);
    virtual PLAYERclsnHandler *RS_createClsnHandler() NAMED(PLAYERcraft__RS_createClsnHandler);
    virtual void RS_initControls() NAMED(PLAYERcraft__RS_initControls); // sets up the controls
    virtual void RS_createForces() NAMED(PLAYERcraft__RS_createForces); // makes its forces
    virtual void RS_freeForces() NAMED(PLAYERcraft__RS_freeForces);
    virtual void RS_createParts() NAMED(PLAYERcraft__RS_createParts); // makes its parts
    virtual void RS_freeParts() NAMED(PLAYERcraft__RS_freeParts);
    virtual void RS_startFrame() NAMED(PLAYERcraft__RS_startFrame);
    virtual void RS_stopTurning() NAMED(PLAYERcraft__RS_stopTurning); // he stops turning
    virtual float RS_getYawScale() NAMED(PLAYERcraft__RS_getYawScale); // how fast the stick turns him
    virtual float RS_getPitchScale() NAMED(PLAYERcraft__RS_getPitchScale);
    virtual int RS_isSpecialButtonPressed() NAMED(PLAYERcraft__RS_isSpecialButtonPressed); // whether he presses button 17, which moves the wings or starts the speed-up, and it counts
    virtual void RS_pushOutOfGround(float seconds) NAMED(PLAYERcraft__RS_pushOutOfGround); // pushes him out of the ground
    virtual void RS_applyGameSettings() NAMED(PLAYERcraft__RS_applyGameSettings); // takes over the settings of the game
    virtual void RS_resetValues(int flags, int kind) NAMED(PLAYERcraft__RS_resetValues);
    virtual void RS_findGround(float seconds, const Transform *transform, PlayerGround *ground) NAMED(PLAYERcraft__RS_findGround);
    virtual void RS_limitTurn(float seconds) NAMED(PLAYERcraft__RS_limitTurn); // he stops turning if he turns very slowly or as far as his settings allow
    virtual void RS_updateWantedSpeed(float seconds) NAMED(PLAYERcraft__RS_updateWantedSpeed); // which speed he wants, for one frame
    virtual void RS_updateRotation(float seconds) NAMED(PLAYERcraft__RS_updateRotation); // turns him, for one frame
    virtual void RS_move(float seconds, const Vec3 *way) NAMED(PLAYERcraft__RS_move); // moves him
    virtual void RS_updateMovement(float seconds) NAMED(PLAYERcraft__RS_updateMovement);
    virtual int RS_getDeathKind(const Message *message, int kind, Vec3 *place) NAMED(PLAYERcraft__RS_getDeathKind);
    virtual int RS_addTurnForce(PLAYERforce *force, const Vec3 *axis, float angle) NAMED(PLAYERcraft__RS_addTurnForce);
    virtual void RS_turnToFlight(float max_angle, const Quaternion *rotation) NAMED(PLAYERcraft__RS_turnToFlight);
    virtual int RS_handleCollision(const Vec3 &direction, const GroundHit *hit, int is_fatal) NAMED(PLAYERcraft__RS_handleCollision);
    virtual void RS_updateControls(float seconds) NAMED(PLAYERcraft__RS_updateControls); // the controls, for one frame
    virtual void RS_updateHealth(float seconds) NAMED(PLAYERcraft__RS_updateHealth); // a droid repairs it, and shields load again
    virtual int RS_keepInBounds(float seconds) NAMED(PLAYERcraft__RS_keepInBounds); // the floor and the ceiling of the level push it back
    virtual void RS_updatePlayer(float seconds) NAMED(PLAYERcraft__RS_updatePlayer);
    virtual float RS_getCollisionDamageScale(const GroundHit *hit) NAMED(PLAYERcraft__RS_getCollisionDamageScale); // how much what he hits counts, by its size
    virtual float RS_getCollisionDamage(const Vec3 &direction, const GroundHit *hit) NAMED(PLAYERcraft__RS_getCollisionDamage); // the damage that he gets when he flies into something
    virtual float RS_getRammingDamage(const Vec3 &direction, const GroundHit *hit) NAMED(PLAYERcraft__RS_getRammingDamage); // the damage that he does to what he flies into
    virtual int RS_isSwitchingCraft() NAMED(PLAYERcraft__RS_isSwitchingCraft);
    virtual void RS_prepareCraftSwitch() NAMED(PLAYERcraft__RS_prepareCraftSwitch); // closes his wings as well
    virtual void RS_startCraftSwitch(int handle, const Transform *transform) NAMED(PLAYERcraft__RS_startCraftSwitch); // starts to fly to it
    virtual void RS_setCraftSwitchPlace(const Transform *transform) NAMED(PLAYERcraft__RS_setCraftSwitchPlace); // sets the place that he flies to then
    virtual void RS_updateCraftSwitch(float seconds) NAMED(PLAYERcraft__RS_updateCraftSwitch);
    virtual void RS_waitForCraftSwitch() NAMED(PLAYERcraft__RS_waitForCraftSwitch);
    virtual void RS_startFromCraftSwitch(int handle, const Transform *transform) NAMED(PLAYERcraft__RS_startFromCraftSwitch);
    virtual void RS_finishCraftSwitch() NAMED(PLAYERcraft__RS_finishCraftSwitch); // he is back in the game, with the HUD and his weapons
    virtual int RS_isVisible() NAMED(PLAYERcraft__RS_isVisible); // whether the view that is drawn now shows his craft
    virtual void RS_startTargetingComputer(int kind) NAMED(PLAYERcraft__RS_startTargetingComputer);
    virtual void RS_endTargetingComputer(int is_now, int looks_outside) NAMED(PLAYERcraft__RS_endTargetingComputer);
    virtual void RS_createCockpit() NAMED(PLAYERcraft__RS_createCockpit); // makes its cockpit: there is none here
    virtual void RS_freeCockpit() NAMED(PLAYERcraft__RS_freeCockpit);
    virtual void RS_findWings() NAMED(PLAYERcraft__RS_findWings); // finds its wings
    virtual void RS_forgetWings() NAMED(PLAYERcraft__RS_forgetWings);
    virtual void RS_createGuns() NAMED(PLAYERcraft__RS_createGuns); // makes its guns: there are none here
    virtual void RS_freeGuns() NAMED(PLAYERcraft__RS_freeGuns); // deletes them
    virtual int RS_hasDroid() NAMED(PLAYERcraft__RS_hasDroid);
    virtual void RS_setHasDroid(int new_has_droid) NAMED(PLAYERcraft__RS_setHasDroid); // sets it
    virtual int RS_isDroidSafe() NAMED(PLAYERcraft__RS_isDroidSafe); // whether nothing can destroy the droid
    virtual int RS_rechargesShields() NAMED(PLAYERcraft__RS_rechargesShields); // whether its shields load again by themselves
    virtual int RS_canRepair() NAMED(PLAYERcraft__RS_canRepair);
    virtual void RS_setCanRepair(int new_can_repair) NAMED(PLAYERcraft__RS_setCanRepair); // sets it
    virtual int RS_doesNotWalk() NAMED(PLAYERcraft__RS_doesNotWalk); // whether it does not walk
    virtual float RS_getSpeedupTime() NAMED(PLAYERcraft__RS_getSpeedupTime); // seconds since it was started
    virtual void RS_setSpeedupTime(float time) NAMED(PLAYERcraft__RS_setSpeedupTime);
    virtual float RS_getSpeedupProgress() NAMED(PLAYERcraft__RS_getSpeedupProgress); // 0 to 1: the ship is faster, 1 to 1.5: it slows down again
    virtual void RS_setSpeedupProgress(float progress) NAMED(PLAYERcraft__RS_setSpeedupProgress);
    // 0 to 1, how long ago the last one was; 0 if it has none
    virtual float RS_getSpeedupCharge() NAMED(PLAYERcraft__RS_getSpeedupCharge);
    virtual float RS_getSpeedupWaitScale() NAMED(PLAYERcraft__RS_getSpeedupWaitScale);
    virtual void RS_setSpeedupWaitScale(float scale) NAMED(PLAYERcraft__RS_setSpeedupWaitScale); // sets it
    virtual float RS_getSpeedupWait() NAMED(PLAYERcraft__RS_getSpeedupWait); // seconds from one start to the next, at least
    virtual int RS_avoidsGround() NAMED(PLAYERcraft__RS_avoidsGround); // whether it turns its nose away from the ground by itself when it hovers too low
    virtual float RS_getFatalCollisionAngle(const GroundHit *hit) NAMED(PLAYERcraft__RS_getFatalCollisionAngle); // up to which angle it is destroyed when it flies into this; 0 is head-on
    virtual int RS_isTowCableOut() NAMED(PLAYERcraft__RS_isTowCableOut); // whether it is a snow speeder with its tow cable out
    virtual const Array<PLAYERgunHandler *> &RS_getGunsConst() const NAMED(PLAYERcraft__RS_getGunsConst); // gives guns
    virtual Array<PLAYERgunHandler *> &RS_getGuns() NAMED(PLAYERcraft__RS_getGuns);
    virtual unsigned int RS_getGunCount() NAMED(PLAYERcraft__RS_getGunCount); // how many there are
    virtual void RS_getGunTransform(int gun, Transform *result) const NAMED(PLAYERcraft__RS_getGunTransform); // where one of them is
    virtual const PLAYERgunHandler *RS_getGunConst(int gun) const NAMED(PLAYERcraft__RS_getGunConst); // one of them
    virtual PLAYERgunHandler *RS_getGun(int gun) NAMED(PLAYERcraft__RS_getGun);
    virtual int RS_isInSpace() NAMED(PLAYERcraft__RS_isInSpace); // whether PLAYERS_WITHOUT_GROUND is set without PLAYERS_FLAT_BORDER: the ground does not count then
    virtual int unk_930() NAMED(fn_7F43A810);
    virtual void RS_endSpeedup() NAMED(PLAYERcraft__RS_endSpeedup); // ends the speed-up; the next one can start at once
    virtual void RS_resetTurnback(int kind) NAMED(PLAYERcraft__RS_resetTurnback); // it no longer turns back
    virtual void RS_resetGuns(int kind) NAMED(PLAYERcraft__RS_resetGuns); // turns its guns back
    virtual int RS_seesWatchedObject() NAMED(PLAYERcraft__RS_seesWatchedObject); // whether he sees something that PLAYERmanager::watched_l3d_objects has
    virtual int RS_isNoseDown() NAMED(PLAYERcraft__RS_isNoseDown); // whether his nose points to where down is for him, or to the height of RS_getUpTransformConst()
    virtual float RS_getAngleToVertical() NAMED(PLAYERcraft__RS_getAngleToVertical); // the angle between its nose and straight up or down, in degrees: 90 is level
    virtual float RS_getHoverRoom() NAMED(PLAYERcraft__RS_getHoverRoom); // how much room it has left below the greatest height that it can hover at: 1 enough, 0 none
    virtual float RS_getHoverStrength(float height) NAMED(PLAYERcraft__RS_getHoverStrength); // how much this height above the ground counts for hovering: 1 on it, 0 from hoverUpperHeight on
    virtual void RS_getPitchAxis(Vec3 *result) NAMED(PLAYERcraft__RS_getPitchAxis); // the axis that it turns around when its nose goes up or down
    virtual void RS_getYawAxis(Vec3 *result) NAMED(PLAYERcraft__RS_getYawAxis); // the same for turning to the side
    virtual float RS_getSteepness() NAMED(PLAYERcraft__RS_getSteepness);
    virtual float RS_getHeightLimitPitchScale() NAMED(PLAYERcraft__RS_getHeightLimitPitchScale); // a factor for how fast its nose turns towards the ceiling or the floor of the level: 0 beyond them
    virtual int RS_levelsPitch() NAMED(PLAYERcraft__RS_levelsPitch); // whether its nose comes back to level
    virtual int RS_levelsRoll() NAMED(PLAYERcraft__RS_levelsRoll); // the same for leaning
    virtual float RS_getLevelPitchSpeed() NAMED(PLAYERcraft__RS_getLevelPitchSpeed); // how fast its nose turns then
    virtual float RS_getLevelRollSpeed() NAMED(PLAYERcraft__RS_getLevelRollSpeed); // the same for leaning
    virtual void RS_updateAutopilot(float seconds) NAMED(PLAYERcraft__RS_updateAutopilot); // the autopilot, for one frame
    // Turns it towards a place, or to the one that is there, by itself. checks_all_input: any control ends that, not only the stick; has_delay: only
    // some time after the last use of them.
    virtual void RS_autoAlign(float seconds, const Transform *target, int object_handle, int checks_all_input, int has_delay) NAMED(PLAYERcraft__RS_autoAlign);
    virtual void RS_alignToGround(float seconds, const Vec3 *normal, Quaternion *rotation) NAMED(PLAYERcraft__RS_alignToGround); // turns it so that it stands on the ground
    virtual void RS_turnNoseFromGround(float seconds, const Vec3 *normal, Quaternion *rotation) NAMED(PLAYERcraft__RS_turnNoseFromGround); // turns its nose away from the ground
    virtual void RS_turnNoseFromHeightLimits(float seconds, const Vec3 *up, Quaternion *rotation) NAMED(PLAYERcraft__RS_turnNoseFromHeightLimits); // and away from the floor or the ceiling of the level
    // What it does about things in its way, for one frame: result gets its new velocity. Returns whether it did something.
    virtual int RS_slideAlongObstacle(float seconds, const Vec3 *velocity, Vec3 *result) NAMED(PLAYERcraft__RS_slideAlongObstacle);
    virtual float RS_getTurnbackMinHeight(const Transform *transform) NAMED(PLAYERcraft__RS_getTurnbackMinHeight); // how far it stays above the ground if it turns back here, at least
    virtual void RS_getTurnbackStart(Transform *place) NAMED(PLAYERcraft__RS_getTurnbackStart); // where the way back starts
    virtual void RS_startTurnback() NAMED(PLAYERcraft__RS_startTurnback); // it starts to turn back
    virtual void RS_endTurnback() NAMED(PLAYERcraft__RS_endTurnback); // ends it
    virtual int RS_checkTurnback(float seconds) NAMED(PLAYERcraft__RS_checkTurnback); // watches the area of the level; returns whether it turns back
    virtual int RS_isTurnbackOver(int unk_r4) NAMED(PLAYERcraft__RS_isTurnbackOver); // whether it has turned back long enough
    virtual int RS_moveTurnback(float seconds) NAMED(PLAYERcraft__RS_moveTurnback); // moves it on its way back; returns 0 at the end of it
    virtual void RS_startSpeedup();
    // How it slides over the ground: result is between the velocity from and to, the one that it wants to have.
    virtual void RS_applySliding(float seconds, const Vec3 *from, const Vec3 *to, Vec3 *result) NAMED(PLAYERcraft__RS_applySliding);
    virtual float RS_getNewVelocity(float seconds, const Transform *transform, Vec3 *velocity) NAMED(PLAYERcraft__RS_getNewVelocity); // its new velocity; returns the speed
    virtual void RS_updateCraftSwitchWait(float seconds) NAMED(PLAYERcraft__RS_updateCraftSwitchWait);
    virtual void RS_updateTakeoff(float seconds) NAMED(PLAYERcraft__RS_updateTakeoff);
    virtual int RS_canTurnToFlight() NAMED(PLAYERcraft__RS_canTurnToFlight);
    virtual void RS_updateGuns(float seconds);
    virtual void RS_updateFlybySound() NAMED(PLAYERcraft__RS_updateFlybySound); // starts RS_playFlybySound once when he comes into the level
    virtual void RS_playFlybySound(); // the effect for that
    virtual void unk_a68();
    virtual void RS_playSpeedupEffect();

    int RS_areWingsOpen() NAMED(PLAYERcraft__RS_areWingsOpen);
    int RS_updateTightTurn() NAMED(PLAYERcraft__RS_updateTightTurn); // sets tight_turn for this frame; returns whether it is on
    float RS_getStickX() { return RS_getInput()->RS_getAxisValue(AXIS_STICK_X); }
    float RS_getStickY() { return RS_getInput()->RS_getAxisValue(AXIS_STICK_Y); }
    float RS_getTightTurn() { return RS_areWingsOpen() && tight_turn.is_on ? 1.0f : 0.0f; } // 1: it turns more tightly
    Vec3 *RS_getLevelTurn() { return &level_turn; }
    float RS_getBoostRechargeTime() { return RS_getCraftConfigConst()->boost_recharge_time; }
    float RS_getHoverUpperHeight() { return RS_getCraftConfigConst()->hover_upper_height; }
    float RS_getR2DeadRatio() { return RS_getCraftConfig()->r2_dead_ratio; }
    float RS_getRepairRatio() { return RS_getCraftConfig()->repair_ratio; }
    float RS_getAutoPitchSpeed() { return RS_getCraftConfig()->auto_pitch_speed; }
    float RS_getBobXMagnitude() { return RS_getCraftConfig()->bob_x_magnitude; }
    float RS_getBobYMagnitude() { return RS_getCraftConfig()->bob_y_magnitude; }
    float RS_getBobXSpeed() { return RS_getCraftConfig()->bob_x_speed; }
    float RS_getBobYSpeed() { return RS_getCraftConfig()->bob_y_speed; }
    float RS_getBobKSpring() { return RS_getCraftConfig()->bob_k_spring; }
    float RS_getBobKDamping() { return RS_getCraftConfig()->bob_k_damping; }
    float RS_getHoverHeight() { return RS_getCraftConfig()->hover_height; }
    float RS_getHoverKSpring() { return RS_getCraftConfig()->hover_k_spring; }
    float RS_getHoverKDamping() { return RS_getCraftConfig()->hover_k_damping; }
    float RS_getSlidingDamp() { return RS_getCraftConfig()->sliding_damp; }
    float RS_getSlidingDampAccel() { return RS_getCraftConfig()->sliding_damp_accel; }
    float RS_getAutoRollSpeed() { return RS_getCraftConfig()->auto_roll_speed; }
};

struct PLAYERcraftATST : PLAYERcraft {
    int is_stopped; // switched by the two pairs of controls in PLAYERcraftATST::RS_updateIsStopped

    PLAYERcraftATST(R3Object *craft) : PLAYERcraft(craft) { type = PLAYER_TYPE_ATST; }
    virtual ~PLAYERcraftATST();
    virtual int RS_initCraft(int player); // sets the walker up
    virtual Vec3 &RS_getGunAngles(); // how its gun is turned, in degrees
    virtual Vec3 &RS_getAimPlace();
    virtual void RS_selectMuzzles(int is_inside, Transform *result); // its weapons shoot from the cockpit from now on, or from the walker; result: gets the first node of that
    virtual const FootTimes *RS_getFootTimes(); // for its legs, see LegIK::RS_update
    virtual void RS_initControls();
    int RS_updateIsStopped() NAMED(PLAYERcraftATST__RS_updateIsStopped);
    virtual void RS_updateWantedSpeed(float seconds) NAMED(PLAYERcraftATST__RS_updateWantedSpeed);
    virtual void RS_move(float seconds, const Vec3 *way);
    virtual float RS_getCollisionDamage(const Vec3 &direction, const GroundHit *hit);
    virtual void RS_createCockpit();
    virtual void RS_createCameraManager();
    virtual void RS_resetSpeed(int kind);
    virtual void RS_updateMovement(float seconds);
    virtual int RS_getDeathKind(const Message *message, int kind, Vec3 *place);
};

struct PLAYERcraftAWing : PLAYERcraft {
    PLAYERcraftAWing(R3Object *craft) : PLAYERcraft(craft) { type = PLAYER_TYPE_AWING; }
    virtual ~PLAYERcraftAWing();
    virtual void RS_updateSpeedFactors(float seconds) NAMED(PLAYERcraftAWing__RS_updateSpeedFactors);
    virtual void RS_createCockpit();
    virtual void RS_createCameraManager();
    virtual void RS_resetValues(int flags, int kind);
    virtual void RS_updateSpecialControls(float seconds);
};

struct PLAYERaiming {
    PLAYER *owner;
    WPNCtrlBase *first_weapon; // 0: he does not aim
    unsigned char player;
    unsigned char unk_9[0xc - 0x9];
    WPNCtrlBase *second_weapon;

    PLAYERaiming(PLAYER *owner) NAMED(PLAYERaiming__ctor);
    ~PLAYERaiming(); // calls RS_targetCompTurnOff with the player's number
    void RS_stop() NAMED(PLAYERaiming__RS_stop); // he stops aiming
    int RS_isAiming() NAMED(PLAYERaiming__RS_isAiming);
    void RS_setCrosshair(const Vec3 *place) NAMED(PLAYERaiming__RS_setCrosshair); // the crosshair is on this place; 0: no longer
    // He aims from a node of a model, or if model is 0 from himself.
    void RS_setOrigin(int unk_bc, int node) NAMED(PLAYERaiming__RS_setOrigin);
    void RS_start(int mode) NAMED(PLAYERaiming__RS_start);
    void RS_setDamagePerLock(int damage) NAMED(PLAYERaiming__RS_setDamagePerLock); // how much one rocket does
};

// The aiming of a few craft, among them the A-wing; the others have PLAYERaiming itself.
struct PLAYERtaggedAiming : PLAYERaiming {
    PLAYERtaggedAiming(PLAYER *owner) : PLAYERaiming(owner) {}
};

struct PLAYERcraftBWing : PLAYERcraft {
    PLAYERcraftBWing(R3Object *craft) : PLAYERcraft(craft) { type = PLAYER_TYPE_BWING; }
    virtual ~PLAYERcraftBWing();
    virtual void RS_updateWantedSpeed(float seconds);
    virtual void RS_createCockpit();
    virtual void RS_createCameraManager();
    virtual void RS_resetValues(int flags, int kind);
    virtual void RS_updateSpecialControls(float seconds);
    virtual void RS_updateSpeedFactors(float seconds);
};

struct OBJbWingPlayer : PLAYERcraftBWing, PLAYERaiming, OBJbWing {
    WPNPlayerLaser *laser;
    WPNPlayerIon *ion;
    WPNplayerRocket *rocket;

    OBJbWingPlayer(int object_type) NAMED(OBJbWingPlayer__ctor);
    virtual int RS_initCraft(int player) NAMED(OBJbWingPlayer__RS_init); // sets the ship up
    static OBJbWingPlayer *RS_create(int type) NAMED(OBJbWingPlayer__RS_create);
    virtual void RS_delete();
    virtual void RS_update();
    virtual void RS_applyVelocity();
    virtual int RS_handleMessage(Message *message);
    virtual void RS_draw(int mode);
    virtual void RS_startSpeedup();
    virtual void RS_startIonCharge();
    virtual void RS_endIonCharge();
    virtual float RS_getIonChargeDelay();
    float RS_getIonChargeTime() NAMED(OBJbWingPlayer__RS_getIonChargeTime);
    virtual void RS_playWeaponSound(int weapon, void *sound_object, int unk_r6);
};

struct PLAYERcraftXWing : PLAYERcraft {
    PLAYERcraftXWing(R3Object *craft) : PLAYERcraft(craft) { type = PLAYER_TYPE_XWING; }
    virtual ~PLAYERcraftXWing();
    virtual void RS_updateSpeedFactors(float seconds) NAMED(PLAYERcraftXWing__RS_updateSpeedFactors);
    virtual void RS_updateWantedSpeed(float seconds);
    virtual void RS_createCockpit();
    virtual void RS_createCameraManager();
    virtual void RS_updateSpecialControls(float seconds);
};

struct OBJxWingPlayer : PLAYERcraftXWing, PLAYERaiming, OBJxWing {
    WPNPlayerLaser *laser;
    WPNplayerRocket *rocket;

    OBJxWingPlayer(int object_type) : PLAYERcraftXWing(this), PLAYERaiming(this), OBJxWing(object_type)
    {
        laser = 0;
        rocket = 0;
    }
    virtual int RS_initCraft(int player) NAMED(OBJxWingPlayer__RS_init); // sets the ship up
    static OBJxWingPlayer *RS_create(int type) NAMED(OBJxWingPlayer__RS_create);
    virtual void RS_delete();
    virtual void RS_update();
    virtual void RS_applyVelocity();
    virtual int RS_handleMessage(Message *message);
    virtual void RS_draw(int mode);
    virtual void RS_startSpeedup();
};

// The other ships are built the same way, each with classes of its own.
struct OBJaWingPlayer : PLAYERcraftAWing, PLAYERtaggedAiming, OBJaWing {
    WPNPlayerLaser *laser;
    WPNplayerRocket *rocket;
    Curve unk_b20;

    OBJaWingPlayer(int object_type) : PLAYERcraftAWing(this), PLAYERtaggedAiming(this), OBJaWing(object_type) {}
    virtual int RS_initCraft(int player) NAMED(PLAYERcraftAWing__RS_init); // sets the ship up
    virtual void RS_createGuns();
    virtual void RS_updateGuns(float seconds);
    virtual void RS_updateSpeedFactors(float seconds);
    static OBJaWingPlayer *RS_create(int type) NAMED(OBJaWingPlayer__RS_create);
    virtual void RS_delete();
    virtual void RS_resetValues(int flags, int kind);
    virtual void RS_update();
    virtual void RS_applyVelocity();
    virtual int RS_handleMessage(Message *message);
    virtual void RS_draw(int mode);
    virtual void RS_startSpeedup();
};

struct PLAYERcraftNSF : PLAYERcraft {
    PLAYERcraftNSF(R3Object *craft) : PLAYERcraft(craft) { type = PLAYER_TYPE_NSF; }
    virtual ~PLAYERcraftNSF();
    virtual void RS_createCockpit();
    virtual void RS_createCameraManager();
    virtual void RS_resetValues(int flags, int kind);
    virtual void RS_updateSpecialControls(float seconds);
    virtual void RS_updateSpeedFactors(float seconds);
};

struct OBJnSFPlayer : PLAYERcraftNSF, PLAYERaiming, OBJnSF {
    WPNPlayerLaser *laser;
    WPNplayerRocket *rocket;

    OBJnSFPlayer(int object_type) : PLAYERcraftNSF(this), PLAYERaiming(this), OBJnSF(object_type)
    {
        laser = 0;
        rocket = 0;
    }
    virtual int RS_initCraft(int player) NAMED(OBJnSFPlayer__RS_init); // sets the ship up
    static OBJnSFPlayer *RS_create(int type) NAMED(OBJnSFPlayer__RS_create);
    virtual void RS_delete();
    virtual void RS_update();
    virtual void RS_applyVelocity();
    virtual int RS_handleMessage(Message *message);
    virtual void RS_draw(int mode);
};

struct PLAYERcraftMilleniumFalcon : PLAYERcraft {
    PLAYERcraftMilleniumFalcon(R3Object *craft) : PLAYERcraft(craft) { type = PLAYER_TYPE_FALCON; }
    virtual ~PLAYERcraftMilleniumFalcon();
    virtual void RS_updateSpeedFactors(float seconds);
    virtual void RS_createCockpit();
    virtual void RS_createCameraManager();
    virtual void RS_resetValues(int flags, int kind);
    virtual void RS_updateSpecialControls(float seconds);
};

struct OBJmilleniumFalconPlayer : PLAYERcraftMilleniumFalcon, PLAYERaiming, OBJmilleniumFalcon {
    WPNPlayerLaser *laser;
    WPNplayerRocket *rocket;
    PLAYERcontrollerInfo controller_info;
    Vec3 local_aim_direction; // a direction, forward at first
    int is_aiming_by_stick;
    int do_both_guns_follow;
    unsigned char unk_cdc[0xce0 - 0xcdc];

    OBJmilleniumFalconPlayer(int object_type)
        : PLAYERcraftMilleniumFalcon(this), PLAYERaiming(this), OBJmilleniumFalcon(object_type),
          controller_info(this)
    {
        laser = 0;
        rocket = 0;
    }
    virtual ~OBJmilleniumFalconPlayer();
    virtual int RS_initCraft(int player) NAMED(OBJmilleniumFalconPlayer__RS_init); // sets the ship up
    virtual void RS_initControls();
    virtual void RS_createGuns();
    virtual void RS_updateGuns(float seconds);
    virtual void RS_update();
    virtual void RS_updateSpecialControls(float seconds);
    static OBJmilleniumFalconPlayer *RS_create(int type) NAMED(OBJmilleniumFalconPlayer__RS_create);
    virtual void RS_delete();
    virtual void RS_initPlace();
    virtual void RS_resetValues(int flags, int kind);
    virtual void RS_applyVelocity();
    virtual int RS_handleMessage(Message *message);
    virtual void RS_draw(int mode);
    virtual void RS_startSpeedup();
};

struct OBJmilleniumFalconSmallPlayer : OBJmilleniumFalconPlayer {
    OBJmilleniumFalconSmallPlayer(int object_type) NAMED(OBJmilleniumFalconSmallPlayer__ctor);
    static OBJmilleniumFalconSmallPlayer *RS_create(int type) NAMED(OBJmilleniumFalconSmallPlayer__RS_create);
};

struct PLAYERcraftSlave : PLAYERcraft {
    PLAYERcraftSlave(R3Object *craft) : PLAYERcraft(craft) { type = PLAYER_TYPE_SLAVE; }
    virtual ~PLAYERcraftSlave();
    virtual int RS_initCraft(int player); // sets the ship up
    virtual void RS_moveFlaps(); // as the player steers, while the wings are open.
    virtual void RS_createCockpit();
    virtual void RS_createCameraManager();
    virtual void RS_resetValues(int flags, int kind);
    virtual void RS_updateWantedSpeed(float seconds);
    virtual void RS_updateSpeedFactors(float seconds);
    virtual void RS_updateSpecialControls(float seconds);
};

struct OBJslavePlayer : PLAYERcraftSlave, PLAYERaiming, OBJslave {
    WPNPlayerLaser *laser;
    WPNplayerRocket *rocket;

    OBJslavePlayer(int object_type) : PLAYERcraftSlave(this), PLAYERaiming(this), OBJslave(object_type)
    {
        laser = 0;
        rocket = 0;
    }
    virtual ~OBJslavePlayer();
    virtual void RS_moveFlaps();
    static OBJslavePlayer *RS_create(int type) NAMED(OBJslavePlayer__RS_create);
    virtual void RS_delete();
    virtual void RS_resetValues(int flags, int kind);
    virtual void RS_update();
    virtual void RS_applyVelocity();
    virtual int RS_handleMessage(Message *message);
    virtual void RS_draw(int mode);
    virtual void RS_startSpeedup();
    virtual int RS_initCraft(int player) NAMED(OBJslavePlayer__RS_init);
    virtual void RS_playWeaponSound(int weapon, void *sound_object, int unk_r6) NAMED(CraftSlave1__RS_playWeaponSound);
};

// The ship of Boba Fett's father.
struct OBJslaveEp2Player : OBJslavePlayer {
    OBJslaveEp2Player(int object_type) NAMED(OBJslaveEp2Player__ctor);
    static OBJslaveEp2Player *RS_create(int type) NAMED(OBJslaveEp2Player__RS_create);
};

struct PLAYERcraftYWing : PLAYERcraft {
    PLAYERcraftYWing(R3Object *craft) : PLAYERcraft(craft) { type = PLAYER_TYPE_YWING; }
    virtual ~PLAYERcraftYWing();
    virtual void RS_createCockpit();
    virtual void RS_createCameraManager();
    virtual void RS_resetValues(int flags, int kind);
    virtual void RS_updateSpecialControls(float seconds);
    virtual void RS_updateSpeedFactors(float seconds);
};

struct OBJyWingPlayer : PLAYERcraftYWing, PLAYERaiming, OBJyWing {
    WPNPlayerLaser *laser;
    WPNPlayerIon *ion;
    WPNplayerSecondary *bombs; // it has these or the rockets
    WPNplayerRocket *rocket;
    WPNCtrlRocketPorts *rocket_control;

    OBJyWingPlayer(int object_type) : PLAYERcraftYWing(this), PLAYERaiming(this), OBJyWing(object_type)
    {
        rocket_control = 0;
        bombs = 0;
    }
    virtual int RS_initCraft(int player) NAMED(OBJyWingPlayer__RS_init); // sets the ship up
    virtual void RS_delete();
    static OBJyWingPlayer *RS_create(int type) NAMED(OBJyWingPlayer__RS_create);
    virtual void RS_update();
    virtual void RS_applyVelocity();
    virtual int RS_handleMessage(Message *message);
    virtual void RS_draw(int mode);
    virtual WPNCtrlBase *RS_getWeapon(int index);
    virtual int RS_fireWeapon(int index);
    virtual void RS_startIonCharge();
    virtual void RS_endIonCharge();
    float RS_getIonChargeTime() NAMED(OBJyWingPlayer__RS_getIonChargeTime);
    virtual void RS_initWeapons(R3Object *owner) NAMED(OBJyWingPlayer__RS_initWeapons);
    virtual void RS_playWeaponSound(int weapon, void *sound_object, int unk_r6);
    virtual void RS_setSoundOn(int unk_r4);
};

struct PLAYERcraftImperialShuttle : PLAYERcraft {
    PLAYERcraftImperialShuttle(R3Object *craft) : PLAYERcraft(craft) { type = PLAYER_TYPE_IMPERIAL_SHUTTLE; }
    virtual ~PLAYERcraftImperialShuttle();
    virtual void RS_createCockpit();
    virtual void RS_createCameraManager();
    virtual void RS_resetValues(int flags, int kind);
    virtual void RS_updateWantedSpeed(float seconds);
    virtual void RS_updateSpecialControls(float seconds);
    virtual void RS_updateSpeedFactors(float seconds);
};

struct OBJimperialShuttlePlayer : PLAYERcraftImperialShuttle, PLAYERaiming, OBJimperialShuttle {
    WPNPlayerLaser *laser;
    WPNPlayerLaser *rear_laser;

    OBJimperialShuttlePlayer(int object_type)
        : PLAYERcraftImperialShuttle(this), PLAYERaiming(this), OBJimperialShuttle(object_type)
    {
    }
    virtual int RS_initCraft(int player) NAMED(OBJimperialShuttlePlayer__RS_init); // sets the ship up
    virtual void RS_createGuns();
    virtual void RS_updateGuns(float seconds);
    static OBJimperialShuttlePlayer *RS_create(int type) NAMED(OBJimperialShuttlePlayer__RS_create);
    virtual void RS_delete();
    virtual void RS_initPlace();
    virtual void RS_resetValues(int flags, int kind);
    virtual void RS_update();
    virtual void RS_applyVelocity();
    virtual int RS_handleMessage(Message *message);
    virtual void RS_draw(int mode);
};

struct PLAYERcraftTieVader : PLAYERcraft {
    PLAYERcraftTieVader(R3Object *craft) : PLAYERcraft(craft) { type = PLAYER_TYPE_TIE_VADER; }
    virtual ~PLAYERcraftTieVader();
    virtual void RS_createCockpit();
    virtual void RS_createCameraManager();
    virtual void RS_resetValues(int flags, int kind);
    virtual void RS_updateSpecialControls(float seconds);
    virtual void RS_updateSpeedFactors(float seconds);
};

struct OBJtieVaderPlayer : PLAYERcraftTieVader, PLAYERaiming, OBJtieVader {
    WPNPlayerLaser *laser;
    WPNplayerRocket *rocket;

    OBJtieVaderPlayer(int object_type) : PLAYERcraftTieVader(this), PLAYERaiming(this), OBJtieVader(object_type)
    {
        laser = 0;
        rocket = 0;
    }
    virtual int RS_initCraft(int player) NAMED(OBJtieVaderPlayer__RS_init); // sets the ship up
    static OBJtieVaderPlayer *RS_create(int type) NAMED(OBJtieVaderPlayer__RS_create);
    virtual void RS_delete();
    virtual void RS_update();
    virtual void RS_applyVelocity();
    virtual int RS_handleMessage(Message *message);
    virtual void RS_draw(int mode);
    virtual void RS_playWeaponSound(int weapon, void *sound_object, int unk_r6);
};

struct PLAYERcraftRudi : PLAYERcraft {
    Curve lean; // its value turns part 8 of the model that shows the inside of the car, and part 25 of the car itself.
    float swing; // from 0 to 1, up and down again and again; 0 while he gets another craft or turns back.
    Curve swing_speed;
    float swing_angle; // in radians

    PLAYERcraftRudi(R3Object *craft) : PLAYERcraft(craft) { type = PLAYER_TYPE_RUDI; }
    virtual ~PLAYERcraftRudi();
    virtual void RS_resetValues(int flags, int reason) NAMED(PLAYERcraftRudi__RS_resetValues);
    virtual void RS_prepareCraftSwitch() NAMED(PLAYERcraftRudi__RS_prepareCraftSwitch);
    virtual void RS_startFromCraftSwitch(int handle, const Transform *transform) NAMED(PLAYERcraftRudi__RS_startFromCraftSwitch);
    virtual void RS_updateSpeedFactors(float seconds) NAMED(PLAYERcraftRudi__RS_updateSpeedFactors);
    virtual void RS_updateWantedSpeed(float seconds);
    virtual void RS_createCockpit();
    virtual void RS_createCameraManager();
    virtual void RS_updateSpecialControls(float seconds);
};

struct OBJrudiPlayer : PLAYERcraftRudi, PLAYERaiming, OBJrudisCar {
    WPNPlayerLaser *laser;
    WPNplayerRocket *rocket;

    OBJrudiPlayer(int object_type) : PLAYERcraftRudi(this), PLAYERaiming(this), OBJrudisCar(object_type)
    {
        laser = 0;
        rocket = 0;
    }
    virtual int RS_initCraft(int player) NAMED(OBJrudiPlayer__RS_init); // sets the car up
    static OBJrudiPlayer *RS_create(int type) NAMED(OBJrudiPlayer__RS_create);
    virtual void RS_delete();
    virtual void RS_update();
    virtual void RS_applyVelocity();
    virtual int RS_handleMessage(Message *message);
    virtual void RS_draw(int mode);
    virtual void RS_startSpeedup();
};

struct PLAYERcraftCloudCar : PLAYERcraft {
    PLAYERcraftCloudCar(R3Object *craft) : PLAYERcraft(craft) { type = PLAYER_TYPE_CLOUD_CAR; }
    virtual ~PLAYERcraftCloudCar();
    virtual void RS_createCockpit();
    virtual void RS_createCameraManager();
    virtual void RS_resetValues(int flags, int kind);
    virtual void RS_updateSpecialControls(float seconds);
    virtual void RS_updateSpeedFactors(float seconds);
};

struct OBJcloudCarPlayer : PLAYERcraftCloudCar, PLAYERaiming, OBJcloudCar {
    WPNPlayerLaser *laser;

    OBJcloudCarPlayer(int object_type)
        : PLAYERcraftCloudCar(this), PLAYERaiming(this), OBJcloudCar(object_type)
    {
    }
    virtual int RS_initCraft(int player) NAMED(OBJcloudCarPlayer__RS_init); // sets the ship up
    static OBJcloudCarPlayer *RS_create(int type) NAMED(OBJcloudCarPlayer__RS_create);
    virtual void RS_delete();
    virtual void RS_update();
    virtual void RS_applyVelocity();
    virtual int RS_handleMessage(Message *message);
    virtual void RS_draw(int mode);
    virtual void RS_playWeaponSound(int weapon, void *sound_object, int unk_r6);
};

struct OBJbasicCable; // in cable.h

struct PLAYERcraftSnowSpeeder : PLAYERcraft {
    OBJtowCable *tow_cable; // for the legs of walkers
    OBJbasicCable *bomb_cable; // 0 unless something hangs on it
    int bomb_handle; // what hangs on that: the bomb of Ralltiir, or -1
    float hover_extra_part; // 0 at first; it hovers higher by this times hover_ceiling_extra

    PLAYERcraftSnowSpeeder(R3Object *craft) : PLAYERcraft(craft)
    {
        type = PLAYER_TYPE_SNOW_SPEEDER;
        tow_cable = 0;
    }
    virtual ~PLAYERcraftSnowSpeeder();
    virtual void RS_initControls() NAMED(PLAYERcraftSnowSpeeder__RS_initControls);
    virtual void RS_createParts() NAMED(PLAYERcraftSnowSpeeder__RS_createParts);
    virtual void RS_freeParts() NAMED(PLAYERcraftSnowSpeeder__RS_freeParts);
    virtual float RS_getMinSpeed() NAMED(PLAYERcraftSnowSpeeder__RS_getMinSpeed); // slower with the tow cable out
    virtual float RS_getMaxSpeed() NAMED(PLAYERcraftSnowSpeeder__RS_getMaxSpeed);
    virtual float RS_getYawScale() NAMED(PLAYERcraftSnowSpeeder__RS_getYawScale);
    virtual float RS_getPitchScale() NAMED(PLAYERcraftSnowSpeeder__RS_getPitchScale);
    virtual void RS_resetValues(int flags, int reason) NAMED(PLAYERcraftSnowSpeeder__RS_resetValues);
    virtual float RS_getCeilingHeight() NAMED(PLAYERcraftSnowSpeeder__RS_getCeilingHeight);
    virtual float RS_getCollisionDamageScale(const GroundHit *hit) NAMED(PLAYERcraftSnowSpeeder__RS_getCollisionDamageScale);
    virtual void RS_die(Message *message, int kind) NAMED(PLAYERcraftSnowSpeeder__RS_die);
    virtual void RS_startBombView() NAMED(PLAYERcraftSnowSpeeder__RS_startBombView);
    virtual void RS_endBombView() NAMED(PLAYERcraftSnowSpeeder__RS_endBombView);
    virtual void RS_updateSpecialControls(float seconds) NAMED(PLAYERcraftSnowSpeeder__RS_updateSpecialControls);
    virtual void RS_updateSpeedFactors(float seconds) NAMED(PLAYERcraftSnowSpeeder__RS_updateSpeedFactors); // how fast it goes and turns, for one frame
    virtual int RS_isTowCableOut() NAMED(PLAYERcraftSnowSpeeder__RS_isTowCableOut); // whether its tow cable is out
    virtual float RS_getHoverRoom() NAMED(PLAYERcraftSnowSpeeder__RS_getHoverRoom);
    virtual int RS_hasBomb() NAMED(PLAYERcraftSnowSpeeder__RS_hasBomb); // whether something hangs on its bomb cable
    virtual float RS_getMaxHoverHeight() NAMED(PLAYERcraftSnowSpeeder__RS_getMaxHoverHeight); // gives hover_ceiling

    void RS_takeBomb(int handle) NAMED(PLAYERcraftSnowSpeeder__RS_takeBomb); // hangs it on a cable; -1: a new one
    void RS_dropBomb() NAMED(PLAYERcraftSnowSpeeder__RS_dropBomb); // removes the bomb and its cable
    int RS_isBombTooFar();
    void RS_resetCables(int flags); // gives both cables their first values
    void RS_updateBombCable(float seconds) NAMED(PLAYERcraftSnowSpeeder__RS_updateBombCable); // the bomb on its cable pulls at it, for one frame
    virtual void RS_createCockpit();
    virtual void RS_createCameraManager();
};

struct OBJsnowSpeederPlayer : PLAYERcraftSnowSpeeder, PLAYERaiming, OBJsnowSpeeder {
    WPNPlayerLaser *laser;

    OBJsnowSpeederPlayer(int object_type)
        : PLAYERcraftSnowSpeeder(this), PLAYERaiming(this), OBJsnowSpeeder(object_type)
    {
    }
    virtual void RS_resetValues(int flags, int reason) NAMED(OBJsnowSpeederPlayer__RS_resetValues);
    virtual void RS_setWeaponsInside(int is_inside) NAMED(OBJsnowSpeederPlayer__RS_setWeaponsInside); // from which model his laser fires
    virtual void RS_updateSpeedFactors(float seconds) NAMED(OBJsnowSpeederPlayer__RS_updateSpeedFactors); // its flaps too, for one frame
    virtual int RS_initCraft(int player) NAMED(OBJsnowSpeederPlayer__RS_init); // sets the speeder up
    virtual int RS_canUseCockpit();
    static OBJsnowSpeederPlayer *RS_create(int type) NAMED(OBJsnowSpeederPlayer__RS_create);
    virtual void RS_delete();
    virtual void RS_update();
    virtual void RS_applyVelocity();
    virtual int RS_handleMessage(Message *message);
    virtual void RS_draw(int mode);
    virtual void RS_startSpeedup();
    virtual void RS_playWeaponSound(int weapon, void *sound_object, int unk_r6);
};

struct PLAYERcraftTieFighter : PLAYERcraft {
    PLAYERcraftTieFighter(R3Object *craft) : PLAYERcraft(craft) { type = PLAYER_TYPE_TIE_FIGHTER; }
    virtual ~PLAYERcraftTieFighter();
    virtual void RS_createCockpit();
    virtual void RS_createCameraManager();
    virtual void RS_initControls();
    virtual void RS_resetValues(int flags, int kind);
    virtual void RS_updateSpecialControls(float seconds);
    virtual void RS_updateSpeedFactors(float seconds);
};

struct OBJtieFighterPlayer : PLAYERcraftTieFighter, PLAYERaiming, OBJtieFighter {
    WPNPlayerLaser *laser;

    OBJtieFighterPlayer(int object_type)
        : PLAYERcraftTieFighter(this), PLAYERaiming(this), OBJtieFighter(object_type)
    {
    }
    virtual int RS_initCraft(int player) NAMED(OBJtieFighterPlayer__RS_init); // sets the ship up
    static OBJtieFighterPlayer *RS_create(int type) NAMED(OBJtieFighterPlayer__RS_create);
    virtual void RS_delete();
    virtual void RS_update();
    virtual void RS_applyVelocity();
    virtual int RS_handleMessage(Message *message);
    virtual void RS_draw(int mode);
    virtual void RS_playWeaponSound(int weapon, void *sound_object, int unk_r6);
    virtual void RS_setSoundOn(int unk_r4);
};

struct PLAYERcraftTieInterceptor : PLAYERcraft {
    PLAYERcraftTieInterceptor(R3Object *craft) : PLAYERcraft(craft) { type = PLAYER_TYPE_TIE_INTERCEPTOR; }
    virtual ~PLAYERcraftTieInterceptor();
    virtual void RS_createCockpit();
    virtual void RS_createCameraManager();
    virtual void RS_initControls();
    virtual void RS_resetValues(int flags, int kind);
    virtual void RS_updateSpeedFactors(float seconds);
    virtual void RS_updateSpecialControls(float seconds);
};

struct OBJtieInterceptorPlayer;

struct OBJtieInterceptorPlayer : PLAYERcraftTieInterceptor, private PLAYERaiming, OBJtieInterceptor {

    WPNPlayerLaser *laser;

    OBJtieInterceptorPlayer(int object_type) NAMED(OBJtieInterceptorPlayer__ctor);
    virtual int RS_initCraft(int player) NAMED(OBJtieInterceptorPlayer__RS_init); // sets the ship up
    static OBJtieInterceptorPlayer *RS_create(int type) NAMED(OBJtieInterceptorPlayer__RS_create);
    virtual void RS_startSpeedup();
    virtual void RS_delete();
    virtual void RS_update() NAMED(OBJtieInterceptorPlayer__RS_update); // updates him for one frame
    virtual void RS_applyVelocity();
    virtual int RS_handleMessage(Message *message);
    virtual void RS_draw(int mode);
    virtual void RS_playWeaponSound(int weapon, void *sound_object, int unk_r6);
    virtual void RS_setSoundOn(int unk_r4);
};

struct PLAYERcraftTieBomber : PLAYERcraft {
    PLAYERcraftTieBomber(R3Object *craft) : PLAYERcraft(craft) { type = PLAYER_TYPE_TIE_BOMBER; }
    virtual ~PLAYERcraftTieBomber();
    virtual void RS_createCockpit();
    virtual void RS_createCameraManager();
    virtual void RS_resetValues(int flags, int kind);
    virtual void RS_updateSpecialControls(float seconds);
    virtual void RS_updateSpeedFactors(float seconds);
};

struct OBJtieBomberPlayer : PLAYERcraftTieBomber, PLAYERtaggedAiming, OBJtieBomber {
    WPNPlayerLaser *laser; // never made: it only has bombs and rockets
    WPNPlayerBomb *bombs;
    WPNplayerSecondary *locking_rocket; // a WPNplayerLockingRocket

    OBJtieBomberPlayer(int object_type) NAMED(OBJtieBomberPlayer__ctor);
    virtual int RS_initCraft(int player) NAMED(OBJtieBomberPlayer__RS_init); // sets the ship up
    static OBJtieBomberPlayer *RS_create(int type) NAMED(OBJtieBomberPlayer__RS_create);
    virtual void RS_delete();
    virtual void RS_update();
    virtual void RS_applyVelocity();
    virtual int RS_handleMessage(Message *message);
    virtual void RS_draw(int mode);
    virtual void RS_setSoundOn(int unk_r4);
};

struct PLAYERcraftSkyHopper : PLAYERcraft {
    PLAYERcraftSkyHopper(R3Object *craft) : PLAYERcraft(craft) { type = PLAYER_TYPE_SKY_HOPPER; }
    virtual ~PLAYERcraftSkyHopper();
    virtual void RS_updateSpeedFactors(float seconds);
    virtual void RS_createCockpit();
    virtual void RS_createCameraManager();
    virtual void RS_resetValues(int flags, int kind);
    virtual void RS_updateSpecialControls(float seconds);
};

struct OBJskyHopperPlayer : PLAYERcraftSkyHopper, PLAYERtaggedAiming, OBJskyHopper {
    WPNPlayerLaser *laser;
    // Pairs that OBJskyHopperPlayer::RS_setBombsOn and the three functions after it make and delete; of the bombs and the two kinds of rockets
    // there is only one at a time.
    WPNCtrlLaser *ion_control;
    WPNPlayerIon *ion;
    WPNCtrlBomb *bomb_control;
    WPNplayerSecondary *bombs;
    WPNCtrlRocket *rocket_control;
    WPNCtrlRocket *locking_control;
    WPNplayerRocket *rocket;
    WPNplayerSecondary *locking_rocket; // a WPNplayerLockingRocket

    OBJskyHopperPlayer(int object_type)
        : PLAYERcraftSkyHopper(this), PLAYERtaggedAiming(this), OBJskyHopper(object_type)
    {
        ion_control = 0;
        ion = 0;
        bomb_control = 0;
        bombs = 0;
        rocket = 0;
        locking_rocket = 0;
        rocket_control = 0;
        locking_control = 0;
    }
    virtual int RS_initCraft(int player) NAMED(OBJskyHopperPlayer__RS_init); // sets the ship up
    virtual ~OBJskyHopperPlayer();
    void RS_setBombsOn(int is_on) NAMED(OBJskyHopperPlayer__RS_setBombsOn);
    void RS_setIonOn(int is_on) NAMED(OBJskyHopperPlayer__RS_setIonOn);
    void RS_setRocketsOn(int is_on) NAMED(OBJskyHopperPlayer__RS_setRocketsOn);
    void RS_setLockingRocketsOn(int is_on) NAMED(OBJskyHopperPlayer__RS_setLockingRocketsOn);
    static OBJskyHopperPlayer *RS_create(int type) NAMED(OBJskyHopperPlayer__RS_create);
    virtual void RS_delete();
    virtual void RS_update();
    virtual void RS_applyVelocity();
    virtual int RS_handleMessage(Message *message);
    virtual void RS_draw(int mode);
    virtual void RS_startSpeedup();
    virtual WPNCtrlBase *RS_getWeapon(int index);
    virtual unsigned int RS_getWeaponCount();
    virtual void RS_startIonCharge();
    virtual void RS_endIonCharge();
    virtual float RS_getIonChargeDelay();
    float RS_getIonChargeTime() NAMED(OBJskyHopperPlayer__RS_getIonChargeTime);
    virtual void RS_userEvent(unsigned int event, int unk_r5, float value);
    virtual void RS_playWeaponSound(int weapon, void *sound_object, int unk_r6);
};

struct PLAYERcraftTieHunter : PLAYERcraft {
    PLAYERcraftTieHunter(R3Object *craft) : PLAYERcraft(craft) { type = PLAYER_TYPE_TIE_HUNTER; }
    virtual ~PLAYERcraftTieHunter();
    virtual void RS_updateWantedSpeed(float seconds);
    virtual void RS_createCockpit();
    virtual void RS_createCameraManager();
    virtual void RS_resetValues(int flags, int kind);
    virtual void RS_updateSpecialControls(float seconds);
    virtual void RS_updateSpeedFactors(float seconds);
};

struct OBJtieHunterPlayer : PLAYERcraftTieHunter, PLAYERaiming, OBJtieHunter {
    WPNPlayerLaser *laser;
    WPNPlayerIon *ion;
    WPNplayerRocket *rocket;

    OBJtieHunterPlayer(int object_type) NAMED(OBJtieHunterPlayer__ctor);
    virtual int RS_initCraft(int player) NAMED(OBJtieHunterPlayer__RS_init); // sets the ship up
    static OBJtieHunterPlayer *RS_create(int type) NAMED(OBJtieHunterPlayer__RS_create);
    virtual void RS_startSpeedup();
    virtual void RS_startIonCharge();
    virtual void RS_endIonCharge();
    float RS_getIonChargeTime() NAMED(OBJtieHunterPlayer__RS_getIonChargeTime);
    virtual void RS_delete();
    virtual void RS_update();
    virtual void RS_applyVelocity();
    virtual int RS_handleMessage(Message *message);
    virtual void RS_draw(int mode);
    virtual void RS_playWeaponSound(int weapon, void *sound_object, int unk_r6);
};

struct PLAYERcraftJSF : PLAYERcraft {
    PLAYERcraftJSF(R3Object *craft) : PLAYERcraft(craft) { type = PLAYER_TYPE_JSF; }
    virtual ~PLAYERcraftJSF();
    virtual void RS_updateSpeedFactors(float seconds) NAMED(PLAYERcraftLandSpeeder__RS_updateSpeedFactors); // how fast it goes and turns, for one frame
    virtual void RS_createCockpit();
    virtual void RS_createCameraManager();
    virtual void RS_resetValues(int flags, int kind);
    virtual void RS_updateSpecialControls(float seconds);
};

struct OBJjSFPlayer : PLAYERcraftJSF, PLAYERaiming, OBJjSF {
    WPNPlayerLaser *laser;
    WPNplayerRocket *rocket;

    OBJjSFPlayer(int object_type) : PLAYERcraftJSF(this), PLAYERaiming(this), OBJjSF(object_type)
    {
        rocket = 0;
    }
    virtual int RS_initCraft(int player) NAMED(OBJjSFPlayer__RS_init); // sets the ship up
    static OBJjSFPlayer *RS_create(int type) NAMED(OBJjSFPlayer__RS_create);
    virtual void RS_delete();
    virtual void RS_resetValues(int flags, int kind);
    virtual void RS_update();
    virtual void RS_applyVelocity();
    virtual int RS_handleMessage(Message *message);
    virtual void RS_draw(int mode);
    virtual void RS_startSpeedup();
    virtual void RS_playWeaponSound(int weapon, void *sound_object, int unk_r6) NAMED(CraftJSF__RS_playWeaponSound);
};

struct PLAYERactor;

enum { TARGETING_OBJECT_COUNT = 64, TARGETING_LOCK_COUNT = 4 };

// What PLAYERactorTargeting does with its target.
enum {
    TARGETING_WAITS = 0, // for the button
    TARGETING_NOTHING = 1, // the button was pressed, but there was no object
    TARGETING_LOCKED = 2, // the target stays while button 30 is down
    TARGETING_ENDS = 3, // that button is up again: half a second later, or when it is pressed again, it goes on
    TARGETING_FIRES = 4 // the target stays while button 10 is down, and for another half a second
};

// Picks the object that a player on foot aims at.
struct PLAYERactorTargeting {
    PLAYERactor *player;
    unsigned char is_on; // these locks are used, see RS_start
    unsigned char has_aim; // aim and the cone are those of this frame
    Transform aim; // from where and to where he aims
    Vec3 cone_normals[4]; // the sides of the part of the world in front of him
    float cone_distances[4];
    int objects[TARGETING_OBJECT_COUNT]; // those in the cone
    int object_count;
    int best; // which of them is the target, -1: none
    int other_objects[TARGETING_OBJECT_COUNT]; // next to him, but not in the cone; used when best is -1
    int other_object_count;
    int best_other;
    int state; // TARGETING_...
    float state_time; // in seconds
    WeaponTarget target; // that he has chosen; object_handle -1: none
    int last_object; // the one that he aimed at in the last frame, or -1
    float hidden_time; // how long the target has been out of view, in seconds
    WeaponTarget shown; // what the targeting computer shows a lock on; object_handle -1: nothing
    float shown_time; // how long it has been that one, or how long another one has been waiting for its place
    int is_shown_chosen; // its lock is of the kind TARGET_LOCK_CHOSEN

    PLAYERactorTargeting(PLAYERactor *player) NAMED(PLAYERactorTargeting__ctor);
    ~PLAYERactorTargeting();
    void RS_start() NAMED(PLAYERactorTargeting__RS_start); // from now on the targeting computer shows its locks
    void RS_setTarget(int object_handle) NAMED(PLAYERactorTargeting__RS_setTarget); // the player has chosen it
    int RS_getLockedTarget(WeaponTarget *target) NAMED(PLAYERactorTargeting__RS_getLockedTarget); // these two copy a target and return 0 if there is none: the chosen one
    int RS_getTarget(WeaponTarget *target) NAMED(PLAYERactorTargeting__RS_getTarget); // the chosen one, or the one that he aims at now
    const Transform *RS_getAim() NAMED(PLAYERactorTargeting__RS_getAim); // works it out, once per frame
    void RS_updateObjectsInCone() NAMED(PLAYERactorTargeting__RS_updateObjectsInCone); // fills the two lists
    void RS_update(float seconds) NAMED(PLAYERactorTargeting__RS_update); // for one frame
    void RS_showTarget(float seconds) NAMED(PLAYERactorTargeting__RS_showTarget); // puts the lock that the player sees on what he aims at
    // What it does in each state. They return whether the new state is to be looked at in the same frame.
    int RS_updateWaits() NAMED(PLAYERactorTargeting__RS_updateWaits);
    int RS_updateNothing() NAMED(PLAYERactorTargeting__RS_updateNothing);
    int RS_updateLocked(float seconds) NAMED(PLAYERactorTargeting__RS_updateLocked);
    int RS_updateEnds() NAMED(PLAYERactorTargeting__RS_updateEnds);
    int RS_updateFires() NAMED(PLAYERactorTargeting__RS_updateFires);
};

// How a player on foot swings while he hangs on a rope.
struct RopeSwing {
    float time; // in seconds
    float speed; // angle is the sine of time times this, times size
    float size;
    float min_size; // each time that he passes the middle he gets another size, at random
    float max_size;
    float min_speed; // the same for speed, but only every third time
    float max_speed;
    float angle;
    unsigned int pass_count; // how often he has passed the middle

    // He hangs still at first.
    void RS_start(float new_min_size, float new_max_size, float new_min_speed, float new_max_speed)
    {
        min_size = new_min_size;
        max_size = new_max_size;
        min_speed = new_min_speed;
        max_speed = new_max_speed;
        angle = 0.0f;
        time = 0.0f;
        RS_changeSize();
        RS_changeSpeed();
        pass_count = 0;
    }
    void RS_pickSize()
    {
        if (min_size == max_size)
            size = min_size;
        else
            size = RS_randRange(min_size, max_size);
    }
    void RS_pickSpeed()
    {
        if (min_speed == max_speed)
            speed = min_speed;
        else
            speed = RS_randRange(min_speed, max_speed);
    }
    float RS_getAngle() { return angle; }
    // For one frame.
    void RS_update(float seconds)
    {
        int was_positive = angle >= 0.0f;

        time += seconds;
        angle = sinf(time * speed) * size;
        if (was_positive != (angle >= 0.0f)) {
            pass_count++;
            RS_pickSize();
            if (pass_count % 3 == 0)
                RS_pickSpeed();
        }
    }
    void RS_changeSize() NAMED(RopeSwing__RS_changeSize);
    void RS_changeSpeed() NAMED(RopeSwing__RS_changeSpeed);
};

// A player on foot or on an animal.
enum {
    ACTOR_LOCK_COUNT = 32,
    ACTOR_WEAPON_COUNT = 12, // the types of weapons, see OBJcharacterWeapon::WEAPON_TYPE
    ACTOR_NO_WEAPON = 12
};

// PLAYERactor::lock_state.
enum {
    ACTOR_LOCK_WAITS = 0, // for button 30
    ACTOR_LOCK_FAILED = 1, // nothing was found, it waits 0.1 seconds
    ACTOR_LOCK_ON = 2, // locks while the button is down
    ACTOR_LOCK_NONE = 3, // no lock is left, it waits until the button is up
    ACTOR_LOCK_ENDS = 4 // the button is up: the locks stay for another half a second
};

struct PLAYERactor : PLAYER {
    OBJcharacter *character;
    unsigned char pad_694[0x698 - 0x694];
    int amounts[ACTOR_WEAPON_COUNT]; // one for each type of weapon: the ammo that he has left; -1: none
    ActorState actor_state; // not "state": the weapons of some of these classes have one too
    int is_aiming; // he holds his weapon up, see PLAYERactor::RS_updateWeaponRaised
    ActorWay way;
    float aim_time; // how many seconds is_aiming has had this value
    float aim_time_left; // so many seconds more he holds it up: 1 each time that he fires
    float aim_yaw; // where he aims, in degrees
    float aim_pitch;
    float aim_range_part; // 0 to 1; 1 at first
    WeaponTarget aim_target; // what his shots go to; object_handle -1: nothing
    int keeps_aim_target; // 0: his weapon still turns towards it, and he cannot fire yet; 1: it points at it, or there is none
    int unk_6f4;
    PLAYERcontrollerInfo first_controller;
    PLAYERcontrollerInfo second_controller;
    DirectionTurner aim_turner; // turns where he aims
    DirectionTurner look_turner; // turns where he looks while he hangs on a rope
    mmlFilterVector filter;
    Vec3 local_aim_direction; // where he aims, in his own axes
    Vec3 wanted_body_direction; // where he looks while he walks
    Vec3 local_look_direction; // see RS_getLocalLookDirection and RS_getLookAngles
    Vec3 look_angles;
    Vec3 added_velocity;
    float jump_time; // 1 after a jump; while it falls to 0 he goes over to the speed of his animation
    float fall_time; // for how many seconds he has been falling
    List<OBJcharacterWeapon::WEAPON_TYPE> weapon_types; // of the weapons that he has
    int held_weapon_type; // of the weapon in his hand
    TAGpoint first_point;
    int uses_first_point;
    TAGpoint second_point;
    int uses_second_point;
    TAGpoint third_point; // where he hangs on the rope
    RopeSwing rope_swing;
    int is_animation_locked;
    float fall_speed; // how fast he moves up, below 0 down: see PLAYERactor::RS_updateGravity
    float climb_speed; // how fast he moved along the rope in the last frame; 0: he hangs still. It is for the sound
    PLAYERactorTargeting *targeting;
    unsigned int lock_count; // the objects that he has locked on; they are shown by the targeting computer too
    int main_lock; // which of them he looked at, -1: none
    int locked_objects[ACTOR_LOCK_COUNT]; // -1 after the last one
    signed char unk_14a4[ACTOR_LOCK_COUNT]; // -1 at first
    int lock_state; // ACTOR_LOCK_...
    float lock_time; // how many seconds it has been in this state
    int is_locking; // while the button for it is down
    int gets_health_back; // while he stands still
    int idle_state;

    PLAYERactor(OBJcharacter *object) NAMED(PLAYERactor__ctor);
    float RS_getWalkSpeed() { return RS_getActorConfig()->min_walking_speed; } // he does not walk below it
    // How far the button for rolling is pressed: all the way if he has to roll.
    float RS_getRollButton(int is_forced)
    {
        if (is_forced)
            return 1.0f;
        return RS_getInput()->RS_getButton(BUTTON_ROLL);
    }
    void RS_initFields() NAMED(PLAYERactor__RS_init); // gives its fields their first values
    void RS_updateLocks() NAMED(PLAYERactor__RS_updateLocks); // for one frame
    void RS_aimByAngles(float yaw, float pitch) NAMED(PLAYERactor__RS_aimByAngles); // turns his character's aim; in degrees
    void RS_aimAtPoint(const Vec3 &point) NAMED(PLAYERactor__RS_aimAtPoint); // his character aims at a place
    void RS_findLocks(float range_factor, const Vec3 *direction) NAMED(PLAYERactor__RS_findLocks); // locks on the enemy that he looks at and on those around it
    float RS_getSpeedStep3() { return RS_getActorConfig()->speed_step_3; }
    float RS_getSpeedStep4() { return RS_getActorConfig()->speed_step_4; }
    float RS_getStandSpeed() { return RS_getActorConfig()->stand_speed; } // below it he stands
    float RS_getBackSpeedStep2() { return RS_getActorConfig()->back_speed_step_2; }
    float RS_getBackSpeedStep3() { return RS_getActorConfig()->back_speed_step_3; }
    float RS_getBackSpeedStep4() { return RS_getActorConfig()->back_speed_step_4; }
    float RS_getSideWalkSpeed() { return RS_getActorConfig()->side_walk_speed; }
    float RS_getSideRunSpeed() { return RS_getActorConfig()->side_run_speed; }
    int RS_getLockedTarget(WeaponTarget *target) NAMED(PLAYERactor__RS_getLockedTarget); // copies the one of targeting; returns 0 if there is none
    // The object that he looks at. Returns 0 if there is none. Only target is used.
    int RS_findTarget(const Vec3 *position, const Vec3 *direction, WeaponTarget *target, float range, float unk_f2) NAMED(PLAYERactor__RS_findTarget);

    virtual ~PLAYERactor();
    virtual void RS_destroy(const GroundHit *hit, Message *message) NAMED(PLAYERactor__RS_destroy);
    virtual void RS_startDeathFall(const GroundHit *hit) NAMED(PLAYERactor__RS_startDeathFall);
    virtual void RS_initControls() NAMED(PLAYERactor__RS_initControls);
    virtual void RS_initClsnHandler() NAMED(PLAYERactor__RS_initClsnHandler);
    virtual void RS_createForces() NAMED(PLAYERactor__RS_createForces); // makes its forces
    virtual void RS_freeForces() NAMED(PLAYERactor__RS_freeForces);
    virtual void RS_createParts() NAMED(PLAYERactor__RS_createParts);
    virtual void RS_updateMovement(float seconds) NAMED(PLAYERactor__RS_updateMovement);
    virtual void RS_move(float seconds, const Vec3 *way) NAMED(PLAYERactor__RS_move); // way is not used
    virtual PLAYERclsnHandler *RS_createClsnHandler() NAMED(PLAYERactor__RS_createClsnHandler);
    virtual void RS_resetActorState(int kind) NAMED(PLAYERactor__RS_resetActorState); // gives many of its fields their first values
    virtual void RS_pushOutOfGround(float seconds) NAMED(PLAYERactor__RS_pushOutOfGround);
    virtual void RS_getWantedDirection(Vec3 *direction) NAMED(PLAYERactor__RS_getWantedDirection);
    virtual void RS_startFrame() NAMED(PLAYERactor__RS_startFrame); // only calls PLAYER's
    virtual int RS_keepInBounds(float seconds) NAMED(PLAYERactor__RS_keepInBounds); // puts him on the ground, for one frame; returns 0
    // He has run into something: damages it, and himself. Returns 0 if it is gone now, so that he can go on.
    virtual int RS_handleCollision(const Vec3 &direction, const GroundHit *hit, int is_fatal) NAMED(PLAYERactor__RS_handleCollision);
    virtual void RS_setInsideView(int is_inside) NAMED(PLAYERactor__RS_setInsideView);
    virtual void RS_updateGround(float seconds) NAMED(PLAYERactor__RS_updateGround);
    virtual void RS_updateControls(float seconds) NAMED(PLAYERactor__RS_updateControls);
    virtual void RS_updateHealth(float seconds) NAMED(PLAYERactor__RS_updateHealth);
    virtual void RS_resetValues(int flags, int reason) NAMED(PLAYERactor__RS_resetValues);
    virtual int RS_getDeathKind(const Message *message, int kind, Vec3 *place) NAMED(PLAYERactor__RS_getDeathKind);
    virtual void RS_findGround(float seconds, const Transform *transform, PlayerGround *ground) NAMED(PLAYERactor__RS_findGround);
    virtual void RS_updateDeath(float seconds) NAMED(PLAYERactor__RS_updateDeath);
    virtual void RS_updatePlayer(float frame_time) NAMED(PLAYERactor__RS_updatePlayer);
    virtual void RS_setAimPoint(const TAGpoint *aim) NAMED(PLAYERactor__RS_setAimPoint);
    virtual void RS_setLookPoint(const TAGpoint *point) NAMED(PLAYERactor__RS_setLookPoint);
    virtual void RS_giveStartWeapons() NAMED(PLAYERactor__RS_giveStartWeapons); // gives him the weapons that he starts with
    virtual void RS_removeAllWeaponTypes() NAMED(PLAYERactor__RS_removeAllWeaponTypes); // takes all his weapons away
    virtual void RS_setGrenadeCount(int amount);
    virtual OBJcharacter *RS_getCharacterConst();
    virtual OBJcharacter *RS_getCharacter();
    virtual AstHandler *RS_getAnimation();
    virtual AstHandler *RS_getAnimationConst();
    virtual PLAYERcontrollerInfo *RS_getFirstController();
    virtual PLAYERcontrollerInfo *RS_getFirstControllerConst(); // the same
    virtual int RS_hasSlowStick();
    virtual PLAYERcontrollerInfo *RS_getSecondController();
    virtual PLAYERcontrollerInfo *RS_getSecondControllerConst();
    virtual float RS_getAimTime() NAMED(PLAYERactor__RS_getAimTime);
    virtual void RS_setAimTime(float seconds) NAMED(PLAYERactor__RS_setAimTime); // sets it
    virtual float RS_getAimTimeLeft() NAMED(PLAYERactor__RS_getAimTimeLeft);
    virtual void RS_setAimTimeLeft(float seconds) NAMED(PLAYERactor__RS_setAimTimeLeft); // sets it
    virtual int RS_isAiming() NAMED(PLAYERactor__RS_isAiming);
    virtual void RS_setAiming(int new_is_aiming) NAMED(PLAYERactor__RS_setAiming); // sets it
    virtual float RS_getAimTurnSpeed(); // by so many degrees per second his aim turns, at least (RS_directionTurnerStart)
    virtual float RS_getAimYaw() NAMED(PLAYERactor__RS_getAimYaw);
    virtual void RS_setAimYaw(float yaw) NAMED(PLAYERactor__RS_setAimYaw); // sets it
    virtual float RS_getAimPitch();
    virtual void RS_setAimPitch(float pitch); // sets it
    virtual float RS_getAimRangePart();
    virtual void RS_setAimRangePart(float value); // sets it
    virtual Vec3 *RS_getSmoothAimDirection(); // the direction of aim_turner: where he aims, in his own axes, but it only turns there slowly
    virtual Vec3 *RS_getLocalAimDirection(); // where he aims, in his own axes
    virtual Vec3 *RS_getWantedBodyDirection();
    virtual Vec3 *RS_getLocalLookDirection(); // the direction that he aims in, in his own axes
    virtual Vec3 *RS_getLookAngles(); // two angles for the same, in degrees
    virtual void unk_928();
    virtual void unk_930(int unk_r4);
    virtual TAGpoint &RS_getRopePoint(); // where he hangs on the rope
   
    virtual TAGpoint *RS_getRopePointConst(); // the same
    virtual int RS_canFire() NAMED(PLAYERactor__RS_canFire); // whether he can fire now
    virtual int RS_canAim() NAMED(PLAYERactor__RS_canAim); // whether he can hold a weapon up now
    virtual void RS_setFireOff(int is_off) NAMED(PLAYERactor__RS_setFireOff); // he cannot fire
    virtual int RS_isAnimationLocked();
    virtual void RS_setAnimationLocked(int is_locked);
    virtual int RS_getHeldWeaponType();
    virtual void RS_setHeldWeapon(int weapon_type) NAMED(PLAYERactor__RS_setHeldWeapon); // gives him another weapon to hold
    virtual const List<OBJcharacterWeapon::WEAPON_TYPE> *RS_getWeaponTypesConst();
    virtual List<OBJcharacterWeapon::WEAPON_TYPE> *RS_getWeaponTypes();
    virtual int RS_hasWeapon(int weapon_type) NAMED(PLAYERactor__RS_hasWeapon);
    virtual int RS_playerGetAmmo(int weapon_type) NAMED(PLAYERactor__RS_getAmmo);
    virtual void RS_playerSetAmmo(int weapon_type, int amount) NAMED(PLAYERactor__RS_setAmmo); // and sets it
    virtual ActorWay RS_getWay();
    virtual void RS_setWay(ActorWay new_way); // sets it
    virtual float RS_getFallSpeed();
    virtual void RS_setFallSpeed(float speed); // sets it
    virtual int RS_movesByStickOnly() NAMED(PLAYERactor__RS_movesByStickOnly); // whether he goes where the stick points and never looks at a target meanwhile
    virtual int RS_isLocking();
    virtual void RS_setLocking(int is_on);
    virtual int RS_getIdleState();
    virtual void RS_setIdleState(int new_state);
    virtual int RS_isHealing();
    virtual void RS_setHealing(int value);
    virtual void RS_selectBestWeapon(int flags, int reason) NAMED(PLAYERactor__RS_selectBestWeapon); // takes the best weapon that he has
    virtual bool unk_a08() NAMED(fn_7F49B318); // always false
    virtual void RS_takePointGround(float seconds, const Transform *transform, const PlayerGround *point_ground, PlayerGround *ground) NAMED(PLAYERactor__RS_takePointGround); // the ground is that below one of his points
    virtual void RS_directionToLocal(Vec3 *direction, const Transform *transform) NAMED(PLAYERactor__RS_directionToLocal); // the other way round than RS_directionToWorld
    virtual void RS_directionToWorld(Vec3 *direction, const Transform *transform) NAMED(PLAYERactor__RS_directionToWorld); // from the axes of transform, or his own, to those of the world
    virtual void RS_playerAimByAngles(float yaw, float pitch);
    virtual void RS_playerAimAtPoint(const Vec3 &point);
    virtual void RS_aimInDirection(Vec3 *direction, int unk_r5) NAMED(PLAYERactor__RS_aimInDirection); // aims his character in a direction
    virtual void RS_aimInLocalDirection(const Vec3 &direction) NAMED(PLAYERactor__RS_aimInLocalDirection); // the same with a direction in his own axes
    virtual float RS_getDefaultWaySpeed() NAMED(PLAYERactor__RS_getDefaultWaySpeed); // how fast he walks in the way that he walks now
    virtual float unk_a50(); // 0
    virtual void RS_updateAim(float seconds, const Vec3 *look) NAMED(PLAYERactor__RS_updateAim); // turns his aim to his target or to where he looks, for one frame
    virtual void RS_updateWeaponRaised(float seconds) NAMED(PLAYERactor__RS_updateWeaponRaised); // whether he holds his weapon up, for one frame
    virtual void RS_lookByAngles(float yaw, float pitch) NAMED(PLAYERactor__RS_lookByAngles); // like RS_playerAimByAngles, but turns his head
    // The same for looking as RS_playerAimAtPoint, RS_aimInDirection and RS_aimInLocalDirection.
    virtual void RS_lookInLocalDirection(const Vec3 &direction) NAMED(PLAYERactor__RS_lookInLocalDirection);
    virtual void RS_lookInDirection(const Vec3 *direction, const Transform *transform) NAMED(PLAYERactor__RS_lookInDirection);
    virtual void RS_lookAtPoint(const Vec3 *point, int unk_r5) NAMED(PLAYERactor__RS_lookAtPoint);
    virtual void RS_updateLook(float seconds) NAMED(PLAYERactor__RS_updateLook); // turns his character's head to what he looks at, for one frame
    virtual void RS_updateWeaponButtons() NAMED(PLAYERactor__RS_updateWeaponButtons); // the buttons for his weapons, for one frame
    virtual void RS_strikeWithSaber(const Vec3 *place, int strike) NAMED(PLAYERactor__RS_strikeWithSaber); // strikes with his light saber
    virtual void RS_strikeOnGround(int unk_r4, int animation) NAMED(PLAYERactor__RS_strikeOnGround); // Luke strikes with the lightsaber, but not while he jumps
    virtual void RS_setWeaponButtons(int is_thrown, int takes_weapon) NAMED(PLAYERactor__RS_setWeaponButtons); // the buttons are for a weapon that is thrown now, or for one that shoots
    virtual int RS_getMuzzleNode(); // the node of his model that he shoots from; below 0: none
    virtual void RS_getMuzzle(Transform *place) NAMED(PLAYERactor__RS_getMuzzle); // gives where he shoots from
    virtual void RS_addWeaponType(OBJcharacterWeapon::WEAPON_TYPE weapon_type, int amount) NAMED(PLAYERactor__RS_addWeaponType); // gives him a weapon
    virtual void RS_removeWeaponType(OBJcharacterWeapon::WEAPON_TYPE weapon_type) NAMED(PLAYERactor__RS_removeWeaponType); // takes this weapon away from him
    virtual int RS_getBestGun() NAMED(PLAYERactor__RS_getBestGun); // the type of the best weapon that he has, ACTOR_NO_WEAPON: none
    virtual int RS_getLightSaberType() NAMED(PLAYERactor__RS_getLightSaberType); // the type of the first weapon that he has of the other kind, see RS_weaponTypeIsLightSaber
    virtual void RS_removeExtraGuns() NAMED(PLAYERactor__RS_removeExtraGuns); // takes all weapons with ammo away from him but the first
    virtual void RS_selectWeapon(int weapon_type) NAMED(PLAYERactor__RS_selectWeapon); // takes a weapon in his hand
    virtual void RS_selectNextGun() NAMED(PLAYERactor__RS_selectNextGun); // takes the next weapon
    virtual void RS_removeHeldWeapon(int weapon_type) NAMED(PLAYERactor__RS_removeHeldWeapon); // takes the weapon that he holds away, if it is of this type
    // The way that he goes, if walk is the direction of that and look the one that he looks in.
    virtual ActorWay RS_findWay(const Transform *transform, const Vec3 *walk, const Vec3 *look) NAMED(PLAYERactor__RS_findWay);
    virtual ActorWay RS_getWayOfSector(int sector) NAMED(PLAYERactor__RS_getWayOfSector); // the way for one of the eight directions around him, 0 to 7
    virtual void RS_getWayDirection(ActorWay way, Vec3 *direction) NAMED(PLAYERactor__RS_getWayDirection); // the other way round, in his own axes
    virtual int RS_hasSpeedStepChanged() NAMED(PLAYERactor__RS_hasSpeedStepChanged); // whether his speed step has changed in this frame
    // Where he wants to look: at his target, or where one of the sticks points. controls gets the one of that stick, or 0.
    virtual void RS_getLookDirection(Vec3 *look, PLAYERcontrollerInfo **controls) NAMED(PLAYERactor__RS_getLookDirection);
    virtual void RS_getBodyDirection(const Vec3 *walk, const Vec3 *look, Vec3 *result) NAMED(PLAYERactor__RS_getBodyDirection); // which way his body points then
    // Turns transform to that way, for one frame.
    virtual void RS_turnToWay(float seconds, const Vec3 *way, float speed, Transform *transform, PLAYERcontrollerInfo *controls) NAMED(PLAYERactor__RS_turnToWay);
    virtual float RS_getStepSpeed(int step) NAMED(PLAYERactor__RS_getStepSpeed);
    virtual void RS_endSpecialView() NAMED(PLAYERactor__RS_endSpecialView); // goes back to the usual view
    virtual void RS_takeRope(const TAGpoint &point) NAMED(PLAYERactor__RS_takeRope); // takes the rope, and hangs at this point
    // These change what he does.
    virtual void RS_letGoOfRope() NAMED(PLAYERactor__RS_letGoOfRope); // lets go of the rope
    virtual void RS_startFall() NAMED(PLAYERactor__RS_startFall); // starts to fall
    virtual void RS_throwGrenade() NAMED(PLAYERactor__RS_throwGrenade); // throws a grenade
    virtual void unk_b68();
    virtual void RS_startCrouch() NAMED(PLAYERactor__RS_startCrouch); // crouches
    virtual void RS_endCrouch() NAMED(PLAYERactor__RS_endCrouch); // stands up again
    virtual int RS_startRoll(int is_forced) NAMED(PLAYERactor__RS_startRoll); // rolls to the side; returns whether he does
    virtual void RS_endRoll() NAMED(PLAYERactor__RS_endRoll); // has rolled
    virtual void RS_playerUpdateLocks();
    // Whether he can do something now.
    virtual int RS_canJump() NAMED(PLAYERactor__RS_canJump); // jump
    virtual int RS_canJumpTwice() NAMED(PLAYERactor__RS_canJumpTwice); // jump again in the air
    virtual int RS_canCrouch() NAMED(PLAYERactor__RS_canCrouch); // crouch
    virtual int RS_canRoll() NAMED(PLAYERactor__RS_canRoll); // roll
    virtual int RS_canThrowGrenade() NAMED(PLAYERactor__RS_canThrowGrenade); // throw a grenade
    virtual int RS_canWalk() NAMED(PLAYERactor__RS_canWalk); // whether his character moves by the stick now
    virtual void RS_updateGravity(float seconds) NAMED(PLAYERactor__RS_updateGravity); // makes him fall faster, for one frame
    // Each of these moves him for one frame while he does one thing.
    virtual void RS_updateWalk(float seconds) NAMED(PLAYERactor__RS_updateWalk); // walks or stands
    virtual void RS_updateJump(float seconds) NAMED(PLAYERactor__RS_updateJump); // jumps
    virtual void RS_updateFall(float seconds) NAMED(PLAYERactor__RS_updateFall); // falls
    virtual void RS_updateClimb(float seconds) NAMED(PLAYERactor__RS_updateClimb); // climbs on a rope
    virtual void RS_updateGrenades(float seconds); // nothing here
    virtual void RS_updateCrouch(float seconds) NAMED(PLAYERactor__RS_updateCrouch); // crouches
    virtual void RS_updateRoll(float seconds) NAMED(PLAYERactor__RS_updateRoll); // rolls
    virtual void RS_updateLookAround(float seconds) NAMED(PLAYERactor__RS_updateLookAround); // looks around through his eyes
    virtual void RS_updateStrike(float seconds) NAMED(PLAYERactor__RS_updateStrike); // strikes with his light saber
    virtual void RS_updateStanding(float seconds) NAMED(PLAYERactor__RS_updateStanding);
    virtual ActorState RS_getActorState();
    virtual void RS_setActorState(ActorState state);
    virtual TAGpoint *RS_getAimPointConst();
    virtual int RS_isAimPointUsed();
    virtual void RS_setAimPointUsed(int is_on);
    virtual TAGpoint &RS_getLookPoint();
    virtual TAGpoint *RS_getLookPointConst();
    virtual int RS_isLookPointUsed();
    virtual void RS_setLookPointUsed(int is_used);
    virtual void RS_freeParts();
    virtual void RS_updateWantedSpeed(float seconds);
    virtual void RS_updateRotation(float seconds);
    virtual void RS_changeActorState(ActorState state, const Transform *transform, int play_flags);
    virtual TAGpoint &RS_playerGetAimPoint() NAMED(PLAYERactor__RS_getAimPoint);
    virtual float RS_getCollisionDamage(const Vec3 &direction, const GroundHit *hit);
};

struct PLAYERactorLuke : PLAYERactor {
    OBJcharacterType2 *own_character;
    unsigned char pad_14dc[0x14e0 - 0x14dc];

    PLAYERactorLuke(OBJcharacter *object) : PLAYERactor(object) { type = PLAYER_TYPE_LUKE_SNOW_SPEEDER; }

    virtual ~PLAYERactorLuke();
    virtual void RS_initControls() NAMED(PLAYERactorLuke__RS_initControls);
    virtual void RS_changeActorState(ActorState state, const Transform *transform, int play_flags) NAMED(PLAYERactorLuke__RS_changeActorState);
    virtual void RS_updateActorState(const Transform *transform) NAMED(PLAYERactorLuke__RS_updateActorState);
    virtual void RS_createCameraManager() NAMED(PLAYERactorLuke__RS_createCameraManager);
    virtual void RS_initAnimation() NAMED(PLAYERactorLuke__RS_initAnimation);
    virtual void RS_initPoints() NAMED(PLAYERactorLuke__RS_initPoints);
    virtual void RS_resetValues(int flags, int reason) NAMED(PLAYERactorLuke__RS_resetValues);
    virtual int RS_initPlayer(int player) NAMED(PLAYERactorLuke__RS_initPlayer); // he comes into the level as this player
    virtual void RS_delete() NAMED(PLAYERactorLuke__RS_delete); // the end of it: all that belongs to him goes
    virtual void RS_setActorState(ActorState state);
};

template <class ACTOR, class CHARACTER, PLAYER::PLAYER_TYPE TYPE>
struct OBJlukePlayerBase : ACTOR, CHARACTER {
    WPNPlayerGrenade *grenades;

    OBJlukePlayerBase(int object_type) : ACTOR(this), CHARACTER(object_type)
    {
        character = this;
        own_character = this;
        animation = this;
        type = TYPE;
        grenades = 0;
    }

    virtual void RS_setGrenadeCount(int amount);
    virtual int RS_initPlayer(int player);
    static OBJlukePlayerBase *RS_create(int object_type);
    virtual int RS_handleMessage(Message *message);
    virtual void RS_onWeaponChanged();
    virtual void RS_updateGrenades(float seconds);
    virtual void RS_delete();
    virtual int RS_getMuzzleNode();
    virtual void RS_update();
    virtual void RS_applyVelocity();
    virtual void RS_draw(int mode);
};

// The kinds of Luke. The Jedi among them, with a light saber, keep the grenades further on.
typedef OBJlukePlayerBase<PLAYERactorLuke, OBJlukeSnowSpeederCharacterIK<LukeCharacter>, PLAYER::PLAYER_TYPE_LUKE_SNOW_SPEEDER>
    LukeSnowSpeederPlayer;
typedef OBJlukePlayerBase<PLAYERactorLuke, OBJlukeEndorCharacterIK<LukeCharacter>, PLAYER::PLAYER_TYPE_LUKE_ENDOR>
    LukeEndorPlayer;
typedef OBJlukePlayerBase<PLAYERactorLuke, OBJlukeStormTrooperCharacterIK<LukeCharacter>, PLAYER::PLAYER_TYPE_LUKE_STORM_TROOPER>
    LukeStormTrooperPlayer;
typedef OBJlukePlayerBase<PLAYERactorLuke, OBJlukeStormTrooperNHCharacterIK<LukeCharacter>, PLAYER::PLAYER_TYPE_LUKE_STORM_TROOPER_NH>
    LukeStormTrooperNHPlayer;
typedef OBJlukePlayerBase<PLAYERactorLuke, OBJlukeEndorJediCharacterIK<LukeCharacter>, PLAYER::PLAYER_TYPE_LUKE_ENDOR_JEDI>
    LukeEndorJediPlayer;
typedef OBJlukePlayerBase<PLAYERactorLuke, OBJlukeFarmboyCharacterIK<LukeCharacter>, PLAYER::PLAYER_TYPE_LUKE_FARMBOY>
    LukeFarmboyPlayer;
typedef OBJlukePlayerBase<PLAYERactorLuke, OBJlukeFarmboyRegBeltCharacterIK<LukeCharacter>, PLAYER::PLAYER_TYPE_LUKE_FARMBOY_REG_BELT>
    LukeFarmboyRegBeltPlayer;
typedef OBJlukePlayerBase<PLAYERactorLuke, OBJlukeYavinCharacterIK<LukeCharacter>, PLAYER::PLAYER_TYPE_LUKE_YAVIN>
    LukeYavinPlayer;
typedef OBJlukePlayerBase<PLAYERactorLuke, OBJlukeDantooineCharacterIK<LukeCharacter>, PLAYER::PLAYER_TYPE_LUKE_DANTOOINE>
    LukeDantooinePlayer;
typedef OBJlukePlayerBase<PLAYERactorLuke, OBJlukeDagobahCharacterIK<LukeCharacter>, PLAYER::PLAYER_TYPE_LUKE_DAGOBAH>
    LukeDagobahPlayer;
typedef OBJlukePlayerBase<PLAYERactorLuke, OBJlukeJediCharacterIK<LukeCharacter>, PLAYER::PLAYER_TYPE_LUKE_JEDI>
    LukeJediPlayer;
typedef OBJlukePlayerBase<PLAYERactorLuke, OBJlukeRalltiirCharacterIK<LukeCharacter>, PLAYER::PLAYER_TYPE_LUKE_RALLTIIR>
    LukeRalltiirPlayer;
typedef OBJlukePlayerBase<PLAYERactorLuke, OBJlukePilotCharacterIK<LukeCharacter>, PLAYER::PLAYER_TYPE_LUKE_PILOT>
    LukePilotPlayer;

// Wedge and Leia as players are built on Luke's classes, and so is Han.
typedef OBJlukePlayerBase<PLAYERactorLuke, OBJwedgeCharacterIK<LukeCharacter>, PLAYER::PLAYER_TYPE_WEDGE>
    WedgePlayer;
typedef OBJlukePlayerBase<PLAYERactorLuke, OBJleiaBespinCharacterIK<LeiaCharacter>, PLAYER::PLAYER_TYPE_LEIA_BESPIN>
    LeiaBespinPlayer;

// Han as a player is built on Luke's classes.
typedef OBJlukePlayerBase<PLAYERactorLuke, OBJhanEndorCharacterIK<HanCharacter>, PLAYER::PLAYER_TYPE_HAN_ENDOR>
    HanEndorPlayer;
typedef OBJlukePlayerBase<PLAYERactorLuke, OBJhanEmpireCharacterIK<HanCharacter>, PLAYER::PLAYER_TYPE_HAN_EMPIRE>
    HanEmpirePlayer;

// All kinds of Luke, and the tauntaun that he rides on, count as one here.
inline int RS_getStateType(int player_type)
{
    switch (player_type) {
    case PLAYER::PLAYER_TYPE_LUKE_SNOW_SPEEDER:
    case PLAYER::PLAYER_TYPE_TAUNTAUN:
    case PLAYER::PLAYER_TYPE_LUKE_ENDOR:
    case PLAYER::PLAYER_TYPE_LUKE_STORM_TROOPER:
    case PLAYER::PLAYER_TYPE_LUKE_STORM_TROOPER_NH:
    case PLAYER::PLAYER_TYPE_LUKE_ENDOR_JEDI:
    case PLAYER::PLAYER_TYPE_LUKE_FARMBOY:
    case PLAYER::PLAYER_TYPE_LUKE_FARMBOY_REG_BELT:
    case PLAYER::PLAYER_TYPE_LUKE_YAVIN:
    case PLAYER::PLAYER_TYPE_LUKE_DANTOOINE:
    case PLAYER::PLAYER_TYPE_LUKE_DAGOBAH:
    case PLAYER::PLAYER_TYPE_LUKE_JEDI:
    case PLAYER::PLAYER_TYPE_LUKE_RALLTIIR:
        return PLAYER::PLAYER_TYPE_LUKE_SNOW_SPEEDER;
    default:
        return player_type;
    }
}

// What parts of a PlayerSavedState PLAYERinfo::RS_restoreState sets again.
enum {
    PLAYER_STATE_VELOCITY = 1,
    PLAYER_STATE_WEAPONS = 2, // and the health
    PLAYER_STATE_PLACE = 4, // where he is and how he is turned
    PLAYER_STATE_POSITION = 8 // only where he is
};

// What is kept of a player while he is in another craft, or from one part of a level to the next.
struct PlayerSavedState {
    int is_saved;
    Transform place;
    float health;
    int has_droid;
    int shots[PLAYER_WEAPON_SLOTS]; // that each of his secondary weapons has left; -1: he has none
    int can_repair;
    int has_weapon[ACTOR_WEAPON_COUNT]; // of a player on foot, for each type of weapon
    int amounts[ACTOR_WEAPON_COUNT]; // PLAYERactor::amounts

    // Nothing is saved. with_weapons 0: the weapons keep what they have.
    void RS_reset(int with_weapons = 1)
    {
        is_saved = 0;
        RS_transformReset(&place);
        health = 0.0f;
        has_droid = 0;
        can_repair = 0;
        if (with_weapons) {
            for (int i = 0; i < ACTOR_WEAPON_COUNT; i++) {
                amounts[i] = -1;
                has_weapon[i] = 0;
            }
            for (unsigned int slot = 0; slot < PLAYER_WEAPON_SLOTS; slot++)
                shots[slot] = -1;
        }
    }

    void RS_copy(const PlayerSavedState &other)
    {
        is_saved = other.is_saved;
        place = other.place;
        health = other.health;
        has_droid = other.has_droid;
        can_repair = other.can_repair;
        for (int slot = 0; slot < PLAYER_WEAPON_SLOTS; slot++)
            shots[slot] = other.shots[slot];
        for (int i = 0; i < ACTOR_WEAPON_COUNT; i++) {
            has_weapon[i] = other.has_weapon[i];
            amounts[i] = other.amounts[i];
        }
    }
};

// One for each player.
struct PLAYERinfo {
    PLAYER *player;
    PLAYERcraft *player_craft; // the same if it is one, or 0
    PLAYERactor *player_actor; // the same if it is one, or 0
    R3Object *object; // the object that the player controls, or 0
    int object_handle; // and its handle
    L3DplayerStart *start; // where he comes into the level, or 0
    int is_first_life; // 0 when he has been destroyed once
    int current_type; // of player, PLAYER_TYPE_COUNT at first
    int unk_20; // 3; nothing reads it
    L3Dobject *restart_l3d_obj; // where he starts again after he was shot down
    L3Dobject *restart_carrier; // what that place moves with, or 0
    Transform restart; // the place
    int is_restart_waiting; // he was to start again while the game was paused: it happens in the next update
    int restart_shows_start; // shows_start_again of the call of RS_restart that waits; it counts as was_destroyed then
    int next_type; // the type of what he changes to in the next update, a PLAYER_TYPE; PLAYER_TYPE_COUNT: none
    int last_type; // of what he was before he got another craft
    PlayerSavedState states[PLAYER::PLAYER_TYPE_COUNT]; // one for each PLAYER_TYPE; for Luke see RS_getStateType
    int has_no_collision; // these four are set by the level's scripts
    int no_auto_level; // 1: his craft does not come back to level by itself
    int has_no_inside_view; // 1: he can't change to the view from inside
    int is_out; // he has no lives left and does not start again
    int keeps_lives; // not 0: it costs him no life when he is destroyed. UNUSED: nothing sets it
    int is_start_shot_on; // whether the camera shot that shows him after he has started again is on
    // -1, or the id of the camera that he had when he began to change to another craft; nothing reads it
    int craft_switch_camera;

    PLAYERinfo()
    {
        keeps_lives = 0;
        RS_init();
    }
    virtual ~PLAYERinfo();
    void RS_setRestartPlace(const Transform &place) { restart = place; }
    void RS_setRestart(L3Dobject *l3d_obj) NAMED(RS_playerInfoSetRestart); // the place where he starts again
    void RS_init() NAMED(RS_playerInfoCtor); // gives the rest its first values
    void RS_setObject(R3Object *new_object) NAMED(RS_playerInfoSetObject); // he controls this object from now on; or 0
    void RS_setStart(L3DplayerStart *new_start) NAMED(RS_playerInfoSetStart); // where he starts, also after he was destroyed
    // What RS_init does. PLAYERmanager::RS_resetPlayers does it too.
    void RS_reset()
    {
        RS_setObject(0);
        RS_setStart(0);
        is_first_life = 1;
        current_type = PLAYER::PLAYER_TYPE_COUNT;
        unk_20 = 3;
        RS_setRestart(0);
        restart_carrier = 0;
        next_type = PLAYER::PLAYER_TYPE_COUNT;
        has_no_collision = 0;
        no_auto_level = 0;
        has_no_inside_view = 0;
        RS_transformReset(&restart);
        is_out = 0;
        last_type = PLAYER::PLAYER_TYPE_COUNT;
        RS_resetStates();
        is_start_shot_on = 0;
        craft_switch_camera = -1;
    }
    // Puts him at a place.
    void RS_move(const Transform *place, int keeps_parts, int on_ground)
    {
        if (!is_out) {
            RS_setPlace(place, 0, 0, on_ground);
            if (keeps_parts)
                player->RS_resetValues(PLAYER_RESET_SPEED, PLAYER_RESET_KEEPS_REST);
            else
                player->RS_resetValues(PLAYER_RESET_FOR_START, PLAYER_RESET_IS_MOVED);
            player->RS_updateGround(0.0f);
            player->RS_getCameraManager()->RS_restart(0);
        }
    }
    int RS_isDestroyed()
    {
        if (!player || RS_playerStateGet(&player->player_state) != PLAYER_IS_DESTROYED)
            return 0;
        return 1;
    }
    void RS_resetStates() NAMED(RS_playerInfoResetCraftSlots);
    // Keeps his state in one of these; returns 0 if he is destroyed and is_always is 0. with_weapons 0: all but his weapons.
    int RS_saveState(PlayerSavedState *state, int is_always, int with_weapons) NAMED(RS_playerInfoSaveState);
    void RS_restoreState(PlayerSavedState *state, int parts) NAMED(RS_playerInfoRestoreState); // PLAYER_STATE_...
    void RS_removeObject() NAMED(RS_playerInfoRemoveObject); // takes it out of the level
    // Puts him somewhere. place 0: where he starts again.
    void RS_setPlace(const Transform *place, int resets_player, int resets_cameras, int on_ground) NAMED(RS_playerInfoSetPlace);
    void RS_setUpStart() NAMED(RS_playerInfoSetUpLocks); // for his first start in a level
    void RS_start(const Transform *place) NAMED(RS_playerInfoStart); // he comes into the level; place 0: at his usual place
    void RS_restart(int was_destroyed, int shows_start_again, int shows_bike_start) NAMED(RS_playerInfoRestart); // he starts again
    void RS_updateDestroyed() NAMED(RS_playerInfoUpdateDestroyed); // once he is destroyed: uses up a life and lets him start again
    // Puts him to another place while he plays.
    void RS_moveTo(const Transform *place, int keeps_parts, int on_ground) NAMED(RS_playerInfoMoveTo);
};

struct ModelNameEntry;

// Loads the models of the craft and characters that the players are, see player_models.h. It has no data of its own.
struct PlayerTables {
    PlayerTables(int player_count) NAMED(PlayerTables__ctor); // does nothing
    ~PlayerTables(); // frees the memory that the models of both players were loaded into

    // These two make instances of what the player is, for RS_modelInstanceCreate; 0: there is no such model.
    unsigned int RS_makeModel(int player, int track_count, ModelNameEntry *names) NAMED(PlayerTables__RS_makeModel);
    unsigned int RS_makePilot(int player, int track_count, ModelNameEntry *names) NAMED(PlayerTables__RS_makePilot); // of who sits on a bike
    int RS_makeWireModel(int player) NAMED(PlayerTables__RS_makeWireModel); // makes a small model of a player's craft
};

// PLAYERmanager::flags.
enum {
    PLAYERS_ONE_START_SHOT = 1, // only the first start is shown by a camera shot, and yaw_scale_special and pitch_scale_special count
    PLAYERS_WITHOUT_GROUND = 2, // there is no ground, and the border of the level is a ball (RS_playerManagerIsOutOfArea); RS_playerGetGroundHeight takes the
                                // lowest height as the ground then
    PLAYERS_DROID_IS_SAFE = 4, // nothing can destroy the droid of a craft
    PLAYERS_NO_OWN_BLASTS = 8, // his own side's explosions don't hurt a player
    PLAYERS_NO_CHASE_CAMERA = 0x10, // the camera that chases an enemy is off
    PLAYERS_NEAR_CAMERA = 0x20, // the cameras of players on foot are nearer
    PLAYERS_WALK_BY_STICK = 0x40, // players on foot always go where the stick points, see PLAYERactor::RS_movesByStickOnly
    PLAYERS_CAMERA_FOLLOWS_PATH = 0x80, // the camera behind Darth Vader or Luke on foot goes along the way that he has gone
    PLAYERS_ATST_CAMERA_STAYS = 0x100, // the camera behind an AT-ST does not come closer if something is in the way
    // The first area in the level data is the one that the players may fly in, else it is the larger one around that (RS_playerManagerSetAreas).
    PLAYERS_FIRST_AREA_IS_SMALLER = 0x200,
    PLAYERS_MAY_LEAVE_ROOMS = 0x400, // the players are not destroyed when they leave the rooms of the level
    PLAYERS_FLAT_BORDER = 0x800 // with PLAYERS_WITHOUT_GROUND: the border is a rectangle all the same, and the height does not count for it
};

// Where the players may fly, from the level data of the place where the first one starts.
struct PlayerAreas {
    int are_set;
    // The smaller one. Its lowest height counts as that of the ground where there is none, or with PLAYERS_WITHOUT_GROUND; the highest one if up is
    // down.
    BoundingBox area;
    BoundingBox outer_area; // around it: when a player leaves this one, his craft turns back
    float ceiling_margin; // so far from the highest and the lowest height of the area something begins to push the players back, see PLAYER::RS_getCeilingMargin
    float floor_margin;

    void RS_setMargins(float margin) { floor_margin = ceiling_margin = margin; }
};

struct PLAYERmanager {
    PLAYERinfo entries[2];
    unsigned int count;
    L3DplayerStart *start; // what RS_findPlayerStartPosition finds: that of the first player
    int player_count; // how many the level is started with
    PlayerAreas areas;
    unsigned int turnback_model; // an instance of craftTurnback, whose animation moves a craft that turns back
    AnimClip *turnback_clip;
    AnimRange turnback_range;
    // PLAYERcraft looks whether he sees one of their objects (PLAYERcraft::RS_seesWatchedObject); added by scripts
    Array<L3Dobject *> watched_l3d_objects;
    PlayerTables tables;
    int is_paused;
    float time; // since the start, in seconds, without the pauses
    int flags; // PLAYERS_...
    float player_laser_damage_scale; // for hits from one player on another; "playerToPlayerLaserDamageScale" in the registry
    float health_pack_share; // how much of the full health a health pack gives to a player: 0.33

    PLAYERmanager(int player_count) NAMED(RS_playerManagerCtor);
    virtual ~PLAYERmanager();
    void RS_init() NAMED(RS_playerManagerInit); // gives everything its first values
    int RS_hasFlag(int flag) const { return flags & flag; }
    int RS_isAreaHigh() const { return RS_hasFlag(PLAYERS_WITHOUT_GROUND) && !RS_hasFlag(PLAYERS_FLAT_BORDER); } // whether the height counts for the areas
    void RS_resetPlayers() NAMED(RS_playerManagerResetPlayers);
    void RS_findStarts(int new_flags) NAMED(RS_playerManagerFindStarts); // at the start of a level: sets more flags, and where the players start
    void RS_setAreas() NAMED(RS_playerManagerSetAreas);
    void RS_loadTurnback() NAMED(RS_playerManagerLoadTurnback);
    void RS_removePlayers() NAMED(RS_playerManagerRemoveAll);
    void RS_removePlayer(int player) NAMED(RS_playerManagerRemovePlayer);
    // These three are from the level data of the place where he starts.
    int RS_getSide(int player) NAMED(RS_playerManagerGetSide); // SIDE_...
    int RS_getAiMode(int player) NAMED(RS_playerManagerGetAiMode); // for RS_objectSetAiMode
    int RS_getRadarType(int player) NAMED(RS_playerManagerGetRadarType); // GRP_RADAR_..., or -1
    void RS_loadDamageScales() NAMED(RS_playerManagerLoadDamageScales); // reads them from the registry
    int RS_isOutOfArea(const Vec3 *place) NAMED(RS_playerManagerIsOutOfArea);
    int RS_isOutOfOuterArea(const Vec3 *place) NAMED(RS_playerManagerIsOutOfOuterArea);
    void RS_getOuterAreaCenter(Vec3 *result) NAMED(RS_playerManagerGetOuterAreaCenter);
    void RS_spawnAll() NAMED(RS_playerManagerSpawnAll); // makes what each player starts as
    R3Object *RS_spawnCraft(int player, int type) NAMED(RS_playerManagerSpawnPlayerCraft); // makes what he is from now on
    void RS_startAll() NAMED(RS_playerManagerStartAll); // they come into the level
    void RS_placeAll(const Transform *place, int resets_restart) NAMED(RS_playerManagerPlaceAll);
    int RS_isPlayer(int handle) NAMED(RS_playerManagerIsPlayer); // whether a player controls this object
    void RS_setUnusedValue(int player, int value) NAMED(RS_setUnusedValue);
    void RS_playerManagerSetIgnoredButtons(int player, int buttons) NAMED(RS_playerManagerSetIgnoredButtons);
    // The matrix of a craft that turns back, at a part (0 to 1) of the animation. start: where it was before it, or 0; node: of craftTurnback, -1: the first.
    void RS_getTurnback(float part, Matrix34 result, const Transform *start, int node) NAMED(RS_playerManagerGetTurnback);
    void RS_notifyOthers(int player) NAMED(RS_playerManagerNotifyOthers); // that he has another craft now
    void RS_playerManagerFadePicture(int player, float out_time, float wait_time, float in_time) NAMED(RS_playerManagerFadePicture); // the same effect as RS_cameraViewportStartFade, for his cameras
    void RS_updateCameraOffsets() NAMED(RS_playerManagerUpdateCameraOffsets);
    void RS_restoreStates() NAMED(RS_playerManagerRestoreStates); // those of the last part of the level
    void RS_saveStates() NAMED(RS_playerManagerSaveStates); // and those for the next part of it
    void RS_checkRooms() NAMED(RS_playerManagerUpdateAutoState); // destroys a player who has left the rooms of the level
    void RS_swapWaiting() NAMED(RS_playerManagerProcessPendingCraftSwaps);
    void RS_playerManagerUpdateInput(float seconds) NAMED(RS_playerManagerUpdateInput); // the controls of both players and the controllers; every frame, also while the game is paused
    void RS_update(float seconds) NAMED(RS_playerManagerUpdate); // every frame

    unsigned int RS_getCount() { return count; }
    PLAYER *RS_getPlayer(int index) { return entries[index].player; }
    PLAYERinfo *RS_getInfo(int index) { return &entries[index]; }
    // Sets the place where a player starts; 0: none.
    void RS_setPlayerStart(int index, L3Dobject *new_start)
    {
        PLAYER *player = entries[index].player;
        if (player)
            player->RS_setAlignTarget(new_start, 0.0f);
    }
    void RS_setPlayerStart(int index, L3Dobject *new_start, float unk_f1)
    {
        PLAYER *player = entries[index].player;
        if (player)
            player->RS_setAlignTarget(new_start, unk_f1);
    }
    PLAYERcraft *RS_getCraft(int index)
    {
        PLAYERinfo &entry = entries[index];
        return entry.player_craft;
    }
    PLAYERactor *RS_getActor(int index)
    {
        PLAYERinfo &entry = entries[index];
        return entry.player_actor;
    }
    R3Object *RS_getObject(int index)
    {
        PLAYERinfo &entry = entries[index];
        return entry.object;
    }
    int RS_getObjectHandle(int index)
    {
        PLAYERinfo &entry = entries[index];
        return entry.object_handle;
    }
    // The player that an object belongs to.
    PLAYER *RS_getOwner(R3Object *object) { return entries[RS_objOwnerPlayerIndex(object)].player; }
};

// Whether it is a player of this PLAYER_TYPE.
inline int RS_isType(const PLAYER *player, int type) { return player->type == type ? 1 : 0; }

extern "C" {

int RS_weaponTypeIsGun(int weapon_type); // whether it is a weapon that shoots
int RS_weaponTypeIsLightSaber(int weapon_type); // whether it is a light saber
int RS_foundAmmoChoose(); // how much ammo a weapon has that a player gets, or -1
// The most of these: 1 for a button that is down, and how far an axis is moved.
float RS_actorGetJumpButton(Input *input); // button 31 and axis 14
float RS_actorGetAimButton(Input *input); // button 28, axis 17 and axis 18: he holds his weapon up
float RS_inputGetSaberButton(Input *input); // buttons 12 and 13: he strikes with his light saber
float RS_actorGetCrouchButton(Input *input); // how far the button for crouching is pressed: button 26 or axis 15
Input *RS_playerInputGet(int player); // the controls of a player
int RS_playerManagerFindPlayerOfObject(PLAYERmanager *manager, int handle); // the number of the player who controls this object, or -1
void RS_rumbleStartForHit(PLAYERrumble *rumble, const Message *message); // shakes it for a hit, by how bad that is
void RS_rumbleReset(PLAYERrumble *rumble); // stops the shaking
void RS_playerSetShotEnd(PLAYER *player, const Transform *place); // sets shot_end; place may be 0
void RS_playerStateGoBack(PlayerStates *unk_r3); // goes back to last_state
void RS_rumbleInitEffects(); // fills the tables of the ways to rumble, once
void RS_objectPassOnHit(int handle, int damage, const Message *from); // sends an object the same message with another damage
void RS_objectDamageByHandle(int handle, int damage, int sender, int is_ion);
void RS_objectDestroyByHandle(int handle, int sender); // destroys an object
// An explosion that only does damage. damage: -1: it destroys everything; is_less_far_away: the damage falls with the distance;
// except_handle: an object that it spares; is_cylinder: the height does not count for the distance, only for itself.
void RS_damageArea(const Vec3 *place, float radius, float height, int damage, int hits_players, int is_less_far_away, int except_handle, int is_cylinder, int sender);
void RS_rumbleStart(PLAYERrumble *rumble, int effect);
void RS_playerCraftStartSpeedup(PLAYERcraft *player);


int RS_playerFindHealthStep(PLAYER *player, float health); // the highest step of his health that this much reaches, 0 for none
float RS_playerGetHealthStep(PLAYER *player, int index); // one of the damages that hits do to him, by their number

extern PLAYERmanager *player_manager;
inline PLAYERmanager *RS_getPlayerManager() { return player_manager; }

// What is kept from one level or part of a level to the next. All have an entry for each player.
extern PlayerSavedState saved_player_states[2];
extern int player_start_types[2]; // what the players start as, a PLAYER::PLAYER_TYPE
extern int player_keeps_last_type[2]; // not 0: a player who comes from another part of the level stays what he was there
extern int saved_player_types[2]; // the types of saved_player_states, PLAYER::PLAYER_TYPE_COUNT: none
extern int player_default_sides[2]; // the side that they are on if the level data of their start has none, SIDE_...
extern int unused_player_values[2]; // UNUSED: set, but nothing reads it
extern int player_lock_settings[2]; // how RS_setUpStart lets them start, -1: in the usual way
extern int player_has_r2_unit[2]; // -1
extern int player_manager_start_flags; // the flags that PLAYERmanager gets at first
extern char **player_config_names; // the names of the settings of all craft and characters, from RS_playerConfigCopyNames

void RS_playerSetConfig(int player, int type, int keeps_last); // what he starts as
void RS_playerSetDefaultSide(int player, int side); // sets player_default_sides
struct L3DaiModePart *RS_playerGetAiModePart(int player); // of the place where he starts, or 0
void RS_playerSetUnusedValue(int player, int value);
int RS_playerGetStartType(int player); // what he starts as
int RS_playerGetCraftType(int player); // what he comes into the level as, a PLAYER::PLAYER_TYPE
L3DplayerStart *RS_findPlayerStartPosition(); // the one with the name "player_StartPosition", or 0
void RS_playerModelsLoadBoth(int first_type, int second_type); // loads the models of these two craft; PLAYER::PLAYER_TYPE_COUNT: none
void RS_l3dArrayClear(Array<L3Dobject *> *l3d_objects); // empties it
extern const OBJcharacterWeapon::WEAPON_TYPE default_start_weapons[]; // the weapons that players on foot start with in most levels
// whether the landscape around him has to be loaded first; at_end is called when it is
int RS_landscapeCacheStartJump(unsigned char player, void (*at_end)(int player)); // whether the landscape around him has to be loaded first; at_end is called when it is
void RS_playerOnRestartShotEnd(int player); // the shot that shows a player's start is over
void RS_craftSelectCopyForPlayer(int from_type, int to_type, const Transform *from, Transform *to); // where he is after he got off or on
void RS_playerModelsLoad(int player, int type, int is_preloading); // loads the models of this craft for a player; is_preloading: without waiting for them
void RS_playerStateSet(PlayerStates *unk_r3, int new_state); // sets it, and last_state if it is another one
extern OBJcharacterWeapon::WEAPON_TYPE player_start_weapons[2][ACTOR_WEAPON_COUNT + 1]; // the weapons that each player on foot starts with, ACTOR_NO_WEAPON after the last one
// Gives a player other weapons to start with; weapons: up to and with ACTOR_NO_WEAPON.
void RS_playerSetStartWeapons(int player, const OBJcharacterWeapon::WEAPON_TYPE *weapons);
extern const OBJcharacterWeapon::WEAPON_TYPE test_tony_start_weapons[2]; // of LEVELtestTony
extern const OBJcharacterWeapon::WEAPON_TYPE dagobah_start_weapons[2]; // of LEVEL_B_04_Dagobah
extern const OBJcharacterWeapon::WEAPON_TYPE death_star_escape_start_weapons[2]; // of LEVEL_B_01_DeathStarEscape
extern const OBJcharacterWeapon::WEAPON_TYPE sarlacc_pit_start_weapons[2]; // of LEVEL_B_05_SarlaccPit
extern const OBJcharacterWeapon::WEAPON_TYPE endor_luke_start_weapons[2]; // of LEVEL_E_01_Luke
extern const OBJcharacterWeapon::WEAPON_TYPE test_start_weapons[2]; // of LEVELtest
extern const OBJcharacterWeapon::WEAPON_TYPE hangar_start_weapons[1]; // of LEVELhangar: none
extern const OBJcharacterWeapon::WEAPON_TYPE hoth_start_weapons[3]; // of LEVEL_L_06_Hoth
extern const OBJcharacterWeapon::WEAPON_TYPE omega4_start_weapons[3]; // of LEVEL_W_04_Omega4
// Those of one player.
static inline const OBJcharacterWeapon::WEAPON_TYPE *RS_getStartWeapons(int player) { return player_start_weapons[player]; }

// How many lives the players have left.
struct PlayerLives {
    int lives[2];
    int is_shared; // not 0: they use up both numbers together

    int RS_getCount(int player); // how many he has left, or all of them together.
};

// Sets the corners of both areas, from level data: the first two are those of the area where the players may fly, the others those of the larger one,
// or 0: then it is 600 larger on each side.
void RS_playerManagerSetAreaCorners(PLAYERmanager *manager, const Vec3 &unk_r4, const Vec3 &unk_r5, const Vec3 &unk_r6, const Vec3 &unk_r7);
extern PlayerLives player_lives;
int RS_livesSet(PlayerLives *lives, int player, int count); // gives him so many, or with 3 both players; returns how many he has
int RS_livesGet(PlayerLives *lives, int player); // how many he has left
int RS_livesTake(PlayerLives *lives, int player); // takes one of his lives; returns how many he has left
int RS_livesAdd(PlayerLives *lives, int player); // he gets one more
int RS_livesCountSecondaryShots(PlayerLives *lives, int player); // how many shots his secondary weapon has left, with the rockets that are still flying
void RS_playerManagerSetPaused(PLAYERmanager *players, int is_paused);

// Whether the player is outside of the level's area and flies away from its center (RS_playerManagerGetOuterAreaCenter). Never for those who walk or
// stay on the ground.
int RS_playerManagerMustTurnBack(PLAYERmanager *players, int player);

void RS_aimingUpdate(PLAYERaiming &aiming); // updates the aiming for one frame
void fn_7F2FE520(PLAYERWeaponManager *player); // does nothing
// Puts a weapon in one of the player's slots. index goes to WPNPlayerBase::RS_init: the index of the ship's own weapon that it fires.
// Which weapon has which index differs from ship to ship.
void RS_ownerSetWeaponSlot(PLAYERWeaponManager *owner, int slot, WPNPlayerBase *weapon, int index);
void RS_aimingStart(PLAYERaiming &aiming, int mode); // starts the aiming. mode: TARGET_COMPUTER_...
void RS_aimingUpdateTarget(PLAYERaiming &aiming); // lets both weapons aim at what the targeting computer has found, or straight ahead
void RS_playerSetTargetLocking(PLAYER *player, int is_locking); // whether locks are made in his targeting computer; never for a player on foot or on a bike
extern TargetComputerSwitch target_computer_switch; // the targeting computers
struct HealthDisplayData; // see hud.h

extern HealthDisplayData health_display_data;
extern HealthDisplaySwitch health_display_switch; // the health displays of the cockpits; 0: there are none
void RS_healthDisplayFlash(HealthDisplaySwitch *health_displays, int player); // makes the model of the player's display flash for one and a half seconds
extern float player_health_shares[2]; // how much of the usual health each player has, from the settings of a multiplayer level; else 1
extern TargetDisplaySwitch target_display_switch; // the targeting displays of the cockpits
// Turns a player's targeting display on or off. The last four: the parts of the cockpit's model at its corners.
void RS_targetDisplaySetModelParts(TargetDisplaySwitch *unk_r3, int player, int is_on, int upper_left, int upper_right, int lower_right, int lower_left);
void RS_targetCompTurnOn(TargetComputerSwitch *target_comp, int player, int mode); // turns a player's targeting computer on. mode: TARGET_COMPUTER_...
const WeaponTarget *RS_targetCompGetTarget(TargetComputerSwitch *target_comp, int player); // what it aims at, or 0
extern int player_grenade_counts[2]; // how many grenades each player has, set by the level's scripts; -1: as many as he can carry
void RS_playerManagerShake(PLAYERmanager *players, int player, int size, const Vec3 *place, float radius); // shakes the picture of a player (-1: of all) if he is that near to the place (0: always); sizes 0 to 2
void RS_playerManagerMovePlayer(PLAYERmanager *players, int player, Transform *place, int unk_r6, int on_ground); // puts a player to another place
void RS_playerManagerSwapCraft(PLAYERmanager *players, int player, int type, Transform *place, int forgets_state); // gives a player another craft

int fn_8003E69C(float value); // rounds down

}

inline int PlayerLives::RS_getCount(int player)
{
    if (is_shared) {
        unsigned int player_count = player_manager->count;
        unsigned int count = 0;
        for (unsigned int i = 0; i < player_count; i++)
            count += lives[i];
        return count;
    }
    return lives[player];
}

#endif
