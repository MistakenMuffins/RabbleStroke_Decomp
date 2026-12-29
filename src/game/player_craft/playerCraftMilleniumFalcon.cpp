// The classes OBJmilleniumFalconPlayer, PLAYERconfigEntryMilleniumFalcon, PLAYERcockpitMilleniumFalcon, PLAYERcraftMilleniumFalcon, PLAYERcameraFollowFalcon
// and more.

class type_info;
#pragma implementation "OBJmilleniumFalconPlayer"
#pragma implementation "PLAYERconfigEntryMilleniumFalcon"
#pragma implementation "PLAYERcockpitMilleniumFalcon"
#pragma implementation "PLAYERcraftMilleniumFalcon"
#pragma implementation "PLAYERcameraFollowFalcon"
#pragma implementation "PLAYERcamManMilleniumFalcon"
#pragma implementation "OBJmilleniumFalconSmallPlayer"

#include "ai/homing.h"
#include "audio/events.h"
#include "camera/camera.h"
#include "camera/camera_follow_actor.h"
#include "camera/player_camera.h"
#include "globals.h"
#include "graphics/view.h"
#include "hud/hud.h"
#include "math/angle.h"
#include "math_asm.h"
#include "models/model.h"
#include "objects/object.h"
#include "objects/object_table.h"
#include "physics/physics.h"
#include "player/mml_misc.h"
#include "player/player.h"
#include "player/player_config.h"
#include "player_craft/cockpit.h"
#include "player_craft/craft_config.h"
#include "player_craft/gun_handler.h"

extern const WPNPlayerLaser::LevelDamages falcon_player_laser_damages; // the same for every craft
extern const WPNPlayerLaser::PARABase *const falcon_player_laser_levels[4]; // all four are the settings below
extern const RocketParams falcon_player_rocket_params;
extern const int falcon_player_target_types;
extern const NodeNames falcon_cockpit_parts;

// Sets every value of the settings of the Millennium Falcon: first the general defaults of all craft, then its name and its own
// numbers. At the end it reads what the registry has for it.
void PLAYERconfigEntryMilleniumFalcon::RS_setDefaults()
{
    PLAYERconfigEntryCraft::RS_setDefaults();

    RS_gsysStrncpy(name, "falcon", sizeof(name));
    name[sizeof(name) - 1] = 0;

    min_speed = speed_scale * RS_units(12.0f);
    // Always 250, whatever speed_scale is.
    max_speed = 250.0f / speed_scale * speed_scale;
    idle_speed = speed_scale * 200.0f;
    accel = max_speed;
    max_accel = accel / 3.0f;
    brake_rate = -max_speed;
    max_brake_rate = brake_rate * 0.25f;
    idle_accel = -brake_rate;
    yaw_speed = 36.0f;
    pitch_speed = 45.0f * 0.6f;
    min_pitch = -360.0f;
    max_pitch = 360.0f;
    roll_speed = 60.0f;
    min_roll = -70.0f;
    max_roll = 70.0f;
    agility = 1.3f;
    roll_agility = 2.0f;
    has_droid = 1;
    health = RS_craftHealth(400.0f) * 1.1f;
    track_count = 1;
    cam_dist = 50.0f;
    look_around_pitch_min = -40.0f;
    look_around_pitch_max = 15.0f;
    look_around_turn_min = -80.0f;
    look_around_turn_max = 60.0f;
    unk_a4 = unk_a0 = 100.0f;
    tight_turn_yaw_scale = tight_turn_roll_scale = 1.5f;
    boost_time = 6.0f;
    boost_recharge_time = 8.0f;
    boost_speed_scale = 0.4f;
    boost_agility_scale = 0.8f;
    has_boost = 1;
    shows_start = 1;

    RS_loadSettings();
}

// Moves two parts of the cockpit when those of the ship have moved.
void PLAYERcockpitMilleniumFalcon::RS_updateParts()
{
    if (RS_getCraft()->RS_getCameraManager()->RS_isInCockpitView()) {
        OBJmilleniumFalconPlayer *player = dynamic_cast<OBJmilleniumFalconPlayer *>(RS_getCraft());
        OBJmilleniumFalcon &ship = *player;
        SIMAhandler &handler = *this;

        if (ship.part_angles[4] != shown_dish_pitch) {
            shown_dish_pitch = ship.part_angles[4];
            RS_simaSetPart(handler, 22, shown_dish_pitch);
        }
        if (ship.part_angles[5] != shown_dish_yaw) {
            shown_dish_yaw = ship.part_angles[5];
            RS_simaSetPart(handler, 23, shown_dish_yaw);
        }
        RS_simaUpdateModel(handler);
    }
}

// The extra speed grows in the first half of a speed-up; after its end it fades for half as long again.
void PLAYERcraftMilleniumFalcon::RS_updateSpeedFactors(float elapsed)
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

CAMERA *PLAYERcameraFollowFalcon::RS_clone()
{
    PLAYERcameraFollowFalcon *copy = new PLAYERcameraFollowFalcon(*this);

    RS_cameraGiveId(copy);
    RS_cameraRegister(copy);
    copy->RS_onCloned();
    return copy;
}

// How far away the camera is goes towards a larger value while he aims with the C-stick, else towards a smaller one. It gets nearer twice as fast
// while he fires.
void PLAYERcameraFollowFalcon::RS_updateDistanceFactor(float seconds)
{
    WObject *object = RS_handleResolve(player_handle);

    if (object) {
        OBJmilleniumFalconPlayer *player = dynamic_cast<OBJmilleniumFalconPlayer *>(object);
        Matrix34 matrix; // UNUSED: worked out, but never read

        Mtx43ToMtxScaled(&player->transform, matrix);

        float unused = 1.0f;
        float value = distance_factor;
        float other_target = RS_getMaxDistanceFactor();
        float target = RS_getMinDistanceFactor();

        if (player->is_aiming_by_stick)
            target = other_target;
        if (target < value) {
            float change = RS_getDistanceFactorFall();

            if (player->RS_getInput()->RS_getButton(BUTTON_FIRE) != 0.0f)
                change *= 2.0f;
            value -= change * seconds;
            if (value < target)
                value = target;
        } else if (target > value) {
            value += RS_getDistanceFactorRise() * seconds;
            if (value > target)
                value = target;
        }
        distance_factor = value;
    }
}

float PLAYERcamManMilleniumFalcon::RS_getSpeedFactor()
{
    RS_getPlayer()->RS_getSpeedFactor();
}

float PLAYERcamManMilleniumFalcon::RS_playerGetDistance()
{
    return distance;
}

// Behind the ship, looking at a place in front of it.
void PLAYERcamManMilleniumFalcon::RS_initFollowCamera(CAMERAfollow *camera)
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
    camera->follow_speed = camera->full_follow_speed = 275.0f;
    camera->shortens_controller_offset = 1;
}

// Closer behind the craft, looking at the craft itself.
void PLAYERcamManMilleniumFalcon::RS_initFollowCloseCamera(CAMERAfollow *camera)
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

void PLAYERcamManMilleniumFalcon::RS_initFollowFarCamera(CAMERAfollow *camera)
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

PLAYERcraftMilleniumFalcon::~PLAYERcraftMilleniumFalcon()
{
}

OBJmilleniumFalconPlayer::~OBJmilleniumFalconPlayer()
{
}

int OBJmilleniumFalconPlayer::RS_initCraft(int index)
{
    static const WPNPlayerLaser::PARABase laser_settings(&falcon_player_laser_damages, 750.0f, 6000.0f, 50.0f, 1.0f, 2000.0f, 3.62f,
                                                         0.03f, 0.06f, 1.0f, 2.5f, 0.1f, 0.95f);
    R3Object &ship = *this;

    RS_init();
    RS_setUpPlayer(index);
    ship.tree_item = RS_collideAddObject(&ship);
    RS_objectFindRooms(&ship);

    laser = new WPNPlayerLaser(ship, -1, -1, 0);
    RS_ownerSetWeaponSlot(this, 0, laser, 0);
    RS_playerLaserSetLevelSettings(laser, 0, falcon_player_laser_levels);
    RS_playerLaserSetTargetTypes(laser, &falcon_player_target_types);

    rocket = new WPNplayerRocket(ship, &falcon_player_rocket_params);
    RS_ownerSetWeaponSlot(this, 1, rocket, 1);

    RS_aimingStart(*this, TARGET_COMPUTER_CRAFT);
    return 1;
}

// Sets up his controls: those of a craft, but the C-stick aims and fires, with up and down the other way round.
void OBJmilleniumFalconPlayer::RS_initControls()
{
    PLAYERcontrollerInfo &info = controller_info;
    int physical_axis = PAD_C_STICK_Y;

    PLAYERcraft::RS_initControls();
    RS_getInput()->RS_setAxisInverted(physical_axis, 1);
    RS_getInput()->axis_indices[AXIS_C_STICK_X] = INPUT_NO_AXIS;
    RS_getInput()->axis_indices[AXIS_C_STICK_Y] = INPUT_NO_AXIS;
    RS_getInput()->axis_indices[AXIS_FIRE] = PAD_C_STICK_X;
    RS_getInput()->axis_indices[AXIS_OTHER_FIRE] = physical_axis;
    info.RS_init(this != 0); // always 1
    info.is_inverted = 1;
}

// Makes the two guns of the player's Millennium Falcon that turn by themselves.
void OBJmilleniumFalconPlayer::RS_createGuns()
{
    PLAYERcraft::RS_createGuns();

    PLAYERgunHandler *gun = new PLAYERgunHandler(this);

    gun->muzzle = 8;
    gun->free_search_angle = gun->aimed_search_angle = RS_toRadians(15.0f);
    gun->turn_speed = 300.0f;
    gun->ahead_axis = 3;
    gun->range = 200.0f;
    RS_getGuns().RS_add(gun);

    gun = new PLAYERgunHandler(this);
    gun->muzzle = 0;
    gun->aimed_search_angle = RS_toRadians(1.0f);
    gun->free_search_angle = RS_toRadians(1.0f);
    gun->range = 200.0f;
    gun->ahead_axis = 4;
    gun->turn_speed = 300.0f;
    gun->first_min = -2.0f;
    gun->first_max = 2.0f;
    gun->second_min = -5.0f;
    gun->second_max = 5.0f;
    gun->has_limits = 0;
    RS_getGuns().RS_add(gun);
}

inline OBJmilleniumFalconLaser &RS_getLaser(OBJmilleniumFalcon &falcon) { return falcon.laser; }

// Aims its two guns, which turn by themselves, and turns the parts of the model. The first gun follows the stick, or turns to what the targeting
// computer has found while the stick is let go. So does the second one while do_both_guns_follow is set; else it only does the latter.
void OBJmilleniumFalconPlayer::RS_updateGuns(float seconds)
{
    Vec3 direction = RS_getObjectConst()->transform.rotation[2];
    WeaponTarget target;

    target.point = 0;
    target.object_handle = RS_getGun(1)->RS_findTarget(&direction);
    direction = controller_info.stick_direction;

    if (RS_getInput()->RS_getButton(BUTTON_FIRE) != 0.0f)
        is_aiming_by_stick = 0;
    else if (controller_info.stick_length > 0.05f)
        is_aiming_by_stick = 1;

    if (!is_aiming_by_stick) {
        PLAYERaiming &aiming = *this;

        direction.RS_clear();
        if (!aiming.RS_isAiming())
            RS_aimingStart(aiming, TARGET_COMPUTER_CRAFT);

        float most = 5.0f * 0.017453292f; // in radians: it turns to the target by five degrees at most
        const WeaponTarget *found = RS_targetCompGetTarget(&target_computer_switch, PLAYER::player);

        if (found) {
            R3Object *object = RS_handleToObject(found->object_handle);

            if (object) {
                Vec3 place;
                Vec3 way;

                object->RS_getAimPoint(found->point, &place);
                way.RS_setDifference(place, transform.position);
                if (RS_vec3Normalize(&way) > 0.0f) {
                    const Vec3 &forward = transform.rotation[2];
                    Quaternion turn;
                    Vec3 axis;

                    RS_vec3Cross(&axis, &forward, &way);
                    RS_quatFromAxisRad(&turn, &axis, RS_clamp(RS_acos(forward.RS_dot(way)), 0.0f, most));
                    RS_vec3RotateByQuat(&way, &forward, &turn);
                    direction = way;
                    target = *found;
                }
            }
        }
    } else {
        PLAYERaiming &aiming = *this;

        if (aiming.RS_isAiming())
            aiming.RS_stop();
    }

    // The second gun: along the direction, or where the player aims.
    if (!do_both_guns_follow) {
        RS_getGun(1)->RS_aimAlong(&direction);
    } else {
        if (RS_isNear(direction, zero_vector)) {
            if (is_aiming_by_stick) {
                Vec3 last;

                fn_8003E8E0(&last, matrix, &local_aim_direction);
                RS_getGun(1)->RS_aimAlong(&last);
                target.object_handle = -1;
            } else {
                RS_getGun(1)->RS_aimAlong(&direction);
                target.object_handle = -1;
            }
        } else {
            Matrix34 inverse;

            RS_mtxInverse(inverse, matrix);
            fn_8003E8E0(&local_aim_direction, inverse, &direction);
            RS_getGun(1)->RS_aimAlong(&direction);
        }
    }
    RS_getLaser(*this).targets[1] = target;

    if (RS_isNear(direction, zero_vector)) {
        if (is_aiming_by_stick) {
            Vec3 last;

            fn_8003E8E0(&last, matrix, &local_aim_direction);
            RS_getGun(0)->RS_aimAlong(&last);
            target.object_handle = -1;
        } else {
            RS_getGun(0)->RS_aimAlong(&direction);
            target.object_handle = -1;
        }
    } else {
        Matrix34 inverse;

        RS_mtxInverse(inverse, matrix);
        fn_8003E8E0(&local_aim_direction, inverse, &direction);
        RS_getGun(0)->RS_aimAlong(&direction);
    }
    RS_getLaser(*this).targets[0] = target;

    for (unsigned int i = 0; i < RS_getGunCount(); i++)
        RS_getGun(i)->RS_turn(seconds, 0);

    OBJmilleniumFalcon &ship = *this;

    RS_falconSetTopGunPitch(&ship, RS_toRadians(RS_getGun(0)->first_angle));

    float angle = RS_toRadians(RS_getGun(0)->second_angle);

    if (ship.part_angles[1] != angle) {
        ship.part_angles[1] = angle;
        ship.are_part_angles_changed = 1;
    }
    if (do_both_guns_follow) {
        RS_falconSetBottomGunPitch(&ship, RS_toRadians(RS_getGun(1)->first_angle));

        float angle = RS_toRadians(RS_getGun(1)->second_angle);

        if (ship.part_angles[3] != angle) {
            ship.part_angles[3] = angle;
            ship.are_part_angles_changed = 1;
        }
    } else {
        float angle = 0.0f;

        RS_falconSetBottomGunPitch(&ship, angle);
        if (ship.part_angles[3] != angle) {
            ship.part_angles[3] = angle;
            ship.are_part_angles_changed = 1;
        }
    }

    // The dish on top goes around, and up and down.
    float around = RS_toDegrees(ship.part_angles[5]) + seconds * 90.0f;

    around = RS_wrapDegrees(around);

    float half = RS_toDegrees(0.65f);
    float up = sinf(player_manager->time) * half + half;
    float around_angle = RS_toRadians(around);

    if (ship.part_angles[5] != around_angle) {
        ship.part_angles[5] = around_angle;
        ship.are_part_angles_changed = 1;
    }

    float up_angle = RS_toRadians(up);

    if (ship.part_angles[4] != up_angle) {
        ship.part_angles[4] = up_angle;
        ship.are_part_angles_changed = 1;
    }
}

// Updates a player's Millennium Falcon for one frame: aiming, whether another player at its gun stops its laser, the ship itself, then the player.
void OBJmilleniumFalconPlayer::RS_update()
{
    RS_aimingUpdate(*this);
    if (RS_getPassenger()) {
        OBJmilleniumFalconLaser *laser = dynamic_cast<OBJmilleniumFalconLaser *>(static_cast<WPNbasic *>(this)->RS_getWeapon(0));

        if (laser)
            laser->is_first_gun_on = 0;
    } else {
        OBJmilleniumFalconLaser *laser = dynamic_cast<OBJmilleniumFalconLaser *>(static_cast<WPNbasic *>(this)->RS_getWeapon(0));

        if (laser)
            laser->is_first_gun_on = 1;
    }
    OBJmilleniumFalcon::RS_update();
    RS_updatePlayer(frame_seconds);
}

// The special button starts a speed-up as soon as the last one is long enough ago. Then the steering moves the ship.
void OBJmilleniumFalconPlayer::RS_updateSpecialControls(float seconds)
{
    if (RS_getSpeedupTime() >= RS_getCraftConfig()->boost_recharge_time && RS_isSpecialButtonPressed())
        RS_startSpeedup();

    Transform &transform = this->transform;

    PLAYERcontrollerInfo *info = &controller_info;

    info->RS_update(seconds);
    info->RS_updateStickDirection(&RS_getUpTransform()->position, &transform.rotation[1]);
    info->RS_updateSteps(&transform, 0);
}

// Constructor of a second kind of the player's Millennium Falcon, the same but for its number.
OBJmilleniumFalconSmallPlayer::OBJmilleniumFalconSmallPlayer(int object_type) : OBJmilleniumFalconPlayer(object_type)
{
    type = PLAYER_TYPE_FALCON_SMALL;
}

PLAYERcraft *PLAYERcockpitMilleniumFalcon::RS_getCraftConst()
{
    return craft;
}

PLAYERcraft *PLAYERcockpitMilleniumFalcon::RS_getCraft()
{
    return craft;
}

int PLAYERcameraFollowFalcon::RS_getDefaultPriority()
{
    return 2;
}

void PLAYERcameraFollowFalcon::RS_resetPlayerFlags()
{
    player_flags = (PLAYER_CAMERA_SETS_OFFSET_CENTERING | (PLAYER_CAMERA_SETS_DISTANCE | PLAYER_CAMERA_SETS_SPEED | PLAYER_CAMERA_SETS_OFFSET
                                                  | PLAYER_CAMERA_SETS_TARGET_OFFSET));
}

float PLAYERcameraFollowFalcon::RS_getMinDistanceFactor()
{
    return own_min_distance_factor;
}

void PLAYERcameraFollowFalcon::RS_setMinDistanceFactor(float value)
{
    own_min_distance_factor = value;
}

float PLAYERcameraFollowFalcon::RS_getMaxDistanceFactor()
{
    return own_max_distance_factor;
}

void PLAYERcameraFollowFalcon::RS_setMaxDistanceFactor(float value)
{
    own_max_distance_factor = value;
}

float PLAYERcameraFollowFalcon::RS_getDistanceFactorRise()
{
    return own_distance_factor_rise;
}

void PLAYERcameraFollowFalcon::RS_setDistanceFactorRise(float value)
{
    own_distance_factor_rise = value;
}

float PLAYERcameraFollowFalcon::RS_getDistanceFactorFall()
{
    return own_distance_factor_fall;
}

void PLAYERcameraFollowFalcon::RS_setDistanceFactorFall(float value)
{
    own_distance_factor_fall = value;
}

PLAYER *PLAYERcamManMilleniumFalcon::RS_getPlayerConst()
{
    return craft;
}

PLAYER *PLAYERcamManMilleniumFalcon::RS_getPlayer()
{
    return craft;
}

void PLAYERcamManMilleniumFalcon::RS_setPlayer(PLAYER *player)
{
    craft = dynamic_cast<PLAYERcraftMilleniumFalcon *>(player);
}

float PLAYERcamManMilleniumFalcon::RS_getSpeedupProgress()
{
    if (!craft)
        return 1.0f;
    return craft->RS_getSpeedupProgress();
}

PLAYERconfigEntryMilleniumFalcon::PLAYERconfigEntryMilleniumFalcon()
{
    RS_setDefaults();
}

PLAYERconfigEntryMilleniumFalcon::~PLAYERconfigEntryMilleniumFalcon()
{
}

void PLAYERcockpitMilleniumFalcon::RS_delete()
{
    RS_free();
    delete this;
}

int PLAYERcockpitMilleniumFalcon::RS_init(PLAYERcraft *player)
{
    node_names = &falcon_cockpit_parts;
    PLAYERcockpit::RS_init(player);
    panel_displays[3] = 1;
    panel_displays[2] = 2;
    panel_displays[0] = 3;
    panel_displays[1] = 0;
    return 1;
}

void PLAYERcockpitMilleniumFalcon::RS_setCraft(PLAYERcraft *player)
{
    craft = dynamic_cast<PLAYERcraftMilleniumFalcon *>(player);
}

void PLAYERcockpitMilleniumFalcon::RS_reset()
{
    PLAYERcockpit::RS_reset();
    shown_dish_pitch = 0.0f;
    shown_dish_yaw = 0.0f;
}

void PLAYERcraftMilleniumFalcon::RS_createCockpit()
{
    PLAYERcockpitMilleniumFalcon *cockpit = new PLAYERcockpitMilleniumFalcon;

    cockpit->RS_init(this);
    this->cockpit = cockpit;
}

void PLAYERcraftMilleniumFalcon::RS_createCameraManager()
{
    camera_manager = new PLAYERcamManMilleniumFalcon;
    RS_getCameraManager()->RS_init(this);
}

void PLAYERcraftMilleniumFalcon::RS_resetValues(int flags, int mode)
{
    PLAYERcraft::RS_resetValues(flags, mode);
}

void PLAYERcraftMilleniumFalcon::RS_updateSpecialControls(float)
{
    if (RS_getSpeedupTime() >= RS_getCraftConfig()->boost_recharge_time && RS_isSpecialButtonPressed())
        RS_startSpeedup();
}

// Sets up one of the cameras of the player's Falcon: the shared version, then four values.
void PLAYERcameraFollowFalcon::RS_reset()
{
    PLAYERcameraFollow::RS_reset();
    RS_setMinDistanceFactor(1.0f);
    RS_setMaxDistanceFactor(2.0f);
    RS_setDistanceFactorRise(2.0f);
    RS_setDistanceFactorFall(1.5f);
}

void PLAYERcameraFollowFalcon::RS_update(float seconds)
{
    RS_updateDistanceFactor(seconds);
    PLAYERcamera::RS_update(seconds);
}

PLAYERcamManMilleniumFalcon::PLAYERcamManMilleniumFalcon()
{
    was_hint_shown = 0;
}

PLAYERcamManMilleniumFalcon::~PLAYERcamManMilleniumFalcon()
{
}

void PLAYERcamManMilleniumFalcon::RS_init(PLAYER *player)
{
    PLAYERcameraManager::RS_init(player);
    RS_setZoomEffectOn(1);
}

// The camera manager of the Millennium Falcon makes its finder for the camera that chases an object: the shared version.
void PLAYERcamManMilleniumFalcon::RS_createTargetFinder()
{
    PLAYERcameraManager::RS_createTargetFinder();
}

int PLAYERcamManMilleniumFalcon::RS_canChase()
{
    return can_chase;
}

void PLAYERcamManMilleniumFalcon::RS_initCockpitCamera(CAMERAfollow *camera)
{
    TAGpoint controller;

    controller.RS_setTarget(cockpit->handle, 24, zero_vector);
    camera->RS_setController(controller);
    camera->follow_distance = 0.0f;

    controller.RS_setTarget(cockpit->handle, -1, zero_vector);
    camera->RS_setTarget(controller);
}

PLAYERcamera *PLAYERcamManMilleniumFalcon::RS_createFollowCamera()
{
    PLAYERcameraFollowFalcon *camera = new PLAYERcameraFollowFalcon;

    RS_cameraGiveId(camera);
    camera->RS_init();
    camera->player_handle = object_handle;
    RS_initFollowCamera(camera);
    return camera;
}

// When the shared version has set chase_camera, shows the hint for changing to another place, but only once.
void PLAYERcamManMilleniumFalcon::RS_startChaseCamera(int target)
{
    int was_set = chase_camera != -1;

    PLAYERcameraManager::RS_startChaseCamera(target);
    if (chase_camera != -1 && !was_set && !was_hint_shown) {
        RS_hintsShowCraftChange(&hints_switch, RS_getPlayer()->player, 1);
        was_hint_shown = 1;
    }
}

// Both buttons for the camera count.
int PLAYERcamManMilleniumFalcon::RS_usesCameraControls()
{
    if (RS_isCameraButtonPressed() || RS_isCockpitButtonPressed())
        return 1;
    return 0;
}

OBJmilleniumFalconPlayer *OBJmilleniumFalconPlayer::RS_create(int type)
{
    return new OBJmilleniumFalconPlayer(type);
}

void OBJmilleniumFalconPlayer::RS_delete()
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

// The shared version, then its tag point turns everything around and tilts it a bit.
void OBJmilleniumFalconPlayer::RS_initPlace()
{
    PLAYER::RS_initPlace();
    RS_mtxFromRotY(RS_getPassengerPoint().offset_matrix, 180.0f);
    RS_mtxRotX(RS_getPassengerPoint().offset_matrix, -12.5f);
    RS_getPassengerPoint().flags |= TAGpoint::FLAG_HAS_MATRIX;
}

void OBJmilleniumFalconPlayer::RS_resetValues(int flags, int mode)
{
    PLAYERcraft::RS_resetValues(flags, mode);
    if (flags & 2) {
        OBJmilleniumFalcon &ship = *this;

        ship.OBJmilleniumFalcon::RS_resetParts();
        local_aim_direction = z_vector;
        do_both_guns_follow = 1;
        is_aiming_by_stick = 0;
    }
}

void OBJmilleniumFalconPlayer::RS_applyVelocity()
{
    RS_moveByVelocity(1, frame_seconds);
}

int OBJmilleniumFalconPlayer::RS_handleMessage(Message *message)
{
    RS_playerHandleMessage(message, 0, 0);
}

// Draws the player's Millennium Falcon, where the view shows it. While someone sits on it and it isn't falling or destroyed, only its own player's view does.
void OBJmilleniumFalconPlayer::RS_draw(int mode)
{
    if (!RS_isVisible())
        return;
    if (RS_getPassenger() && RS_playerStateGet(&player_state) != PLAYER_FALLS && RS_playerStateGet(&player_state) != PLAYER_IS_DESTROYED
        && current_view_number != PLAYER::player)
        return;

    R3Object &ship = *this;

    RS_objectDrawModel(ship, mode, ship.model_handle);
}

void OBJmilleniumFalconPlayer::RS_startSpeedup()
{
    RS_playerCraftStartSpeedup(this);
    RS_playSpeedupEffect();
}

extern "C" {

void RS_falconPlayWeaponSound(OBJmilleniumFalconPlayer *player, int weapon, void *sound_object)
{
    if (player->RS_isInCockpitView()) {
        if (weapon == 0)
            RS_eventPlayAtPlace(sound_object, "player_falcon_laser_int");
        else
            RS_eventPlayAtPlace(sound_object, "player_falcon_missile_int");
    } else {
        if (weapon == 0)
            RS_eventPlayAtPlace(sound_object, "player_falcon_laser_ext");
        else
            RS_eventPlayAtPlace(sound_object, "player_falcon_missile_ext");
    }
}

void RS_falconSetPlayerEngineEffect(OBJmilleniumFalconPlayer *player, int is_on)
{
    if (is_on) {
        player->is_inside = 0;
        RS_eventTurnOnAtObject(*player, "player_falcon_engine_ext");
    } else if (player->is_inside) {
        RS_eventTurnOffAtObject(*player, "player_falcon_engine_int");
    } else {
        RS_eventTurnOffAtObject(*player, "player_falcon_engine_ext");
    }
}

void RS_falconSetInsideView(OBJmilleniumFalconPlayer *player, int is_inside)
{
    player->PLAYER::RS_setInsideView(is_inside);
    player->is_inside = is_inside;
    if (is_inside) {
        RS_eventTurnOnAtObject(*player, "player_falcon_engine_int");
        RS_eventTurnOffAtObject(*player, "player_falcon_engine_ext");
    } else {
        RS_eventTurnOnAtObject(*player, "player_falcon_engine_ext");
        RS_eventTurnOffAtObject(*player, "player_falcon_engine_int");
    }
}

void RS_falconPlayFlybySound(void)
{
    RS_eventPlay("player_falcon_flyby");
}

void fn_7F459F40(OBJmilleniumFalconPlayer *player, float *value_a, float *value_b)
{
    if (player->RS_isInCockpitView()) {
        *value_a = 0.1f;
        *value_b = 0.2f;
    } else {
        *value_a = 0.0f;
        *value_b = 0.0f;
    }
}

void RS_falconPlaySpeedupEffect(OBJmilleniumFalconPlayer *player)
{
    if (player->RS_isInCockpitView())
        RS_eventPlayAtObject(*player, "player_falcon_speedup_int");
    else
        RS_eventPlayAtObject(*player, "player_falcon_speedup_ext");
}

}

OBJmilleniumFalconSmallPlayer *OBJmilleniumFalconSmallPlayer::RS_create(int type)
{
    return new OBJmilleniumFalconSmallPlayer(type);
}
