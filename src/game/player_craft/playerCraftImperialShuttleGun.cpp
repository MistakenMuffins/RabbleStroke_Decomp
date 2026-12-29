// The classes PLAYERconfigEntryImperialShuttleGun, PLAYERcockpitImperialShuttleGun, PLAYERcraftImperialShuttleGun, PLAYERcamManImperialShuttleGun and
// OBJimperialShuttleGunPlayer.

class type_info;
#pragma implementation "PLAYERconfigEntryImperialShuttleGun"
#pragma implementation "PLAYERcockpitImperialShuttleGun"
#pragma implementation "PLAYERcraftImperialShuttleGun"
#pragma implementation "PLAYERcamManImperialShuttleGun"
#pragma implementation "OBJimperialShuttleGunPlayer"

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

extern const WPNPlayerLaser::LevelDamages imperial_shuttle_gun_player_laser_level_damages; // the same for every craft
extern const WPNPlayerLaser::PARABase *const imperial_shuttle_gun_player_laser_levels[4]; // all four are the settings below
extern const int imperial_shuttle_gun_player_target_types;
extern const NodeNames imperial_shuttle_gun_cockpit_parts;

extern "C" {

void RS_shuttleGunInit(PLAYERconfigEntryImperialShuttleGun *gun)
{
    gun->PLAYERconfigEntryCraft::RS_setDefaults();

    RS_gsysStrncpy(gun->name, "shuttlegun", sizeof(gun->name));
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

// Turns the gun in the model of the cockpit.
void PLAYERcockpitImperialShuttleGun::RS_updateParts()
{
    if (RS_getCraft()->RS_getCameraManager()->RS_isInCockpitView()) {
        OBJimperialShuttleGunPlayer *player = dynamic_cast<OBJimperialShuttleGunPlayer *>(RS_getCraft());
        OBJimperialShuttleGun &gun = *player;
        SIMAhandler &handler = *this;

        RS_simaSetPart(handler, 2, gun.aim_angles[0]);
        RS_simaSetPart(handler, 3, gun.aim_angles[1]);
        RS_simaUpdateModel(handler);
    }
}

// kind PLAYER_RESET_AGAIN: he sits on his own craft again. His point (RS_getTagPoint) is put where he is.
void PLAYERcraftImperialShuttleGun::RS_resetValues(int flags, int mode)
{
    PLAYERcraft::RS_resetValues(flags, mode);
    if (mode == 1)
        RS_setOnOtherCraft(0);
    if (flags & 2)
        RS_tagPointSetTransform(&RS_getTagPoint(), RS_getTransform());
    if (flags & 1) {
        RS_tagPointSetTransform(&RS_getTagPoint(), RS_getTransform());
        RS_getTagPoint().base_transform = *RS_getTransform();
    }
}

// While he sits on the object of another player he is put where that one's point for passengers is, else he stands still.
void PLAYERcraftImperialShuttleGun::RS_updateMovement(float seconds)
{
    if (RS_getCarrier() && RS_tagPointIsValid(&RS_getCarrier()->RS_getPassengerPoint()) && RS_isOnOtherCraft()) {
        RS_tagPointUpdate(&RS_getCarrier()->RS_getPassengerPoint(), 0.0f, 0);
        RS_getTagPoint().base_transform = RS_getCarrier()->RS_getPassengerPoint().RS_getTransform();
    } else {
        RS_setVelocity(zero_vector);
    }

    RS_getTagPoint().flags |= 0x200;
    RS_getTagPoint().flags &= ~0x40;
    RS_tagPointUpdate(&RS_getTagPoint(), seconds, 0);
    RS_getObject()->RS_changeTransform() = RS_getTagPoint().RS_getTransform();
}

// Behind the craft, looking at a place in front of it.
void PLAYERcamManImperialShuttleGun::RS_initFollowCamera(CAMERAfollow *camera)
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
void PLAYERcamManImperialShuttleGun::RS_initFollowCloseCamera(CAMERAfollow *camera)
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

void PLAYERcamManImperialShuttleGun::RS_initFollowFarCamera(CAMERAfollow *camera)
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

void PLAYERcamManImperialShuttleGun::RS_initCockpitCamera(CAMERAfollow *camera_base)
{
    PLAYERcamera *camera = static_cast<PLAYERcamera *>(camera_base);
    Vec3 camera_offset = (Vec3)VEC3(0.0f, 0.0f, 0.0f);
    Vec3 target_offset = (Vec3)VEC3(0.0f, 0.0f, 0.0f);
    TAGpoint part;

    part.RS_setTarget(object_handle, 5, camera_offset);
    camera->RS_setController(part);
    camera->follow_distance = 0.0f;
    part.RS_setTarget(object_handle, 0, target_offset);
    camera->RS_setTarget(part);
    camera->player_flags &= ~PLAYER_CAMERA_SETS_TARGET_ANGLES;
}

OBJimperialShuttleGunPlayer::OBJimperialShuttleGunPlayer(int object_type) : PLAYERcraftImperialShuttleGun(this), PLAYERaiming(this), OBJimperialShuttleGun(object_type)
{
}

// Sets up a player at the gun of an Imperial shuttle: the gun, the player, its laser, and then the aiming. See OBJxWingPlayer::RS_initCraft for the ships.
int OBJimperialShuttleGunPlayer::RS_initCraft(int index)
{
    static const WPNPlayerLaser::PARABase laser_settings(&imperial_shuttle_gun_player_laser_level_damages, 750.0f, 6000.0f, 50.0f, 1.0f, 2000.0f,
                                                         3.62f, 0.03f, 0.06f, 1.0f, 2.5f, 0.1f, 0.95f);
    R3Object &ship = *this;

    RS_objectAddDrawFlags(&ship, SHADOW_ONLY_ON_GROUND, 0);
    OBJimperialShuttleGun::RS_init();
    RS_setUpPlayer(index);
    ship.tree_item = RS_collideAddObject(&ship);
    RS_objectFindRooms(&ship);

    laser = new WPNPlayerLaser(ship, -1, -1, 0);
    RS_ownerSetWeaponSlot(this, 0, laser, 0);
    RS_playerLaserSetLevelSettings(laser, 0, imperial_shuttle_gun_player_laser_levels);
    RS_playerLaserSetTargetTypes(laser, &imperial_shuttle_gun_player_target_types);

    // The first other player who has no passenger yet.
    for (unsigned int i = 0; i < 2; i++) {
        if (i != index && player_manager->entries[i].player && !player_manager->entries[i].player->RS_getPassenger()) {
            RS_joinPlayer(i);
            break;
        }
    }

    RS_aimingStart(*this, TARGET_COMPUTER_GUN);
    RS_targetDisplaySetModelParts(&target_display_switch, index, 1, 6, 7, 8, 9);
    RS_targetDisplaySetPartOfObject(&target_display_switch, index, 1);
    RS_targetDisplaySetGreen(&target_display_switch, index, 1);
    return 1;
}

// Gives the player at the gun of an Imperial shuttle his first values: with PLAYER_RESET_STATE the gun points forward again, and how it turns is set.
void OBJimperialShuttleGunPlayer::RS_resetValues(int flags, int kind)
{
    if (flags & PLAYER_RESET_STATE) {
        Vec3 forward;

        aim.angles.RS_clear();
        forward.RS_set(0.0f, 0.0f, 1.0f);
        RS_directionTurnerStart(&aim.turner, 150.0f, &forward, &forward);
        max_heading = RS_toDegrees(2.25f);
        max_pitch = RS_toDegrees(-1.2166f);
        min_pitch = 50.5f;
        turn_speed = 2.0f;
        main_stick_shares[0] = 0.35f;
        main_stick_shares[1] = 0.55f;
        second_aim.angles.RS_clear();
        RS_directionTurnerStart(&second_aim.turner, 150.0f, &forward, &forward);
        second_max_heading = RS_toDegrees(2.25f);
        second_max_pitch = RS_toDegrees(-1.2166f);
        second_min_pitch = 50.5f;
        second_turn_speed = 2.0f;
        stick_curves[0] = 0;
        stick_curves[1] = 0;
        stick_curves[2] = 0;
        stick_curves[3] = 0;
        has_turned = 1;
    }
    PLAYERcraftImperialShuttleGun::RS_resetValues(flags, kind);
}

// When another player gets on board: the player at this gun learns who that is, whether both have the same kind of craft, and takes the most health
// over from the player whose object he sits on.
void OBJimperialShuttleGunPlayer::RS_joinPlayer(int index)
{
    if (index == PLAYER::player || RS_getPassenger() || RS_getCarrier() || !player_manager->RS_getPlayer(index))
        return;

    RS_attachToCarrier(player_manager->RS_getPlayer(index));
    RS_setOnOtherCraft(type != player_manager->RS_getPlayer(index)->type);
    if (index != 10000)
        RS_getConfig()->health = RS_getCarrier()->RS_getConfig()->health;
}

// Turns the gun of an Imperial shuttle as the player moves his sticks, for one frame.
void OBJimperialShuttleGunPlayer::RS_updateControls(float seconds)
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
    other_x = 0.0f; // the other stick does something else here, see below
    other_y = 0.0f;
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

    OBJimperialShuttleGun &gun = *this;

    gun.RS_setAimPitch(RS_toRadians(aim.angles.u.values[0]));
    RS_setSecondAimAngle(gun, RS_toRadians(aim.angles.u.values[1]));

    // The other stick turns what tag_point moves.
    x = RS_getAxis(AXIS_LOOK_X);
    y = -RS_getAxis(AXIS_LOOK_Y);
    RS_stickCircleToSquare(&x, &y);
    up = y;
    side = x;
    side *= 0.5f;
    up *= 0.5f;
    limit = up < 0.0f ? RS_abs(second_min_pitch) : RS_abs(second_max_pitch);
    heading = -side * second_max_heading;
    pitch = up * limit;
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
    }

    TAGpoint &point = RS_getTagPoint();

    point.RS_setAngles(second_aim.angles);
}

PLAYERcraft *PLAYERcockpitImperialShuttleGun::RS_getCraftConst()
{
    return craft;
}

PLAYERcraft *PLAYERcockpitImperialShuttleGun::RS_getCraft()
{
    return craft;
}

int PLAYERcraftImperialShuttleGun::RS_isOnOtherCraft()
{
    return is_on_other_craft;
}

void PLAYERcraftImperialShuttleGun::RS_setOnOtherCraft(int value)
{
    is_on_other_craft = value;
}

TAGpoint &PLAYERcraftImperialShuttleGun::RS_getTagPoint()
{
    return tag_point;
}

const TAGpoint &PLAYERcraftImperialShuttleGun::RS_getTagPointConst()
{
    return tag_point;
}

PLAYER *PLAYERcamManImperialShuttleGun::RS_getPlayerConst()
{
    return craft;
}

PLAYER *PLAYERcamManImperialShuttleGun::RS_getPlayer()
{
    return craft;
}

void PLAYERcamManImperialShuttleGun::RS_setPlayer(PLAYER *player)
{
    craft = dynamic_cast<PLAYERcraftImperialShuttleGun *>(player);
}

int PLAYERcamManImperialShuttleGun::RS_canChase()
{
    return 0;
}

int PLAYERcamManImperialShuttleGun::RS_canChangeFollowCamera()
{
    return 0;
}

int PLAYERcamManImperialShuttleGun::RS_canUseCockpit()
{
    return 0;
}

PLAYERconfigEntryImperialShuttleGun::PLAYERconfigEntryImperialShuttleGun()
{
    RS_setDefaults();
}

PLAYERconfigEntryImperialShuttleGun::~PLAYERconfigEntryImperialShuttleGun()
{
}

void PLAYERcockpitImperialShuttleGun::RS_delete()
{
    RS_free();
    delete this;
}

int PLAYERcockpitImperialShuttleGun::RS_init(PLAYERcraft *player)
{
    node_names = &imperial_shuttle_gun_cockpit_parts;
    PLAYERcockpit::RS_init(player);
    return 1;
}

void PLAYERcockpitImperialShuttleGun::RS_setCraft(PLAYERcraft *player)
{
    craft = dynamic_cast<PLAYERcraftImperialShuttleGun *>(player);
}

void PLAYERcockpitImperialShuttleGun::RS_reset()
{
    PLAYERcockpit::RS_reset();
}

void PLAYERcockpitImperialShuttleGun::RS_update()
{
    PLAYERcockpit::RS_update();
}

// Draws the cockpit of a gun on the Imperial shuttle, as any other cockpit; but not while its player sits on another player's craft and gets another craft now.
void PLAYERcockpitImperialShuttleGun::RS_draw(int mode)
{
    if (!RS_getCraft()->RS_getCarrier() || !RS_getCraft()->RS_isSwitchingCraft())
        PLAYERcockpit::RS_draw(mode);
}

PLAYERcraftImperialShuttleGun::~PLAYERcraftImperialShuttleGun()
{
}

void PLAYERcraftImperialShuttleGun::RS_createCockpit()
{
    PLAYERcockpitImperialShuttleGun *cockpit = new PLAYERcockpitImperialShuttleGun;

    cockpit->RS_init(this);
    this->cockpit = cockpit;
}

void PLAYERcraftImperialShuttleGun::RS_createCameraManager()
{
    camera_manager = new PLAYERcamManImperialShuttleGun;
    RS_getCameraManager()->RS_init(this);
}

void PLAYERcraftImperialShuttleGun::RS_initControls()
{
    PLAYERcraft::RS_initControls();
    RS_getInput()->button_masks[BUTTON_SECOND_WEAPON] = 0;
    RS_getInput()->axis_indices[AXIS_FIRE] = PAD_AXIS_TRIGGER_LEFT;
    RS_getInput()->axis_indices[AXIS_OTHER_FIRE] = PAD_AXIS_TRIGGER_RIGHT;
}

void PLAYERcraftImperialShuttleGun::RS_updateSpecialControls(float)
{
}

void PLAYERcraftImperialShuttleGun::RS_updateSpeedFactors(float)
{
}

void PLAYERcraftImperialShuttleGun::RS_updateAutopilot(float)
{
}

void PLAYERcraftImperialShuttleGun::RS_updateWantedSpeed(float)
{
}

PLAYERcamManImperialShuttleGun::PLAYERcamManImperialShuttleGun()
{
}

PLAYERcamManImperialShuttleGun::~PLAYERcamManImperialShuttleGun()
{
}

// The view from the gun is the only one.
void PLAYERcamManImperialShuttleGun::RS_init(PLAYER *player)
{
    PLAYERcameraManager::RS_init(player);
    last_active_kind = PLAYER_CAMERA_COCKPIT;
}

void PLAYERcamManImperialShuttleGun::RS_createTargetFinder()
{
    can_chase = 0;
}

float PLAYERcamManImperialShuttleGun::RS_getSpeedFactor()
{
    RS_getPlayer()->RS_getSpeedFactor();
}

float PLAYERcamManImperialShuttleGun::RS_playerGetDistance()
{
    return distance;
}

// A player at a gun only has the view from the gun, whatever kind is asked for.
void PLAYERcamManImperialShuttleGun::RS_startCamera(int, float, int)
{
    RS_changeCamera(PLAYER_CAMERA_COCKPIT, 0.0f);
}

OBJimperialShuttleGunPlayer *OBJimperialShuttleGunPlayer::RS_create(int object_type)
{
    return new OBJimperialShuttleGunPlayer(object_type);
}

void OBJimperialShuttleGunPlayer::RS_delete()
{
    static_cast<PLAYER *>(this)->RS_free();
    OBJimperialShuttleGun::RS_free();
    RS_freeModel();
    if (laser)
        delete laser;
    delete this;
}

// Updates the player at the gun of an Imperial shuttle for one frame: the gun itself, the player, then his aiming, which starts from
// the gun's model.
void OBJimperialShuttleGunPlayer::RS_update()
{
    PLAYERaiming &aiming = *this;

    OBJimperialShuttleGun::RS_update();
    RS_updatePlayer(frame_seconds);
    aiming.RS_setOrigin(model_handle, 0);
    RS_aimingUpdate(aiming);
}

void OBJimperialShuttleGunPlayer::RS_applyVelocity()
{
    RS_moveByVelocity(1, frame_seconds);
}

int OBJimperialShuttleGunPlayer::RS_handleMessage(Message *message)
{
    RS_playerHandleMessage(message, 0, 0);
}

void OBJimperialShuttleGunPlayer::RS_draw(int)
{
}

void OBJimperialShuttleGunPlayer::RS_playWeaponSound(int weapon, void *sound_object, int)
{
    if (weapon == 0)
        RS_eventPlayAtPlace(sound_object, "player_imperial_shuttle_laser_int");
}

void OBJimperialShuttleGunPlayer::RS_setSoundOn(int is_on)
{
    if (is_on)
        RS_eventTurnOnAtObject(*this, "player_shuttle_gunport_engine");
    else
        RS_eventTurnOffAtObject(*this, "player_shuttle_gunport_engine");
}
