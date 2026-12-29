// The classes OBJnSFPlayer, PLAYERconfigEntryNSF, PLAYERcockpitNSF, PLAYERcraftNSF and PLAYERcamManNSF.

class type_info;
#pragma implementation "OBJnSFPlayer"
#pragma implementation "PLAYERconfigEntryNSF"
#pragma implementation "PLAYERcockpitNSF"
#pragma implementation "PLAYERcraftNSF"
#pragma implementation "PLAYERcamManNSF"

#include "audio/events.h"
#include "camera/camera.h"
#include "camera/player_camera.h"
#include "globals.h"
#include "objects/object.h"
#include "player/player.h"
#include "player/player_config.h"
#include "player_craft/cockpit.h"
#include "player_craft/craft_config.h"

extern const WPNPlayerLaser::LevelDamages nsf1_player_laser_damages; // the same for every craft
extern const WPNPlayerLaser::PARABase *const nsf1_player_laser_levels[4]; // all four are the settings below
extern const RocketParams nsf1_player_rocket_params;
extern const int nsf1_player_target_types;
extern const NodeNames nsf1_cockpit_parts;

// Sets every value of the settings of the N-1 starfighter: first the general defaults of all craft, then its name and its own
// numbers. At the end it reads what the registry has for it.
void PLAYERconfigEntryNSF::RS_setDefaults()
{
    PLAYERconfigEntryCraft::RS_setDefaults();

    RS_gsysStrncpy(name, "nsf", sizeof(name));
    name[sizeof(name) - 1] = 0;

    float lowest_speed = RS_units(9.0f);
    float unk_14 = RS_units(16.0f) * 1.4f;
    float highest_speed = RS_units(32.0f) * 1.4f;
    min_speed = speed_scale * lowest_speed;
    idle_speed = speed_scale * unk_14;
    max_speed = speed_scale * highest_speed;
    accel = max_speed / 3.0f;
    max_accel = accel / 3.0f;
    brake_rate = -max_speed / 3.0f;
    max_brake_rate = brake_rate * 0.125f;
    idle_accel = -brake_rate;
    yaw_speed = 40.0f;
    pitch_speed = 36.0f;
    min_pitch = -360.0f;
    max_pitch = 360.0f;
    roll_speed = 40.0f;
    min_roll = -60.0f;
    max_roll = 60.0f;
    agility = 1.6f;
    roll_agility = 3.0f;
    has_droid = 1;
    health = RS_craftHealth(150.0f);
    track_count = 1;
    cam_dist = RS_units(1.5f) * 3.0f;
    look_around_pitch_min = -40.0f;
    look_around_pitch_max = 8.0f;
    look_around_turn_min = -90.0f;
    look_around_turn_max = 90.0f;
    unk_a4 = unk_a0 = 100.0f;
    tight_turn_yaw_scale = tight_turn_roll_scale = 1.5f;
    shows_start = 1;

    RS_loadSettings();
}

// How much farther away the camera is: 1 at his lowest speed to 2 at his highest one.
float PLAYERcamManNSF::RS_getSpeedFactor()
{
    Transform *transform = RS_getPlayer()->RS_getTransform();
    float lowest = RS_getPlayer()->RS_getConfigMinSpeed();
    float highest = RS_getPlayer()->RS_getConfigMaxSpeed();
    return (transform->speed - lowest) / (highest - RS_getPlayer()->RS_getConfigMinSpeed()) + 1.0f;
}

// Behind the craft, looking at a place in front of it.
void PLAYERcamManNSF::RS_initFollowCamera(CAMERAfollow *camera)
{
    static Vec3 camera_offset = VEC3(0.0f, 4.2f, -12.0f);
    static Vec3 target_offset = VEC3(0.0f, 1.6f, 30.0f);

    TAGpoint controller;

    controller.RS_setTarget(object_handle, -1, camera_offset);
    camera->RS_setController(controller);
    camera->follow_distance = RS_playerGetDistance();

    controller.RS_setTarget(object_handle, -1, target_offset);
    camera->RS_setTarget(controller);
    camera->follow_distance = RS_playerGetDistance();
    camera->follow_speed = camera->full_follow_speed = 280.0f;
}

// Closer behind the craft, looking at the craft itself.
void PLAYERcamManNSF::RS_initFollowCloseCamera(CAMERAfollow *camera)
{
    static Vec3 camera_offset = VEC3(0.0f, 2.6f, -7.3f);

    TAGpoint controller;

    controller.RS_setTarget(object_handle, -1, camera_offset);
    camera->RS_setController(controller);
    camera->follow_distance = RS_playerGetDistance();
    camera->follow_speed = camera->full_follow_speed = 350.0f;

    controller.RS_setTarget(object_handle, -1, zero_vector);
    camera->RS_setTarget(controller);
}

void PLAYERcamManNSF::RS_initFollowFarCamera(CAMERAfollow *camera)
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

int OBJnSFPlayer::RS_initCraft(int index)
{
    static const WPNPlayerLaser::PARABase laser_settings(&nsf1_player_laser_damages, 600.0f, 6000.0f, 50.0f, 1.0f, 2000.0f, 3.62f,
                                                         0.025f, 0.05f, 1.0f, 2.5f, 0.9f, 0.95f);
    R3Object &ship = *this;

    RS_init();
    RS_setUpPlayer(index);
    ship.tree_item = RS_collideAddObject(&ship);
    RS_objectFindRooms(&ship);

    laser = new WPNPlayerLaser(ship, -1, -1, 0);
    RS_ownerSetWeaponSlot(this, 0, laser, 0);
    RS_playerLaserSetLevelSettings(laser, 0, nsf1_player_laser_levels);
    RS_playerLaserSetTargetTypes(laser, &nsf1_player_target_types);

    rocket = new WPNplayerRocket(ship, &nsf1_player_rocket_params);
    RS_ownerSetWeaponSlot(this, 2, rocket, 1);

    RS_aimingStart(*this, TARGET_COMPUTER_CRAFT);
    return 1;
}

PLAYERcraft *PLAYERcockpitNSF::RS_getCraftConst()
{
    return craft;
}

PLAYERcraft *PLAYERcockpitNSF::RS_getCraft()
{
    return craft;
}

PLAYER *PLAYERcamManNSF::RS_getPlayerConst()
{
    return craft;
}

PLAYER *PLAYERcamManNSF::RS_getPlayer()
{
    return craft;
}

void PLAYERcamManNSF::RS_setPlayer(PLAYER *player)
{
    craft = dynamic_cast<PLAYERcraftNSF *>(player);
}

PLAYERconfigEntryNSF::PLAYERconfigEntryNSF()
{
    RS_setDefaults();
}

PLAYERconfigEntryNSF::~PLAYERconfigEntryNSF()
{
}

void PLAYERcockpitNSF::RS_delete()
{
    RS_free();
    delete this;
}

int PLAYERcockpitNSF::RS_init(PLAYERcraft *player)
{
    node_names = &nsf1_cockpit_parts;
    PLAYERcockpit::RS_init(player);
    panel_displays[3] = 1;
    panel_displays[2] = 2;
    panel_displays[0] = 3;
    panel_displays[1] = 0;
    return 1;
}

void PLAYERcockpitNSF::RS_setCraft(PLAYERcraft *player)
{
    craft = dynamic_cast<PLAYERcraftNSF *>(player);
}

void PLAYERcockpitNSF::RS_reset()
{
    PLAYERcockpit::RS_reset();
}

void PLAYERcockpitNSF::RS_updateParts()
{
}

PLAYERcraftNSF::~PLAYERcraftNSF()
{
}

void PLAYERcraftNSF::RS_createCockpit()
{
    PLAYERcockpitNSF *cockpit = new PLAYERcockpitNSF;

    cockpit->RS_init(this);
    this->cockpit = cockpit;
}

void PLAYERcraftNSF::RS_createCameraManager()
{
    camera_manager = new PLAYERcamManNSF;
    RS_getCameraManager()->RS_init(this);
}

void PLAYERcraftNSF::RS_resetValues(int flags, int mode)
{
    PLAYERcraft::RS_resetValues(flags, mode);
}

void PLAYERcraftNSF::RS_updateSpecialControls(float)
{
}

void PLAYERcraftNSF::RS_updateSpeedFactors(float)
{
}

PLAYERcamManNSF::PLAYERcamManNSF()
{
}

PLAYERcamManNSF::~PLAYERcamManNSF()
{
}

float PLAYERcamManNSF::RS_playerGetDistance()
{
    return distance;
}

void PLAYERcamManNSF::RS_initCockpitCamera(CAMERAfollow *camera)
{
    TAGpoint controller;

    controller.RS_setTarget(cockpit->handle, 7, zero_vector);
    camera->RS_setController(controller);
    camera->follow_distance = 0.0f;

    controller.RS_setTarget(cockpit->handle, -1, zero_vector);
    camera->RS_setTarget(controller);
}

OBJnSFPlayer *OBJnSFPlayer::RS_create(int type)
{
    return new OBJnSFPlayer(type);
}

void OBJnSFPlayer::RS_delete()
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

void OBJnSFPlayer::RS_update()
{
    RS_aimingUpdate(*this);
    OBJnSF::RS_update();
    RS_updatePlayer(frame_seconds);
}

void OBJnSFPlayer::RS_applyVelocity()
{
    RS_moveByVelocity(1, frame_seconds);
}

int OBJnSFPlayer::RS_handleMessage(Message *message)
{
    RS_playerHandleMessage(message, 0, 0);
}

void OBJnSFPlayer::RS_draw(int unk_arg)
{
    if (RS_isVisible()) {
        R3Object &actor = *this;

        RS_objectDrawModel(actor, unk_arg, actor.model_handle);
    }
}

extern "C" {

void RS_nsf1PlayWeaponSound(OBJnSFPlayer *player, int weapon, void *sound_object)
{
    if (player->RS_isInCockpitView()) {
        if (weapon == 0)
            RS_eventPlayAtPlace(sound_object, "player_nsf1_laser_int");
        else
            RS_eventPlayAtPlace(sound_object, "player_nsf1_proton_torpedo_int");
    } else {
        if (weapon == 0)
            RS_eventPlayAtPlace(sound_object, "player_nsf1_laser_ext");
        else
            RS_eventPlayAtPlace(sound_object, "player_nsf1_proton_torpedo_ext");
    }
}

void RS_nsf1SetPlayerEngineEffect(OBJnSFPlayer *player, int is_on)
{
    if (is_on) {
        player->is_inside = 0;
        RS_eventTurnOnAtObject(*player, "player_nsf1_engine_ext");
    } else if (player->is_inside) {
        RS_eventTurnOffAtObject(*player, "player_nsf1_engine_int");
    } else {
        RS_eventTurnOffAtObject(*player, "player_nsf1_engine_ext");
    }
}

void RS_nsf1SetInsideView(OBJnSFPlayer *player, int is_inside)
{
    player->PLAYER::RS_setInsideView(is_inside);
    player->is_inside = is_inside;
    if (is_inside) {
        RS_eventTurnOnAtObject(*player, "player_nsf1_engine_int");
        RS_eventTurnOffAtObject(*player, "player_nsf1_engine_ext");
    } else {
        RS_eventTurnOnAtObject(*player, "player_nsf1_engine_ext");
        RS_eventTurnOffAtObject(*player, "player_nsf1_engine_int");
    }
}

void RS_nsf1PlayFlybySound(void)
{
    RS_eventPlay("player_nsf1_flyby");
}

void fn_7F45FD54(OBJnSFPlayer *player, float *value_a, float *value_b)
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
