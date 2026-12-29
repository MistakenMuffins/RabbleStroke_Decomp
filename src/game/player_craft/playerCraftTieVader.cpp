// The classes PLAYERconfigEntryTieVader, PLAYERcockpitTieVader, PLAYERcraftTieVader, PLAYERcamManTieVader and OBJtieVaderPlayer.

class type_info;
#pragma implementation "PLAYERconfigEntryTieVader"
#pragma implementation "PLAYERcockpitTieVader"
#pragma implementation "PLAYERcraftTieVader"
#pragma implementation "PLAYERcamManTieVader"
#pragma implementation "OBJtieVaderPlayer"

#include "audio/events.h"
#include "camera/camera.h"
#include "camera/player_camera.h"
#include "globals.h"
#include "hud/hud.h"
#include "objects/object.h"
#include "player/player.h"
#include "player/player_config.h"
#include "player_craft/cockpit.h"
#include "player_craft/craft_config.h"

extern const WPNPlayerLaser::LevelDamages tievader_player_laser_damages; // the same for every craft
extern const WPNPlayerLaser::PARABase *const tievader_player_laser_levels[4]; // all four are the settings below
extern const RocketParams tievader_player_rocket_params;
extern const int tievader_player_target_types;
extern const NodeNames tievader_cockpit_parts;

// Fills in the settings of a player's craft: first the general defaults, then its name and its own numbers.
void PLAYERconfigEntryTieVader::RS_setDefaults()
{
    PLAYERconfigEntryCraft::RS_setDefaults();

    RS_gsysStrncpy(name, "vader", sizeof(name));
    name[sizeof(name) - 1] = 0;

    float lowest_speed = RS_units(12.0f);
    float highest_speed = RS_units(20.0f) * 1.5f;
    float unk_14 = RS_units(14.0f) * 1.5f;
    min_speed = speed_scale * lowest_speed;
    max_speed = speed_scale * highest_speed;
    idle_speed = speed_scale * unk_14;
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
    agility = 1.6f;
    roll_agility = 1.8f;
    has_droid = 0;
    health = RS_craftHealth(150.0f);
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

// Behind the craft, looking at a place in front of it.
void PLAYERcamManTieVader::RS_initFollowCamera(CAMERAfollow *camera)
{
    static Vec3 camera_offset = VEC3(0.0f, 5.16f, -20.0f);
    static Vec3 target_offset = VEC3(0.0f, 4.0f, 30.0f);

    TAGpoint controller;

    controller.RS_setTarget(object_handle, -1, camera_offset);
    camera->RS_setController(controller);
    camera->follow_distance = RS_playerGetDistance();

    controller.RS_setTarget(object_handle, -1, target_offset);
    camera->RS_setTarget(controller);
    camera->follow_distance = RS_playerGetDistance();
    camera->follow_speed = camera->full_follow_speed = 312.0f;
}

// Closer behind the craft, looking at the craft itself.
void PLAYERcamManTieVader::RS_initFollowCloseCamera(CAMERAfollow *camera)
{
    static Vec3 camera_offset = VEC3(0.0f, 2.6f, -6.3f);

    TAGpoint controller;

    controller.RS_setTarget(object_handle, -1, camera_offset);
    camera->RS_setController(controller);
    camera->follow_distance = RS_playerGetDistance();
    camera->follow_speed = camera->full_follow_speed = 340.0f;

    controller.RS_setTarget(object_handle, -1, zero_vector);
    camera->RS_setTarget(controller);
}

void PLAYERcamManTieVader::RS_initFollowFarCamera(CAMERAfollow *camera)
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

int OBJtieVaderPlayer::RS_initCraft(int index)
{
    static const WPNPlayerLaser::PARABase laser_settings(&tievader_player_laser_damages, 600.0f, 6000.0f, 50.0f, 1.0f, 2000.0f, 4.36f,
                                                         0.05f, 0.1f, 1.0f, 2.5f, 0.9f, 0.95f);
    R3Object &ship = *this;

    RS_init();
    RS_setUpPlayer(index);
    ship.tree_item = RS_collideAddObject(&ship);
    RS_objectFindRooms(&ship);

    laser = new WPNPlayerLaser(ship, -1, -1, 0);
    RS_ownerSetWeaponSlot(this, 0, laser, 0);
    RS_playerLaserSetLevelSettings(laser, 0, tievader_player_laser_levels);
    RS_playerLaserSetTargetTypes(laser, &tievader_player_target_types);

    rocket = new WPNplayerRocket(ship, &tievader_player_rocket_params);
    RS_ownerSetWeaponSlot(this, 1, rocket, 1);

    RS_aimingStart(*this, TARGET_COMPUTER_CRAFT);
    return 1;
}

PLAYERcraft *PLAYERcockpitTieVader::RS_getCraftConst()
{
    return craft;
}

PLAYERcraft *PLAYERcockpitTieVader::RS_getCraft()
{
    return craft;
}

PLAYER *PLAYERcamManTieVader::RS_getPlayerConst()
{
    return craft;
}

PLAYER *PLAYERcamManTieVader::RS_getPlayer()
{
    return craft;
}

void PLAYERcamManTieVader::RS_setPlayer(PLAYER *player)
{
    craft = dynamic_cast<PLAYERcraftTieVader *>(player);
}

PLAYERconfigEntryTieVader::PLAYERconfigEntryTieVader()
{
    RS_setDefaults();
}

PLAYERconfigEntryTieVader::~PLAYERconfigEntryTieVader()
{
}

void PLAYERcockpitTieVader::RS_delete()
{
    RS_free();
    delete this;
}

int PLAYERcockpitTieVader::RS_init(PLAYERcraft *player)
{
    node_names = &tievader_cockpit_parts;
    PLAYERcockpit::RS_init(player);
    RS_targetDisplaySetModelParts(&target_display_switch, player->player, 1, 5, 6, 7, 8);
    RS_targetDisplaySetGreen(&target_display_switch, player->player, 1);
    panel_displays[3] = 3;
    panel_displays[2] = 4;
    panel_displays[0] = 1;
    panel_displays[1] = 2;
    return 1;
}

void PLAYERcockpitTieVader::RS_setCraft(PLAYERcraft *player)
{
    craft = dynamic_cast<PLAYERcraftTieVader *>(player);
}

void PLAYERcockpitTieVader::RS_reset()
{
    PLAYERcockpit::RS_reset();
}

void PLAYERcockpitTieVader::RS_updateParts()
{
}

PLAYERcraftTieVader::~PLAYERcraftTieVader()
{
}

void PLAYERcraftTieVader::RS_createCockpit()
{
    PLAYERcockpitTieVader *cockpit = new PLAYERcockpitTieVader;

    cockpit->RS_init(this);
    this->cockpit = cockpit;
}

void PLAYERcraftTieVader::RS_createCameraManager()
{
    camera_manager = new PLAYERcamManTieVader;
    RS_getCameraManager()->RS_init(this);
}

void PLAYERcraftTieVader::RS_resetValues(int flags, int mode)
{
    PLAYERcraft::RS_resetValues(flags, mode);
}

void PLAYERcraftTieVader::RS_updateSpecialControls(float)
{
}

void PLAYERcraftTieVader::RS_updateSpeedFactors(float)
{
}

PLAYERcamManTieVader::PLAYERcamManTieVader()
{
}

PLAYERcamManTieVader::~PLAYERcamManTieVader()
{
}

float PLAYERcamManTieVader::RS_getSpeedFactor()
{
    RS_getPlayer()->RS_getSpeedFactor();
}

float PLAYERcamManTieVader::RS_playerGetDistance()
{
    return distance;
}

void PLAYERcamManTieVader::RS_initCockpitCamera(CAMERAfollow *camera)
{
    TAGpoint part;

    part.RS_setTarget(cockpit->handle, 4, zero_vector);
    camera->RS_setController(part);
    camera->follow_distance = 0.0f;
    part.RS_setTarget(cockpit->handle, -1, zero_vector);
    camera->RS_setTarget(part);
}

OBJtieVaderPlayer *OBJtieVaderPlayer::RS_create(int type)
{
    return new OBJtieVaderPlayer(type);
}

void OBJtieVaderPlayer::RS_delete()
{
    PLAYERcraft *craft = this;

    craft->RS_free();
    static_cast<OBJcraft &>(*this).RS_free();
    craft->RS_freeModel();
    if (laser)
        delete laser;
    delete rocket;
    delete this;
}

void OBJtieVaderPlayer::RS_update()
{
    RS_aimingUpdate(*this);
    OBJtieVader::RS_update();
    RS_updatePlayer(frame_seconds);
}

void OBJtieVaderPlayer::RS_applyVelocity()
{
    RS_moveByVelocity(1, frame_seconds);
}

int OBJtieVaderPlayer::RS_handleMessage(Message *message)
{
    return RS_playerHandleMessage(message, 0, 0);
}

void OBJtieVaderPlayer::RS_draw(int unk_arg)
{
    if (RS_isVisible()) {
        R3Object &actor = *this;

        RS_objectDrawModel(actor, unk_arg, actor.model_handle);
    }
}

// Plays the sound of the player's TIE Advanced firing: its laser, or its missiles (weapon 0), in the version for inside ("int") or outside ("ext") the cockpit.
void OBJtieVaderPlayer::RS_playWeaponSound(int weapon, void *sound_object, int)
{
    if (RS_isInCockpitView()) {
        if (weapon != 0)
            RS_eventPlayAtPlace(sound_object, "player_vader_tie_laser_int");
        else
            RS_eventPlayAtPlace(sound_object, "player_vader_tie_missile_int");
    } else {
        if (weapon != 0)
            RS_eventPlayAtPlace(sound_object, "player_vader_tie_laser_ext");
        else
            RS_eventPlayAtPlace(sound_object, "player_vader_tie_missile_ext");
    }
}

extern "C" {

void RS_vaderTieSetPlayerEngineEffect(OBJtieVaderPlayer *player, int is_on)
{
    if (is_on) {
        player->is_inside = 0;
        RS_eventTurnOnAtObject(*player, "player_vader_tie_engine_ext");
    } else if (player->is_inside) {
        RS_eventTurnOffAtObject(*player, "player_vader_tie_engine_int");
    } else {
        RS_eventTurnOffAtObject(*player, "player_vader_tie_engine_ext");
    }
}

void RS_vaderTieSetInsideView(OBJtieVaderPlayer *player, int is_inside)
{
    player->PLAYER::RS_setInsideView(is_inside);
    player->is_inside = is_inside;
    if (is_inside) {
        RS_eventTurnOnAtObject(*player, "player_vader_tie_engine_int");
        RS_eventTurnOffAtObject(*player, "player_vader_tie_engine_ext");
    } else {
        RS_eventTurnOnAtObject(*player, "player_vader_tie_engine_ext");
        RS_eventTurnOffAtObject(*player, "player_vader_tie_engine_int");
    }
}

void RS_vaderTiePlayFlybySound(void)
{
    RS_eventPlay("player_vader_tie_flyby");
}

void fn_7F46EC70(OBJtieVaderPlayer *player, float *value_a, float *value_b)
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
