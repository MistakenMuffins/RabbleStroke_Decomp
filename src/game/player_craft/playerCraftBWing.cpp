// The classes OBJbWingPlayer, PLAYERconfigEntryBWing, PLAYERcockpitBWing, PLAYERcraftBWing, PLAYERcameraFollowBWing and more.

class type_info;
#pragma implementation "OBJbWingPlayer"
#pragma implementation "PLAYERconfigEntryBWing"
#pragma implementation "PLAYERcockpitBWing"
#pragma implementation "PLAYERcraftBWing"
#pragma implementation "PLAYERcameraFollowBWing"
#pragma implementation "PLAYERcamManBWing"

#include "audio/events.h"
#include "camera/camera.h"
#include "camera/camera_follow_actor.h"
#include "camera/player_camera.h"
#include "characters/character.h"
#include "globals.h"
#include "math_asm.h"
#include "objects/object.h"
#include "objects/object_table.h"
#include "player/player.h"
#include "player/player_config.h"
#include "player_craft/cockpit.h"
#include "player_craft/craft_config.h"

extern Vec3 bwing_camera_open_offset; // with the wings open
extern Vec3 bwing_camera_closed_offset; // with the wings closed
extern Vec3 bwing_camera_open_target_offset; // with the wings open
extern Vec3 bwing_camera_open_target_offset_split; // the same if two players share the screen
extern Vec3 bwing_camera_closed_target_offset; // with the wings closed
extern const WPNPlayerLaser::LevelDamages bwing_player_laser_damages; // the same for every craft
extern const WPNPlayerLaser::PARABase *const bwing_player_laser_levels[4]; // all four are the settings below
extern const int bwing_player_target_types;
extern const IonParams bwing_player_ion_params;
extern const RocketParams bwing_player_rocket_params;
extern const NodeNames bwing_cockpit_parts;

// Sets every value of the settings of the B-wing: first the general defaults of all craft, then its name and its own
// numbers. At the end it reads what the registry has for it.
void PLAYERconfigEntryBWing::RS_setDefaults()
{
    PLAYERconfigEntryCraft::RS_setDefaults();

    RS_gsysStrncpy(name, "bwing", sizeof(name));
    name[sizeof(name) - 1] = 0;

    min_speed = speed_scale * RS_units(10.0f);
    max_speed = speed_scale * RS_units(18.0f);
    idle_speed = speed_scale * RS_units(12.0f);
    accel = max_speed * 0.5f;
    max_accel = accel * 0.25f;
    brake_rate = -max_speed * 0.5f;
    max_brake_rate = brake_rate * 0.25f;
    idle_accel = -brake_rate * 0.25f;
    yaw_speed = 40.0f;
    pitch_speed = 25.0f;
    min_pitch = -360.0f;
    max_pitch = 360.0f;
    roll_speed = 30.0f;
    min_roll = -40.0f;
    max_roll = 40.0f;
    has_droid = 0;
    health = RS_craftHealth(450.0f) * 1.3f;
    cam_dist = RS_units(2.5f);
    look_around_pitch_min = -40.0f;
    look_around_pitch_max = 15.0f;
    look_around_turn_min = -50.0f;
    look_around_turn_max = 50.0f;
    unk_a4 = unk_a0 = 100.0f;
    boost_speed_scale = 0.5f;
    boost_agility_scale = 0.8f;
    shows_start = 1;

    RS_loadSettings();
}

// Moves parts 8 and 9 of the cockpit when the ship's wings have moved.
void PLAYERcockpitBWing::RS_updateParts()
{
    if (RS_getCraft()->RS_getCameraManager()->RS_isInCockpitView()) {
        SIMAhandler &handler = *this;

        if (RS_getCraft()->wings && RS_getCraft()->wings->RS_getWingPosition() != wing_position) {
            wing_position = RS_getCraft()->wings->RS_getWingPosition();
            RS_simaSetPart(handler, 9, wing_position);
            RS_simaSetPart(handler, 8, wing_position);
        }
        RS_simaUpdateModel(handler);
    }
}

void PLAYERcraftBWing::RS_updateSpecialControls(float)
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
        RS_startSpeedup();
}

// How fast and how agile the ship is, by its wings: faster while they are closed.
void PLAYERcraftBWing::RS_updateSpeedFactors(float)
{
    if (RS_playerStateGet(&player_state) == PLAYER_FALLS || RS_playerStateGet(&player_state) == PLAYER_IS_DESTROYED)
        return;
    if (!wings)
        return;

    if (!wings->RS_areWingsOpen() && !wings->RS_areWingsClosed()) {
        float fraction = RS_clamp(wings->RS_getWingPosition(), 0.0f, 1.0f);
        RS_setSpeedFactor(RS_getBoostSpeedScale() * (1.0f - fraction) + 1.0f);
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

// With its wings closed it always flies at its highest speed and faster (boost_speed_scale). Else as every craft.
void PLAYERcraftBWing::RS_updateWantedSpeed(float frame_time)
{
    if (!wings)
        PLAYERcraft::RS_updateWantedSpeed(frame_time);
    else if (wings->RS_areWingsOpen() || wings->RS_areWingsOpening())
        PLAYERcraft::RS_updateWantedSpeed(frame_time);
    else
        RS_setWantedSpeed(RS_getConfigMaxSpeed() * (RS_getBoostSpeedScale() + 1.0f));
}

CAMERA *PLAYERcameraFollowBWing::RS_clone()
{
    PLAYERcameraFollowBWing *copy = new PLAYERcameraFollowBWing(*this);

    RS_cameraGiveId(copy);
    RS_cameraRegister(copy);
    copy->RS_onCloned();
    return copy;
}

// Both set their place and give it.
static inline const Vec3 &RS_getOpenOffset()
{
    bwing_camera_open_offset.RS_set(0.0f, RS_units(2.25f) * 0.375f * 2.0f, RS_units(-5.2f) * 0.75f);
    return bwing_camera_open_offset;
}

static inline const Vec3 &RS_getClosedOffset()
{
    bwing_camera_closed_offset.RS_set(0.0f, RS_units(2.25f) * 0.625f, RS_units(-5.2f) * 0.375f);
    return bwing_camera_closed_offset;
}

// Where the camera behind the player's B-Wing is, seen from the ship: higher and further back with the wings open than with them closed,
// and in between while they move.
void PLAYERcameraFollowBWing::RS_setControllerOffset(const Vec3 *)
{
    PLAYERcraftBWing *craft = dynamic_cast<PLAYERcraftBWing *>(RS_handleResolve(player_handle));

    if (!craft)
        return;

    Vec3 offset;

    if (craft->wings->RS_areWingsOpen()) {
        offset = RS_getOpenOffset();
    } else if (craft->wings->RS_areWingsClosed()) {
        offset = RS_getClosedOffset();
    } else {
        offset.RS_setDifference(RS_getOpenOffset(), RS_getClosedOffset());
        offset.RS_setAlong(RS_getClosedOffset(), offset, craft->wings->RS_getWingPosition());
    }

    if (RS_getController()) {
        RS_getController()->RS_setOffset(offset);
        RS_getController()->usual_offset.position = offset;
    }
}

// What the camera behind the player's B-Wing looks at, seen from the ship. It depends on how far its wings are open, and on whether two
// players share the screen.
void PLAYERcameraFollowBWing::RS_setTargetOffset(const Vec3 *)
{
    PLAYERcraftBWing *craft = dynamic_cast<PLAYERcraftBWing *>(RS_handleResolve(player_handle));

    if (!craft)
        return;

    Vec3 offset;
    Vec3 open;

    if (current_camera_manager->viewports.RS_getCount() > 1) {
        bwing_camera_open_target_offset_split.RS_setZFirst(0.0f, 0.0f, RS_units(10.25f) * 0.875f);
        open = bwing_camera_open_target_offset_split;
    } else {
        bwing_camera_open_target_offset.RS_setZFirst(0.0f, -8.0f, RS_units(10.25f) * 0.875f);
        open = bwing_camera_open_target_offset;
    }
    if (craft->wings->RS_areWingsOpen()) {
        offset = open;
    } else if (craft->wings->RS_areWingsClosed()) {
        bwing_camera_closed_target_offset.RS_setZFirst(0.0f, 10.0f, RS_units(10.25f) * 0.375f);
        offset = bwing_camera_closed_target_offset;
    } else {
        bwing_camera_closed_target_offset.RS_setZFirst(0.0f, 10.0f, RS_units(10.25f) * 0.375f);
        offset.RS_setDifference(open, bwing_camera_closed_target_offset);
        offset.RS_setAlong(bwing_camera_closed_target_offset, offset, craft->wings->RS_getWingPosition());
    }
    if (RS_getTarget()) {
        RS_getTarget()->RS_setOffset(offset);
        RS_getTarget()->usual_offset.position = offset;
    }
}

// How far behind the player's B-Wing its camera is. It moves away while the ship speeds up (RS_getSpeedFactor). While he brakes with the left trigger
// the camera comes closer instead, the slower the ship flies.
float PLAYERcamManBWing::RS_playerGetDistance()
{
    if (RS_getPlayer()->RS_getInput()->RS_getButton(BUTTON_L) == 0.0f) {
        float distance = RS_getPlayer()->RS_getConfig()->cam_dist;

        if (RS_getPlayer()->RS_getSpeedFactor() > 1.0f)
            return distance * (RS_getPlayer()->RS_getSpeedFactor() * 2.0f);
        return distance * RS_getPlayer()->RS_getSpeedFactor();
    } else {
        const Transform *transform = RS_getPlayer()->RS_getTransform();
        float lowest = RS_getPlayer()->RS_getConfigMinSpeed();
        float share = (transform->speed - lowest) / (RS_getPlayer()->RS_getConfigIdleSpeed() - RS_getPlayer()->RS_getConfigMinSpeed());

        return this->distance * RS_clamp(share, 0.3f, 1.0f);
    }
}

// PLAYERcamManBWing: sets up another camera that follows the ship. Where it is and what it looks at are given from the ship.
void PLAYERcamManBWing::RS_initFollowCamera(CAMERAfollow *camera)
{
    Vec3 camera_offset;
    Vec3 target_offset;

    camera_offset.RS_set(0.0f, RS_quarterUnits(8.4375f), RS_units(-5.2f) * 0.75f);
    target_offset.RS_set(0.0f, -2.0f, RS_units(10.25f) * 0.375f);

    TAGpoint part;

    part.RS_setTarget(object_handle, -1, camera_offset);
    camera->RS_setController(part);
    camera->follow_distance = RS_playerGetDistance();
    part.RS_setTarget(object_handle, -1, target_offset);
    camera->RS_setTarget(part);
    camera->follow_distance = RS_playerGetDistance();
    camera->follow_speed = camera->full_follow_speed = 182.0f;
    camera->shortens_controller_offset = 1;
}

// PLAYERcamManBWing: gives a camera its settings from the ship that it follows: it is at a fixed offset from the ship and looks at its middle.
void PLAYERcamManBWing::RS_initFollowCloseCamera(CAMERAfollow *camera)
{
    Vec3 offset;

    offset.RS_set(0.0f, RS_quarterUnits(1.95f) * 2.0f, RS_quarterUnits(-3.5f) * 2.0f);

    TAGpoint part;

    part.RS_setTarget(object_handle, -1, offset);
    camera->RS_setController(part);
    camera->follow_distance = RS_playerGetDistance();
    camera->follow_speed = camera->full_follow_speed = 208.0f;
    part.RS_setTarget(object_handle, -1, zero_vector);
    camera->RS_setTarget(part);
}

// PLAYERcamManBWing: gives a camera its settings from the ship that it follows: where it is and what it looks at, at fixed offsets from the ship.
void PLAYERcamManBWing::RS_initFollowFarCamera(CAMERAfollow *camera)
{
    Vec3 camera_offset;
    Vec3 target_offset;

    camera_offset.RS_set(0.0f, RS_quarterUnits(3.5f) * 2.0f, RS_units(-15.0f) * 0.75f);
    target_offset.RS_set(0.0f, RS_quarterUnits(0.75f) * 2.0f, RS_units(5.0f) * 2.0f);

    TAGpoint part;

    part.RS_setTarget(object_handle, -1, camera_offset);
    camera->RS_setController(part);
    camera->follow_distance = RS_playerGetDistance();
    camera->follow_speed = camera->full_follow_speed = 182.0f;
    part.RS_setTarget(object_handle, -1, target_offset);
    camera->RS_setTarget(part);
}

// Constructor of the player's B-wing: the player, the aiming and the ship are one object.
OBJbWingPlayer::OBJbWingPlayer(int object_type)
    : PLAYERcraftBWing(this), PLAYERaiming(this), OBJbWing(object_type)
{
    laser = 0;
    ion = 0;
    rocket = 0;
}

// Sets up the player's B-wing: the ship, the player, its laser, its ion cannon and its rockets, and then the aiming. OBJxWingPlayer::RS_initCraft is the same for craft
// without an ion cannon.
int OBJbWingPlayer::RS_initCraft(int index)
{
    static const WPNPlayerLaser::PARABase laser_settings(&bwing_player_laser_damages, 600.0f, 6000.0f, 50.0f, 1.0f, 2000.0f, 3.62f,
                                                         0.025f, 0.05f, 1.0f, 2.5f, 0.9f, 0.95f);
    R3Object &ship = *this;

    RS_init();
    RS_setUpPlayer(index);
    ship.tree_item = RS_collideAddObject(&ship);
    RS_objectFindRooms(&ship);

    laser = new WPNPlayerLaser(ship, -1, -1, 0);
    RS_ownerSetWeaponSlot(this, 0, laser, 0);
    RS_playerLaserSetLevelSettings(laser, 0, bwing_player_laser_levels);
    RS_playerLaserSetTargetTypes(laser, &bwing_player_target_types);

    ion = new WPNPlayerIon(ship);
    RS_ownerSetWeaponSlot(this, 1, ion, 2);
    RS_playerIonSetSettings(ion, &bwing_player_ion_params);
    RS_playerIonSetTargetTypes(ion, &bwing_player_target_types);

    rocket = new WPNplayerRocket(ship, &bwing_player_rocket_params);
    RS_ownerSetWeaponSlot(this, 2, rocket, 1);

    RS_aimingStart(*this, TARGET_COMPUTER_CRAFT);
    return 1;
}

PLAYERcraft *PLAYERcockpitBWing::RS_getCraftConst()
{
    return craft;
}

PLAYERcraft *PLAYERcockpitBWing::RS_getCraft()
{
    return craft;
}

int PLAYERcameraFollowBWing::RS_getDefaultPriority()
{
    return 2;
}

void PLAYERcameraFollowBWing::RS_resetPlayerFlags()
{
    player_flags = ((PLAYER_CAMERA_SETS_OFFSET_CENTERING | (PLAYER_CAMERA_SETS_DISTANCE | PLAYER_CAMERA_SETS_SPEED | PLAYER_CAMERA_SETS_OFFSET
                                                   | PLAYER_CAMERA_SETS_TARGET_OFFSET)) | PLAYER_CAMERA_SETS_TARGET_ANGLES);
}

PLAYER *PLAYERcamManBWing::RS_getPlayerConst()
{
    return craft;
}

PLAYER *PLAYERcamManBWing::RS_getPlayer()
{
    return craft;
}

void PLAYERcamManBWing::RS_setPlayer(PLAYER *player)
{
    craft = dynamic_cast<PLAYERcraftBWing *>(player);
}

// Only the camera that follows him moves its controller and its target.
int PLAYERcamManBWing::RS_hasControllerOffset(int kind)
{
    return kind == PLAYER_CAMERA_FOLLOW;
}

// Only the camera that follows him moves its controller and its target.
int PLAYERcamManBWing::RS_hasTargetOffset(int kind)
{
    return kind == PLAYER_CAMERA_FOLLOW;
}

PLAYERconfigEntryBWing::PLAYERconfigEntryBWing()
{
    RS_setDefaults();
}

PLAYERconfigEntryBWing::~PLAYERconfigEntryBWing()
{
}

void PLAYERcockpitBWing::RS_delete()
{
    RS_free();
    delete this;
}

int PLAYERcockpitBWing::RS_init(PLAYERcraft *player)
{
    node_names = &bwing_cockpit_parts;
    PLAYERcockpit::RS_init(player);
    panel_displays[3] = 3;
    panel_displays[2] = 2;
    panel_displays[0] = 1;
    panel_displays[1] = 0;
    return 1;
}

void PLAYERcockpitBWing::RS_setCraft(PLAYERcraft *player)
{
    craft = dynamic_cast<PLAYERcraftBWing *>(player);
}

// Resets the cockpit of a B-wing: the shared version, then it forgets how far its wings were open.
void PLAYERcockpitBWing::RS_reset()
{
    PLAYERcockpit::RS_reset();
    wing_position = 0.0f;
}

PLAYERcraftBWing::~PLAYERcraftBWing()
{
}

void PLAYERcraftBWing::RS_createCockpit()
{
    PLAYERcockpitBWing *cockpit = new PLAYERcockpitBWing;

    cockpit->RS_init(this);
    this->cockpit = cockpit;
}

void PLAYERcraftBWing::RS_createCameraManager()
{
    camera_manager = new PLAYERcamManBWing;
    RS_getCameraManager()->RS_init(this);
}

void PLAYERcraftBWing::RS_resetValues(int flags, int mode)
{
    PLAYERcraft::RS_resetValues(flags, mode);
}

// Only the shared version.
void PLAYERcameraFollowBWing::RS_reset()
{
    PLAYERcameraFollow::RS_reset();
}

// Moves the camera that follows a B-wing, for one frame: the shared version.
void PLAYERcameraFollowBWing::RS_update(float seconds)
{
    PLAYERcamera::RS_update(seconds);
}

PLAYERcamManBWing::PLAYERcamManBWing()
{
}

PLAYERcamManBWing::~PLAYERcamManBWing()
{
}

float PLAYERcamManBWing::RS_getSpeedFactor()
{
    RS_getPlayer()->RS_getSpeedFactor();
}

void PLAYERcamManBWing::RS_initCockpitCamera(CAMERAfollow *camera)
{
    TAGpoint part;

    part.RS_setTarget(cockpit->handle, 10, zero_vector);
    camera->RS_setController(part);
    camera->follow_distance = 0.0f;
    part.RS_setTarget(cockpit->handle, -1, zero_vector);
    camera->RS_setTarget(part);
}

PLAYERcamera *PLAYERcamManBWing::RS_createFollowCamera()
{
    PLAYERcameraFollowBWing *camera = new PLAYERcameraFollowBWing;

    RS_cameraGiveId(camera);
    camera->RS_init();
    camera->player_handle = object_handle;
    RS_initFollowCamera(camera);
    return camera;
}

OBJbWingPlayer *OBJbWingPlayer::RS_create(int type)
{
    return new OBJbWingPlayer(type);
}

// Removes the player's B-wing: the player's things, the ship's things, then the weapons and the player himself.
void OBJbWingPlayer::RS_delete()
{
    PLAYERcraft *craft = this;

    craft->RS_free();
    static_cast<OBJcraft *>(this)->RS_free();
    craft->RS_freeModel();
    if (laser)
        delete laser;
    if (ion)
        delete ion;
    delete rocket;
    delete this;
}

void OBJbWingPlayer::RS_update()
{
    RS_aimingUpdate(*this);
    OBJbWing::RS_update();
    RS_updatePlayer(frame_seconds);
}

void OBJbWingPlayer::RS_applyVelocity()
{
    RS_moveByVelocity(1, frame_seconds);
}

int OBJbWingPlayer::RS_handleMessage(Message *message)
{
    RS_playerHandleMessage(message, 0, 0);
}

void OBJbWingPlayer::RS_draw(int unk_arg)
{
    if (RS_isVisible()) {
        R3Object &actor = *this;

        RS_objectDrawModel(actor, unk_arg, actor.model_handle);
    }
}

void OBJbWingPlayer::RS_startSpeedup()
{
    return RS_playSpeedupEffect();
}

// Plays the sound of a player's craft with three weapons firing, in the version for inside ("int") or outside ("ext") the cockpit.
void OBJbWingPlayer::RS_playWeaponSound(int unk_weapon, void *sound_object, int)
{
    unsigned int weapon = unk_weapon;

    if (RS_isInCockpitView()) {
        switch (weapon) {
        case 0:
            RS_eventPlayAtPlace(sound_object, "player_bwing_laser_int");
            break;
        case 1:
            RS_eventPlayAtPlace(sound_object, "player_bwing_proton_torpedo_int");
            break;
        case 2:
            RS_eventPlayAtPlace(sound_object, "player_bwing_ion_fire_int");
            break;
        }
    } else {
        switch (weapon) {
        case 0:
            RS_eventPlayAtPlace(sound_object, "player_bwing_laser_ext");
            break;
        case 1:
            RS_eventPlayAtPlace(sound_object, "player_bwing_proton_torpedo_ext");
            break;
        case 2:
            RS_eventPlayAtPlace(sound_object, "player_bwing_ion_fire_ext");
            break;
        }
    }
}

void OBJbWingPlayer::RS_startIonCharge()
{
    if (RS_isInCockpitView())
        RS_eventTurnOnAtObject(*this, "player_bwing_ion_load_int");
    else
        RS_eventTurnOnAtObject(*this, "player_bwing_ion_load_ext");
    PLAYER::RS_startIonCharge();
}

void OBJbWingPlayer::RS_endIonCharge()
{
    if (RS_isInCockpitView())
        RS_eventTurnOffAtObject(*this, "player_bwing_ion_load_int");
    else
        RS_eventTurnOffAtObject(*this, "player_bwing_ion_load_ext");
    PLAYER::RS_endIonCharge();
}

float OBJbWingPlayer::RS_getIonChargeDelay()
{
    return 0.33f;
}

extern "C" {

// Starts or stops the B-wing's engine effect. It always starts as the outside one ("ext"); stopping it stops the inside one ("int") if the view is inside the cockpit.
void RS_bwingSetPlayerEngineEffect(OBJbWingPlayer *player, int is_on)
{
    if (is_on) {
        player->is_inside = 0;
        RS_eventTurnOnAtObject(*player, "player_bwing_engine_ext");
    } else if (player->is_inside) {
        RS_eventTurnOffAtObject(*player, "player_bwing_engine_int");
    } else {
        RS_eventTurnOffAtObject(*player, "player_bwing_engine_ext");
    }
}

// Swaps the B-wing's outside engine effect ("ext") for its inside one ("int"), or back.
void RS_bwingSetInsideView(OBJbWingPlayer *player, int is_inside)
{
    player->PLAYER::RS_setInsideView(is_inside);
    player->is_inside = is_inside;
    if (is_inside) {
        RS_eventTurnOnAtObject(*player, "player_bwing_engine_int");
        RS_eventTurnOffAtObject(*player, "player_bwing_engine_ext");
    } else {
        RS_eventTurnOnAtObject(*player, "player_bwing_engine_ext");
        RS_eventTurnOffAtObject(*player, "player_bwing_engine_int");
    }
}

void RS_bwingPlaySpeedupEffect(OBJbWingPlayer *player)
{
    if (player->RS_isInCockpitView())
        RS_eventPlayAtObject(*player, "player_bwing_speedup_int");
    else
        RS_eventPlayAtObject(*player, "player_bwing_speedup_ext");
}

void RS_bwingPlayOpenFoilEffect(OBJbWingPlayer *player)
{
    if (player->RS_isInCockpitView())
        RS_eventPlayAtObject(*player, "player_bwing_open_foil_int");
    else
        RS_eventPlayAtObject(*player, "player_bwing_open_foil_ext");
}

void RS_bwingPlayCloseFoilEffect(OBJbWingPlayer *player)
{
    if (player->RS_isInCockpitView())
        RS_eventPlayAtObject(*player, "player_bwing_close_foil_int");
    else
        RS_eventPlayAtObject(*player, "player_bwing_close_foil_ext");
}

void RS_bwingPlayFlybySound(void)
{
    RS_eventPlay("player_bwing_flyby");
}

}

float OBJbWingPlayer::RS_getIonChargeTime()
{
    if (ion)
        return RS_playerIonGetChargeTime(ion);
    return 0.0f;
}
