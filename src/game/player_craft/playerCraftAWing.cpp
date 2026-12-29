// The classes OBJaWingPlayer, PLAYERconfigEntryAWing, PLAYERcockpitAWing, PLAYERcraftAWing, PLAYERcamManAWing and more.

class type_info;
#pragma implementation "OBJaWingPlayer"
#pragma implementation "PLAYERconfigEntryAWing"
#pragma implementation "PLAYERcockpitAWing"
#pragma implementation "PLAYERcraftAWing"
#pragma implementation "PLAYERcamManAWing"
#pragma implementation "PLAYERtaggedAiming"

#include "animation/curve.h"
#include "audio/events.h"
#include "camera/camera.h"
#include "camera/player_camera.h"
#include "collision/clsn.h"
#include "globals.h"
#include "math/angle.h"
#include "math_asm.h"
#include "objects/object.h"
#include "physics/physics.h"
#include "player/player.h"
#include "player/player_config.h"
#include "player_craft/cockpit.h"
#include "player_craft/craft_config.h"
#include "player_craft/gun_handler.h"
#include "system/array.h"
#include "system/array_code.h"

extern const WPNPlayerLaser::LevelDamages awing_player_laser_level_damages; // the same for every craft
extern const WPNPlayerLaser::PARABase *const awing_player_laser_levels[4]; // all four are the settings below
extern const int awing_player_target_types;
extern const LockingRocketParams awing_player_locking_rocket_params;
extern const NodeNames awing_cockpit_parts;

// Sets every value of the settings of the A-wing: first the general defaults of all craft, then its name and its own
// numbers. At the end it reads what the registry has for it.
void PLAYERconfigEntryAWing::RS_setDefaults()
{
    PLAYERconfigEntryCraft::RS_setDefaults();

    RS_gsysStrncpy(name, "awing", sizeof(name));
    name[sizeof(name) - 1] = 0;

    float lowest_speed = RS_units(12.0f);
    float unk_14 = RS_units(16.0f) * 1.4f;
    float highest_speed = RS_units(30.0f) * 1.4f;
    min_speed = speed_scale * lowest_speed;
    idle_speed = speed_scale * unk_14;
    max_speed = speed_scale * highest_speed;
    accel = max_speed / 3.0f;
    max_accel = accel / 3.0f;
    brake_rate = -max_speed / 3.0f;
    max_brake_rate = brake_rate * 0.125f;
    idle_accel = -brake_rate;
    yaw_speed = 40.0f;
    pitch_speed = 30.4f;
    min_pitch = -360.0f;
    max_pitch = 360.0f;
    roll_speed = 40.0f;
    min_roll = -65.0f;
    max_roll = 65.0f;
    agility = 1.6f;
    roll_agility = 1.8f;
    track_count = 1;
    has_droid = 0;
    health = RS_craftHealth(75.0f);
    cam_dist = 50.0f;
    look_around_pitch_min = -40.0f;
    look_around_pitch_max = 15.0f;
    look_around_turn_min = -65.0f;
    look_around_turn_max = 65.0f;
    unk_a4 = unk_a0 = 100.0f;
    tight_turn_yaw_scale = tight_turn_roll_scale = 1.5f;
    boost_time = 3.0f;
    boost_recharge_time = 15.0f;
    boost_speed_scale = 0.5f;
    boost_agility_scale = 0.8f;
    has_boost = 1;
    shows_start = 1;

    RS_loadSettings();
}

// Turns the gun in its model when the ship's has turned, then updates the model. Only while RS_isInCockpitView of the player's camera manager is
// true.
void PLAYERcockpitAWing::RS_updateParts()
{
    if (RS_getCraft()->RS_getCameraManager()->RS_isInCockpitView()) {
        SIMAhandler &handler = *this;
        float shown_angle = gun_angle;

        if (shown_angle != RS_getCraft()->RS_getGun(0)->first_angle) {
            gun_angle = RS_getCraft()->RS_getGun(0)->first_angle;
            RS_simaSetPart(handler, 4, RS_toRadians(RS_getCraft()->RS_getGun(0)->first_angle));
        }
        RS_simaUpdateModel(handler);
    }
}

// The extra speed grows in the first half of a speed-up; after its end it fades for half as long again.
void PLAYERcraftAWing::RS_updateSpeedFactors(float elapsed)
{
    RS_setSpeedupProgress(RS_getSpeedupTime() / RS_getCraftConfig()->boost_time);

    if (RS_getSpeedupProgress() > 1.0f) {
        if (RS_getSpeedupProgress() < 1.5f)
            RS_setSpeedFactor(RS_getBoostSpeedScale() * (1.0f - (RS_getSpeedupProgress() - 1.0f) * 2.0f) + 1.0f);
        else
            RS_setSpeedFactor(1.0f);
        RS_setAgility(RS_getConfigAgility());
    } else {
        float unk_value;
        if (RS_getSpeedupProgress() < 0.5f) {
            float ramp = RS_getSpeedupProgress() * 2.0f;
            float full = RS_getBoostSpeedScale();
            unk_value = RS_lerp(0.0f, full, ramp) + 1.0f;
        } else {
            unk_value = RS_getBoostSpeedScale() + 1.0f;
        }
        RS_setSpeedFactor(unk_value);
        RS_setAgility(RS_getConfigAgility() * RS_getBoostAgilityScale());
    }

    RS_setSpeedupTime(RS_getSpeedupTime() + elapsed);
}

// How much farther away the camera is: 1 at his lowest speed to 2 at his highest one, and more than that while he speeds up.
float PLAYERcamManAWing::RS_getSpeedFactor()
{
    if (RS_getPlayer()->RS_getSpeedFactor() > 1.0f)
        return RS_getPlayer()->RS_getSpeedFactor() * 1.1f + 1.0f;

    Transform *transform = RS_getPlayer()->RS_getTransform();
    float lowest = RS_getPlayer()->RS_getConfigMinSpeed();
    float highest = RS_getPlayer()->RS_getConfigMaxSpeed();
    return (transform->speed - lowest) / (highest - RS_getPlayer()->RS_getConfigMinSpeed()) + 1.0f;
}

// How far behind the player's A-Wing its camera is. While he brakes with the left trigger the camera comes closer, the slower the ship flies.
float PLAYERcamManAWing::RS_playerGetDistance()
{
    float distance;

    if (input->RS_getButton(BUTTON_L) != 0.0f) {
        const Transform *transform = RS_getPlayer()->RS_getTransform();
        float lowest = RS_getPlayer()->RS_getConfigMinSpeed();
        float share = (transform->speed - lowest) / (RS_getPlayer()->RS_getConfigIdleSpeed() - RS_getPlayer()->RS_getConfigMinSpeed());

        share = RS_clamp(share, 0.5f, 1.0f);
        distance = RS_getPlayer()->RS_getConfig()->cam_dist;
        distance *= share;
    } else {
        distance = RS_getPlayer()->RS_getConfig()->cam_dist;
    }
    return distance;
}

// Behind the craft, looking at a place in front of it.
void PLAYERcamManAWing::RS_initFollowCamera(CAMERAfollow *camera)
{
    static Vec3 camera_offset = VEC3(0.0f, 4.5f, -10.0f);
    static Vec3 target_offset = VEC3(0.0f, 1.7f, 30.0f);

    TAGpoint controller;

    controller.RS_setTarget(object_handle, -1, camera_offset);
    camera->RS_setController(controller);
    camera->follow_distance = RS_playerGetDistance();

    controller.RS_setTarget(object_handle, -1, target_offset);
    camera->RS_setTarget(controller);
    camera->follow_distance = RS_playerGetDistance();
    camera->follow_speed = camera->full_follow_speed = 234.0f;
}

void PLAYERcamManAWing::RS_initFollowCloseCamera(CAMERAfollow *camera)
{
    static Vec3 camera_offset = VEC3(0.0f, 1.55f, -12.25f);
    static Vec3 target_offset = VEC3(0.0f, 0.0f, 0.0f);

    TAGpoint controller;

    controller.RS_setTarget(object_handle, -1, camera_offset);
    camera->RS_setController(controller);
    camera->follow_distance = RS_playerGetDistance();
    camera->follow_speed = camera->full_follow_speed = 400.0f;

    controller.RS_setTarget(object_handle, -1, target_offset);
    camera->RS_setTarget(controller);
}

// PLAYERcamManAWing: sets up the camera that follows the ship far behind. Where it is and what it looks at are given from the ship.
void PLAYERcamManAWing::RS_initFollowFarCamera(CAMERAfollow *camera)
{
    Vec3 camera_offset;
    Vec3 target_offset;

    camera_offset.RS_set(0.0f, RS_quarterUnits(4.5f), RS_units(-6.0f) * 0.75f * 2.0f);
    target_offset.RS_set(0.0f, RS_quarterUnits(0.75f), RS_units(6.0f) * 2.0f);

    TAGpoint part;

    part.RS_setTarget(object_handle, -1, camera_offset);
    camera->RS_setController(part);
    camera->follow_distance = RS_playerGetDistance();
    camera->follow_speed = camera->full_follow_speed = 270.4f;
    part.RS_setTarget(object_handle, -1, target_offset);
    camera->RS_setTarget(part);
}

// Sets up the player's A-wing: the ship, the player, its laser and its homing rockets, and then the aiming. See OBJxWingPlayer::RS_initCraft for the X-wing's.
int OBJaWingPlayer::RS_initCraft(int index)
{
    static const WPNPlayerLaser::PARABase laser_settings(&awing_player_laser_level_damages, 750.0f, 6000.0f, 50.0f, 1.0f, 2000.0f, 3.62f,
                                                         0.03f, 0.06f, 1.0f, 2.5f, 0.9f, 0.95f);
    R3Object &ship = *this;
    PLAYERaiming &aiming = *this;

    RS_init();
    RS_setUpPlayer(index);
    ship.tree_item = RS_collideAddObject(&ship);
    RS_objectFindRooms(&ship);

    laser = new WPNPlayerLaser(ship, -1, -1, 0);
    RS_ownerSetWeaponSlot(this, 0, laser, 0);
    RS_playerLaserSetLevelSettings(laser, 0, awing_player_laser_levels);
    RS_playerLaserSetTargetTypes(laser, &awing_player_target_types);
    laser->RS_setLeadsTarget(1);

    rocket = new WPNplayerLockingRocket(ship, &awing_player_locking_rocket_params, aiming);
    RS_ownerSetWeaponSlot(this, 1, rocket, 1);

    aiming.RS_start(TARGET_COMPUTER_CRAFT);
    return 1;
}

// Gives the player's A-Wing the gun that turns by itself: only its first angle changes.
void OBJaWingPlayer::RS_createGuns()
{
    PLAYERcraft::RS_createGuns();

    PLAYERgunHandler *gun = new PLAYERgunHandler(this);

    gun->muzzle = 0;

    float angle = RS_acos(0.9982f);

    gun->aimed_search_angle = angle;
    gun->free_search_angle = angle;
    gun->RS_setAngleLimits(RS_toDegrees(angle), 0.0f);
    gun->range = 900.0f;
    gun->turn_speed = 20.0f;
    gun->ahead_axis = 4;
    gun->target_types.RS_clear();
    gun->target_types.RS_add(GRP_AIMING_AID_TEAM_1);
    gun->is_flat = 0;
    RS_getGuns().RS_add(gun);
}

// Aims the gun that turns by itself and turns the part of the model with it.
void OBJaWingPlayer::RS_updateGuns(float seconds)
{
    Vec3 direction = transform.rotation[2];

    // Each gun aims at a target that it finds in this direction, or else straight along it.
    for (unsigned int i = 0; i < RS_getGunCount(); i++) {
        int target_handle = RS_getGun(i)->RS_findTarget(&direction);

        if (target_handle != -1)
            RS_getGun(i)->RS_aimAt(target_handle);
        else
            RS_getGun(i)->RS_aimAlong(&direction);
        RS_getGun(i)->RS_turn(seconds, 0);
    }

    float angle = RS_toRadians(RS_getGun(0)->first_angle);
    OBJaWing &ship = *this;

    if (ship.gun_angle != angle) {
        ship.gun_angle = angle;
        ship.is_gun_angle_changed = 1;
    }
}

// Slow at both ends, for 0 to 1.
inline float RS_smoothFraction(float t) { return (3.0f - 2.0f * t) * t * t; }

// The speed-up of all craft, and where its flaps want to go. They follow the stick, and only as far as the ship really turns.
void OBJaWingPlayer::RS_updateSpeedFactors(float seconds)
{
    PLAYERcraftAWing::RS_updateSpeedFactors(seconds);

    float flaps;

    // Both wait a moment after he has got into the ship.
    if (RS_isSwitchingCraft() || (RS_getInput()->RS_getButton(BUTTON_SPIN) != 0.0f && RS_getPlayTime() > 2.0f)
        || RS_playerStateGet(&player_state) == PLAYER_TURNS_BACK || RS_isInSpace() || (player_manager->flags & PLAYERS_FLAT_BORDER)) {
        flaps = 0.0f;
    } else {
        // The direction of the stick that is used more.
        if (RS_abs(RS_getStickX()) > RS_abs(RS_getStickY()))
            flaps = RS_getStickX();
        else
            flaps = RS_getStickY();
        flaps = RS_clamp(flaps, -1.0f, 1.0f);
        if (flaps < 0.0f)
            flaps = -RS_smoothFraction(-flaps);
        else
            flaps = RS_smoothFraction(flaps);
    }

    float turn = 1.0f;
    int turns_left = 0;

    if (!RS_isNear(transform.rotation[2], RS_getLastTransform()->rotation[2], 0.001f)) {
        const Vec3 &right = transform.rotation[0];
        Vec3 way;

        way.RS_setDifference(transform.rotation[2], RS_getLastTransform()->rotation[2]);
        RS_vec3Normalize(&way);

        turn = 1.0f - RS_abs(way.RS_dot(transform.rotation[1]));

        float part = RS_responseCurve(0, RS_abs(turn), 0.0f, 0.3f, 0);

        if (turn < 0.0f)
            turn = -part;
        else
            turn = part;
        if (way.RS_dot(right) < 0.0f)
            turns_left = 1;
    } else {
        turn = 0.0f;
    }

    if (turns_left)
        flaps = RS_abs(flaps);
    else
        flaps = -RS_abs(flaps);

    if (!RS_isNear(RS_curveGetEnd(&unk_b20), turn, 0.01f) && RS_abs(RS_curveGetEnd(&unk_b20)) > RS_abs(turn))
        RS_curveMoveTo(&unk_b20, turn, RS_abs(RS_curveGetValue(&unk_b20) - turn) * 2.0f, CURVE_QUAD_IN_OUT);
    else
        RS_curveMoveTo(&unk_b20, turn, RS_abs(RS_curveGetValue(&unk_b20) - turn) * 0.2f, CURVE_QUAD_IN_OUT);
    RS_curveStep(&unk_b20, seconds);
    flap.FLAPsimple::RS_moveTo(flaps * RS_curveGetValue(&unk_b20));
}

PLAYERcraft *PLAYERcockpitAWing::RS_getCraftConst()
{
    return craft;
}

PLAYERcraft *PLAYERcockpitAWing::RS_getCraft()
{
    return craft;
}

PLAYER *PLAYERcamManAWing::RS_getPlayerConst()
{
    return craft;
}

PLAYER *PLAYERcamManAWing::RS_getPlayer()
{
    return craft;
}

void PLAYERcamManAWing::RS_setPlayer(PLAYER *player)
{
    craft = dynamic_cast<PLAYERcraftAWing *>(player);
}

float PLAYERcamManAWing::RS_getSpeedupProgress()
{
    if (!craft)
        return 1.0f;
    return craft->RS_getSpeedupProgress();
}

PLAYERconfigEntryAWing::PLAYERconfigEntryAWing()
{
    RS_setDefaults();
}

PLAYERconfigEntryAWing::~PLAYERconfigEntryAWing()
{
}

void PLAYERcockpitAWing::RS_delete()
{
    RS_free();
    delete this;
}

// Sets up the cockpit of an A-wing for its player: names the parts of its model, runs the shared version and says on which of its displays each
// panel of the HUD is. It sways only half as much and half as fast as others. Always returns 1.
int PLAYERcockpitAWing::RS_init(PLAYERcraft *player)
{
    node_names = &awing_cockpit_parts;
    PLAYERcockpit::RS_init(player);
    panel_displays[3] = 3;
    panel_displays[2] = 2;
    panel_displays[0] = 1;
    panel_displays[1] = 0;
    max_sway.RS_scaleBy(0.5f);
    sway_speed *= 0.5f;
    return 1;
}

void PLAYERcockpitAWing::RS_setCraft(PLAYERcraft *player)
{
    craft = dynamic_cast<PLAYERcraftAWing *>(player);
}

// Resets the A-wing's cockpit for a new game: turns its gun back, then the shared version.
void PLAYERcockpitAWing::RS_reset()
{
    gun_angle = 0.0f;
    PLAYERcockpit::RS_reset();
}

PLAYERcraftAWing::~PLAYERcraftAWing()
{
}

void PLAYERcraftAWing::RS_createCockpit()
{
    PLAYERcockpitAWing *cockpit = new PLAYERcockpitAWing;

    cockpit->RS_init(this);
    this->cockpit = cockpit;
}

void PLAYERcraftAWing::RS_createCameraManager()
{
    camera_manager = new PLAYERcamManAWing;
    RS_getCameraManager()->RS_init(this);
}

void PLAYERcraftAWing::RS_resetValues(int flags, int mode)
{
    PLAYERcraft::RS_resetValues(flags, mode);
}

void PLAYERcraftAWing::RS_updateSpecialControls(float)
{
    if (RS_getSpeedupTime() >= RS_getSpeedupWait() && RS_isSpecialButtonPressed())
        RS_startSpeedup();
}

PLAYERcamManAWing::PLAYERcamManAWing()
{
}

PLAYERcamManAWing::~PLAYERcamManAWing()
{
}

void PLAYERcamManAWing::RS_init(PLAYER *player)
{
    PLAYERcameraManager::RS_init(player);
    RS_setZoomEffectOn(1);
}

void PLAYERcamManAWing::RS_initCockpitCamera(CAMERAfollow *camera)
{
    TAGpoint part;

    part.RS_setTarget(cockpit->handle, 5, zero_vector);
    camera->RS_setController(part);
    camera->follow_distance = 0.0f;
    part.RS_setTarget(cockpit->handle, -1, zero_vector);
    camera->RS_setTarget(part);
}

OBJaWingPlayer *OBJaWingPlayer::RS_create(int type)
{
    return new OBJaWingPlayer(type);
}

void OBJaWingPlayer::RS_delete()
{
    PLAYERcraft *craft = this;

    craft->RS_free();
    static_cast<OBJcraft *>(this)->RS_free();
    craft->RS_freeModel();
    if (laser)
        delete laser;
    delete rocket;
    delete this;
}

// Gives the player's A-wing its first values: the shared version, then its own moving parts.
void OBJaWingPlayer::RS_resetValues(int flags, int kind)
{
    PLAYERcraft::RS_resetValues(flags, kind);
    if (flags & PLAYER_RESET_STATE) {
        flap.RS_reset();
        RS_curveStart(&unk_b20, 0.0f, 0.0f, 0.5f, 7, 0);
        RS_resetParts();
    }
}

void OBJaWingPlayer::RS_update()
{
    RS_aimingUpdateTarget(*this);
    OBJaWing::RS_update();
    RS_updatePlayer(frame_seconds);
}

void OBJaWingPlayer::RS_applyVelocity()
{
    RS_moveByVelocity(1, frame_seconds);
}

int OBJaWingPlayer::RS_handleMessage(Message *message)
{
    RS_playerHandleMessage(message, 0, 0);
}

void OBJaWingPlayer::RS_draw(int unk_arg)
{
    if (RS_isVisible()) {
        R3Object &actor = *this;

        RS_objectDrawModel(actor, unk_arg, actor.model_handle);
    }
}

void OBJaWingPlayer::RS_startSpeedup()
{
    RS_playerCraftStartSpeedup(this);
    RS_playSpeedupEffect();
}

extern "C" {

// Plays the sound of the player's A-wing firing: its lasers (weapon 0) or its proton torpedoes (any other weapon), in the version for inside ("int") or outside ("ext")
// the cockpit.
void RS_awingPlayWeaponSound(OBJaWingPlayer *player, int weapon, void *sound_object)
{
    if (player->RS_isInCockpitView()) {
        if (weapon == 0)
            RS_eventPlayAtPlace(sound_object, "player_awing_laser_int");
        else
            RS_eventPlayAtPlace(sound_object, "player_awing_missile_int");
    } else {
        if (weapon == 0)
            RS_eventPlayAtPlace(sound_object, "player_awing_laser_ext");
        else
            RS_eventPlayAtPlace(sound_object, "player_awing_missile_ext");
    }
}

void RS_awingSetPlayerEngineEffect(OBJaWingPlayer *player, int is_on)
{
    if (is_on) {
        player->is_inside = 0;
        RS_eventTurnOnAtObject(*player, "player_awing_engine_ext");
    } else if (player->is_inside) {
        RS_eventTurnOffAtObject(*player, "player_awing_engine_int");
    } else {
        RS_eventTurnOffAtObject(*player, "player_awing_engine_ext");
    }
}

// Swaps the A-wing's outside engine effect ("ext") for its inside one ("int"), or back.
void RS_awingSetInsideView(OBJaWingPlayer *player, int is_inside)
{
    player->PLAYER::RS_setInsideView(is_inside);
    player->is_inside = is_inside;
    if (is_inside) {
        RS_eventTurnOnAtObject(*player, "player_awing_engine_int");
        RS_eventTurnOffAtObject(*player, "player_awing_engine_ext");
    } else {
        RS_eventTurnOnAtObject(*player, "player_awing_engine_ext");
        RS_eventTurnOffAtObject(*player, "player_awing_engine_int");
    }
}

// Plays the A-wing's effect for opening its foils, in the version for inside ("int") or outside ("ext") the cockpit.
void RS_awingPlaySpeedupEffect(OBJaWingPlayer *player)
{
    if (player->RS_isInCockpitView())
        RS_eventPlayAtObject(*player, "player_awing_speedup_int");
    else
        RS_eventPlayAtObject(*player, "player_awing_speedup_ext");
}

void RS_awingPlayFlybySound(void)
{
    RS_eventPlay("player_awing_flyby");
}

}
