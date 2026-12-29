// The classes OBJaTSTPlayer, PLAYERconfigEntryATST, PLAYERcockpitATST, PLAYERcraftATST, PLAYERcameraFollowATST and more.

class type_info;
#pragma implementation "OBJaTSTPlayer"
#pragma implementation "PLAYERconfigEntryATST"
#pragma implementation "PLAYERcockpitATST"
#pragma implementation "PLAYERcraftATST"
#pragma implementation "PLAYERcameraFollowATST"
#pragma implementation "PLAYERcamManATST"

#include "animation/curve.h"
#include "audio/events.h"
#include "camera/camera.h"
#include "camera/camera_follow_actor.h"
#include "camera/player_camera.h"
#include "characters/character.h"
#include "characters/leg_ik.h"
#include "collision/clsn.h"
#include "globals.h"
#include "graphics/view.h"
#include "hud/hud.h"
#include "hud/target_computer.h"
#include "math/angle.h"
#include "math/vector.h"
#include "math_asm.h"
#include "models/model.h"
#include "objects/object.h"
#include "objects/object_table.h"
#include "physics/physics.h"
#include "player/input.h"
#include "player/mml_misc.h"
#include "player/player.h"
#include "player/player_config.h"
#include "player_craft/cockpit.h"
#include "player_craft/craft_config.h"
#include "player_craft/gun_handler.h"
#include "player_craft/player_walker.h"
#include "tiles/tile_map.h"
#include "vegetation/vegetation.h"
#include "weapons/weapon.h"

enum {
    COCKPIT_HEAD_NODE = 12, // of the cockpit's model
    WALKER_HEAD_NODE = 16 // of the walker's: the same place
};

extern const WPNPlayerLaser::LevelDamages atst_player_laser_level_damages; // the same for every craft
extern const WPNPlayerLaser::PARABase *const atst_player_laser_levels[4]; // all four are the settings below
extern const int atst_player_target_types;
extern const LockingRocketParams atst_player_locking_rocket_params;
extern const char *const atst_player_animation_names[7]; // its animations, "grnd_atst_ai_stand" and so on
extern const NodeNames atst_cockpit_parts;
extern const FootTimes atst_player_foot_times[];

// Sets every value of the settings of the AT-ST: first the general defaults of all craft, then its name and its own
// numbers. At the end it reads what the registry has for it.
void PLAYERconfigEntryATST::RS_setDefaults()
{
    PLAYERconfigEntryCraft::RS_setDefaults();

    RS_gsysStrncpy(name, "atst", sizeof(name));
    name[sizeof(name) - 1] = 0;

    walks = 1;
    min_speed = 0.0f;
    max_speed = speed_scale * 4.5f;
    idle_speed = 0.0f;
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
    recharges_shields = 1;
    has_droid = 0;
    heal_time = 100.0f;
    track_count = 2;
    health = RS_craftHealth(500.0f);
    auto_roll_speed = 3.0f;
    cam_dist = 1.0f;
    look_around_pitch_min = -40.0f;
    look_around_pitch_max = 40.0f;
    look_around_turn_min = -40.0f;
    look_around_turn_max = 40.0f;
    unk_a4 = unk_a0 = 100.0f;
    tight_turn_yaw_scale = tight_turn_roll_scale = 2.2f;
    co_friction = -0.2f;
    co_reflectance = 0.0f;

    RS_loadSettings();
}

// Puts the cockpit of an AT-ST where the walker's head is, for one frame. It follows the walker's body: the axes turn after it slowly, and so
// does the place. Its own model then turns up and down with the gun.
void PLAYERcockpitATST::RS_moveToCraft()
{
    Transform last = this->transform;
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
    RS_transformStraightenClean(&place);
    RS_changeTransform() = place;

    float speed = RS_abs(RS_toDegrees(RS_acos(last.rotation[2].RS_dot(RS_getCraft()->RS_getTransform()->rotation[2])))) * 0.2f;
    Transform &transform = RS_changeTransform();
    const Transform *now = RS_getCraft()->RS_getTransform();

    transform.rotation[2] = now->rotation[2];
    transform.rotation[0] = now->rotation[0];
    transform.rotation[1] = now->rotation[1];
    speed *= 0.5f;
    RS_transformTurnLike(&RS_changeTransform(), &place, retrace_seconds * RS_toRadians(15.0f) * speed);

    OBJaTSTPlayer *player = dynamic_cast<OBJaTSTPlayer *>(RS_getCraft());

    // UNUSED: nothing is done with the answer.
    fn_8003E6EC(last.rotation[2].RS_dot(RS_seeTransform().rotation[2]), 1.0f, 0.00005f);

    Vec3 smooth;
    Vec3 target;

    target.RS_setBehind(RS_getCraft()->RS_getTransform()->position, RS_getCraft()->RS_getTransform()->rotation[2], 0.8f);
    smooth.u.values[0] = RS_lerp(place.position.u.values[0], target.u.values[0], 0.9f);
    smooth.u.values[1] = RS_lerp(place.position.u.values[1], target.u.values[1], 0.9f);
    smooth.u.values[2] = RS_lerp(place.position.u.values[2], target.u.values[2], 0.9f);
    RS_changeTransform().position.u.values[0] = smooth.u.values[0];
    RS_changeTransform().position.u.values[2] = smooth.u.values[2];

    Matrix34 matrix;
    Matrix34 turned;

    RS_modelGetNodeTransform(&head, model_handle, &RS_seeTransform(), COCKPIT_HEAD_NODE);
    Mtx43ToMtxScaled(&head, head_matrix);
    RS_mtxInverse(to_head, head_matrix);
    Mtx43ToMtxScaled(&RS_seeTransform(), matrix);
    PSMTXConcat(turned, matrix, to_head);
    RS_mtxRotX(turned, -player->RS_getGunAngles().u.values[0]);
    PSMTXConcat(matrix, head_matrix, turned);
    RS_transformFromMtx(&RS_changeTransform(), matrix);
}

// Turns the gun in its model when the walker's has turned, then updates the model. Only while RS_isInCockpitView of the player's camera manager is
// true.
void PLAYERcockpitATST::RS_updateParts()
{
    if (RS_getCraft()->RS_getCameraManager()->RS_isInCockpitView()) {
        SIMAhandler &handler = *this;
        float shown_angle = second_gun_angle;

        if (shown_angle != RS_getCraft()->RS_getGun(0)->second_angle) {
            second_gun_angle = RS_getCraft()->RS_getGun(0)->second_angle;
            RS_simaSetPart(handler, 7, RS_toRadians(RS_getCraft()->RS_getGun(0)->second_angle));
        }
        shown_angle = first_gun_angle;
        if (shown_angle != RS_getCraft()->RS_getGun(0)->first_angle) {
            first_gun_angle = RS_getCraft()->RS_getGun(0)->first_angle;
            RS_simaSetPart(handler, 8, RS_toRadians(RS_getCraft()->RS_getGun(0)->first_angle));
        }
        RS_simaUpdateModel(handler);
    }
}

// Sets up the AT-ST's controls: those of every craft, but it does not lean over, and the left trigger does nothing when it is pressed to its end. The
// main stick counts the other way, and the special button works for as long as it is down.
void PLAYERcraftATST::RS_initControls()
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
int PLAYERcraftATST::RS_updateIsStopped()
{
    if (RS_getInput()->RS_getButtonAndAxis(BUTTON_SLOWER, AXIS_SLOWER) == 1.0f)
        is_stopped = 1;
    else if (is_stopped && RS_getInput()->RS_getButtonAndAxis(BUTTON_FASTER, AXIS_FASTER) > 0.1f)
        is_stopped = 0;
    return is_stopped;
}

// How fast the player's AT-ST should walk: forwards by the right trigger, up to its highest speed, or backwards by the left one, up to its lowest.
// Without either it goes over to its idle speed. While it is stopped (RS_updateIsStopped) it is 0.
void PLAYERcraftATST::RS_updateWantedSpeed(float frame_time)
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

// The player's walker (AT-ST) moves, for one frame: its speed changes slowly towards the one that he wants, and then it goes as far as its animation
// does. way: is added to that. An object that others can stand on is told that the walker stands on it (only the AT-ST).
void PLAYERcraftATST::RS_move(float seconds, const Vec3 *way)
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
    if (RS_getGround()->is_found) {
        R3Object *object = RS_handleToObject(RS_getGround()->object_handle);

        if (object) {
            StandOnBase *base = dynamic_cast<StandOnBase *>(object);

            if (base)
                base->RS_addObject(RS_getObject()->handle, &RS_getTransform()->position);
        }
    }
    RS_setVelocityAndSpeed(now.velocity, now.speed);
}

// How much damage he takes when he runs into something: that of step 2 of his health if he hits it straight on, going over to step 0 the more he only
// touches it. Nothing at the usual speed: he has to be more than twice as fast as he can walk.
float PLAYERcraftATST::RS_getCollisionDamage(const Vec3 &direction, const GroundHit *hit)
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

CAMERA *PLAYERcameraFollowATST::RS_clone()
{
    PLAYERcameraFollowATST *copy = new PLAYERcameraFollowATST(*this);

    RS_cameraGiveId(copy);
    RS_cameraRegister(copy);
    copy->RS_onCloned();
    return copy;
}

// The camera behind the player's AT-ST tilts up and down with the second angle of the walker, faster when it has to come back from the other side.
void PLAYERcameraFollowATST::RS_setControllerOffset(const Vec3 *)
{
    OBJaTSTPlayer *player = dynamic_cast<OBJaTSTPlayer *>(RS_handleResolve(player_handle));
    float speed = RS_responseCurve(RESPONSE_SQUARE, -player->RS_getAimPlace().u.values[1], 0.15f, 1.0f, 0);

    if ((speed < 0.0f ? -1.0f : 1.0f) != (tilt_angles.u.values[0] < 0.0f ? -1.0f : 1.0f)) {
        float limit = tilt_angles.u.values[0] > 0.0f ? 20.0f : -5.0f;

        if (!RS_isNearZero(limit))
            speed *= RS_abs(tilt_angles.u.values[0] / limit) * 2.0f + 1.0f;
    }

    float change = speed * 20.0f; // in degrees per second

    tilt_angles.u.values[0] += frame_seconds * change;
    tilt_angles.u.values[0] = RS_clamp(tilt_angles.u.values[0], -5.0f, 20.0f);
    RS_mtxFromRotX(controller.offset_matrix, tilt_angles.u.values[0]);
}

// The camera behind the player's AT-ST, for one frame. If something is between the walker and the camera, the camera moves in front of it, also if
// that will be so in half a second. While nothing is in the way, the distance changes by at most 10 units per second.
void PLAYERcameraFollowATST::RS_update(float frame_time)
{
    Vec3 old_target = controller.base_transform.position;
    old_target.u.values[1] = controller.RS_getTransform().position.u.values[1];
    Vec3 old_position = transform.position;
    float old_distance = RS_distance(old_target, old_position);

    PLAYERcamera::RS_update(frame_time);
    if (!avoids_walls)
        return;

    OBJaTSTPlayer *player = dynamic_cast<OBJaTSTPlayer *>(RS_handleResolve(player_handle)); // UNUSED: never read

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

// Sets up the camera that follows the AT-ST: where it is and what it looks at, both as seen from the walker, and how it moves.
void PLAYERcamManATST::RS_initFollowCamera(CAMERAfollow *camera)
{
    Vec3 camera_offset;
    camera_offset.RS_set(0.0f, 10.0f, -10.0f);
    RS_rotateAroundAxisDeg(camera_offset, camera_offset, x_vector, -10.0f);
    Vec3 target_offset;
    target_offset.RS_set(0.0f, 5.0f, 2.0f);
    TAGpoint controller;

    controller.RS_setTarget(object_handle, -1, camera_offset);
    controller.flags |= TAGpoint::FLAG_HAS_MATRIX;
    camera->RS_setController(controller);
    camera->follow_distance = RS_playerGetDistance();
    camera->follow_speed = camera->full_follow_speed = RS_metresPerSecond(50.0f);

    controller.RS_setTarget(object_handle, -1, target_offset);
    camera->RS_setTarget(controller);
    camera->lens.fov = first_camera_fov + 3.0f;
}

// Sets up the camera that follows the AT-ST closely: where it is and what it looks at, both as seen from the walker, and how it moves.
void PLAYERcamManATST::RS_initFollowCloseCamera(CAMERAfollow *camera)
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
void PLAYERcamManATST::RS_initFollowFarCamera(CAMERAfollow *camera)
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

// Sets up the player's AT-ST: the walker, the player, its laser and its homing rockets, and then the aiming and its legs.
int OBJaTSTPlayer::RS_initCraft(int index)
{
    static const WPNPlayerLaser::PARABase laser_settings(&atst_player_laser_level_damages, 300.0f, 6000.0f, 50.0f, 1.0f, 1000.0f, 3.62f,
                                                         0.025f, 0.13f, 1.0f, 2.5f, 0.9f, 0.95f);
    OBJaTST &walker = *this;
    R3Object &object = *this;
    PLAYERaiming &aiming = *this;
    PLAYERcraft *craft = this;

    walker.affiliation = player_manager->RS_getSide(index);
    RS_atstInitAnimated(&walker, atst_player_animation_names, 7, "ATSTPLY");
    craft->RS_setUpPlayer(index);
    object.tree_item = RS_collideAddObject(&object);
    RS_objectFindRooms(&object);

    laser = new WPNPlayerLaser(object, 0, -1, 0);
    RS_ownerSetWeaponSlot(this, 0, laser, 0);
    RS_playerLaserSetLevelSettings(laser, 0, atst_player_laser_levels);
    RS_playerLaserSetTargetTypes(laser, &atst_player_target_types);
    laser->RS_setLeadsTarget(1);

    rocket = new WPNplayerLockingRocket(object, &atst_player_locking_rocket_params, aiming);
    RS_ownerSetWeaponSlot(this, 1, rocket, 1);

    aiming.RS_start(TARGET_COMPUTER_WALKER);
    RS_hintsShowMove(&hints_switch, craft->player);

    LegIK &legs = *this;

    legs.RS_setLegModel(1);
    legs.last_height = transform.position.u.values[1];
    feet_crush = 1;
    return 1;
}

// Makes the gun of the player's AT-ST, its head, which turns by itself.
void OBJaTSTPlayer::RS_createGuns()
{
    PLAYERcraft::RS_createGuns();

    PLAYERgunHandler *gun = new PLAYERgunHandler(this);

    gun->muzzle = 0;
    gun->RS_setLimits(RS_acos(0.9982f));
    gun->range = 900.0f;
    gun->turn_speed = 20.0f;
    gun->ahead_axis = 4;
    gun->target_types.RS_clear();
    gun->target_types.RS_add(GRP_AIMING_AID_TEAM_1);
    gun->is_flat = 0;
    RS_getGuns().RS_add(gun);
}

// Gives the player in an AT-ST his first values: with PLAYER_RESET_STATE the gun points forward again, and how it turns is set.
void OBJaTSTPlayer::RS_resetValues(int flags, int kind)
{
    PLAYERcraft::RS_resetValues(flags, kind);
    if (flags & PLAYER_RESET_STATE) {
        const Vec3 &forward = z_vector;

        aim.angles.RS_clear();
        RS_directionTurnerStart(&aim.turner, 80.0f, &forward, &forward);
        max_heading = 60.0f;
        min_pitch = -40.0f;
        max_pitch = 50.0f;
        unk_b5c = 0.5f;
        unk_ab0 = 0;
        unk_ab4 = 0;
        aim_place.RS_clear();
        RS_resetParts();
        aim_transform = transform;
        has_node_callback = 0;
        filter.RS_reset();
        filter.times[0] = 0.01f;
        filter.times[1] = 0.1f;
        filter.times[2] = 0.2f;
        filter.times[3] = 1.5f;
        filter.times[4] = 2.0f;
        filter.times[5] = 5.0f;
    }
}

// Changes what the player's AT-ST does by its speed: it walks, turns on the spot (ACTOR_JUMPS here) or stands.
void OBJaTSTPlayer::RS_updateActorState(const Transform *transform)
{
    switch ((unsigned int)RS_getActorState()) {
    case ACTOR_STANDS:
        if (transform->speed >= RS_getConfig()->min_walking_speed)
            RS_changeActorState(ACTOR_WALKS, transform, 0);
        else if (!RS_isNearZero(RS_getTurn()->u.values[1]))
            RS_changeActorState(ACTOR_JUMPS, transform, 0);
        break;
    case ACTOR_JUMPS:
        if (transform->speed >= RS_getConfig()->min_walking_speed) {
            RS_changeActorState(ACTOR_WALKS, transform, 0);
        } else if (!RS_isNearZero(RS_getTurn()->u.values[1])) {
            if (RS_getTurn()->u.values[1] < 0.0f)
                RS_astPlay(*this, RS_getTurnBackAnimation(), RS_maxPlain(0.2f, RS_abs(RS_getTurn()->u.values[1] * 0.5f)), 0);
            else
                RS_astPlay(*this, RS_getTurnAnimation(), RS_maxPlain(0.2f, RS_abs(RS_getTurn()->u.values[1] * 0.5f)), 0);
        } else {
            RS_changeActorState(ACTOR_STANDS, transform, 0);
        }
        break;
    case ACTOR_WALKS:
        if (transform->speed < RS_getConfig()->min_walking_speed) {
            AstHandler &animation = *this;
            float progress = RS_astGetProgress(&animation);

            if (progress > 0.45f && progress < 0.6f)
                RS_changeActorState(ACTOR_STANDS, transform, 0);
        } else {
            RS_astSetSpeed(*this, transform->speed, 3);
        }
        break;
    case ACTOR_STATE_2:
    case ACTOR_CLIMBS:
        break;
    }
}

// The weapons of the player's AT-ST shoot from the cockpit's model from now on, or from the walker's. result: gets where the first node of that is.
void OBJaTSTPlayer::RS_selectMuzzles(int is_inside, Transform *result)
{
    if (is_inside) {
        RS_playerLaserSetSearchMuzzle(laser, 0, cockpit->R3Object::handle);
        laser->RS_setMuzzleObject(cockpit->R3Object::handle);
        RS_setWeaponMuzzle(cockpit->R3Object::handle, 0);
        RS_getGun(0)->ship = cockpit;
        RS_getGun(0)->model_handle = cockpit->model_handle;
        RS_modelGetNodeTransform(result, cockpit->model_handle, &cockpit->transform, 0);
    } else {
        OBJaTST &walker = *this;

        RS_playerLaserSetSearchMuzzle(laser, 0, walker.R3Object::handle);
        laser->RS_setMuzzleObject(walker.R3Object::handle);
        RS_setWeaponMuzzle(walker.R3Object::handle, 0);
        RS_getGun(0)->ship = &walker;
        RS_getGun(0)->model_handle = model_handle;
        RS_modelGetNodeTransform(result, model_handle, &walker.transform, 0);
    }
}

// Aims its gun. In the cockpit the stick moves a mark in the picture, and the gun turns to what is there; otherwise the head turns like the gun,
// which follows the walker.
void OBJaTSTPlayer::RS_updateSpecialControls(float seconds)
{
    float x = RS_getStickX();
    float y = RS_getStickY();

    if (RS_getInput()->RS_getButton(BUTTON_SPECIAL) != 0.0f)
        RS_setSpeedFactor(1.5f);
    else
        RS_setSpeedFactor(1.0f);
    if (RS_getInput()->RS_getButtonAndAxis(BUTTON_SLOWER, AXIS_SLOWER) == 1.0f)
        x = y = 0.0f;
    else
        RS_stickCorrectOctagon(&x, &y);

    Transform muzzle;

    if (RS_getCameraManager()->RS_getActiveCamera() && !RS_getCameraManager()->RS_isInCockpitView() && !RS_getCameraManager()->RS_isBlending()) {
        RS_selectMuzzles(RS_isInCockpitView(), &muzzle);

        Vec3 way;

        way.u.values[0] = x * seconds;
        way.u.values[1] = y * seconds;
        way.u.values[2] = 0.0f;

        ViewCamera *camera = current_camera_manager->viewports[RS_getCameraManager()->viewport_index]->view_camera;
        Vec3 mark; // a place in the picture

        if (RS_getInput()->RS_getButtonAndAxis(BUTTON_SLOWER, AXIS_SLOWER) < 1.0f && !RS_getCameraManager()->RS_isInCockpitView()) {
            mark.RS_setSum(aim_place, way);
            mark.u.values[0] = RS_clamp(mark.u.values[0], -1.0f, 1.0f);
            mark.u.values[1] = RS_clamp(mark.u.values[1], -1.0f, 1.0f);
            mark.u.values[2] = -camera->near_distance;
        } else {
            mark = aim_place;
        }
        aim_place = mark;

        Vec3 start;
        Vec3 direction;
        Vec3 end;

        RS_cameraUnproject(camera, &start, &aim_place, 0, 0);
        mark.u.values[2] = -camera->far_distance;
        RS_cameraUnproject(camera, &direction, &mark, 0, 0);
        direction.RS_setDifference(start, direction);
        RS_vec3Normalize(&direction);
        if (!RS_getCameraManager()->RS_isInCockpitView()) {
            end.RS_setDifference(transform.position, start);
            start.RS_addScaled(direction, direction.RS_dot(end));
        }

        OBJaTST &walker = *this;

        RS_transformReset(&aim_transform);
        aim_transform.position = start;
        aim_transform.rotation[2] = direction;
        aim_transform.rotation[1] = camera->up[0];
        RS_transformStraighten(&aim_transform);
        RS_setCrosshair(&aim_transform.position);

        float distance = 80.0f;
        int types[1] = {GRP_DESTRUCTIBLE};
        int hidden_handles[1] = {WObject::handle};
        GroundHit hit;

        if (RS_collideRay(&start, &direction, distance, 30, &hit, types, 1, hidden_handles, 1)) {
            distance *= hit.fraction;
            if (hit.kind == 0) {
                R3Object *object = RS_handleToObject(hit.object_handle);

                // UNUSED: nothing asks for the object after this.
                if (object && object->affiliation == affiliation)
                    object = 0;
            }
        }
        end.RS_setAlong(start, direction, distance);

        for (unsigned int i = 0; i < RS_getGunCount(); i++) {
            RS_getGun(i)->RS_aimAlong(&direction);
            RS_getGun(i)->RS_turn(seconds, 0);
        }

        Vec3 angles = aim.angles; // UNUSED: never read
        Vec3 radians = aim.angles;

        radians.u.values[0] = RS_toRadians(radians.u.values[0]);
        radians.u.values[1] = RS_toRadians(radians.u.values[1]);
        RS_aimNodeAtPlace(0, model_handle, &RS_getObjectConst()->transform, &end, &radians.u.values[1], &radians.u.values[0], 1.3264502f, -1.3264502f,
            0.6981317f, -0.80285144f, 2.0943952f, seconds, 0);
        radians.u.values[0] *= 57.29578f;
        radians.u.values[1] *= 57.29578f;
        aim.angles = radians;
        RS_atstTurnHead(&walker, RS_toRadians(aim.angles.u.values[1]), RS_toRadians(aim.angles.u.values[0]));
    } else {
        OBJaTST &walker = *this;

        aim_place.RS_clear();
        aim.angles.u.values[1] = 0.0f;
        aim.angles.u.values[0] += y * seconds * 120.0f;
        aim.angles.u.values[1] = RS_clamp(aim.angles.u.values[1], RS_toDegrees(-1.3264502f), RS_toDegrees(1.3264502f));
        aim.angles.u.values[0] = RS_clamp(aim.angles.u.values[0], RS_toDegrees(-0.80285144f), RS_toDegrees(0.6981317f));
        RS_atstTurnHead(&walker, RS_toRadians(aim.angles.u.values[1]), RS_toRadians(aim.angles.u.values[0]));

        RS_selectMuzzles(RS_isInCockpitView(), &muzzle);
        for (unsigned int i = 0; i < RS_getGunCount(); i++) {
            RS_getGun(i)->RS_aimAlong(&muzzle.rotation[2]);
            RS_getGun(i)->RS_turn(seconds, 0);
        }
        aim_transform = muzzle;
        aim_transform.position.RS_addScaledBy(aim_transform.rotation[2], 20.0f);
        RS_setCrosshair(&aim_transform.position);
    }
}

// After its gun is aimed it works out how fast the walker turns to the side. In the cockpit the mark in the picture decides that (aim_place),
// otherwise the stick does.
void OBJaTSTPlayer::RS_updateControls(float seconds)
{
    RS_getInput(); // UNUSED: nothing is done with the controls here
    RS_updateTargetingComputer();
    RS_updateSpecialControls(seconds);
    RS_updateWantedSpeed(seconds);
    if (RS_getInput()->RS_getButtonAndAxis(BUTTON_SLOWER, AXIS_SLOWER) < 1.0f && !RS_getCameraManager()->RS_isInCockpitView()) {
        float turn = -aim_place.u.values[0];

        // Not while the mark is at the edge on the side that the stick points to.
        if (RS_isNearZero(RS_getAxisValue(AXIS_STICK_X)) || turn != (RS_getAxisValue(AXIS_STICK_X) < 0.0f ? -1.0f : 1.0f)) {
            turn = RS_responseCurve(RESPONSE_SQUARE, turn, 0.1f, 1.0f, 0);

            float scale = RS_getConfig()->yaw_speed;

            scale *= RS_getConfig()->agility;
            turn *= scale;
            RS_getWantedTurn()->RS_set(0.0f, turn, 0.0f);
        }
    } else {
        float x = -RS_getAxisValue(AXIS_STICK_X);
        float y = 0.0f;

        RS_stickCorrectOctagon(&x, &y);

        float turn = RS_responseCurve(RESPONSE_SQUARE, x, 0.1f, 1.0f, 0);
        float scale = RS_getConfig()->yaw_speed;

        scale *= RS_getConfig()->agility;
        turn *= 1.4f * scale;
        RS_getWantedTurn()->RS_set(0.0f, turn, 0.0f);
    }
}

// Stops the walker while RS_updateIsStopped says so, else as for every player's walker.
void OBJaTSTPlayer::RS_updateWantedSpeed(float frame_time)
{
    if (PLAYERcraftATST::RS_updateIsStopped()) {
        RS_setWantedSpeed(0.0f);
    } else {
        PLAYERcraftATST::RS_updateWantedSpeed(frame_time);
        // UNUSED: nothing is done with the answers.
        if (RS_getInput()->RS_getButtonAndAxis(BUTTON_SLOWER, AXIS_SLOWER) > 0.1f) {
        } else if (RS_getInput()->RS_getButtonAndAxis(BUTTON_FASTER, AXIS_FASTER) > 0.1f) {
        }
    }
}

// Updates the player's AT-ST for one frame: its aiming, the walker, the player and then its legs, which reach for the ground.
void OBJaTSTPlayer::RS_update()
{
    OBJaTST &walker = *this;
    LegIK &legs = *this;
    float result;

    RS_aimingUpdateTarget(*this);
    walker.OBJaTST::RS_update();
    walker.RS_changeTransform().position.u.values[1] -= legs.height_offset;
    RS_updatePlayer(frame_seconds);

    int kind = RS_getLegAnimationKind();
    const FootTimes *times = RS_getFootTimes();
    float height = RS_getGround()->height;

    legs.RS_update(*this, &walker.RS_changeTransform(), model_handle, kind, &result, times, height);
}

// The player's AT-ST is destroyed: it falls over, and its head explodes, unless a rolling log did it (WEAPON_ID_ROLLING_LOG). Then it takes away the
// forces that pull it down.
void OBJaTSTPlayer::RS_destroy(const GroundHit *, Message *message)
{
    if (RS_getDamageState() == DAMAGE_FALLS)
        RS_setDeathTimeLeft(RS_getDefaultDeathTime());
    RS_putOnGround(0, 0.0f);
    RS_setVelocity(zero_vector);
    RS_setDamageState(DAMAGE_DESTROYED);
    RS_rumbleStart(rumble, RUMBLE_DESTROYED);
    has_node_callback = 0;
    if (!message || message->weapon != WEAPON_ID_ROLLING_LOG) {
        OBJaTST &walker = *this;
        Vec3 position;
        GroundHit hit;
        Message explosion;

        RS_changeActorState(ACTOR_STATE_2, &walker.transform, 0);
        RS_modelGetNodePosition(&position, model_handle, &walker.transform, 15);
        hit.RS_setNoObject(position);
        explosion.RS_setHit(-1, 0, -1, 0, 0, 0, &hit);
        RS_eventPlayFromHitAtObject(&walker, &explosion, "VFX_atstheadBlowUp");
        RS_atstHideHead(&walker);
        has_node_callback = 1;
    } else {
        RS_changeActorState(ACTOR_CLIMBS, &transform, 0);
    }
    for (unsigned int i = 0; i < RS_getForceCount(); i++) {
        if (RS_getForces()[i].RS_hasFlag(FORCE_IS_ON) && RS_getForces()[i].kind == FORCE_KIND_FALL)
            RS_getForces()[i].RS_clearFlag(FORCE_IS_ON);
    }
}

PLAYERcraft *PLAYERcockpitATST::RS_getCraftConst()
{
    return craft;
}

PLAYERcraft *PLAYERcockpitATST::RS_getCraft()
{
    return craft;
}

int PLAYERcameraFollowATST::RS_getDefaultPriority()
{
    return 2;
}

void PLAYERcameraFollowATST::RS_resetPlayerFlags()
{
    player_flags = (PLAYER_CAMERA_SETS_OFFSET_CENTERING | (PLAYER_CAMERA_SETS_DISTANCE | PLAYER_CAMERA_SETS_SPEED | PLAYER_CAMERA_SETS_OFFSET
                                                  | PLAYER_CAMERA_SETS_TARGET_OFFSET));
}

PLAYER *PLAYERcamManATST::RS_getPlayerConst()
{
    return craft;
}

PLAYER *PLAYERcamManATST::RS_getPlayer()
{
    return craft;
}

void PLAYERcamManATST::RS_setPlayer(PLAYER *player)
{
    craft = dynamic_cast<PLAYERcraftATST *>(player);
}

// Only the camera that follows him moves its controller and its target.
int PLAYERcamManATST::RS_hasControllerOffset(int kind)
{
    return kind == PLAYER_CAMERA_FOLLOW;
}

// What a player's AT-ST does.
ActorState OBJaTSTPlayer::RS_getActorState()
{
    return walk_state;
}

// How far a player has turned the gun of his AT-ST, in degrees.
Vec3 &OBJaTSTPlayer::RS_getGunAngles()
{
    return aim.angles;
}

Vec3 &OBJaTSTPlayer::RS_getAimPlace()
{
    return aim_place;
}

PLAYERconfigEntryATST::PLAYERconfigEntryATST()
{
    RS_setDefaults();
}

PLAYERconfigEntryATST::~PLAYERconfigEntryATST()
{
}

void PLAYERcockpitATST::RS_delete()
{
    RS_free();
    delete this;
}

int PLAYERcockpitATST::RS_init(PLAYERcraft *player)
{
    node_names = &atst_cockpit_parts;
    PLAYERcockpit::RS_init(player);
    panel_displays[0] = 3;
    panel_displays[1] = 2;
    panel_displays[2] = 1;
    panel_displays[3] = 0;
    return 1;
}

void PLAYERcockpitATST::RS_setCraft(PLAYERcraft *player)
{
    craft = dynamic_cast<PLAYERcraftATST *>(player);
}

void PLAYERcockpitATST::RS_reset()
{
    PLAYERcockpit::RS_reset();
    second_gun_angle = 0.0f;
    first_gun_angle = 0.0f;
}

PLAYERcraftATST::~PLAYERcraftATST()
{
}

void PLAYERcraftATST::RS_createCockpit()
{
    PLAYERcockpitATST *cockpit = new PLAYERcockpitATST;

    cockpit->RS_init(this);
    this->cockpit = cockpit;
}

// Gives the player's AT-ST its camera manager, then hands the player to it.
void PLAYERcraftATST::RS_createCameraManager()
{
    camera_manager = new PLAYERcamManATST;
    RS_getCameraManager()->RS_init(this);
}

// The shared version, then it is switched on.
void PLAYERcraftATST::RS_resetSpeed(int kind)
{
    PLAYER::RS_resetSpeed(kind);
    is_stopped = 1;
}

// It is always put on the ground, and does not move any more while it falls.
void PLAYERcraftATST::RS_updateMovement(float seconds)
{
    if (RS_playerStateGet(&player_state) != PLAYER_FALLS)
        PLAYERcraft::RS_updateMovement(seconds);
    RS_putOnGround(0, 0.0f);
}

// What happens when an AT-ST of a player has no health left: it is destroyed at once.
int PLAYERcraftATST::RS_getDeathKind(const Message *, int, Vec3 *)
{
    return 1;
}

PLAYERcameraFollowATST::~PLAYERcameraFollowATST()
{
    RS_vegetationSetNearTreeDistances(0.0f, 0.0f);
}

// Starts it. Its angles are 0 again, and it keeps in front of walls unless PLAYERS_ATST_CAMERA_STAYS is set.
void PLAYERcameraFollowATST::RS_reset()
{
    PLAYERcameraFollow::RS_reset();
    RS_setRemovesRoll(1);
    follow_mode = FOLLOW_CONTROLLER;
    unk_13ec.RS_clear();
    tilt_angles.RS_clear();
    RS_vegetationSetNearTreeDistances(10.0f, 16.0f);
    if (player_manager->flags & PLAYERS_ATST_CAMERA_STAYS)
        avoids_walls = 0;
    else
        avoids_walls = 1;
}

// Does not take the angles, but clears its own.
void PLAYERcameraFollowATST::RS_setTargetAngles(const Vec3 *)
{
    unk_13ec.RS_clear();
}

PLAYERcamManATST::PLAYERcamManATST()
{
}

PLAYERcamManATST::~PLAYERcamManATST()
{
}

// Resets the camera of a player's AT-ST: the shared version, then look_angles.
void PLAYERcamManATST::RS_reset()
{
    PLAYERcameraManager::RS_reset();
    look_angles.RS_clear();
}

void PLAYERcamManATST::RS_initCockpitCamera(CAMERAfollow *camera)
{
    TAGpoint controller;

    controller.RS_setTarget(cockpit->handle, 11, zero_vector);
    camera->RS_setController(controller);
    camera->follow_distance = 0.0f;

    controller.RS_setTarget(cockpit->handle, -1, zero_vector);
    camera->RS_setTarget(controller);
}

PLAYERcamera *PLAYERcamManATST::RS_createFollowCamera()
{
    PLAYERcameraFollowATST *camera = new PLAYERcameraFollowATST;

    RS_cameraGiveId(camera);
    camera->RS_init();
    camera->player_handle = object_handle;
    RS_initFollowCamera(camera);
    return camera;
}

// How far he looks around in the cockpit, or for the other cameras how far he has turned his gun.
Vec3 *PLAYERcamManATST::RS_getLookAngles()
{
    Vec3 *result;

    if (active_kind == PLAYER_CAMERA_COCKPIT) {
        if (!cockpit)
            return 0;
        result = &(look_angles = cockpit->look);
    } else {
        OBJaTSTPlayer *player = dynamic_cast<OBJaTSTPlayer *>(craft);

        result = &(look_angles = player->RS_getGunAngles());
    }
    return result;
}

OBJaTSTPlayer *OBJaTSTPlayer::RS_create(int type)
{
    return new OBJaTSTPlayer(type);
}

// Removes a player's AT-ST or AT-PT: the player's things, the walker's things, then the weapons and the player himself.
void OBJaTSTPlayer::RS_delete()
{
    PLAYERcraft *craft = this;

    craft->RS_free();
    OBJaTST::RS_free();
    craft->RS_freeModel();
    delete laser;
    delete rocket;
    delete this;
}

// Finds the animation of a player's AT-ST and starts to play it.
void OBJaTSTPlayer::RS_initAnimation()
{
    PLAYER::RS_initAnimation();
    RS_astStartPlaying(*this);
}

// Only the shared version.
void OBJaTSTPlayer::RS_freeAnimation()
{
    PLAYER::RS_freeAnimation();
}

// Gives a player's AT-ST its first values: it stands.
void OBJaTSTPlayer::RS_resetActorState(int)
{
    RS_changeActorState(ACTOR_STANDS, 0, 16);
}

// The sound of a walker firing: its laser (weapon 0) or its other weapon.
void OBJaTSTPlayer::RS_playWeaponSound(int weapon, void *sound_object, int)
{
    if (weapon == 0)
        RS_eventPlayAtPlace(sound_object, "player_atst_laser");
    else
        RS_eventPlayAtPlace(sound_object, "player_atst_missile");
}

// The sound of a foot of a player's AT-ST when it is put down. See OBJaTSTbase::RS_playFootSound for other AT-STs.
void OBJaTSTPlayer::RS_playFootSound(int foot, int, int is_down)
{
    if (is_down) {
        Transform place;

        RS_modelGetNodeTransform(&place, model_handle, &transform, atst_foot_nodes[foot]);
        RS_eventPlayAtPlace(&place, "player_atst_footstep");
    }
}

// Changes what the player's AT-ST does and starts the animation for it. transform: it walks at the speed of this one; 0: at its own.
void OBJaTSTPlayer::RS_changeActorState(ActorState state, const Transform *transform, int flags)
{
    if (state != RS_getActorState()) {
        walk_state = state;
        switch ((unsigned int)RS_getActorState()) {
        case ACTOR_STANDS:
            RS_astPlay(*this, 2, 1.0f, flags);
            break;
        case ACTOR_WALKS:
            RS_astPlay(*this, 1, transform ? transform->speed : this->transform.speed, flags | 3);
            break;
        case ACTOR_STATE_2:
            RS_astPlay(*this, 3, 1.0f, 0);
            break;
        case ACTOR_CLIMBS:
            RS_astPlay(*this, 8, 0.8f, 0);
            break;
        }
    }
}

// Turns the head of a player's AT-ST like his gun, which turns by itself (see PLAYERgunHandler).
void OBJaTSTPlayer::RS_updateGuns(float)
{
    OBJaTST &walker = *this;
    float first_angle = RS_toRadians(RS_getGun(0)->first_angle);

    if (walker.gun_angles[1] != first_angle) {
        walker.gun_angles[1] = first_angle;
        walker.is_gun_turned = 1;
    }

    float second_angle = RS_toRadians(RS_getGun(0)->second_angle);

    if (walker.gun_angles[0] != second_angle) {
        walker.gun_angles[0] = second_angle;
        walker.is_gun_turned = 1;
    }
}

int OBJaTSTPlayer::RS_getLegAnimationKind()
{
    return 0;
}

void OBJaTSTPlayer::RS_applyVelocity()
{
    RS_moveByVelocity(1, frame_seconds);
}

void OBJaTSTPlayer::RS_draw(int mode)
{
    if (RS_isVisible()) {
        OBJwalker &walker = *this;

        walker.OBJwalker::RS_draw(mode);
    }
}

// When the feet of a player's AT-ST are on the ground, for its legs.
const FootTimes *OBJaTSTPlayer::RS_getFootTimes()
{
    return atst_player_foot_times;
}

// A hit of the walker by a small laser (WEAPON_ID_SMALL_LASER) only shows, but does no harm to the player.
int OBJaTSTPlayer::RS_handleMessage(Message *message)
{
    if (message->type == MESSAGE_LASER_HIT && message->weapon == WEAPON_ID_SMALL_LASER) {
        RS_getObject()->RS_showHit(message);
        return -1;
    }
    return RS_playerHandleMessage(message, 0, 0);
}

// Its model no longer calls a function for each node (RS_atstHideHead). Then as for all craft.
void OBJaTSTPlayer::RS_endDeath()
{
    if (has_node_callback) {
        RS_modelInstanceSetNodeCallback(model_handle, 1, 0, 0, 0);
        has_node_callback = 0;
    }
    PLAYER::RS_endDeath();
}
