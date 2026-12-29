// The classes OBJslavePlayer, PLAYERconfigEntrySlave, PLAYERcockpitSlave, PLAYERcraftSlave, PLAYERcamManSlave and more.

class type_info;
#pragma implementation "OBJslavePlayer"
#pragma implementation "PLAYERconfigEntrySlave"
#pragma implementation "PLAYERcockpitSlave"
#pragma implementation "PLAYERcraftSlave"
#pragma implementation "PLAYERcamManSlave"
#pragma implementation "OBJslaveEp2Player"

#include "audio/events.h"
#include "camera/camera.h"
#include "camera/player_camera.h"
#include "characters/character.h"
#include "globals.h"
#include "math/angle.h"
#include "math_asm.h"
#include "objects/object.h"
#include "player/player.h"
#include "player/player_config.h"
#include "player_craft/cockpit.h"

extern const float slave1_cockpit_wing_direction; // the direction in which its wings turn
extern const WPNPlayerLaser::LevelDamages slave1_player_laser_damages; // the same for every craft
extern const WPNPlayerLaser::PARABase *const slave1_player_laser_levels[4]; // all four are the settings below
extern const RocketParams slave1_player_rocket_params;
extern const int slave1_player_target_types;
extern const NodeNames slave1_cockpit_parts;

// Sets every value of the settings of Slave I: first the general defaults of all craft, then its name and its own
// numbers. At the end it reads what the registry has for it.
void PLAYERconfigEntrySlave::RS_setDefaults()
{
    PLAYERconfigEntryCraft::RS_setDefaults();

    RS_gsysStrncpy(name, "slave", sizeof(name));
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
    roll_speed = 55.0f;
    min_roll = -65.0f;
    max_roll = 65.0f;
    agility = 1.6f;
    roll_agility = 1.8f;
    tight_turn_yaw_scale = tight_turn_roll_scale = 1.5f;
    has_droid = 0;
    cam_dist = 50.0f;
    health = 450.0f;
    look_around_pitch_min = -40.0f;
    look_around_pitch_max = 15.0f;
    look_around_turn_min = -60.0f;
    look_around_turn_max = 60.0f;
    unk_a4 = unk_a0 = 100.0f;
    boost_speed_scale = 0.5f;
    boost_agility_scale = 0.8f;
    shows_start = 1;

    RS_loadSettings();
}

// Looks whether the wings and the flaps of the ship have moved, passes them on to its own model and updates that.
void PLAYERcockpitSlave::RS_showShipParts()
{
    if (RS_getCraft()->wings)
        RS_show(this, wing_position, RS_getCraft()->wings->RS_getWingPosition());
    else
        RS_show(this, wing_position, 0.0f);

    OBJslavePlayer *player = dynamic_cast<OBJslavePlayer *>(RS_getCraft());

    RS_show(this, flap_1_angle, player->flap_1.curve.value);
    RS_show(this, flap_2_angle, player->flap_2.curve.value);
    RS_show(this, flap_3_angle, player->flap_3.curve.value);

    SIMAhandler &handler = *this;

    if (is_changed) {
        RS_simaSetPart(handler, 12, slave1_cockpit_wing_direction * RS_toRadians(wing_position));
        RS_simaSetPart(handler, 10, flap_1_angle);
        RS_simaSetPart(handler, 11, flap_2_angle);
        RS_simaSetPart(handler, 8, flap_3_angle);
        RS_simaSetPart(handler, 9, flap_3_angle);
        is_changed = 0;
    }
    RS_simaUpdateModel(handler);
}

// Sets how fast the player's Slave I flies from the position of its wings: it is faster while they are closed. See
// PLAYERcraftBWing::RS_updateSpeedFactors for the B-wing.
void PLAYERcraftSlave::RS_updateSpeedFactors(float)
{
    if (!wings)
        return;

    if (!wings->RS_areWingsOpen() && !wings->RS_areWingsClosed()) {
        float fraction = wings->RS_getWingPosition();
        RS_setSpeedFactor(RS_getBoostSpeedScale() * (1.0f - fraction) + 1.0f);
        RS_setAgility(RS_lerp(RS_getConfigAgility() * RS_getBoostAgilityScale(), RS_getConfigAgility(), fraction));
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

// Behind the craft, looking at a place in front of it.
void PLAYERcamManSlave::RS_initFollowCamera(CAMERAfollow *camera)
{
    static Vec3 camera_offset = VEC3(0.0f, 12.0f, -40.0f);
    static Vec3 target_offset = VEC3(0.0f, 4.0f, 31.0f);

    TAGpoint controller;

    controller.RS_setTarget(object_handle, -1, camera_offset);
    camera->RS_setController(controller);
    camera->follow_distance = RS_playerGetDistance();

    controller.RS_setTarget(object_handle, -1, target_offset);
    camera->RS_setTarget(controller);
    camera->follow_distance = RS_playerGetDistance();
    camera->follow_speed = camera->full_follow_speed = 312.0f;
}

// Sets up the camera that follows from near by.
void PLAYERcamManSlave::RS_initFollowCloseCamera(CAMERAfollow *camera)
{
    Vec3 offset;
    offset.RS_set(0.0f, RS_quarterUnits(1.95f), -25.0f);
    TAGpoint part;

    part.RS_setTarget(object_handle, -1, offset);
    camera->RS_setController(part);
    camera->follow_distance = RS_playerGetDistance();
    camera->follow_speed = camera->full_follow_speed = 312.0f;
    part.RS_setTarget(object_handle, -1, zero_vector);
    camera->RS_setTarget(part);
}

void PLAYERcamManSlave::RS_initFollowFarCamera(CAMERAfollow *camera)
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

PLAYERcraftSlave::~PLAYERcraftSlave()
{
}

OBJslavePlayer::~OBJslavePlayer()
{
}

// Sets up the player's Slave I: the ship, the player, its laser and its rockets, and then the aiming.
int OBJslavePlayer::RS_initCraft(int index)
{
    static const WPNPlayerLaser::PARABase laser_settings(&slave1_player_laser_damages, 750.0f, 6000.0f, 50.0f, 1.0f, 2000.0f, 3.62f,
                                                         0.03f, 0.06f, 1.0f, 2.5f, 0.9f, 0.95f);
    R3Object &ship = *this;

    RS_init();
    RS_setUpPlayer(index);
    ship.tree_item = RS_collideAddObject(&ship);
    RS_objectFindRooms(&ship);

    laser = new WPNPlayerLaser(ship, -1, -1, 0);
    RS_ownerSetWeaponSlot(this, 0, laser, 0);
    RS_playerLaserSetLevelSettings(laser, 0, slave1_player_laser_levels);
    RS_playerLaserSetTargetTypes(laser, &slave1_player_target_types);

    rocket = new WPNplayerRocket(ship, &slave1_player_rocket_params);
    RS_ownerSetWeaponSlot(this, 1, rocket, 1);

    RS_aimingStart(*this, TARGET_COMPUTER_CRAFT);
    return 1;
}

// Keeps a number between 0 and 1.
inline void RS_clampFraction(float &value) { value = RS_clamp(value, 0.0f, 1.0f); }

inline int RS_areOpen(WINGbase &wings) { return wings.RS_areWingsOpen(); }

// Moves the flaps of the player's Slave I as he steers. While the wings open or close, the third flap goes with them. When they are open, one of the
// two others goes out in a turn, both when he brakes, and nearly all the way in a tight turn.
void OBJslavePlayer::RS_moveFlaps()
{
    WINGbase &wings = *this;

    if (!wings.RS_areWingsOpen() && !wings.RS_areWingsClosed()) {
        flap_3.FLAPsimple::RS_moveToFraction(wings.RS_getWingPosition());
    } else if (RS_areOpen(*this)) {
        // How far out the first two are, below 0; and without the stick.
        float first, second, rest;

        second = first = rest = 0.0f;

        if (RS_isSwitchingCraft() || RS_playerStateGet(&player_state) == PLAYER_TURNS_BACK
            || (RS_getInput()->RS_getButton(BUTTON_SPIN) != 0.0f && RS_getPlayTime() > 2.0f)) {
            first = 0.0f;
            second = 0.0f;
        } else {
            float stick = RS_clamp(RS_getStickX(), -1.0f, 1.0f);

            if (stick < 0.0f)
                first = rest - RS_responseCurve(1, RS_abs(stick), 0.0f, 1.0f, 1);
            else
                second = rest - RS_responseCurve(1, RS_abs(stick), 0.0f, 1.0f, 1);

            if (RS_getInput()->RS_getButtonAndAxis(BUTTON_SLOWER, AXIS_SLOWER) > 0.0f) {
                first -= RS_responseCurve(1, RS_getInput()->RS_getButtonAndAxis(BUTTON_SLOWER, AXIS_SLOWER), 0.0f, 1.0f, 1) * 0.2;
                second -= RS_responseCurve(1, RS_getInput()->RS_getButtonAndAxis(BUTTON_SLOWER, AXIS_SLOWER), 0.0f, 1.0f, 1) * 0.2f;
            }

            if (RS_getInput()->RS_getButton(BUTTON_L) != 0.0f) {
                float stick = RS_clamp(RS_getStickX(), -1.0f, 1.0f);

                if (stick < 0.0f) {
                    first = -1.0f;
                    second = RS_lerp(-1.0f, -0.6f, RS_responseCurve(1, RS_abs(stick), 0.0f, 1.0f, 1));
                } else {
                    first = RS_lerp(-1.0f, -0.6f, RS_responseCurve(1, RS_abs(stick), 0.0f, 1.0f, 1));
                    second = -1.0f;
                }
            }
        }

        first = -first;
        second = -second;
        RS_clampFraction(first);
        RS_clampFraction(second);
        flap_1.FLAPsimple::RS_moveToFraction(first);
        flap_2.FLAPsimple::RS_moveToFraction(second);

        const Vec3 &up = RS_getCurrentUpTransform()->rotation[1];
        Vec3 flat;

        // BUG: this only makes it shorter; it does not take its part along up away
        flat.RS_setBehind(transform.rotation[2], transform.rotation[2], up.RS_dot(transform.rotation[2]));
        flap_3.FLAPsimple::RS_moveToFraction(RS_abs(flat.RS_dot(transform.rotation[2])));
    } else {
        flap_3.FLAPsimple::RS_moveToFraction(0.0f);
    }
}

OBJslaveEp2Player::OBJslaveEp2Player(int object_type) : OBJslavePlayer(object_type)
{
    type = PLAYER_TYPE_SLAVE_EP2;
}

PLAYERcraft *PLAYERcockpitSlave::RS_getCraftConst()
{
    return craft;
}

PLAYERcraft *PLAYERcockpitSlave::RS_getCraft()
{
    return craft;
}

PLAYER *PLAYERcamManSlave::RS_getPlayerConst()
{
    return craft;
}

PLAYER *PLAYERcamManSlave::RS_getPlayer()
{
    return craft;
}

void PLAYERcamManSlave::RS_setPlayer(PLAYER *player)
{
    craft = dynamic_cast<PLAYERcraftSlave *>(player);
}

PLAYERconfigEntrySlave::PLAYERconfigEntrySlave()
{
    RS_setDefaults();
}

PLAYERconfigEntrySlave::~PLAYERconfigEntrySlave()
{
}

void PLAYERcockpitSlave::RS_delete()
{
    RS_free();
    delete this;
}

// Sets up the cockpit of Slave I for its player: names the parts of its model, runs the shared version, says on which of
// its displays each panel of the HUD is, and sets its moving parts
// back. Always returns 1.
int PLAYERcockpitSlave::RS_init(PLAYERcraft *player)
{
    node_names = &slave1_cockpit_parts;
    PLAYERcockpit::RS_init(player);
    panel_displays[3] = 2;
    panel_displays[2] = 3;
    panel_displays[0] = 0;
    panel_displays[1] = 1;
    is_changed = 1;
    wing_position = 0.0f;
    flap_1_angle = 0.0f;
    flap_2_angle = 0.0f;
    flap_3_angle = 0.0f;
    return 1;
}

void PLAYERcockpitSlave::RS_setCraft(PLAYERcraft *player)
{
    craft = dynamic_cast<PLAYERcraftSlave *>(player);
}

// Resets the cockpit of Slave I: the shared version, then it sets all its moving parts again.
void PLAYERcockpitSlave::RS_reset()
{
    PLAYERcockpit::RS_reset();
    is_changed = 1;
    RS_showShipParts();
}

// Moves the parts of the cockpit of Slave I for one frame, but only while the player sees it.
void PLAYERcockpitSlave::RS_updateParts()
{
    if (RS_getCraft()->RS_getCameraManager()->RS_isInCockpitView())
        RS_showShipParts();
}

void PLAYERcraftSlave::RS_createCockpit()
{
    PLAYERcockpitSlave *cockpit = new PLAYERcockpitSlave;

    cockpit->RS_init(this);
    this->cockpit = cockpit;
}

void PLAYERcraftSlave::RS_createCameraManager()
{
    camera_manager = new PLAYERcamManSlave;
    RS_getCameraManager()->RS_init(this);
}

void PLAYERcraftSlave::RS_resetValues(int flags, int mode)
{
    PLAYERcraft::RS_resetValues(flags, mode);
}

// As long as the wings are not open, the ship keeps a fixed speed that its settings give; else PLAYERcraft's own version runs.
void PLAYERcraftSlave::RS_updateWantedSpeed(float frame_time)
{
    if (!wings || wings->RS_areWingsOpen())
        PLAYERcraft::RS_updateWantedSpeed(frame_time);
    else
        RS_setWantedSpeed(RS_getConfigMaxSpeed() * (RS_getBoostSpeedScale() + 1.0f));
}

void PLAYERcraftSlave::RS_updateSpecialControls(float)
{
    if (RS_getSpeedupTime() >= RS_getSpeedupWait() && RS_isSpecialButtonPressed())
        RS_startSpeedup();
}

PLAYERcamManSlave::PLAYERcamManSlave()
{
}

PLAYERcamManSlave::~PLAYERcamManSlave()
{
}

float PLAYERcamManSlave::RS_getSpeedFactor()
{
    RS_getPlayer()->RS_getSpeedFactor();
}

float PLAYERcamManSlave::RS_playerGetDistance()
{
    return distance;
}

void PLAYERcamManSlave::RS_initCockpitCamera(CAMERAfollow *camera)
{
    TAGpoint controller;

    controller.RS_setTarget(cockpit->handle, 13, zero_vector);
    camera->RS_setController(controller);
    camera->follow_distance = 0.0f;

    controller.RS_setTarget(cockpit->handle, -1, zero_vector);
    camera->RS_setTarget(controller);
}

OBJslavePlayer *OBJslavePlayer::RS_create(int type)
{
    return new OBJslavePlayer(type);
}

// Removes a player's Slave I: the player's things, the ship's things, then the weapons and the player himself.
void OBJslavePlayer::RS_delete()
{
    PLAYERcraft *craft = this;

    craft->RS_free();
    static_cast<OBJcraft *>(this)->RS_free();
    craft->RS_freeModel();
    if (laser) {
        delete laser;
        laser = 0;
    }
    if (rocket) {
        delete rocket;
        rocket = 0;
    }
    delete this;
}

void OBJslavePlayer::RS_resetValues(int flags, int mode)
{
    PLAYERcraft::RS_resetValues(flags, mode);
    if (flags & 2)
        RS_resetFlaps();
}

// Aiming, the ship itself, the player, then the flaps.
void OBJslavePlayer::RS_update()
{
    RS_aimingUpdate(*this);
    OBJslave::RS_update();
    RS_updatePlayer(frame_seconds);
    RS_moveFlaps();
}

void OBJslavePlayer::RS_applyVelocity()
{
    RS_moveByVelocity(1, frame_seconds);
}

int OBJslavePlayer::RS_handleMessage(Message *message)
{
    RS_playerHandleMessage(message, 0, 0);
}

void OBJslavePlayer::RS_draw(int unk_arg)
{
    if (RS_isVisible()) {
        R3Object &actor = *this;

        RS_objectDrawModel(actor, unk_arg, actor.model_handle);
    }
}

void OBJslavePlayer::RS_startSpeedup()
{
    return RS_playSpeedupEffect();
}

// Plays the sound of the player's Slave I firing: its lasers (weapon 0) or its proton torpedoes (any other weapon), in the version for inside ("int")
// or outside ("ext") the cockpit.
void OBJslavePlayer::RS_playWeaponSound(int weapon, void *sound_object, int)
{
    if (RS_isInCockpitView()) {
        if (weapon == 0)
            RS_eventPlayAtPlace(sound_object, "player_slave1_laser_int");
        else
            RS_eventPlayAtPlace(sound_object, "player_slave1_sonic_mine_release_int");
    } else {
        if (weapon == 0)
            RS_eventPlayAtPlace(sound_object, "player_slave1_laser_ext");
        else
            RS_eventPlayAtPlace(sound_object, "player_slave1_sonic_mine_release_ext");
    }
}

extern "C" {

// Starts or stops Slave I's engine effect. It always starts as the outside one ("ext"); stopping it stops the inside one ("int") if the view is
// inside the cockpit.
void RS_slave1SetPlayerEngineEffect(OBJslavePlayer *player, int is_on)
{
    if (is_on) {
        player->is_inside = 0;
        RS_eventTurnOnAtObject(*player, "player_slave1_engine_ext");
    } else if (player->is_inside) {
        RS_eventTurnOffAtObject(*player, "player_slave1_engine_int");
    } else {
        RS_eventTurnOffAtObject(*player, "player_slave1_engine_ext");
    }
}

// Swaps Slave I's outside engine effect ("ext") for its inside one ("int"), or back.
void RS_slave1SetInsideView(OBJslavePlayer *player, int is_inside)
{
    player->PLAYER::RS_setInsideView(is_inside);
    player->is_inside = is_inside;
    if (is_inside) {
        RS_eventTurnOnAtObject(*player, "player_slave1_engine_int");
        RS_eventTurnOffAtObject(*player, "player_slave1_engine_ext");
    } else {
        RS_eventTurnOnAtObject(*player, "player_slave1_engine_ext");
        RS_eventTurnOffAtObject(*player, "player_slave1_engine_int");
    }
}

void RS_slave1PlaySpeedupEffect(OBJslavePlayer *player)
{
    if (player->RS_isInCockpitView())
        RS_eventPlayAtObject(*player, "player_slave1_speedup_int");
    else
        RS_eventPlayAtObject(*player, "player_slave1_speedup_ext");
}

void RS_slave1PlayFlybySound(void)
{
    RS_eventPlay("player_slave1_flyby");
}

void fn_7F464D8C(OBJslavePlayer *player, float *value_a, float *value_b)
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

OBJslaveEp2Player *OBJslaveEp2Player::RS_create(int type)
{
    return new OBJslaveEp2Player(type);
}
