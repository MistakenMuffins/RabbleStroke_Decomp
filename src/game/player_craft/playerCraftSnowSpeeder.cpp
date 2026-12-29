// The classes OBJsnowSpeederPlayer, PLAYERconfigEntrySnowSpeeder, PLAYERcockpitSnowSpeeder, PLAYERcraftSnowSpeeder and PLAYERcamManSnowSpeeder.

class type_info;
#pragma implementation "OBJsnowSpeederPlayer"
#pragma implementation "PLAYERconfigEntrySnowSpeeder"
#pragma implementation "PLAYERcockpitSnowSpeeder"
#pragma implementation "PLAYERcraftSnowSpeeder"
#pragma implementation "PLAYERcamManSnowSpeeder"

#include "animation/curve.h"
#include "audio/events.h"
#include "camera/camera.h"
#include "camera/player_camera.h"
#include "collision/clsn.h"
#include "globals.h"
#include "hud/target_computer.h"
#include "level_data/object_create.h"
#include "math_asm.h"
#include "objects/cable.h"
#include "objects/object.h"
#include "objects/object_table.h"
#include "objects/placed_bombs.h"
#include "physics/physics.h"
#include "player/input.h"
#include "player/player.h"
#include "player/player_config.h"
#include "player/player_force.h"
#include "player/stats.h"
#include "player_craft/cockpit.h"
#include "player_craft/craft_config.h"
#include "player_craft/player_gun.h"
#include "player_craft/snow_speeder.h"

extern const WPNPlayerLaser::LevelDamages snowspeeder_player_laser_damages; // the same for every craft
extern const WPNPlayerLaser::PARABase *const snowspeeder_player_laser_levels[4]; // all four are the settings below
extern const int snowspeeder_player_target_types;
extern const NodeNames snowspeeder_cockpit_parts;

// Sets every value of the settings of the snow speeder: first the general defaults of all craft, then its name and its own numbers. At the end it reads
// what the registry has for it.
void PLAYERconfigEntrySnowSpeeder::RS_setDefaults()
{
    PLAYERconfigEntryCraft::RS_setDefaults();

    RS_setConfigName(this, "snowspeeder");

    float lowest_speed = RS_units(10.0f) * 0.8f;
    float unk_14 = RS_units(14.0f) * 1.4f;
    float highest_speed = RS_units(19.0f) * 1.4f;
    min_speed = speed_scale * lowest_speed;
    idle_speed = speed_scale * unk_14;
    max_speed = speed_scale * highest_speed;
    accel = max_speed / 10.0f;
    max_accel = accel / 3.0f;
    brake_rate = -max_speed / 10.0f;
    max_brake_rate = brake_rate / 3.0f;
    idle_accel = -brake_rate;
    yaw_speed = 35.0f;
    pitch_speed = 40.0f;
    min_pitch = -35.0f;
    max_pitch = 35.0f;
    roll_speed = 40.0f;
    min_roll = -35.0f;
    max_roll = 35.0f;
    agility = 1.4f;
    roll_agility = 1.8f;
    has_droid = 0;
    heal_time = 100.0f;
    track_count = 1;
    health = RS_craftHealth(150.0f);
    auto_roll_speed = 3.0f;
    cam_dist = 50.0f;
    look_around_pitch_min = -40.0f;
    look_around_pitch_max = 15.0f;
    look_around_turn_min = -90.0f;
    look_around_turn_max = 90.0f;
    unk_a4 = unk_a0 = 100.0f;
    ground_range_part = 0.001f;
    tight_turn_yaw_scale = tight_turn_roll_scale = 2.2f;
    hovers = 1;
    boost_time = 3.0f;
    boost_recharge_time = 15.0f;
    boost_speed_scale = 0.5f;
    boost_agility_scale = 0.8f;
    has_boost = 1;
    shows_start = 1;

    RS_loadSettings();
}

// The height of the ceiling for a player's snow speeder: so far above the ground, or above itself where there is none.
float PLAYERcraftSnowSpeeder::RS_getCeilingHeight()
{
    if (!RS_getGroundConst()->is_found)
        return RS_getTransform()->position.u.values[1] + RS_getMaxHoverHeight() + RS_getCraftConfigConst()->hover_ceiling_extra * hover_extra_part;

    float ceiling = RS_getMaxHoverHeight();

    return RS_getGroundConst()->smooth_height + ceiling + RS_getCraftConfigConst()->hover_ceiling_extra * hover_extra_part;
}

// How much room a player's snow speeder has left below the greatest height that it can hover at: 1 enough, 0 none. Without ground 0.
float PLAYERcraftSnowSpeeder::RS_getHoverRoom()
{
    if (!RS_getGroundConst()->is_found)
        return 0.0f;
    return RS_clamp((RS_getMaxHoverHeight() + RS_getHoverCeilingExtra() * hover_extra_part
                     - RS_getGroundConst()->smooth_distance) / RS_getCraftConfigConst()->hover_ceiling_soft, 0.0f, 1.0f);
}

// How fast the stick turns the snow speeder to the side: with other scales from the cockpit, with PLAYERS_ONE_START_SHOT and with its tow cable out.
float PLAYERcraftSnowSpeeder::RS_getYawScale()
{
    float scale = 1.0f;

    if (RS_getCameraManagerConst()->RS_isInCockpitView())
        scale = RS_getCraftConfigConst()->cockpit_turn_scale;
    scale *= unk_930() ? RS_getCraftConfigConst()->yaw_scale_special : RS_isTowCableOut() ? RS_getCraftConfigConst()->yaw_scale_with_cable : RS_getCraftConfigConst()->yaw_scale;
    return scale;
}

// How fast the stick moves the snow speeder's nose up and down: with other scales from the cockpit, with PLAYERS_ONE_START_SHOT and with its tow cable out.
float PLAYERcraftSnowSpeeder::RS_getPitchScale()
{
    float scale = 1.0f;

    if (RS_getCameraManagerConst()->RS_isInCockpitView())
        scale = RS_getCraftConfigConst()->cockpit_pitch_scale;
    scale *= unk_930() ? RS_getCraftConfigConst()->pitch_scale_special : RS_isTowCableOut() ? RS_getCraftConfigConst()->pitch_scale_with_cable : RS_getCraftConfigConst()->pitch_scale;
    return scale;
}

// The lowest speed of a player's snow speeder: with its tow cable out it is nearer to the usual one.
float PLAYERcraftSnowSpeeder::RS_getMinSpeed()
{
    if (RS_isTowCableOut()) {
        float lowest = RS_getConfigConst()->min_speed;

        lowest *= RS_getSpeedFactor();

        float usual = RS_getConfigConst()->idle_speed;

        usual *= RS_getSpeedFactor();
        return RS_lerp(lowest, usual, 0.75f);
    }

    float lowest = RS_getConfigConst()->min_speed;

    return lowest * RS_getSpeedFactor();
}

// The highest speed of a player's snow speeder: with its tow cable out it is nearer to the usual one.
float PLAYERcraftSnowSpeeder::RS_getMaxSpeed()
{
    if (RS_isTowCableOut()) {
        float usual = RS_getConfigConst()->idle_speed;

        usual *= RS_getSpeedFactor();

        float highest = RS_getConfigConst()->max_speed;

        highest *= RS_getSpeedFactor();
        return RS_lerp(usual, highest, 0.75f);
    }

    float highest = RS_getConfigConst()->max_speed;

    return highest * RS_getSpeedFactor();
}

// How fast a player's snow speeder can go and turn, for one frame: slowly while its tow cable is out. While it speeds up, 0 to 0.5 of the time it gets
// faster, 1 to 1.5 slower again.
void PLAYERcraftSnowSpeeder::RS_updateSpeedFactors(float seconds)
{
    if (RS_isTowCableOut()) {
        RS_setSpeedFactor(0.25f);
        are_wings_open = 0;
        RS_setAgility(RS_getConfigAgility());
    } else {
        RS_setSpeedFactor(1.0f);
        are_wings_open = 1;
        RS_setSpeedupProgress(RS_getSpeedupTime() / RS_getCraftConfig()->boost_time);
        if (RS_getSpeedupProgress() > 1.0f) {
            if (RS_getSpeedupProgress() < 1.5f)
                RS_setSpeedFactor(RS_getBoostSpeedScale() * (1.0f - (RS_getSpeedupProgress() - 1.0f) * 2.0f) + 1.0f);
            else
                RS_setSpeedFactor(1.0f);
            RS_setAgility(RS_getConfigAgility());
        } else {
            float scale;

            if (RS_getSpeedupProgress() < 0.5f) {
                float part = RS_getSpeedupProgress() * 2.0f;

                scale = RS_lerp(0.0f, RS_getBoostSpeedScale(), part) + 1.0f;
            } else {
                scale = RS_getBoostSpeedScale() + 1.0f;
            }
            RS_setSpeedFactor(scale);
            RS_setAgility(RS_getConfigAgility() * RS_getBoostAgilityScale());
        }
    }
    RS_setSpeedupTime(RS_getSpeedupTime() + seconds);
    RS_updateBombCable(seconds);
}

// Hangs the bomb of Ralltiir on a player's snow speeder: on a cable of 6 parts, and he starts to aim. The handle is that of the bomb that he
// picks up, or -1 for a new one.
void PLAYERcraftSnowSpeeder::RS_takeBomb(int handle)
{
    if (game_settings[0] & 1 && RS_isInCockpitView())
        RS_getCameraManager()->RS_toggleCockpit(0);

    bomb_cable = OBJbasicCable::RS_create(14, 6, 10.0f);

    TAGpoint start;
    TAGpoint end;

    start.RS_setTarget(RS_getObject()->handle, 0, zero_vector);

    Transform place = *RS_getTransform();

    if (handle == -1) {
        place.position.RS_setAlong(place.position, place.rotation[1], -10.0f);
        bomb_handle = RS_ralltiirBombCreate(&place);
    } else {
        bomb_handle = handle;
        place = RS_handleToObject(handle)->transform;
    }
    end.RS_setTarget(bomb_handle, -1, zero_vector);

    bomb_cable->cloth->system.RS_setParticleMass(0, 500.0f);
    bomb_cable->cloth->RS_setDrag(3.0f);
    RS_cableSetGravity(bomb_cable, -200.0f);
    bomb_cable->RS_pullOut(start, end);
    RS_cableLetGoEnd(bomb_cable);
    bomb_cable->carries_object = 1;
    bomb_cable->RS_changeTransform() = *RS_getTransform();
    bomb_cable->RS_applyTransform();
    RS_startBombView();
}

// Whether the cable is stretched too much.
inline int PLAYERcraftSnowSpeeder::RS_isBombTooFar()
{
    if (!bomb_cable)
        return 0;
    return RS_cableGetEndStretch(bomb_cable) > 2.0f;
}

// The bomb on the cable of a player's snow speeder pulls at it, for one frame. When the cable is stretched to more than twice its length, he
// loses the bomb.
void PLAYERcraftSnowSpeeder::RS_updateBombCable(float seconds)
{
    if (bomb_cable && bomb_handle != -1) {
        OBJralltiirBombAI *bomb = dynamic_cast<OBJralltiirBombAI *>(RS_handleToObject(bomb_handle));

        if (bomb) {
            Vec3 way;

            way.RS_setDifference(bomb->transform.position, RS_getTransform()->position);
            if (!RS_isNear(way, zero_vector)) {
                float length = RS_vec3Normalize(&way);
                PLAYERforce force;

                force.RS_reset();
                way.u.values[1] *= 5.0f;
                force.kind = 3;
                force.RS_setPush(way, length * 12.0f);
                force.RS_setFlags(FORCE_ONCE);
                RS_addForce(&force);
            }
            if (RS_isBombTooFar()) {
                bomb->RS_explode(-1);
                RS_dropBomb();
            }
        } else {
            bomb_handle = -1;
        }
    }
}

// How much farther away the camera is: 1 at his lowest speed to 1.8 at his highest one, and more than that while he speeds up.
float PLAYERcamManSnowSpeeder::RS_getSpeedFactor()
{
    if (RS_getPlayer()->RS_getSpeedFactor() > 1.0f)
        return RS_getPlayer()->RS_getSpeedFactor() * 1.1f + 1.0f;

    Transform *transform = RS_getPlayer()->RS_getTransform();
    float lowest = RS_getPlayer()->RS_getConfigMinSpeed();
    float highest = RS_getPlayer()->RS_getConfigMaxSpeed();
    float part = (transform->speed - lowest) / (highest - RS_getPlayer()->RS_getConfigMinSpeed());
    return part * part * 0.8f + 1.0f;
}

void PLAYERcamManSnowSpeeder::RS_initFollowCamera(CAMERAfollow *camera_base)
{
    PLAYERcamera *camera = static_cast<PLAYERcamera *>(camera_base);
    Vec3 camera_offset;
    static Vec3 target_offset = VEC3(0.0f, 1.0f, 10.0f);
    camera_offset.RS_set(0.0f, RS_quarterUnits(2.25f), -5.5f);
    TAGpoint part;

    part.RS_setTarget(object_handle, -1, camera_offset);
    camera->RS_setController(part);
    camera->follow_distance = RS_playerGetDistance();

    part.RS_setTarget(object_handle, -1, target_offset);
    camera->RS_setTarget(part);
    camera->turn_part = 0.065f;
    camera->follow_distance = RS_playerGetDistance();
    camera->follow_speed = camera->full_follow_speed = 180.0f;
}

void PLAYERcamManSnowSpeeder::RS_initFollowCloseCamera(CAMERAfollow *camera_base)
{
    PLAYERcamera *camera = static_cast<PLAYERcamera *>(camera_base);
    Vec3 offset;
    offset.RS_set(0.0f, 1.5f, RS_quarterUnits(-1.5f));
    TAGpoint part;

    part.RS_setTarget(object_handle, -1, offset);
    camera->RS_setController(part);
    camera->follow_distance = RS_playerGetDistance();
    camera->follow_speed = camera->full_follow_speed = 273.0f;
    part.RS_setTarget(object_handle, -1, zero_vector);
    camera->RS_setTarget(part);
    camera->turn_part = 0.065f;
}

void PLAYERcamManSnowSpeeder::RS_initFollowFarCamera(CAMERAfollow *camera)
{
    Vec3 first;
    first.RS_set(0.0f, RS_quarterUnits(2.25f), -25.0f);
    Vec3 second;
    second.RS_set(0.0f, RS_quarterUnits(0.75f), RS_quarterUnits(0.15f));
    TAGpoint part;

    part.RS_setTarget(object_handle, -1, first);
    camera->RS_setController(part);
    camera->follow_distance = RS_playerGetDistance();
    camera->follow_speed = camera->full_follow_speed = 117.0f;
    part.RS_setTarget(object_handle, -1, second);
    camera->RS_setTarget(part);
}

void PLAYERcamManSnowSpeeder::RS_initBombCamera(CAMERAfollow *camera)
{
    Vec3 first;
    first.RS_set(0.0f, RS_quarterUnits(2.25f), -25.0f);
    Vec3 second;
    second.RS_set(0.0f, RS_quarterUnits(0.75f), RS_quarterUnits(0.15f));
    TAGpoint part;

    part.RS_setTarget(object_handle, -1, first);
    camera->RS_setController(part);
    camera->follow_distance = RS_playerGetDistance();
    camera->follow_speed = camera->full_follow_speed = 117.0f;
    part.RS_setTarget(object_handle, -1, second);
    camera->RS_setTarget(part);
}

int OBJsnowSpeederPlayer::RS_initCraft(int index)
{
    static const WPNPlayerLaser::PARABase laser_settings(&snowspeeder_player_laser_damages, 600.0f, 6000.0f, 50.0f, 1.0f, 2000.0f, 3.62f,
                                                         0.03f, 0.06f, 1.0f, 2.5f, 0.9f, 0.95f);
    R3Object &ship = *this;

    RS_init();
    RS_setUpPlayer(index);
    ship.tree_item = RS_collideAddObject(&ship);
    RS_objectFindRooms(&ship);

    laser = new WPNPlayerLaser(ship, -1, -1, 0);
    RS_ownerSetWeaponSlot(this, 0, laser, 0);
    RS_playerLaserSetLevelSettings(laser, 0, snowspeeder_player_laser_levels);
    RS_playerLaserSetTargetTypes(laser, &snowspeeder_player_target_types);

    RS_aimingStart(*this, TARGET_COMPUTER_CRAFT);
    return 1;
}

void OBJsnowSpeederPlayer::RS_resetValues(int flags, int reason)
{
    PLAYERcraft::RS_resetValues(flags, reason);
    RS_resetCables(flags);
    if (flags & PLAYER_RESET_STATE)
        RS_resetFlaps();
}

// Turns the flaps of a player's snow speeder, for one frame: those at one side in a turn, all of them while he brakes, and further with the left
// trigger pressed to its end. Seen from its cockpit, or while the game flies it, they stay closed.
void OBJsnowSpeederPlayer::RS_updateSpeedFactors(float seconds)
{
    PLAYERcraftSnowSpeeder::RS_updateSpeedFactors(seconds);

    // How far each one is open: 0: closed, -1: as far as it can be.
    float rest = 0.0f;
    float open_3 = 0.0f;
    float open_4 = 0.0f;
    float open_1 = 0.0f;
    float open_2 = 0.0f;

    if (RS_isInCockpitView() || RS_playerStateGet(&player_state) == PLAYER_TURNS_BACK || RS_isSwitchingCraft()) {
        rest = 0.0f;
        open_3 = rest;
        open_4 = rest;
        open_1 = rest;
        open_2 = rest;
    } else {
        float side = RS_clamp(RS_getInput()->RS_getAxisValue(AXIS_STICK_X), -1.0f, 1.0f);

        if (side < 0.0f)
            open_3 = rest - RS_responseCurve(1, RS_abs(side), 0.0f, 1.0f, 1);
        else
            open_4 = rest - RS_responseCurve(1, RS_abs(side), 0.0f, 1.0f, 1);
        if (RS_getInput()->RS_getButtonAndAxis(BUTTON_SLOWER, AXIS_SLOWER) > 0.0f) {
            open_1 = -RS_responseCurve(1, RS_getInput()->RS_getButtonAndAxis(BUTTON_SLOWER, AXIS_SLOWER), 0.0f, 1.0f, 1) * 0.5f;
            open_2 = -RS_responseCurve(1, RS_getInput()->RS_getButtonAndAxis(BUTTON_SLOWER, AXIS_SLOWER), 0.0f, 1.0f, 1) * 0.5f;
            open_3 -= RS_responseCurve(1, RS_getInput()->RS_getButtonAndAxis(BUTTON_SLOWER, AXIS_SLOWER), 0.0f, 1.0f, 1) * 0.2;
            open_4 -= RS_responseCurve(1, RS_getInput()->RS_getButtonAndAxis(BUTTON_SLOWER, AXIS_SLOWER), 0.0f, 1.0f, 1) * 0.2f;
        }
        if (RS_getInput()->RS_getButton(BUTTON_L) != 0.0f) {
            open_1 *= 2.0f;
            open_2 *= 2.0f;
            side = RS_clamp(RS_getInput()->RS_getAxisValue(AXIS_STICK_X), -1.0f, 1.0f);
            if (side < 0.0f) {
                float part = RS_responseCurve(1, RS_abs(side), 0.0f, 1.0f, 1);

                open_3 = -1.0f;
                open_4 = RS_lerp(-1.0f, -0.6f, part);
            } else {
                float part = RS_responseCurve(1, RS_abs(side), 0.0f, 1.0f, 1);

                open_3 = RS_lerp(-1.0f, -0.6f, part);
                open_4 = -1.0f;
            }
        }
    }
    open_3 = RS_clamp(open_3, -1.0f, 0.0f);
    open_4 = RS_clamp(open_4, -1.0f, 0.0f);
    open_1 = RS_clamp(open_1, -1.0f, 0.0f);
    open_2 = RS_clamp(open_2, -1.0f, 0.0f);
    flap_1.RS_moveTo(open_1);
    flap_2.RS_moveTo(open_2);
    flap_3.RS_moveTo(open_3);
    flap_4.RS_moveTo(open_4);
}

// His view changes between inside and outside: the laser of a player's snow speeder fires from the model of the cockpit or from the ship itself.
void OBJsnowSpeederPlayer::RS_setWeaponsInside(int is_inside)
{
    if (is_inside) {
        RS_playerLaserSetSearchMuzzle(laser, 1, cockpit->handle);
        laser->RS_setMuzzleObject(cockpit->handle);
        RS_setWeaponMuzzle(cockpit->handle, 1);
    } else {
        RS_playerLaserSetSearchMuzzle(laser, 1, WObject::handle);
        laser->RS_setMuzzleObject(WObject::handle);
        RS_setWeaponMuzzle(WObject::handle, 1);
    }
}

PLAYERcraft *PLAYERcockpitSnowSpeeder::RS_getCraftConst()
{
    return craft;
}

PLAYERcraft *PLAYERcockpitSnowSpeeder::RS_getCraft()
{
    return craft;
}

// Whether something hangs on the bomb cable of a player's snow speeder.
int PLAYERcraftSnowSpeeder::RS_hasBomb()
{
    return bomb_handle != -1;
}

PLAYER *PLAYERcamManSnowSpeeder::RS_getPlayerConst()
{
    return craft;
}

PLAYER *PLAYERcamManSnowSpeeder::RS_getPlayer()
{
    return craft;
}

void PLAYERcamManSnowSpeeder::RS_setPlayer(PLAYER *player)
{
    craft = dynamic_cast<PLAYERcraftSnowSpeeder *>(player);
}

int OBJsnowSpeederPlayer::RS_canUseCockpit()
{
    return 0;
}

PLAYERconfigEntrySnowSpeeder::PLAYERconfigEntrySnowSpeeder()
{
    RS_setDefaults();
}

PLAYERconfigEntrySnowSpeeder::~PLAYERconfigEntrySnowSpeeder()
{
}

void PLAYERcockpitSnowSpeeder::RS_delete()
{
    RS_free();
    delete this;
}

int PLAYERcockpitSnowSpeeder::RS_init(PLAYERcraft *player)
{
    node_names = &snowspeeder_cockpit_parts;
    PLAYERcockpit::RS_init(player);
    panel_displays[3] = 2;
    panel_displays[2] = 3;
    panel_displays[0] = 0;
    panel_displays[1] = 1;
    return 1;
}

void PLAYERcockpitSnowSpeeder::RS_setCraft(PLAYERcraft *player)
{
    craft = dynamic_cast<PLAYERcraftSnowSpeeder *>(player);
}

void PLAYERcockpitSnowSpeeder::RS_reset()
{
    PLAYERcockpit::RS_reset();
}

void PLAYERcockpitSnowSpeeder::RS_updateParts()
{
}

PLAYERcraftSnowSpeeder::~PLAYERcraftSnowSpeeder()
{
}

// Makes the parts of a player's snow speeder: also its tow cable. Nothing hangs on it yet.
void PLAYERcraftSnowSpeeder::RS_createParts()
{
    PLAYERcraft::RS_createParts();
    tow_cable = OBJtowCable::RS_create(GRP_LASER_OBJECTS);
    tow_cable->RS_init(this);
    bomb_cable = 0;
    bomb_handle = -1;
}

void PLAYERcraftSnowSpeeder::RS_createCockpit()
{
    PLAYERcockpitSnowSpeeder *cockpit = new PLAYERcockpitSnowSpeeder;

    cockpit->RS_init(this);
    this->cockpit = cockpit;
}

void PLAYERcraftSnowSpeeder::RS_createCameraManager()
{
    camera_manager = new PLAYERcamManSnowSpeeder;
    RS_getCameraManager()->RS_init(this);
}

// What hangs on its bomb cable comes along.
void PLAYERcraftSnowSpeeder::RS_resetValues(int flags, int reason)
{
    PLAYERcraft::RS_resetValues(flags, reason);
    RS_resetCables(flags);
}

// Sets up the controls of a player's snow speeder: as for other craft, but it does not lean over.
void PLAYERcraftSnowSpeeder::RS_initControls()
{
    PLAYERcraft::RS_initControls();
    RS_getInput()->button_masks[BUTTON_SPIN] = 0;
}

// Removes the parts of a player's snow speeder: also its cables and the bomb.
void PLAYERcraftSnowSpeeder::RS_freeParts()
{
    PLAYERcraft::RS_freeParts();
    if (tow_cable) {
        RS_objectRemoveByHandle(tow_cable->handle);
        tow_cable = 0;
    }
    RS_dropBomb();
}

int PLAYERcraftSnowSpeeder::RS_isTowCableOut()
{
    if (tow_cable && tow_cable->RS_isAttached())
        return 1;
    return 0;
}

// How high a player's snow speeder can hover, as its settings say.
float PLAYERcraftSnowSpeeder::RS_getMaxHoverHeight()
{
    return RS_getCraftConfigConst()->hover_ceiling;
}

// How much something that a player's snow speeder flies into counts for its damage: as for other craft, but 0.3 for the ground of the landscape.
float PLAYERcraftSnowSpeeder::RS_getCollisionDamageScale(const GroundHit *hit)
{
    float part;

    if (hit->kind != 3)
        part = PLAYERcraft::RS_getCollisionDamageScale(hit);
    else
        part = 0.3f;
    return part;
}

// The controls of a player's snow speeder, for one frame: starts a speed-up when he presses the button for it, the last one is long enough
// ago and the tow cable is not out.
void PLAYERcraftSnowSpeeder::RS_updateSpecialControls(float seconds)
{
    if (RS_getSpeedupTime() >= RS_getCraftConfig()->boost_recharge_time && !RS_isTowCableOut() && RS_isSpecialButtonPressed())
        RS_startSpeedup();
}

// Whether the cable with the bomb of a player's snow speeder is stretched too far: more than twice what it may be.
int RS_snowspeederIsBombTooFar(PLAYERcraftSnowSpeeder *speeder)
{
    if (!speeder->bomb_cable)
        return 0;
    return RS_cableGetEndStretch(speeder->bomb_cable) > 2.0f;
}

// Removes the bomb that hangs on a player's snow speeder, and its cable.
void PLAYERcraftSnowSpeeder::RS_dropBomb()
{
    if (bomb_handle != -1) {
        RS_objectRemoveByHandle(bomb_handle);
        bomb_handle = -1;
    }
    if (bomb_cable) {
        RS_objectRemove(bomb_cable);
        bomb_cable = 0;
    }
    RS_endBombView();
}

// The player starts to aim the bomb that hangs on his snow speeder: with a camera of its own, unless he looks out of the cockpit.
void PLAYERcraftSnowSpeeder::RS_startBombView()
{
    if (!RS_getCameraManager()->RS_isBombActive() && !RS_getCameraManager()->RS_isInCockpitView())
        RS_getCameraManager()->RS_startBombCamera();
}

// The player no longer aims the bomb that hangs on his snow speeder.
void PLAYERcraftSnowSpeeder::RS_endBombView()
{
    if (RS_getCameraManager() && RS_getCameraManager()->RS_isBombActive())
        RS_getCameraManager()->RS_endBombCamera();
}

// A player's snow speeder has no health left: as for other craft, and its bomb goes, too.
void PLAYERcraftSnowSpeeder::RS_die(Message *message, int kind)
{
    PLAYER::RS_die(message, kind);

    OBJralltiirBombAI *bomb = dynamic_cast<OBJralltiirBombAI *>(RS_handleToObject(bomb_handle));

    if (bomb)
        bomb->RS_explode(-1);
    else
        bomb_handle = -1;
    if (bomb_handle != -1) {
        RS_objectRemoveByHandle(bomb_handle);
        bomb_handle = -1;
    }
    if (bomb_cable) {
        RS_objectRemove(bomb_cable);
        bomb_cable = 0;
    }
    RS_endBombView();
}

PLAYERcamManSnowSpeeder::PLAYERcamManSnowSpeeder()
{
}

PLAYERcamManSnowSpeeder::~PLAYERcamManSnowSpeeder()
{
}

float PLAYERcamManSnowSpeeder::RS_playerGetDistance()
{
    return distance;
}

void PLAYERcamManSnowSpeeder::RS_initCockpitCamera(CAMERAfollow *camera)
{
    TAGpoint controller;

    controller.RS_setTarget(cockpit->handle, 3, zero_vector);
    camera->RS_setController(controller);
    camera->follow_distance = 0.0f;

    controller.RS_setTarget(cockpit->handle, -1, zero_vector);
    camera->RS_setTarget(controller);
}

OBJsnowSpeederPlayer *OBJsnowSpeederPlayer::RS_create(int type)
{
    return new OBJsnowSpeederPlayer(type);
}

void OBJsnowSpeederPlayer::RS_delete()
{
    PLAYERcraft *craft = this;

    craft->RS_free();
    static_cast<OBJcraft *>(this)->RS_free();
    craft->RS_freeModel();
    if (laser)
        delete laser;
    delete this;
}

void OBJsnowSpeederPlayer::RS_update()
{
    RS_aimingUpdate(*this);
    OBJsnowSpeeder::RS_update();
    RS_updatePlayer(frame_seconds);
}

void OBJsnowSpeederPlayer::RS_applyVelocity()
{
    RS_moveByVelocity(1, frame_seconds);
}

int OBJsnowSpeederPlayer::RS_handleMessage(Message *message)
{
    RS_playerHandleMessage(message, 0, 0);
}

void OBJsnowSpeederPlayer::RS_draw(int unk_arg)
{
    if (RS_isVisible()) {
        R3Object &actor = *this;

        RS_objectDrawModel(actor, unk_arg, actor.model_handle);
    }
}

void OBJsnowSpeederPlayer::RS_startSpeedup()
{
    RS_playerCraftStartSpeedup(this);
    RS_playSpeedupEffect();
}

void OBJsnowSpeederPlayer::RS_playWeaponSound(int weapon, void *sound_object, int)
{
    if (weapon == 0) {
        if (RS_isInCockpitView())
            RS_eventPlayAtPlace(sound_object, "player_snowspeeder_laser_int");
        else
            RS_eventPlayAtPlace(sound_object, "player_snowspeeder_laser_ext");
    }
}

extern "C" {

void RS_snowspeederSetPlayerEngineEffect(OBJsnowSpeederPlayer *player, int is_on)
{
    if (is_on) {
        player->is_inside = 0;
        RS_eventTurnOnAtObject(*player, "player_snowspeeder_engine_ext");
    } else if (player->is_inside) {
        RS_eventTurnOffAtObject(*player, "player_snowspeeder_engine_int");
    } else {
        RS_eventTurnOffAtObject(*player, "player_snowspeeder_engine_ext");
    }
}

void RS_snowspeederSetInsideView(OBJsnowSpeederPlayer *player, int is_inside)
{
    player->PLAYER::RS_setInsideView(is_inside);
    player->is_inside = is_inside;
    if (is_inside) {
        RS_eventTurnOnAtObject(*player, "player_snowspeeder_engine_int");
        RS_eventTurnOffAtObject(*player, "player_snowspeeder_engine_ext");
    } else {
        RS_eventTurnOnAtObject(*player, "player_snowspeeder_engine_ext");
        RS_eventTurnOffAtObject(*player, "player_snowspeeder_engine_int");
    }
}

void RS_snowspeederPlaySpeedupEffect(OBJsnowSpeederPlayer *player)
{
    if (player->RS_isInCockpitView())
        RS_eventPlayAtObject(*player, "player_snowspeeder_speedup_int");
    else
        RS_eventPlayAtObject(*player, "player_snowspeeder_speedup_ext");
}

void RS_snowspeederPlayFlybySound(void)
{
    RS_eventPlay("player_snowspeeder_flyby");
}

void fn_7F480980(OBJsnowSpeederPlayer *player, float *value_a, float *value_b)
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
