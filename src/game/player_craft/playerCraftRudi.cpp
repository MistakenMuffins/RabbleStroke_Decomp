// The classes OBJrudiPlayer, PLAYERconfigEntryRudi, PLAYERcockpitRudi, PLAYERcraftRudi and PLAYERcamManRudi.

class type_info;
#pragma implementation "OBJrudiPlayer"
#pragma implementation "PLAYERconfigEntryRudi"
#pragma implementation "PLAYERcockpitRudi"
#pragma implementation "PLAYERcraftRudi"
#pragma implementation "PLAYERcamManRudi"

#include "animation/curve.h"
#include "audio/events.h"
#include "camera/camera.h"
#include "camera/camera_input.h"
#include "camera/player_camera.h"
#include "characters/character.h"
#include "globals.h"
#include "math_asm.h"
#include "objects/object.h"
#include "physics/physics.h"
#include "player/player.h"
#include "player/player_config.h"
#include "player_craft/cockpit.h"
#include "player_craft/craft_config.h"

extern const WPNPlayerLaser::LevelDamages rudimobil_player_laser_damages; // the same for every craft
extern const WPNPlayerLaser::PARABase *const rudimobil_player_laser_levels[4]; // all four are the settings below
extern const RocketParams rudimobil_player_rocket_params;
extern const int rudimobil_player_target_types;
extern const NodeNames rudimobil_cockpit_parts;

// Sets every value of the settings of Rudi's car: first the general defaults of all craft, then its name and its own numbers. At the end it reads
// what the registry has for it.
void PLAYERconfigEntryRudi::RS_setDefaults()
{
    PLAYERconfigEntryCraft::RS_setDefaults();

    RS_setConfigName(this, "rudi");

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
    yaw_speed = 40.0f;
    pitch_speed = 30.0f;
    min_pitch = -360.0f;
    max_pitch = 360.0f;
    roll_speed = 30.0f;
    min_roll = -60.0f;
    max_roll = 60.0f;
    has_droid = 1;

    RS_setConfigName(this, "rudi");
    health = RS_craftHealth(150.0f);
    cam_dist = 50.0f;
    look_around_pitch_min = -40.0f;
    look_around_pitch_max = 15.0f;
    look_around_turn_min = -80.0f;
    look_around_turn_max = 80.0f;
    unk_a4 = unk_a0 = 100.0f;
    boost_speed_scale = 0.5f;
    boost_agility_scale = 0.8f;
    shows_start = 1;
    has_boost = 1;

    RS_loadSettings();
}

// How much farther away the camera is: 1 at his lowest speed to 2 at his highest one, and more than that while he speeds up.
float PLAYERcamManRudi::RS_getSpeedFactor()
{
    if (RS_getPlayer()->RS_getSpeedFactor() > 1.0f)
        return RS_getPlayer()->RS_getSpeedFactor() * 1.1f + 1.0f;

    Transform *transform = RS_getPlayer()->RS_getTransform();
    float lowest = RS_getPlayer()->RS_getConfigMinSpeed();
    float highest = RS_getPlayer()->RS_getConfigMaxSpeed();
    return (transform->speed - lowest) / (highest - RS_getPlayer()->RS_getConfigMinSpeed()) + 1.0f;
}

// How far his camera is away: the usual distance, but while he brakes with the left trigger it gets nearer the slower he goes.
float PLAYERcamManRudi::RS_playerGetDistance()
{
    float distance;

    if (RS_getPlayer()->RS_getInput()->RS_getButton(BUTTON_L) != 0.0f) {
        Transform *transform = RS_getPlayer()->RS_getTransform();
        float lowest = RS_getPlayer()->RS_getConfigMinSpeed();
        float highest = RS_getPlayer()->RS_getConfigIdleSpeed();
        float part = (transform->speed - lowest) / (highest - RS_getPlayer()->RS_getConfigMinSpeed());

        part = RS_clamp(part, 0.5f, 1.0f);
        distance = RS_getPlayer()->RS_getConfigCamDist();
        distance *= part;
    } else {
        distance = RS_getDistance();
    }
    return distance;
}

// Behind the car, looking at a place in front of it.
void PLAYERcamManRudi::RS_initFollowCamera(CAMERAfollow *camera)
{
    static Vec3 camera_offset = VEC3(0.0f, 2.5f, -6.0f);
    static Vec3 target_offset = VEC3(0.0f, 1.7f, 30.0f);

    TAGpoint controller;

    controller.RS_setTarget(object_handle, -1, camera_offset);
    controller.flags |= 0x80;
    camera->RS_setController(controller);
    camera->follow_distance = RS_playerGetDistance();
    camera->follow_speed = camera->full_follow_speed = 234.0f;

    controller.RS_setTarget(object_handle, -1, target_offset);
    controller.flags |= 0x80;
    camera->RS_setTarget(controller);
}

void PLAYERcamManRudi::RS_initFollowCloseCamera(CAMERAfollow *camera)
{
    Vec3 offset;
    offset.RS_set(0.0f, 1.55f, -5.25f);
    TAGpoint part;

    part.RS_setTarget(object_handle, -1, offset);
    part.flags |= TAG_CENTERS_OFFSET;
    camera->RS_setController(part);
    camera->follow_distance = RS_playerGetDistance();
    camera->follow_speed = camera->full_follow_speed = 400.0f;
    part.RS_setTarget(object_handle, -1, zero_vector);
    part.flags |= TAG_CENTERS_OFFSET;
    camera->RS_setTarget(part);
}

void PLAYERcamManRudi::RS_initFollowFarCamera(CAMERAfollow *camera)
{
    Vec3 first;
    first.RS_set(0.0f, RS_quarterUnits(4.5f), RS_units(-6.0f) * 0.75f * 2.0f);
    Vec3 second;
    second.RS_set(0.0f, RS_quarterUnits(3.5f), RS_quarterUnits(-15.0f) * 2.0f);
    TAGpoint part;

    part.RS_setTarget(object_handle, -1, first);
    part.flags |= TAG_CENTERS_OFFSET;
    camera->RS_setController(part);
    camera->follow_distance = RS_playerGetDistance();
    camera->full_follow_speed = 270.4f;
    camera->follow_speed = 273.0f;
    part.RS_setTarget(object_handle, -1, second);
    part.flags |= TAG_CENTERS_OFFSET;
    camera->RS_setTarget(part);
}

// Moves the parts of the car from Bespin that a player sees from inside, for one frame: its flaps, and what shows its steering and its speed.
void PLAYERcockpitRudi::RS_updateParts()
{
    if (RS_getCraft()->RS_getCameraManager()->RS_isInCockpitView()) {
        SIMAhandler &model = *this;

        if (RS_getCraft()->wings)
            RS_simaSetPart(model, 7, craft->wings->RS_getWingPosition());
        RS_simaSetPart(model, 8, craft->lean.value);
        RS_simaSetPart(model, 9, craft->swing);

        float swing = craft->swing;

        RS_simaSetPart(model, 10, RS_lerp(0.0f, 10.0f, swing));
        RS_simaUpdateModel(model);
    }
}

// While its wings close it flies at its highest speed and faster (boost_speed_scale). Else as every craft. Without wings the speed that he wants
// stays as it is.
void PLAYERcraftRudi::RS_updateWantedSpeed(float frame_time)
{
    if (wings) {
        if (wings->RS_areWingsOpen() || wings->RS_areWingsClosed() || wings->RS_areWingsOpening())
            PLAYERcraft::RS_updateWantedSpeed(frame_time);
        else
            RS_setWantedSpeed(RS_getConfigMaxSpeed() * (RS_getBoostSpeedScale() + 1.0f));
    }
}

void PLAYERcraftRudi::RS_updateSpecialControls(float)
{
    if (!wings)
        return;

    if (wings->RS_areWingsClosed()) {
        if (RS_getInput()->RS_getButton(BUTTON_L) != 0.0f || RS_getInput()->RS_getButton(BUTTON_ANY_WEAPON) != 0.0f) {
            wings->RS_openWings();
            RS_ownerBroadcastWeaponEvent(this, WEAPON_EVENT_WINGS_OPEN, 0);
            return;
        }
    }

    if (RS_isSpecialButtonPressed()) {
        if (wings->RS_areWingsOpening()) {
            if (wings->RS_areWingsOpen())
                RS_rumbleStart(rumble, RUMBLE_SPECIAL);
            wings->RS_closeWings();
            RS_ownerBroadcastWeaponEvent(this, WEAPON_EVENT_WINGS_CLOSED, 0);
        } else {
            wings->RS_openWings();
            RS_ownerBroadcastWeaponEvent(this, WEAPON_EVENT_WINGS_OPEN, 0);
        }
    }

    if (RS_getSpeedupTime() < RS_getSpeedupWait())
        return;
    if (RS_isSpecialButtonPressed())
        RS_startSpeedup();
}

// Lets a part from 0 to 1 begin and end slowly.
inline float RS_smooth(float part) { return (3.0f - part * 2.0f) * part * part; }

// The flaps and the engine of the car from Bespin that a player drives, for one frame: how fast it goes and turns with its flaps open, and how far
// the parts that show its steering and its speed have moved.
void PLAYERcraftRudi::RS_updateSpeedFactors(float seconds)
{
    if (wings) {
        float closed = RS_clamp(wings->RS_getWingPosition(), 0.0f, 1.0f);

        RS_setSpeedFactor(RS_getBoostSpeedScale() * (1.0f - closed) + 1.0f);
        RS_setAgility(RS_lerp(RS_getConfigAgility() * RS_getBoostAgilityScale(), RS_getConfigAgility(), closed));
        if (!wings->RS_areWingsOpening())
            are_wings_open = 0;
        else if (wings->RS_areWingsOpen())
            are_wings_open = 1;
    }

    float steering;

    if (RS_isSwitchingCraft() || RS_playerStateGet(&player_state) == PLAYER_TURNS_BACK) {
        steering = 0.0f;
        swing = steering;
    } else {
        steering = RS_clamp(RS_readAxis(RS_getInput(), AXIS_STICK_X), -1.0f, 1.0f);
        if (steering < 0.0f)
            steering = -RS_smooth(-steering);
        else
            steering = RS_smooth(steering);

        Curve &curve = swing_speed;
        float speed = RS_getSpeedPart() + RS_getSpeedFactor();

        if (!fn_8003E6EC(curve.to, speed, 0.05f))
            RS_curveMoveTo(&curve, speed, RS_abs(curve.value - speed) * 0.5f, CURVE_LINEAR);
        RS_curveStep(&curve, seconds);
        swing_angle += seconds * 2.0f * (curve.value + 1.0f);
        swing = sinf(swing_angle) * 0.5f + 0.5f;
    }

    Curve &curve = lean;
    float to = -steering;

    if (!fn_8003E6EC(curve.to, to, 0.05f))
        RS_curveMoveTo(&curve, to, RS_abs(curve.value - to) * 0.5f, CURVE_QUAD_IN_OUT);
    RS_curveStep(&curve, seconds);
}

int OBJrudiPlayer::RS_initCraft(int index)
{
    static const WPNPlayerLaser::PARABase laser_settings(&rudimobil_player_laser_damages, 600.0f, 6000.0f, 50.0f, 1.0f, 2000.0f, 3.62f,
                                                         0.025f, 0.05f, 1.0f, 2.5f, 0.9f, 0.95f);
    R3Object &ship = *this;

    RS_init();
    RS_setUpPlayer(index);
    ship.tree_item = RS_collideAddObject(&ship);
    RS_objectFindRooms(&ship);

    laser = new WPNPlayerLaser(ship, -1, -1, 0);
    RS_ownerSetWeaponSlot(this, 0, laser, 0);
    RS_playerLaserSetLevelSettings(laser, 0, rudimobil_player_laser_levels);
    RS_playerLaserSetTargetTypes(laser, &rudimobil_player_target_types);

    rocket = new WPNplayerRocket(ship, &rudimobil_player_rocket_params);
    RS_ownerSetWeaponSlot(this, 2, rocket, 1);

    RS_aimingStart(*this, TARGET_COMPUTER_CRAFT);
    return 1;
}

PLAYERcraft *PLAYERcockpitRudi::RS_getCraftConst()
{
    return craft;
}

PLAYERcraft *PLAYERcockpitRudi::RS_getCraft()
{
    return craft;
}

PLAYER *PLAYERcamManRudi::RS_getPlayerConst()
{
    return craft;
}

PLAYER *PLAYERcamManRudi::RS_getPlayer()
{
    return craft;
}

void PLAYERcamManRudi::RS_setPlayer(PLAYER *player)
{
    craft = dynamic_cast<PLAYERcraftRudi *>(player);
}

PLAYERconfigEntryRudi::PLAYERconfigEntryRudi()
{
    RS_setDefaults();
}

PLAYERconfigEntryRudi::~PLAYERconfigEntryRudi()
{
}

PLAYERcamManRudi::~PLAYERcamManRudi()
{
}

void PLAYERcamManRudi::RS_initCockpitCamera(CAMERAfollow *camera)
{
    TAGpoint controller;

    controller.RS_setTarget(cockpit->handle, 6, zero_vector);
    camera->RS_setController(controller);
    camera->follow_distance = 0.0f;

    controller.RS_setTarget(cockpit->handle, -1, zero_vector);
    camera->RS_setTarget(controller);
}

void PLAYERcockpitRudi::RS_delete()
{
    RS_free();
    delete this;
}

int PLAYERcockpitRudi::RS_init(PLAYERcraft *player)
{
    node_names = &rudimobil_cockpit_parts;
    PLAYERcockpit::RS_init(player);
    return 1;
}

void PLAYERcockpitRudi::RS_setCraft(PLAYERcraft *player)
{
    craft = dynamic_cast<PLAYERcraftRudi *>(player);
}

// Resets the inside of the car from Bespin that a player drives: like other cockpits, but it moves only half as much against its turns.
void PLAYERcockpitRudi::RS_reset()
{
    PLAYERcockpit::RS_reset();
    max_sway.RS_scale(0.5f);
    sway_speed *= 0.5f;
}

PLAYERcraftRudi::~PLAYERcraftRudi()
{
}

void PLAYERcraftRudi::RS_createCockpit()
{
    PLAYERcockpitRudi *cockpit = new PLAYERcockpitRudi;

    cockpit->RS_init(this);
    this->cockpit = cockpit;
}

void PLAYERcraftRudi::RS_createCameraManager()
{
    camera_manager = new PLAYERcamManRudi;
    RS_getCameraManager()->RS_init(this);
}

// Gives the parts of the car from Bespin that a player drives their first values: it does not lean or swing.
void PLAYERcraftRudi::RS_resetValues(int flags, int reason)
{
    PLAYERcraft::RS_resetValues(flags, reason);
    if (flags & PLAYER_RESET_STATE) {
        swing = 0.0f;
        RS_curveStart(&lean, 0.0f, 0.0f, 0.5f, CURVE_QUAD_IN_OUT, 0);
        RS_curveStart(&swing_speed, 0.0f, 0.0f, 0.5f, CURVE_QUAD_IN_OUT, 0);
        swing_angle = 0.0f;
    }
}

void PLAYERcraftRudi::RS_prepareCraftSwitch()
{
    PLAYERcraft::RS_prepareCraftSwitch();
}

void PLAYERcraftRudi::RS_startFromCraftSwitch(int handle, const Transform *transform)
{
    PLAYERcraft::RS_startFromCraftSwitch(handle, transform);
}

OBJrudiPlayer *OBJrudiPlayer::RS_create(int type)
{
    return new OBJrudiPlayer(type);
}

void OBJrudiPlayer::RS_delete()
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

// Aiming, the car itself, then the player.
void OBJrudiPlayer::RS_update()
{
    RS_aimingUpdate(*this);
    OBJrudisCar &car = *this;
    car.unk_330 = lean.value;
    car.OBJrudisCar::RS_update();
    RS_updatePlayer(frame_seconds);
}

void OBJrudiPlayer::RS_applyVelocity()
{
    RS_moveByVelocity(1, frame_seconds);
}

int OBJrudiPlayer::RS_handleMessage(Message *message)
{
    RS_playerHandleMessage(message, 0, 0);
}

void OBJrudiPlayer::RS_draw(int unk_arg)
{
    if (RS_isVisible()) {
        R3Object &actor = *this;

        RS_objectDrawModel(actor, unk_arg, actor.model_handle);
    }
}

void OBJrudiPlayer::RS_startSpeedup()
{
    return RS_playSpeedupEffect();
}

extern "C" {

void RS_rudimobilPlayWeaponSound(OBJrudiPlayer *player, int weapon, void *sound_object)
{
    if (player->RS_isInCockpitView()) {
        if (weapon == 0)
            RS_eventPlayAtPlace(sound_object, "player_rudimobil_laser_int");
        else
            RS_eventPlayAtPlace(sound_object, "player_rudimobil_proton_torpedo_int");
    } else {
        if (weapon == 0)
            RS_eventPlayAtPlace(sound_object, "player_rudimobil_laser_ext");
        else
            RS_eventPlayAtPlace(sound_object, "player_rudimobil_proton_torpedo_ext");
    }
}

void RS_rudimobilSetInsideView(OBJrudiPlayer *player, int is_inside)
{
    player->PLAYER::RS_setInsideView(is_inside);
    player->is_inside = is_inside;
    if (is_inside) {
        RS_eventTurnOnAtObject(*player, "player_rudimobil_engine_int");
        RS_eventTurnOffAtObject(*player, "player_rudimobil_engine_ext");
    } else {
        RS_eventTurnOnAtObject(*player, "player_rudimobil_engine_ext");
        RS_eventTurnOffAtObject(*player, "player_rudimobil_engine_int");
    }
}

void RS_rudimobilSetPlayerEngineEffect(OBJrudiPlayer *player, int is_on)
{
    if (is_on) {
        player->is_inside = 0;
        RS_eventTurnOnAtObject(*player, "player_rudimobil_engine_ext");
    } else if (player->is_inside) {
        RS_eventTurnOffAtObject(*player, "player_rudimobil_engine_int");
    } else {
        RS_eventTurnOffAtObject(*player, "player_rudimobil_engine_ext");
    }
}

void RS_rudimobilPlayOpenTopEffect(OBJrudiPlayer *player)
{
    if (player->RS_isInCockpitView())
        RS_eventPlayAtObject(*player, "player_rudimobil_open_top_int");
    else
        RS_eventPlayAtObject(*player, "player_rudimobil_open_top_ext");
}

void RS_rudimobilPlayCloseTopEffect(OBJrudiPlayer *player)
{
    if (player->RS_isInCockpitView())
        RS_eventPlayAtObject(*player, "player_rudimobil_close_top_int");
    else
        RS_eventPlayAtObject(*player, "player_rudimobil_close_top_ext");
}

void RS_rudimobilPlaySpeedupEffect(OBJrudiPlayer *player)
{
    if (player->RS_isInCockpitView())
        RS_eventPlayAtObject(*player, "player_rudimobil_speedup_int");
    else
        RS_eventPlayAtObject(*player, "player_rudimobil_speedup_ext");
}

void RS_rudimobilPlayFlybySound(void)
{
    RS_eventPlay("player_rudimobil_flyby");
}

void fn_7F48E59C(OBJrudiPlayer *player, float *value_a, float *value_b)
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
