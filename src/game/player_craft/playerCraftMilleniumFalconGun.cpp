// The classes PLAYERconfigEntryMilleniumFalconGun, PLAYERcockpitMilleniumFalconGun, PLAYERcraftMilleniumFalconGun, PLAYERcamManMilleniumFalconGun and
// OBJmilleniumFalconGunPlayer.

class type_info;
#pragma implementation "PLAYERconfigEntryMilleniumFalconGun"
#pragma implementation "PLAYERcockpitMilleniumFalconGun"
#pragma implementation "PLAYERcraftMilleniumFalconGun"
#pragma implementation "PLAYERcamManMilleniumFalconGun"
#pragma implementation "OBJmilleniumFalconGunPlayer"

#include "audio/events.h"
#include "camera/camera.h"
#include "camera/player_camera.h"
#include "globals.h"
#include "hud/hud.h"
#include "math/vector.h"
#include "objects/object.h"
#include "player/mml_misc.h"
#include "player/player.h"
#include "player/player_config.h"
#include "player_craft/cockpit.h"
#include "player_craft/player_gun.h"

extern const WPNPlayerLaser::LevelDamages falcon_gun_player_laser_level_damages; // the same for every craft
extern const WPNPlayerLaser::PARABase *const falcon_gun_player_laser_levels[4]; // all four are the settings below
extern const int falcon_gun_player_target_types;
extern const NodeNames falcon_gun_cockpit_parts;

extern "C" {

void RS_falconGunInit(PLAYERconfigEntryMilleniumFalconGun *gun)
{
    gun->PLAYERconfigEntryCraft::RS_setDefaults();

    RS_gsysStrncpy(gun->name, "falcongun", sizeof(gun->name));
    gun->name[sizeof(gun->name) - 1] = 0;

    gun->min_speed = gun->speed_scale * RS_units(12.0f);
    gun->idle_speed = gun->speed_scale * RS_units(16.0f);
    gun->max_speed = gun->speed_scale * RS_units(25.0f);
    gun->accel = gun->max_speed / 3.0f;
    gun->max_accel = gun->accel / 3.0f;
    gun->brake_rate = -gun->max_speed / 3.0f;
    gun->max_brake_rate = gun->brake_rate * 0.125f;
    gun->idle_accel = -gun->brake_rate;
    gun->yaw_speed = 32.0f;
    gun->pitch_speed = 30.4f;
    gun->min_pitch = -360.0f;
    gun->max_pitch = 360.0f;
    gun->roll_speed = 32.0f;
    gun->min_roll = -55.0f;
    gun->max_roll = 55.0f;
    gun->agility = 1.6f;
    gun->roll_agility = 1.8f;
    gun->has_droid = 0;
    gun->health = 100000.0f;
    gun->track_count = 1;
    gun->cam_dist = 50.0f;
    gun->look_around_pitch_min = -40.0f;
    gun->look_around_pitch_max = 15.0f;
    gun->look_around_turn_min = -110.0f;
    gun->look_around_turn_max = 110.0f;
    gun->unk_a4 = gun->unk_a0 = 100.0f;

    gun->RS_loadSettings();
}

}

// Turns the guns in the model of the cockpit.
void PLAYERcockpitMilleniumFalconGun::RS_updateParts()
{
    if (RS_getCraft()->RS_getCameraManager()->RS_isInCockpitView()) {
        OBJmilleniumFalconGunPlayer *player = dynamic_cast<OBJmilleniumFalconGunPlayer *>(RS_getCraft());
        OBJmilleniumFalconGun &gun = *player;
        SIMAhandler &handler = *this;

        RS_simaSetPart(handler, 8, gun.aim_angles[0]);
        RS_simaSetPart(handler, 9, gun.aim_angles[1]);
        RS_simaSetPart(handler, 10, gun.aim_angles[2]);
        RS_simaUpdateModel(handler);
    }
}

// A gun on another craft moves with the place that its player sits at; one that stands on the ground stays there.
void PLAYERcraftMilleniumFalconGun::RS_updateMovement(float)
{
    if (RS_getCarrier() && RS_tagPointIsValid(&RS_getCarrier()->RS_getPassengerPoint()) && RS_isOnOtherCraft()) {
        RS_tagPointUpdate(&RS_getCarrier()->RS_getPassengerPoint(), 0.0f, 0);
        RS_getObject()->RS_changeTransform() = RS_getCarrier()->RS_getPassengerPoint().RS_getTransform();
    } else {
        RS_setVelocity(zero_vector);
    }
}

// Behind the craft, looking at a place in front of it.
void PLAYERcamManMilleniumFalconGun::RS_initFollowCamera(CAMERAfollow *camera)
{
    static Vec3 camera_offset = VEC3(0.0f, 6.0f, -20.0f);
    static Vec3 target_offset = VEC3(0.0f, 4.0f, 30.0f);

    TAGpoint controller;

    controller.RS_setTarget(object_handle, -1, camera_offset);
    camera->RS_setController(controller);
    camera->follow_distance = RS_playerGetDistance();

    controller.RS_setTarget(object_handle, -1, target_offset);
    camera->RS_setTarget(controller);
    camera->follow_distance = RS_playerGetDistance();
    camera->follow_speed = camera->full_follow_speed = 250.0f;
}

// Closer behind the craft, looking at the craft itself.
void PLAYERcamManMilleniumFalconGun::RS_initFollowCloseCamera(CAMERAfollow *camera)
{
    static Vec3 camera_offset = VEC3(0.0f, 2.6f, -12.0f);

    TAGpoint controller;

    controller.RS_setTarget(object_handle, -1, camera_offset);
    camera->RS_setController(controller);
    camera->follow_distance = RS_playerGetDistance();
    camera->follow_speed = camera->full_follow_speed = 270.0f;

    controller.RS_setTarget(object_handle, -1, zero_vector);
    camera->RS_setTarget(controller);
}

void PLAYERcamManMilleniumFalconGun::RS_initFollowFarCamera(CAMERAfollow *camera)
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

void PLAYERcamManMilleniumFalconGun::RS_initCockpitCamera(CAMERAfollow *camera_base)
{
    PLAYERcamera *camera = static_cast<PLAYERcamera *>(camera_base);
    Vec3 camera_offset = (Vec3)VEC3(0.0f, 0.0f, 0.0f);
    Vec3 target_offset = (Vec3)VEC3(0.0f, 0.0f, 0.0f);
    TAGpoint part;

    part.RS_setTarget(object_handle, 11, camera_offset);
    camera->RS_setController(part);
    camera->follow_distance = 0.0f;
    part.RS_setTarget(object_handle, 0, target_offset);
    camera->RS_setTarget(part);
    camera->player_flags &= ~PLAYER_CAMERA_SETS_TARGET_ANGLES;
}

// Constructor of a player at a gun of the Millennium Falcon: the player and the gun are one object.
OBJmilleniumFalconGunPlayer::OBJmilleniumFalconGunPlayer(int object_type)
    : PLAYERcraftMilleniumFalconGun(this), OBJmilleniumFalconGun(object_type)
{
}

// Sets up a player at a gun of the Falcon: the gun, the player, its laser, and then the aiming. See OBJxWingPlayer::RS_initCraft for the ships.
int OBJmilleniumFalconGunPlayer::RS_initCraft(int index)
{
    static const WPNPlayerLaser::PARABase laser_settings(&falcon_gun_player_laser_level_damages, 750.0f, 6000.0f, 50.0f, 1.0f, 2000.0f, 3.62f,
                                                         0.03f, 0.06f, 1.0f, 2.5f, 0.1f, 0.95f);
    R3Object &ship = *this;

    RS_objectAddDrawFlags(&ship, SHADOW_ONLY_ON_GROUND, 0);
    OBJmilleniumFalconGun::RS_init();
    RS_setUpPlayer(index);
    ship.tree_item = RS_collideAddObject(&ship);
    RS_objectFindRooms(&ship);

    laser = new WPNPlayerLaser(ship, -1, -1, 0);
    RS_ownerSetWeaponSlot(this, 0, laser, 0);
    RS_playerLaserSetLevelSettings(laser, 0, falcon_gun_player_laser_levels);
    RS_playerLaserSetTargetTypes(laser, &falcon_gun_player_target_types);

    // The first other player who has no passenger yet.
    for (unsigned int i = 0; i < 2; i++) {
        if (i != index && player_manager->entries[i].player && !player_manager->entries[i].player->RS_getPassenger()) {
            RS_joinPlayer(i);
            break;
        }
    }

    RS_targetDisplaySetModelParts(&target_display_switch, index, 1, 12, 13, 14, 15);
    RS_targetDisplaySetPartOfObject(&target_display_switch, index, 1);
    return 1;
}

// Gives the player at the Falcon's gun his first values: with PLAYER_RESET_STATE the gun points forward again, and how it turns is set.
void OBJmilleniumFalconGunPlayer::RS_resetValues(int flags, int kind)
{
    if (flags & PLAYER_RESET_STATE) {
        Vec3 forward;

        aim.angles.RS_clear();
        forward.RS_set(0.0f, 0.0f, 1.0f);
        RS_directionTurnerStart(&aim.turner, 150.0f, &forward, &forward);
        second_aim.angles.RS_clear();
        forward.RS_set(0.0f, 0.0f, 1.0f);
        RS_directionTurnerStart(&second_aim.turner, 150.0f, &forward, &forward);
        max_heading = RS_toDegrees(2.25f);
        max_pitch = RS_toDegrees(-1.2166f);
        min_pitch = 50.5f;
        second_max_heading = RS_toDegrees(0.327f);
        turn_speed = 2.0f;
        second_turn_speed = 3.0f;
        main_stick_shares[0] = 0.35f;
        main_stick_shares[1] = 0.55f;
        stick_curves[0] = 0;
        stick_curves[1] = 0;
        stick_curves[2] = 0;
        stick_curves[3] = 0;
        has_turned = 1;
    }
    PLAYERcraft::RS_resetValues(flags, kind);
    if (kind == 1)
        RS_setOnOtherCraft(0);
}

// When another player gets on board, as for the gun of an Imperial shuttle (OBJimperialShuttleGunPlayer::RS_joinPlayer). If the other one has such a
// gun too, his own gets the type 10.
void OBJmilleniumFalconGunPlayer::RS_joinPlayer(int index)
{
    if (index == this->player || RS_getPassenger() || RS_getCarrier() || !player_manager->RS_getPlayer(index))
        return;

    RS_attachToCarrier(player_manager->RS_getPlayer(index));
    if (type == player_manager->RS_getPlayer(index)->type) {
        OBJmilleniumFalconGun &gun = *this;

        if (!RS_objectHasType(&gun, GRP_DESTRUCTIBLE))
            RS_objectAddType(&gun, GRP_DESTRUCTIBLE);
    }
    RS_setOnOtherCraft(type != player_manager->RS_getPlayer(index)->type);
}

// Turns the Falcon's gun as the player moves his sticks, for one frame.
void OBJmilleniumFalconGunPlayer::RS_updateControls(float seconds)
{
    Matrix34 matrix;
    Vec3 direction;
    Vec3 last_angles;
    float x;
    float y;
    float other_x;
    float other_y;

    x = RS_getAxisValue(AXIS_STICK_X);
    y = -RS_getAxisValue(AXIS_STICK_Y);
    RS_stickCircleToSquare(&x, &y);
    other_x = RS_getAxis(AXIS_LOOK_X);
    other_y = -RS_getAxis(AXIS_LOOK_Y);
    RS_stickCircleToSquare(&other_x, &other_y);
    x = RS_responseCurve(stick_curves[0], x, 0.0f, main_stick_shares[0], 1);
    y = RS_responseCurve(stick_curves[1], y, 0.0f, main_stick_shares[1], 1);
    other_x = RS_responseCurve(stick_curves[2], other_x, 0.0f, 1.0f, 1);
    other_y = RS_responseCurve(stick_curves[3], other_y, 0.0f, 1.0f, 1);

    float up = (1.0f - main_stick_shares[1]) * other_y;
    float side = (1.0f - main_stick_shares[0]) * other_x;

    up += y;
    side += x;
    side *= 0.5f;
    up *= 0.5f;

    float limit = up < 0.0f ? RS_abs(min_pitch) : RS_abs(max_pitch);
    float heading = -side * max_heading;
    float pitch = up * limit;
    float left = -pitch - aim.angles.u.values[0];
    float heading_left = heading - aim.angles.u.values[1];

    // From here on, left is the whole angle that is left to turn, and then the speed.
    left = RS_sqrt(left * left + heading_left * heading_left);
    if (left >= 0.2f) {
        left *= turn_speed;
        if (left < 2.0f)
            left = 2.0f;
        RS_directionTurnerSetMinSpeed(&aim.turner, left);
        RS_mtxFromRotX(matrix, pitch);
        RS_mtxRotY(matrix, heading);
        fn_8003E8E0(&direction, matrix, &z_vector);
        RS_directionTurnerSetTarget(&aim.turner, &direction);
        RS_directionTurnerUpdate(&aim.turner, seconds);
        last_angles = aim.angles;
        RS_directionGetAngles(&aim.turner.direction, &aim.angles.u.values[0], &aim.angles.u.values[1]);
        if (!RS_isNear(aim.angles, last_angles))
            has_turned = 1;
    }

    // The part that the other stick turns, only to the side.
    pitch = 0.0f;
    heading = -other_x * second_max_heading;
    left = -pitch - second_aim.angles.u.values[0];
    heading_left = heading - second_aim.angles.u.values[1];
    left = RS_sqrt(left * left + heading_left * heading_left);
    if (left >= 0.2f) {
        left *= second_turn_speed;
        if (left < 2.0f)
            left = 2.0f;
        RS_directionTurnerSetMinSpeed(&second_aim.turner, left);
        RS_mtxFromRotX(matrix, pitch);
        RS_mtxRotY(matrix, heading);
        fn_8003E8E0(&direction, matrix, &z_vector);
        RS_directionTurnerSetTarget(&second_aim.turner, &direction);
        RS_directionTurnerUpdate(&second_aim.turner, seconds);
        last_angles = second_aim.angles;
        RS_directionGetAngles(&second_aim.turner.direction, &second_aim.angles.u.values[0], &second_aim.angles.u.values[1]);
        if (!RS_isNear(second_aim.angles, last_angles))
            has_turned = 1;
    }

    OBJmilleniumFalconGun &gun = *this;

    gun.RS_setAimPitch(RS_toRadians(aim.angles.u.values[0]));
    RS_setSecondAimAngle(gun, RS_toRadians(aim.angles.u.values[1]));
    RS_setThirdAimAngle(gun, RS_toRadians(second_aim.angles.u.values[1]));
}

PLAYERcraft *PLAYERcockpitMilleniumFalconGun::RS_getCraftConst()
{
    return craft;
}

PLAYERcraft *PLAYERcockpitMilleniumFalconGun::RS_getCraft()
{
    return craft;
}

int PLAYERcraftMilleniumFalconGun::RS_isOnOtherCraft()
{
    return is_on_other_craft;
}

void PLAYERcraftMilleniumFalconGun::RS_setOnOtherCraft(int value)
{
    is_on_other_craft = value;
}

PLAYER *PLAYERcamManMilleniumFalconGun::RS_getPlayerConst()
{
    return craft;
}

PLAYER *PLAYERcamManMilleniumFalconGun::RS_getPlayer()
{
    return craft;
}

void PLAYERcamManMilleniumFalconGun::RS_setPlayer(PLAYER *player)
{
    craft = dynamic_cast<PLAYERcraftMilleniumFalconGun *>(player);
}

int PLAYERcamManMilleniumFalconGun::RS_canChase()
{
    return 0;
}

int PLAYERcamManMilleniumFalconGun::RS_canChangeFollowCamera()
{
    return 0;
}

int PLAYERcamManMilleniumFalconGun::RS_canUseCockpit()
{
    return 0;
}

PLAYERconfigEntryMilleniumFalconGun::PLAYERconfigEntryMilleniumFalconGun()
{
    RS_setDefaults();
}

PLAYERconfigEntryMilleniumFalconGun::~PLAYERconfigEntryMilleniumFalconGun()
{
}

void PLAYERcockpitMilleniumFalconGun::RS_delete()
{
    RS_free();
    delete this;
}

int PLAYERcockpitMilleniumFalconGun::RS_init(PLAYERcraft *player)
{
    node_names = &falcon_gun_cockpit_parts;
    PLAYERcockpit::RS_init(player);
    return 1;
}

void PLAYERcockpitMilleniumFalconGun::RS_setCraft(PLAYERcraft *player)
{
    craft = dynamic_cast<PLAYERcraftMilleniumFalconGun *>(player);
}

void PLAYERcockpitMilleniumFalconGun::RS_reset()
{
    PLAYERcockpit::RS_reset();
}

void PLAYERcockpitMilleniumFalconGun::RS_update()
{
    PLAYERcockpit::RS_update();
}

// Draws the cockpit of a gun of the Falcon, as any other cockpit; but not while its player sits on another player's craft and gets another craft now.
void PLAYERcockpitMilleniumFalconGun::RS_draw(int mode)
{
    if (!RS_getCraft()->RS_getCarrier() || !RS_getCraft()->RS_isSwitchingCraft())
        PLAYERcockpit::RS_draw(mode);
}

PLAYERcraftMilleniumFalconGun::~PLAYERcraftMilleniumFalconGun()
{
}

void PLAYERcraftMilleniumFalconGun::RS_createCockpit()
{
    PLAYERcockpitMilleniumFalconGun *cockpit = new PLAYERcockpitMilleniumFalconGun;

    cockpit->RS_init(this);
    this->cockpit = cockpit;
}

void PLAYERcraftMilleniumFalconGun::RS_createCameraManager()
{
    camera_manager = new PLAYERcamManMilleniumFalconGun;
    RS_getCameraManager()->RS_init(this);
}

void PLAYERcraftMilleniumFalconGun::RS_initControls()
{
    PLAYERcraft::RS_initControls();
    RS_getInput()->button_masks[BUTTON_SECOND_WEAPON] = 0;
    RS_getInput()->axis_indices[AXIS_FIRE] = PAD_AXIS_TRIGGER_LEFT;
    RS_getInput()->axis_indices[AXIS_OTHER_FIRE] = PAD_AXIS_TRIGGER_RIGHT;
}

// Gives a player at a gun his first values. The gun is not of the other type when he was made now.
void PLAYERcraftMilleniumFalconGun::RS_resetValues(int flags, int kind)
{
    PLAYERcraft::RS_resetValues(flags, kind);
    if (kind == PLAYER_RESET_FIRST)
        RS_setOnOtherCraft(0);
}

void PLAYERcraftMilleniumFalconGun::RS_updateSpecialControls(float)
{
}

void PLAYERcraftMilleniumFalconGun::RS_updateSpeedFactors(float)
{
}

void PLAYERcraftMilleniumFalconGun::RS_updateAutopilot(float)
{
}

void PLAYERcraftMilleniumFalconGun::RS_updateWantedSpeed(float)
{
}

PLAYERcamManMilleniumFalconGun::PLAYERcamManMilleniumFalconGun()
{
}

PLAYERcamManMilleniumFalconGun::~PLAYERcamManMilleniumFalconGun()
{
}

// The view from the gun is the only one.
void PLAYERcamManMilleniumFalconGun::RS_init(PLAYER *player)
{
    PLAYERcameraManager::RS_init(player);
    last_active_kind = PLAYER_CAMERA_COCKPIT;
}

void PLAYERcamManMilleniumFalconGun::RS_createTargetFinder()
{
    can_chase = 0;
}

float PLAYERcamManMilleniumFalconGun::RS_getSpeedFactor()
{
    RS_getPlayer()->RS_getSpeedFactor();
}

float PLAYERcamManMilleniumFalconGun::RS_playerGetDistance()
{
    return distance;
}

// A player at a gun only has the view from the gun, whatever kind is asked for.
void PLAYERcamManMilleniumFalconGun::RS_startCamera(int, float, int)
{
    RS_changeCamera(PLAYER_CAMERA_COCKPIT, 0.0f);
}

OBJmilleniumFalconGunPlayer *OBJmilleniumFalconGunPlayer::RS_create(int object_type)
{
    return new OBJmilleniumFalconGunPlayer(object_type);
}

// Removes the player from a gun of the Falcon: his displays, the gun's weapons and model, his laser and himself.
void OBJmilleniumFalconGunPlayer::RS_delete()
{
    RS_targetDisplaySetModelParts(&target_display_switch, this->player, 0, 0, 0, 0, 0);
    static_cast<PLAYER *>(this)->RS_free();
    OBJmilleniumFalconGun::RS_free();
    RS_freeModel();
    if (laser)
        delete laser;
    delete this;
}

// Updates the player at a gun of the Falcon for one frame: the gun itself, then the player.
void OBJmilleniumFalconGunPlayer::RS_update()
{
    OBJmilleniumFalconGun::RS_update();
    RS_updatePlayer(frame_seconds);
}

void OBJmilleniumFalconGunPlayer::RS_applyVelocity()
{
    RS_moveByVelocity(1, frame_seconds);
}

// Passes a message to the player at a gun of the Falcon: if the other player is at one too, that one gets it. Returns what they return.
int OBJmilleniumFalconGunPlayer::RS_handleMessage(Message *message)
{
    if (RS_getCarrier() && RS_getType() == RS_getCarrier()->RS_getType())
        return RS_getCarrier()->RS_playerHandleMessage(message, 0, 0);

    return RS_playerHandleMessage(message, 0, 0);
}

void OBJmilleniumFalconGunPlayer::RS_draw(int)
{
}

void OBJmilleniumFalconGunPlayer::RS_playWeaponSound(int weapon, void *sound_object, int)
{
    if (weapon == 0)
        RS_eventPlayAtPlace(sound_object, "player_falcon_gunport_laser");
}

void OBJmilleniumFalconGunPlayer::RS_setSoundOn(int is_on)
{
    if (is_on)
        RS_eventTurnOnAtObject(*this, "player_falcon_gunport_engine");
    else
        RS_eventTurnOffAtObject(*this, "player_falcon_gunport_engine");
}
