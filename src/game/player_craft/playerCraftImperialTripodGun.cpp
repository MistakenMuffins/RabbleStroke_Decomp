// The classes PLAYERconfigEntryImperialTripodGun, PLAYERcockpitImperialTripodGun, PLAYERcraftImperialTripodGun, PLAYERcamManImperialTripodGun and
// OBJimperialTripodGunPlayer.

class type_info;
#pragma implementation "PLAYERconfigEntryImperialTripodGun"
#pragma implementation "PLAYERcockpitImperialTripodGun"
#pragma implementation "PLAYERcraftImperialTripodGun"
#pragma implementation "PLAYERcamManImperialTripodGun"
#pragma implementation "OBJimperialTripodGunPlayer"

#include "audio/events.h"
#include "camera/camera.h"
#include "camera/player_camera.h"
#include "globals.h"
#include "graphics/view.h"
#include "objects/object.h"
#include "player/mml_misc.h"
#include "player/player.h"
#include "player/player_config.h"
#include "player_craft/cockpit.h"
#include "player_craft/player_gun.h"

extern const WPNPlayerLaser::LevelDamages tripod_gun_player_laser_level_damages; // the same for every craft
extern const WPNPlayerLaser::PARABase *const tripod_gun_player_laser_levels[4]; // all four are the settings below
extern const int tripod_gun_player_target_types;

// Sets every value of the settings of the Imperial tripod gun: first the general defaults of all craft, then its name and its own
// numbers. At the end it reads what the registry has for it.
void PLAYERconfigEntryImperialTripodGun::RS_setDefaults()
{
    PLAYERconfigEntryCraft::RS_setDefaults();

    RS_gsysStrncpy(name, "impTripodGun", sizeof(name));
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
    health = 360.0f;
    track_count = 1;
    cam_dist = 50.0f;
    look_around_pitch_min = -40.0f;
    look_around_pitch_max = 15.0f;
    look_around_turn_min = -110.0f;
    look_around_turn_max = 110.0f;
    unk_a4 = unk_a0 = 100.0f;
    keeps_to_ground = 1;

    RS_loadSettings();
}

// A gun on another craft moves with the place that its player sits at; one that stands on the ground stays there.
void PLAYERcraftImperialTripodGun::RS_updateMovement(float)
{
    if (RS_getCarrier() && RS_tagPointIsValid(&RS_getCarrier()->RS_getPassengerPoint()) && RS_isOnOtherCraft()) {
        RS_tagPointUpdate(&RS_getCarrier()->RS_getPassengerPoint(), 0.0f, 0);
        RS_getObject()->RS_changeTransform() = RS_getCarrier()->RS_getPassengerPoint().RS_getTransform();
    } else {
        RS_setVelocity(zero_vector);
    }
}

// Behind the craft, looking at a place in front of it.
void PLAYERcamManImperialTripodGun::RS_initFollowCamera(CAMERAfollow *camera)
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
void PLAYERcamManImperialTripodGun::RS_initFollowCloseCamera(CAMERAfollow *camera)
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

void PLAYERcamManImperialTripodGun::RS_initFollowFarCamera(CAMERAfollow *camera)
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

// Sets up a camera from the player it follows, with two parts placed without an offset. All managers of guns do it like this, but the first part differs, and only that
// of the AT-AT's gun leaves one of the camera's flags as it is.
void PLAYERcamManImperialTripodGun::RS_initCockpitCamera(CAMERAfollow *camera_base)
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

// Sets up a player at the gun of an Imperial tripod: the gun, the player, its laser, and then the aiming. See OBJxWingPlayer::RS_initCraft for the ships.
int OBJimperialTripodGunPlayer::RS_initCraft(int index)
{
    static const WPNPlayerLaser::PARASalvo laser_settings(&tripod_gun_player_laser_level_damages, 750.0f, 6000.0f, 50.0f, 1.0f, 2000.0f, 3.62f,
                                                          0.1f, 0.15f, 1, 0.1f, 1.0f, 2.5f, 0.1f, 0.95f);
    R3Object &ship = *this;

    OBJimperialTripodGun::RS_init();
    RS_setUpPlayer(index);
    ship.tree_item = RS_collideAddObject(&ship);
    RS_objectFindRooms(&ship);

    laser = new WPNPlayerLaser(ship, -1, -1, 0);
    RS_ownerSetWeaponSlot(this, 0, laser, 0);
    RS_playerLaserSetLevelSettings(laser, 0, tripod_gun_player_laser_levels);
    RS_playerLaserSetTargetTypes(laser, &tripod_gun_player_target_types);

    RS_aimingStart(*this, TARGET_COMPUTER_GUN);
    if (index != 0 && player_manager->RS_getPlayer(index - 1))
        RS_joinPlayer(index - 1);

    R3Object &object = *this;

    if (!RS_objectHasType(&object, GRP_TARGET_CLASS_REBEL_TROOPER))
        RS_objectAddType(&object, GRP_TARGET_CLASS_REBEL_TROOPER);
    if (!RS_objectHasType(&object, GRP_TARGET_CLASS_REBEL_GROUND_UNIT))
        RS_objectAddType(&object, GRP_TARGET_CLASS_REBEL_GROUND_UNIT);
    return 1;
}

// Gives the player at the tripod gun his first values: with PLAYER_RESET_STATE the gun points forward again, and how it turns is set.
void OBJimperialTripodGunPlayer::RS_resetValues(int flags, int kind)
{
    if (flags & PLAYER_RESET_STATE) {
        Vec3 forward;

        aim.angles.RS_clear();
        forward.RS_set(0.0f, 0.0f, 1.0f);
        RS_directionTurnerStart(&aim.turner, 150.0f, &forward, &forward);
        max_heading = RS_toDegrees(3.0f);
        max_pitch = RS_toDegrees(-1.2166f) * 2.0f;
        min_pitch = 101.0f;
        turn_speed = 2.0f;
        main_stick_shares[0] = 0.75f;
        main_stick_shares[1] = 0.75f;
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
void OBJimperialTripodGunPlayer::RS_joinPlayer(int index)
{
    PLAYERcraftImperialTripodGun *player = this;

    if (index != player->player && !player->RS_getPassenger() && !player->RS_getCarrier() && player_manager->entries[index].player) {
        player->RS_attachToCarrier(player_manager->entries[index].player);
        player->RS_setOnOtherCraft(player->type != player_manager->entries[index].player->type);
    }
}

// Turns the tripod gun as the player moves his sticks, for one frame.
void OBJimperialTripodGunPlayer::RS_updateControls(float seconds)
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
        if (left < 0.5f)
            left = 0.5f;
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

    OBJimperialTripodGun &gun = *this;

    gun.RS_setAimPitch(RS_toRadians(-aim.angles.u.values[0]));
    RS_setSecondAimAngle(gun, RS_toRadians(-aim.angles.u.values[1]));
}

PLAYERcraft *PLAYERcockpitImperialTripodGun::RS_getCraftConst()
{
    return craft;
}

PLAYERcraft *PLAYERcockpitImperialTripodGun::RS_getCraft()
{
    return craft;
}

int PLAYERcraftImperialTripodGun::RS_isOnOtherCraft()
{
    return is_on_other_craft;
}

void PLAYERcraftImperialTripodGun::RS_setOnOtherCraft(int value)
{
    is_on_other_craft = value;
}

PLAYER *PLAYERcamManImperialTripodGun::RS_getPlayerConst()
{
    return craft;
}

PLAYER *PLAYERcamManImperialTripodGun::RS_getPlayer()
{
    return craft;
}

void PLAYERcamManImperialTripodGun::RS_setPlayer(PLAYER *player)
{
    craft = dynamic_cast<PLAYERcraftImperialTripodGun *>(player);
}

int PLAYERcamManImperialTripodGun::RS_canChase()
{
    return 0;
}

int PLAYERcamManImperialTripodGun::RS_canChangeFollowCamera()
{
    return 0;
}

int PLAYERcamManImperialTripodGun::RS_canUseCockpit()
{
    return 0;
}

int WPNPlayerLaser::PARASalvo::RS_isSalvo()
{
    return 1;
}

PLAYERconfigEntryImperialTripodGun::PLAYERconfigEntryImperialTripodGun()
{
    RS_setDefaults();
}

PLAYERconfigEntryImperialTripodGun::~PLAYERconfigEntryImperialTripodGun()
{
}

void PLAYERcockpitImperialTripodGun::RS_delete()
{
    RS_free();
    delete this;
}

int PLAYERcockpitImperialTripodGun::RS_init(PLAYERcraft *player)
{
    PLAYERcockpit::RS_init(player);
    return 1;
}

void PLAYERcockpitImperialTripodGun::RS_setCraft(PLAYERcraft *player)
{
    craft = dynamic_cast<PLAYERcraftImperialTripodGun *>(player);
}

void PLAYERcockpitImperialTripodGun::RS_reset()
{
    PLAYERcockpit::RS_reset();
}

void PLAYERcockpitImperialTripodGun::RS_update()
{
    PLAYERcockpit::RS_update();
}

PLAYERcraftImperialTripodGun::~PLAYERcraftImperialTripodGun()
{
}

void PLAYERcraftImperialTripodGun::RS_createCockpit()
{
    PLAYERcockpitImperialTripodGun *cockpit = new PLAYERcockpitImperialTripodGun;

    cockpit->RS_init(this);
    this->cockpit = cockpit;
}

void PLAYERcraftImperialTripodGun::RS_createCameraManager()
{
    camera_manager = new PLAYERcamManImperialTripodGun;
    RS_getCameraManager()->RS_init(this);
}

// The player at the gun of an Imperial tripod also fires with the triggers. B is his special button, and he has no second weapon.
void PLAYERcraftImperialTripodGun::RS_initControls()
{
    PLAYERcraft::RS_initControls();
    RS_getInput()->button_masks[BUTTON_SECOND_WEAPON] = 0;
    RS_getInput()->axis_indices[AXIS_FIRE] = PAD_AXIS_TRIGGER_LEFT;
    RS_getInput()->axis_indices[AXIS_OTHER_FIRE] = PAD_AXIS_TRIGGER_RIGHT;
    RS_getInput()->button_masks[BUTTON_SPECIAL] = PAD_BUTTON_B;
}

// Gives a player at a gun his first values. The gun is not of the other type when he was made now.
void PLAYERcraftImperialTripodGun::RS_resetValues(int flags, int kind)
{
    PLAYERcraft::RS_resetValues(flags, kind);
    if (kind == PLAYER_RESET_FIRST)
        RS_setOnOtherCraft(0);
}

void PLAYERcraftImperialTripodGun::RS_updateSpecialControls(float)
{
}

void PLAYERcraftImperialTripodGun::RS_updateSpeedFactors(float)
{
}

void PLAYERcraftImperialTripodGun::RS_updateAutopilot(float)
{
}

void PLAYERcraftImperialTripodGun::RS_updateWantedSpeed(float)
{
}

PLAYERcamManImperialTripodGun::PLAYERcamManImperialTripodGun()
{
}

PLAYERcamManImperialTripodGun::~PLAYERcamManImperialTripodGun()
{
}

// The view from the gun is the only one.
void PLAYERcamManImperialTripodGun::RS_init(PLAYER *player)
{
    PLAYERcameraManager::RS_init(player);
    last_active_kind = PLAYER_CAMERA_COCKPIT;
}

void PLAYERcamManImperialTripodGun::RS_createTargetFinder()
{
    can_chase = 0;
}

float PLAYERcamManImperialTripodGun::RS_getSpeedFactor()
{
    RS_getPlayer()->RS_getSpeedFactor();
}

float PLAYERcamManImperialTripodGun::RS_playerGetDistance()
{
    return distance;
}

// A player at a gun only has the view from the gun, whatever kind is asked for.
void PLAYERcamManImperialTripodGun::RS_startCamera(int, float, int)
{
    RS_changeCamera(PLAYER_CAMERA_COCKPIT, 0.0f);
}

// The player's own fields of a tripod gun get their first values.
void OBJimperialTripodGunPlayer::RS_initGun()
{
    laser = 0;
    unk_a58 = 0;
    stick_curves[0] = 0;
    stick_curves[1] = 0;
    stick_curves[2] = 0;
    stick_curves[3] = 0;
    aim.angles.RS_clear();
    max_heading = 0.0f;
    max_pitch = 0.0f;
    min_pitch = 0.0f;
    turn_speed = 0.0f;
    main_stick_shares[0] = 0.0f;
    main_stick_shares[1] = 0.0f;
    has_turned = 1;
}

OBJimperialTripodGunPlayer *OBJimperialTripodGunPlayer::RS_create(int object_type)
{
    return new OBJimperialTripodGunPlayer(object_type);
}

void OBJimperialTripodGunPlayer::RS_delete()
{
    static_cast<PLAYER *>(this)->RS_free();
    OBJimperialTripodGun::RS_free();
    RS_freeModel();
    if (laser)
        delete laser;
    delete this;
}

// Updates the player at the gun of an Imperial tripod for one frame: the gun itself, the player, then his aiming, which starts from the gun's model.
void OBJimperialTripodGunPlayer::RS_update()
{
    PLAYERaiming &aiming = *this;

    RS_getPlayTime();
    OBJimperialTripodGun::RS_update();
    RS_updatePlayer(frame_seconds);
    aiming.RS_setOrigin(model_handle, 0);
    RS_aimingUpdate(aiming);
}

void OBJimperialTripodGunPlayer::RS_applyVelocity()
{
    RS_moveByVelocity(1, frame_seconds);
}

// The player at the gun of an Imperial tripod has no health left: he falls (PLAYER_FALLS), unless he is destroyed already or in a camera shot.
void OBJimperialTripodGunPlayer::RS_die(Message *, int)
{
    if (RS_playerStateGet(&player_state) != PLAYER_IS_DESTROYED && RS_playerStateGet(&player_state) != PLAYER_IN_SHOT) {
        RS_playerStateSet(&player_state, PLAYER_FALLS);
        RS_setDamageState(DAMAGE_DESTROYED_AT_ONCE);
    }
}

void OBJimperialTripodGunPlayer::RS_updateDeath(float)
{
}

int OBJimperialTripodGunPlayer::RS_handleMessage(Message *message)
{
    RS_playerHandleMessage(message, 0, 0);
}

// Draws the gun that a player sits at, only in his own view.
void OBJimperialTripodGunPlayer::RS_draw(int mode)
{
    if (current_view_number == PLAYER::player) {
        R3Object &gun = *this;

        RS_objectDrawModel(gun, mode, gun.model_handle);
    }
}

// The gun of a player on an Imperial tripod is destroyed: starts the effect of its explosion. Returns 1.
int OBJimperialTripodGunPlayer::RS_destroyed(Message *message)
{
    R3Object &gun = *this;

    RS_eventPlayFromHitAtObject(&gun, message, "hoth_tripod_laser_xplo");
    return 1;
}

void OBJimperialTripodGunPlayer::RS_playWeaponSound(int weapon, void *sound_object, int)
{
    RS_eventPlayAtPlace(sound_object, "hoth_tripod_laser_fire");
}
