// The classes OBJyWingPlayer, PLAYERconfigEntryYWing, PLAYERcockpitYWing, PLAYERcraftYWing and PLAYERcamManYWing.

class type_info;
#pragma implementation "OBJyWingPlayer"
#pragma implementation "PLAYERconfigEntryYWing"
#pragma implementation "PLAYERcockpitYWing"
#pragma implementation "PLAYERcraftYWing"
#pragma implementation "PLAYERcamManYWing"

#include "audio/events.h"
#include "camera/camera.h"
#include "camera/player_camera.h"
#include "globals.h"
#include "main/saved_game.h"
#include "objects/object.h"
#include "player/player.h"
#include "player/player_config.h"
#include "player_craft/cockpit.h"
#include "player_craft/craft_config.h"

extern const WPNPlayerLaser::LevelDamages ywing_player_laser_level_damages; // the same for every craft
extern const WPNPlayerLaser::PARABase *const ywing_player_laser_levels[4]; // all four are the settings below
extern const int ywing_player_target_types;
extern const IonParams ywing_player_ion_params;
extern const RocketShotParams ywing_player_rocket_shot_params;
extern const RocketHomingParams ywing_player_rocket_homing_params;
extern const RocketParams ywing_player_rocket_params;
extern const PlayerBombParams ywing_player_bomb_params;
extern const int ywing_player_rocket_ports[2]; // the ports of its rockets
extern const NodeNames ywing_cockpit_parts;

PLAYERcraftYWing::~PLAYERcraftYWing()
{
}

// Sets every value of the settings of the Y-wing: first the general defaults of all craft, then its name and its own numbers.
void PLAYERconfigEntryYWing::RS_setDefaults()
{
    PLAYERconfigEntryCraft::RS_setDefaults();

    RS_gsysStrncpy(name, "ywing", sizeof(name));
    name[sizeof(name) - 1] = 0;

    min_speed = speed_scale * RS_units(12.0f);
    idle_speed = speed_scale * RS_units(16.0f);
    max_speed = speed_scale * RS_units(25.0f);
    accel = max_speed / 3.0f;
    max_accel = accel / 3.0f;
    brake_rate = -accel * 1.5f;
    max_brake_rate = brake_rate * 0.125f;
    idle_accel = -brake_rate;
    yaw_speed = 48.0f;
    pitch_speed = 28.0f;
    min_pitch = -360.0f;
    max_pitch = 360.0f;
    roll_speed = 32.0f;
    min_roll = -60.0f;
    max_roll = 60.0f;
    agility = 1.3f;
    roll_agility = 2.0f;
    has_droid = 1;
    health = RS_craftHealth(350.0f);
    track_count = 1;
    cam_dist = 50.0f;
    look_around_pitch_min = -40.0f;
    look_around_pitch_max = 15.0f;
    look_around_turn_min = -80.0f;
    look_around_turn_max = 80.0f;
    unk_a4 = unk_a0 = 100.0f;
    tight_turn_yaw_scale = tight_turn_roll_scale = 1.5f;
    shows_start = 1;

    RS_loadSettings();
}

// Behind the craft, looking at a place in front of it.
void PLAYERcamManYWing::RS_initFollowCamera(CAMERAfollow *camera)
{
    static Vec3 camera_offset = VEC3(0.0f, 4.2f, -5.0f);
    static Vec3 target_offset = VEC3(0.0f, 1.6f, 30.0f);

    TAGpoint controller;

    controller.RS_setTarget(object_handle, -1, camera_offset);
    camera->RS_setController(controller);
    camera->follow_distance = RS_playerGetDistance();

    controller.RS_setTarget(object_handle, -1, target_offset);
    camera->RS_setTarget(controller);
    camera->follow_distance = RS_playerGetDistance();
    camera->follow_speed = camera->full_follow_speed = 216.0f;
}

// Gives a camera its settings from the player's Y-wing: a part placed at a fixed offset, the manager's RS_playerGetDistance, two angles and a part without an offset. See
// PLAYERcamManImperialShuttle::RS_initFollowCloseCamera for the shuttle.
void PLAYERcamManYWing::RS_initFollowCloseCamera(CAMERAfollow *camera)
{
    Vec3 offset = VEC3(0.0f, 2.6f, -8.3f);
    TAGpoint part;

    part.RS_setTarget(object_handle, -1, offset);
    camera->RS_setController(part);
    camera->follow_distance = RS_playerGetDistance();
    camera->follow_speed = camera->full_follow_speed = 340.0f;
    part.RS_setTarget(object_handle, -1, zero_vector);
    camera->RS_setTarget(part);
}

void PLAYERcamManYWing::RS_initFollowFarCamera(CAMERAfollow *camera)
{
    float back = -6.0f;
    float scale = 7.3125f;
    float ratio = 0.75f;
    Vec3 first;
    first.RS_set(0.0f, 4.0f, back * scale * ratio * 2.0f);
    float height = scale * ratio * 0.25f;
    float front = 6.0f;
    Vec3 second;
    second.RS_set(0.0f, height, front * scale * 2.0f);
    TAGpoint part;

    part.RS_setTarget(object_handle, -1, first);
    camera->RS_setController(part);
    camera->follow_distance = RS_playerGetDistance();
    camera->follow_speed = camera->full_follow_speed = 208.0f;
    part.RS_setTarget(object_handle, -1, second);
    camera->RS_setTarget(part);
}

void PLAYERcamManYWing::RS_initBombCamera(CAMERAfollow *camera)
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

// Removes a player's Y-wing: the player's things, the ship's things, then the weapons and the player himself.
void OBJyWingPlayer::RS_delete()
{
    PLAYERcraft *craft = this;

    craft->RS_free();
    static_cast<OBJcraft *>(this)->RS_free();
    craft->RS_freeModel();
    if (laser)
        delete laser;
    if (ion)
        delete ion;
    delete bombs;
    delete rocket;
    if (rocket_control)
        delete rocket_control;
    delete this;
}

// Sets up the player's Y-wing: the ship, the player, its laser, its ion cannon and its rockets or bombs, and then the aiming. It has rockets if a flag of the game's
// state says so, and in a multiplayer level if its settings name a kind of rockets. See OBJbWingPlayer::RS_initCraft for the B-wing's.
int OBJyWingPlayer::RS_initCraft(int index)
{
    static const WPNPlayerLaser::PARABase laser_settings(&ywing_player_laser_level_damages, 600.0f, 6000.0f, 50.0f, 1.0f, 2000.0f, 3.62f,
                                                         0.05f, 0.075f, 1.0f, 2.5f, 0.9f, 0.95f);
    R3Object &ship = *this;
    PLAYERcraft *craft = this;

    RS_init();
    RS_setUpPlayer(index);
    ship.tree_item = RS_collideAddObject(&ship);
    RS_objectFindRooms(&ship);

    laser = new WPNPlayerLaser(ship, -1, -1, 0);
    RS_ownerSetWeaponSlot(this, 0, laser, 0);
    RS_playerLaserSetLevelSettings(laser, 0, ywing_player_laser_levels);
    RS_playerLaserSetTargetTypes(laser, &ywing_player_target_types);

    ion = new WPNPlayerIon(ship);
    RS_ownerSetWeaponSlot(this, 1, ion, 2);
    RS_playerIonSetSettings(ion, &ywing_player_ion_params);
    RS_playerIonSetTargetTypes(ion, &ywing_player_target_types);

    bombs = 0;
    rocket = 0;

    int has_rockets = (current_game->flags & 0x10) != 0;
    const VersusSettings *versus = RS_saveGetVersusRules(&current_saved_game, -1);

    if (versus) {
        switch (versus->second_kinds[craft->player]) {
        case 0:
        case 1:
        case 2:
            has_rockets = 1;
            break;
        }
    }

    R3Object &owner = *this;

    if (has_rockets) {
        rocket_control = new WPNCtrlRocketPorts(RS_getWeapons(), 1, 2, ywing_player_rocket_ports);
        rocket_control->RS_setOwner(&owner);
        rocket_control->RS_setKind(&ywing_player_rocket_shot_params, &ywing_player_rocket_homing_params);
        rocket_control->is_unguided = 1;
        rocket_control->flight_pattern = 6;
        rocket = new WPNplayerRocket(owner, &ywing_player_rocket_params);
        RS_ownerSetWeaponSlot(this, 2, rocket, 1);
    } else {
        bombs = new WPNPlayerBomb(owner, &ywing_player_bomb_params);
        RS_ownerSetWeaponSlot(this, 2, bombs, 1);
    }

    RS_aimingStart(*this, TARGET_COMPUTER_CRAFT);
    return 1;
}

PLAYERcraft *PLAYERcockpitYWing::RS_getCraftConst()
{
    return craft;
}

PLAYERcraft *PLAYERcockpitYWing::RS_getCraft()
{
    return craft;
}

PLAYER *PLAYERcamManYWing::RS_getPlayerConst()
{
    return craft;
}

PLAYER *PLAYERcamManYWing::RS_getPlayer()
{
    return craft;
}

void PLAYERcamManYWing::RS_setPlayer(PLAYER *player)
{
    craft = dynamic_cast<PLAYERcraftYWing *>(player);
}

PLAYERconfigEntryYWing::PLAYERconfigEntryYWing()
{
    RS_setDefaults();
}

PLAYERconfigEntryYWing::~PLAYERconfigEntryYWing()
{
}

void PLAYERcockpitYWing::RS_delete()
{
    RS_free();
    delete this;
}

int PLAYERcockpitYWing::RS_init(PLAYERcraft *player)
{
    node_names = &ywing_cockpit_parts;
    PLAYERcockpit::RS_init(player);
    panel_displays[3] = 3;
    panel_displays[2] = 2;
    panel_displays[0] = 0;
    panel_displays[1] = 1;
    return 1;
}

void PLAYERcockpitYWing::RS_setCraft(PLAYERcraft *player)
{
    craft = dynamic_cast<PLAYERcraftYWing *>(player);
}

void PLAYERcockpitYWing::RS_reset()
{
    PLAYERcockpit::RS_reset();
}

void PLAYERcockpitYWing::RS_updateParts()
{
}

void PLAYERcraftYWing::RS_createCockpit()
{
    PLAYERcockpitYWing *cockpit = new PLAYERcockpitYWing;

    cockpit->RS_init(this);
    this->cockpit = cockpit;
}

void PLAYERcraftYWing::RS_createCameraManager()
{
    camera_manager = new PLAYERcamManYWing;
    RS_getCameraManager()->RS_init(this);
}

void PLAYERcraftYWing::RS_resetValues(int flags, int mode)
{
    PLAYERcraft::RS_resetValues(flags, mode);
}

void PLAYERcraftYWing::RS_updateSpecialControls(float)
{
}

void PLAYERcraftYWing::RS_updateSpeedFactors(float)
{
}

PLAYERcamManYWing::PLAYERcamManYWing()
{
}

PLAYERcamManYWing::~PLAYERcamManYWing()
{
}

float PLAYERcamManYWing::RS_getSpeedFactor()
{
    RS_getPlayer()->RS_getSpeedFactor();
}

float PLAYERcamManYWing::RS_playerGetDistance()
{
    return distance;
}

// He may change between the cameras that follow him, but not while he aims his bombs.
int PLAYERcamManYWing::RS_canChangeFollowCamera()
{
    return !RS_isBombActive();
}

void PLAYERcamManYWing::RS_initCockpitCamera(CAMERAfollow *camera)
{
    TAGpoint part;

    part.RS_setTarget(cockpit->handle, 5, zero_vector);
    camera->RS_setController(part);
    camera->follow_distance = 0.0f;
    part.RS_setTarget(cockpit->handle, -1, zero_vector);
    camera->RS_setTarget(part);
}

OBJyWingPlayer *OBJyWingPlayer::RS_create(int type)
{
    return new OBJyWingPlayer(type);
}

void OBJyWingPlayer::RS_update()
{
    RS_aimingUpdate(*this);
    OBJyWing::RS_update();
    RS_updatePlayer(frame_seconds);
}

void OBJyWingPlayer::RS_applyVelocity()
{
    RS_moveByVelocity(1, frame_seconds);
}

int OBJyWingPlayer::RS_handleMessage(Message *message)
{
    RS_playerHandleMessage(message, 0, 0);
}

void OBJyWingPlayer::RS_draw(int unk_arg)
{
    if (RS_isVisible()) {
        R3Object &actor = *this;

        RS_objectDrawModel(actor, unk_arg, actor.model_handle);
    }
}

// Hands the player's Y-wing over to its weapons as their owner; only the Y-wing's own weapons are set up here.
void OBJyWingPlayer::RS_initWeapons(R3Object *owner)
{
    OBJyWingWeapons &weapons = *this;

    weapons.OBJyWingWeapons::RS_initWeapons(owner);
}

// Weapon 1: the rockets if he has them, else that of the Y-wing.
WPNCtrlBase *OBJyWingPlayer::RS_getWeapon(int index)
{
    if (index == 1) {
        if (rocket_control)
            return rocket_control;
    }
    return OBJyWingWeapons::RS_getWeapon(index);
}

int OBJyWingPlayer::RS_fireWeapon(int index)
{
    OBJyWingWeapons &weapons = *this;

    return weapons.OBJyWingWeapons::RS_fireWeapon(index);
}

// Plays the sound of the player's Y-wing firing: its laser, its rockets or bombs or its ion cannon, in the version for inside ("int") or outside ("ext") the cockpit. The
// flag of the game's state says which of the two it has, see OBJyWingPlayer::RS_initCraft. weapon: the index of the ship's own weapon (WPNbasic::RS_getWeapon), which differs
// from ship to ship. Here 0 is the laser, 1 the rockets or bombs and 2 the ion cannon.
void OBJyWingPlayer::RS_playWeaponSound(int unk_weapon, void *sound_object, int)
{
    unsigned int weapon = unk_weapon;

    if (RS_isInCockpitView()) {
        switch (weapon) {
        case 0:
            RS_eventPlayAtPlace(sound_object, "player_ywing_laser_int");
            break;
        case 1:
            if (current_game->flags & 0x10)
                RS_eventPlayAtPlace(sound_object, "player_ywing_proton_torpedo_int");
            else
                RS_eventPlayAtPlace(sound_object, "player_ywing_bombdrop_int");
            break;
        case 2:
            RS_eventPlayAtPlace(sound_object, "player_ywing_ion_fire_int");
            break;
        }
    } else {
        switch (weapon) {
        case 0:
            RS_eventPlayAtPlace(sound_object, "player_ywing_laser_ext");
            break;
        case 1:
            if (current_game->flags & 0x10)
                RS_eventPlayAtPlace(sound_object, "player_ywing_proton_torpedo_ext");
            else
                RS_eventPlayAtPlace(sound_object, "player_ywing_bombdrop_ext");
            break;
        case 2:
            RS_eventPlayAtPlace(sound_object, "player_ywing_ion_fire_ext");
            break;
        }
    }
}

// Starts or stops the Y-wing's engine effect. is_inside is set after the start.
void OBJyWingPlayer::RS_setSoundOn(int is_on)
{
    if (is_on) {
        RS_eventTurnOnAtObject(*this, "player_ywing_engine_ext");
        is_inside = 0;
    } else if (is_inside) {
        RS_eventTurnOffAtObject(*this, "player_ywing_engine_int");
    } else {
        RS_eventTurnOffAtObject(*this, "player_ywing_engine_ext");
    }
}

extern "C" {

// Swaps the Y-wing's outside engine effect ("ext") for its inside one ("int"), or back.
void RS_ywingSetInsideView(OBJyWingPlayer *player, int is_inside)
{
    player->PLAYER::RS_setInsideView(is_inside);
    player->is_inside = is_inside;
    if (is_inside) {
        RS_eventTurnOnAtObject(*player, "player_ywing_engine_int");
        RS_eventTurnOffAtObject(*player, "player_ywing_engine_ext");
    } else {
        RS_eventTurnOnAtObject(*player, "player_ywing_engine_ext");
        RS_eventTurnOffAtObject(*player, "player_ywing_engine_int");
    }
}

}

void OBJyWingPlayer::RS_startIonCharge()
{
    if (RS_isInCockpitView())
        RS_eventTurnOnAtObject(*this, "player_ywing_ion_load_int");
    else
        RS_eventTurnOnAtObject(*this, "player_ywing_ion_load_ext");
    PLAYER::RS_startIonCharge();
}

void OBJyWingPlayer::RS_endIonCharge()
{
    if (RS_isInCockpitView())
        RS_eventTurnOffAtObject(*this, "player_ywing_ion_load_int");
    else
        RS_eventTurnOffAtObject(*this, "player_ywing_ion_load_ext");
    PLAYER::RS_endIonCharge();
}

extern "C" {

void RS_ywingPlayFlybySound(void)
{
    RS_eventPlay("player_ywing_flyby");
}

void fn_7F466B0C(OBJyWingPlayer *player, float *value_a, float *value_b)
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

// How long the ion cannon of a player's Y-wing takes to charge, or 0 without one.
float OBJyWingPlayer::RS_getIonChargeTime()
{
    if (ion)
        return RS_playerIonGetChargeTime(ion);
    return 0.0f;
}
