// The classes PLAYERconfigEntryTaunTaun, PLAYERactorTaunTaun, PLAYERcameraFollowTaunTaun, PLAYERcamManTaunTaun and OBJtaunTaunPlayer.

class type_info;
#pragma implementation "PLAYERconfigEntryTaunTaun"
#pragma implementation "PLAYERactorTaunTaun"
#pragma implementation "PLAYERcameraFollowTaunTaun"
#pragma implementation "PLAYERcamManTaunTaun"
#pragma implementation "OBJtaunTaunPlayer"

#include "audio/events.h"
#include "camera/camera.h"
#include "camera/camera_follow_actor.h"
#include "camera/player_camera.h"
#include "characters/tauntaun.h"
#include "globals.h"
#include "hud/hud.h"
#include "math/vector.h"
#include "math_asm.h"
#include "objects/object_table.h"
#include "player/player.h"
#include "player/player_config.h"
#include "player/player_kinds.h"
#include "player_craft/craft_config.h"
#include "player_craft/player_gun.h"

// Sets every value of the settings of a player who rides a tauntaun.
void PLAYERconfigEntryTaunTaun::RS_setDefaults()
{
    PLAYERconfigEntryActor::RS_setDefaults();
    RS_setConfigName(this, "tauntaunCharacter");

    float lowest_speed = RS_metresPerSecond(-4.0f);
    float usual_speed = 0.0f;
    float highest_speed = 24.0f;
    min_speed = speed_scale * lowest_speed;
    idle_speed = usual_speed;
    max_speed = speed_scale * highest_speed;
    accel = max_speed * 0.1f;
    max_accel = max_speed * 0.1f;
    brake_rate = -max_speed * 0.1f;
    max_brake_rate = -max_speed * 0.1f;
    idle_accel = -brake_rate;
    yaw_speed = 3600.0f;
    pitch_speed = 0.0f;
    min_pitch = 0.0f;
    max_pitch = 0.0f;
    roll_speed = 0.0f;
    min_roll = 0.0f;
    max_roll = 0.0f;
    agility = 1.4f;
    roll_agility = 1.8f;
    track_count = 4;
    health = RS_craftHealth(150.0f) * 2.0f;
    cam_dist = 10.0f;
    look_around_pitch_min = -40.0f;
    look_around_pitch_max = 40.0f;
    look_around_turn_min = -40.0f;
    look_around_turn_max = 40.0f;
    unk_a0 = 100.0f;
    unk_a4 = 100.0f;
    tight_turn_roll_scale = 2.2f;
    tight_turn_yaw_scale = 2.2f;
    co_friction = -0.2f;
    co_reflectance = 0.0f;
    min_walking_speed = 1.12f;
    speed_step_1 = 0.98f;
    speed_step_3 = 6.0f;
    stand_speed = 0.98f;
    speed_step_4 = 12.0f;
    back_speed_step_2 = min_walking_speed * 0.5f;
    back_speed_step_1 = speed_step_1 * 0.5f;
    back_speed_step_3 = speed_step_3 * 0.5f;
    back_speed_step_4 = 6.0f;
    unk_f8 = 2.0f;
    side_walk_speed = 2.8f;
    side_run_speed = 3.8f;
    walks_all_ways = 0;
    loses_weapons = 0;

    RS_loadSettings();
}

// Luke on a tauntaun as a player: which buttons he uses. Unlike on foot, some do nothing, and he gets off with the button for the special weapon.
void PLAYERactorTaunTaun::RS_initControls()
{
    PLAYERactor::RS_initControls();
    RS_getInput()->axis_indices[AXIS_JUMP] = INPUT_NO_AXIS;
    RS_getInput()->button_masks[BUTTON_JUMP] = 0;
    RS_getInput()->RS_setMask(BUTTON_SPECIAL, PAD_BUTTON_X);
    RS_getInput()->RS_setMask(BUTTON_SECOND_WEAPON, 0);
    RS_getInput()->RS_setMask(BUTTON_CHANGE_WEAPON, 0);
    RS_getInput()->axis_indices[AXIS_ROLL] = INPUT_NO_AXIS;
}

// A player on a tauntaun changes to something else, such as another craft: he puts his weapon away, stands upright where that object is, and waits. A camera
// shot shows him while he gets on.
void PLAYERactorTaunTaun::RS_startCraftSwitch(int handle, const Transform *)
{
    if (RS_playerStateGet(&player_state) != PLAYER_PLAYS)
        return;

    RS_setHeldWeapon(ACTOR_NO_WEAPON);
    RS_setAiming(0);
    RS_getCharacter()->RS_stopAiming();
    RS_setFireOff(1);

    WObject *target = RS_handleResolve(handle);

    if (target) {
        Transform place = target->transform;

        place.rotation[1] = y_vector;
        RS_transformStraightenAround(&place, 1);
        RS_setRotationFromTransform(&place);
    }
    craft_switch.object_handle = handle;
    craft_switch.transform = *RS_getTransform();
    craft_switch.RS_setStartSpeed(RS_getTransform()->speed);
    craft_switch.start_position = RS_getTransform()->position;
    craft_switch.start_rotation = *RS_getRotation();
    craft_switch.RS_setTime(0.0f);
    craft_switch.RS_setTurnSpeed(0.0f);
    RS_playerStateSet(&player_state, PLAYER_CHANGES_CRAFT);

    Vec3 offset;

    offset.RS_set(-RS_getObject()->RS_getSphere()->radius * 2.0f, RS_getObject()->RS_getSphere()->radius * 1.5f,
                  -RS_getObject()->RS_getSphere()->radius * 2.0f);

    PLAYERcamera *camera = RS_getCameraManager()->RS_createShotCamera(RS_getObject()->handle, &offset, &zero_vector);

    offset = zero_vector;
    offset.u.values[1] = 1.5f;
    camera->RS_getTarget()->RS_setTarget(RS_getObject()->handle, -1, offset);
    camera->turns_to_target = 1;
    camera->min_ground_distance = 0.5f;
    camera->follow_mode = FOLLOW_CONTROLLER;
    RS_astPlay(*RS_getAnimationConst(), 8, 1.0f, 0);
    RS_prepareCraftSwitch();
}

CAMERA *PLAYERcameraFollowTaunTaun::RS_clone()
{
    PLAYERcameraFollowTaunTaun *copy = new PLAYERcameraFollowTaunTaun(*this);

    RS_cameraGiveId(copy);
    RS_cameraRegister(copy);
    copy->RS_onCloned();
    return copy;
}

// Sets up the camera behind a player on a tauntaun: it follows a place four metres above his object and looks at one three metres above it.
void PLAYERcamManTaunTaun::RS_initFollowCamera(CAMERAfollow *camera)
{
    static Vec3 first_offset = VEC3(0.0f, 4.0f, 0.0f);
    static Vec3 second_offset = VEC3(0.0f, 3.0f, 0.0f);

    used_distance = distance * (first_camera_fov / camera->lens.fov);

    TAGpoint controller;

    controller.RS_setTarget(object_handle, -1, first_offset);
    camera->RS_setController(controller);
    camera->follow_distance = RS_playerGetDistance();
    camera->follow_speed = camera->full_follow_speed = RS_metresPerSecond(40.0f);
    camera->follow_mode = FOLLOW_SPRING;
    camera->spring_stiffness *= 2.5f;

    controller.RS_setTarget(object_handle, -1, second_offset);
    camera->RS_setTarget(controller);
}

void PLAYERcamManTaunTaun::RS_initFollowCloseCamera(CAMERAfollow *camera)
{
    Vec3 offset;
    offset.RS_set(0.0f, RS_quarterUnits(1.95f), RS_quarterUnits(-3.5f) * 2.0f * 0.4f);
    TAGpoint part;

    part.RS_setTarget(object_handle, -1, offset);
    camera->RS_setController(part);
    camera->follow_distance = RS_playerGetDistance();
    camera->follow_speed = camera->full_follow_speed = 312.0f;
    part.RS_setTarget(object_handle, -1, zero_vector);
    camera->RS_setTarget(part);
}

void PLAYERcamManTaunTaun::RS_initFollowFarCamera(CAMERAfollow *camera)
{
    Vec3 first;
    first.RS_set(0.0f, RS_quarterUnits(3.5f), RS_quarterUnits(-15.0f) * 2.0f);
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

// Sets up the camera in his head: at a place 1.6 m above him, without any distance.
void PLAYERcamManTaunTaun::RS_initCockpitCamera(CAMERAfollow *camera)
{
    look_angles.RS_setAll(0.0f);
    TAGpoint part;
    Vec3 offset;
    offset.RS_set(0.0f, 1.6f, 0.0f);

    part.RS_setTarget(object_handle, -1, offset);
    camera->RS_setController(part);
    camera->follow_distance = 0.0f;
    part.RS_setTarget(object_handle, -1, zero_vector);
    camera->RS_setTarget(part);
}

OBJtaunTaunPlayer::OBJtaunTaunPlayer(int object_type) : PLAYERactorTaunTaun(this), OBJtaunTaunLukeCharacter(object_type)
{
    character = this;
    animation = this;
}

// A player on a tauntaun gets the animation that fits how fast and which way he moves: he stands, turns on the spot, or walks or runs, also backwards while he aims.
void OBJtaunTaunPlayer::RS_updateActorState(const Transform *transform)
{
    switch ((unsigned int)RS_getActorState()) {
    case ACTOR_STANDS:
        if (transform->speed >= RS_getStandSpeed())
            RS_changeActorState(ACTOR_WALKS, transform, 0);
        else if (!RS_isNearZero(RS_getTurn()->u.values[1]))
            RS_changeActorState(ACTOR_STATE_2, transform, 0);
        break;
    case ACTOR_STATE_2:
        if (transform->speed >= RS_getStandSpeed()) {
            RS_changeActorState(ACTOR_WALKS, transform, 0);
        } else if (fn_8003E6EC(RS_getTurn()->u.values[1], 0.0f, 0.000001f)) {
            if (OBJcharacter::RS_getAnimation() == TAUNTAUN_ANIMATION_TURN) {
                float progress = RS_getProgress();
                float tolerance = 0.05f;

                if (fn_8003E6EC(progress, 0.0f, tolerance) || fn_8003E6EC(progress, 1.0f, tolerance))
                    RS_changeActorState(ACTOR_STANDS, transform, 0);
            } else {
                RS_changeActorState(ACTOR_STANDS, transform, 0);
            }
        } else {
            RS_astPlay(*this, TAUNTAUN_ANIMATION_TURN, RS_getTurn()->u.values[1] < 0.0f ? 1.0f : -1.0f, 0);
        }
        break;
    case ACTOR_WALKS:
        if (transform->speed < RS_getStandSpeed()) {
            RS_changeActorState(ACTOR_STANDS, transform, 0);
        } else {
            Vec3 direction = transform->velocity;
            int number;

            RS_vec3Normalize(&direction);

            float speed = transform->speed;
            float angle = RS_abs(RS_toDegrees(RS_acos(direction.RS_dot(transform->rotation[2]))));

            if (angle > 135.0f && RS_isAiming()) {
                if (transform->speed < RS_getBackSpeedStep2()) {
                    number = TAUNTAUN_ANIMATION_WALK;
                } else {
                    number = TAUNTAUN_ANIMATION_TROT;
                    if (speed > RS_getBackSpeedStep4())
                        speed = RS_getBackSpeedStep4();
                }
            } else {
                if (transform->speed < RS_getSpeedStep3())
                    number = TAUNTAUN_ANIMATION_WALK;
                else if (transform->speed < RS_getSpeedStep4())
                    number = TAUNTAUN_ANIMATION_TROT;
                else
                    number = TAUNTAUN_ANIMATION_GALLOP;
            }
            RS_astPlay(*this, number, speed, 3);
            RS_astSetSpeed(*this, speed, 3);
        }
        break;
    }
}

// Luke gets off the tauntaun when the player presses the button for it, but not in the first two seconds. He goes on as Luke on foot.
void OBJtaunTaunPlayer::RS_checkGetOff()
{
    if (RS_getPlayTime() >= 2.0f && RS_getInput()->RS_getButton(BUTTON_SPECIAL) != 0.0f) {
        player_manager->RS_getInfo(player)->next_type = PLAYER_TYPE_LUKE_SNOW_SPEEDER;
        RS_startCraftSwitch(-1, &transform);
    }
}

int PLAYERactorTaunTaun::RS_hasSlowStick()
{
    return 1;
}

// Does nothing: he always holds the light saber.
void PLAYERactorTaunTaun::RS_removeHeldWeapon(int)
{
}

int PLAYERcameraFollowTaunTaun::RS_getDefaultPriority()
{
    return 2;
}

PLAYER *PLAYERcamManTaunTaun::RS_getPlayerConst()
{
    return actor;
}

PLAYER *PLAYERcamManTaunTaun::RS_getPlayer()
{
    return actor;
}

void PLAYERcamManTaunTaun::RS_setPlayer(PLAYER *player)
{
    actor = dynamic_cast<PLAYERactorTaunTaun *>(player);
}

float PLAYERcamManTaunTaun::RS_playerGetDistance()
{
    return used_distance;
}

Vec3 *PLAYERcamManTaunTaun::RS_getLookAngles()
{
    return &look_angles;
}

void OBJtaunTaunPlayer::RS_setActorState(ActorState value)
{
    actor_state = value;
}

int OBJtaunTaunPlayer::RS_getMuzzleNode()
{
    return 0;
}

// Darth Vader, or Luke on a tauntaun, as a player: tells the weapon that he holds who he is.
void OBJtaunTaunPlayer::RS_onWeaponChanged()
{
    if (RS_characterGetWeapon(RS_getCharacter()))
        RS_characterGetWeapon(RS_getCharacter())->RS_giveToPlayer(this, 0, 0);
}

PLAYERconfigEntryTaunTaun::PLAYERconfigEntryTaunTaun()
{
    RS_setDefaults();
}

PLAYERconfigEntryTaunTaun::~PLAYERconfigEntryTaunTaun()
{
}

PLAYERactorTaunTaun::~PLAYERactorTaunTaun()
{
}

void PLAYERactorTaunTaun::RS_createCameraManager()
{
    camera_manager = new PLAYERcamManTaunTaun;
    RS_getCameraManager()->RS_init(this);
}

void PLAYERactorTaunTaun::RS_giveStartWeapons()
{
    RS_getWeaponTypes()->RS_clear();

    int *amount = amounts;

    for (int i = 0; i < ACTOR_WEAPON_COUNT; i++)
        *amount++ = -1;
    RS_addWeaponType(OBJcharacterWeapon::WEAPON_TYPE_RIFLE, -1);
    RS_setHeldWeapon(RS_getBestGun());
}

// A player on a tauntaun gets on something else, for one frame: his controls do nothing, and after six and a half seconds he stops waiting.
void PLAYERactorTaunTaun::RS_updateCraftSwitch(float seconds)
{
    player_flags |= PLAYER_FLAG_NO_TURN | PLAYER_FLAG_STAYS | PLAYER_FLAG_KEEPS_SPEED;
    if (craft_switch.RS_isOver(6.5f))
        RS_waitForCraftSwitch();
    else
        craft_switch.RS_addTime(seconds);
}

void PLAYERcameraFollowTaunTaun::operator=(const PLAYERcameraFollowTaunTaun &other)
{
    PLAYERcameraFollowActor::operator=(other);
}

// The camera that follows a player on a tauntaun starts like that of every player on foot.
void PLAYERcameraFollowTaunTaun::RS_reset()
{
    PLAYERcameraFollowActor::RS_reset();
}

PLAYERcamManTaunTaun::PLAYERcamManTaunTaun()
{
    used_distance = 0.0f;
    look_angles.RS_clear();
}

PLAYERcamManTaunTaun::~PLAYERcamManTaunTaun()
{
}

PLAYERcamera *PLAYERcamManTaunTaun::RS_createFollowCamera()
{
    PLAYERcameraFollowTaunTaun *camera = new PLAYERcameraFollowTaunTaun;

    RS_cameraGiveId(camera);
    camera->RS_init();
    camera->player_handle = object_handle;
    RS_initFollowCamera(camera);
    return camera;
}

// Makes a player who rides a tauntaun.
OBJtaunTaunPlayer *OBJtaunTaunPlayer::RS_create(int object_type)
{
    return new OBJtaunTaunPlayer(object_type);
}

// Luke on a tauntaun as a player is removed from the level: first what belongs to the player and to his character.
void OBJtaunTaunPlayer::RS_delete()
{
    static_cast<PLAYER *>(this)->RS_free();
    OBJtaunTaunLukeCharacter::RS_free();
    RS_freeModel();
    delete this;
}

// Luke on a tauntaun comes into the level as a player. The player is shown that he can get on and off, a few times.
int OBJtaunTaunPlayer::RS_initPlayer(int player)
{
    OBJtaunTaunLukeCharacter::RS_initForPlayer();
    RS_setUpPlayer(player);
    RS_targetCompTurnOn(&target_computer_switch, this->player, TARGET_COMPUTER_ON_FOOT);

    R3Object &object = *this;

    object.tree_item = RS_collideAddObject(&object);
    RS_objectFindRooms(&object);
    RS_hintsShowCraftChange(&hints_switch, this->player, 0);
    return 1;
}

// Darth Vader, or Luke on a tauntaun, as a player: starts his animations.
void OBJtaunTaunPlayer::RS_initAnimation()
{
    PLAYERactorTaunTaun::RS_initAnimation();
    RS_astStartPlaying(*this);
}

void OBJtaunTaunPlayer::RS_freeAnimation()
{
    PLAYER::RS_freeAnimation();
}

// Darth Vader, or Luke on a tauntaun, as a player: sets himself up like every player on foot.
void OBJtaunTaunPlayer::RS_resetActorState(int kind)
{
    PLAYERactorTaunTaun::RS_resetActorState(kind);
}

// Starts or stops the sound of the tauntaun that a player rides. It always starts as the outside one ("ext").
void OBJtaunTaunPlayer::RS_setSoundOn(int is_on)
{
    if (is_on) {
        is_inside_view = 0;
        RS_eventTurnOnAtObject(*this, "player_tauntaun_engine_ext");
    } else if (is_inside_view) {
        RS_eventTurnOffAtObject(*this, "player_tauntaun_engine_int");
    } else {
        RS_eventTurnOffAtObject(*this, "player_tauntaun_engine_ext");
    }
}

// Luke on a tauntaun as a player changes to the view from inside or back: the sound of the tauntaun changes too.
void OBJtaunTaunPlayer::RS_setInsideView(int is_inside)
{
    PLAYERactorTaunTaun::RS_setInsideView(is_inside);
    is_inside_view = is_inside;
    if (is_inside) {
        RS_eventTurnOnAtObject(*this, "player_tauntaun_engine_int");
        RS_eventTurnOffAtObject(*this, "player_tauntaun_engine_ext");
    } else {
        RS_eventTurnOnAtObject(*this, "player_tauntaun_engine_ext");
        RS_eventTurnOffAtObject(*this, "player_tauntaun_engine_int");
    }
}

// Luke on a tauntaun as a player changes to another state, and the animation for that starts.
void OBJtaunTaunPlayer::RS_changeActorState(ActorState state, const Transform *transform, int play_flags)
{
    actor_state = state;
    switch ((unsigned int)RS_getActorState()) {
    case ACTOR_STANDS:
        RS_astPlay(*this, TAUNTAUN_ANIMATION_STAND, 1.0f, play_flags);
        break;
    case ACTOR_WALKS:
        RS_astPlay(*this, TAUNTAUN_ANIMATION_TROT, transform ? transform->speed : this->transform.speed, play_flags | 3);
        break;
    case ACTOR_STATE_2:
        RS_astPlay(*this, TAUNTAUN_ANIMATION_TURN, 1.0f, play_flags);
        break;
    }
}

// Darth Vader, or Luke on a tauntaun, as a player: everything for one frame, first what the player does and then his character.
void OBJtaunTaunPlayer::RS_update()
{
    RS_updatePlayer(frame_seconds);
    OBJtaunTaunLukeCharacter::RS_update();
}

void OBJtaunTaunPlayer::RS_applyVelocity()
{
    RS_moveByVelocity(1, frame_seconds);
}

int OBJtaunTaunPlayer::RS_handleMessage(Message *message)
{
    RS_playerHandleMessage(message, 0, 0);
}

// Draws Darth Vader, or Luke on a tauntaun, as a player, if he is to be seen.
void OBJtaunTaunPlayer::RS_draw(int mode)
{
    if (RS_isVisible())
        OBJtaunTaunLukeCharacter::RS_draw(mode);
}
