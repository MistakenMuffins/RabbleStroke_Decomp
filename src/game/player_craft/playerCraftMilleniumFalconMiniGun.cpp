// The classes PLAYERconfigEntryMilleniumFalconMiniGun, PLAYERcockpitMilleniumFalconMiniGun, PLAYERcraftMilleniumFalconMiniGun,
// PLAYERcamManMilleniumFalconMiniGun and OBJmilleniumFalconMiniGunPlayer.

class type_info;
#pragma implementation "PLAYERconfigEntryMilleniumFalconMiniGun"
#pragma implementation "PLAYERcockpitMilleniumFalconMiniGun"
#pragma implementation "PLAYERcraftMilleniumFalconMiniGun"
#pragma implementation "PLAYERcamManMilleniumFalconMiniGun"
#pragma implementation "OBJmilleniumFalconMiniGunPlayer"

#include "audio/events.h"
#include "camera/camera.h"
#include "camera/player_camera.h"
#include "globals.h"
#include "graphics/view.h"
#include "objects/object.h"
#include "player/player.h"
#include "player/player_config.h"
#include "player_craft/cockpit.h"
#include "player_craft/player_gun.h"

extern const WPNPlayerLaser::LevelDamages falcon_mini_gun_player_laser_level_damages; // the same for every craft
extern const WPNPlayerLaser::PARABase *const falcon_mini_gun_player_laser_levels[4]; // all four are the settings below
extern const int falcon_mini_gun_player_target_types;

// Sets every value of the settings of the small gun of the Millennium Falcon: first the general defaults of all craft, then its name and its own
// numbers. At the end it reads what the registry has for it.
void PLAYERconfigEntryMilleniumFalconMiniGun::RS_setDefaults()
{
    PLAYERconfigEntryCraft::RS_setDefaults();

    RS_gsysStrncpy(name, "falconMiniGun", sizeof(name));
    name[sizeof(name) - 1] = 0;

    min_speed = speed_scale * RS_units(12.0f);
    idle_speed = speed_scale * RS_units(16.0f);
    max_speed = speed_scale * RS_units(25.0f);
    accel = max_speed / 3.0f;
    max_accel = accel / 3.0f;
    brake_rate = -max_speed / 3.0f;
    max_brake_rate = brake_rate * 0.125f;
    idle_accel = -brake_rate;
    yaw_speed = 32.0f;
    pitch_speed = 30.4f;
    min_pitch = -360.0f;
    max_pitch = 360.0f;
    roll_speed = 32.0f;
    min_roll = -55.0f;
    max_roll = 55.0f;
    agility = 1.6f;
    roll_agility = 1.8f;
    has_droid = 0;
    health = 5000.0f;
    track_count = 1;
    cam_dist = 50.0f;
    look_around_pitch_min = -40.0f;
    look_around_pitch_max = 15.0f;
    look_around_turn_min = -110.0f;
    look_around_turn_max = 110.0f;
    unk_a4 = unk_a0 = 100.0f;
    keeps_to_ground = 0;

    RS_loadSettings();
}

// The player at the small gun of the Falcon also fires with the triggers. B is his special button, and he has no second weapon and cannot look
// around. His main stick is smoothed.
void PLAYERcraftMilleniumFalconMiniGun::RS_initControls()
{
    PLAYERcraft::RS_initControls();
    RS_getInput()->axis_indices[AXIS_LOOK_Y] = INPUT_NO_AXIS;
    RS_getInput()->axis_indices[AXIS_LOOK_X] = INPUT_NO_AXIS;
    RS_getInput()->button_masks[BUTTON_SECOND_WEAPON] = 0;
    RS_getInput()->axis_indices[AXIS_FIRE] = PAD_AXIS_TRIGGER_LEFT;
    RS_getInput()->axis_indices[AXIS_OTHER_FIRE] = PAD_AXIS_TRIGGER_RIGHT;
    RS_getInput()->button_masks[BUTTON_SPECIAL] = PAD_BUTTON_B;
    RS_getInput()->RS_setIsAxisSmooth(AXIS_STICK_Y, 1);
    RS_getInput()->RS_setIsAxisSmooth(AXIS_STICK_X, 1);
    RS_getInput()->smoothing_time = 0.1f;
}

// A gun on another craft moves with the place that its player sits at; one that stands on the ground stays there.
void PLAYERcraftMilleniumFalconMiniGun::RS_updateMovement(float)
{
    if (RS_getCarrier() && RS_tagPointIsValid(&RS_getCarrier()->RS_getPassengerPoint()) && RS_isOnOtherCraft()) {
        RS_tagPointUpdate(&RS_getCarrier()->RS_getPassengerPoint(), 0.0f, 0);
        RS_getObject()->RS_changeTransform() = RS_getCarrier()->RS_getPassengerPoint().RS_getTransform();
    } else {
        RS_setVelocity(zero_vector);
    }
}

// Behind the craft, looking at a place in front of it.
void PLAYERcamManMilleniumFalconMiniGun::RS_initFollowCamera(CAMERAfollow *camera)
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
void PLAYERcamManMilleniumFalconMiniGun::RS_initFollowCloseCamera(CAMERAfollow *camera)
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

void PLAYERcamManMilleniumFalconMiniGun::RS_initFollowFarCamera(CAMERAfollow *camera)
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

void PLAYERcamManMilleniumFalconMiniGun::RS_initCockpitCamera(CAMERAfollow *camera_base)
{
    PLAYERcamera *camera = static_cast<PLAYERcamera *>(camera_base);
    Vec3 camera_offset = (Vec3)VEC3(0.0f, 0.0f, 0.0f);
    Vec3 target_offset = (Vec3)VEC3(0.0f, 0.0f, 0.0f);
    TAGpoint part;

    part.RS_setTarget(object_handle, 3, camera_offset);
    camera->RS_setController(part);
    camera->follow_distance = 0.0f;
    part.RS_setTarget(object_handle, 0, target_offset);
    camera->RS_setTarget(part);
    camera->player_flags &= ~PLAYER_CAMERA_SETS_TARGET_ANGLES;
}

OBJmilleniumFalconMiniGunPlayer::OBJmilleniumFalconMiniGunPlayer(int object_type) : PLAYERcraftMilleniumFalconMiniGun(this), PLAYERaiming(this), OBJmilleniumFalconMiniGun(object_type)
{
}

// Sets up a player at the small gun of the Falcon: the gun, the player, its laser, and then the aiming. See OBJxWingPlayer::RS_initCraft for the ships.
int OBJmilleniumFalconMiniGunPlayer::RS_initCraft(int index)
{
    static const WPNPlayerLaser::PARABase laser_settings(&falcon_mini_gun_player_laser_level_damages, 750.0f, 6000.0f, 50.0f, 1.0f, 2000.0f, 3.62f,
                                                         0.03f, 0.06f, 1.0f, 2.5f, 0.1f, 0.95f);
    R3Object &ship = *this;

    OBJmilleniumFalconMiniGun::RS_init();
    RS_setUpPlayer(index);
    ship.tree_item = RS_collideAddObject(&ship);
    RS_objectFindRooms(&ship);

    laser = new WPNPlayerLaser(ship, -1, -1, 0);
    RS_ownerSetWeaponSlot(this, 0, laser, 0);
    RS_playerLaserSetLevelSettings(laser, 0, falcon_mini_gun_player_laser_levels);
    RS_playerLaserSetTargetTypes(laser, &falcon_mini_gun_player_target_types);

    RS_aimingStart(*this, TARGET_COMPUTER_CRAFT);
    if (index != 0 && player_manager->RS_getPlayer(index - 1))
        RS_joinPlayer(index - 1);
    return 1;
}

// Gives the player at the small gun of the Falcon his first values: with PLAYER_RESET_STATE the gun points forward again, and how it turns is set.
void OBJmilleniumFalconMiniGunPlayer::RS_resetValues(int flags, int kind)
{
    if (flags & PLAYER_RESET_STATE) {
        Vec3 forward;

        aim.angles.RS_clear();
        forward.RS_set(0.0f, 0.0f, 1.0f);
        RS_directionTurnerStart(&aim.turner, 150.0f, &forward, &forward);
        max_heading = 90.0f;
        max_pitch = RS_toDegrees(0.05f);
        min_pitch = RS_toDegrees(0.6f);
        heading_speed = 2.0f;
        pitch_speed = 3.0f;
        main_stick_shares[0] = 1.0f;
        main_stick_shares[1] = 1.0f;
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

// The gun is on the craft of another player: it moves with him from now on, unless he sits on another craft already or somebody sits on him.
void OBJmilleniumFalconMiniGunPlayer::RS_joinPlayer(int index)
{
    PLAYERcraftMilleniumFalconMiniGun *player = this;

    if (index != player->player && !player->RS_getPassenger() && !player->RS_getCarrier() && player_manager->entries[index].player) {
        player->RS_attachToCarrier(player_manager->entries[index].player);
        player->RS_setOnOtherCraft(player->type != player_manager->entries[index].player->type);
    }
}

// Turns the small gun of the Falcon as the player moves his main stick, for one frame.
void OBJmilleniumFalconMiniGunPlayer::RS_updateControls(float seconds)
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
    RS_stickCorrectOctagon(&x, &y);
    other_x = RS_getAxis(AXIS_LOOK_X);
    other_y = -RS_getAxis(AXIS_LOOK_Y);
    other_y = 0.0f; // the other stick is read, but does not count: both of its values are 0 below
    x = RS_responseCurve(stick_curves[0], x, 0.0f, main_stick_shares[0], 1);
    y = RS_responseCurve(stick_curves[1], y, 0.0f, main_stick_shares[1], 1);
    other_x = RS_responseCurve(stick_curves[2], 0.0f, 0.0f, 1.0f, 1);
    other_y = RS_responseCurve(stick_curves[3], other_y, 0.0f, 1.0f, 1);

    float up = (1.0f - main_stick_shares[1]) * other_y;
    float side = (1.0f - main_stick_shares[0]) * other_x;

    up += y;
    side += x;

    float limit = up < 0.0f ? RS_abs(min_pitch) : RS_abs(max_pitch);
    float heading = -side * max_heading;
    float pitch = up * limit;
    float left = -pitch - aim.angles.u.values[0];
    float heading_left = heading - aim.angles.u.values[1];

    left *= pitch_speed;
    heading_left *= heading_speed;

    // From here on, left is the whole angle that is left to turn, and then the speed.
    left = RS_sqrt(left * left + heading_left * heading_left);
    if (left >= 0.2f) {
        if (left < falcon_mini_gun_min_turn_speed)
            left = falcon_mini_gun_min_turn_speed;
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

    float angle = aim.angles.u.values[1];

    if (angle < 0.0f)
        angle += 360.0f;

    OBJmilleniumFalconMiniGun &gun = *this;

    gun.RS_setAimPitch(RS_toRadians(-aim.angles.u.values[0]));
    RS_setSecondAimAngle(gun, RS_toRadians(angle));
}

// What he changes to: the type that he had before, or the first one on foot if there is none.
inline int RS_typeAfterGun(int type)
{
    if (type == PLAYER::PLAYER_TYPE_COUNT)
        return PLAYER::PLAYER_TYPE_LUKE_SNOW_SPEEDER;
    return type;
}

// The player at the small gun of the Falcon has no health left: he falls (PLAYER_FALLS), unless he is destroyed already or in a camera shot, and then
// he changes to something else.
void OBJmilleniumFalconMiniGunPlayer::RS_die(Message *, int)
{
    PLAYER *player = this;

    if (RS_playerStateGet(&player->player_state) != PLAYER_IS_DESTROYED && RS_playerStateGet(&player->player_state) != PLAYER_IN_SHOT) {
        RS_playerStateSet(&player->player_state, PLAYER_FALLS);
        player->RS_setDamageState(DAMAGE_DESTROYED_AT_ONCE);

        PLAYERinfo &info = player_manager->entries[player->player];
        info.next_type = RS_typeAfterGun(info.last_type);
    }
}

PLAYERcraft *PLAYERcockpitMilleniumFalconMiniGun::RS_getCraftConst()
{
    return craft;
}

PLAYERcraft *PLAYERcockpitMilleniumFalconMiniGun::RS_getCraft()
{
    return craft;
}

int PLAYERcraftMilleniumFalconMiniGun::RS_isOnOtherCraft()
{
    return is_on_other_craft;
}

void PLAYERcraftMilleniumFalconMiniGun::RS_setOnOtherCraft(int value)
{
    is_on_other_craft = value;
}

PLAYER *PLAYERcamManMilleniumFalconMiniGun::RS_getPlayerConst()
{
    return craft;
}

PLAYER *PLAYERcamManMilleniumFalconMiniGun::RS_getPlayer()
{
    return craft;
}

void PLAYERcamManMilleniumFalconMiniGun::RS_setPlayer(PLAYER *player)
{
    craft = dynamic_cast<PLAYERcraftMilleniumFalconMiniGun *>(player);
}

int PLAYERcamManMilleniumFalconMiniGun::RS_canChase()
{
    return 0;
}

int PLAYERcamManMilleniumFalconMiniGun::RS_canChangeFollowCamera()
{
    return 0;
}

int PLAYERcamManMilleniumFalconMiniGun::RS_canUseCockpit()
{
    return 0;
}

PLAYERconfigEntryMilleniumFalconMiniGun::PLAYERconfigEntryMilleniumFalconMiniGun()
{
    RS_setDefaults();
}

PLAYERconfigEntryMilleniumFalconMiniGun::~PLAYERconfigEntryMilleniumFalconMiniGun()
{
}

void PLAYERcockpitMilleniumFalconMiniGun::RS_delete()
{
    RS_free();
    delete this;
}

int PLAYERcockpitMilleniumFalconMiniGun::RS_init(PLAYERcraft *player)
{
    PLAYERcockpit::RS_init(player);
    return 1;
}

void PLAYERcockpitMilleniumFalconMiniGun::RS_setCraft(PLAYERcraft *player)
{
    craft = dynamic_cast<PLAYERcraftMilleniumFalconMiniGun *>(player);
}

void PLAYERcockpitMilleniumFalconMiniGun::RS_reset()
{
    PLAYERcockpit::RS_reset();
}

void PLAYERcockpitMilleniumFalconMiniGun::RS_update()
{
    PLAYERcockpit::RS_update();
}

PLAYERcraftMilleniumFalconMiniGun::~PLAYERcraftMilleniumFalconMiniGun()
{
}

void PLAYERcraftMilleniumFalconMiniGun::RS_createCockpit()
{
    PLAYERcockpitMilleniumFalconMiniGun *cockpit = new PLAYERcockpitMilleniumFalconMiniGun;

    cockpit->RS_init(this);
    this->cockpit = cockpit;
}

void PLAYERcraftMilleniumFalconMiniGun::RS_createCameraManager()
{
    camera_manager = new PLAYERcamManMilleniumFalconMiniGun;
    RS_getCameraManager()->RS_init(this);
}

// Gives a player at a gun his first values. The gun is not of the other type when he was made now.
void PLAYERcraftMilleniumFalconMiniGun::RS_resetValues(int flags, int kind)
{
    PLAYERcraft::RS_resetValues(flags, kind);
    if (kind == PLAYER_RESET_FIRST)
        RS_setOnOtherCraft(0);
}

void PLAYERcraftMilleniumFalconMiniGun::RS_updateSpecialControls(float)
{
}

void PLAYERcraftMilleniumFalconMiniGun::RS_updateSpeedFactors(float)
{
}

void PLAYERcraftMilleniumFalconMiniGun::RS_updateAutopilot(float)
{
}

void PLAYERcraftMilleniumFalconMiniGun::RS_updateWantedSpeed(float)
{
}

PLAYERcamManMilleniumFalconMiniGun::PLAYERcamManMilleniumFalconMiniGun()
{
}

PLAYERcamManMilleniumFalconMiniGun::~PLAYERcamManMilleniumFalconMiniGun()
{
}

// The view from the gun is the only one.
void PLAYERcamManMilleniumFalconMiniGun::RS_init(PLAYER *player)
{
    PLAYERcameraManager::RS_init(player);
    last_active_kind = PLAYER_CAMERA_COCKPIT;
}

void PLAYERcamManMilleniumFalconMiniGun::RS_createTargetFinder()
{
    can_chase = 0;
}

float PLAYERcamManMilleniumFalconMiniGun::RS_getSpeedFactor()
{
    RS_getPlayer()->RS_getSpeedFactor();
}

float PLAYERcamManMilleniumFalconMiniGun::RS_playerGetDistance()
{
    return distance;
}

// A player at a gun only has the view from the gun, whatever kind is asked for.
void PLAYERcamManMilleniumFalconMiniGun::RS_startCamera(int, float, int)
{
    RS_changeCamera(PLAYER_CAMERA_COCKPIT, 0.0f);
}

OBJmilleniumFalconMiniGunPlayer *OBJmilleniumFalconMiniGunPlayer::RS_create(int object_type)
{
    return new OBJmilleniumFalconMiniGunPlayer(object_type);
}

void OBJmilleniumFalconMiniGunPlayer::RS_delete()
{
    static_cast<PLAYER *>(this)->RS_free();
    OBJmilleniumFalconMiniGun::RS_free();
    RS_freeModel();
    if (laser)
        delete laser;
    delete this;
}

void OBJmilleniumFalconMiniGunPlayer::RS_updateDeath(float)
{
}

// Updates the player at the gun of an Imperial shuttle for one frame: the gun itself, the player, then his aiming, which starts from the gun's model.
void OBJmilleniumFalconMiniGunPlayer::RS_update()
{
    PLAYERaiming &aiming = *this;

    OBJmilleniumFalconMiniGun::RS_update();
    RS_updatePlayer(frame_seconds);
    aiming.RS_setOrigin(model_handle, 0);
    RS_aimingUpdate(aiming);
}

void OBJmilleniumFalconMiniGunPlayer::RS_applyVelocity()
{
    RS_moveByVelocity(1, frame_seconds);
}

int OBJmilleniumFalconMiniGunPlayer::RS_handleMessage(Message *message)
{
    RS_playerHandleMessage(message, 0, 0);
}

// Draws the gun that a player sits at, only in his own view.
void OBJmilleniumFalconMiniGunPlayer::RS_draw(int mode)
{
    if (current_view_number == PLAYER::player) {
        R3Object &gun = *this;

        RS_objectDrawModel(gun, mode, gun.model_handle);
    }
}

void OBJmilleniumFalconMiniGunPlayer::RS_playWeaponSound(int weapon, void *sound_object, int)
{
    if (weapon == 0)
        RS_eventPlayAtPlace(sound_object, "hoth_tripod_laser_fire");
}
