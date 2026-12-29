// The classes OBJimperialShuttlePlayer, PLAYERconfigEntryImperialShuttle, PLAYERcockpitImperialShuttle, PLAYERcraftImperialShuttle and
// PLAYERcamManImperialShuttle.

class type_info;
#pragma implementation "OBJimperialShuttlePlayer"
#pragma implementation "PLAYERconfigEntryImperialShuttle"
#pragma implementation "PLAYERcockpitImperialShuttle"
#pragma implementation "PLAYERcraftImperialShuttle"
#pragma implementation "PLAYERcamManImperialShuttle"

#include "audio/events.h"
#include "camera/camera.h"
#include "camera/player_camera.h"
#include "globals.h"
#include "graphics/view.h"
#include "math_asm.h"
#include "objects/object.h"
#include "player/mml_misc.h"
#include "player/player.h"
#include "player/player_config.h"
#include "player_craft/cockpit.h"
#include "player_craft/craft_config.h"
#include "player_craft/gun_handler.h"

extern const WPNPlayerLaser::LevelDamages imperial_shuttle_player_laser_level_damages; // the same for every craft
extern const WPNPlayerLaser::PARABase *const imperial_shuttle_player_laser_levels[4]; // all four are the settings below
extern const int imperial_shuttle_player_target_types;
extern const NodeNames imperial_shuttle_cockpit_parts;

// Sets every value of the settings of the Imperial shuttle: first the general defaults of all craft, then its name and its own
// numbers. At the end it reads what the registry has for it.
void PLAYERconfigEntryImperialShuttle::RS_setDefaults()
{
    PLAYERconfigEntryCraft::RS_setDefaults();

    RS_gsysStrncpy(name, "shuttle", sizeof(name));
    name[sizeof(name) - 1] = 0;

    float lowest_speed = RS_units(10.0f) * 0.8f;
    float highest_speed = RS_units(18.0f);
    float unk_14 = RS_units(12.0f) * 0.9f;
    min_speed = speed_scale * lowest_speed;
    max_speed = speed_scale * highest_speed;
    idle_speed = speed_scale * unk_14;
    accel = max_speed * 0.5f;
    max_accel = accel * 0.25f;
    brake_rate = -max_speed * 0.5f;
    max_brake_rate = brake_rate * 0.25f;
    idle_accel = -brake_rate * 0.25f;
    yaw_speed = 32.0f;
    pitch_speed = 20.0f;
    min_pitch = -360.0f;
    max_pitch = 360.0f;
    roll_speed = 18.0f;
    min_roll = -40.0f;
    max_roll = 40.0f;
    has_droid = 0;
    health = RS_craftHealth(150.0f);
    cam_dist = 50.0f;
    look_around_pitch_min = -40.0f;
    look_around_pitch_max = 15.0f;
    look_around_turn_min = -110.0f;
    look_around_turn_max = 50.0f;
    unk_a4 = unk_a0 = 100.0f;
    boost_speed_scale = 0.8f;
    boost_agility_scale = 0.8f;

    RS_loadSettings();
}

// Looks which parts of the ship have moved, passes them on to its own model and updates that.
void PLAYERcockpitImperialShuttle::RS_showShipParts()
{
    OBJimperialShuttlePlayer *player = dynamic_cast<OBJimperialShuttlePlayer *>(RS_getCraft());
    OBJimperialShuttle &ship = *player;

    RS_show(this, shown_parts[0], ship.gun_part_values[0]);
    RS_show(this, shown_parts[1], ship.gun_part_values[1]);
    RS_show(this, shown_parts[2], ship.gun_part_values[2]);
    RS_show(this, shown_parts[3], ship.gun_part_values[3]);
    RS_show(this, shown_parts[4], ship.gun_part_values[4]);
    RS_show(this, shown_parts[5], ship.gun_part_values[5]);
    if (player->wings)
        RS_show(this, wing_position, player->wings->RS_getWingPosition());
    else
        RS_show(this, wing_position, 0.0f);

    SIMAhandler &handler = *this;

    if (is_changed) {
        RS_simaSetPart(handler, 11, shown_parts[0]);
        RS_simaSetPart(handler, 12, shown_parts[1]);
        RS_simaSetPart(handler, 13, shown_parts[2]);
        RS_simaSetPart(handler, 14, shown_parts[3]);
        RS_simaSetPart(handler, 15, shown_parts[4]);
        RS_simaSetPart(handler, 16, shown_parts[5]);
        RS_simaSetPart(handler, 10, wing_position);
        is_changed = 0;
    }
    RS_simaUpdateModel(handler);
}

// Opens and closes the wings of the player's Imperial shuttle: the special button only opens them, and only once they are closed completely; the left
// trigger only closes them, and only once they are open completely.
void PLAYERcraftImperialShuttle::RS_updateSpecialControls(float)
{
    if (!wings)
        return;

    if ((RS_isSpecialButtonPressed() && wings->RS_areWingsClosed())
        || (RS_getInput()->RS_getButton(BUTTON_L) != 0.0f && wings->RS_areWingsOpen())) {
        RS_rumbleStart(rumble, RUMBLE_SPECIAL);
        if (wings->RS_areWingsOpen())
            wings->RS_closeWings();
        else
            wings->RS_openWings();
    }
}

// Sets how fast the player's Imperial shuttle flies from the position of its wings: it is faster while they are open. See
// PLAYERcraftBWing::RS_updateSpeedFactors for the B-wing.
void PLAYERcraftImperialShuttle::RS_updateSpeedFactors(float)
{
    if (!wings)
        return;

    if (!wings->RS_areWingsOpen() && !wings->RS_areWingsClosed()) {
        float fraction = wings->RS_getWingPosition();
        RS_setSpeedFactor(RS_getBoostSpeedScale() * fraction + 1.0f);
        RS_setAgility(RS_lerp(RS_getConfigAgility() * RS_getBoostAgilityScale(), RS_getConfigAgility(), fraction));
        are_wings_open = 0;
    } else if (wings->RS_areWingsOpen()) {
        RS_setSpeedFactor(RS_getBoostSpeedScale() + 1.0f);
        RS_setAgility(RS_getConfigAgility() * RS_getBoostAgilityScale());
        are_wings_open = 0;
    } else {
        RS_setSpeedFactor(1.0f);
        RS_setAgility(RS_getConfigAgility());
        are_wings_open = 1;
    }
}

// Behind the craft, looking at a place in front of it.
void PLAYERcamManImperialShuttle::RS_initFollowCamera(CAMERAfollow *camera)
{
    static Vec3 camera_offset = VEC3(0.0f, 5.0f, -65.0f);
    static Vec3 target_offset = VEC3(0.0f, 3.0f, 31.0f);

    TAGpoint controller;

    controller.RS_setTarget(object_handle, -1, camera_offset);
    camera->RS_setController(controller);
    camera->follow_distance = RS_playerGetDistance();

    controller.RS_setTarget(object_handle, -1, target_offset);
    camera->RS_setTarget(controller);
    camera->follow_distance = RS_playerGetDistance();
    camera->follow_speed = camera->full_follow_speed = 312.0f;
}

void PLAYERcamManImperialShuttle::RS_initFollowCloseCamera(CAMERAfollow *camera)
{
    Vec3 offset;
    offset.RS_set(0.0f, RS_quarterUnits(1.95f), -30.0f);
    TAGpoint part;

    part.RS_setTarget(object_handle, -1, offset);
    camera->RS_setController(part);
    camera->follow_distance = RS_playerGetDistance();
    camera->follow_speed = camera->full_follow_speed = 312.0f;
    part.RS_setTarget(object_handle, -1, zero_vector);
    camera->RS_setTarget(part);
}

void PLAYERcamManImperialShuttle::RS_initFollowFarCamera(CAMERAfollow *camera)
{
    Vec3 first;
    first.RS_set(0.0f, RS_quarterUnits(3.5f), -130.0f);
    Vec3 second;
    second.RS_set(0.0f, RS_quarterUnits(0.75f), RS_units(5.0f) * 2.0f);
    TAGpoint part;

    part.RS_setTarget(object_handle, -1, first);
    camera->RS_setController(part);
    camera->follow_distance = RS_playerGetDistance();
    camera->follow_speed = camera->full_follow_speed = 273.0f;
    part.RS_setTarget(object_handle, -1, second);
    camera->RS_setTarget(part);
}

// Sets up the player's Imperial shuttle: the ship, the player, its laser and the one that fires backwards, and then the aiming. See OBJxWingPlayer::RS_initCraft for the
// X-wing's.
int OBJimperialShuttlePlayer::RS_initCraft(int index)
{
    static const WPNPlayerLaser::PARABase laser_settings(&imperial_shuttle_player_laser_level_damages, 600.0f, 6000.0f, 50.0f, 1.0f, 2000.0f, 3.62f,
                                                         0.03f, 0.06f, 1.0f, 2.5f, 0.9f, 0.95f);
    R3Object &ship = *this;

    OBJimperialShuttle::RS_init();
    RS_setUpPlayer(index);
    ship.tree_item = RS_collideAddObject(&ship);
    RS_objectFindRooms(&ship);

    laser = new WPNPlayerLaser(ship, -1, -1, 0);
    RS_ownerSetWeaponSlot(this, 0, laser, 0);
    RS_playerLaserSetLevelSettings(laser, 0, imperial_shuttle_player_laser_levels);
    RS_playerLaserSetTargetTypes(laser, &imperial_shuttle_player_target_types);

    rear_laser = new WPNPlayerLaser(ship, -1, -1, 0);
    RS_ownerSetWeaponSlot(this, 1, rear_laser, 1);
    RS_playerLaserSetLevelSettings(rear_laser, 0, imperial_shuttle_player_laser_levels);
    RS_playerLaserSetTargetTypes(rear_laser, &imperial_shuttle_player_target_types);
    rear_laser->is_second_trigger = 0;

    RS_aimingStart(*this, TARGET_COMPUTER_CRAFT);
    return 1;
}

// Makes the gun of the player's Imperial shuttle that turns by itself.
void OBJimperialShuttlePlayer::RS_createGuns()
{
    PLAYERcraft::RS_createGuns();

    PLAYERgunHandler *gun = new PLAYERgunHandler(this);

    gun->muzzle = 8;
    gun->RS_setLimits(0.62f);
    gun->range = 500.0f;
    gun->ahead_axis = 5;
    RS_getGuns().RS_add(gun);
}

// Aims the gun at its back that turns by itself and turns two parts of the model with it.
void OBJimperialShuttlePlayer::RS_updateGuns(float seconds)
{
    if (RS_getPassenger())
        return;

    Vec3 direction = transform.rotation[2];

    direction.RS_setNegative(direction);
    for (unsigned int i = 0; i < RS_getGunCount(); i++) {
        int target_handle = RS_getGun(i)->RS_findTarget(&direction);

        if (target_handle != -1)
            RS_getGun(i)->RS_aimAt(target_handle);
        else
            RS_getGun(i)->RS_aimAlong(&direction);
        RS_getGun(i)->RS_turn(seconds, 0);
    }

    OBJimperialShuttle &ship = *this;
    float angle = -RS_toRadians(RS_getGun(0)->first_angle);

    if (ship.gun_part_values[1] != angle) {
        ship.gun_part_values[1] = angle;
        ship.are_gun_parts_changed = 1;
    }
    float other_angle = RS_toRadians(RS_wrapDegrees(RS_getGun(0)->second_angle + 180.0f));
    if (ship.gun_part_values[0] != other_angle) {
        ship.gun_part_values[0] = other_angle;
        ship.are_gun_parts_changed = 1;
    }
}

PLAYERcraft *PLAYERcockpitImperialShuttle::RS_getCraftConst()
{
    return craft;
}

PLAYERcraft *PLAYERcockpitImperialShuttle::RS_getCraft()
{
    return craft;
}

PLAYER *PLAYERcamManImperialShuttle::RS_getPlayerConst()
{
    return craft;
}

PLAYER *PLAYERcamManImperialShuttle::RS_getPlayer()
{
    return craft;
}

void PLAYERcamManImperialShuttle::RS_setPlayer(PLAYER *player)
{
    craft = dynamic_cast<PLAYERcraftImperialShuttle *>(player);
}

PLAYERconfigEntryImperialShuttle::PLAYERconfigEntryImperialShuttle()
{
    RS_setDefaults();
}

PLAYERconfigEntryImperialShuttle::~PLAYERconfigEntryImperialShuttle()
{
}

void PLAYERcockpitImperialShuttle::RS_delete()
{
    RS_free();
    delete this;
}

// Sets up the cockpit of the Imperial shuttle for its player: names the parts of its model, runs the shared version, says on
// which of its displays each panel of the HUD is, and sets its moving
// parts back. Always returns 1.
int PLAYERcockpitImperialShuttle::RS_init(PLAYERcraft *player)
{
    node_names = &imperial_shuttle_cockpit_parts;
    PLAYERcockpit::RS_init(player);
    panel_displays[3] = 2;
    panel_displays[2] = 3;
    panel_displays[0] = 0;
    panel_displays[1] = 1;
    is_changed = 1;
    shown_parts[0] = 0.0f;
    shown_parts[1] = 0.0f;
    shown_parts[2] = 0.0f;
    shown_parts[3] = 0.0f;
    shown_parts[4] = 0.0f;
    shown_parts[5] = 0.0f;
    wing_position = 0.0f;
    return 1;
}

void PLAYERcockpitImperialShuttle::RS_setCraft(PLAYERcraft *player)
{
    craft = dynamic_cast<PLAYERcraftImperialShuttle *>(player);
}

// Resets the cockpit of the Imperial shuttle: the shared version, then it sets all its moving parts again.
void PLAYERcockpitImperialShuttle::RS_reset()
{
    PLAYERcockpit::RS_reset();
    is_changed = 1;
    RS_showShipParts();
}

// Moves the parts of a shuttle's cockpit for one frame, but only while the player sees it.
void PLAYERcockpitImperialShuttle::RS_updateParts()
{
    if (RS_getCraft()->RS_getCameraManager()->RS_isInCockpitView())
        RS_showShipParts();
}

PLAYERcraftImperialShuttle::~PLAYERcraftImperialShuttle()
{
}

void PLAYERcraftImperialShuttle::RS_createCockpit()
{
    PLAYERcockpitImperialShuttle *cockpit = new PLAYERcockpitImperialShuttle;

    cockpit->RS_init(this);
    this->cockpit = cockpit;
}

void PLAYERcraftImperialShuttle::RS_createCameraManager()
{
    camera_manager = new PLAYERcamManImperialShuttle;
    RS_getCameraManager()->RS_init(this);
}

void PLAYERcraftImperialShuttle::RS_resetValues(int flags, int mode)
{
    PLAYERcraft::RS_resetValues(flags, mode);
}

// As long as the wings are not open, the ship keeps a fixed speed that its settings give; else PLAYERcraft's own version runs.
void PLAYERcraftImperialShuttle::RS_updateWantedSpeed(float frame_time)
{
    if (wings) {
        if (wings->RS_areWingsOpen())
            PLAYERcraft::RS_updateWantedSpeed(frame_time);
        else
            RS_setWantedSpeed(RS_getConfigMaxSpeed() * (RS_getBoostSpeedScale() + 1.0f));
    }
}

PLAYERcamManImperialShuttle::PLAYERcamManImperialShuttle()
{
}

PLAYERcamManImperialShuttle::~PLAYERcamManImperialShuttle()
{
}

float PLAYERcamManImperialShuttle::RS_getSpeedFactor()
{
    RS_getPlayer()->RS_getSpeedFactor();
}

float PLAYERcamManImperialShuttle::RS_playerGetDistance()
{
    return distance;
}

void PLAYERcamManImperialShuttle::RS_initCockpitCamera(CAMERAfollow *camera)
{
    TAGpoint controller;

    controller.RS_setTarget(cockpit->handle, 17, zero_vector);
    camera->RS_setController(controller);
    camera->follow_distance = 0.0f;

    controller.RS_setTarget(cockpit->handle, -1, zero_vector);
    camera->RS_setTarget(controller);
}

OBJimperialShuttlePlayer *OBJimperialShuttlePlayer::RS_create(int type)
{
    return new OBJimperialShuttlePlayer(type);
}

// Removes a player's Imperial shuttle: the player's things, the ship's things, then the weapons and the player himself.
void OBJimperialShuttlePlayer::RS_delete()
{
    PLAYERcraft *craft = this;

    craft->RS_free();
    OBJimperialShuttle::RS_free();
    craft->RS_freeModel();
    if (laser)
        delete laser;
    if (rear_laser)
        delete rear_laser;
    delete this;
}

// The shared version, then its tag point turns everything around.
void OBJimperialShuttlePlayer::RS_initPlace()
{
    PLAYER::RS_initPlace();
    RS_mtxFromRotY(RS_getPassengerPoint().offset_matrix, 180.0f);
    RS_getPassengerPoint().flags |= TAGpoint::FLAG_HAS_MATRIX;
}

void OBJimperialShuttlePlayer::RS_resetValues(int flags, int mode)
{
    PLAYERcraft::RS_resetValues(flags, mode);
    if (flags & 2)
        RS_resetParts();
}

// Updates a player's Imperial shuttle for one frame: aiming, the ship itself, then the player. He has no second weapon while another player sits at
// the gun of the shuttle.
void OBJimperialShuttlePlayer::RS_update()
{
    RS_aimingUpdate(*this);
    if (RS_getPassenger())
        RS_getInput()->RS_setButtonOff(BUTTON_SECOND_WEAPON, 1);
    else
        RS_getInput()->RS_setButtonOff(BUTTON_SECOND_WEAPON, 0);
    OBJimperialShuttle::RS_update();
    RS_updatePlayer(frame_seconds);
}

void OBJimperialShuttlePlayer::RS_applyVelocity()
{
    RS_moveByVelocity(1, frame_seconds);
}

int OBJimperialShuttlePlayer::RS_handleMessage(Message *message)
{
    RS_playerHandleMessage(message, 0, 0);
}

// Draws the player's Imperial shuttle, where the view shows it. While someone sits on it and it isn't falling or destroyed, only its own player's
// view does, unless he gets another craft now.
void OBJimperialShuttlePlayer::RS_draw(int mode)
{
    if (!RS_isVisible())
        return;
    if (RS_getPassenger() && RS_playerStateGet(&player_state) != PLAYER_FALLS && RS_playerStateGet(&player_state) != PLAYER_IS_DESTROYED
        && !RS_isSwitchingCraft() && current_view_number != PLAYER::player)
        return;

    R3Object &ship = *this;

    RS_objectDrawModel(ship, mode, ship.model_handle);
}

extern "C" {

void RS_imperialShuttlePlayWeaponSound(OBJimperialShuttlePlayer *player, int weapon, void *sound_object)
{
    if (player->RS_isInCockpitView()) {
        if (weapon == 0)
            RS_eventPlayAtPlace(sound_object, "player_imperial_shuttle_laser_int");
        else
            RS_eventPlayAtPlace(sound_object, "player_imperial_shuttle_second_laser_int");
    } else {
        if (weapon == 0)
            RS_eventPlayAtPlace(sound_object, "player_imperial_shuttle_laser_ext");
        else
            RS_eventPlayAtPlace(sound_object, "player_imperial_shuttle_second_laser_ext");
    }
}

void RS_imperialShuttleSetPlayerEngineEffect(OBJimperialShuttlePlayer *player, int is_on)
{
    if (is_on) {
        player->is_inside = 0;
        RS_eventTurnOnAtObject(*player, "player_imperial_shuttle_engine_ext");
    } else if (player->is_inside) {
        RS_eventTurnOffAtObject(*player, "player_imperial_shuttle_engine_int");
    } else {
        RS_eventTurnOffAtObject(*player, "player_imperial_shuttle_engine_ext");
    }
}

void RS_imperialShuttleSetInsideView(OBJimperialShuttlePlayer *player, int is_inside)
{
    player->PLAYER::RS_setInsideView(is_inside);
    player->is_inside = is_inside;
    if (is_inside) {
        RS_eventTurnOnAtObject(*player, "player_imperial_shuttle_engine_int");
        RS_eventTurnOffAtObject(*player, "player_imperial_shuttle_engine_ext");
    } else {
        RS_eventTurnOnAtObject(*player, "player_imperial_shuttle_engine_ext");
        RS_eventTurnOffAtObject(*player, "player_imperial_shuttle_engine_int");
    }
}

void RS_imperialShuttlePlayWingsUpEffect(OBJimperialShuttlePlayer *player)
{
    if (player->RS_isInCockpitView())
        RS_eventPlayAtObject(*player, "player_imperial_shuttle_wings_up_int");
    else
        RS_eventPlayAtObject(*player, "player_imperial_shuttle_wings_up_ext");
}

void RS_imperialShuttlePlayWingsDownEffect(OBJimperialShuttlePlayer *player)
{
    if (player->RS_isInCockpitView())
        RS_eventPlayAtObject(*player, "player_imperial_shuttle_wings_down_int");
    else
        RS_eventPlayAtObject(*player, "player_imperial_shuttle_wings_down_ext");
}

void RS_imperialShuttlePlayFlybySound(void)
{
    RS_eventPlay("player_imperial_shuttle_flyby");
}

void fn_7F4524E8(OBJimperialShuttlePlayer *player, float *value_a, float *value_b)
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
