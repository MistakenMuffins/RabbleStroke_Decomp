// The classes OBJlandSpeederPlayer, PLAYERconfigEntryLandSpeeder, PLAYERcockpitLandSpeeder, PLAYERcraftLandSpeeder, PLAYERcameraFollowLandSpeeder and more.

class type_info;
#pragma implementation "OBJlandSpeederPlayer"
#pragma implementation "PLAYERconfigEntryLandSpeeder"
#pragma implementation "PLAYERcockpitLandSpeeder"
#pragma implementation "PLAYERcraftLandSpeeder"
#pragma implementation "PLAYERcameraFollowLandSpeeder"
#pragma implementation "PLAYERcamManLandSpeeder"

#include "audio/events.h"
#include "camera/camera.h"
#include "camera/camera_follow_actor.h"
#include "camera/player_camera.h"
#include "globals.h"
#include "math_asm.h"
#include "objects/object.h"
#include "player/player.h"
#include "player/player_config.h"
#include "player/player_kinds.h"
#include "player_craft/cockpit.h"
#include "player_craft/craft_config.h"

extern const NodeNames landspeeder_cockpit_parts;

// Sets every value of the settings of the land speeder: first the general defaults of all craft, then its name and its own numbers. At the end it reads
// what the registry has for it.
void PLAYERconfigEntryLandSpeeder::RS_setDefaults()
{
    PLAYERconfigEntryCraft::RS_setDefaults();

    RS_setConfigName(this, "landspeeder");

    float lowest_speed = 30.0f;
    float unk_14 = 60.0f;
    float highest_speed = 90.0f;
    min_speed = speed_scale * lowest_speed;
    idle_speed = speed_scale * unk_14;
    max_speed = speed_scale * highest_speed;
    accel = max_speed / 10.0f;
    max_accel = accel / 3.0f;
    brake_rate = -max_speed / 10.0f;
    max_brake_rate = brake_rate / 3.0f;
    idle_accel = -brake_rate;
    yaw_speed = 60.0f;
    pitch_speed = 15.0f;
    min_pitch = -5.0f;
    max_pitch = 5.0f;
    roll_speed = 15.0f;
    min_roll = -20.0f;
    max_roll = 20.0f;
    agility = 1.1f;
    roll_agility = 1.5f;
    has_droid = 0;
    heal_time = 100.0f;
    track_count = 1;
    health = RS_craftHealth(150.0f);
    auto_roll_speed = 2.0f;
    cam_dist = 10.0f;
    look_around_pitch_min = -40.0f;
    look_around_pitch_max = 40.0f;
    look_around_turn_min = -30.0f;
    look_around_turn_max = 30.0f;
    unk_a4 = unk_a0 = 100.0f;
    tight_turn_yaw_scale = tight_turn_roll_scale = 1.2f;
    hovers = 1;
    keeps_to_ground = 1;
    hover_ceiling = 20.0f;
    hover_ceiling_soft = 6.0f;
    hover_height = 11.0f;
    hover_speed_blend_scale = 32.0f;
    hover_k_damping = 15.0f;
    hover_gravity = -40.0f;
    hover_push_down_time = 1.0f;
    avoids_ground = 1;
    ground_range_part = 4.0f;
    hover_ceiling_extra = 10.0f;
    co_friction = -0.2f;
    co_reflectance = 0.0f;
    max_ramming_damage = 100.0f;
    fatal_object_collision_angle = 1.0f;
    collision_object_upper_damage = 2;
    slides = 1;
    has_boost = 1;
    boost_time = 1.5f;
    boost_recharge_time = 5.0f;
    boost_speed_scale = 0.5f;
    boost_agility_scale = 0.75f;

    RS_loadSettings();
}

// Sets up the controls of a player's land speeder: as for other craft, but it does not lean over, and has no second weapon and no targeting computer.
void PLAYERcraftLandSpeeder::RS_initControls()
{
    PLAYERcraft::RS_initControls();
    RS_getInput()->button_masks[BUTTON_SPIN] = 0;
    RS_getInput()->RS_setMask(BUTTON_SECOND_WEAPON, 0);
    RS_getInput()->axis_indices[AXIS_C_STICK_Y] = INPUT_NO_AXIS;
    RS_getInput()->axis_indices[AXIS_C_STICK_X] = INPUT_NO_AXIS;
    RS_getInput()->RS_setMask(BUTTON_TARGETING, 0);
}

// The height of the ceiling for a player's land speeder: so far above the ground, or above itself where there is none.
float PLAYERcraftLandSpeeder::RS_getCeilingHeight()
{
    if (!RS_getGroundConst()->is_found)
        return RS_getTransform()->position.u.values[1] + RS_getHoverCeiling(0.0f);
    return RS_getGroundConst()->smooth_height + RS_getHoverCeiling(0.0f);
}

// How much room a player's land speeder has left below the greatest height that it can hover at: 1 enough, 0 none. Without ground 0.
float PLAYERcraftLandSpeeder::RS_getHoverRoom()
{
    float room = 0.0f;

    if (!RS_getGroundConst()->is_found)
        return room;
    return RS_clamp((RS_getHoverCeiling(0.0f) - RS_getGroundConst()->smooth_distance) / RS_getCraftConfigConst()->hover_ceiling_soft, 0.0f, 1.0f);
}

// How fast a player's Jedi starfighter can go and turn, for one frame. While it speeds up, 0 to 0.5 of the time it gets faster, 1 to 2 slower again.
void PLAYERcraftJSF::RS_updateSpeedFactors(float seconds)
{
    RS_setSpeedFactor(1.0f);
    RS_setSpeedupProgress(RS_getSpeedupTime() / RS_getCraftConfig()->boost_time);
    if (RS_getSpeedupProgress() > 1.0f) {
        if (RS_getSpeedupProgress() < 2.0f)
            RS_setSpeedFactor(RS_getBoostSpeedScale() * (1.0f - (RS_getSpeedupProgress() - 1.0f)) + 1.0f);
        else
            RS_setSpeedFactor(1.0f);
        RS_setAgility(RS_getConfigAgility());
    } else {
        float scale;

        if (RS_getSpeedupProgress() < 0.5f) {
            float part = RS_getSpeedupProgress() * 2.0f;

            scale = RS_lerp(0.0f, RS_getBoostSpeedScale(), part) + 1.0f;
        } else {
            scale = RS_getBoostSpeedScale() + 1.0f;
        }
        RS_setSpeedFactor(scale);
        RS_setAgility(RS_getConfigAgility() * RS_getBoostAgilityScale());
    }
    RS_setSpeedupTime(RS_getSpeedupTime() + seconds);
}

// The autopilot of a player's land speeder, for one frame: what all craft do. Higher above the ground than it can hover, its nose goes down more
// and more.
void PLAYERcraftLandSpeeder::RS_updateAutopilot(float seconds)
{
    PLAYERcraft::RS_updateAutopilot(seconds);
    if (!RS_getGround()->is_found || RS_getGroundDistance() < RS_getCraftConfig()->hover_ceiling) {
        high_time = 0.0f;
    } else {
        high_time += seconds;

        float part = RS_clamp(high_time * 0.5f, 0.0f, 1.0f);

        if (RS_getAngles()->u.values[0] < 60.0f)
            level_turn.u.values[0] += part * 60.0f;
    }
}

CAMERA *PLAYERcameraFollowLandSpeeder::RS_clone()
{
    PLAYERcameraFollowLandSpeeder *copy = new PLAYERcameraFollowLandSpeeder(*this);

    RS_cameraGiveId(copy);
    RS_cameraRegister(copy);
    copy->RS_onCloned();
    return copy;
}

// Moves the camera's value distance_factor towards the one that belongs to the player's speed, by at most a step for this frame.
void PLAYERcameraFollowLandSpeeder::RS_updateDistanceFactor(float frame_time)
{
    float value = distance_factor;
    float highest = RS_getMaxDistanceFactor();
    float lowest = RS_getMinDistanceFactor();

    R3Object *target = RS_handleToObject(player_handle);
    if (!target)
        return;

    PLAYER *player = dynamic_cast<PLAYER *>(target);
    float speed = fn_8003E69C(player->RS_getTransform()->speed);
    float low_speed = player->RS_getCraftConfigConst()->min_speed;
    float high_speed = player->RS_getCraftConfigConst()->max_speed;
    float ratio = RS_clamp((speed - low_speed) / (high_speed - player->RS_getCraftConfigConst()->min_speed), 0.0f, 1.4f);

    float wanted = (int)(RS_lerp(lowest, highest, ratio) * 100.0f) * 0.01f;
    if (wanted < value) {
        value -= RS_getDistanceFactorFall() * frame_time;
        if (value < wanted)
            value = wanted;
    } else if (wanted > value) {
        value += RS_getDistanceFactorRise() * frame_time;
        if (value > wanted)
            value = wanted;
    }
    distance_factor = value;
}

// Always 2: how fast he goes is worked out, and then replaced by 1.
float PLAYERcamManLandSpeeder::RS_getSpeedFactor()
{
    Transform *transform = RS_getPlayer()->RS_getTransform();
    float lowest = RS_getPlayer()->RS_getCraftConfig()->min_speed;
    float highest = RS_getPlayer()->RS_getCraftConfig()->max_speed;
    float ratio = (transform->speed - lowest) / (highest - RS_getPlayer()->RS_getCraftConfig()->min_speed);
    ratio = 1.0f;
    return ratio + 1.0f;
}

// Sets up the camera that follows the land speeder: where it is and what it looks at, both as seen from the car, and how it moves.
void PLAYERcamManLandSpeeder::RS_initFollowCamera(CAMERAfollow *camera_base)
{
    PLAYERcamera *camera = static_cast<PLAYERcamera *>(camera_base);
    static Vec3 camera_offset = VEC3(0.0f, 2.1f, 0.0f);
    static Vec3 target_offset = VEC3(0.0f, 1.0f, 10.0f);

    TAGpoint controller;

    controller.RS_setTarget(object_handle, -1, camera_offset);
    camera->RS_setController(controller);
    camera->follow_distance = RS_playerGetDistance();

    controller.RS_setTarget(object_handle, -1, target_offset);
    camera->RS_setTarget(controller);
    camera->follow_distance = RS_playerGetDistance();
    camera->follow_speed = camera->full_follow_speed = 150.0f;
    camera->turn_part = 0.065f;
    camera->follows_target_way = 1;
    camera->RS_setShortensSteepOffset(1);
    camera->follow_mode = FOLLOW_BEHIND;
}

void PLAYERcamManLandSpeeder::RS_initFollowCloseCamera(CAMERAfollow *camera)
{
    Vec3 offset;
    offset.RS_set(0.0f, 1.5f, RS_quarterUnits(-1.5f));
    TAGpoint part;

    part.RS_setTarget(object_handle, -1, offset);
    camera->RS_setController(part);
    camera->follow_distance = RS_playerGetDistance();
    camera->follow_speed = camera->full_follow_speed = 273.0f;
    part.RS_setTarget(object_handle, -1, zero_vector);
    camera->RS_setTarget(part);
}

// Sets up the camera that follows from far away: the places that it goes after and looks at, and how fast it turns.
void PLAYERcamManLandSpeeder::RS_initFollowFarCamera(CAMERAfollow *camera_base)
{
    PLAYERcamera *camera = static_cast<PLAYERcamera *>(camera_base);
    Vec3 first;
    first.RS_set(0.0f, RS_quarterUnits(2.25f), -25.0f);
    Vec3 second;
    second.RS_set(0.0f, RS_quarterUnits(0.75f), RS_quarterUnits(0.15f));
    TAGpoint part;

    part.RS_setTarget(object_handle, -1, first);
    camera->RS_setController(part);
    camera->follow_distance = RS_playerGetDistance();
    camera->follow_speed = camera->full_follow_speed = 117.0f;
    part.RS_setTarget(object_handle, -1, second);
    camera->RS_setTarget(part);
    camera->turn_part = 0.065f;
}

OBJlandSpeederPlayer::OBJlandSpeederPlayer(int object_type) : PLAYERcraftLandSpeeder(this), OBJlandSpeeder(object_type)
{
}

// Updates a player's land speeder for one frame: the rider, the part of its model that turns when he steers, the speeder itself, then the
// player.
void OBJlandSpeederPlayer::RS_update()
{
    if (rider)
        rider->RS_updatePlace(frame_seconds);

    float steering = RS_getInput()->RS_getAxisValue(AXIS_STICK_X);
    OBJlandSpeeder &speeder = *this;

    RS_landspeederTurnSteeringWheel(speeder, -steering);
    speeder.OBJlandSpeeder::RS_update();
    RS_updatePlayer(frame_seconds);
}

PLAYERcraft *PLAYERcockpitLandSpeeder::RS_getCraftConst()
{
    return craft;
}

PLAYERcraft *PLAYERcockpitLandSpeeder::RS_getCraft()
{
    return craft;
}

// Whether a player's land speeder turns its nose away from the ground by itself when it hovers too low: not while it speeds up.
int PLAYERcraftLandSpeeder::RS_avoidsGround()
{
    if (RS_getSpeedupProgress() >= 1.0f)
        return RS_getCraftConfigConst()->avoids_ground;
    return 0;
}

int PLAYERcameraFollowLandSpeeder::RS_getDefaultPriority()
{
    return 2;
}

void PLAYERcameraFollowLandSpeeder::RS_resetPlayerFlags()
{
    player_flags = (PLAYER_CAMERA_SETS_OFFSET_CENTERING | (PLAYER_CAMERA_SETS_DISTANCE | PLAYER_CAMERA_SETS_SPEED | PLAYER_CAMERA_SETS_OFFSET
                                                  | PLAYER_CAMERA_SETS_TARGET_OFFSET));
}

float PLAYERcameraFollowLandSpeeder::RS_getMinDistanceFactor()
{
    return own_min_distance_factor;
}

void PLAYERcameraFollowLandSpeeder::RS_setMinDistanceFactor(float value)
{
    own_min_distance_factor = value;
}

float PLAYERcameraFollowLandSpeeder::RS_getMaxDistanceFactor()
{
    return own_max_distance_factor;
}

void PLAYERcameraFollowLandSpeeder::RS_setMaxDistanceFactor(float value)
{
    own_max_distance_factor = value;
}

float PLAYERcameraFollowLandSpeeder::RS_getDistanceFactorRise()
{
    return own_distance_factor_rise;
}

void PLAYERcameraFollowLandSpeeder::RS_setDistanceFactorRise(float value)
{
    own_distance_factor_rise = value;
}

float PLAYERcameraFollowLandSpeeder::RS_getDistanceFactorFall()
{
    return own_distance_factor_fall;
}

void PLAYERcameraFollowLandSpeeder::RS_setDistanceFactorFall(float value)
{
    own_distance_factor_fall = value;
}

PLAYER *PLAYERcamManLandSpeeder::RS_getPlayerConst()
{
    return craft;
}

PLAYER *PLAYERcamManLandSpeeder::RS_getPlayer()
{
    return craft;
}

void PLAYERcamManLandSpeeder::RS_setPlayer(PLAYER *player)
{
    craft = dynamic_cast<PLAYERcraftLandSpeeder *>(player);
}

float PLAYERcamManLandSpeeder::RS_getSpeedupProgress()
{
    if (!craft)
        return 1.0f;
    return craft->RS_getSpeedupProgress();
}

PLAYERconfigEntryLandSpeeder::PLAYERconfigEntryLandSpeeder()
{
    RS_setDefaults();
}

PLAYERconfigEntryLandSpeeder::~PLAYERconfigEntryLandSpeeder()
{
}

void PLAYERcockpitLandSpeeder::RS_delete()
{
    RS_free();
    delete this;
}

int PLAYERcockpitLandSpeeder::RS_init(PLAYERcraft *player)
{
    node_names = &landspeeder_cockpit_parts;
    PLAYERcockpit::RS_init(player);
    panel_displays[0] = 3;
    panel_displays[1] = 0;
    panel_displays[2] = 2;
    panel_displays[3] = 1;
    return 1;
}

void PLAYERcockpitLandSpeeder::RS_setCraft(PLAYERcraft *player)
{
    craft = dynamic_cast<PLAYERcraftLandSpeeder *>(player);
}

void PLAYERcockpitLandSpeeder::RS_reset()
{
    PLAYERcockpit::RS_reset();
}

PLAYERcraftLandSpeeder::~PLAYERcraftLandSpeeder()
{
}

void PLAYERcraftLandSpeeder::RS_createCockpit()
{
    PLAYERcockpitLandSpeeder *cockpit = new PLAYERcockpitLandSpeeder;

    cockpit->RS_init(this);
    this->cockpit = cockpit;
}

void PLAYERcraftLandSpeeder::RS_createCameraManager()
{
    camera_manager = new PLAYERcamManLandSpeeder;
    RS_getCameraManager()->RS_init(this);
}

PLAYERclsnHandler *PLAYERcraftLandSpeeder::RS_createClsnHandler()
{
    return new PLAYERclsnHandlerSpeeder(0);
}

// Makes what finds out where a player's land speeder ends up when it hits something: only does what it does for all craft.
void PLAYERcraftLandSpeeder::RS_initClsnHandler()
{
    PLAYERcraft::RS_initClsnHandler();
}

void PLAYERcraftLandSpeeder::RS_resetValues(int flags, int reason)
{
    PLAYERcraft::RS_resetValues(flags, reason);
    if (flags & PLAYER_RESET_STATE)
        high_time = 0.0f;
}

// How much something that a player's land speeder flies into counts for its damage: for the ground of the landscape all if it is steep, else almost
// nothing. The rest as for other craft.
float PLAYERcraftLandSpeeder::RS_getCollisionDamageScale(const GroundHit *hit)
{
    if (hit->kind == HIT_KIND_LANDSCAPE) {
        if (hit->normal.u.values[1] < 0.5f)
            return 1.0f;
        return 0.01f;
    }
    return PLAYERcraft::RS_getCollisionDamageScale(hit);
}

int PLAYERcraftLandSpeeder::RS_handleCollision(const Vec3 &direction, const GroundHit *hit, int is_fatal)
{
    return PLAYERcraft::RS_handleCollision(direction, hit, is_fatal);
}

void PLAYERcraftLandSpeeder::RS_updateSpecialControls(float)
{
    if (RS_getSpeedupTime() >= RS_getCraftConfig()->boost_recharge_time && RS_isSpecialButtonPressed())
        RS_startSpeedup();
}

// Up to which angle a player's land speeder is destroyed when it flies into something, as for other craft.
float PLAYERcraftLandSpeeder::RS_getFatalCollisionAngle(const GroundHit *hit)
{
    if (RS_hitIsObject(hit))
        return RS_getCraftConfigConst()->fatal_object_collision_angle;
    return RS_getCraftConfigConst()->fatal_collision_angle;
}

// How fast a player's land speeder goes and where to, for one frame: only does what it does for all craft.
float PLAYERcraftLandSpeeder::RS_getNewVelocity(float seconds, const Transform *transform, Vec3 *velocity)
{
    return PLAYERcraft::RS_getNewVelocity(seconds, transform, velocity);
}

// What his forces do to a player's land speeder. While the first half of a speed-up lasts, its nose does not come up by itself.
int PLAYERcraftLandSpeeder::RS_applyForces(float seconds, Vec3 *way, Quaternion *rotation)
{
    int result = PLAYERcraft::RS_applyForces(seconds, way, rotation);

    if (RS_getSpeedupProgress() < 0.5f)
        player_flags &= ~PLAYER_FLAG_FOLLOWS_GROUND;
    return result;
}

// Sets up the camera that follows a player's land speeder: the shared version, then its own values.
void PLAYERcameraFollowLandSpeeder::RS_reset()
{
    PLAYERcameraFollow::RS_reset();
    follow_mode = FOLLOW_CHASE;
    RS_setMinDistanceFactor(0.8f);
    RS_setMaxDistanceFactor(1.2f);
    RS_setDistanceFactorRise(0.5f);
    RS_setDistanceFactorFall(0.5f);
    is_time_smoothed = 0;
    distance_factor = 1.0f;
}

void PLAYERcameraFollowLandSpeeder::RS_update(float seconds)
{
    RS_updateDistanceFactor(seconds);
    PLAYERcamera::RS_update(seconds);
}

PLAYERcamManLandSpeeder::PLAYERcamManLandSpeeder()
{
}

PLAYERcamManLandSpeeder::~PLAYERcamManLandSpeeder()
{
}

void PLAYERcamManLandSpeeder::RS_init(PLAYER *player)
{
    PLAYERcameraManager::RS_init(player);
    RS_setZoomEffectOn(1);
}

float PLAYERcamManLandSpeeder::RS_playerGetDistance()
{
    return distance;
}

void PLAYERcamManLandSpeeder::RS_initCockpitCamera(CAMERAfollow *camera)
{
    TAGpoint controller;

    controller.RS_setTarget(cockpit->handle, 0, zero_vector);
    camera->RS_setController(controller);
    camera->follow_distance = 0.0f;

    controller.RS_setTarget(cockpit->handle, -1, zero_vector);
    camera->RS_setTarget(controller);
}

PLAYERcamera *PLAYERcamManLandSpeeder::RS_createFollowCamera()
{
    PLAYERcameraFollowLandSpeeder *camera = new PLAYERcameraFollowLandSpeeder;

    RS_cameraGiveId(camera);
    camera->RS_init();
    camera->player_handle = object_handle;
    RS_initFollowCamera(camera);
    return camera;
}

OBJlandSpeederPlayer *OBJlandSpeederPlayer::RS_create(int type)
{
    return new OBJlandSpeederPlayer(type);
}

// Removes a player's land speeder: the player's things, his rider, the car's things, then the player himself.
void OBJlandSpeederPlayer::RS_delete()
{
    PLAYERcraft *craft = this;

    craft->RS_free();
    if (rider)
        RS_objectRemove(rider);
    static_cast<OBJcraft *>(this)->RS_free();
    craft->RS_freeModel();
    delete this;
}

// Sets up a player's land speeder: the car, then the player. He has no rider yet.
int OBJlandSpeederPlayer::RS_initCraft(int index)
{
    R3Object &object = *this;
    PLAYERcraft *craft = this;

    RS_init();
    craft->RS_setUpPlayer(index);
    object.tree_item = RS_collideAddObject(&object);
    RS_objectFindRooms(&object);
    rider = 0;
    return 1;
}

void OBJlandSpeederPlayer::RS_applyVelocity()
{
    RS_moveByVelocity(1, frame_seconds);
}

void OBJlandSpeederPlayer::RS_draw(int unk_arg)
{
    if (RS_isVisible()) {
        R3Object &actor = *this;

        RS_objectDrawModel(actor, unk_arg, actor.model_handle);
    }
}

int OBJlandSpeederPlayer::RS_handleMessage(Message *message)
{
    RS_playerHandleMessage(message, 0, 0);
}

void OBJlandSpeederPlayer::RS_startSpeedup()
{
    RS_playerCraftStartSpeedup(this);
    RS_playSpeedupEffect();
}

extern "C" {

// Turns the engine sounds of a player's land speeder on or off. BUG: it starts the one for inside, but stops the one for outside.
void RS_landspeederSetPlayerEngineEffect(OBJlandSpeederPlayer *player, int is_on)
{
    if (is_on)
        RS_eventTurnOnAtObject(*player, "player_landspeeder_engine_int");
    else
        RS_eventTurnOffAtObject(*player, "player_landspeeder_engine_ext");
}

void RS_landspeederPlayFlybySound(void)
{
    RS_eventPlay("player_landspeeder_flyby");
}

void RS_landspeederPlaySpeedupEffect(OBJlandSpeederPlayer *player)
{
    if (player->RS_isInCockpitView())
        RS_eventPlayAtObject(*player, "player_landspeeder_speedup_int");
    else
        RS_eventPlayAtObject(*player, "player_landspeeder_speedup_ext");
}

}
