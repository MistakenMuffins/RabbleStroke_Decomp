// The classes OBJxWingPlayer, PLAYERconfigEntryXWing, PLAYERcockpitXWing, PLAYERcraftXWing, PLAYERcamManXWing and more.

class type_info;
#pragma implementation "OBJxWingPlayer"
#pragma implementation "PLAYERconfigEntryXWing"
#pragma implementation "PLAYERcockpitXWing"
#pragma implementation "PLAYERcraftXWing"
#pragma implementation "PLAYERcamManXWing"
#pragma implementation "PLAYERaiming"

#include "audio/events.h"
#include "camera/camera.h"
#include "camera/player_camera.h"
#include "characters/character.h"
#include "globals.h"
#include "math_asm.h"
#include "objects/object.h"
#include "player/player.h"
#include "player/player_config.h"
#include "player_craft/cockpit.h"
#include "player_craft/craft_config.h"

extern const WPNPlayerLaser::LevelDamages xwing_player_laser_damages; // the same for every craft
extern const WPNPlayerLaser::PARABase *const xwing_player_laser_levels[4]; // all four are the settings below
extern const RocketParams xwing_player_rocket_params;
extern const int xwing_player_target_types;
extern const NodeNames xwing_cockpit_parts;

// Sets every value of the settings of the X-wing: first the general defaults of all craft, then its name and its own
// numbers. At the end it reads what the registry has for it.
void PLAYERconfigEntryXWing::RS_setDefaults()
{
    PLAYERconfigEntryCraft::RS_setDefaults();

    RS_gsysStrncpy(name, "xwing", sizeof(name));
    name[sizeof(name) - 1] = 0;

    float lowest_speed = RS_units(12.0f);
    float highest_speed = RS_units(20.0f) * 1.5f;
    float new_unk_14 = RS_units(14.0f) * 1.5f;

    min_speed = speed_scale * lowest_speed;
    max_speed = speed_scale * highest_speed;
    idle_speed = speed_scale * new_unk_14;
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
    has_droid = 1;
    health = RS_craftHealth(150.0f);
    cam_dist = 50.0f;
    look_around_pitch_min = -40.0f;
    look_around_pitch_max = 15.0f;
    look_around_turn_min = -110.0f;
    look_around_turn_max = 110.0f;
    unk_a4 = unk_a0 = 100.0f;
    boost_speed_scale = 0.5f;
    boost_agility_scale = 0.8f;
    shows_start = 1;

    RS_loadSettings();
}

// Behind the car, looking at a place in front of it.
void PLAYERcamManXWing::RS_initFollowCamera(CAMERAfollow *camera)
{
    static Vec3 camera_offset = VEC3(0.0f, 5.0f, -10.0f);
    static Vec3 target_offset = VEC3(0.0f, 3.0f, 31.0f);

    TAGpoint controller;

    controller.RS_setTarget(object_handle, -1, camera_offset);
    controller.flags |= 0x80;
    camera->RS_setController(controller);
    camera->follow_distance = RS_playerGetDistance();
    camera->follow_speed = camera->full_follow_speed = 312.0f;

    controller.RS_setTarget(object_handle, -1, target_offset);
    controller.flags |= 0x80;
    camera->RS_setTarget(controller);
}

// Gives a camera its settings from the player it follows: it looks at a place behind and above him, and follows him.
void PLAYERcamManXWing::RS_initFollowCloseCamera(CAMERAfollow *camera)
{
    Vec3 offset;

    offset.RS_set(0.0f, RS_quarterUnits(1.95f), RS_quarterUnits(-3.5f) * 2.0f * 0.4f);

    TAGpoint part;

    part.RS_setTarget(object_handle, -1, offset);
    part.flags |= TAG_CENTERS_OFFSET;
    camera->RS_setController(part);
    camera->follow_distance = RS_playerGetDistance();
    camera->follow_speed = camera->full_follow_speed = 312.0f;
    part.RS_setTarget(object_handle, -1, zero_vector);
    part.flags |= TAG_CENTERS_OFFSET;
    camera->RS_setTarget(part);
}

// Gives a camera its settings from the player it follows: two parts placed at fixed offsets, the manager's RS_playerGetDistance and two angles.
void PLAYERcamManXWing::RS_initFollowFarCamera(CAMERAfollow *camera)
{
    Vec3 first;
    Vec3 second;

    first.RS_set(0.0f, RS_quarterUnits(3.5f), RS_quarterUnits(-15.0f) * 2.0f);
    second.RS_set(0.0f, RS_quarterUnits(0.75f), RS_units(5.0f) * 2.0f);

    TAGpoint part;

    part.RS_setTarget(object_handle, -1, first);
    part.flags |= TAG_CENTERS_OFFSET;
    camera->RS_setController(part);
    camera->follow_distance = RS_playerGetDistance();
    camera->follow_speed = camera->full_follow_speed = 273.0f;
    part.RS_setTarget(object_handle, -1, second);
    part.flags |= TAG_CENTERS_OFFSET;
    camera->RS_setTarget(part);
}

// Gives a camera its settings from the player's cockpit: it looks at it from a place in front of it.
void PLAYERcamManXWing::RS_initCockpitCamera(CAMERAfollow *camera)
{
    Vec3 offset;

    offset.RS_set(0.0f, 0.71f, 3.2f);

    TAGpoint part;

    part.RS_setTarget(cockpit->handle, -1, offset);
    camera->RS_setController(part);
    camera->follow_distance = 0.0f;
    part.RS_setTarget(cockpit->handle, -1, zero_vector);
    camera->RS_setTarget(part);
}

// Moves the wings in the model of the X-wing's cockpit when the ship's have moved, then updates the model. Only while RS_isInCockpitView of the player's camera
// manager is true.
void PLAYERcockpitXWing::RS_updateParts()
{
    if (RS_getCraft()->RS_getCameraManager()->RS_isInCockpitView()) {
        SIMAhandler &handler = *this;

        if (RS_getCraft()->wings && RS_getCraft()->wings->RS_getWingPosition() != wing_position) {
            wing_position = RS_getCraft()->wings->RS_getWingPosition();
            RS_simaSetPart(handler, 6, wing_position);
        }
        RS_simaUpdateModel(handler);
    }
}

// While its wings close it flies at its highest speed and faster (boost_speed_scale). Else as every craft. Without wings the speed that he wants
// stays as it is.
void PLAYERcraftXWing::RS_updateWantedSpeed(float frame_time)
{
    if (wings) {
        if (wings->RS_areWingsOpen() || wings->RS_areWingsClosed() || wings->RS_areWingsOpening())
            PLAYERcraft::RS_updateWantedSpeed(frame_time);
        else
            RS_setWantedSpeed(RS_getConfigMaxSpeed() * (RS_getBoostSpeedScale() + 1.0f));
    }
}

void PLAYERcraftXWing::RS_updateSpecialControls(float)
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
        RS_playSpeedupEffect();
}

// How the wings change an X-wing, for one frame: with closed wings it is faster and turns less well; while they move it is in between. It can make
// tight turns when they are open.
void PLAYERcraftXWing::RS_updateSpeedFactors(float)
{
    if (!wings)
        return;

    float open = RS_clamp(wings->RS_getWingPosition(), 0.0f, 1.0f);

    RS_setSpeedFactor(RS_getBoostSpeedScale() * (1.0f - open) + 1.0f);
    RS_setAgility(RS_lerp(RS_getConfigAgility() * RS_getBoostAgilityScale(), RS_getConfigAgility(), open));
    if (!wings->RS_areWingsOpening())
        are_wings_open = 0;
    else if (wings->RS_areWingsOpen())
        are_wings_open = 1;
}

int OBJxWingPlayer::RS_initCraft(int index)
{
    static const WPNPlayerLaser::PARABase laser_settings(&xwing_player_laser_damages, 600.0f, 6000.0f, 50.0f, 1.0f, 2000.0f, 3.62f,
                                                         0.025f, 0.05f, 1.0f, 2.5f, 0.9f, 0.95f);
    R3Object &ship = *this;

    RS_init();
    RS_setUpPlayer(index);
    ship.tree_item = RS_collideAddObject(&ship);
    RS_objectFindRooms(&ship);

    laser = new WPNPlayerLaser(ship, -1, -1, 0);
    RS_ownerSetWeaponSlot(this, 0, laser, 0);
    RS_playerLaserSetLevelSettings(laser, 0, xwing_player_laser_levels);
    RS_playerLaserSetTargetTypes(laser, &xwing_player_target_types);

    rocket = new WPNplayerRocket(ship, &xwing_player_rocket_params);
    RS_ownerSetWeaponSlot(this, 2, rocket, 1);

    RS_aimingStart(*this, TARGET_COMPUTER_CRAFT);
    return 1;
}

PLAYERcraft *PLAYERcockpitXWing::RS_getCraftConst()
{
    return craft;
}

PLAYERcraft *PLAYERcockpitXWing::RS_getCraft()
{
    return craft;
}

PLAYER *PLAYERcamManXWing::RS_getPlayerConst()
{
    return craft;
}

PLAYER *PLAYERcamManXWing::RS_getPlayer()
{
    return craft;
}

void PLAYERcamManXWing::RS_setPlayer(PLAYER *player)
{
    craft = dynamic_cast<PLAYERcraftXWing *>(player);
}

PLAYERconfigEntryXWing::PLAYERconfigEntryXWing()
{
    RS_setDefaults();
}

PLAYERconfigEntryXWing::~PLAYERconfigEntryXWing()
{
}

PLAYERcamManXWing::~PLAYERcamManXWing()
{
}

void PLAYERcockpitXWing::RS_delete()
{
    RS_free();
    delete this;
}

int PLAYERcockpitXWing::RS_init(PLAYERcraft *player)
{
    node_names = &xwing_cockpit_parts;
    PLAYERcockpit::RS_init(player);
    panel_displays[0] = 1;
    panel_displays[1] = 0;
    panel_displays[2] = 2;
    panel_displays[3] = 3;
    return 1;
}

void PLAYERcockpitXWing::RS_setCraft(PLAYERcraft *player)
{
    craft = dynamic_cast<PLAYERcraftXWing *>(player);
}

// Resets the cockpit: the shared version, then it forgets how far the wings were open.
void PLAYERcockpitXWing::RS_reset()
{
    PLAYERcockpit::RS_reset();
    wing_position = 0.0f;
}

PLAYERcraftXWing::~PLAYERcraftXWing()
{
}

void PLAYERcraftXWing::RS_createCockpit()
{
    PLAYERcockpitXWing *cockpit = new PLAYERcockpitXWing;

    cockpit->RS_init(this);
    this->cockpit = cockpit;
}

void PLAYERcraftXWing::RS_createCameraManager()
{
    camera_manager = new PLAYERcamManXWing;
    RS_getCameraManager()->RS_init(this);
}

OBJxWingPlayer *OBJxWingPlayer::RS_create(int type)
{
    return new OBJxWingPlayer(type);
}

void OBJxWingPlayer::RS_delete()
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

void OBJxWingPlayer::RS_update()
{
    RS_aimingUpdate(*this);
    OBJxWing::RS_update();
    RS_updatePlayer(frame_seconds);
}

void OBJxWingPlayer::RS_applyVelocity()
{
    RS_moveByVelocity(1, frame_seconds);
}

int OBJxWingPlayer::RS_handleMessage(Message *message)
{
    RS_playerHandleMessage(message, 0, 0);
}

void OBJxWingPlayer::RS_draw(int unk_arg)
{
    if (RS_isVisible()) {
        R3Object &actor = *this;

        RS_objectDrawModel(actor, unk_arg, actor.model_handle);
    }
}

void OBJxWingPlayer::RS_startSpeedup()
{
    return RS_playSpeedupEffect();
}

extern "C" {

void RS_xwingPlayWeaponSound(OBJxWingPlayer *player, int weapon, void *sound_object)
{
    if (player->RS_isInCockpitView()) {
        if (weapon == 0)
            RS_eventPlayAtPlace(sound_object, "player_xwing_laser_int");
        else
            RS_eventPlayAtPlace(sound_object, "player_xwing_proton_torpedo_int");
    } else {
        if (weapon == 0)
            RS_eventPlayAtPlace(sound_object, "player_xwing_laser_ext");
        else
            RS_eventPlayAtPlace(sound_object, "player_xwing_proton_torpedo_ext");
    }
}

void RS_xwingSetInsideView(OBJxWingPlayer *player, int is_inside)
{
    player->PLAYER::RS_setInsideView(is_inside);
    player->is_inside = is_inside;
    if (is_inside) {
        RS_eventTurnOnAtObject(*player, "player_xwing_engine_int");
        RS_eventTurnOffAtObject(*player, "player_xwing_engine_ext");
    } else {
        RS_eventTurnOnAtObject(*player, "player_xwing_engine_ext");
        RS_eventTurnOffAtObject(*player, "player_xwing_engine_int");
    }
}

// Starts or stops the X-wing's engine effect. It always starts as the outside one ("ext"); stopping it stops the inside one ("int") if the view is inside the cockpit.
void RS_xwingSetPlayerEngineEffect(OBJxWingPlayer *player, int is_on)
{
    if (is_on) {
        player->is_inside = 0;
        RS_eventTurnOnAtObject(*player, "player_xwing_engine_ext");
    } else if (player->is_inside) {
        RS_eventTurnOffAtObject(*player, "player_xwing_engine_int");
    } else {
        RS_eventTurnOffAtObject(*player, "player_xwing_engine_ext");
    }
}

void RS_xwingPlayOpenFoilEffect(OBJxWingPlayer *player)
{
    if (player->RS_isInCockpitView())
        RS_eventPlayAtObject(*player, "player_xwing_open_foil_int");
    else
        RS_eventPlayAtObject(*player, "player_xwing_open_foil_ext");
}

void RS_xwingPlayCloseFoilEffect(OBJxWingPlayer *player)
{
    if (player->RS_isInCockpitView())
        RS_eventPlayAtObject(*player, "player_xwing_close_foil_int");
    else
        RS_eventPlayAtObject(*player, "player_xwing_close_foil_ext");
}

void RS_xwingPlaySpeedupEffect(OBJxWingPlayer *player)
{
    if (player->RS_isInCockpitView())
        RS_eventPlayAtObject(*player, "player_xwing_speedup_int");
    else
        RS_eventPlayAtObject(*player, "player_xwing_speedup_ext");
}

void RS_xwingPlayFlybySound(void)
{
    RS_eventPlay("player_xwing_flyby");
}

void fn_7F448E34(OBJxWingPlayer *player, float *value_a, float *value_b)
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
