// The classes PLAYERconfigEntryTieFighter, PLAYERcockpitTieFighter, PLAYERcraftTieFighter, PLAYERcamManTieFighter and OBJtieFighterPlayer.

class type_info;
#pragma implementation "PLAYERconfigEntryTieFighter"
#pragma implementation "PLAYERcockpitTieFighter"
#pragma implementation "PLAYERcraftTieFighter"
#pragma implementation "PLAYERcamManTieFighter"
#pragma implementation "OBJtieFighterPlayer"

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

extern const WPNPlayerLaser::LevelDamages tiefighter_player_laser_damages; // the same for every craft
extern const WPNPlayerLaser::PARABase *const tiefighter_player_laser_levels[4]; // all four are the settings below
extern const int tiefighter_player_target_types;
extern const NodeNames tiefighter_cockpit_parts;

// Sets every value of the settings of the TIE fighter: first the general defaults of all craft, then its name and its own
// numbers. At the end it reads what the registry has for it.
void PLAYERconfigEntryTieFighter::RS_setDefaults()
{
    PLAYERconfigEntryCraft::RS_setDefaults();

    RS_gsysStrncpy(name, "tie", sizeof(name));
    name[sizeof(name) - 1] = 0;

    min_speed = speed_scale * RS_units(12.0f);
    idle_speed = speed_scale * RS_units(18.0f);
    max_speed = speed_scale * RS_units(24.0f);
    accel = max_speed / 3.0f;
    max_accel = accel / 3.0f;
    brake_rate = -max_speed / 3.0f;
    max_brake_rate = brake_rate * 0.125f;
    idle_accel = -brake_rate;
    yaw_speed = 40.0f;
    pitch_speed = 45.0f;
    min_pitch = -360.0f;
    max_pitch = 360.0f;
    roll_speed = 35.0f;
    min_roll = -65.0f;
    max_roll = 65.0f;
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

// Behind the craft, looking at a place in front of it.
void PLAYERcamManTieFighter::RS_initFollowCamera(CAMERAfollow *camera)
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
    camera->follow_speed = camera->full_follow_speed = 216.0f;
}

// Closer behind the craft, looking at the craft itself.
void PLAYERcamManTieFighter::RS_initFollowCloseCamera(CAMERAfollow *camera)
{
    static Vec3 camera_offset = VEC3(0.0f, 2.6f, -2.3f);

    TAGpoint controller;

    controller.RS_setTarget(object_handle, -1, camera_offset);
    camera->RS_setController(controller);
    camera->follow_distance = RS_playerGetDistance();
    camera->follow_speed = camera->full_follow_speed = 270.0f;

    controller.RS_setTarget(object_handle, -1, zero_vector);
    camera->RS_setTarget(controller);
}

void PLAYERcamManTieFighter::RS_initFollowFarCamera(CAMERAfollow *camera)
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

int OBJtieFighterPlayer::RS_initCraft(int index)
{
    static const WPNPlayerLaser::PARABase laser_settings(&tiefighter_player_laser_damages, 600.0f, 6000.0f, 50.0f, 1.0f, 2000.0f, 4.36f,
                                                         0.05f, 0.1f, 1.0f, 2.5f, 0.9f, 0.95f);
    R3Object &ship = *this;

    RS_init();
    RS_setUpPlayer(index);
    ship.tree_item = RS_collideAddObject(&ship);
    RS_objectFindRooms(&ship);

    laser = new WPNPlayerLaser(ship, -1, -1, 0);
    RS_ownerSetWeaponSlot(this, 0, laser, 0);
    RS_playerLaserSetLevelSettings(laser, 0, tiefighter_player_laser_levels);
    RS_playerLaserSetTargetTypes(laser, &tiefighter_player_target_types);

    RS_aimingStart(*this, TARGET_COMPUTER_CRAFT);
    return 1;
}

PLAYERcraft *PLAYERcockpitTieFighter::RS_getCraftConst()
{
    return craft;
}

PLAYERcraft *PLAYERcockpitTieFighter::RS_getCraft()
{
    return craft;
}

PLAYER *PLAYERcamManTieFighter::RS_getPlayerConst()
{
    return craft;
}

PLAYER *PLAYERcamManTieFighter::RS_getPlayer()
{
    return craft;
}

void PLAYERcamManTieFighter::RS_setPlayer(PLAYER *player)
{
    craft = dynamic_cast<PLAYERcraftTieFighter *>(player);
}

PLAYERconfigEntryTieFighter::PLAYERconfigEntryTieFighter()
{
    RS_setDefaults();
}

PLAYERconfigEntryTieFighter::~PLAYERconfigEntryTieFighter()
{
}

void PLAYERcockpitTieFighter::RS_delete()
{
    RS_free();
    delete this;
}

int PLAYERcockpitTieFighter::RS_init(PLAYERcraft *player)
{
    node_names = &tiefighter_cockpit_parts;
    PLAYERcockpit::RS_init(player);
    RS_targetDisplaySetModelParts(&target_display_switch, player->player, 1, 5, 6, 7, 8);
    RS_targetDisplaySetGreen(&target_display_switch, player->player, 1);
    panel_displays[3] = 3;
    panel_displays[2] = 4;
    panel_displays[0] = 1;
    panel_displays[1] = 2;
    return 1;
}

void PLAYERcockpitTieFighter::RS_setCraft(PLAYERcraft *player)
{
    craft = dynamic_cast<PLAYERcraftTieFighter *>(player);
}

void PLAYERcockpitTieFighter::RS_reset()
{
    PLAYERcockpit::RS_reset();
}

void PLAYERcockpitTieFighter::RS_updateParts()
{
}

PLAYERcraftTieFighter::~PLAYERcraftTieFighter()
{
}

void PLAYERcraftTieFighter::RS_createCockpit()
{
    PLAYERcockpitTieFighter *cockpit = new PLAYERcockpitTieFighter;

    cockpit->RS_init(this);
    this->cockpit = cockpit;
}

void PLAYERcraftTieFighter::RS_createCameraManager()
{
    camera_manager = new PLAYERcamManTieFighter;
    RS_getCameraManager()->RS_init(this);
}

// Sets up his controls: as for other craft, but without the button for the targeting computer.
void PLAYERcraftTieFighter::RS_initControls()
{
    PLAYERcraft::RS_initControls();
    RS_getInput()->button_masks[BUTTON_TARGETING] = 0;
}

void PLAYERcraftTieFighter::RS_resetValues(int flags, int mode)
{
    PLAYERcraft::RS_resetValues(flags, mode);
}

void PLAYERcraftTieFighter::RS_updateSpecialControls(float)
{
}

void PLAYERcraftTieFighter::RS_updateSpeedFactors(float)
{
}

PLAYERcamManTieFighter::PLAYERcamManTieFighter()
{
}

PLAYERcamManTieFighter::~PLAYERcamManTieFighter()
{
}

float PLAYERcamManTieFighter::RS_getSpeedFactor()
{
    RS_getPlayer()->RS_getSpeedFactor();
}

float PLAYERcamManTieFighter::RS_playerGetDistance()
{
    return distance;
}

void PLAYERcamManTieFighter::RS_initCockpitCamera(CAMERAfollow *camera)
{
    TAGpoint part;

    part.RS_setTarget(cockpit->handle, 4, zero_vector);
    camera->RS_setController(part);
    camera->follow_distance = 0.0f;
    part.RS_setTarget(cockpit->handle, -1, zero_vector);
    camera->RS_setTarget(part);
}

OBJtieFighterPlayer *OBJtieFighterPlayer::RS_create(int type)
{
    return new OBJtieFighterPlayer(type);
}

void OBJtieFighterPlayer::RS_delete()
{
    PLAYERcraft *craft = this;

    craft->RS_free();
    static_cast<OBJcraft &>(*this).RS_free();
    craft->RS_freeModel();
    if (laser)
        delete laser;
    delete this;
}

void OBJtieFighterPlayer::RS_update()
{
    RS_aimingUpdate(*this);
    OBJtieFighter::RS_update();
    RS_updatePlayer(frame_seconds);
}

void OBJtieFighterPlayer::RS_applyVelocity()
{
    RS_moveByVelocity(1, frame_seconds);
}

int OBJtieFighterPlayer::RS_handleMessage(Message *message)
{
    return RS_playerHandleMessage(message, 0, 0);
}

void OBJtieFighterPlayer::RS_draw(int unk_arg)
{
    if (RS_isVisible()) {
        R3Object &actor = *this;

        RS_objectDrawModel(actor, unk_arg, actor.model_handle);
    }
}

// Plays the sound of the player's craft firing its laser (weapon 0; it has nothing else), in the version for inside ("int") or outside ("ext") the cockpit.
void OBJtieFighterPlayer::RS_playWeaponSound(int weapon, void *sound_object, int)
{
    if (RS_isInCockpitView()) {
        if (weapon == 0)
            RS_eventPlayAtPlace(sound_object, "player_tie_laser_int");
    } else {
        if (weapon == 0)
            RS_eventPlayAtPlace(sound_object, "player_tie_laser_ext");
    }
}

void OBJtieFighterPlayer::RS_setSoundOn(int is_on)
{
    if (is_on) {
        RS_eventTurnOnAtObject(*this, "player_tie_engine_ext");
        is_inside = 0;
    } else if (is_inside) {
        RS_eventTurnOffAtObject(*this, "player_tie_engine_int");
    } else {
        RS_eventTurnOffAtObject(*this, "player_tie_engine_ext");
    }
}

extern "C" {

void RS_tieSetInsideView(OBJtieFighterPlayer *player, int is_inside)
{
    player->PLAYER::RS_setInsideView(is_inside);
    player->is_inside = is_inside;
    if (is_inside) {
        RS_eventTurnOnAtObject(*player, "player_tie_engine_int");
        RS_eventTurnOffAtObject(*player, "player_tie_engine_ext");
    } else {
        RS_eventTurnOnAtObject(*player, "player_tie_engine_ext");
        RS_eventTurnOffAtObject(*player, "player_tie_engine_int");
    }
}

void RS_tiePlayFlybySound(void)
{
    RS_eventPlay("player_tie_flyby");
}

void fn_7F46D5B4(OBJtieFighterPlayer *player, float *value_a, float *value_b)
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
