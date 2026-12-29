// The classes PLAYERconfigEntryTieInterceptor, PLAYERcockpitTieInterceptor, PLAYERcraftTieInterceptor, PLAYERcamManTieInterceptor and OBJtieInterceptorPlayer.

class type_info;
#pragma implementation "PLAYERconfigEntryTieInterceptor"
#pragma implementation "PLAYERcockpitTieInterceptor"
#pragma implementation "PLAYERcraftTieInterceptor"
#pragma implementation "PLAYERcamManTieInterceptor"
#pragma implementation "OBJtieInterceptorPlayer"

#include "audio/events.h"
#include "camera/camera.h"
#include "camera/player_camera.h"
#include "characters/character.h"
#include "globals.h"
#include "hud/hud.h"
#include "objects/object.h"
#include "player/player.h"
#include "player/player_config.h"
#include "player_craft/cockpit.h"
#include "player_craft/craft_config.h"

extern const WPNPlayerLaser::LevelDamages tieinterceptor_player_laser_damages; // the same for every craft
extern const WPNPlayerLaser::PARABase *const tieinterceptor_player_laser_levels[4]; // all four are the settings below
extern const int tieinterceptor_player_target_types;
extern const NodeNames tieinterceptor_cockpit_parts;

// Sets every value of the settings of the TIE interceptor: first the general defaults of all craft, then its name and its own
// numbers. At the end it reads what the registry has for it.
void PLAYERconfigEntryTieInterceptor::RS_setDefaults()
{
    PLAYERconfigEntryCraft::RS_setDefaults();

    RS_gsysStrncpy(name, "tieinterceptor", sizeof(name));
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
    roll_speed = 60.0f;
    min_roll = -75.0f;
    max_roll = 75.0f;
    agility = 1.6f;
    roll_agility = 1.8f;
    has_droid = 0;
    health = RS_craftHealth(70.0f);
    track_count = 1;
    cam_dist = 50.0f;
    look_around_pitch_min = -40.0f;
    look_around_pitch_max = 15.0f;
    look_around_turn_min = -110.0f;
    look_around_turn_max = 110.0f;
    unk_a4 = unk_a0 = 100.0f;
    tight_turn_yaw_scale = tight_turn_roll_scale = 1.5f;
    shows_start = 1;

    RS_loadSettings();
}

// How fast the camera follows.
inline void RS_setScale(CAMERAfollow *camera, float size, float unit)
{
    camera->follow_speed = camera->full_follow_speed = size * unit * 1.9f;
}

// Sets up the camera that follows the TIE interceptor: where it is and what it looks at, both as seen from the ship, and how it moves.
void PLAYERcamManTieInterceptor::RS_initFollowCamera(CAMERAfollow *camera)
{
    static Vec3 camera_offset = VEC3(0.0f, 5.2f, -20.0f);
    static Vec3 target_offset = VEC3(0.0f, 4.0f, 30.0f);

    TAGpoint controller;

    controller.RS_setTarget(object_handle, -1, camera_offset);
    camera->RS_setController(controller);
    camera->follow_distance = RS_playerGetDistance();

    controller.RS_setTarget(object_handle, -1, target_offset);
    camera->RS_setTarget(controller);
    camera->follow_distance = RS_playerGetDistance();
    RS_setScale(camera, 30.0f, 7.3125f);
}

inline void RS_setScale(CAMERAfollow *camera, float size)
{
    camera->follow_speed = camera->full_follow_speed = RS_units(size) * 1.9f;
}

// Sets up the camera that follows the TIE interceptor closely: where it is and what it looks at, both as seen from the ship, and how it moves.
void PLAYERcamManTieInterceptor::RS_initFollowCloseCamera(CAMERAfollow *camera)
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

void PLAYERcamManTieInterceptor::RS_initFollowFarCamera(CAMERAfollow *camera)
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

// Constructor of the player's TIE Interceptor: the player, the aiming and the ship are one object.
OBJtieInterceptorPlayer::OBJtieInterceptorPlayer(int object_type)
    : PLAYERcraftTieInterceptor(this), PLAYERaiming(this), OBJtieInterceptor(object_type)
{
}

int OBJtieInterceptorPlayer::RS_initCraft(int index)
{
    static const WPNPlayerLaser::PARABase laser_settings(&tieinterceptor_player_laser_damages, 600.0f, 6000.0f, 50.0f, 1.0f, 2000.0f, 4.36f,
                                                         0.05f, 0.1f, 1.0f, 2.5f, 0.9f, 0.95f);
    R3Object &ship = *this;

    RS_init();
    RS_setUpPlayer(index);
    ship.tree_item = RS_collideAddObject(&ship);
    RS_objectFindRooms(&ship);

    laser = new WPNPlayerLaser(ship, -1, -1, 0);
    RS_ownerSetWeaponSlot(this, 0, laser, 0);
    RS_playerLaserSetLevelSettings(laser, 0, tieinterceptor_player_laser_levels);
    RS_playerLaserSetTargetTypes(laser, &tieinterceptor_player_target_types);

    RS_aimingStart(*this, TARGET_COMPUTER_CRAFT);
    return 1;
}

PLAYERcraft *PLAYERcockpitTieInterceptor::RS_getCraftConst()
{
    return craft;
}

PLAYERcraft *PLAYERcockpitTieInterceptor::RS_getCraft()
{
    return craft;
}

PLAYER *PLAYERcamManTieInterceptor::RS_getPlayerConst()
{
    return craft;
}

PLAYER *PLAYERcamManTieInterceptor::RS_getPlayer()
{
    return craft;
}

void PLAYERcamManTieInterceptor::RS_setPlayer(PLAYER *player)
{
    craft = dynamic_cast<PLAYERcraftTieInterceptor *>(player);
}

PLAYERconfigEntryTieInterceptor::PLAYERconfigEntryTieInterceptor()
{
    RS_setDefaults();
}

PLAYERconfigEntryTieInterceptor::~PLAYERconfigEntryTieInterceptor()
{
}

void PLAYERcockpitTieInterceptor::RS_delete()
{
    RS_free();
    delete this;
}

int PLAYERcockpitTieInterceptor::RS_init(PLAYERcraft *player)
{
    node_names = &tieinterceptor_cockpit_parts;
    PLAYERcockpit::RS_init(player);
    RS_targetDisplaySetModelParts(&target_display_switch, player->player, 1, 5, 6, 7, 8);
    RS_targetDisplaySetGreen(&target_display_switch, player->player, 1);
    panel_displays[3] = 3;
    panel_displays[2] = 4;
    panel_displays[0] = 1;
    panel_displays[1] = 2;
    return 1;
}

void PLAYERcockpitTieInterceptor::RS_setCraft(PLAYERcraft *player)
{
    craft = dynamic_cast<PLAYERcraftTieInterceptor *>(player);
}

void PLAYERcockpitTieInterceptor::RS_reset()
{
    PLAYERcockpit::RS_reset();
}

void PLAYERcockpitTieInterceptor::RS_updateParts()
{
}

PLAYERcraftTieInterceptor::~PLAYERcraftTieInterceptor()
{
}

void PLAYERcraftTieInterceptor::RS_createCockpit()
{
    PLAYERcockpitTieInterceptor *cockpit = new PLAYERcockpitTieInterceptor;

    cockpit->RS_init(this);
    this->cockpit = cockpit;
}

void PLAYERcraftTieInterceptor::RS_createCameraManager()
{
    camera_manager = new PLAYERcamManTieInterceptor;
    RS_getCameraManager()->RS_init(this);
}

// Sets up his controls: as for other craft, but without the button for the targeting computer.
void PLAYERcraftTieInterceptor::RS_initControls()
{
    PLAYERcraft::RS_initControls();
    RS_getInput()->button_masks[BUTTON_TARGETING] = 0;
}

void PLAYERcraftTieInterceptor::RS_resetValues(int flags, int mode)
{
    PLAYERcraft::RS_resetValues(flags, mode);
}

void PLAYERcraftTieInterceptor::RS_updateSpecialControls(float)
{
    if (RS_getSpeedupTime() >= RS_getSpeedupWait() && RS_isSpecialButtonPressed())
        RS_startSpeedup();
}

void PLAYERcraftTieInterceptor::RS_updateSpeedFactors(float)
{
}

PLAYERcamManTieInterceptor::PLAYERcamManTieInterceptor()
{
}

PLAYERcamManTieInterceptor::~PLAYERcamManTieInterceptor()
{
}

float PLAYERcamManTieInterceptor::RS_getSpeedFactor()
{
    RS_getPlayer()->RS_getSpeedFactor();
}

float PLAYERcamManTieInterceptor::RS_playerGetDistance()
{
    return distance;
}

void PLAYERcamManTieInterceptor::RS_initCockpitCamera(CAMERAfollow *camera)
{
    TAGpoint part;

    part.RS_setTarget(cockpit->handle, 4, zero_vector);
    camera->RS_setController(part);
    camera->follow_distance = 0.0f;
    part.RS_setTarget(cockpit->handle, -1, zero_vector);
    camera->RS_setTarget(part);
}

OBJtieInterceptorPlayer *OBJtieInterceptorPlayer::RS_create(int type)
{
    return new OBJtieInterceptorPlayer(type);
}

void OBJtieInterceptorPlayer::RS_delete()
{
    PLAYERcraft *craft = this;

    craft->RS_free();
    static_cast<OBJcraft &>(*this).RS_free();
    craft->RS_freeModel();
    if (laser)
        delete laser;
    delete this;
}

void OBJtieInterceptorPlayer::RS_update()
{
    RS_aimingUpdate(*this);
    OBJtieInterceptor::RS_update();
    RS_updatePlayer(frame_seconds);
}

void OBJtieInterceptorPlayer::RS_applyVelocity()
{
    RS_moveByVelocity(1, frame_seconds);
}

int OBJtieInterceptorPlayer::RS_handleMessage(Message *message)
{
    return RS_playerHandleMessage(message, 0, 0);
}

void OBJtieInterceptorPlayer::RS_draw(int unk_arg)
{
    if (RS_isVisible()) {
        R3Object &actor = *this;

        RS_objectDrawModel(actor, unk_arg, actor.model_handle);
    }
}

void OBJtieInterceptorPlayer::RS_startSpeedup()
{
    return RS_playSpeedupEffect();
}

// Plays the sound of the player's craft firing its laser (weapon 0; it has nothing else), in the version for inside ("int") or outside ("ext") the cockpit.
void OBJtieInterceptorPlayer::RS_playWeaponSound(int weapon, void *sound_object, int)
{
    if (RS_isInCockpitView()) {
        if (weapon == 0)
            RS_eventPlayAtPlace(sound_object, "player_tie_interceptor_laser_int");
    } else {
        if (weapon == 0)
            RS_eventPlayAtPlace(sound_object, "player_tie_interceptor_laser_ext");
    }
}

// Virtual function of AUD::OBJservices for a player's ship: starts or stops the sound of its engine.
void OBJtieInterceptorPlayer::RS_setSoundOn(int is_on)
{
    if (is_on)
        RS_eventTurnOnAtObject(*this, "player_tie_interceptor_engine_ext");
    else
        RS_eventTurnOffAtObject(*this, "player_tie_interceptor_engine_ext");
}

extern "C" {

void RS_tieInterceptorPlayFlybySound(void)
{
    RS_eventPlay("player_tie_interceptor_flyby");
}

void RS_tieInterceptorPlaySpeedupEffect(OBJtieInterceptorPlayer *player)
{
    if (player->RS_isInCockpitView())
        RS_eventPlayAtObject(*player, "player_tie_interceptor_speedup_int");
    else
        RS_eventPlayAtObject(*player, "player_tie_interceptor_speedup_ext");
}

void RS_tieInterceptorSetInsideView(OBJtieInterceptorPlayer *player, int is_inside)
{
    player->PLAYER::RS_setInsideView(is_inside);
    player->is_inside = is_inside;
    if (is_inside) {
        RS_eventTurnOnAtObject(*player, "player_tie_interceptor_engine_int");
        RS_eventTurnOffAtObject(*player, "player_tie_interceptor_engine_ext");
    } else {
        RS_eventTurnOnAtObject(*player, "player_tie_interceptor_engine_ext");
        RS_eventTurnOffAtObject(*player, "player_tie_interceptor_engine_int");
    }
}

void fn_7F468404(OBJtieInterceptorPlayer *player, float *value_a, float *value_b)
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
