// The classes PLAYERconfigEntryTieBomber, PLAYERcockpitTieBomber, PLAYERcraftTieBomber, PLAYERcamManTieBomber and OBJtieBomberPlayer.

class type_info;
#pragma implementation "PLAYERconfigEntryTieBomber"
#pragma implementation "PLAYERcockpitTieBomber"
#pragma implementation "PLAYERcraftTieBomber"
#pragma implementation "PLAYERcamManTieBomber"
#pragma implementation "OBJtieBomberPlayer"

#include "audio/events.h"
#include "camera/camera.h"
#include "camera/player_camera.h"
#include "globals.h"
#include "hud/hud.h"
#include "hud/target_computer.h"
#include "objects/object.h"
#include "player/player.h"
#include "player/player_config.h"
#include "player_craft/cockpit.h"
#include "player_craft/craft_config.h"

extern const LockingRocketParams tiebomber_player_locking_rocket_params;
extern const PlayerBombParams tiebomber_player_bomb_params;
extern const NodeNames tiebomber_cockpit_parts;

PLAYERcraftTieBomber::~PLAYERcraftTieBomber()
{
}

// Sets every value of the settings of the TIE bomber: first the general defaults of all craft, then its name and its own
// numbers. At the end it reads what the registry has for it.
void PLAYERconfigEntryTieBomber::RS_setDefaults()
{
    PLAYERconfigEntryCraft::RS_setDefaults();

    RS_gsysStrncpy(name, "bomber", sizeof(name));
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
void PLAYERcamManTieBomber::RS_initFollowCamera(CAMERAfollow *camera)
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
void PLAYERcamManTieBomber::RS_initFollowCloseCamera(CAMERAfollow *camera)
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

void PLAYERcamManTieBomber::RS_initFollowFarCamera(CAMERAfollow *camera)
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

void PLAYERcamManTieBomber::RS_initBombCamera(CAMERAfollow *camera)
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

// Constructor of the player's TIE Bomber: the player, the aiming and the ship are one object.
OBJtieBomberPlayer::OBJtieBomberPlayer(int object_type)
    : PLAYERcraftTieBomber(this), PLAYERtaggedAiming(this), OBJtieBomber(object_type)
{
    laser = 0;
    bombs = 0;
    locking_rocket = 0;
}

// Removes a player's TIE bomber: the player's things, the ship's things, then the weapons and the player himself.
void OBJtieBomberPlayer::RS_delete()
{
    PLAYERcraft *craft = this;

    craft->RS_free();
    static_cast<OBJcraft &>(*this).RS_free();
    craft->RS_freeModel();
    if (laser)
        delete laser;
    delete bombs;
    delete locking_rocket;
    delete this;
}

// Sets up the player's TIE bomber: the ship, the player, its homing rockets and its bombs, and then the aiming. See OBJxWingPlayer::RS_initCraft for the X-wing's.
int OBJtieBomberPlayer::RS_initCraft(int index)
{
    R3Object &ship = *this;
    PLAYERaiming &aiming = *this;
    PLAYERcraft *craft = this;

    RS_init();
    RS_setUpPlayer(index);
    ship.tree_item = RS_collideAddObject(&ship);
    RS_objectFindRooms(&ship);

    locking_rocket = new WPNplayerLockingRocket(ship, &tiebomber_player_locking_rocket_params, aiming);
    locking_rocket->trigger_kind = 1;
    RS_ownerSetWeaponSlot(this, 0, locking_rocket, 0);

    bombs = new WPNPlayerBomb(ship, &tiebomber_player_bomb_params);
    RS_ownerSetWeaponSlot(this, 1, bombs, 1);

    aiming.RS_start(TARGET_COMPUTER_TIE_BOMBER);
    RS_targetCompSetTapFlag(&target_computer_switch, craft->player, 1, 0);
    return 1;
}

PLAYERcraft *PLAYERcockpitTieBomber::RS_getCraftConst()
{
    return craft;
}

PLAYERcraft *PLAYERcockpitTieBomber::RS_getCraft()
{
    return craft;
}

PLAYER *PLAYERcamManTieBomber::RS_getPlayerConst()
{
    return craft;
}

PLAYER *PLAYERcamManTieBomber::RS_getPlayer()
{
    return craft;
}

void PLAYERcamManTieBomber::RS_setPlayer(PLAYER *player)
{
    craft = dynamic_cast<PLAYERcraftTieBomber *>(player);
}

PLAYERconfigEntryTieBomber::PLAYERconfigEntryTieBomber()
{
    RS_setDefaults();
}

PLAYERconfigEntryTieBomber::~PLAYERconfigEntryTieBomber()
{
}

void PLAYERcockpitTieBomber::RS_delete()
{
    RS_free();
    delete this;
}

int PLAYERcockpitTieBomber::RS_init(PLAYERcraft *player)
{
    node_names = &tiebomber_cockpit_parts;
    PLAYERcockpit::RS_init(player);
    RS_targetDisplaySetModelParts(&target_display_switch, player->player, 1, 5, 6, 7, 8);
    RS_targetDisplaySetGreen(&target_display_switch, player->player, 1);
    panel_displays[3] = 3;
    panel_displays[2] = 4;
    panel_displays[0] = 1;
    panel_displays[1] = 2;
    return 1;
}

void PLAYERcockpitTieBomber::RS_setCraft(PLAYERcraft *player)
{
    craft = dynamic_cast<PLAYERcraftTieBomber *>(player);
}

void PLAYERcockpitTieBomber::RS_reset()
{
    PLAYERcockpit::RS_reset();
}

void PLAYERcockpitTieBomber::RS_updateParts()
{
}

void PLAYERcraftTieBomber::RS_createCockpit()
{
    PLAYERcockpitTieBomber *cockpit = new PLAYERcockpitTieBomber;

    cockpit->RS_init(this);
    this->cockpit = cockpit;
}

void PLAYERcraftTieBomber::RS_createCameraManager()
{
    camera_manager = new PLAYERcamManTieBomber;
    RS_getCameraManager()->RS_init(this);
}

void PLAYERcraftTieBomber::RS_resetValues(int flags, int mode)
{
    PLAYERcraft::RS_resetValues(flags, mode);
}

void PLAYERcraftTieBomber::RS_updateSpecialControls(float)
{
}

void PLAYERcraftTieBomber::RS_updateSpeedFactors(float)
{
}

PLAYERcamManTieBomber::PLAYERcamManTieBomber()
{
}

PLAYERcamManTieBomber::~PLAYERcamManTieBomber()
{
}

float PLAYERcamManTieBomber::RS_getSpeedFactor()
{
    RS_getPlayer()->RS_getSpeedFactor();
}

float PLAYERcamManTieBomber::RS_playerGetDistance()
{
    return distance;
}

// He may change between the cameras that follow him, but not while he aims his bombs.
int PLAYERcamManTieBomber::RS_canChangeFollowCamera()
{
    return !RS_isBombActive();
}

void PLAYERcamManTieBomber::RS_initCockpitCamera(CAMERAfollow *camera)
{
    TAGpoint part;

    part.RS_setTarget(cockpit->handle, 4, zero_vector);
    camera->RS_setController(part);
    camera->follow_distance = 0.0f;
    part.RS_setTarget(cockpit->handle, -1, zero_vector);
    camera->RS_setTarget(part);
}

OBJtieBomberPlayer *OBJtieBomberPlayer::RS_create(int type)
{
    return new OBJtieBomberPlayer(type);
}

void OBJtieBomberPlayer::RS_update()
{
    RS_aimingUpdateTarget(*this);
    OBJtieBomber::RS_update();
    RS_updatePlayer(frame_seconds);
}

void OBJtieBomberPlayer::RS_applyVelocity()
{
    RS_moveByVelocity(1, frame_seconds);
}

int OBJtieBomberPlayer::RS_handleMessage(Message *message)
{
    return RS_playerHandleMessage(message, 0, 0);
}

void OBJtieBomberPlayer::RS_draw(int unk_arg)
{
    if (RS_isVisible()) {
        R3Object &actor = *this;

        RS_objectDrawModel(actor, unk_arg, actor.model_handle);
    }
}

extern "C" {

void RS_tiebomberPlayWeaponSound(OBJtieBomberPlayer *player, int weapon, void *sound_object)
{
    if (player->RS_isInCockpitView()) {
        if (weapon == 0)
            RS_eventPlayAtPlace(sound_object, "player_tiebomber_missile_int");
        else
            RS_eventPlayAtPlace(sound_object, "player_tiebomber_bomb_int");
    } else {
        if (weapon == 0)
            RS_eventPlayAtPlace(sound_object, "player_tiebomber_missile_ext");
        else
            RS_eventPlayAtPlace(sound_object, "player_tiebomber_bomb_ext");
    }
}

}

// Virtual function of AUD::OBJservices for a player's ship: starts or stops the sound of its engine.
void OBJtieBomberPlayer::RS_setSoundOn(int is_on)
{
    if (is_on)
        RS_eventTurnOnAtObject(*this, "player_tiebomber_engine_ext");
    else
        RS_eventTurnOffAtObject(*this, "player_tiebomber_engine_ext");
}

extern "C" {

void RS_tiebomberPlayFlybySound(void)
{
    RS_eventPlay("player_tiebomber_flyby");
}

void fn_7F469C20(OBJtieBomberPlayer *player, float *value_a, float *value_b)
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
