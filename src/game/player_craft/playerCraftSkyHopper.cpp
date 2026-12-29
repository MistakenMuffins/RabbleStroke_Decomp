// The classes OBJskyHopperPlayer, PLAYERconfigEntrySkyHopper, PLAYERcockpitSkyHopper, PLAYERcraftSkyHopper and PLAYERcamManSkyHopper.

class type_info;
#pragma implementation "OBJskyHopperPlayer"
#pragma implementation "PLAYERconfigEntrySkyHopper"
#pragma implementation "PLAYERcockpitSkyHopper"
#pragma implementation "PLAYERcraftSkyHopper"
#pragma implementation "PLAYERcamManSkyHopper"

#include "audio/events.h"
#include "camera/camera.h"
#include "camera/player_camera.h"
#include "globals.h"
#include "math_asm.h"
#include "objects/object.h"
#include "player/player.h"
#include "player/player_config.h"
#include "player_craft/cockpit.h"
#include "player_craft/craft_config.h"

extern const WPNPlayerLaser::LevelDamages skyhopper_player_laser_level_damages; // the same for every craft
extern const WPNPlayerLaser::PARABase *const skyhopper_player_laser_levels[4]; // all four are the settings below
extern const int skyhopper_player_target_types;
extern const BombParams skyhopper_player_bomb_control_params;
extern const PlayerBombParams skyhopper_player_bomb_params;
extern const LaserParams skyhopper_player_ion_laser_params;
extern const LaserShotParams skyhopper_player_ion_shot_params;
extern const float skyhopper_player_ion_aim_limit; // its aim limit
extern const IonParams skyhopper_player_ion_params;
extern const RocketShotParams skyhopper_player_rocket_shot_params;
extern const RocketHomingParams skyhopper_player_rocket_homing_params;
extern const RocketParams skyhopper_player_rocket_params;
extern const RocketShotParams skyhopper_player_locking_rocket_shot_params;
extern const RocketHomingParams skyhopper_player_locking_rocket_homing_params;
extern const LockingRocketParams skyhopper_player_locking_rocket_params;
extern const NodeNames skyhopper_cockpit_parts;

// Sets every value of the settings of the skyhopper: first the general defaults of all craft, then its name and its own
// numbers. At the end it reads what the registry has for it.
void PLAYERconfigEntrySkyHopper::RS_setDefaults()
{
    PLAYERconfigEntryCraft::RS_setDefaults();

    RS_gsysStrncpy(name, "skyhopper", sizeof(name));
    name[sizeof(name) - 1] = 0;

    min_speed = speed_scale * RS_units(12.0f);
    idle_speed = speed_scale * RS_units(16.0f);
    max_speed = speed_scale * RS_units(32.0f);
    accel = max_speed / 3.0f;
    max_accel = accel / 3.0f;
    brake_rate = -max_speed / 3.0f;
    max_brake_rate = brake_rate * 0.125f;
    idle_accel = -brake_rate;
    yaw_speed = 40.0f;
    pitch_speed = 30.0f;
    min_pitch = -360.0f;
    max_pitch = 360.0f;
    roll_speed = 30.0f;
    min_roll = -50.0f;
    max_roll = 50.0f;
    agility = 1.6f;
    roll_agility = 1.75f;
    has_droid = 0;
    health = RS_craftHealth(80.0f);
    track_count = 1;
    cam_dist = 50.0f;
    look_around_pitch_min = -25.0f;
    look_around_pitch_max = 15.0f;
    look_around_turn_min = -35.0f;
    look_around_turn_max = 35.0f;
    unk_a4 = unk_a0 = 100.0f;
    boost_time = 4.0f;
    boost_recharge_time = 15.0f;
    has_boost = 1;
    boost_speed_scale = 0.8f;
    boost_agility_scale = 0.8f;
    shows_start = 1;

    RS_loadSettings();
}

// Sets how fast the player's Skyhopper flies while it speeds up: 0 to 0.5 of the time it gets faster, 1 to 1.5 slower again. Then adds the time. See
// PLAYERcraftAWing::RS_updateSpeedFactors for the A-wing.
void PLAYERcraftSkyHopper::RS_updateSpeedFactors(float elapsed)
{
    RS_setSpeedFactor(1.0f);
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

// A factor that grows with the speed of the ship, from 1 at its lowest speed to 1 + 1 / RS_getSpeedFactor at its highest.
float PLAYERcamManSkyHopper::RS_getSpeedFactor()
{
    const Transform *transform = RS_getPlayer()->RS_getTransform();
    float lowest = RS_getPlayer()->RS_getConfigMinSpeed();
    float highest = RS_getPlayer()->RS_getConfigMaxSpeed();

    return (transform->speed - lowest) / (highest - RS_getPlayer()->RS_getConfigMinSpeed()) / RS_getPlayer()->RS_getSpeedFactor() + 1.0f;
}

// Behind the craft, looking at a place in front of it.
void PLAYERcamManSkyHopper::RS_initFollowCamera(CAMERAfollow *camera)
{
    static Vec3 camera_offset = VEC3(0.0f, 4.2f, -25.0f);
    static Vec3 target_offset = VEC3(0.0f, 3.0f, 30.0f);

    TAGpoint controller;

    controller.RS_setTarget(object_handle, -1, camera_offset);
    camera->RS_setController(controller);
    camera->follow_distance = RS_playerGetDistance();

    controller.RS_setTarget(object_handle, -1, target_offset);
    camera->RS_setTarget(controller);
    camera->follow_distance = RS_playerGetDistance();
    camera->follow_speed = camera->full_follow_speed = 216.0f;
}

void PLAYERcamManSkyHopper::RS_initFollowCloseCamera(CAMERAfollow *camera)
{
    static Vec3 camera_offset = VEC3(0.0f, 2.6f, -18.0f);
    static Vec3 target_offset = VEC3(0.0f, 0.0f, 0.0f);

    TAGpoint controller;

    controller.RS_setTarget(object_handle, -1, camera_offset);
    camera->RS_setController(controller);
    camera->follow_distance = RS_playerGetDistance();
    camera->follow_speed = camera->full_follow_speed = 270.0f;

    controller.RS_setTarget(object_handle, -1, target_offset);
    camera->RS_setTarget(controller);
}

// Sets up the camera that follows the Skyhopper from far away: where it is and what it looks at, both as seen from the ship, and how it moves.
void PLAYERcamManSkyHopper::RS_initFollowFarCamera(CAMERAfollow *camera)
{
    static Vec3 camera_offset = VEC3(0.0f, 4.0f, -100.0f);

    Vec3 target_offset;
    target_offset.RS_set(0.0f, RS_quarterUnits(0.75f), RS_units(6.0f) * 2.0f);
    TAGpoint controller;

    controller.RS_setTarget(object_handle, -1, camera_offset);
    camera->RS_setController(controller);
    camera->follow_distance = RS_playerGetDistance();
    camera->follow_speed = camera->full_follow_speed = 208.0f;

    controller.RS_setTarget(object_handle, -1, target_offset);
    camera->RS_setTarget(controller);
}

void PLAYERcamManSkyHopper::RS_initBombCamera(CAMERAfollow *camera)
{
    Vec3 first;
    Vec3 second;
    second.RS_set(0.0f, RS_quarterUnits(-0.75f), 0.0f);
    first.RS_set(0.0f, 20.0f, -11.0f);
    TAGpoint part;

    part.RS_setTarget(object_handle, -1, first);
    camera->RS_setController(part);
    camera->follow_distance = RS_playerGetDistance();
    part.RS_setTarget(object_handle, -1, second);
    camera->RS_setTarget(part);
    camera->follow_distance = RS_playerGetDistance();
    camera->follow_speed = camera->full_follow_speed = 216.0f;
}

PLAYERcraftSkyHopper::~PLAYERcraftSkyHopper()
{
}

OBJskyHopperPlayer::~OBJskyHopperPlayer()
{
    RS_setBombsOn(0);
    RS_setRocketsOn(0);
    RS_setLockingRocketsOn(0);
    RS_setIonOn(0);
}

// Sets up the player's Skyhopper: the ship, the player, its laser and its other weapons, and then the aiming.
int OBJskyHopperPlayer::RS_initCraft(int index)
{
    static const WPNPlayerLaser::PARABase laser_settings(&skyhopper_player_laser_level_damages, 600.0f, 6000.0f, 50.0f, 1.0f, 2000.0f, 4.36f,
                                                         0.025f, 0.0325f, 1.0f, 2.5f, 0.9f, 0.95f);
    R3Object &ship = *this;

    RS_init();
    RS_setUpPlayer(index);
    RS_playerSetTargetLocking(this, 1);
    ship.tree_item = RS_collideAddObject(&ship);
    RS_objectFindRooms(&ship);

    laser = new WPNPlayerLaser(ship, -1, -1, 0);
    RS_ownerSetWeaponSlot(this, 0, laser, 0);
    RS_playerLaserSetLevelSettings(laser, 0, skyhopper_player_laser_levels);
    RS_playerLaserSetTargetTypes(laser, &skyhopper_player_target_types);
    RS_setIonOn(1);
    RS_setRocketsOn(1);

    PLAYERaiming::RS_start(TARGET_COMPUTER_CRAFT);
    return 1;
}

// Gives the player's Skyhopper bombs, or takes them away. It never has them at the same time as one of the two kinds of rockets.
void OBJskyHopperPlayer::RS_setBombsOn(int is_on)
{
    if (!is_on) {
        if (bombs) {
            PLAYERWeaponManager::RS_removeWeapon(bombs);
            delete bombs;
            delete bomb_control;
            bombs = 0;
            bomb_control = 0;
        }
        return;
    }
    RS_setRocketsOn(0);
    RS_setLockingRocketsOn(0);
    if (bomb_control)
        RS_setBombsOn(0);

    R3Object &ship = *this;

    bomb_control = new WPNCtrlBomb(RS_getWeapons(), 1);
    bomb_control->RS_setOwner(&ship);
    RS_bombsSetSettings(bomb_control, &skyhopper_player_bomb_control_params);
    RS_bombsSetNode(bomb_control, 4);
    bombs = new WPNPlayerBomb(ship, &skyhopper_player_bomb_params);
    RS_ownerSetWeaponSlot(this, 2, bombs, 1);
}

// Gives the player's Skyhopper an ion cannon, or takes it away.
void OBJskyHopperPlayer::RS_setIonOn(int is_on)
{
    if (!is_on) {
        if (ion) {
            PLAYERWeaponManager::RS_removeWeapon(ion);
            delete ion;
            delete ion_control;
            ion = 0;
            ion_control = 0;
            PLAYERaiming::RS_start(TARGET_COMPUTER_CRAFT);
        }
        return;
    }
    if (ion_control)
        RS_setIonOn(0);

    R3Object &ship = *this;

    ion_control = new WPNCtrlLaser(RS_getWeapons(), 2);
    ion_control->RS_setOwner(&ship);
    RS_laserSetSettings(ion_control, &skyhopper_player_ion_laser_params, &skyhopper_player_ion_shot_params, &skyhopper_player_ion_aim_limit);
    ion_control->RS_setWeaponType(WEAPON_ID_LASER);
    RS_laserSetMuzzle(ion_control, 2);
    ion = new WPNPlayerIon(ship);
    RS_ownerSetWeaponSlot(this, 1, ion, 2);
    RS_playerIonSetSettings(ion, &skyhopper_player_ion_params);
    PLAYERaiming::RS_start(TARGET_COMPUTER_CRAFT);
}

// Gives the player's Skyhopper rockets, or takes them away. It never has them at the same time as the bombs or the homing rockets.
void OBJskyHopperPlayer::RS_setRocketsOn(int is_on)
{
    if (!is_on) {
        if (rocket) {
            PLAYERWeaponManager::RS_removeWeapon(rocket);
            delete rocket;
            delete rocket_control;
            rocket = 0;
            rocket_control = 0;
        }
        return;
    }
    RS_setBombsOn(0);
    RS_setLockingRocketsOn(0);
    if (rocket_control)
        RS_setRocketsOn(0);

    R3Object &ship = *this;
    WPNbasic &weapons = *this;

    rocket_control = new WPNCtrlRocket(&weapons, 1);
    rocket_control->RS_setOwner(&ship);
    rocket_control->RS_setKind(&skyhopper_player_rocket_shot_params, &skyhopper_player_rocket_homing_params);
    rocket_control->is_unguided = 1;
    rocket_control->flight_pattern = 6;
    rocket_control->RS_setMuzzleNode(3);
    rocket = new WPNplayerRocket(ship, &skyhopper_player_rocket_params);
    RS_ownerSetWeaponSlot(this, 2, rocket, 1);
}

// Gives the player's Skyhopper homing rockets, or takes them away. It never has them at the same time as the bombs or the other
// rockets, and without the ion cannon, which it gets back afterwards.
void OBJskyHopperPlayer::RS_setLockingRocketsOn(int is_on)
{
    if (!is_on) {
        if (locking_rocket) {
            PLAYERWeaponManager::RS_removeWeapon(locking_rocket);
            delete locking_rocket;
            delete locking_control;
            locking_rocket = 0;
            locking_control = 0;
            RS_setIonOn(1);
        }
        return;
    }
    RS_setBombsOn(0);
    RS_setRocketsOn(0);
    if (locking_rocket)
        RS_setLockingRocketsOn(0);
    RS_setIonOn(0);

    R3Object &ship = *this;

    locking_control = new WPNCtrlRocket(RS_getWeapons(), 1);
    locking_control->RS_setOwner(&ship);
    locking_control->RS_setKind(&skyhopper_player_locking_rocket_shot_params, &skyhopper_player_locking_rocket_homing_params);
    locking_control->is_unguided = 1;
    locking_control->flight_pattern = 6;
    locking_control->RS_setMuzzleNode(3);
    locking_rocket = new WPNplayerLockingRocket(ship, &skyhopper_player_locking_rocket_params, *this);
    RS_ownerSetWeaponSlot(this, 2, locking_rocket, 1);
}

PLAYERcraft *PLAYERcockpitSkyHopper::RS_getCraftConst()
{
    return craft;
}

PLAYERcraft *PLAYERcockpitSkyHopper::RS_getCraft()
{
    return craft;
}

PLAYER *PLAYERcamManSkyHopper::RS_getPlayerConst()
{
    return craft;
}

PLAYER *PLAYERcamManSkyHopper::RS_getPlayer()
{
    return craft;
}

void PLAYERcamManSkyHopper::RS_setPlayer(PLAYER *player)
{
    craft = dynamic_cast<PLAYERcraftSkyHopper *>(player);
}

PLAYERconfigEntrySkyHopper::PLAYERconfigEntrySkyHopper()
{
    RS_setDefaults();
}

PLAYERconfigEntrySkyHopper::~PLAYERconfigEntrySkyHopper()
{
}

void PLAYERcockpitSkyHopper::RS_delete()
{
    RS_free();
    delete this;
}

int PLAYERcockpitSkyHopper::RS_init(PLAYERcraft *player)
{
    node_names = &skyhopper_cockpit_parts;
    PLAYERcockpit::RS_init(player);
    panel_displays[3] = 2;
    panel_displays[2] = 3;
    panel_displays[0] = 1;
    panel_displays[1] = 0;
    return 1;
}

void PLAYERcockpitSkyHopper::RS_setCraft(PLAYERcraft *player)
{
    craft = dynamic_cast<PLAYERcraftSkyHopper *>(player);
}

void PLAYERcockpitSkyHopper::RS_reset()
{
    PLAYERcockpit::RS_reset();
}

void PLAYERcockpitSkyHopper::RS_updateParts()
{
}

void PLAYERcraftSkyHopper::RS_createCockpit()
{
    PLAYERcockpitSkyHopper *cockpit = new PLAYERcockpitSkyHopper;

    cockpit->RS_init(this);
    this->cockpit = cockpit;
}

void PLAYERcraftSkyHopper::RS_createCameraManager()
{
    camera_manager = new PLAYERcamManSkyHopper;
    RS_getCameraManager()->RS_init(this);
}

void PLAYERcraftSkyHopper::RS_resetValues(int flags, int mode)
{
    PLAYERcraft::RS_resetValues(flags, mode);
}

void PLAYERcraftSkyHopper::RS_updateSpecialControls(float)
{
    if (RS_getSpeedupTime() >= RS_getCraftConfig()->boost_recharge_time && RS_isSpecialButtonPressed())
        RS_startSpeedup();
}

PLAYERcamManSkyHopper::PLAYERcamManSkyHopper()
{
}

PLAYERcamManSkyHopper::~PLAYERcamManSkyHopper()
{
}

float PLAYERcamManSkyHopper::RS_playerGetDistance()
{
    return distance;
}

// He may change between the cameras that follow him, but not while he aims his bombs.
int PLAYERcamManSkyHopper::RS_canChangeFollowCamera()
{
    return !RS_isBombActive();
}

void PLAYERcamManSkyHopper::RS_initCockpitCamera(CAMERAfollow *camera)
{
    TAGpoint part;

    part.RS_setTarget(cockpit->handle, 5, zero_vector);
    camera->RS_setController(part);
    camera->follow_distance = 0.0f;
    part.RS_setTarget(cockpit->handle, -1, zero_vector);
    camera->RS_setTarget(part);
}

OBJskyHopperPlayer *OBJskyHopperPlayer::RS_create(int type)
{
    return new OBJskyHopperPlayer(type);
}

void OBJskyHopperPlayer::RS_delete()
{
    PLAYERcraft *craft = this;

    craft->RS_free();
    static_cast<OBJcraft *>(this)->RS_free();
    craft->RS_freeModel();
    if (laser)
        delete laser;
    delete this;
}

// Updates a player's Skyhopper for one frame: aiming, the ship itself, then the player. When its bombs are used up, it gets the
// rockets back.
void OBJskyHopperPlayer::RS_update()
{
    RS_aimingUpdateTarget(*this);
    OBJskyHopper::RS_update();
    RS_updatePlayer(frame_seconds);
    if (bombs && bombs->ammo == 0)
        RS_setRocketsOn(1);
}

void OBJskyHopperPlayer::RS_applyVelocity()
{
    RS_moveByVelocity(1, frame_seconds);
}

int OBJskyHopperPlayer::RS_handleMessage(Message *message)
{
    RS_playerHandleMessage(message, 0, 0);
}

void OBJskyHopperPlayer::RS_draw(int unk_arg)
{
    if (RS_isVisible()) {
        R3Object &actor = *this;

        RS_objectDrawModel(actor, unk_arg, actor.model_handle);
    }
}

void OBJskyHopperPlayer::RS_startSpeedup()
{
    RS_playerCraftStartSpeedup(this);
    RS_playSpeedupEffect();
}

// A script gives the player's Skyhopper one of its weapons.
void OBJskyHopperPlayer::RS_userEvent(unsigned int event, int, float)
{
    switch (event) {
    case 0:
        RS_setRocketsOn(1);
        break;
    case 1:
        RS_setBombsOn(1);
        break;
    case 2:
        RS_setLockingRocketsOn(1);
        break;
    }
}

// Weapon 1: the rockets or bombs that he has at the moment, 2: the ion cannon, else the Skyhopper's own laser.
WPNCtrlBase *OBJskyHopperPlayer::RS_getWeapon(int index)
{
    if (index == 1) {
        if (rocket_control)
            return rocket_control;
        if (locking_control)
            return locking_control;
        if (bomb_control)
            return bomb_control;
    }
    if (index == 2) {
        if (ion_control)
            return ion_control;
    }
    return OBJskyHopperWeapons::RS_getWeapon(index);
}

// 3 with the ion cannon, 2 with rockets or bombs, 1 with only the laser.
unsigned int OBJskyHopperPlayer::RS_getWeaponCount()
{
    if (ion_control)
        return 3;
    if (rocket_control || locking_control || bomb_control)
        return 2;
    return 1;
}

// Plays the sound of the player's Skyhopper firing: its laser, its rockets or bombs or its ion cannon, in the version for inside ("int") or outside ("ext") the cockpit.
// Here 0 is the laser, 1 the rockets or bombs and 2 the ion cannon.
void OBJskyHopperPlayer::RS_playWeaponSound(int unk_weapon, void *sound_object, int)
{
    unsigned int weapon = unk_weapon;

    if (RS_isInCockpitView()) {
        switch (weapon) {
        case 0:
            RS_eventPlayAtPlace(sound_object, "player_t16_laser_int");
            break;
        case 1:
            if (rocket_control || locking_control)
                RS_eventPlayAtPlace(sound_object, "player_t16_proton_torpedo_int");
            else
                RS_eventPlayAtPlace(sound_object, "player_t16_bombdrop_int");
            break;
        case 2:
            RS_eventPlayAtPlace(sound_object, "player_t16_ion_fire_int");
            break;
        }
    } else {
        switch (weapon) {
        case 0:
            RS_eventPlayAtPlace(sound_object, "player_t16_laser_ext");
            break;
        case 1:
            if (rocket_control || locking_control)
                RS_eventPlayAtPlace(sound_object, "player_t16_proton_torpedo_ext");
            else
                RS_eventPlayAtPlace(sound_object, "player_t16_bombdrop_ext");
            break;
        case 2:
            RS_eventPlayAtPlace(sound_object, "player_t16_ion_fire_ext");
            break;
        }
    }
}

void OBJskyHopperPlayer::RS_startIonCharge()
{
    if (RS_isInCockpitView())
        RS_eventTurnOnAtObject(*this, "player_t16_ion_load_int");
    else
        RS_eventTurnOnAtObject(*this, "player_t16_ion_load_ext");
    PLAYER::RS_startIonCharge();
}

void OBJskyHopperPlayer::RS_endIonCharge()
{
    if (RS_isInCockpitView())
        RS_eventTurnOffAtObject(*this, "player_t16_ion_load_int");
    else
        RS_eventTurnOffAtObject(*this, "player_t16_ion_load_ext");
    PLAYER::RS_endIonCharge();
}

float OBJskyHopperPlayer::RS_getIonChargeDelay()
{
    return 0.33f;
}

float OBJskyHopperPlayer::RS_getIonChargeTime()
{
    if (ion)
        return RS_playerIonGetChargeTime(ion);
    return 0.0f;
}

extern "C" {

void RS_t16SetPlayerEngineEffect(OBJskyHopperPlayer *player, int is_on)
{
    if (is_on) {
        player->is_inside = 0;
        RS_eventTurnOnAtObject(*player, "player_t16_engine_ext");
    } else if (player->is_inside) {
        RS_eventTurnOffAtObject(*player, "player_t16_engine_int");
    } else {
        RS_eventTurnOffAtObject(*player, "player_t16_engine_ext");
    }
}

void RS_t16SetInsideView(OBJskyHopperPlayer *player, int is_inside)
{
    player->PLAYER::RS_setInsideView(is_inside);
    player->is_inside = is_inside;
    if (is_inside) {
        RS_eventTurnOnAtObject(*player, "player_t16_engine_int");
        RS_eventTurnOffAtObject(*player, "player_t16_engine_ext");
    } else {
        RS_eventTurnOnAtObject(*player, "player_t16_engine_ext");
        RS_eventTurnOffAtObject(*player, "player_t16_engine_int");
    }
}

void RS_t16PlaySpeedupEffect(OBJskyHopperPlayer *player)
{
    if (player->RS_isInCockpitView())
        RS_eventPlayAtObject(*player, "player_t16_speedup_int");
    else
        RS_eventPlayAtObject(*player, "player_t16_speedup_ext");
}

void RS_t16PlayFlybySound(void)
{
    RS_eventPlay("player_t16_flyby");
}

void fn_7F4624FC(OBJskyHopperPlayer *player, float *value_a, float *value_b)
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
