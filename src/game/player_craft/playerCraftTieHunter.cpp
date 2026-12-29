// The classes OBJtieHunterPlayer, PLAYERconfigEntryTieHunter, PLAYERcockpitTieHunter, PLAYERcraftTieHunter and PLAYERcamManTieHunter.

class type_info;
#pragma implementation "OBJtieHunterPlayer"
#pragma implementation "PLAYERconfigEntryTieHunter"
#pragma implementation "PLAYERcockpitTieHunter"
#pragma implementation "PLAYERcraftTieHunter"
#pragma implementation "PLAYERcamManTieHunter"

#include "audio/events.h"
#include "camera/camera.h"
#include "camera/player_camera.h"
#include "characters/character.h"
#include "globals.h"
#include "hud/hud.h"
#include "math_asm.h"
#include "objects/object.h"
#include "player/player.h"
#include "player/player_config.h"
#include "player_craft/cockpit.h"

extern const WPNPlayerLaser::LevelDamages tiehunter_player_laser_damages; // the same for every craft
extern const WPNPlayerLaser::PARABase *const tiehunter_player_laser_levels[4]; // all four are the settings below
extern const int tiehunter_player_target_types;
extern const IonParams tiehunter_player_ion_params;
extern const RocketParams tiehunter_player_rocket_params;
extern const NodeNames tiehunter_cockpit_parts;

// Sets every value of the settings of the TIE hunter: first the general defaults of all craft, then its name and its own
// numbers. At the end it reads what the registry has for it.
void PLAYERconfigEntryTieHunter::RS_setDefaults()
{
    PLAYERconfigEntryCraft::RS_setDefaults();

    RS_gsysStrncpy(name, "tiehunter", sizeof(name));
    name[sizeof(name) - 1] = 0;

    // UNUSED: these seven values are all set again below, three of them to something else.
    yaw_speed = 40.0f;
    pitch_speed = 25.0f;
    min_pitch = -360.0f;
    max_pitch = 360.0f;
    roll_speed = 30.0f;
    min_roll = -40.0f;
    max_roll = 40.0f;
    min_speed = speed_scale * 79.0f;
    max_speed = speed_scale * 250.0f;
    idle_speed = speed_scale * 142.0f;
    accel = max_speed;
    max_accel = accel / 3.0f;
    brake_rate = -max_speed;
    max_brake_rate = brake_rate * 0.25f;
    idle_accel = -brake_rate;
    yaw_speed = 40.0f;
    pitch_speed = 30.0f;
    min_pitch = -360.0f;
    max_pitch = 360.0f;
    roll_speed = 30.0f;
    min_roll = -60.0f;
    max_roll = 60.0f;
    has_droid = 0;
    health = 200.0f;
    cam_dist = 50.0f;
    look_around_pitch_min = -40.0f;
    look_around_pitch_max = 15.0f;
    look_around_turn_min = -50.0f;
    look_around_turn_max = 50.0f;
    unk_a4 = unk_a0 = 100.0f;
    boost_speed_scale = 0.5f;
    boost_agility_scale = 0.8f;
    shows_start = 1;

    RS_loadSettings();
}

// Moves parts 8 and 9 of the cockpit when the ship's wings have moved.
void PLAYERcockpitTieHunter::RS_updateParts()
{
    if (RS_getCraft()->RS_getCameraManager()->RS_isInCockpitView()) {
        SIMAhandler &handler = *this;

        if (RS_getCraft()->wings && RS_getCraft()->wings->RS_getWingPosition() != wing_position) {
            wing_position = RS_getCraft()->wings->RS_getWingPosition();
            RS_simaSetPart(handler, 9, wing_position);
            RS_simaSetPart(handler, 8, wing_position);
        }
        RS_simaUpdateModel(handler);
    }
}

void PLAYERcraftTieHunter::RS_updateSpecialControls(float)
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

// How fast and how agile the ship is, by its wings: faster while they are closed.
void PLAYERcraftTieHunter::RS_updateSpeedFactors(float)
{
    if (RS_playerStateGet(&player_state) == PLAYER_FALLS || RS_playerStateGet(&player_state) == PLAYER_IS_DESTROYED)
        return;
    if (!wings)
        return;

    if (!wings->RS_areWingsOpen() && !wings->RS_areWingsClosed()) {
        float fraction = RS_clamp(wings->RS_getWingPosition(), 0.0f, 1.0f);
        RS_setSpeedFactor(RS_getBoostSpeedScale() * (1.0f - fraction) + 1.0f);
        are_wings_open = 0;
    } else if (wings->RS_areWingsOpen()) {
        RS_setSpeedFactor(1.0f);
        RS_setAgility(RS_getConfigAgility());
        are_wings_open = 1;
    } else {
        RS_setSpeedFactor(RS_getBoostSpeedScale() + 1.0f);
        RS_setAgility(RS_getConfigAgility() * RS_getBoostAgilityScale());
        are_wings_open = 0;
    }
}

// With its wings closed it always flies at its highest speed and faster (boost_speed_scale). Else as every craft.
void PLAYERcraftTieHunter::RS_updateWantedSpeed(float frame_time)
{
    if (!wings)
        PLAYERcraft::RS_updateWantedSpeed(frame_time);
    else if (wings->RS_areWingsOpen() || wings->RS_areWingsOpening())
        PLAYERcraft::RS_updateWantedSpeed(frame_time);
    else
        RS_setWantedSpeed(RS_getConfigMaxSpeed() * (RS_getBoostSpeedScale() + 1.0f));
}

// Sets up the camera that follows the TIE hunter: where it is and what it looks at, both as seen from the ship, and how it moves.
void PLAYERcamManTieHunter::RS_initFollowCamera(CAMERAfollow *camera)
{
    static Vec3 camera_offset = VEC3(0.0f, 6.2f, -20.0f);
    static Vec3 target_offset = VEC3(0.0f, 6.0f, 50.0f);

    TAGpoint controller;

    controller.RS_setTarget(object_handle, -1, camera_offset);
    camera->RS_setController(controller);
    camera->follow_distance = RS_playerGetDistance();

    controller.RS_setTarget(object_handle, -1, target_offset);
    camera->RS_setTarget(controller);
    camera->follow_speed = camera->full_follow_speed = 312.0f;
}

inline void RS_setScale(CAMERAfollow *camera, float size)
{
    camera->follow_speed = camera->full_follow_speed = RS_units(size) * 1.9f;
}

// Sets up the camera that follows the TIE hunter closely: where it is and what it looks at, both as seen from the ship, and how it moves.
void PLAYERcamManTieHunter::RS_initFollowCloseCamera(CAMERAfollow *camera)
{
    static Vec3 camera_offset = VEC3(0.0f, 2.6f, -2.3f);

    TAGpoint controller;

    controller.RS_setTarget(object_handle, -1, camera_offset);
    camera->RS_setController(controller);
    camera->follow_distance = RS_playerGetDistance();
    RS_setScale(camera, 30.0f);

    controller.RS_setTarget(object_handle, -1, zero_vector);
    camera->RS_setTarget(controller);
}

void PLAYERcamManTieHunter::RS_initFollowFarCamera(CAMERAfollow *camera)
{
    Vec3 first;
    first.RS_set(0.0f, 4.0f, RS_units(-6.0f) * 0.75f * 2.0f);
    Vec3 second;
    second.RS_set(0.0f, RS_units(0.75f) * 0.25f, RS_units(6.0f) * 2.0f);
    TAGpoint part;

    part.RS_setTarget(object_handle, -1, first);
    camera->RS_setController(part);
    camera->follow_distance = RS_playerGetDistance();
    camera->follow_speed = camera->full_follow_speed = RS_units(30.0f) * 1.9f;
    part.RS_setTarget(object_handle, -1, second);
    camera->RS_setTarget(part);
}

// Constructor of the player's TIE Hunter: the player, the aiming and the ship are one object.
OBJtieHunterPlayer::OBJtieHunterPlayer(int object_type)
    : PLAYERcraftTieHunter(this), PLAYERaiming(this), OBJtieHunter(object_type)
{
    laser = 0;
    ion = 0;
    rocket = 0;
}

// Sets up the player's TIE Hunter: the ship, the player, its laser, its ion cannon and its rockets, and then the aiming. OBJxWingPlayer::RS_initCraft is the same for craft
// without an ion cannon.
int OBJtieHunterPlayer::RS_initCraft(int index)
{
    static const WPNPlayerLaser::PARABase laser_settings(&tiehunter_player_laser_damages, 600.0f, 6000.0f, 50.0f, 1.0f, 2000.0f, 3.62f,
                                                         0.025f, 0.05f, 1.0f, 2.5f, 0.9f, 0.95f);
    R3Object &ship = *this;

    RS_init();
    RS_setUpPlayer(index);
    ship.tree_item = RS_collideAddObject(&ship);
    RS_objectFindRooms(&ship);

    laser = new WPNPlayerLaser(ship, -1, -1, 0);
    RS_ownerSetWeaponSlot(this, 0, laser, 0);
    RS_playerLaserSetLevelSettings(laser, 0, tiehunter_player_laser_levels);
    RS_playerLaserSetTargetTypes(laser, &tiehunter_player_target_types);

    ion = new WPNPlayerIon(ship);
    RS_ownerSetWeaponSlot(this, 1, ion, 2);
    RS_playerIonSetSettings(ion, &tiehunter_player_ion_params);
    RS_playerIonSetTargetTypes(ion, &tiehunter_player_target_types);

    rocket = new WPNplayerRocket(ship, &tiehunter_player_rocket_params);
    RS_ownerSetWeaponSlot(this, 2, rocket, 1);

    RS_aimingStart(*this, TARGET_COMPUTER_CRAFT);
    return 1;
}

PLAYERcraft *PLAYERcockpitTieHunter::RS_getCraftConst()
{
    return craft;
}

PLAYERcraft *PLAYERcockpitTieHunter::RS_getCraft()
{
    return craft;
}

PLAYER *PLAYERcamManTieHunter::RS_getPlayerConst()
{
    return craft;
}

PLAYER *PLAYERcamManTieHunter::RS_getPlayer()
{
    return craft;
}

void PLAYERcamManTieHunter::RS_setPlayer(PLAYER *player)
{
    craft = dynamic_cast<PLAYERcraftTieHunter *>(player);
}

PLAYERconfigEntryTieHunter::PLAYERconfigEntryTieHunter()
{
    RS_setDefaults();
}

PLAYERconfigEntryTieHunter::~PLAYERconfigEntryTieHunter()
{
}

void PLAYERcockpitTieHunter::RS_delete()
{
    RS_free();
    delete this;
}

// Sets up the cockpit of a TIE hunter for its player, then the targeting display. 11 to 14 are the places of the display's corners in the list of
// model parts at node_names. Always returns 1.
int PLAYERcockpitTieHunter::RS_init(PLAYERcraft *player)
{
    node_names = &tiehunter_cockpit_parts;
    PLAYERcockpit::RS_init(player);
    RS_targetDisplaySetModelParts(&target_display_switch, player->player, 1, 11, 12, 13, 14);
    RS_targetDisplaySetGreen(&target_display_switch, player->player, 1);
    panel_displays[3] = 3;
    panel_displays[2] = 4;
    panel_displays[0] = 1;
    panel_displays[1] = 2;
    return 1;
}

void PLAYERcockpitTieHunter::RS_setCraft(PLAYERcraft *player)
{
    craft = dynamic_cast<PLAYERcraftTieHunter *>(player);
}

// Resets the cockpit: the shared version, then it forgets how far the wings were open.
void PLAYERcockpitTieHunter::RS_reset()
{
    PLAYERcockpit::RS_reset();
    wing_position = 0.0f;
}

PLAYERcraftTieHunter::~PLAYERcraftTieHunter()
{
}

void PLAYERcraftTieHunter::RS_createCockpit()
{
    PLAYERcockpitTieHunter *cockpit = new PLAYERcockpitTieHunter;

    cockpit->RS_init(this);
    this->cockpit = cockpit;
}

void PLAYERcraftTieHunter::RS_createCameraManager()
{
    camera_manager = new PLAYERcamManTieHunter;
    RS_getCameraManager()->RS_init(this);
}

void PLAYERcraftTieHunter::RS_resetValues(int flags, int mode)
{
    PLAYERcraft::RS_resetValues(flags, mode);
}

PLAYERcamManTieHunter::PLAYERcamManTieHunter()
{
}

PLAYERcamManTieHunter::~PLAYERcamManTieHunter()
{
}

float PLAYERcamManTieHunter::RS_getSpeedFactor()
{
    RS_getPlayer()->RS_getSpeedFactor();
}

float PLAYERcamManTieHunter::RS_playerGetDistance()
{
    return distance;
}

void PLAYERcamManTieHunter::RS_initCockpitCamera(CAMERAfollow *camera)
{
    TAGpoint part;

    part.RS_setTarget(cockpit->handle, 10, zero_vector);
    camera->RS_setController(part);
    camera->follow_distance = 0.0f;
    part.RS_setTarget(cockpit->handle, -1, zero_vector);
    camera->RS_setTarget(part);
}

OBJtieHunterPlayer *OBJtieHunterPlayer::RS_create(int type)
{
    return new OBJtieHunterPlayer(type);
}

// Removes the player's TIE Hunter: the player's things, the ship's things, then the weapons and the player himself.
void OBJtieHunterPlayer::RS_delete()
{
    PLAYERcraft *craft = this;

    craft->RS_free();
    static_cast<OBJcraft &>(*this).RS_free();
    craft->RS_freeModel();
    if (laser)
        delete laser;
    if (ion)
        delete ion;
    delete rocket;
    delete this;
}

void OBJtieHunterPlayer::RS_update()
{
    RS_aimingUpdate(*this);
    OBJtieHunter::RS_update();
    RS_updatePlayer(frame_seconds);
}

void OBJtieHunterPlayer::RS_applyVelocity()
{
    RS_moveByVelocity(1, frame_seconds);
}

int OBJtieHunterPlayer::RS_handleMessage(Message *message)
{
    return RS_playerHandleMessage(message, 0, 0);
}

void OBJtieHunterPlayer::RS_draw(int unk_arg)
{
    if (RS_isVisible()) {
        R3Object &actor = *this;

        RS_objectDrawModel(actor, unk_arg, actor.model_handle);
    }
}

void OBJtieHunterPlayer::RS_startSpeedup()
{
    return RS_playSpeedupEffect();
}

// Plays the sound of a player's craft with three weapons firing, in the version for inside ("int") or outside ("ext") the cockpit.
void OBJtieHunterPlayer::RS_playWeaponSound(int unk_weapon, void *sound_object, int)
{
    unsigned int weapon = unk_weapon;

    if (RS_isInCockpitView()) {
        switch (weapon) {
        case 0:
            RS_eventPlayAtPlace(sound_object, "player_tiehunter_laser_int");
            break;
        case 1:
            RS_eventPlayAtPlace(sound_object, "player_tiehunter_missile_int");
            break;
        case 2:
            RS_eventPlayAtPlace(sound_object, "player_tiehunter_ion_fire_int");
            break;
        }
    } else {
        switch (weapon) {
        case 0:
            RS_eventPlayAtPlace(sound_object, "player_tiehunter_laser_ext");
            break;
        case 1:
            RS_eventPlayAtPlace(sound_object, "player_tiehunter_missile_ext");
            break;
        case 2:
            RS_eventPlayAtPlace(sound_object, "player_tiehunter_ion_fire_ext");
            break;
        }
    }
}

extern "C" {

void RS_tiehunterSetInsideView(OBJtieHunterPlayer *player, int is_inside)
{
    player->PLAYER::RS_setInsideView(is_inside);
    player->is_inside = is_inside;
    if (is_inside) {
        RS_eventTurnOnAtObject(*player, "player_tiehunter_engine_int");
        RS_eventTurnOffAtObject(*player, "player_tiehunter_engine_ext");
    } else {
        RS_eventTurnOnAtObject(*player, "player_tiehunter_engine_ext");
        RS_eventTurnOffAtObject(*player, "player_tiehunter_engine_int");
    }
}

void RS_tiehunterSetPlayerEngineEffect(OBJtieHunterPlayer *player, int is_on)
{
    if (is_on) {
        player->is_inside = 0;
        RS_eventTurnOnAtObject(*player, "player_tiehunter_engine_ext");
    } else if (player->is_inside) {
        RS_eventTurnOffAtObject(*player, "player_tiehunter_engine_int");
    } else {
        RS_eventTurnOffAtObject(*player, "player_tiehunter_engine_ext");
    }
}

void RS_tiehunterPlayWingOpenEffect(OBJtieHunterPlayer *player)
{
    if (player->RS_isInCockpitView())
        RS_eventPlayAtObject(*player, "player_tiehunter_wing_open_int");
    else
        RS_eventPlayAtObject(*player, "player_tiehunter_wing_open_ext");
}

void RS_tiehunterPlayWingCloseEffect(OBJtieHunterPlayer *player)
{
    if (player->RS_isInCockpitView())
        RS_eventPlayAtObject(*player, "player_tiehunter_wing_close_int");
    else
        RS_eventPlayAtObject(*player, "player_tiehunter_wing_close_ext");
}

void RS_tiehunterPlaySpeedupEffect(OBJtieHunterPlayer *player)
{
    if (player->RS_isInCockpitView())
        RS_eventPlayAtObject(*player, "player_tiehunter_speedup_int");
    else
        RS_eventPlayAtObject(*player, "player_tiehunter_speedup_ext");
}

void RS_tiehunterPlayFlybySound(void)
{
    RS_eventPlay("player_tiehunter_flyby");
}

}

void OBJtieHunterPlayer::RS_startIonCharge()
{
    if (RS_isInCockpitView())
        RS_eventTurnOnAtObject(*this, "player_tiehunter_ion_load_int");
    else
        RS_eventTurnOnAtObject(*this, "player_tiehunter_ion_load_ext");
    PLAYER::RS_startIonCharge();
}

void OBJtieHunterPlayer::RS_endIonCharge()
{
    if (RS_isInCockpitView())
        RS_eventTurnOffAtObject(*this, "player_tiehunter_ion_load_int");
    else
        RS_eventTurnOffAtObject(*this, "player_tiehunter_ion_load_ext");
    PLAYER::RS_endIonCharge();
}

extern "C" {

void fn_7F46BE94(OBJtieHunterPlayer *player, float *value_a, float *value_b)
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

float OBJtieHunterPlayer::RS_getIonChargeTime()
{
    if (ion)
        return RS_playerIonGetChargeTime(ion);
    return 0.0f;
}
