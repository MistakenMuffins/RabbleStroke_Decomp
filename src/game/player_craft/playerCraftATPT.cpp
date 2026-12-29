// The classes OBJaTPTPlayer, PLAYERconfigEntryATPT, PLAYERcockpitATPT, PLAYERcraftATPT, PLAYERcameraFollowATPT and more.

class type_info;
#pragma implementation "OBJaTPTPlayer"
#pragma implementation "PLAYERconfigEntryATPT"
#pragma implementation "PLAYERcockpitATPT"
#pragma implementation "PLAYERcraftATPT"
#pragma implementation "PLAYERcameraFollowATPT"
#pragma implementation "PLAYERcamManATPT"

#include "animation/curve.h"
#include "audio/events.h"
#include "camera/camera.h"
#include "camera/camera_follow_actor.h"
#include "camera/camera_input.h"
#include "camera/player_camera.h"
#include "characters/character.h"
#include "collision/clsn.h"
#include "globals.h"
#include "graphics/view.h"
#include "hud/target_computer.h"
#include "math/angle.h"
#include "math/vector.h"
#include "math_asm.h"
#include "models/model.h"
#include "objects/object.h"
#include "objects/object_table.h"
#include "physics/physics.h"
#include "player/mml_misc.h"
#include "player/player.h"
#include "player/player_config.h"
#include "player_craft/cockpit.h"
#include "player_craft/craft_config.h"
#include "player_craft/gun_handler.h"
#include "player_craft/player_walker.h"
#include "tiles/tile_map.h"
#include "vegetation/vegetation.h"

enum {
    COCKPIT_HEAD_NODE = 9, // of the cockpit's model
    WALKER_HEAD_NODE = 8 // of the walker's: the same place
};

#define GUN_RADIANS(degrees) ((degrees) * 0.017453292f) // for the constants below.
#define AIM_RANGE 80.0f // as far as something can be that he aims at.
#define TURN_DEAD_ZONE 0.1f

extern const WPNPlayerLaser::LevelDamages atpt_player_laser_level_damages; // the same for every craft
extern const WPNPlayerLaser::PARABase *const atpt_player_laser_levels[4]; // all four are the settings below
extern const int atpt_player_target_types;
extern const LockingRocketParams atpt_player_locking_rocket_params;
extern const NodeNames atpt_cockpit_parts;

// How many metres per second one km/h is.
inline float RS_getSpeedUnit()
{
    return 1000.0f / 60.0f / 60.0f;
}

// Sets every value of the settings of the AT-PT: first the general defaults of all craft, then its name and its own
// numbers. At the end it reads what the registry has for it.
void PLAYERconfigEntryATPT::RS_setDefaults()
{
    PLAYERconfigEntryCraft::RS_setDefaults();

    RS_gsysStrncpy(name, "atpt", sizeof(name));
    name[sizeof(name) - 1] = 0;

    walks = 1;
    float lowest_speed = 0.0f;
    float speed_unit = RS_getSpeedUnit();
    float full_speed = 33.0f; // in km/h
    float highest_speed = full_speed * speed_unit * (2.0f / 3.0f);
    float unk_14 = 0.0f;
    min_speed = lowest_speed;
    max_speed = speed_scale * highest_speed;
    idle_speed = unk_14;
    min_walking_speed = 2.0f;
    accel = max_speed * 0.1f;
    max_accel = max_speed * 0.1f;
    brake_rate = -max_speed * 0.5f;
    max_brake_rate = -max_speed * 0.5f;
    idle_accel = -brake_rate;
    yaw_speed = 45.0f;
    pitch_speed = 0.0f;
    min_pitch = 0.0f;
    max_pitch = 0.0f;
    roll_speed = 0.0f;
    min_roll = 0.0f;
    max_roll = 0.0f;
    agility = 1.4f;
    roll_agility = 1.8f;
    has_droid = 0;
    recharges_shields = 0;
    heal_time = 150.0f;
    track_count = 2;
    health = RS_craftHealth(500.0f);
    auto_roll_speed = 3.0f;
    cam_dist = 1.0f;
    look_around_pitch_min = -20.0f;
    look_around_pitch_max = 20.0f;
    look_around_turn_min = -30.0f;
    look_around_turn_max = 30.0f;
    unk_a4 = unk_a0 = 100.0f;
    tight_turn_yaw_scale = tight_turn_roll_scale = 2.2f;
    co_friction = -0.2f;
    co_reflectance = 0.0f;

    RS_loadSettings();
}

// Puts the cockpit of an AT-PT where the walker's head is, for one frame, like PLAYERcockpitATST::RS_moveToCraft for the AT-ST. Only its place follows slowly.
void PLAYERcockpitATPT::RS_moveToCraft()
{
    Transform walker = *RS_getCraft()->RS_getTransform();
    Transform walker_head;
    Matrix34 walker_head_matrix;
    Transform head;
    Matrix34 head_matrix;
    Matrix34 to_head;
    Matrix34 way;

    RS_modelGetNodeTransform(&walker_head, RS_getCraft()->RS_getObject()->model_handle, RS_getCraft()->RS_getTransform(), WALKER_HEAD_NODE);
    Mtx43ToMtxScaled(&walker_head, walker_head_matrix);
    RS_modelGetNodeTransform(&head, model_handle, RS_getCraft()->RS_getTransform(), COCKPIT_HEAD_NODE);
    Mtx43ToMtxScaled(&head, head_matrix);
    RS_mtxInverse(to_head, head_matrix);
    PSMTXConcat(way, walker_head_matrix, to_head);

    Transform place = walker;

    RS_transformApplyMtx(&place, way, 1);
    RS_changeTransform() = place;

    Vec3 smooth;
    Vec3 target;

    target.RS_setBehind(RS_getCraft()->RS_getTransform()->position, RS_getCraft()->RS_getTransform()->rotation[2], 0.3f);
    smooth.u.values[0] = RS_lerp(place.position.u.values[0], target.u.values[0], 0.9f);
    smooth.u.values[1] = RS_lerp(place.position.u.values[1], target.u.values[1], 0.9f);
    smooth.u.values[2] = RS_lerp(place.position.u.values[2], target.u.values[2], 0.9f);
    RS_changeTransform().position.u.values[0] = smooth.u.values[0];
    RS_changeTransform().position.u.values[2] = smooth.u.values[2];
    RS_changeTransform().position.u.values[1] = RS_lerp(place.position.u.values[1], RS_getCraft()->RS_getTransform()->position.u.values[1], 0.9f);
}

// Turns the gun in its model when the walker's has turned, moves the two barrels back when they have fired, then updates the model. Only while
// RS_isInCockpitView of the player's camera manager is true.
void PLAYERcockpitATPT::RS_updateParts()
{
    if (RS_getCraft()->RS_getCameraManager()->RS_isInCockpitView()) {
        OBJaTPT *walker = dynamic_cast<OBJaTPT *>(RS_getCraft()->RS_getObject());
        SIMAhandler &handler = *this;

        if (second_gun_angle != walker->gun_angles[0]) {
            second_gun_angle = walker->gun_angles[0];
            RS_simaSetPart(handler, 5, second_gun_angle);
        }
        if (first_gun_angle != walker->gun_angles[1]) {
            first_gun_angle = walker->gun_angles[1];
            RS_simaSetPart(handler, 4, -first_gun_angle);
        }
        for (unsigned int i = 0; i < 2; i++) {
            if (walker->laser.has_fired[i])
                RS_muzzleStartRecoil(&recoils[i]);
            RS_muzzleUpdateRecoil(&recoils[i], handler, recoil_parts[i], frame_seconds, 8.0f);
        }
        RS_simaUpdateModel(handler);
    }
}

// Sets up the AT-PT's controls: those of every craft, but it does not lean over, and the left trigger does nothing when it is pressed to its end. The
// main stick counts the other way, and the special button works for as long as it is down.
void PLAYERcraftATPT::RS_initControls()
{
    PLAYERcraft::RS_initControls();
    RS_getInput()->button_masks[BUTTON_SPIN] = 0;
    RS_getInput()->axis_indices[AXIS_C_STICK_X] = INPUT_NO_AXIS;
    RS_getInput()->axis_indices[AXIS_C_STICK_Y] = INPUT_NO_AXIS;
    RS_getInput()->RS_setMask(BUTTON_L, 0);
    RS_getInput()->RS_setAxisInverted(PAD_STICK_Y, 0);
    RS_getInput()->RS_setUseOtherButtons(BUTTON_SPECIAL, 0);
}

// Whether the player has stopped the walker: he does that by pulling the left trigger all the way, and goes on by pulling the right one.
int PLAYERcraftATPT::RS_updateIsStopped()
{
    if (RS_getInput()->RS_getButtonAndAxis(BUTTON_SLOWER, AXIS_SLOWER) == 1.0f)
        is_stopped = 1;
    else if (is_stopped && RS_getInput()->RS_getButtonAndAxis(BUTTON_FASTER, AXIS_FASTER) > 0.1f)
        is_stopped = 0;
    return is_stopped;
}

// How fast the player's AT-PT should walk: forwards by the right trigger, up to its highest speed, or backwards by the left one, up to its lowest.
// Without either it goes over to its idle speed. While it is stopped (RS_updateIsStopped) it is 0.
void PLAYERcraftATPT::RS_updateWantedSpeed(float frame_time)
{
    if (RS_updateIsStopped()) {
        RS_setWantedSpeed(0.0f);
        return;
    }
    RS_getWantedSpeed();

    float speed;
    if (RS_getInput()->RS_getButtonAndAxis(BUTTON_FASTER, AXIS_FASTER) > 0.0f) {
        speed = RS_getInput()->RS_getButtonAndAxis(BUTTON_FASTER, AXIS_FASTER) * RS_getMaxSpeed() + RS_getConfig()->min_walking_speed;
    } else if (RS_getInput()->RS_getButtonAndAxis(BUTTON_FASTER, AXIS_FASTER) < 0.0f || RS_getInput()->RS_getButtonAndAxis(BUTTON_SLOWER, AXIS_SLOWER) > 0.0f) {
        float forwards = RS_abs(RS_getInput()->RS_getButtonAndAxis(BUTTON_FASTER, AXIS_FASTER));
        float backwards = RS_getInput()->RS_getButtonAndAxis(BUTTON_SLOWER, AXIS_SLOWER);
        speed = RS_maxPlain(backwards, forwards) * RS_getMinSpeed() - RS_getConfig()->min_walking_speed;
    } else {
        speed = RS_getIdleSpeed();
    }

    if (speed == RS_getTransform()->speed) {
        RS_setWantedSpeed(speed);
        return;
    }

    if (speed == RS_getIdleSpeed()) {
        if (RS_getTransform()->speed < speed) {
            speed += RS_getConfig()->idle_accel * frame_time;
            if (speed > RS_getIdleSpeed())
                speed = RS_getIdleSpeed();
        } else {
            speed -= RS_getConfig()->idle_accel * frame_time;
            if (speed < RS_getIdleSpeed())
                speed = RS_getIdleSpeed();
        }
    }
    if (speed < RS_getMinSpeed())
        speed = RS_getMinSpeed();
    RS_setWantedSpeed(speed);
}

// The player's walker (AT-PT) moves, for one frame: its speed changes slowly towards the one that he wants, and then it goes as far as its animation does. way: is added
// to that.
void PLAYERcraftATPT::RS_move(float seconds, const Vec3 *way)
{
    Transform now = *RS_getTransform();

    if (!(player_flags & PLAYER_FLAG_KEEPS_SPEED)) {
        if (!RS_updateIsStopped()) {
            float speed_up = RS_getCraftConfig()->max_accel;
            float slow_down = RS_getCraftConfig()->max_brake_rate;
            float before = now.speed;

            if (RS_getWantedSpeed() - now.speed > speed_up)
                now.speed += speed_up;
            else if (RS_getWantedSpeed() - now.speed < slow_down)
                now.speed += slow_down;
            else
                now.speed = RS_getWantedSpeed();
            if (now.speed > RS_getMaxSpeed())
                now.speed = RS_getMaxSpeed();
            else if (now.speed < RS_getMinSpeed())
                now.speed = RS_getMinSpeed();
            fn_8003E6EC(before, now.speed, 0.0001f); // UNUSED: nothing is done with the answer
        } else {
            now.speed = 0.0f;
        }
    }
    if (RS_getWantedSpeed() != 0.0f) {
        if (RS_getWantedSpeed() > 0.0f) {
            if (now.speed < RS_getConfig()->min_walking_speed)
                now.speed = RS_getConfig()->min_walking_speed;
        } else {
            if (now.speed > -RS_getConfig()->min_walking_speed)
                now.speed = -RS_getConfig()->min_walking_speed;
        }
    }

    // The animation only knows how fast it goes ahead.
    float speed = now.speed;

    now.speed = RS_abs(speed);
    RS_updateActorState(&now);

    Vec3 step;

    step = RS_playerGetAnimation()->RS_getAnimationVelocity();
    if (step.u.values[2] != now.speed)
        now.speed = step.u.values[2];
    if (speed < 0.0f && now.speed > 0.0f)
        now.speed = -now.speed;
    if (RS_updateIsStopped())
        now.speed = 0.0f;
    RS_getVelocity()->RS_setScaled(now.rotation[2], now.speed);

    Vec3 velocity = *RS_getVelocity();

    RS_getVelocity()->RS_setSum(*RS_getVelocity(), *way);
    RS_playerStateGet(&player_state); // UNUSED: nothing is done with the answer
    if (!(player_flags & PLAYER_FLAG_STAYS))
        RS_moveWithCollision(seconds);
    if (!RS_isNear(velocity, *RS_getVelocity(), 0.001f)) {
        now.velocity = *RS_getVelocity();
        now.speed = RS_vec3Length(RS_getVelocity());
    } else {
        now.velocity = *RS_getVelocity();
    }
    RS_setVelocityAndSpeed(now.velocity, now.speed);
}

// How much damage he takes when he runs into something: that of step 2 of his health if he hits it straight on, going over to step 0 the more he only
// touches it. Nothing at the usual speed: he has to be more than twice as fast as he can walk.
float PLAYERcraftATPT::RS_getCollisionDamage(const Vec3 &direction, const GroundHit *hit)
{
    float scale = RS_getCollisionDamageScale(hit);

    if (RS_isNear(direction, zero_vector) || RS_getTransform()->speed <= RS_getMaxSpeed() * 2.0f)
        return 0.0f;

    Vec3 normal = direction;
    RS_vec3Normalize(&normal);
    float cosine = normal.RS_dot(hit->normal);
    if (cosine > 0.0f)
        return 0.0f;

    float angle = 180.0f - RS_abs(RS_acos(cosine) * 57.29578f);
    if (angle >= 90.0f)
        return 0.0f;

    float backwards = RS_playerGetHealthStep(this, 2);
    float sideways = RS_playerGetHealthStep(this, 0);
    float value = RS_lerp(backwards, sideways, angle / 90.0f);
    if (RS_floatIsInvalid(value))
        value = RS_playerGetHealthStep(this, 4);
    return value * scale;
}

CAMERA *PLAYERcameraFollowATPT::RS_clone()
{
    PLAYERcameraFollowATPT *copy = new PLAYERcameraFollowATPT(*this);

    RS_cameraGiveId(copy);
    RS_cameraRegister(copy);
    copy->RS_onCloned();
    return copy;
}

// The camera behind the player's AT-PT: what it follows turns after the walker only slowly, the faster the further it is behind.
void PLAYERcameraFollowATPT::RS_getControllerTransform(Transform *result, int unk_r5)
{
    Transform target = controller.old_base_transform;
    Transform &followed = controller.base_transform;

    target.position = controller.base_transform.position;

    float angle = frame_seconds * RS_acos(target.rotation[2].RS_dot(controller.base_transform.rotation[2])) * 4.0f;

    if (RS_isNearZero(angle)) {
        CAMERAfollow::RS_getControllerTransform(result, unk_r5);
    } else {
        RS_transformTurnLike(&target, &controller.base_transform, angle);
        controller.base_transform = target;
        controller.flags |= TAG_KEEPS_BASE_TRANSFORM;
        RS_tagPointUpdate(&controller, 0.0f, 0);
        CAMERAfollow::RS_getControllerTransform(result, unk_r5);
        controller.flags &= ~TAG_KEEPS_BASE_TRANSFORM;
    }
}

// The camera behind the player's AT-PT tilts up and down with the second angle of the walker, faster when it has to come back from the other side.
void PLAYERcameraFollowATPT::RS_setControllerOffset(const Vec3 *)
{
    OBJaTPTPlayer *player = dynamic_cast<OBJaTPTPlayer *>(RS_handleResolve(player_handle));
    float speed = RS_responseCurve(RESPONSE_SQUARE, -player->RS_getAimPlace().u.values[1], 0.15f, 1.0f, 0);

    if ((speed < 0.0f ? -1.0f : 1.0f) != (tilt_angles.u.values[0] < 0.0f ? -1.0f : 1.0f)) {
        float limit = tilt_angles.u.values[0] > 0.0f ? 15.0f : -15.0f;

        if (!RS_isNearZero(limit))
            speed *= RS_abs(tilt_angles.u.values[0] / limit) * 2.0f + 1.0f;
    }

    float change = speed * 20.0f; // in degrees per second

    tilt_angles.u.values[0] += frame_seconds * change;
    tilt_angles.u.values[0] = RS_clamp(tilt_angles.u.values[0], -15.0f, 15.0f);
    RS_mtxFromRotX(controller.offset_matrix, tilt_angles.u.values[0]);
}

// The camera behind the player's AT-PT, for one frame. If something is between the walker and the camera, the camera moves in front of it, also if
// that will be so in half a second. While nothing is in the way, the distance changes by at most 10 units per second.
void PLAYERcameraFollowATPT::RS_update(float frame_time)
{
    Vec3 old_target = controller.base_transform.position;
    old_target.u.values[1] = controller.RS_getTransform().position.u.values[1];
    Vec3 old_position = transform.position;
    float old_distance = RS_distance(old_target, old_position);

    PLAYERcamera::RS_update(frame_time);
    if (!avoids_walls)
        return;

    OBJaTPTPlayer *player = dynamic_cast<OBJaTPTPlayer *>(RS_handleResolve(player_handle)); // UNUSED: never read

    Vec3 target = controller.base_transform.position;
    target.u.values[1] = controller.RS_getTransform().position.u.values[1];

    Vec3 direction;
    direction.RS_setDifference(transform.position, target);
    if (RS_isNear(direction, zero_vector))
        return;
    float length = RS_vec3Normalize(&direction);
    if (RS_isNearZero(length))
        return;

    GroundHit hit;
    float distance = length;
    int is_blocked = 0;
    if (RS_collideSweepRef(target, direction, length, 0.4f, 12, &hit, 0, 0, 0, 0)) {
        distance *= hit.fraction;
        if (RS_collideSweepRef(target, direction, length, 0.2f, 12, &hit, 0, 0, 0, 0)) {
            is_blocked = 1;
            distance = length * hit.fraction;
        }
    }

    if (!RS_isNearZero(transform.speed)) {
        Vec3 next_position;
        next_position.RS_setAlong(transform.position, transform.velocity, 0.5f);
        Vec3 next_direction;
        next_direction.RS_setDifference(next_position, target);
        if (!RS_isNear(next_direction, zero_vector)) {
            float next_length = RS_vec3Normalize(&next_direction);
            if (!RS_isNearZero(next_length)
                && RS_collideSweepRef(target, next_direction, next_length, 0.4f, 12, &hit, 0, 0, 0, 0))
                distance = RS_minPlain(distance, next_length * hit.fraction);
        }
    }

    if (fn_8003E6EC(distance, old_distance, 0.000001f) && !is_blocked)
        return;

    if (!is_blocked) {
        float most = frame_time * 10.0f;
        if (RS_abs(distance - old_distance) > most)
            distance = distance - old_distance < 0.0f ? old_distance - most : old_distance + most;
    }

    Vec3 position;
    position.RS_setAlong(target, direction, distance);
    RS_cameraSetPosition(this, &position);
}

// Sets up the camera that follows the AT-PT: where it is and what it looks at, both as seen from the walker, and how it moves.
void PLAYERcamManATPT::RS_initFollowCamera(CAMERAfollow *camera)
{
    Vec3 camera_offset;
    camera_offset.RS_set(0.0f, 5.5f, -8.0f);
    Vec3 target_offset;
    target_offset.RS_set(0.0f, 3.0f, 2.0f);
    TAGpoint controller;

    controller.RS_setTarget(object_handle, -1, camera_offset);
    controller.flags |= TAGpoint::FLAG_HAS_MATRIX;
    camera->RS_setController(controller);
    camera->follow_distance = RS_playerGetDistance();
    camera->follow_speed = camera->full_follow_speed = RS_metresPerSecond(50.0f);
    camera->orbits_oncoming_target = 1;

    controller.RS_setTarget(object_handle, -1, target_offset);
    camera->RS_setTarget(controller);
    camera->lens.fov = first_camera_fov + 3.0f;
}

// Sets up the camera that follows the AT-PT closely: where it is and what it looks at, both as seen from the walker, and how it moves.
void PLAYERcamManATPT::RS_initFollowCloseCamera(CAMERAfollow *camera)
{
    Vec3 camera_offset;
    static Vec3 target_offset = VEC3(0.0f, 6.0f, 0.0f);

    camera_offset.RS_set(0.0f, RS_quarterUnits(1.95f), RS_quarterUnits(-3.5f) * 2.0f * 0.4f);
    TAGpoint controller;

    controller.RS_setTarget(object_handle, -1, camera_offset);
    camera->RS_setController(controller);
    camera->follow_distance = RS_playerGetDistance();
    camera->follow_speed = camera->full_follow_speed = RS_metresPerSecond(40.0f);

    controller.RS_setTarget(object_handle, -1, target_offset);
    camera->RS_setTarget(controller);
}

// Sets up the camera that follows from far away: it goes after a place behind the walker and looks at one above it, at 40 km/h at most.
void PLAYERcamManATPT::RS_initFollowFarCamera(CAMERAfollow *camera)
{
    Vec3 camera_offset;
    Vec3 target_offset;

    camera_offset.RS_set(0.0f, RS_quarterUnits(3.5f), RS_quarterUnits(-15.0f) * 2.0f);
    target_offset.RS_set(0.0f, 6.0f + RS_quarterUnits(0.75f), 2.0f);
    TAGpoint controller;

    controller.RS_setTarget(object_handle, -1, camera_offset);
    camera->RS_setController(controller);
    camera->follow_distance = RS_playerGetDistance();
    camera->follow_speed = camera->full_follow_speed = RS_metresPerSecond(40.0f);

    controller.RS_setTarget(object_handle, -1, target_offset);
    camera->RS_setTarget(controller);
}

// Constructor of the player's AT-PT: the player, the aiming and the walker are one object.
OBJaTPTPlayer::OBJaTPTPlayer(int object_type)
    : PLAYERcraftATPT(this), PLAYERtaggedAiming(this), OBJaTPT(object_type)
{
}

// Sets up the player's AT-PT: the walker, the player, its laser and its homing rockets, and then the aiming. See OBJaTSTPlayer::RS_initCraft for the AT-ST's.
int OBJaTPTPlayer::RS_initCraft(int index)
{
    static const WPNPlayerLaser::PARABase laser_settings(&atpt_player_laser_level_damages, 300.0f, 6000.0f, 50.0f, 1.0f, 1000.0f, 3.62f,
                                                         0.03f, 0.08f, 1.0f, 2.5f, 0.9f, 0.95f);
    OBJaTPT &walker = *this;
    R3Object &object = *this;
    PLAYERaiming &aiming = *this;
    PLAYERcraft *craft = this;

    RS_atptInitForPlayer(&walker);
    craft->RS_setUpPlayer(index);
    object.tree_item = RS_collideAddObject(&object);
    RS_objectFindRooms(&object);

    laser = new WPNPlayerLaser(object, 4, -1, 0);
    RS_ownerSetWeaponSlot(this, 0, laser, 0);
    RS_playerLaserSetLevelSettings(laser, 0, atpt_player_laser_levels);
    RS_playerLaserSetTargetTypes(laser, &atpt_player_target_types);
    laser->RS_setLeadsTarget(1);

    WPNplayerLockingRocket *rocket = new WPNplayerLockingRocket(object, &atpt_player_locking_rocket_params, aiming);

    this->rocket = rocket;
    rocket->max_locks = 2;
    RS_ownerSetWeaponSlot(this, 1, this->rocket, 1);

    aiming.RS_start(TARGET_COMPUTER_WALKER);
    return 1;
}

// Makes the gun of the player's AT-PT, its head, which turns by itself.
void OBJaTPTPlayer::RS_createGuns()
{
    PLAYERcraft::RS_createGuns();

    PLAYERgunHandler *gun = new PLAYERgunHandler(this);

    gun->muzzle = 4;
    gun->RS_setLimits(RS_acos(0.9982f));
    gun->range = 900.0f;
    gun->turn_speed = 20.0f;
    gun->ahead_axis = 4;
    gun->target_types.RS_clear();
    gun->target_types.RS_add(GRP_AIMING_AID_TEAM_1);
    gun->is_flat = 0;
    RS_getGuns().RS_add(gun);
}

// Gives the parts of a player's AT-PT their first values, see PLAYER::RS_resetValues. He aims straight ahead.
void OBJaTPTPlayer::RS_resetValues(int flags, int reason)
{
    PLAYERcraft::RS_resetValues(flags, reason);
    if (flags & PLAYER_RESET_STATE) {
        const Vec3 &ahead = z_vector;

        look_angles.RS_setAll(0.0f);
        RS_directionTurnerStart(&turner, 80.0f, &ahead, &ahead);
        unk_b24[0] = 60.0f;
        unk_b24[1] = -40.0f;
        unk_b24[2] = 50.0f;
        unk_b24[3] = 0.5f;
        field_a84 = 0;
        field_a88 = 0;
        aim_place.RS_setAll(0.0f);
        aim = OBJaTPT::transform;
    }
}

// Changes what a player's AT-PT does, or its animation, by its speed and how fast it turns: it walks, turns where it stands, or stands. It only
// stops walking around the middle of the animation.
void OBJaTPTPlayer::RS_updateActorState(const Transform *transform)
{
    switch ((unsigned int)RS_getActorState()) {
    case ACTOR_STANDS:
        if (transform->speed >= RS_getConfig()->min_walking_speed)
            RS_changeActorState(ACTOR_WALKS, transform, 0);
        else if (!RS_isNearZero(RS_getTurn()->u.values[1]))
            RS_changeActorState(ACTOR_STATE_2, transform, 0);
        break;
    case ACTOR_STATE_2: // it turns
        if (transform->speed >= RS_getConfig()->min_walking_speed) {
            RS_changeActorState(ACTOR_WALKS, transform, 0);
        } else if (!RS_isNearZero(RS_getTurn()->u.values[1])) {
            if (RS_getTurn()->u.values[1] < 0.0f)
                RS_astPlay(*this, RS_getTurnBackAnimation(), RS_abs(RS_getTurn()->u.values[1] * 0.5f), 0);
            else
                RS_astPlay(*this, RS_getTurnAnimation(), RS_abs(RS_getTurn()->u.values[1] * 0.5f), 0);
        } else {
            RS_changeActorState(ACTOR_STANDS, transform, 0);
        }
        break;
    case ACTOR_WALKS:
        if (transform->speed < RS_getConfig()->min_walking_speed) {
            float part = RS_astGetProgress(this);

            if (part > 0.45f && part < 0.6f)
                RS_changeActorState(ACTOR_STANDS, transform, 0);
        } else {
            RS_astSetSpeed(*this, transform->speed, 3);
        }
        break;
    }
}

// The place and the direction of the gun of a player's AT-PT, from his cockpit or from the walker itself. His weapons fire from there, too.
void OBJaTPTPlayer::RS_selectMuzzles(int is_inside, Transform *result)
{
    if (is_inside) {
        RS_playerLaserSetSearchMuzzle(laser, 0, cockpit->handle);
        laser->RS_setMuzzleObject(cockpit->handle);
        RS_setWeaponMuzzle(cockpit->handle, 0);
        RS_modelGetNodeTransform(result, cockpit->model_handle, &cockpit->transform, 0);
    } else {
        RS_playerLaserSetSearchMuzzle(laser, 0, WObject::handle);
        laser->RS_setMuzzleObject(WObject::handle);
        RS_setWeaponMuzzle(WObject::handle, 0);
        RS_modelGetNodeTransform(result, model_handle, &transform, 0);
    }
}

// Turns its gun: what the model shows of it changes with the next frame.
inline void RS_setGunSide(OBJaTPT &walker, float angle)
{
    if (walker.gun_angles[0] != angle) {
        walker.gun_angles[0] = angle;
        walker.is_gun_turned = 1;
    }
}

inline void RS_setGunUp(OBJaTPT &walker, float angle)
{
    if (walker.gun_angles[1] != angle) {
        walker.gun_angles[1] = angle;
        walker.is_gun_turned = 1;
    }
}

// Where a player in an AT-PT aims, for one frame. Seen from outside he moves the crosshair over the screen, and the gun turns to the place under it.
// Seen from inside he turns the gun itself up and down, and the crosshair is 20 metres ahead of it.
void OBJaTPTPlayer::RS_updateSpecialControls(float seconds)
{
    float side = RS_readAxis(RS_getInput(), AXIS_STICK_X);
    float up = RS_readAxis(RS_getInput(), AXIS_STICK_Y);

    if (RS_getInput()->RS_getButton(BUTTON_SPECIAL) != 0.0f)
        RS_setSpeedFactor(1.5f);
    else
        RS_setSpeedFactor(1.0f);
    if (RS_getInput()->RS_getButtonAndAxis(BUTTON_SLOWER, AXIS_SLOWER) == 1.0f) {
        up = 0.0f;
        side = 0.0f;
    } else {
        RS_stickCorrectOctagon(&side, &up);
    }

    Transform gun;

    if (RS_getCameraManager()->RS_getActiveCamera() && !RS_getCameraManager()->RS_isBlending()) {
        RS_selectMuzzles(RS_isInCockpitView(), &gun);

        float speed = seconds * 1.5f;
        Vec3 movement;

        movement.u.values[0] = side * speed;
        movement.u.values[1] = up * speed;
        movement.u.values[2] = 0.0f;

        ViewCamera *camera = current_camera_manager->viewports[RS_getCameraManager()->viewport_index]->view_camera;
        Vec3 place;

        if (RS_getInput()->RS_getButtonAndAxis(BUTTON_SLOWER, AXIS_SLOWER) < 1.0f) {
            place.RS_setSum(aim_place, movement);
            place.u.values[0] = RS_clamp(place.u.values[0], -1.0f, 1.0f);
            place.u.values[1] = RS_clamp(place.u.values[1], -1.0f, 1.0f);
            place.u.values[2] = -camera->near_distance;
        } else {
            place = aim_place;
        }
        if (RS_getCameraManager()->RS_isInCockpitView())
            place.u.values[0] = 0.0f;
        aim_place = place;

        Vec3 start;
        Vec3 direction;

        RS_cameraUnproject(camera, &start, &aim_place, 0, 0);
        place.u.values[2] = -camera->far_distance;
        RS_cameraUnproject(camera, &direction, &place, 0, 0);
        direction.RS_setDifference(start, direction);
        RS_vec3Normalize(&direction);
        if (!RS_getCameraManager()->RS_isInCockpitView()) {
            // From where the line is nearest to him: what is between the camera and him does not count.
            Vec3 offset;

            offset.RS_setDifference(transform.position, start);
            start.RS_addScaled(direction, direction.RS_dot(offset));
        } else {
            start.RS_addScaled(direction, 100.0f);
        }

        OBJaTPT &walker = *this;

        RS_transformReset(&aim);
        aim.position = start;
        aim.rotation[2] = direction;
        aim.rotation[1] = camera->up[0];
        RS_transformStraighten(&aim);
        RS_setCrosshair(&aim.position);

        GroundHit hit;
        int type = GRP_DESTRUCTIBLE;
        int hidden_handle = WObject::handle;
        float distance = AIM_RANGE;

        if (RS_collideRay(&start, &direction, AIM_RANGE, 30, &hit, &type, 1, &hidden_handle, 1)) {
            distance = hit.fraction * distance;
            if (hit.kind == 0) {
                R3Object *object = RS_handleToObject(hit.object_handle);

                // UNUSED: nothing asks for the object after this.
                if (object && object->affiliation == affiliation)
                    object = 0;
            }
        }

        Vec3 target;

        target.RS_setAlong(start, direction, distance);
        for (unsigned int i = 0; i < RS_getGunCount(); i++) {
            RS_getGun(i)->RS_aimAlong(&direction);
            RS_getGun(i)->RS_turn(seconds, 0);
        }

        Vec3 angles = look_angles; // UNUSED: never read
        Vec3 radians = look_angles;

        radians.u.values[0] = RS_toRadians(radians.u.values[0]);
        radians.u.values[1] = RS_toRadians(radians.u.values[1]);
        if (RS_isInCockpitView())
            RS_aimNodeAtPlace(0, cockpit->model_handle, &cockpit->transform, &target, &radians.u.values[1], &radians.u.values[0], GUN_RADIANS(76.0f),
                              GUN_RADIANS(-76.0f), GUN_RADIANS(40.0f), GUN_RADIANS(-46.0f), GUN_RADIANS(140.0f), seconds, 0);
        else
            RS_aimNodeAtPlace(0, model_handle, &RS_getObjectConst()->transform, &target, &radians.u.values[1], &radians.u.values[0],
                              GUN_RADIANS(76.0f), GUN_RADIANS(-76.0f), GUN_RADIANS(40.0f), GUN_RADIANS(-46.0f), GUN_RADIANS(140.0f), seconds, 0);
        radians.u.values[0] = RS_toDegrees(radians.u.values[0]);
        radians.u.values[1] = RS_toDegrees(radians.u.values[1]);
        look_angles = radians;
        RS_setGunSide(walker, RS_toRadians(look_angles.u.values[1]));
        RS_setGunUp(walker, -RS_toRadians(look_angles.u.values[0]));
    } else {
        aim_place.RS_clear();
        look_angles.u.values[1] = 0.0f;
        look_angles.u.values[0] += up * seconds * 120.0f;
        RS_selectMuzzles(RS_isInCockpitView(), &gun);
        for (unsigned int i = 0; i < RS_getGunCount(); i++) {
            RS_getGun(i)->RS_aimAlong(&gun.rotation[2]);
            RS_getGun(i)->RS_turn(seconds, 0);
        }
        aim = gun;
        aim.position.RS_addScaled(aim.rotation[2], 20.0f);
        RS_setCrosshair(&aim.position);
    }
}

// The controls of a player in an AT-PT, for one frame. While he aims from outside the walker turns to the side that the crosshair is on, otherwise
// to where the stick points.
void OBJaTPTPlayer::RS_updateControls(float seconds)
{
    RS_getInput();
    RS_updateTargetingComputer();
    RS_updateSpecialControls(seconds);
    RS_updateWantedSpeed(seconds);
    if (RS_getInput()->RS_getButtonAndAxis(BUTTON_SLOWER, AXIS_SLOWER) < 1.0f && !RS_getCameraManager()->RS_isInCockpitView()) {
        float turn = -aim_place.u.values[0];

        // Not with the crosshair at the edge of the screen while the stick pushes it on.
        if (RS_isNearZero(RS_getInput()->RS_getAxisValue(AXIS_STICK_X)) || (RS_getInput()->RS_getAxisValue(AXIS_STICK_X) < 0.0f ? turn != -1.0f : turn != 1.0f)) {
            turn = RS_responseCurve(1, turn, TURN_DEAD_ZONE, 0.6f, 0);
            turn = turn * (RS_getConfigYawSpeed() * RS_getConfigAgility());
            RS_getWantedTurn()->RS_set(0.0f, turn, 0.0f);
        }
    } else {
        float side = -RS_getInput()->RS_getAxisValue(AXIS_STICK_X);
        float up = 0.0f;

        RS_stickCorrectOctagon(&side, &up);

        float turn = RS_responseCurve(1, side, TURN_DEAD_ZONE, 1.0f, 0);

        turn *= 1.5f * (RS_getConfigYawSpeed() * RS_getConfigAgility());
        RS_getWantedTurn()->RS_set(0.0f, turn, 0.0f);
    }
}

// Stops the walker while RS_updateIsStopped says so, else as for every player's walker.
void OBJaTPTPlayer::RS_updateWantedSpeed(float frame_time)
{
    if (PLAYERcraftATPT::RS_updateIsStopped()) {
        RS_setWantedSpeed(0.0f);
    } else {
        PLAYERcraftATPT::RS_updateWantedSpeed(frame_time);
        // UNUSED: nothing is done with the answers.
        if (RS_getInput()->RS_getButtonAndAxis(BUTTON_SLOWER, AXIS_SLOWER) > 0.1f) {
        } else if (RS_getInput()->RS_getButtonAndAxis(BUTTON_FASTER, AXIS_FASTER) > 0.1f) {
        }
    }
}

// A player's AT-PT is destroyed: it stops, falls and blows up, and his controller shakes.
void OBJaTPTPlayer::RS_destroy(const GroundHit *, Message *)
{
    if (RS_getDamageState() == DAMAGE_FALLS)
        RS_setDeathTimeLeft(RS_getDefaultDeathTime());
    RS_putOnGround(0, 0.0f);
    RS_setVelocity(zero_vector);
    RS_changeActorState(ACTOR_STANDS, &transform, 0);
    RS_setDamageState(DAMAGE_DESTROYED);
    RS_rumbleStart(rumble, RUMBLE_DESTROYED);
    player_flags |= PLAYER_FLAG_IS_HIDDEN;

    Vec3 place;
    GroundHit no_hit;
    Message message;

    RS_modelGetNodePosition(&place, model_handle, &transform, 7);
    no_hit.RS_setNoObject(place);
    message.RS_setHit(-1, 0, -1, 0, 0, 0, &no_hit);
    RS_eventPlayFromHitAtObject(this, &message, "VFX_atptKill");
    RS_eventPlayFromHitAtObject(this, &message, "player_atpt_xplo");

    for (unsigned int i = 0; i < RS_getForceCount(); i++) {
        if (RS_isForceOn(RS_getForces()[i]) && RS_getForces()[i].kind == 2)
            RS_getForces()[i].flags &= ~FORCE_IS_ON;
    }
}

PLAYERcraft *PLAYERcockpitATPT::RS_getCraftConst()
{
    return craft;
}

PLAYERcraft *PLAYERcockpitATPT::RS_getCraft()
{
    return craft;
}

int PLAYERcameraFollowATPT::RS_getDefaultPriority()
{
    return 2;
}

void PLAYERcameraFollowATPT::RS_resetPlayerFlags()
{
    player_flags = (PLAYER_CAMERA_SETS_OFFSET_CENTERING | (PLAYER_CAMERA_SETS_DISTANCE | PLAYER_CAMERA_SETS_SPEED | PLAYER_CAMERA_SETS_OFFSET
                                                  | PLAYER_CAMERA_SETS_TARGET_OFFSET));
}

PLAYER *PLAYERcamManATPT::RS_getPlayerConst()
{
    return craft;
}

PLAYER *PLAYERcamManATPT::RS_getPlayer()
{
    return craft;
}

void PLAYERcamManATPT::RS_setPlayer(PLAYER *player)
{
    craft = dynamic_cast<PLAYERcraftATPT *>(player);
}

// Only the camera behind him moves its controller.
int PLAYERcamManATPT::RS_hasControllerOffset(int kind)
{
    return kind == PLAYER_CAMERA_FOLLOW;
}

ActorState OBJaTPTPlayer::RS_getActorState()
{
    return walk_state;
}

Vec3 &OBJaTPTPlayer::RS_getGunAngles()
{
    return look_angles;
}

Vec3 &OBJaTPTPlayer::RS_getAimPlace()
{
    return aim_place;
}

PLAYERconfigEntryATPT::PLAYERconfigEntryATPT()
{
    RS_setDefaults();
}

PLAYERconfigEntryATPT::~PLAYERconfigEntryATPT()
{
}

void PLAYERcockpitATPT::RS_delete()
{
    RS_free();
    delete this;
}

// Sets up the cockpit of an AT-PT for its player: the parts of its model, and which of them its two guns move when they fire. Always returns 1.
int PLAYERcockpitATPT::RS_init(PLAYERcraft *player)
{
    node_names = &atpt_cockpit_parts;
    PLAYERcockpit::RS_init(player);
    recoil_parts[0] = 6;
    recoil_parts[1] = 7;
    return 1;
}

void PLAYERcockpitATPT::RS_setCraft(PLAYERcraft *player)
{
    craft = dynamic_cast<PLAYERcraftATPT *>(player);
}

void PLAYERcockpitATPT::RS_reset()
{
    PLAYERcockpit::RS_reset();
    second_gun_angle = 0.0f;
    first_gun_angle = 0.0f;
}

PLAYERcraftATPT::~PLAYERcraftATPT()
{
}

// Gives a player the cockpit of its craft, then hands the player to
// it.
void PLAYERcraftATPT::RS_createCockpit()
{
    PLAYERcockpitATPT *cockpit = new PLAYERcockpitATPT;

    cockpit->RS_init(this);
    this->cockpit = cockpit;
}

void PLAYERcraftATPT::RS_createCameraManager()
{
    camera_manager = new PLAYERcamManATPT;
    RS_getCameraManager()->RS_init(this);
}

void PLAYERcraftATPT::RS_resetSpeed(int kind)
{
    PLAYER::RS_resetSpeed(kind);
    is_stopped = 1;
}

// It is always put on the ground.
void PLAYERcraftATPT::RS_updateMovement(float seconds)
{
    PLAYERcraft::RS_updateMovement(seconds);
    RS_putOnGround(0, 0.0f);
}

int PLAYERcraftATPT::RS_getDeathKind(const Message *, int, Vec3 *)
{
    return 1;
}

PLAYERcameraFollowATPT::~PLAYERcameraFollowATPT()
{
    RS_vegetationSetNearTreeDistances(0.0f, 0.0f);
}

// Sets up the camera that follows a player's AT-PT: the shared version, then its own values. It only avoids walls without PLAYERS_ATST_CAMERA_STAYS.
void PLAYERcameraFollowATPT::RS_reset()
{
    PLAYERcameraFollow::RS_reset();
    RS_setRemovesRoll(1);
    follow_mode = FOLLOW_CONTROLLER;
    unk_13e8.RS_clear();
    tilt_angles.RS_clear();
    RS_vegetationSetNearTreeDistances(10.0f, 16.0f);
    if (player_manager->flags & PLAYERS_ATST_CAMERA_STAYS)
        avoids_walls = 0;
    else
        avoids_walls = 1;
}

// Does not take the angles, but clears its own.
void PLAYERcameraFollowATPT::RS_setTargetAngles(const Vec3 *)
{
    unk_13e8.RS_clear();
}

PLAYERcamManATPT::PLAYERcamManATPT()
{
}

PLAYERcamManATPT::~PLAYERcamManATPT()
{
}

// Resets the camera of a player's AT-PT: the shared version, then look_angles.
void PLAYERcamManATPT::RS_reset()
{
    PLAYERcameraManager::RS_reset();
    look_angles.RS_clear();
}

void PLAYERcamManATPT::RS_initCockpitCamera(CAMERAfollow *camera)
{
    TAGpoint controller;

    controller.RS_setTarget(cockpit->handle, 8, zero_vector);
    camera->RS_setController(controller);
    camera->follow_distance = 0.0f;

    controller.RS_setTarget(cockpit->handle, -1, zero_vector);
    camera->RS_setTarget(controller);
}

PLAYERcamera *PLAYERcamManATPT::RS_createFollowCamera()
{
    PLAYERcameraFollowATPT *camera = new PLAYERcameraFollowATPT;

    RS_cameraGiveId(camera);
    camera->RS_init();
    camera->player_handle = object_handle;
    RS_initFollowCamera(camera);
    return camera;
}

// How far he looks around in the cockpit, or for the other cameras how far he has turned his gun.
Vec3 *PLAYERcamManATPT::RS_getLookAngles()
{
    Vec3 *result;

    if (active_kind == PLAYER_CAMERA_COCKPIT) {
        if (!cockpit)
            return 0;
        result = &(look_angles = cockpit->look);
    } else {
        OBJaTPTPlayer *player = dynamic_cast<OBJaTPTPlayer *>(craft);

        result = &(look_angles = player->RS_getGunAngles());
    }
    return result;
}

OBJaTPTPlayer *OBJaTPTPlayer::RS_create(int type)
{
    return new OBJaTPTPlayer(type);
}

// Removes a player's AT-ST or AT-PT: the player's things, the walker's things, then the weapons and the player himself.
void OBJaTPTPlayer::RS_delete()
{
    PLAYERcraft *craft = this;

    craft->RS_free();
    OBJaTPT::RS_free();
    craft->RS_freeModel();
    delete laser;
    delete rocket;
    delete this;
}

// Finds the animation of the object of a player's AT-PT, then resets the one of the walker.
void OBJaTPTPlayer::RS_initAnimation()
{
    PLAYER::RS_initAnimation();
    RS_astStartPlaying(*this);
}

void OBJaTPTPlayer::RS_freeAnimation()
{
    PLAYER::RS_freeAnimation();
}

// Gives a player's AT-PT its first values: it stands.
void OBJaTPTPlayer::RS_resetActorState(int kind)
{
    RS_changeActorState(ACTOR_STANDS, 0, 16);
}

// Turns the engine sound of a player's AT-PT off. When it is turned on nothing plays yet: only inside is it heard, see RS_atptSetInsideView.
void OBJaTPTPlayer::RS_setSoundOn(int is_on)
{
    if (is_on)
        is_inside = 0;
    else if (is_inside)
        RS_eventTurnOffAtObject(*this, "player_atpt_engine_int");
}

extern "C" {

void RS_atptPlayWeaponSound(OBJaTPTPlayer *player, int weapon, void *sound_object)
{
    if (player->RS_isInCockpitView()) {
        if (weapon == 0)
            RS_eventPlayAtPlace(sound_object, "player_atpt_laser_int");
        else
            RS_eventPlayAtPlace(sound_object, "player_atpt_missile_int");
    } else {
        if (weapon == 0)
            RS_eventPlayAtPlace(sound_object, "player_atpt_laser_ext");
        else
            RS_eventPlayAtPlace(sound_object, "player_atpt_missile_ext");
    }
}

}

// The sound of a foot of a player's AT-PT when it is put down: on the ground or in water. See OBJaTSTbase::RS_playFootSound for other AT-PTs.
void OBJaTPTPlayer::RS_playFootSound(int foot, int is_in_water, int is_down)
{
    if (is_down) {
        Transform place;

        RS_modelGetNodeTransform(&place, model_handle, &transform, atpt_foot_nodes[foot]);
        switch (is_in_water) {
        case 0:
            RS_eventPlayAtPlace(&place, "player_atpt_footstep");
            break;
        case 1:
            RS_eventPlayAtPlace(&place, "player_atpt_footstep_water");
            break;
        }
    }
}

// The player's view changes between inside and outside of an AT-PT: its engine is only heard inside.
void OBJaTPTPlayer::RS_setInsideView(int is_inside)
{
    PLAYER::RS_setInsideView(is_inside);
    OBJwalker::is_inside = is_inside;
    if (is_inside)
        RS_eventTurnOnAtObject(*this, "player_atpt_engine_int");
    else
        RS_eventTurnOffAtObject(*this, "player_atpt_engine_int");
}

extern "C" {

void fn_7F47CC48(OBJaTPTPlayer *player, float *value_a, float *value_b)
{
    if (player->RS_isInCockpitView()) {
        *value_a = 0.1f;
        *value_b = 0.2f;
    } else {
        *value_a = 0.0f;
        *value_b = 0.0f;
    }
}

}

// Changes what a player's AT-PT does and starts the animation for it: it stands, or it walks as fast as it moves.
void OBJaTPTPlayer::RS_changeActorState(ActorState state, const Transform *transform, int play_flags)
{
    if (state == RS_getActorState())
        return;
    walk_state = state;
    switch (RS_getActorState()) {
    case ACTOR_STANDS:
        RS_astPlay(*this, 2, 1.0f, play_flags);
        break;
    case ACTOR_WALKS:
        RS_astPlay(*this, 1, transform ? transform->speed : OBJaTPT::transform.speed, play_flags | 3);
        break;
    }
}

void OBJaTPTPlayer::RS_updateGuns(float)
{
}

// Updates a player's AT-PT for one frame: the walker, the player, then the aiming.
void OBJaTPTPlayer::RS_update()
{
    OBJaTPT &walker = *this;

    walker.OBJaTPT::RS_update();
    RS_updatePlayer(frame_seconds);
    RS_aimingUpdateTarget(*this);
}

void OBJaTPTPlayer::RS_applyVelocity()
{
    RS_moveByVelocity(1, frame_seconds);
}

void OBJaTPTPlayer::RS_draw(int mode)
{
    if (RS_isVisible()) {
        OBJaTPTbase &walker = *this;

        walker.OBJaTPTbase::RS_draw(mode);
    }
}

int OBJaTPTPlayer::RS_handleMessage(Message *message)
{
    RS_playerHandleMessage(message, 0, 0);
}

// He can start again after his AT-PT was destroyed: only does what it does for all players.
void OBJaTPTPlayer::RS_endDeath()
{
    PLAYER::RS_endDeath();
}
