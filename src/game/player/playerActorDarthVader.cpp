// The classes PLAYERconfigEntryDarthVader, PLAYERactorDarthVader, PLAYERcameraFollowDarthVader, PLAYERcamManDarthVader and OBJdarthVaderPlayer.

class type_info;
#pragma implementation "PLAYERconfigEntryDarthVader"
#pragma implementation "PLAYERactorDarthVader"
#pragma implementation "PLAYERcameraFollowDarthVader"
#pragma implementation "PLAYERcamManDarthVader"
#pragma implementation "OBJdarthVaderPlayer"

#include "camera/camera.h"
#include "camera/camera_follow_actor.h"
#include "camera/player_camera.h"
#include "globals.h"
#include "math/vector.h"
#include "player/player.h"
#include "player/player_config.h"
#include "player/player_kinds.h"
#include "player_craft/craft_config.h"

// Sets every value of the settings of Darth Vader as a player on foot.
void PLAYERconfigEntryDarthVader::RS_setDefaults()
{
    PLAYERconfigEntryActor::RS_setDefaults();
    RS_setConfigName(this, "darthVader");

    float lowest_speed = RS_metresPerSecond(-4.0f);
    float usual_speed = 0.0f;
    float highest_speed = (10.0f * 1000.0f / 60.0f / 60.0f);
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
    cam_dist = 8.0f;
    look_around_pitch_min = -50.0f;
    look_around_pitch_max = 50.0f;
    look_around_turn_min = -65.0f;
    look_around_turn_max = 65.0f;
    unk_a0 = 80.0f;
    unk_a4 = 80.0f;
    tight_turn_roll_scale = 2.2f;
    tight_turn_yaw_scale = 2.2f;
    co_friction = 0.0f;
    co_reflectance = 0.1f;
    min_walking_speed = 0.4f;
    speed_step_1 = 0.2f;
    stand_speed = 0.2f;
    speed_step_3 = 1.7f;
    speed_step_4 = 3.0f;
    back_speed_step_2 = 0.4f;
    back_speed_step_1 = 0.2f;
    back_speed_step_3 = 2.0f;
    back_speed_step_4 = 4.2f;
    unk_f8 = 2.0f;
    side_walk_speed = 2.8f;
    side_run_speed = 3.8f;
    shows_start = 0;
    walks_all_ways = 0;
    RS_loadSettings();
}

// Sets up which buttons a player who is Darth Vader uses: those of every player on foot, but without the ones for jumping, looking around, crouching,
// aiming and the weapons that shoot.
void PLAYERactorDarthVader::RS_initControls()
{
    int no_axis = INPUT_NO_AXIS;

    PLAYERactor::RS_initControls();
    RS_getInput()->axis_indices[AXIS_JUMP] = no_axis;
    RS_getInput()->button_masks[BUTTON_JUMP] = 0;
    RS_getInput()->RS_setMask(BUTTON_SECOND_WEAPON, 0);
    RS_getInput()->RS_setMask(BUTTON_CHANGE_WEAPON, 0);
    RS_getInput()->axis_indices[AXIS_ROLL] = no_axis;
    RS_getInput()->RS_setMask(BUTTON_FIRE, 0);
    RS_getInput()->RS_setMask(BUTTON_AIM, 0);
    RS_getInput()->RS_setMask(BUTTON_SABER, 0);
    RS_getInput()->RS_setMask(BUTTON_LOCK, 0);
    RS_getInput()->axis_indices[AXIS_CROUCH] = no_axis;
    RS_getInput()->RS_setMask(BUTTON_ROLL, 0);
    RS_getInput()->axis_indices[AXIS_ROLL] = no_axis;
    RS_getInput()->RS_setMask(BUTTON_BLOCK, 0);
}

CAMERA *PLAYERcameraFollowDarthVader::RS_clone()
{
    PLAYERcameraFollowDarthVader *copy = new PLAYERcameraFollowDarthVader(*this);

    RS_cameraGiveId(copy);
    RS_cameraRegister(copy);
    copy->RS_onCloned();
    return copy;
}

// Works out where the camera that follows Darth Vader on foot should be: behind the target, along the direction it looks in. Without
// PLAYERS_CAMERA_FOLLOWS_PATH the camera of the base class (PLAYERcameraFollowActor) does it.
void PLAYERcameraFollowDarthVader::RS_getIdealTransform(const Transform *source, Transform *result)
{
    if (!(player_manager->flags & PLAYERS_CAMERA_FOLLOWS_PATH)) {
        PLAYERcameraFollowActor::RS_getIdealTransform(source, result);
        return;
    }
    if (!RS_getController()) {
        PLAYERcameraFollowActor::RS_getIdealTransform(source, result);
        return;
    }

    if (!source)
        *result = transform;
    else
        *result = *source;

    Transform target;
    RS_getControllerTransform(&target, 0);
    float distance = follow_distance * RS_getDistanceFactor();
    result->position.RS_setAlong(target.position, target.rotation[2], distance);
}

// How far away the cameras of Darth Vader or Luke on foot are. With PLAYERS_NEAR_CAMERA they are nearer, if nothing has changed the distance from
// that of his settings.
float PLAYERcamManDarthVader::RS_playerGetDistance()
{
    if (player_manager->flags & PLAYERS_NEAR_CAMERA && RS_getDistance() == RS_getPlayer()->RS_getConfig()->cam_dist)
        used_distance = player_manager->flags & PLAYERS_CAMERA_FOLLOWS_PATH ? 4.0f : 1.5f;
    else
        used_distance = distance;
    return used_distance;
}

// Sets up the camera that follows him: it stays behind a place 2 m above him and looks at one 1.5 m above him. With PLAYERS_NEAR_CAMERA it is nearer
// and lower.
void PLAYERcamManDarthVader::RS_initFollowCamera(CAMERAfollow *camera)
{
    Vec3 first;
    first.RS_set(0.0f, 2.0f, 0.0f);
    Vec3 second;
    second.RS_set(0.0f, 1.5f, 0.0f);

    if (player_manager->flags & PLAYERS_NEAR_CAMERA) {
        float old_value = distance;
        if (old_value == RS_getPlayer()->RS_getConfig()->cam_dist)
            used_distance = 1.5f;
        else
            used_distance = distance;
        if (player_manager->flags & PLAYERS_CAMERA_FOLLOWS_PATH) {
            first.u.values[1] = 2.0f;
            second.u.values[1] = 1.0f;
        } else {
            first.u.values[1] = 1.5f;
        }
    } else {
        used_distance = distance;
    }

    TAGpoint part;
    part.RS_setTarget(object_handle, -1, first);
    camera->RS_setController(part);
    camera->follow_distance = RS_playerGetDistance();
    camera->follow_speed = camera->full_follow_speed = RS_metresPerSecond(40.0f) * 1.5f;
    camera->follow_mode = FOLLOW_SPRING;
    camera->spring_stiffness *= 2.5f;
    if (player_manager->flags & PLAYERS_CAMERA_FOLLOWS_PATH)
        camera->spring_stiffness = 2.0f;
    part.RS_setTarget(object_handle, -1, second);
    camera->RS_setTarget(part);
}

void PLAYERcamManDarthVader::RS_initFollowCloseCamera(CAMERAfollow *camera)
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

void PLAYERcamManDarthVader::RS_initFollowFarCamera(CAMERAfollow *camera)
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
void PLAYERcamManDarthVader::RS_initCockpitCamera(CAMERAfollow *camera)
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

// Darth Vader as a player starts or stops walking, by his speed. The animation for walking goes on as fast as he does.
void OBJdarthVaderPlayer::RS_updateActorState(const Transform *transform)
{
    switch ((unsigned int)RS_getActorState()) {
    case ACTOR_STANDS:
        if (transform->speed >= RS_getActorConfig()->stand_speed)
            RS_changeActorState(ACTOR_WALKS, transform, 0);
        break;
    case ACTOR_WALKS:
        if (transform->speed < RS_getActorConfig()->stand_speed) {
            RS_changeActorState(ACTOR_STANDS, transform, 0);
        } else {
            int animation = RS_getWalkAnimation();
            float speed = transform->speed;

            if (speed > RS_getConfigMaxSpeed())
                speed = RS_getConfigMaxSpeed();
            RS_astPlay(*this, animation, speed, 3);
            RS_astSetSpeed(*this, speed, 3);
        }
        break;
    case ACTOR_STATE_2:
        break;
    }
}

// Does nothing: he always holds the light saber.
void PLAYERactorDarthVader::RS_removeHeldWeapon(int)
{
}

int PLAYERactorDarthVader::RS_getMuzzleNode()
{
    return -1;
}

int PLAYERcameraFollowDarthVader::RS_getDefaultPriority()
{
    return 2;
}

PLAYER *PLAYERcamManDarthVader::RS_getPlayerConst()
{
    return actor;
}

PLAYER *PLAYERcamManDarthVader::RS_getPlayer()
{
    return actor;
}

void PLAYERcamManDarthVader::RS_setPlayer(PLAYER *player)
{
    actor = dynamic_cast<PLAYERactorDarthVader *>(player);
}

Vec3 *PLAYERcamManDarthVader::RS_getLookAngles()
{
    return &look_angles;
}

void OBJdarthVaderPlayer::RS_setActorState(ActorState value)
{
    actor_state = value;
}

// Darth Vader, or Luke on a tauntaun, as a player: tells the weapon that he holds who he is.
void OBJdarthVaderPlayer::RS_onWeaponChanged()
{
    if (RS_characterGetWeapon(RS_getCharacter()))
        RS_characterGetWeapon(RS_getCharacter())->RS_giveToPlayer(this, 0, 0);
}

PLAYERconfigEntryDarthVader::PLAYERconfigEntryDarthVader()
{
    RS_setDefaults();
}

PLAYERconfigEntryDarthVader::~PLAYERconfigEntryDarthVader()
{
}

PLAYERactorDarthVader::~PLAYERactorDarthVader()
{
}

void PLAYERactorDarthVader::RS_createCameraManager()
{
    camera_manager = new PLAYERcamManDarthVader;
    RS_getCameraManager()->RS_init(this);
}

// He starts without weapons in his list, since he always has the light saber.
void PLAYERactorDarthVader::RS_giveStartWeapons()
{
    RS_getWeaponTypes()->RS_clear();

    int *amount = amounts;

    for (int i = 0; i < ACTOR_WEAPON_COUNT; i++)
        *amount++ = -1;
}

void PLAYERcameraFollowDarthVader::operator=(const PLAYERcameraFollowDarthVader &other)
{
    PLAYERcameraFollowActor::operator=(other);
}

// The camera starts like that of every player on foot. With PLAYERS_CAMERA_FOLLOWS_PATH it also goes along the way that he has gone.
void PLAYERcameraFollowDarthVader::RS_reset()
{
    PLAYERcameraFollowActor::RS_reset();
    if (player_manager->flags & PLAYERS_CAMERA_FOLLOWS_PATH)
        follows_crumbs = 1;
}

// The camera that follows Darth Vader or Luke on foot, for one frame: it looks at a place above him. PLAYERS_NEAR_CAMERA puts that place lower.
void PLAYERcameraFollowDarthVader::RS_update(float seconds)
{
    Vec3 offset;

    offset.RS_set(0.0f, 2.0f, 0.0f);
    if (player_manager->flags & PLAYERS_NEAR_CAMERA)
        offset.u.values[1] = 1.7f;
    RS_setControllerOffset(&offset);
    PLAYERcameraFollowActor::RS_update(seconds);
}

PLAYERcamManDarthVader::PLAYERcamManDarthVader()
{
    used_distance = 0.0f;
    look_angles.RS_clear();
}

PLAYERcamManDarthVader::~PLAYERcamManDarthVader()
{
}

PLAYERcamera *PLAYERcamManDarthVader::RS_createFollowCamera()
{
    PLAYERcameraFollowDarthVader *camera = new PLAYERcameraFollowDarthVader;

    RS_cameraGiveId(camera);
    camera->RS_init();
    camera->player_handle = object_handle;
    RS_initFollowCamera(camera);
    return camera;
}

OBJdarthVaderPlayer *OBJdarthVaderPlayer::RS_create(int type)
{
    return new OBJdarthVaderPlayer(type);
}

// Darth Vader as a player is removed from the level: first what belongs to the player and to his character.
void OBJdarthVaderPlayer::RS_delete()
{
    static_cast<PLAYER *>(this)->RS_free();
    static_cast<OBJcharacter *>(this)->RS_free();
    RS_freeModel();
    delete this;
}

// Darth Vader comes into the level as a player: he gets his model and his cape, and the targeting computer goes on.
int OBJdarthVaderPlayer::RS_initPlayer(int player)
{
    RS_initModel();
    RS_setUpPlayer(player);
    RS_createCape();
    RS_targetCompTurnOn(&target_computer_switch, this->player, TARGET_COMPUTER_ON_FOOT);

    R3Object &object = *this;

    object.tree_item = RS_collideAddObject(&object);
    RS_objectFindRooms(&object);
    return 1;
}

// Darth Vader, or Luke on a tauntaun, as a player: starts his animations.
void OBJdarthVaderPlayer::RS_initAnimation()
{
    PLAYERactorDarthVader::RS_initAnimation();
    RS_astStartPlaying(*this);
}

// Does nothing: the animations go with the character.
void OBJdarthVaderPlayer::RS_freeAnimation()
{
    PLAYER::RS_freeAnimation();
}

// Darth Vader, or Luke on a tauntaun, as a player: sets himself up like every player on foot.
void OBJdarthVaderPlayer::RS_resetActorState(int kind)
{
    PLAYERactorDarthVader::RS_resetActorState(kind);
}

// Darth Vader as a player: what he does now. Starts the animation for standing or walking.
void OBJdarthVaderPlayer::RS_changeActorState(ActorState state, const Transform *transform, int play_flags)
{
    actor_state = state;
    switch (RS_getActorState()) {
    case ACTOR_STANDS:
        RS_astPlay(*this, RS_getStandAnimation(), 1.0f, play_flags);
        break;
    case ACTOR_WALKS:
        RS_astPlay(*this, RS_getWalkAnimation(), transform ? transform->speed : this->transform.speed, play_flags | 3);
        break;
    }
}

// Darth Vader, or Luke on a tauntaun, as a player: everything for one frame, first what the player does and then his character.
void OBJdarthVaderPlayer::RS_update()
{
    RS_updatePlayer(frame_seconds);
    OBJdarthVadarCharacter::RS_update();
}

void OBJdarthVaderPlayer::RS_applyVelocity()
{
    RS_moveByVelocity(1, frame_seconds);
}

int OBJdarthVaderPlayer::RS_handleMessage(Message *message)
{
    RS_playerHandleMessage(message, 0, 0);
}

// Draws Darth Vader, or Luke on a tauntaun, as a player, if he is to be seen.
void OBJdarthVaderPlayer::RS_draw(int mode)
{
    if (RS_isVisible())
        OBJdarthVadarCharacter::RS_draw(mode);
}
