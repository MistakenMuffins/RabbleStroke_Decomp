// The classes OBJcloudCarPlayer, PLAYERconfigEntryCloudCar, PLAYERcockpitCloudCar, PLAYERcraftCloudCar and PLAYERcamManCloudCar.

class type_info;
#pragma implementation "OBJcloudCarPlayer"
#pragma implementation "PLAYERconfigEntryCloudCar"
#pragma implementation "PLAYERcockpitCloudCar"
#pragma implementation "PLAYERcraftCloudCar"
#pragma implementation "PLAYERcamManCloudCar"

#include "audio/events.h"
#include "camera/camera.h"
#include "camera/player_camera.h"
#include "globals.h"
#include "objects/object.h"
#include "player/player.h"
#include "player/player_config.h"
#include "player_craft/cockpit.h"

extern const WPNPlayerLaser::LevelDamages cloudcar_player_laser_damages; // the same for every craft
extern const WPNPlayerLaser::PARABase *const cloudcar_player_laser_levels[4]; // all four are the settings below
extern const int cloudcar_player_target_types;
extern const NodeNames cloudcar_cockpit_parts;

// Sets every value of the settings of the cloud car: first the general defaults of all craft, then its name and its own
// numbers. At the end it reads what the registry has for it.
void PLAYERconfigEntryCloudCar::RS_setDefaults()
{
    PLAYERconfigEntryCraft::RS_setDefaults();

    RS_gsysStrncpy(name, "cloudcar", sizeof(name));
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
    yaw_speed = 44.0f;
    pitch_speed = 30.4f;
    min_pitch = -360.0f;
    max_pitch = 360.0f;
    roll_speed = 41.0f;
    min_roll = -65.0f;
    max_roll = 65.0f;
    agility = 1.6f;
    roll_agility = 1.8f;
    has_droid = 0;
    track_count = 1;
    cam_dist = RS_units(1.5f) * 3.0f;
    look_around_pitch_min = -40.0f;
    look_around_pitch_max = 15.0f;
    look_around_turn_min = -110.0f;
    look_around_turn_max = 110.0f;
    unk_a4 = unk_a0 = 100.0f;
    tight_turn_yaw_scale = tight_turn_roll_scale = 1.5f;

    RS_loadSettings();
}

// How much farther away the camera is: 1 at his lowest speed to 2 at his highest one.
float PLAYERcamManCloudCar::RS_getSpeedFactor()
{
    Transform *transform = RS_getPlayer()->RS_getTransform();
    float lowest = RS_getPlayer()->RS_getConfigMinSpeed();
    float highest = RS_getPlayer()->RS_getConfigMaxSpeed();
    return (transform->speed - lowest) / (highest - RS_getPlayer()->RS_getConfigMinSpeed()) + 1.0f;
}

// Behind the craft, looking at a place in front of it.
void PLAYERcamManCloudCar::RS_initFollowCamera(CAMERAfollow *camera)
{
    static Vec3 camera_offset = VEC3(0.0f, 4.2f, -10.0f);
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

// Closer behind the craft, looking at the craft itself.
void PLAYERcamManCloudCar::RS_initFollowCloseCamera(CAMERAfollow *camera)
{
    static Vec3 camera_offset = VEC3(0.0f, 1.6f, -2.3f);

    TAGpoint controller;

    controller.RS_setTarget(object_handle, -1, camera_offset);
    camera->RS_setController(controller);
    camera->follow_distance = RS_playerGetDistance();
    camera->follow_speed = camera->full_follow_speed = 270.0f;

    controller.RS_setTarget(object_handle, -1, zero_vector);
    camera->RS_setTarget(controller);
}

void PLAYERcamManCloudCar::RS_initFollowFarCamera(CAMERAfollow *camera)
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

int OBJcloudCarPlayer::RS_initCraft(int index)
{
    static const WPNPlayerLaser::PARABase laser_settings(&cloudcar_player_laser_damages, 600.0f, 6000.0f, 50.0f, 1.0f, 2000.0f, 3.62f,
                                                         0.03f, 0.06f, 1.0f, 2.5f, 0.9f, 0.95f);
    R3Object &ship = *this;

    RS_init();
    RS_setUpPlayer(index);
    ship.tree_item = RS_collideAddObject(&ship);
    RS_objectFindRooms(&ship);

    laser = new WPNPlayerLaser(ship, -1, -1, 0);
    RS_ownerSetWeaponSlot(this, 0, laser, 0);
    RS_playerLaserSetLevelSettings(laser, 0, cloudcar_player_laser_levels);
    RS_playerLaserSetTargetTypes(laser, &cloudcar_player_target_types);

    RS_aimingStart(*this, TARGET_COMPUTER_CRAFT);
    return 1;
}

PLAYERcraft *PLAYERcockpitCloudCar::RS_getCraftConst()
{
    return craft;
}

PLAYERcraft *PLAYERcockpitCloudCar::RS_getCraft()
{
    return craft;
}

PLAYER *PLAYERcamManCloudCar::RS_getPlayerConst()
{
    return craft;
}

PLAYER *PLAYERcamManCloudCar::RS_getPlayer()
{
    return craft;
}

void PLAYERcamManCloudCar::RS_setPlayer(PLAYER *player)
{
    craft = dynamic_cast<PLAYERcraftCloudCar *>(player);
}

PLAYERconfigEntryCloudCar::PLAYERconfigEntryCloudCar()
{
    RS_setDefaults();
}

PLAYERconfigEntryCloudCar::~PLAYERconfigEntryCloudCar()
{
}

void PLAYERcockpitCloudCar::RS_delete()
{
    RS_free();
    delete this;
}

int PLAYERcockpitCloudCar::RS_init(PLAYERcraft *player)
{
    node_names = &cloudcar_cockpit_parts;
    PLAYERcockpit::RS_init(player);
    panel_displays[3] = 3;
    panel_displays[2] = 2;
    panel_displays[0] = 0;
    panel_displays[1] = 1;
    return 1;
}

void PLAYERcockpitCloudCar::RS_setCraft(PLAYERcraft *player)
{
    craft = dynamic_cast<PLAYERcraftCloudCar *>(player);
}

void PLAYERcockpitCloudCar::RS_reset()
{
    PLAYERcockpit::RS_reset();
}

void PLAYERcockpitCloudCar::RS_updateParts()
{
    if (RS_getCraft()->RS_getCameraManager()->RS_isInCockpitView())
        RS_simaUpdateModel(*this);
}

PLAYERcraftCloudCar::~PLAYERcraftCloudCar()
{
}

void PLAYERcraftCloudCar::RS_createCockpit()
{
    PLAYERcockpitCloudCar *cockpit = new PLAYERcockpitCloudCar;

    cockpit->RS_init(this);
    this->cockpit = cockpit;
}

void PLAYERcraftCloudCar::RS_createCameraManager()
{
    camera_manager = new PLAYERcamManCloudCar;
    RS_getCameraManager()->RS_init(this);
}

void PLAYERcraftCloudCar::RS_resetValues(int flags, int mode)
{
    PLAYERcraft::RS_resetValues(flags, mode);
}

void PLAYERcraftCloudCar::RS_updateSpecialControls(float)
{
}

void PLAYERcraftCloudCar::RS_updateSpeedFactors(float)
{
}

PLAYERcamManCloudCar::PLAYERcamManCloudCar()
{
}

PLAYERcamManCloudCar::~PLAYERcamManCloudCar()
{
}

float PLAYERcamManCloudCar::RS_playerGetDistance()
{
    return distance;
}

void PLAYERcamManCloudCar::RS_initCockpitCamera(CAMERAfollow *camera)
{
    TAGpoint part;

    part.RS_setTarget(cockpit->handle, 4, zero_vector);
    camera->RS_setController(part);
    camera->follow_distance = 0.0f;
    part.RS_setTarget(cockpit->handle, -1, zero_vector);
    camera->RS_setTarget(part);
}

OBJcloudCarPlayer *OBJcloudCarPlayer::RS_create(int type)
{
    return new OBJcloudCarPlayer(type);
}

void OBJcloudCarPlayer::RS_delete()
{
    PLAYERcraft *craft = this;

    craft->RS_free();
    static_cast<OBJcraft *>(this)->RS_free();
    craft->RS_freeModel();
    if (laser)
        delete laser;
    delete this;
}

void OBJcloudCarPlayer::RS_update()
{
    RS_aimingUpdate(*this);
    OBJcloudCar::RS_update();
    RS_updatePlayer(frame_seconds);
}

void OBJcloudCarPlayer::RS_applyVelocity()
{
    RS_moveByVelocity(1, frame_seconds);
}

int OBJcloudCarPlayer::RS_handleMessage(Message *message)
{
    RS_playerHandleMessage(message, 0, 0);
}

void OBJcloudCarPlayer::RS_draw(int unk_arg)
{
    if (RS_isVisible()) {
        R3Object &actor = *this;

        RS_objectDrawModel(actor, unk_arg, actor.model_handle);
    }
}

void OBJcloudCarPlayer::RS_playWeaponSound(int weapon, void *sound_object, int)
{
    if (weapon == 0) {
        if (RS_isInCockpitView())
            RS_eventPlayAtPlace(sound_object, "player_cloudcar_laser_int");
        else
            RS_eventPlayAtPlace(sound_object, "player_cloudcar_laser_ext");
    }
}

extern "C" {

void RS_cloudcarSetPlayerEngineEffect(OBJcloudCarPlayer *player, int is_on)
{
    if (is_on) {
        player->is_inside = 0;
        RS_eventTurnOnAtObject(*player, "player_cloudcar_engine_ext");
    } else if (player->is_inside) {
        RS_eventTurnOffAtObject(*player, "player_cloudcar_engine_int");
    } else {
        RS_eventTurnOffAtObject(*player, "player_cloudcar_engine_ext");
    }
}

void RS_cloudcarSetInsideView(OBJcloudCarPlayer *player, int is_inside)
{
    player->PLAYER::RS_setInsideView(is_inside);
    player->is_inside = is_inside;
    if (is_inside) {
        RS_eventTurnOnAtObject(*player, "player_cloudcar_engine_int");
        RS_eventTurnOffAtObject(*player, "player_cloudcar_engine_ext");
    } else {
        RS_eventTurnOnAtObject(*player, "player_cloudcar_engine_ext");
        RS_eventTurnOffAtObject(*player, "player_cloudcar_engine_int");
    }
}

void RS_cloudcarPlayFlybySound(void)
{
    RS_eventPlay("player_cloudcar_flyby");
}

void fn_7F4500A4(OBJcloudCarPlayer *player, float *value_a, float *value_b)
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
