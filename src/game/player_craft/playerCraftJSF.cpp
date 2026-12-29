// The classes OBJjSFPlayer, PLAYERconfigEntryJSF, PLAYERcockpitJSF, PLAYERcraftJSF and PLAYERcamManJSF.

class type_info;
#pragma implementation "OBJjSFPlayer"
#pragma implementation "PLAYERconfigEntryJSF"
#pragma implementation "PLAYERcockpitJSF"
#pragma implementation "PLAYERcraftJSF"
#pragma implementation "PLAYERcamManJSF"

#include "audio/events.h"
#include "camera/camera.h"
#include "camera/player_camera.h"
#include "globals.h"
#include "math_asm.h"
#include "objects/object.h"
#include "player/player.h"
#include "player/player_config.h"
#include "player_craft/cockpit.h"
#include "player_craft/craft_config.h"

extern const WPNPlayerLaser::LevelDamages jsf_laser_level_damages; // the same for every craft
extern const WPNPlayerLaser::PARABase *const jsf_laser_levels[4]; // all four are the settings below
extern const int jsf_laser_hit_types;
extern const RocketParams jsf_rocket_params;
extern const NodeNames jsf_cockpit_parts;

// Sets every value of the settings of the JSF: first the general defaults of all craft, then its name and its own numbers. At the end it reads
// what the registry has for it.
void PLAYERconfigEntryJSF::RS_setDefaults()
{
    PLAYERconfigEntryCraft::RS_setDefaults();

    RS_setConfigName(this, "jsf");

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
    roll_speed = 55.0f;
    min_roll = -65.0f;
    max_roll = 65.0f;
    agility = 1.6f;
    roll_agility = 1.8f;
    has_droid = 1;
    track_count = 1;
    health = RS_craftHealth(75.0f);
    cam_dist = 50.0f;
    look_around_pitch_min = -40.0f;
    look_around_pitch_max = 15.0f;
    look_around_turn_min = -45.0f;
    look_around_turn_max = 45.0f;
    unk_a4 = unk_a0 = 100.0f;
    tight_turn_yaw_scale = tight_turn_roll_scale = 1.5f;
    boost_time = 3.0f;
    boost_recharge_time = 15.0f;
    boost_speed_scale = 0.5f;
    boost_agility_scale = 0.8f;
    has_boost = 1;
    shows_start = 1;

    RS_loadSettings();
}

// The extra speed grows in the first half of a speed-up; after its end it fades for half as long again.
void PLAYERcraftJSF::RS_updateSpeedFactors(float elapsed)
{
    RS_setSpeedupProgress(RS_getSpeedupTime() / RS_getCraftConfig()->boost_time);

    if (RS_getSpeedupProgress() > 1.0f) {
        if (RS_getSpeedupProgress() < 1.5f)
            RS_setSpeedFactor(RS_getBoostSpeedScale() * (1.0f - (RS_getSpeedupProgress() - 1.0f) * 2.0f) + 1.0f);
        else
            RS_setSpeedFactor(1.0f);
        RS_setAgility(RS_getConfigAgility());
    } else {
        float unk_value;
        if (RS_getSpeedupProgress() < 0.5f) {
            float ramp = RS_getSpeedupProgress() * 2.0f;
            float full = RS_getBoostSpeedScale();
            unk_value = RS_lerp(0.0f, full, ramp) + 1.0f;
        } else {
            unk_value = RS_getBoostSpeedScale() + 1.0f;
        }
        RS_setSpeedFactor(unk_value);
        RS_setAgility(RS_getConfigAgility() * RS_getBoostAgilityScale());
    }

    RS_setSpeedupTime(RS_getSpeedupTime() + elapsed);
}

float PLAYERcamManJSF::RS_getSpeedFactor()
{
    RS_getPlayer()->RS_getSpeedFactor();
}

float PLAYERcamManJSF::RS_playerGetDistance()
{
    return distance;
}

// How fast the camera follows.
inline void RS_setScale(CAMERAfollow *camera, float size, float unit)
{
    camera->follow_speed = camera->full_follow_speed = size * unit * 2.1f;
}

// Sets up the camera that follows the Jedi starfighter: where it is and what it looks at, both as seen from the ship, and how it moves.
void PLAYERcamManJSF::RS_initFollowCamera(CAMERAfollow *camera)
{
    static Vec3 camera_offset = VEC3(0.0f, 4.5f, -10.0f);
    static Vec3 target_offset = VEC3(0.0f, 1.7f, 30.0f);

    TAGpoint controller;

    controller.RS_setTarget(object_handle, -1, camera_offset);
    camera->RS_setController(controller);
    camera->follow_distance = RS_playerGetDistance();

    controller.RS_setTarget(object_handle, -1, target_offset);
    camera->RS_setTarget(controller);
    camera->follow_distance = RS_playerGetDistance();
    RS_setScale(camera, 30.0f, 7.3125f);
}

void PLAYERcamManJSF::RS_initFollowCloseCamera(CAMERAfollow *camera)
{
    static Vec3 camera_offset = VEC3(0.0f, 1.55f, -12.25f);
    static Vec3 target_offset = VEC3(0.0f, 0.0f, 0.0f);

    TAGpoint controller;

    controller.RS_setTarget(object_handle, -1, camera_offset);
    camera->RS_setController(controller);
    camera->follow_distance = RS_playerGetDistance();
    camera->follow_speed = camera->full_follow_speed = (RS_units(30.0f) * 1.9f);

    controller.RS_setTarget(object_handle, -1, target_offset);
    camera->RS_setTarget(controller);
}

void PLAYERcamManJSF::RS_initFollowFarCamera(CAMERAfollow *camera)
{
    Vec3 first;
    first.RS_set(0.0f, RS_quarterUnits(4.5f), RS_units(-6.0f) * 0.75f * 2.0f);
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

// Sets up the player's JSF: the ship, the player, its laser and its rockets, and then the aiming.
int OBJjSFPlayer::RS_initCraft(int index)
{
    static const WPNPlayerLaser::PARABase laser_settings(&jsf_laser_level_damages, 750.0f, 6000.0f, 50.0f, 1.0f, 2000.0f, 3.62f,
                                                         0.03f, 0.06f, 1.0f, 2.5f, 0.9f, 0.95f);
    R3Object &ship = *this;

    RS_init();
    RS_setUpPlayer(index);
    ship.tree_item = RS_collideAddObject(&ship);
    RS_objectFindRooms(&ship);

    laser = new WPNPlayerLaser(ship, -1, -1, 0);
    RS_ownerSetWeaponSlot(this, 0, laser, 0);
    RS_playerLaserSetLevelSettings(laser, 0, jsf_laser_levels);
    RS_playerLaserSetTargetTypes(laser, &jsf_laser_hit_types);
    laser->RS_setLeadsTarget(1);

    rocket = new WPNplayerRocket(ship, &jsf_rocket_params);
    RS_ownerSetWeaponSlot(this, 1, rocket, 1);

    RS_aimingStart(*this, TARGET_COMPUTER_CRAFT);
    return 1;
}

PLAYERcraft *PLAYERcockpitJSF::RS_getCraftConst()
{
    return craft;
}

PLAYERcraft *PLAYERcockpitJSF::RS_getCraft()
{
    return craft;
}

PLAYER *PLAYERcamManJSF::RS_getPlayerConst()
{
    return craft;
}

PLAYER *PLAYERcamManJSF::RS_getPlayer()
{
    return craft;
}

void PLAYERcamManJSF::RS_setPlayer(PLAYER *player)
{
    craft = dynamic_cast<PLAYERcraftJSF *>(player);
}

float PLAYERcamManJSF::RS_getSpeedupProgress()
{
    if (!craft)
        return 1.0f;
    return craft->RS_getSpeedupProgress();
}

PLAYERconfigEntryJSF::PLAYERconfigEntryJSF()
{
    RS_setDefaults();
}

PLAYERconfigEntryJSF::~PLAYERconfigEntryJSF()
{
}

void PLAYERcockpitJSF::RS_delete()
{
    RS_free();
    delete this;
}

int PLAYERcockpitJSF::RS_init(PLAYERcraft *player)
{
    node_names = &jsf_cockpit_parts;
    PLAYERcockpit::RS_init(player);
    panel_displays[0] = 1;
    panel_displays[1] = 0;
    panel_displays[2] = 2;
    panel_displays[3] = 3;
    return 1;
}

void PLAYERcockpitJSF::RS_setCraft(PLAYERcraft *player)
{
    craft = dynamic_cast<PLAYERcraftJSF *>(player);
}

void PLAYERcockpitJSF::RS_reset()
{
    PLAYERcockpit::RS_reset();
}

// Moves the parts of a player's JSF that show in its cockpit, for one frame: there are none, but it does what other cockpits do while his view is
// from inside.
void PLAYERcockpitJSF::RS_updateParts()
{
    if (RS_getCraft()->RS_getCameraManager()->RS_isInCockpitView())
        PLAYERcockpit::RS_updateParts();
}

PLAYERcraftJSF::~PLAYERcraftJSF()
{
}

void PLAYERcraftJSF::RS_createCockpit()
{
    PLAYERcockpitJSF *cockpit = new PLAYERcockpitJSF;

    cockpit->RS_init(this);
    this->cockpit = cockpit;
}

void PLAYERcraftJSF::RS_createCameraManager()
{
    camera_manager = new PLAYERcamManJSF;
    RS_getCameraManager()->RS_init(this);
}

void PLAYERcraftJSF::RS_resetValues(int flags, int mode)
{
    PLAYERcraft::RS_resetValues(flags, mode);
}

void PLAYERcraftJSF::RS_updateSpecialControls(float)
{
    if (RS_getSpeedupTime() >= RS_getCraftConfig()->boost_recharge_time && RS_isSpecialButtonPressed())
        RS_startSpeedup();
}

PLAYERcamManJSF::PLAYERcamManJSF()
{
}

PLAYERcamManJSF::~PLAYERcamManJSF()
{
}

void PLAYERcamManJSF::RS_init(PLAYER *player)
{
    PLAYERcameraManager::RS_init(player);
    RS_setZoomEffectOn(1);
}

void PLAYERcamManJSF::RS_initCockpitCamera(CAMERAfollow *camera)
{
    TAGpoint controller;

    controller.RS_setTarget(cockpit->handle, 20, zero_vector);
    camera->RS_setController(controller);
    camera->follow_distance = 0.0f;

    controller.RS_setTarget(cockpit->handle, -1, zero_vector);
    camera->RS_setTarget(controller);
}

OBJjSFPlayer *OBJjSFPlayer::RS_create(int type)
{
    return new OBJjSFPlayer(type);
}

void OBJjSFPlayer::RS_delete()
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

void OBJjSFPlayer::RS_resetValues(int flags, int mode)
{
    PLAYERcraft::RS_resetValues(flags, mode);
}

void OBJjSFPlayer::RS_update()
{
    RS_aimingUpdate(*this);
    OBJjSF::RS_update();
    RS_updatePlayer(frame_seconds);
}

void OBJjSFPlayer::RS_applyVelocity()
{
    RS_moveByVelocity(1, frame_seconds);
}

int OBJjSFPlayer::RS_handleMessage(Message *message)
{
    RS_playerHandleMessage(message, 0, 0);
}

void OBJjSFPlayer::RS_draw(int unk_arg)
{
    if (RS_isVisible()) {
        R3Object &actor = *this;

        RS_objectDrawModel(actor, unk_arg, actor.model_handle);
    }
}

void OBJjSFPlayer::RS_startSpeedup()
{
    RS_playerCraftStartSpeedup(this);
    RS_playSpeedupEffect();
}

void OBJjSFPlayer::RS_playWeaponSound(int weapon, void *sound_object, int)
{
    if (RS_isInCockpitView()) {
        if (weapon == 0)
            RS_eventPlayAtPlace(sound_object, "player_jsf_laser_int");
        else
            RS_eventPlayAtPlace(sound_object, "player_jsf_sonic_mine_release_int");
    } else {
        if (weapon == 0)
            RS_eventPlayAtPlace(sound_object, "player_jsf_laser_ext");
        else
            RS_eventPlayAtPlace(sound_object, "player_jsf_sonic_mine_release_ext");
    }
}

extern "C" {

void RS_jsfSetInsideView(OBJjSFPlayer *player, int is_inside)
{
    player->PLAYER::RS_setInsideView(is_inside);
    player->is_inside = is_inside;
    if (is_inside) {
        RS_eventTurnOnAtObject(*player, "player_jsf_engine_int");
        RS_eventTurnOffAtObject(*player, "player_jsf_engine_ext");
    } else {
        RS_eventTurnOnAtObject(*player, "player_jsf_engine_ext");
        RS_eventTurnOffAtObject(*player, "player_jsf_engine_int");
    }
}

void RS_jsfSetPlayerEngineEffect(OBJjSFPlayer *player, int is_on)
{
    if (is_on) {
        player->is_inside = 0;
        RS_eventTurnOnAtObject(*player, "player_jsf_engine_ext");
    } else if (player->is_inside) {
        RS_eventTurnOffAtObject(*player, "player_jsf_engine_int");
    } else {
        RS_eventTurnOffAtObject(*player, "player_jsf_engine_ext");
    }
}

void RS_jsfPlaySpeedupEffect(OBJjSFPlayer *player)
{
    if (player->RS_isInCockpitView())
        RS_eventPlayAtObject(*player, "player_jsf_speedup_int");
    else
        RS_eventPlayAtObject(*player, "player_jsf_speedup_ext");
}

void RS_jsfPlayFlybySound(void)
{
    RS_eventPlay("player_jsf_flyby");
}

void fn_7F4897F0(OBJjSFPlayer *player, float *value_a, float *value_b)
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
