// The classes OBJlukePlayerBase, PLAYERconfigEntryLuke, PLAYERconfigEntryLeia, PLAYERactorLuke, PLAYERcameraFollowLuke and more.

class type_info;
#pragma implementation "OBJlukePlayerBase"
#pragma implementation "PLAYERactorLuke"
#pragma implementation "PLAYERconfigEntryLuke"
#pragma implementation "PLAYERconfigEntryLeia"
#pragma implementation "PLAYERcameraFollowLuke"
#pragma implementation "PLAYERcamManLuke"
#pragma implementation "OBJlukeCharacterIK"
#pragma implementation "OBJlukeSnowSpeederCharacterIK"
#pragma implementation "OBJlukeStormTrooperCharacterIK"
#pragma implementation "OBJlukeStormTrooperNHCharacterIK"
#pragma implementation "OBJlukeDantooineCharacterIK"
#pragma implementation "OBJlukeDagobahCharacterIK"
#pragma implementation "OBJlukeEndorJediCharacterIK"
#pragma implementation "OBJlukeFarmboyCharacterIK"
#pragma implementation "OBJlukeFarmboyRegBeltCharacterIK"
#pragma implementation "OBJlukeJediCharacterIK"
#pragma implementation "OBJlukeYavinCharacterIK"
#pragma implementation "OBJlukeEndorCharacterIK"
#pragma implementation "OBJlukeRalltiirCharacterIK"
#pragma implementation "OBJlukePilotCharacterIK"
#pragma implementation "OBJwedgeCharacterIK"
#pragma implementation "OBJleiaCharacterIK"
#pragma implementation "OBJleiaBespinCharacterIK"
#pragma implementation "OBJhanCharacterIK"
#pragma implementation "OBJhanEndorCharacterIK"
#pragma implementation "OBJhanEmpireCharacterIK"

#include "camera/camera.h"
#include "camera/camera_follow_actor.h"
#include "camera/player_camera.h"
#include "characters/character.h"
#include "globals.h"
#include "math/vector.h"
#include "math_asm.h"
#include "player/input.h"
#include "player/player.h"
#include "player/player_config.h"
#include "player_craft/craft_config.h"

template <class CHARACTER>
inline OBJwedgeCharacterIK<CHARACTER>::~OBJwedgeCharacterIK()
{
}

// Sets every value of the settings of Luke as a player on foot.
void PLAYERconfigEntryLuke::RS_setDefaults()
{
    PLAYERconfigEntryActor::RS_setDefaults();
    RS_setConfigName(this, "lukeCharacter");

    float lowest_speed = RS_metresPerSecond(-4.0f);
    float usual_speed = 0.0f;
    float highest_speed = 6.3f;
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
    RS_loadSettings();
}

// Sets every value of the settings of Leia as a player on foot.
void PLAYERconfigEntryLeia::RS_setDefaults()
{
    PLAYERconfigEntryActor::RS_setDefaults();
    RS_setConfigName(this, "leiaBespin");

    float lowest_speed = RS_metresPerSecond(-4.0f);
    float usual_speed = 0.0f;
    float highest_speed = 6.3f;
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
    speed_step_3 = 2.15f;
    speed_step_4 = 3.0f;
    back_speed_step_2 = 0.4f;
    back_speed_step_1 = 0.2f;
    back_speed_step_3 = 2.0f;
    back_speed_step_4 = 4.2f;
    unk_f8 = 2.0f;
    side_walk_speed = 2.8f;
    side_run_speed = 3.8f;
    can_jump_twice = 0;
    RS_loadSettings();
}

// Changes what a player who is Luke, Leia, Han or Wedge does, and starts the animation for it. When he begins to stand: one for holding his weapon up, for holding the
// light saber, or one of two others at random. While he stands with the light saber and nobody has touched the controls for four seconds, he plays with it now and then.
// transform: his speed is that of the animation for walking; 0: the one of his own.
void PLAYERactorLuke::RS_changeActorState(ActorState state, const Transform *transform, int play_flags)
{
    if (state == RS_getActorState() && state != ACTOR_STANDS)
        return;
    if (RS_isAnimationLocked())
        return;

    ActorState last_state = RS_getActorState();

    actor_state = state;
    switch (RS_getActorState()) {
    case ACTOR_STANDS: {
        int starts = 1;
        OBJcharacterWeaponLightSaber *saber = RS_characterGetLightSaber(RS_getCharacter());

        if (saber && !RS_getCharacter()->RS_isStriking() && !RS_astHasOverlay(*RS_getAnimationConst())) {
            OBJcharacterType2 *own_character = dynamic_cast<OBJcharacterType2 *>(RS_getCharacter());

            if (own_character && own_character->RS_isActive()) {
                starts = 0;
            } else if (!RS_getIdleState()) {
                if (RS_getPlayTime() > 5.0f && RS_getInput()->button_up_times[BUTTON_SABER] < 4.0f) {
                    starts = 0;
                    RS_astPlay(*RS_getAnimationConst(), 44, 1.0f, play_flags);
                    RS_setIdleState(2);
                }
            } else {
                starts = 0;
                if (RS_getIdleState() == 1 && RS_astGetProgress(RS_getAnimationConst()) >= 1.0f) {
                    RS_astPlay(*RS_getAnimationConst(), 44, 1.0f, play_flags);
                    RS_setIdleState(2);
                } else if (RS_getIdleState() == 2 && RS_getInput()->button_up_times[BUTTON_SABER] > 5.0f) {
                    starts = 1;
                    RS_setIdleState(0);
                }
            }
        }
        if (starts) {
            if (!RS_isAiming()) {
                if (saber) {
                    RS_astPlay(*RS_getAnimationConst(), 66, 1.0f, play_flags);
                } else if (last_state != RS_getActorState()) {
                    if (RS_randFloat() <= 0.5f || type == PLAYER_TYPE_WEDGE)
                        RS_astPlay(*RS_getAnimationConst(), 0, 1.0f, play_flags);
                    else
                        RS_astPlay(*RS_getAnimationConst(), 68, 1.0f, play_flags);
                }
            } else {
                RS_astPlay(*RS_getAnimationConst(), 1, 1.0f, play_flags);
            }
            RS_setIdleState(0);
        }
        break;
    }
    case ACTOR_WALKS:
        RS_astPlay(*RS_getAnimationConst(), 4, transform ? transform->speed : RS_getTransform()->speed, play_flags | 1);
        break;
    }
}

// A player who is Luke, Leia, Han or Wedge gets the animation that fits how fast and which way he moves: he stands, walks or runs forwards; while he aims or looks at a
// target he can also go backwards or to the side. Each kind of animation has a highest speed.
void PLAYERactorLuke::RS_updateActorState(const Transform *transform)
{
    if (RS_isAnimationLocked())
        return;

    int flags = 1; // for RS_astPlay
    float speed = transform->speed;

    switch ((unsigned int)RS_getActorState()) {
    case ACTOR_STANDS:
        if (transform->speed >= RS_getStandSpeed())
            RS_changeActorState(ACTOR_WALKS, transform, 0);
        else
            RS_changeActorState(ACTOR_STANDS, transform, 0);
        break;
    case ACTOR_WALKS: {
        if (transform->speed < RS_getStandSpeed()) {
            RS_changeActorState(ACTOR_STANDS, transform, 0);
            break;
        }

        Vec3 direction = transform->velocity;
        int number;

        RS_vec3Normalize(&direction);

        float angle = RS_abs(RS_toDegrees(RS_acos(direction.RS_dot(transform->rotation[2]))));

        if (angle > 45.0f && (RS_isAiming() || RS_getInput()->RS_getAxis(AXIS_ROLL) != 0.0f)) {
            if (angle > 135.0f) {
                if (transform->speed < RS_getBackSpeedStep2()) {
                    number = 3;
                } else if (transform->speed < RS_getBackSpeedStep3()) {
                    number = 5;
                } else {
                    number = 7;
                    if (speed > RS_getBackSpeedStep4())
                        speed = RS_getBackSpeedStep4();
                }
                flags |= 2;
            } else {
                int is_x = transform->velocity.RS_dot(transform->rotation[0]) > 0.0f;

                if (transform->speed < RS_getSideWalkSpeed()) {
                    number = is_x ? 11 : 12;
                } else {
                    number = is_x ? 13 : 14;
                    if (speed > RS_getSideRunSpeed())
                        speed = RS_getSideRunSpeed();
                }
                flags &= ~1;
                flags |= 4;
                if (!is_x)
                    speed *= 0.9f;
            }
        } else {
            int is_on_stairs = 0;

            if (type == PLAYER_TYPE_HAN_ENDOR && RS_footstepIsOnStairs(RS_getTransform()))
                is_on_stairs = 1;
            if (transform->speed < RS_getWalkSpeed())
                number = 2;
            else if (transform->speed < RS_getSpeedStep3())
                number = 4;
            else if (transform->speed < RS_getSpeedStep4() || is_on_stairs)
                number = 6;
            else
                number = 8;
            flags |= 2;
        }
        RS_astPlay(*RS_getAnimationConst(), number, speed, flags);
        RS_astSetSpeed(*RS_getAnimationConst(), speed, flags | 2);
        break;
    }
    case ACTOR_CLIMBS:
        RS_astPlay(*RS_getAnimationConst(), 32, 1.0f, 0);
        break;
    case ACTOR_JUMPS:
    case ACTOR_FALLS:
    case ACTOR_CROUCHES:
    case ACTOR_ROLLS:
        break;
    }
}

CAMERA *PLAYERcameraFollowLuke::RS_clone()
{
    PLAYERcameraFollowLuke *copy = new PLAYERcameraFollowLuke(*this);

    RS_cameraGiveId(copy);
    RS_cameraRegister(copy);
    copy->RS_onCloned();
    return copy;
}

// Works out where the camera that follows Darth Vader on foot should be: behind the target, along the direction it looks in. Without
// PLAYERS_CAMERA_FOLLOWS_PATH the camera of the base class (PLAYERcameraFollowActor) does it.
void PLAYERcameraFollowLuke::RS_getIdealTransform(const Transform *source, Transform *result)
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
float PLAYERcamManLuke::RS_playerGetDistance()
{
    if (player_manager->flags & PLAYERS_NEAR_CAMERA && RS_getDistance() == RS_getPlayer()->RS_getConfig()->cam_dist)
        used_distance = player_manager->flags & PLAYERS_CAMERA_FOLLOWS_PATH ? 4.0f : 1.5f;
    else
        used_distance = distance;
    return used_distance;
}

// Sets up the camera that follows him: it stays behind a place 2 m above him and looks at one 1.5 m above him. With PLAYERS_NEAR_CAMERA it is nearer
// and lower.
void PLAYERcamManLuke::RS_initFollowCamera(CAMERAfollow *camera)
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

void PLAYERcamManLuke::RS_initFollowCloseCamera(CAMERAfollow *camera)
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

void PLAYERcamManLuke::RS_initFollowFarCamera(CAMERAfollow *camera)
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
void PLAYERcamManLuke::RS_initCockpitCamera(CAMERAfollow *camera)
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

template <> void LukeSnowSpeederPlayer::RS_setGrenadeCount(int ammo)
{
    if (RS_getActorConfig()->has_grenades == 0)
        RS_getActorConfig()->has_grenades = 1;

    if (grenades) {
        if (ammo >= 0) {
            grenades->RS_setMaxAmmo(ammo);
            grenades->ammo = ammo;
        } else {
            grenades->ammo = (int)grenades->RS_getMaxAmmo();
        }
        return;
    }

    if (ammo >= 0) {
        GrenadeParams params;

        for (unsigned int i = 0; i < 4; i++)
            params.unk_0[i] = 100;
        params.unk_10 = 10.0f;
        params.max_ammo = ammo;
        grenades = new WPNPlayerGrenade(*this, this, &params);
    } else {
        grenades = new WPNPlayerGrenade(*this, this, 0);
    }
    RS_ownerSetWeaponSlot(this, 2, grenades, 1);
}

template <> int LukeSnowSpeederPlayer::RS_initPlayer(int index)
{
    RS_getCharacter()->RS_init();
    RS_setUpPlayer(index);
    own_character->RS_createCape();
    grenades = 0;

    if (RS_getActorConfig()->has_grenades != 0) {
        int amount = player_grenade_counts[index];
        if (type == PLAYER::PLAYER_TYPE_LUKE_SNOW_SPEEDER)
            amount = 2;

        if (amount > 0)
            RS_setGrenadeCount(amount);
        else if (amount < 0)
            RS_setGrenadeCount(-1);
    }

    RS_targetCompTurnOn(&target_computer_switch, this->player, TARGET_COMPUTER_ON_FOOT);

    R3Object &actor = *this;
    actor.tree_item = RS_collideAddObject(&actor);
    RS_objectFindRooms(&actor);
    return 1;
}

template <class CHARACTER>
inline OBJwedgeCharacterIK<CHARACTER>::OBJwedgeCharacterIK(int type) : CHARACTER(type)
{
}

template <> LukeSnowSpeederPlayer *LukeSnowSpeederPlayer::RS_create(int object_type)
{
    return new LukeSnowSpeederPlayer(object_type);
}

template <> int LukeSnowSpeederPlayer::RS_handleMessage(Message *message)
{
    int handled;

    if (!RS_isActive() || message->type != MESSAGE_LASER_HIT || (RS_partHandleMessage(message, &handled), !handled))
        RS_playerHandleMessage(message, 0, 0);
}

template <> void LukeSnowSpeederPlayer::RS_onWeaponChanged()
{
    if (RS_characterGetWeapon(RS_getCharacter())) {
        RS_characterGetWeapon(RS_getCharacter())->RS_giveToPlayer(this, 0, 0);
        RS_characterGetWeapon(RS_getCharacter())->RS_addAmmo((float)amounts[RS_characterGetWeapon(RS_getCharacter())->weapon_type], 1);
    }
}

template <> void LukeSnowSpeederPlayer::RS_updateGrenades(float)
{
    RS_characterUpdateThrow(*this, 0.0f);

    if (grenades && grenades->ammo) {
        if (RS_getState() == THROW_NONE) {
            if (RS_canThrowGrenade() && RS_getInput()->RS_getFirstTrigger() != 0.0f) {
                RS_setAiming(0);
                RS_stopAiming();
                RS_characterThrowGrenade(*this);
            }
        } else if (RS_getState() == THROW_RELEASED) {
            R3Object *target = RS_handleToObject(grenade_handle);

            if (target)
                grenades->RS_throw(&target->transform, 0);
            else
                grenades->RS_throw(0, 0);
            throw_state = THROW_ENDING;
        }
    }
}

template <> void LukeStormTrooperPlayer::RS_setGrenadeCount(int ammo)
{
    if (RS_getActorConfig()->has_grenades == 0)
        RS_getActorConfig()->has_grenades = 1;

    if (grenades) {
        if (ammo >= 0) {
            grenades->RS_setMaxAmmo(ammo);
            grenades->ammo = ammo;
        } else {
            grenades->ammo = (int)grenades->RS_getMaxAmmo();
        }
        return;
    }

    if (ammo >= 0) {
        GrenadeParams params;

        for (unsigned int i = 0; i < 4; i++)
            params.unk_0[i] = 100;
        params.unk_10 = 10.0f;
        params.max_ammo = ammo;
        grenades = new WPNPlayerGrenade(*this, this, &params);
    } else {
        grenades = new WPNPlayerGrenade(*this, this, 0);
    }
    RS_ownerSetWeaponSlot(this, 2, grenades, 1);
}

template <> int LukeStormTrooperPlayer::RS_initPlayer(int index)
{
    RS_getCharacter()->RS_init();
    RS_setUpPlayer(index);
    own_character->RS_createCape();
    grenades = 0;

    if (RS_getActorConfig()->has_grenades != 0) {
        int amount = player_grenade_counts[index];
        if (type == PLAYER::PLAYER_TYPE_LUKE_SNOW_SPEEDER)
            amount = 2;

        if (amount > 0)
            RS_setGrenadeCount(amount);
        else if (amount < 0)
            RS_setGrenadeCount(-1);
    }

    RS_targetCompTurnOn(&target_computer_switch, this->player, TARGET_COMPUTER_ON_FOOT);

    R3Object &actor = *this;
    actor.tree_item = RS_collideAddObject(&actor);
    RS_objectFindRooms(&actor);
    return 1;
}

template <> LukeStormTrooperPlayer *LukeStormTrooperPlayer::RS_create(int object_type)
{
    return new LukeStormTrooperPlayer(object_type);
}

template <> int LukeStormTrooperPlayer::RS_handleMessage(Message *message)
{
    int handled;

    if (!RS_isActive() || message->type != MESSAGE_LASER_HIT || (RS_partHandleMessage(message, &handled), !handled))
        RS_playerHandleMessage(message, 0, 0);
}

template <> void LukeStormTrooperPlayer::RS_onWeaponChanged()
{
    if (RS_characterGetWeapon(RS_getCharacter())) {
        RS_characterGetWeapon(RS_getCharacter())->RS_giveToPlayer(this, 0, 0);
        RS_characterGetWeapon(RS_getCharacter())->RS_addAmmo((float)amounts[RS_characterGetWeapon(RS_getCharacter())->weapon_type], 1);
    }
}

template <> void LukeStormTrooperPlayer::RS_updateGrenades(float)
{
    RS_characterUpdateThrow(*this, 0.0f);

    if (grenades && grenades->ammo) {
        if (RS_getState() == THROW_NONE) {
            if (RS_canThrowGrenade() && RS_getInput()->RS_getFirstTrigger() != 0.0f) {
                RS_setAiming(0);
                RS_stopAiming();
                RS_characterThrowGrenade(*this);
            }
        } else if (RS_getState() == THROW_RELEASED) {
            R3Object *target = RS_handleToObject(grenade_handle);

            if (target)
                grenades->RS_throw(&target->transform, 0);
            else
                grenades->RS_throw(0, 0);
            throw_state = THROW_ENDING;
        }
    }
}

template <> void LukeStormTrooperNHPlayer::RS_setGrenadeCount(int ammo)
{
    if (RS_getActorConfig()->has_grenades == 0)
        RS_getActorConfig()->has_grenades = 1;

    if (grenades) {
        if (ammo >= 0) {
            grenades->RS_setMaxAmmo(ammo);
            grenades->ammo = ammo;
        } else {
            grenades->ammo = (int)grenades->RS_getMaxAmmo();
        }
        return;
    }

    if (ammo >= 0) {
        GrenadeParams params;

        for (unsigned int i = 0; i < 4; i++)
            params.unk_0[i] = 100;
        params.unk_10 = 10.0f;
        params.max_ammo = ammo;
        grenades = new WPNPlayerGrenade(*this, this, &params);
    } else {
        grenades = new WPNPlayerGrenade(*this, this, 0);
    }
    RS_ownerSetWeaponSlot(this, 2, grenades, 1);
}

template <> int LukeStormTrooperNHPlayer::RS_initPlayer(int index)
{
    RS_getCharacter()->RS_init();
    RS_setUpPlayer(index);
    own_character->RS_createCape();
    grenades = 0;

    if (RS_getActorConfig()->has_grenades != 0) {
        int amount = player_grenade_counts[index];
        if (type == PLAYER::PLAYER_TYPE_LUKE_SNOW_SPEEDER)
            amount = 2;

        if (amount > 0)
            RS_setGrenadeCount(amount);
        else if (amount < 0)
            RS_setGrenadeCount(-1);
    }

    RS_targetCompTurnOn(&target_computer_switch, this->player, TARGET_COMPUTER_ON_FOOT);

    R3Object &actor = *this;
    actor.tree_item = RS_collideAddObject(&actor);
    RS_objectFindRooms(&actor);
    return 1;
}

template <> LukeStormTrooperNHPlayer *LukeStormTrooperNHPlayer::RS_create(int object_type)
{
    return new LukeStormTrooperNHPlayer(object_type);
}

extern "C" {

void OBJlukePlayerBase__OBJlukeStormTrooperNHCharacterIK__RS_handleMessage(LukeStormTrooperNHPlayer *player, Message *message)
{
    int handled;

    if (!player->RS_isActive() || message->type != MESSAGE_LASER_HIT || (player->RS_partHandleMessage(message, &handled), !handled))
        player->RS_playerHandleMessage(message, 0, 0);
}

}

template <> void LukeStormTrooperNHPlayer::RS_onWeaponChanged()
{
    if (RS_characterGetWeapon(RS_getCharacter())) {
        RS_characterGetWeapon(RS_getCharacter())->RS_giveToPlayer(this, 0, 0);
        RS_characterGetWeapon(RS_getCharacter())->RS_addAmmo((float)amounts[RS_characterGetWeapon(RS_getCharacter())->weapon_type], 1);
    }
}

template <> void LukeStormTrooperNHPlayer::RS_updateGrenades(float)
{
    RS_characterUpdateThrow(*this, 0.0f);

    if (grenades && grenades->ammo) {
        if (RS_getState() == THROW_NONE) {
            if (RS_canThrowGrenade() && RS_getInput()->RS_getFirstTrigger() != 0.0f) {
                RS_setAiming(0);
                RS_stopAiming();
                RS_characterThrowGrenade(*this);
            }
        } else if (RS_getState() == THROW_RELEASED) {
            R3Object *target = RS_handleToObject(grenade_handle);

            if (target)
                grenades->RS_throw(&target->transform, 0);
            else
                grenades->RS_throw(0, 0);
            throw_state = THROW_ENDING;
        }
    }
}

template <> void LukeDantooinePlayer::RS_setGrenadeCount(int ammo)
{
    if (RS_getActorConfig()->has_grenades == 0)
        RS_getActorConfig()->has_grenades = 1;

    if (grenades) {
        if (ammo >= 0) {
            grenades->RS_setMaxAmmo(ammo);
            grenades->ammo = ammo;
        } else {
            grenades->ammo = (int)grenades->RS_getMaxAmmo();
        }
        return;
    }

    if (ammo >= 0) {
        GrenadeParams params;

        for (unsigned int i = 0; i < 4; i++)
            params.unk_0[i] = 100;
        params.unk_10 = 10.0f;
        params.max_ammo = ammo;
        grenades = new WPNPlayerGrenade(*this, this, &params);
    } else {
        grenades = new WPNPlayerGrenade(*this, this, 0);
    }
    RS_ownerSetWeaponSlot(this, 2, grenades, 1);
}

template <> int LukeDantooinePlayer::RS_initPlayer(int index)
{
    RS_getCharacter()->RS_init();
    RS_setUpPlayer(index);
    own_character->RS_createCape();
    grenades = 0;

    if (RS_getActorConfig()->has_grenades != 0) {
        int amount = player_grenade_counts[index];
        if (type == PLAYER::PLAYER_TYPE_LUKE_SNOW_SPEEDER)
            amount = 2;

        if (amount > 0)
            RS_setGrenadeCount(amount);
        else if (amount < 0)
            RS_setGrenadeCount(-1);
    }

    RS_targetCompTurnOn(&target_computer_switch, this->player, TARGET_COMPUTER_ON_FOOT);

    R3Object &actor = *this;
    actor.tree_item = RS_collideAddObject(&actor);
    RS_objectFindRooms(&actor);
    return 1;
}

template <> LukeDantooinePlayer *LukeDantooinePlayer::RS_create(int object_type)
{
    return new LukeDantooinePlayer(object_type);
}

extern "C" {

void OBJlukePlayerBase__OBJlukeDantooineCharacterIK__RS_handleMessage(LukeDantooinePlayer *player, Message *message)
{
    int handled;

    if (!player->RS_isActive() || message->type != MESSAGE_LASER_HIT || (player->RS_partHandleMessage(message, &handled), !handled))
        player->RS_playerHandleMessage(message, 0, 0);
}

}

template <> void LukeDantooinePlayer::RS_onWeaponChanged()
{
    if (RS_characterGetWeapon(RS_getCharacter())) {
        RS_characterGetWeapon(RS_getCharacter())->RS_giveToPlayer(this, 0, 0);
        RS_characterGetWeapon(RS_getCharacter())->RS_addAmmo((float)amounts[RS_characterGetWeapon(RS_getCharacter())->weapon_type], 1);
    }
}

template <> void LukeDantooinePlayer::RS_updateGrenades(float)
{
    RS_characterUpdateThrow(*this, 0.0f);

    if (grenades && grenades->ammo) {
        if (RS_getState() == THROW_NONE) {
            if (RS_canThrowGrenade() && RS_getInput()->RS_getFirstTrigger() != 0.0f) {
                RS_setAiming(0);
                RS_stopAiming();
                RS_characterThrowGrenade(*this);
            }
        } else if (RS_getState() == THROW_RELEASED) {
            R3Object *target = RS_handleToObject(grenade_handle);

            if (target)
                grenades->RS_throw(&target->transform, 0);
            else
                grenades->RS_throw(0, 0);
            throw_state = THROW_ENDING;
        }
    }
}

template <> void LukeDagobahPlayer::RS_setGrenadeCount(int ammo)
{
    if (RS_getActorConfig()->has_grenades == 0)
        RS_getActorConfig()->has_grenades = 1;

    if (grenades) {
        if (ammo >= 0) {
            grenades->RS_setMaxAmmo(ammo);
            grenades->ammo = ammo;
        } else {
            grenades->ammo = (int)grenades->RS_getMaxAmmo();
        }
        return;
    }

    if (ammo >= 0) {
        GrenadeParams params;

        for (unsigned int i = 0; i < 4; i++)
            params.unk_0[i] = 100;
        params.unk_10 = 10.0f;
        params.max_ammo = ammo;
        grenades = new WPNPlayerGrenade(*this, this, &params);
    } else {
        grenades = new WPNPlayerGrenade(*this, this, 0);
    }
    RS_ownerSetWeaponSlot(this, 2, grenades, 1);
}

template <> int LukeDagobahPlayer::RS_initPlayer(int index)
{
    RS_getCharacter()->RS_init();
    RS_setUpPlayer(index);
    own_character->RS_createCape();
    grenades = 0;

    if (RS_getActorConfig()->has_grenades != 0) {
        int amount = player_grenade_counts[index];
        if (type == PLAYER::PLAYER_TYPE_LUKE_SNOW_SPEEDER)
            amount = 2;

        if (amount > 0)
            RS_setGrenadeCount(amount);
        else if (amount < 0)
            RS_setGrenadeCount(-1);
    }

    RS_targetCompTurnOn(&target_computer_switch, this->player, TARGET_COMPUTER_ON_FOOT);

    R3Object &actor = *this;
    actor.tree_item = RS_collideAddObject(&actor);
    RS_objectFindRooms(&actor);
    return 1;
}

template <> LukeDagobahPlayer *LukeDagobahPlayer::RS_create(int object_type)
{
    return new LukeDagobahPlayer(object_type);
}

extern "C" {

void OBJlukePlayerBase__OBJlukeDagobahCharacterIK__RS_handleMessage(LukeDagobahPlayer *player, Message *message)
{
    int handled;

    if (!player->RS_isActive() || message->type != MESSAGE_LASER_HIT || (player->RS_partHandleMessage(message, &handled), !handled))
        player->RS_playerHandleMessage(message, 0, 0);
}

}

template <> void LukeDagobahPlayer::RS_onWeaponChanged()
{
    if (RS_characterGetWeapon(RS_getCharacter())) {
        RS_characterGetWeapon(RS_getCharacter())->RS_giveToPlayer(this, 0, 0);
        RS_characterGetWeapon(RS_getCharacter())->RS_addAmmo((float)amounts[RS_characterGetWeapon(RS_getCharacter())->weapon_type], 1);
    }
}

template <> void LukeDagobahPlayer::RS_updateGrenades(float)
{
    RS_characterUpdateThrow(*this, 0.0f);

    if (grenades && grenades->ammo) {
        if (RS_getState() == THROW_NONE) {
            if (RS_canThrowGrenade() && RS_getInput()->RS_getFirstTrigger() != 0.0f) {
                RS_setAiming(0);
                RS_stopAiming();
                RS_characterThrowGrenade(*this);
            }
        } else if (RS_getState() == THROW_RELEASED) {
            R3Object *target = RS_handleToObject(grenade_handle);

            if (target)
                grenades->RS_throw(&target->transform, 0);
            else
                grenades->RS_throw(0, 0);
            throw_state = THROW_ENDING;
        }
    }
}

template <> void LukeEndorJediPlayer::RS_setGrenadeCount(int ammo)
{
    if (RS_getActorConfig()->has_grenades == 0)
        RS_getActorConfig()->has_grenades = 1;

    if (grenades) {
        if (ammo >= 0) {
            grenades->RS_setMaxAmmo(ammo);
            grenades->ammo = ammo;
        } else {
            grenades->ammo = (int)grenades->RS_getMaxAmmo();
        }
        return;
    }

    if (ammo >= 0) {
        GrenadeParams params;

        for (unsigned int i = 0; i < 4; i++)
            params.unk_0[i] = 100;
        params.unk_10 = 10.0f;
        params.max_ammo = ammo;
        grenades = new WPNPlayerGrenade(*this, this, &params);
    } else {
        grenades = new WPNPlayerGrenade(*this, this, 0);
    }
    RS_ownerSetWeaponSlot(this, 2, grenades, 1);
}

template <> int LukeEndorJediPlayer::RS_initPlayer(int index)
{
    RS_getCharacter()->RS_init();
    RS_setUpPlayer(index);
    own_character->RS_createCape();
    grenades = 0;

    if (RS_getActorConfig()->has_grenades != 0) {
        int amount = player_grenade_counts[index];
        if (type == PLAYER::PLAYER_TYPE_LUKE_SNOW_SPEEDER)
            amount = 2;

        if (amount > 0)
            RS_setGrenadeCount(amount);
        else if (amount < 0)
            RS_setGrenadeCount(-1);
    }

    RS_targetCompTurnOn(&target_computer_switch, this->player, TARGET_COMPUTER_ON_FOOT);

    R3Object &actor = *this;
    actor.tree_item = RS_collideAddObject(&actor);
    RS_objectFindRooms(&actor);
    return 1;
}

template <> LukeEndorJediPlayer *LukeEndorJediPlayer::RS_create(int object_type)
{
    return new LukeEndorJediPlayer(object_type);
}

extern "C" {

void OBJlukePlayerBase__OBJlukeEndorJediCharacterIK__RS_handleMessage(LukeEndorJediPlayer *player, Message *message)
{
    int handled;

    if (!player->RS_isActive() || message->type != MESSAGE_LASER_HIT || (player->RS_partHandleMessage(message, &handled), !handled))
        player->RS_playerHandleMessage(message, 0, 0);
}

}

template <> void LukeEndorJediPlayer::RS_onWeaponChanged()
{
    if (RS_characterGetWeapon(RS_getCharacter())) {
        RS_characterGetWeapon(RS_getCharacter())->RS_giveToPlayer(this, 0, 0);
        RS_characterGetWeapon(RS_getCharacter())->RS_addAmmo((float)amounts[RS_characterGetWeapon(RS_getCharacter())->weapon_type], 1);
    }
}

template <> void LukeEndorJediPlayer::RS_updateGrenades(float)
{
    RS_characterUpdateThrow(*this, 0.0f);

    if (grenades && grenades->ammo) {
        if (RS_getState() == THROW_NONE) {
            if (RS_canThrowGrenade() && RS_getInput()->RS_getFirstTrigger() != 0.0f) {
                RS_setAiming(0);
                RS_stopAiming();
                RS_characterThrowGrenade(*this);
            }
        } else if (RS_getState() == THROW_RELEASED) {
            R3Object *target = RS_handleToObject(grenade_handle);

            if (target)
                grenades->RS_throw(&target->transform, 0);
            else
                grenades->RS_throw(0, 0);
            throw_state = THROW_ENDING;
        }
    }
}

template <> void LukeFarmboyPlayer::RS_setGrenadeCount(int ammo)
{
    if (RS_getActorConfig()->has_grenades == 0)
        RS_getActorConfig()->has_grenades = 1;

    if (grenades) {
        if (ammo >= 0) {
            grenades->RS_setMaxAmmo(ammo);
            grenades->ammo = ammo;
        } else {
            grenades->ammo = (int)grenades->RS_getMaxAmmo();
        }
        return;
    }

    if (ammo >= 0) {
        GrenadeParams params;

        for (unsigned int i = 0; i < 4; i++)
            params.unk_0[i] = 100;
        params.unk_10 = 10.0f;
        params.max_ammo = ammo;
        grenades = new WPNPlayerGrenade(*this, this, &params);
    } else {
        grenades = new WPNPlayerGrenade(*this, this, 0);
    }
    RS_ownerSetWeaponSlot(this, 2, grenades, 1);
}

template <> int LukeFarmboyPlayer::RS_initPlayer(int index)
{
    RS_getCharacter()->RS_init();
    RS_setUpPlayer(index);
    own_character->RS_createCape();
    grenades = 0;

    if (RS_getActorConfig()->has_grenades != 0) {
        int amount = player_grenade_counts[index];
        if (type == PLAYER::PLAYER_TYPE_LUKE_SNOW_SPEEDER)
            amount = 2;

        if (amount > 0)
            RS_setGrenadeCount(amount);
        else if (amount < 0)
            RS_setGrenadeCount(-1);
    }

    RS_targetCompTurnOn(&target_computer_switch, this->player, TARGET_COMPUTER_ON_FOOT);

    R3Object &actor = *this;
    actor.tree_item = RS_collideAddObject(&actor);
    RS_objectFindRooms(&actor);
    return 1;
}

template <> LukeFarmboyPlayer *LukeFarmboyPlayer::RS_create(int object_type)
{
    return new LukeFarmboyPlayer(object_type);
}

extern "C" {

void OBJlukePlayerBase__OBJlukeFarmboyCharacterIK__RS_handleMessage(LukeFarmboyPlayer *player, Message *message)
{
    int handled;

    if (!player->RS_isActive() || message->type != MESSAGE_LASER_HIT || (player->RS_partHandleMessage(message, &handled), !handled))
        player->RS_playerHandleMessage(message, 0, 0);
}

}

template <> void LukeFarmboyPlayer::RS_onWeaponChanged()
{
    if (RS_characterGetWeapon(RS_getCharacter())) {
        RS_characterGetWeapon(RS_getCharacter())->RS_giveToPlayer(this, 0, 0);
        RS_characterGetWeapon(RS_getCharacter())->RS_addAmmo((float)amounts[RS_characterGetWeapon(RS_getCharacter())->weapon_type], 1);
    }
}

template <> void LukeFarmboyPlayer::RS_updateGrenades(float)
{
    RS_characterUpdateThrow(*this, 0.0f);

    if (grenades && grenades->ammo) {
        if (RS_getState() == THROW_NONE) {
            if (RS_canThrowGrenade() && RS_getInput()->RS_getFirstTrigger() != 0.0f) {
                RS_setAiming(0);
                RS_stopAiming();
                RS_characterThrowGrenade(*this);
            }
        } else if (RS_getState() == THROW_RELEASED) {
            R3Object *target = RS_handleToObject(grenade_handle);

            if (target)
                grenades->RS_throw(&target->transform, 0);
            else
                grenades->RS_throw(0, 0);
            throw_state = THROW_ENDING;
        }
    }
}

template <> void LukeFarmboyRegBeltPlayer::RS_setGrenadeCount(int ammo)
{
    if (RS_getActorConfig()->has_grenades == 0)
        RS_getActorConfig()->has_grenades = 1;

    if (grenades) {
        if (ammo >= 0) {
            grenades->RS_setMaxAmmo(ammo);
            grenades->ammo = ammo;
        } else {
            grenades->ammo = (int)grenades->RS_getMaxAmmo();
        }
        return;
    }

    if (ammo >= 0) {
        GrenadeParams params;

        for (unsigned int i = 0; i < 4; i++)
            params.unk_0[i] = 100;
        params.unk_10 = 10.0f;
        params.max_ammo = ammo;
        grenades = new WPNPlayerGrenade(*this, this, &params);
    } else {
        grenades = new WPNPlayerGrenade(*this, this, 0);
    }
    RS_ownerSetWeaponSlot(this, 2, grenades, 1);
}

template <> int LukeFarmboyRegBeltPlayer::RS_initPlayer(int index)
{
    RS_getCharacter()->RS_init();
    RS_setUpPlayer(index);
    own_character->RS_createCape();
    grenades = 0;

    if (RS_getActorConfig()->has_grenades != 0) {
        int amount = player_grenade_counts[index];
        if (type == PLAYER::PLAYER_TYPE_LUKE_SNOW_SPEEDER)
            amount = 2;

        if (amount > 0)
            RS_setGrenadeCount(amount);
        else if (amount < 0)
            RS_setGrenadeCount(-1);
    }

    RS_targetCompTurnOn(&target_computer_switch, this->player, TARGET_COMPUTER_ON_FOOT);

    R3Object &actor = *this;
    actor.tree_item = RS_collideAddObject(&actor);
    RS_objectFindRooms(&actor);
    return 1;
}

template <> LukeFarmboyRegBeltPlayer *LukeFarmboyRegBeltPlayer::RS_create(int object_type)
{
    return new LukeFarmboyRegBeltPlayer(object_type);
}

template <> int LukeFarmboyRegBeltPlayer::RS_handleMessage(Message *message)
{
    int handled;

    if (!RS_isActive() || message->type != MESSAGE_LASER_HIT || (RS_partHandleMessage(message, &handled), !handled))
        RS_playerHandleMessage(message, 0, 0);
}

template <> void LukeFarmboyRegBeltPlayer::RS_onWeaponChanged()
{
    if (RS_characterGetWeapon(RS_getCharacter())) {
        RS_characterGetWeapon(RS_getCharacter())->RS_giveToPlayer(this, 0, 0);
        RS_characterGetWeapon(RS_getCharacter())->RS_addAmmo((float)amounts[RS_characterGetWeapon(RS_getCharacter())->weapon_type], 1);
    }
}

template <> void LukeFarmboyRegBeltPlayer::RS_updateGrenades(float)
{
    RS_characterUpdateThrow(*this, 0.0f);

    if (grenades && grenades->ammo) {
        if (RS_getState() == THROW_NONE) {
            if (RS_canThrowGrenade() && RS_getInput()->RS_getFirstTrigger() != 0.0f) {
                RS_setAiming(0);
                RS_stopAiming();
                RS_characterThrowGrenade(*this);
            }
        } else if (RS_getState() == THROW_RELEASED) {
            R3Object *target = RS_handleToObject(grenade_handle);

            if (target)
                grenades->RS_throw(&target->transform, 0);
            else
                grenades->RS_throw(0, 0);
            throw_state = THROW_ENDING;
        }
    }
}

template <> void LukeJediPlayer::RS_setGrenadeCount(int ammo)
{
    if (RS_getActorConfig()->has_grenades == 0)
        RS_getActorConfig()->has_grenades = 1;

    if (grenades) {
        if (ammo >= 0) {
            grenades->RS_setMaxAmmo(ammo);
            grenades->ammo = ammo;
        } else {
            grenades->ammo = (int)grenades->RS_getMaxAmmo();
        }
        return;
    }

    if (ammo >= 0) {
        GrenadeParams params;

        for (unsigned int i = 0; i < 4; i++)
            params.unk_0[i] = 100;
        params.unk_10 = 10.0f;
        params.max_ammo = ammo;
        grenades = new WPNPlayerGrenade(*this, this, &params);
    } else {
        grenades = new WPNPlayerGrenade(*this, this, 0);
    }
    RS_ownerSetWeaponSlot(this, 2, grenades, 1);
}

template <> int LukeJediPlayer::RS_initPlayer(int index)
{
    RS_getCharacter()->RS_init();
    RS_setUpPlayer(index);
    own_character->RS_createCape();
    grenades = 0;

    if (RS_getActorConfig()->has_grenades != 0) {
        int amount = player_grenade_counts[index];
        if (type == PLAYER::PLAYER_TYPE_LUKE_SNOW_SPEEDER)
            amount = 2;

        if (amount > 0)
            RS_setGrenadeCount(amount);
        else if (amount < 0)
            RS_setGrenadeCount(-1);
    }

    RS_targetCompTurnOn(&target_computer_switch, this->player, TARGET_COMPUTER_ON_FOOT);

    R3Object &actor = *this;
    actor.tree_item = RS_collideAddObject(&actor);
    RS_objectFindRooms(&actor);
    return 1;
}

template <> LukeJediPlayer *LukeJediPlayer::RS_create(int object_type)
{
    return new LukeJediPlayer(object_type);
}

template <> int LukeJediPlayer::RS_handleMessage(Message *message)
{
    int handled;

    if (!RS_isActive() || message->type != MESSAGE_LASER_HIT || (RS_partHandleMessage(message, &handled), !handled))
        RS_playerHandleMessage(message, 0, 0);
}

template <> void LukeJediPlayer::RS_onWeaponChanged()
{
    if (RS_characterGetWeapon(RS_getCharacter())) {
        RS_characterGetWeapon(RS_getCharacter())->RS_giveToPlayer(this, 0, 0);
        RS_characterGetWeapon(RS_getCharacter())->RS_addAmmo((float)amounts[RS_characterGetWeapon(RS_getCharacter())->weapon_type], 1);
    }
}

template <> void LukeJediPlayer::RS_updateGrenades(float)
{
    RS_characterUpdateThrow(*this, 0.0f);

    if (grenades && grenades->ammo) {
        if (RS_getState() == THROW_NONE) {
            if (RS_canThrowGrenade() && RS_getInput()->RS_getFirstTrigger() != 0.0f) {
                RS_setAiming(0);
                RS_stopAiming();
                RS_characterThrowGrenade(*this);
            }
        } else if (RS_getState() == THROW_RELEASED) {
            R3Object *target = RS_handleToObject(grenade_handle);

            if (target)
                grenades->RS_throw(&target->transform, 0);
            else
                grenades->RS_throw(0, 0);
            throw_state = THROW_ENDING;
        }
    }
}

template <> void LukeYavinPlayer::RS_setGrenadeCount(int ammo)
{
    if (RS_getActorConfig()->has_grenades == 0)
        RS_getActorConfig()->has_grenades = 1;

    if (grenades) {
        if (ammo >= 0) {
            grenades->RS_setMaxAmmo(ammo);
            grenades->ammo = ammo;
        } else {
            grenades->ammo = (int)grenades->RS_getMaxAmmo();
        }
        return;
    }

    if (ammo >= 0) {
        GrenadeParams params;

        for (unsigned int i = 0; i < 4; i++)
            params.unk_0[i] = 100;
        params.unk_10 = 10.0f;
        params.max_ammo = ammo;
        grenades = new WPNPlayerGrenade(*this, this, &params);
    } else {
        grenades = new WPNPlayerGrenade(*this, this, 0);
    }
    RS_ownerSetWeaponSlot(this, 2, grenades, 1);
}

template <> int LukeYavinPlayer::RS_initPlayer(int index)
{
    RS_getCharacter()->RS_init();
    RS_setUpPlayer(index);
    own_character->RS_createCape();
    grenades = 0;

    if (RS_getActorConfig()->has_grenades != 0) {
        int amount = player_grenade_counts[index];
        if (type == PLAYER::PLAYER_TYPE_LUKE_SNOW_SPEEDER)
            amount = 2;

        if (amount > 0)
            RS_setGrenadeCount(amount);
        else if (amount < 0)
            RS_setGrenadeCount(-1);
    }

    RS_targetCompTurnOn(&target_computer_switch, this->player, TARGET_COMPUTER_ON_FOOT);

    R3Object &actor = *this;
    actor.tree_item = RS_collideAddObject(&actor);
    RS_objectFindRooms(&actor);
    return 1;
}

template <> LukeYavinPlayer *LukeYavinPlayer::RS_create(int object_type)
{
    return new LukeYavinPlayer(object_type);
}

template <> int LukeYavinPlayer::RS_handleMessage(Message *message)
{
    int handled;

    if (!RS_isActive() || message->type != MESSAGE_LASER_HIT || (RS_partHandleMessage(message, &handled), !handled))
        RS_playerHandleMessage(message, 0, 0);
}

template <> void LukeYavinPlayer::RS_onWeaponChanged()
{
    if (RS_characterGetWeapon(RS_getCharacter())) {
        RS_characterGetWeapon(RS_getCharacter())->RS_giveToPlayer(this, 0, 0);
        RS_characterGetWeapon(RS_getCharacter())->RS_addAmmo((float)amounts[RS_characterGetWeapon(RS_getCharacter())->weapon_type], 1);
    }
}

template <> void LukeYavinPlayer::RS_updateGrenades(float)
{
    RS_characterUpdateThrow(*this, 0.0f);

    if (grenades && grenades->ammo) {
        if (RS_getState() == THROW_NONE) {
            if (RS_canThrowGrenade() && RS_getInput()->RS_getFirstTrigger() != 0.0f) {
                RS_setAiming(0);
                RS_stopAiming();
                RS_characterThrowGrenade(*this);
            }
        } else if (RS_getState() == THROW_RELEASED) {
            R3Object *target = RS_handleToObject(grenade_handle);

            if (target)
                grenades->RS_throw(&target->transform, 0);
            else
                grenades->RS_throw(0, 0);
            throw_state = THROW_ENDING;
        }
    }
}

template <> void LukeEndorPlayer::RS_setGrenadeCount(int ammo)
{
    if (RS_getActorConfig()->has_grenades == 0)
        RS_getActorConfig()->has_grenades = 1;

    if (grenades) {
        if (ammo >= 0) {
            grenades->RS_setMaxAmmo(ammo);
            grenades->ammo = ammo;
        } else {
            grenades->ammo = (int)grenades->RS_getMaxAmmo();
        }
        return;
    }

    if (ammo >= 0) {
        GrenadeParams params;

        for (unsigned int i = 0; i < 4; i++)
            params.unk_0[i] = 100;
        params.unk_10 = 10.0f;
        params.max_ammo = ammo;
        grenades = new WPNPlayerGrenade(*this, this, &params);
    } else {
        grenades = new WPNPlayerGrenade(*this, this, 0);
    }
    RS_ownerSetWeaponSlot(this, 2, grenades, 1);
}

template <> int LukeEndorPlayer::RS_initPlayer(int index)
{
    RS_getCharacter()->RS_init();
    RS_setUpPlayer(index);
    own_character->RS_createCape();
    grenades = 0;

    if (RS_getActorConfig()->has_grenades != 0) {
        int amount = player_grenade_counts[index];
        if (type == PLAYER::PLAYER_TYPE_LUKE_SNOW_SPEEDER)
            amount = 2;

        if (amount > 0)
            RS_setGrenadeCount(amount);
        else if (amount < 0)
            RS_setGrenadeCount(-1);
    }

    RS_targetCompTurnOn(&target_computer_switch, this->player, TARGET_COMPUTER_ON_FOOT);

    R3Object &actor = *this;
    actor.tree_item = RS_collideAddObject(&actor);
    RS_objectFindRooms(&actor);
    return 1;
}

template <> LukeEndorPlayer *LukeEndorPlayer::RS_create(int object_type)
{
    return new LukeEndorPlayer(object_type);
}

template <> int LukeEndorPlayer::RS_handleMessage(Message *message)
{
    int handled;

    if (!RS_isActive() || message->type != MESSAGE_LASER_HIT || (RS_partHandleMessage(message, &handled), !handled))
        RS_playerHandleMessage(message, 0, 0);
}

template <> void LukeEndorPlayer::RS_onWeaponChanged()
{
    if (RS_characterGetWeapon(RS_getCharacter())) {
        RS_characterGetWeapon(RS_getCharacter())->RS_giveToPlayer(this, 0, 0);
        RS_characterGetWeapon(RS_getCharacter())->RS_addAmmo((float)amounts[RS_characterGetWeapon(RS_getCharacter())->weapon_type], 1);
    }
}

template <> void LukeEndorPlayer::RS_updateGrenades(float)
{
    RS_characterUpdateThrow(*this, 0.0f);

    if (grenades && grenades->ammo) {
        if (RS_getState() == THROW_NONE) {
            if (RS_canThrowGrenade() && RS_getInput()->RS_getFirstTrigger() != 0.0f) {
                RS_setAiming(0);
                RS_stopAiming();
                RS_characterThrowGrenade(*this);
            }
        } else if (RS_getState() == THROW_RELEASED) {
            R3Object *target = RS_handleToObject(grenade_handle);

            if (target)
                grenades->RS_throw(&target->transform, 0);
            else
                grenades->RS_throw(0, 0);
            throw_state = THROW_ENDING;
        }
    }
}

template <> void LukeRalltiirPlayer::RS_setGrenadeCount(int ammo)
{
    if (RS_getActorConfig()->has_grenades == 0)
        RS_getActorConfig()->has_grenades = 1;

    if (grenades) {
        if (ammo >= 0) {
            grenades->RS_setMaxAmmo(ammo);
            grenades->ammo = ammo;
        } else {
            grenades->ammo = (int)grenades->RS_getMaxAmmo();
        }
        return;
    }

    if (ammo >= 0) {
        GrenadeParams params;

        for (unsigned int i = 0; i < 4; i++)
            params.unk_0[i] = 100;
        params.unk_10 = 10.0f;
        params.max_ammo = ammo;
        grenades = new WPNPlayerGrenade(*this, this, &params);
    } else {
        grenades = new WPNPlayerGrenade(*this, this, 0);
    }
    RS_ownerSetWeaponSlot(this, 2, grenades, 1);
}

template <> int LukeRalltiirPlayer::RS_initPlayer(int index)
{
    RS_getCharacter()->RS_init();
    RS_setUpPlayer(index);
    own_character->RS_createCape();
    grenades = 0;

    if (RS_getActorConfig()->has_grenades != 0) {
        int amount = player_grenade_counts[index];
        if (type == PLAYER::PLAYER_TYPE_LUKE_SNOW_SPEEDER)
            amount = 2;

        if (amount > 0)
            RS_setGrenadeCount(amount);
        else if (amount < 0)
            RS_setGrenadeCount(-1);
    }

    RS_targetCompTurnOn(&target_computer_switch, this->player, TARGET_COMPUTER_ON_FOOT);

    R3Object &actor = *this;
    actor.tree_item = RS_collideAddObject(&actor);
    RS_objectFindRooms(&actor);
    return 1;
}

template <> LukeRalltiirPlayer *LukeRalltiirPlayer::RS_create(int object_type)
{
    return new LukeRalltiirPlayer(object_type);
}

template <> int LukeRalltiirPlayer::RS_handleMessage(Message *message)
{
    int handled;

    if (!RS_isActive() || message->type != MESSAGE_LASER_HIT || (RS_partHandleMessage(message, &handled), !handled))
        RS_playerHandleMessage(message, 0, 0);
}

template <> void LukeRalltiirPlayer::RS_onWeaponChanged()
{
    if (RS_characterGetWeapon(RS_getCharacter())) {
        RS_characterGetWeapon(RS_getCharacter())->RS_giveToPlayer(this, 0, 0);
        RS_characterGetWeapon(RS_getCharacter())->RS_addAmmo((float)amounts[RS_characterGetWeapon(RS_getCharacter())->weapon_type], 1);
    }
}

template <> void LukeRalltiirPlayer::RS_updateGrenades(float)
{
    RS_characterUpdateThrow(*this, 0.0f);

    if (grenades && grenades->ammo) {
        if (RS_getState() == THROW_NONE) {
            if (RS_canThrowGrenade() && RS_getInput()->RS_getFirstTrigger() != 0.0f) {
                RS_setAiming(0);
                RS_stopAiming();
                RS_characterThrowGrenade(*this);
            }
        } else if (RS_getState() == THROW_RELEASED) {
            R3Object *target = RS_handleToObject(grenade_handle);

            if (target)
                grenades->RS_throw(&target->transform, 0);
            else
                grenades->RS_throw(0, 0);
            throw_state = THROW_ENDING;
        }
    }
}

template <> void LukePilotPlayer::RS_setGrenadeCount(int ammo)
{
    if (RS_getActorConfig()->has_grenades == 0)
        RS_getActorConfig()->has_grenades = 1;

    if (grenades) {
        if (ammo >= 0) {
            grenades->RS_setMaxAmmo(ammo);
            grenades->ammo = ammo;
        } else {
            grenades->ammo = (int)grenades->RS_getMaxAmmo();
        }
        return;
    }

    if (ammo >= 0) {
        GrenadeParams params;

        for (unsigned int i = 0; i < 4; i++)
            params.unk_0[i] = 100;
        params.unk_10 = 10.0f;
        params.max_ammo = ammo;
        grenades = new WPNPlayerGrenade(*this, this, &params);
    } else {
        grenades = new WPNPlayerGrenade(*this, this, 0);
    }
    RS_ownerSetWeaponSlot(this, 2, grenades, 1);
}

template <> int LukePilotPlayer::RS_initPlayer(int index)
{
    RS_getCharacter()->RS_init();
    RS_setUpPlayer(index);
    own_character->RS_createCape();
    grenades = 0;

    if (RS_getActorConfig()->has_grenades != 0) {
        int amount = player_grenade_counts[index];
        if (type == PLAYER::PLAYER_TYPE_LUKE_SNOW_SPEEDER)
            amount = 2;

        if (amount > 0)
            RS_setGrenadeCount(amount);
        else if (amount < 0)
            RS_setGrenadeCount(-1);
    }

    RS_targetCompTurnOn(&target_computer_switch, this->player, TARGET_COMPUTER_ON_FOOT);

    R3Object &actor = *this;
    actor.tree_item = RS_collideAddObject(&actor);
    RS_objectFindRooms(&actor);
    return 1;
}

template <> LukePilotPlayer *LukePilotPlayer::RS_create(int object_type)
{
    return new LukePilotPlayer(object_type);
}

template <> int LukePilotPlayer::RS_handleMessage(Message *message)
{
    int handled;

    if (!RS_isActive() || message->type != MESSAGE_LASER_HIT || (RS_partHandleMessage(message, &handled), !handled))
        RS_playerHandleMessage(message, 0, 0);
}

template <> void LukePilotPlayer::RS_onWeaponChanged()
{
    if (RS_characterGetWeapon(RS_getCharacter())) {
        RS_characterGetWeapon(RS_getCharacter())->RS_giveToPlayer(this, 0, 0);
        RS_characterGetWeapon(RS_getCharacter())->RS_addAmmo((float)amounts[RS_characterGetWeapon(RS_getCharacter())->weapon_type], 1);
    }
}

template <> void LukePilotPlayer::RS_updateGrenades(float)
{
    RS_characterUpdateThrow(*this, 0.0f);

    if (grenades && grenades->ammo) {
        if (RS_getState() == THROW_NONE) {
            if (RS_canThrowGrenade() && RS_getInput()->RS_getFirstTrigger() != 0.0f) {
                RS_setAiming(0);
                RS_stopAiming();
                RS_characterThrowGrenade(*this);
            }
        } else if (RS_getState() == THROW_RELEASED) {
            R3Object *target = RS_handleToObject(grenade_handle);

            if (target)
                grenades->RS_throw(&target->transform, 0);
            else
                grenades->RS_throw(0, 0);
            throw_state = THROW_ENDING;
        }
    }
}

template <> void WedgePlayer::RS_setGrenadeCount(int ammo)
{
    if (RS_getActorConfig()->has_grenades == 0)
        RS_getActorConfig()->has_grenades = 1;

    if (grenades) {
        if (ammo >= 0) {
            grenades->RS_setMaxAmmo(ammo);
            grenades->ammo = ammo;
        } else {
            grenades->ammo = (int)grenades->RS_getMaxAmmo();
        }
        return;
    }

    if (ammo >= 0) {
        GrenadeParams params;

        for (unsigned int i = 0; i < 4; i++)
            params.unk_0[i] = 100;
        params.unk_10 = 10.0f;
        params.max_ammo = ammo;
        grenades = new WPNPlayerGrenade(*this, this, &params);
    } else {
        grenades = new WPNPlayerGrenade(*this, this, 0);
    }
    RS_ownerSetWeaponSlot(this, 2, grenades, 1);
}

template <> int WedgePlayer::RS_initPlayer(int index)
{
    RS_getCharacter()->RS_init();
    RS_setUpPlayer(index);
    own_character->RS_createCape();
    grenades = 0;

    if (RS_getActorConfig()->has_grenades != 0) {
        int amount = player_grenade_counts[index];
        if (type == PLAYER::PLAYER_TYPE_LUKE_SNOW_SPEEDER)
            amount = 2;

        if (amount > 0)
            RS_setGrenadeCount(amount);
        else if (amount < 0)
            RS_setGrenadeCount(-1);
    }

    RS_targetCompTurnOn(&target_computer_switch, this->player, TARGET_COMPUTER_ON_FOOT);

    R3Object &actor = *this;
    actor.tree_item = RS_collideAddObject(&actor);
    RS_objectFindRooms(&actor);
    return 1;
}

template <> WedgePlayer *WedgePlayer::RS_create(int object_type)
{
    return new WedgePlayer(object_type);
}

template <> int WedgePlayer::RS_handleMessage(Message *message)
{
    int handled;

    if (!RS_isActive() || message->type != MESSAGE_LASER_HIT || (RS_partHandleMessage(message, &handled), !handled))
        RS_playerHandleMessage(message, 0, 0);
}

template <> void WedgePlayer::RS_onWeaponChanged()
{
    if (RS_characterGetWeapon(RS_getCharacter())) {
        RS_characterGetWeapon(RS_getCharacter())->RS_giveToPlayer(this, 0, 0);
        RS_characterGetWeapon(RS_getCharacter())->RS_addAmmo((float)amounts[RS_characterGetWeapon(RS_getCharacter())->weapon_type], 1);
    }
}

template <> void WedgePlayer::RS_updateGrenades(float)
{
    RS_characterUpdateThrow(*this, 0.0f);

    if (grenades && grenades->ammo) {
        if (RS_getState() == THROW_NONE) {
            if (RS_canThrowGrenade() && RS_getInput()->RS_getFirstTrigger() != 0.0f) {
                RS_setAiming(0);
                RS_stopAiming();
                RS_characterThrowGrenade(*this);
            }
        } else if (RS_getState() == THROW_RELEASED) {
            R3Object *target = RS_handleToObject(grenade_handle);

            if (target)
                grenades->RS_throw(&target->transform, 0);
            else
                grenades->RS_throw(0, 0);
            throw_state = THROW_ENDING;
        }
    }
}

template <> void LeiaBespinPlayer::RS_setGrenadeCount(int ammo)
{
    if (RS_getActorConfig()->has_grenades == 0)
        RS_getActorConfig()->has_grenades = 1;

    if (grenades) {
        if (ammo >= 0) {
            grenades->RS_setMaxAmmo(ammo);
            grenades->ammo = ammo;
        } else {
            grenades->ammo = (int)grenades->RS_getMaxAmmo();
        }
        return;
    }

    if (ammo >= 0) {
        GrenadeParams params;

        for (unsigned int i = 0; i < 4; i++)
            params.unk_0[i] = 100;
        params.unk_10 = 10.0f;
        params.max_ammo = ammo;
        grenades = new WPNPlayerGrenade(*this, this, &params);
    } else {
        grenades = new WPNPlayerGrenade(*this, this, 0);
    }
    RS_ownerSetWeaponSlot(this, 2, grenades, 1);
}

template <> int LeiaBespinPlayer::RS_initPlayer(int index)
{
    RS_getCharacter()->RS_init();
    RS_setUpPlayer(index);
    own_character->RS_createCape();
    grenades = 0;

    if (RS_getActorConfig()->has_grenades != 0) {
        int amount = player_grenade_counts[index];
        if (type == PLAYER::PLAYER_TYPE_LUKE_SNOW_SPEEDER)
            amount = 2;

        if (amount > 0)
            RS_setGrenadeCount(amount);
        else if (amount < 0)
            RS_setGrenadeCount(-1);
    }

    RS_targetCompTurnOn(&target_computer_switch, this->player, TARGET_COMPUTER_ON_FOOT);

    R3Object &actor = *this;
    actor.tree_item = RS_collideAddObject(&actor);
    RS_objectFindRooms(&actor);
    return 1;
}

template <> LeiaBespinPlayer *LeiaBespinPlayer::RS_create(int object_type)
{
    return new LeiaBespinPlayer(object_type);
}

template <> int LeiaBespinPlayer::RS_handleMessage(Message *message)
{
    int handled;

    if (!RS_isActive() || message->type != MESSAGE_LASER_HIT || (RS_partHandleMessage(message, &handled), !handled))
        RS_playerHandleMessage(message, 0, 0);
}

template <> void LeiaBespinPlayer::RS_onWeaponChanged()
{
    if (RS_characterGetWeapon(RS_getCharacter())) {
        RS_characterGetWeapon(RS_getCharacter())->RS_giveToPlayer(this, 0, 0);
        RS_characterGetWeapon(RS_getCharacter())->RS_addAmmo((float)amounts[RS_characterGetWeapon(RS_getCharacter())->weapon_type], 1);
    }
}

template <> void LeiaBespinPlayer::RS_updateGrenades(float)
{
    RS_characterUpdateThrow(*this, 0.0f);

    if (grenades && grenades->ammo) {
        if (RS_getState() == THROW_NONE) {
            if (RS_canThrowGrenade() && RS_getInput()->RS_getFirstTrigger() != 0.0f) {
                RS_setAiming(0);
                RS_stopAiming();
                RS_characterThrowGrenade(*this);
            }
        } else if (RS_getState() == THROW_RELEASED) {
            R3Object *target = RS_handleToObject(grenade_handle);

            if (target)
                grenades->RS_throw(&target->transform, 0);
            else
                grenades->RS_throw(0, 0);
            throw_state = THROW_ENDING;
        }
    }
}

// Sets how many grenades Han has, creating them first if there are none. A negative amount means as many as he can hold (the default, if they are
// new).
template <> void HanEndorPlayer::RS_setGrenadeCount(int ammo)
{
    if (RS_getActorConfig()->has_grenades == 0)
        RS_getActorConfig()->has_grenades = 1;

    if (grenades) {
        if (ammo >= 0) {
            grenades->RS_setMaxAmmo(ammo);
            grenades->ammo = ammo;
        } else {
            grenades->ammo = (int)grenades->RS_getMaxAmmo();
        }
        return;
    }

    if (ammo >= 0) {
        GrenadeParams params;

        for (unsigned int i = 0; i < 4; i++)
            params.unk_0[i] = 100;
        params.unk_10 = 10.0f;
        params.max_ammo = ammo;
        grenades = new WPNPlayerGrenade(*this, this, &params);
    } else {
        grenades = new WPNPlayerGrenade(*this, this, 0);
    }
    RS_ownerSetWeaponSlot(this, 2, grenades, 1);
}

// Han comes into the level: he gets his model, his cape, and the grenades that the level gives him (player_grenade_counts), or two as PLAYER_TYPE_LUKE_SNOW_SPEEDER.
template <> int HanEndorPlayer::RS_initPlayer(int index)
{
    RS_getCharacter()->RS_init();
    RS_setUpPlayer(index);
    own_character->RS_createCape();
    grenades = 0;

    if (RS_getActorConfig()->has_grenades != 0) {
        int amount = player_grenade_counts[index];
        if (type == PLAYER::PLAYER_TYPE_LUKE_SNOW_SPEEDER)
            amount = 2;

        if (amount > 0)
            RS_setGrenadeCount(amount);
        else if (amount < 0)
            RS_setGrenadeCount(-1);
    }

    RS_targetCompTurnOn(&target_computer_switch, this->player, TARGET_COMPUTER_ON_FOOT);

    R3Object &actor = *this;
    actor.tree_item = RS_collideAddObject(&actor);
    RS_objectFindRooms(&actor);
    return 1;
}

template <> int HanEndorPlayer::RS_handleMessage(Message *message)
{
    int handled;

    if (!RS_isActive() || message->type != MESSAGE_LASER_HIT || (RS_partHandleMessage(message, &handled), !handled))
        RS_playerHandleMessage(message, 0, 0);
}

template <> void HanEndorPlayer::RS_onWeaponChanged()
{
    if (RS_characterGetWeapon(RS_getCharacter())) {
        RS_characterGetWeapon(RS_getCharacter())->RS_giveToPlayer(this, 0, 0);
        RS_characterGetWeapon(RS_getCharacter())->RS_addAmmo((float)amounts[RS_characterGetWeapon(RS_getCharacter())->weapon_type], 1);
    }
}

// Han's grenades for one frame: the trigger lets him throw one, and once his hand lets go of it, it flies to his target, or ahead without one.
template <> void HanEndorPlayer::RS_updateGrenades(float)
{
    RS_characterUpdateThrow(*this, 0.0f);

    if (grenades && grenades->ammo) {
        if (RS_getState() == THROW_NONE) {
            if (RS_canThrowGrenade() && RS_getInput()->RS_getFirstTrigger() != 0.0f) {
                RS_setAiming(0);
                RS_stopAiming();
                RS_characterThrowGrenade(*this);
            }
        } else if (RS_getState() == THROW_RELEASED) {
            R3Object *target = RS_handleToObject(grenade_handle);

            if (target)
                grenades->RS_throw(&target->transform, 0);
            else
                grenades->RS_throw(0, 0);
            throw_state = THROW_ENDING;
        }
    }
}

// Sets how many grenades Han has, creating them first if there are none. A negative amount means as many as he can hold (the default, if they are
// new).
template <> void HanEmpirePlayer::RS_setGrenadeCount(int ammo)
{
    if (RS_getActorConfig()->has_grenades == 0)
        RS_getActorConfig()->has_grenades = 1;

    if (grenades) {
        if (ammo >= 0) {
            grenades->RS_setMaxAmmo(ammo);
            grenades->ammo = ammo;
        } else {
            grenades->ammo = (int)grenades->RS_getMaxAmmo();
        }
        return;
    }

    if (ammo >= 0) {
        GrenadeParams params;

        for (unsigned int i = 0; i < 4; i++)
            params.unk_0[i] = 100;
        params.unk_10 = 10.0f;
        params.max_ammo = ammo;
        grenades = new WPNPlayerGrenade(*this, this, &params);
    } else {
        grenades = new WPNPlayerGrenade(*this, this, 0);
    }
    RS_ownerSetWeaponSlot(this, 2, grenades, 1);
}

// Han comes into the level: he gets his model, his cape, and the grenades that the level gives him (player_grenade_counts), or two as PLAYER_TYPE_LUKE_SNOW_SPEEDER.
template <> int HanEmpirePlayer::RS_initPlayer(int index)
{
    RS_getCharacter()->RS_init();
    RS_setUpPlayer(index);
    own_character->RS_createCape();
    grenades = 0;

    if (RS_getActorConfig()->has_grenades != 0) {
        int amount = player_grenade_counts[index];
        if (type == PLAYER::PLAYER_TYPE_LUKE_SNOW_SPEEDER)
            amount = 2;

        if (amount > 0)
            RS_setGrenadeCount(amount);
        else if (amount < 0)
            RS_setGrenadeCount(-1);
    }

    RS_targetCompTurnOn(&target_computer_switch, this->player, TARGET_COMPUTER_ON_FOOT);

    R3Object &actor = *this;
    actor.tree_item = RS_collideAddObject(&actor);
    RS_objectFindRooms(&actor);
    return 1;
}

template <> int HanEmpirePlayer::RS_handleMessage(Message *message)
{
    int handled;

    if (!RS_isActive() || message->type != MESSAGE_LASER_HIT || (RS_partHandleMessage(message, &handled), !handled))
        RS_playerHandleMessage(message, 0, 0);
}

template <> void HanEmpirePlayer::RS_onWeaponChanged()
{
    if (RS_characterGetWeapon(RS_getCharacter())) {
        RS_characterGetWeapon(RS_getCharacter())->RS_giveToPlayer(this, 0, 0);
        RS_characterGetWeapon(RS_getCharacter())->RS_addAmmo((float)amounts[RS_characterGetWeapon(RS_getCharacter())->weapon_type], 1);
    }
}

// Han's grenades for one frame: the trigger lets him throw one, and once his hand lets go of it, it flies to his target, or ahead without one.
template <> void HanEmpirePlayer::RS_updateGrenades(float)
{
    RS_characterUpdateThrow(*this, 0.0f);

    if (grenades && grenades->ammo) {
        if (RS_getState() == THROW_NONE) {
            if (RS_canThrowGrenade() && RS_getInput()->RS_getFirstTrigger() != 0.0f) {
                RS_setAiming(0);
                RS_stopAiming();
                RS_characterThrowGrenade(*this);
            }
        } else if (RS_getState() == THROW_RELEASED) {
            R3Object *target = RS_handleToObject(grenade_handle);

            if (target)
                grenades->RS_throw(&target->transform, 0);
            else
                grenades->RS_throw(0, 0);
            throw_state = THROW_ENDING;
        }
    }
}

void PLAYERactorLuke::RS_setActorState(ActorState value)
{
    actor_state = value;
}

int PLAYERcameraFollowLuke::RS_getDefaultPriority()
{
    return 2;
}

PLAYER *PLAYERcamManLuke::RS_getPlayerConst()
{
    return actor;
}

PLAYER *PLAYERcamManLuke::RS_getPlayer()
{
    return actor;
}

void PLAYERcamManLuke::RS_setPlayer(PLAYER *player)
{
    actor = dynamic_cast<PLAYERactorLuke *>(player);
}

Vec3 *PLAYERcamManLuke::RS_getLookAngles()
{
    return &look_angles;
}

PLAYERconfigEntryLuke::PLAYERconfigEntryLuke()
{
    RS_setDefaults();
}

PLAYERconfigEntryLuke::~PLAYERconfigEntryLuke()
{
}

PLAYERconfigEntryLeia::PLAYERconfigEntryLeia()
{
    RS_setDefaults();
}

PLAYERconfigEntryLeia::~PLAYERconfigEntryLeia()
{
}

PLAYERactorLuke::~PLAYERactorLuke()
{
}

// Luke on foot (also Han, Leia and Wedge) as a player: all that belongs to the player and to his character goes.
void PLAYERactorLuke::RS_delete()
{
    static_cast<PLAYER *>(this)->RS_free();
    RS_getCharacter()->RS_free();
    RS_freeModel();
}

// Luke on foot (also Han, Leia and Wedge) comes into the level as a player.
int PLAYERactorLuke::RS_initPlayer(int player)
{
    RS_getCharacter()->RS_init();
    RS_setUpPlayer(player);
    own_character->RS_createCape();
    return 1;
}

void PLAYERactorLuke::RS_createCameraManager()
{
    camera_manager = new PLAYERcamManLuke;
    RS_getCameraManager()->RS_init(this);
}

// Sets up the controls of a player who is Luke, Leia, Han or Wedge: those of every player on foot, and three more values for his first stick.
void PLAYERactorLuke::RS_initControls()
{
    PLAYERactor::RS_initControls();
    RS_getFirstController()->has_length_smoothing = 1;
    RS_getFirstController()->smoothing_time = 0.2f;
    RS_getFirstController()->length_smoothing_time = 0.2f;
}

// Luke on foot (also Han, Leia and Wedge): starts the animations of his character.
void PLAYERactorLuke::RS_initAnimation()
{
    PLAYERactor::RS_initAnimation();
    RS_astStartPlaying(*RS_getCharacter());
    RS_getCharacter()->RS_stopAiming();
}

void PLAYERactorLuke::RS_initPoints()
{
    points.RS_clear();
}

// What the kinds of Luke (and Wedge) can do as a player on foot: the Jedi jump twice, two others have grenades.
// Called for the settings of each of them.
void RS_lukeConfigSetAbilities(int type, PLAYERconfigEntryActor *config)
{
    switch (type) {
    case PLAYER::PLAYER_TYPE_LUKE_ENDOR_JEDI:
    case PLAYER::PLAYER_TYPE_LUKE_DAGOBAH:
    case PLAYER::PLAYER_TYPE_LUKE_JEDI:
        config->can_jump_twice = 1;
        config->takes_pickups = 0;
        break;
    case PLAYER::PLAYER_TYPE_LUKE_SNOW_SPEEDER:
    case PLAYER::PLAYER_TYPE_WEDGE:
        config->has_grenades = 1;
        break;
    case PLAYER::PLAYER_TYPE_LUKE_ENDOR:
    case PLAYER::PLAYER_TYPE_LUKE_STORM_TROOPER:
    case PLAYER::PLAYER_TYPE_LUKE_YAVIN:
    case PLAYER::PLAYER_TYPE_LUKE_DANTOOINE:
    case PLAYER::PLAYER_TYPE_LUKE_RALLTIIR:
        break;
    }
}

// Luke on foot (also Han, Leia and Wedge) gets his first values again. His cape hangs down again if he was put somewhere else.
void PLAYERactorLuke::RS_resetValues(int flags, int reason)
{
    PLAYERactor::RS_resetValues(flags, reason);
    if ((reason == 2 || reason == 3 || flags & 1) && own_character->RS_getCape())
        own_character->RS_getCape()->RS_reset();
}

void PLAYERcameraFollowLuke::operator=(const PLAYERcameraFollowLuke &other)
{
    PLAYERcameraFollowActor::operator=(other);
}

// The camera starts like that of every player on foot. With PLAYERS_CAMERA_FOLLOWS_PATH it also goes along the way that he has gone.
void PLAYERcameraFollowLuke::RS_reset()
{
    PLAYERcameraFollowActor::RS_reset();
    if (player_manager->flags & PLAYERS_CAMERA_FOLLOWS_PATH)
        follows_crumbs = 1;
}

// The camera that follows Darth Vader or Luke on foot, for one frame: it looks at a place above him. PLAYERS_NEAR_CAMERA puts that place lower.
void PLAYERcameraFollowLuke::RS_update(float seconds)
{
    Vec3 offset;

    offset.RS_set(0.0f, 2.0f, 0.0f);
    if (player_manager->flags & PLAYERS_NEAR_CAMERA)
        offset.u.values[1] = 1.7f;
    RS_setControllerOffset(&offset);
    PLAYERcameraFollowActor::RS_update(seconds);
}

PLAYERcamManLuke::PLAYERcamManLuke()
{
    used_distance = 0.0f;
    look_angles.RS_clear();
}

PLAYERcamManLuke::~PLAYERcamManLuke()
{
}

PLAYERcamera *PLAYERcamManLuke::RS_createFollowCamera()
{
    PLAYERcameraFollowLuke *camera = new PLAYERcameraFollowLuke;

    RS_cameraGiveId(camera);
    camera->RS_init();
    camera->player_handle = object_handle;
    RS_initFollowCamera(camera);
    return camera;
}

template <> void LukeSnowSpeederPlayer::RS_delete()
{
    static_cast<PLAYER *>(this)->RS_free();
    RS_getCharacter()->RS_free();
    RS_freeModel();
    if (grenades) {
        PLAYERWeaponManager::RS_removeWeapon(grenades);
        delete grenades;
    }
    delete this;
}

template <> int LukeSnowSpeederPlayer::RS_getMuzzleNode()
{
    return 0;
}

template <> void LukeSnowSpeederPlayer::RS_update()
{
    RS_updatePlayer(frame_seconds);
    RS_lukeUpdate(*this);
}

template <> void LukeSnowSpeederPlayer::RS_applyVelocity()
{
    RS_moveByVelocity(1, frame_seconds);
}

template <> void LukeSnowSpeederPlayer::RS_draw(int mode)
{
    if (RS_isVisible())
        OBJcharacter::RS_draw(mode);
}

template <> void LukeStormTrooperPlayer::RS_delete()
{
    static_cast<PLAYER *>(this)->RS_free();
    RS_getCharacter()->RS_free();
    RS_freeModel();
    if (grenades) {
        PLAYERWeaponManager::RS_removeWeapon(grenades);
        delete grenades;
    }
    delete this;
}

template <> int LukeStormTrooperPlayer::RS_getMuzzleNode()
{
    return 0;
}

template <> void LukeStormTrooperPlayer::RS_update()
{
    RS_updatePlayer(frame_seconds);
    RS_lukeUpdate(*this);
}

template <> void LukeStormTrooperPlayer::RS_applyVelocity()
{
    RS_moveByVelocity(1, frame_seconds);
}

template <> void LukeStormTrooperPlayer::RS_draw(int mode)
{
    if (RS_isVisible())
        OBJcharacter::RS_draw(mode);
}

template <> void LukeStormTrooperNHPlayer::RS_delete()
{
    static_cast<PLAYER *>(this)->RS_free();
    RS_getCharacter()->RS_free();
    RS_freeModel();
    if (grenades) {
        PLAYERWeaponManager::RS_removeWeapon(grenades);
        delete grenades;
    }
    delete this;
}

template <> int LukeStormTrooperNHPlayer::RS_getMuzzleNode()
{
    return 0;
}

template <> void LukeStormTrooperNHPlayer::RS_update()
{
    RS_updatePlayer(frame_seconds);
    RS_lukeUpdate(*this);
}

template <> void LukeStormTrooperNHPlayer::RS_applyVelocity()
{
    RS_moveByVelocity(1, frame_seconds);
}

template <> void LukeStormTrooperNHPlayer::RS_draw(int mode)
{
    if (RS_isVisible())
        OBJcharacter::RS_draw(mode);
}

template <> void LukeDantooinePlayer::RS_delete()
{
    static_cast<PLAYER *>(this)->RS_free();
    RS_getCharacter()->RS_free();
    RS_freeModel();
    if (grenades) {
        PLAYERWeaponManager::RS_removeWeapon(grenades);
        delete grenades;
    }
    delete this;
}

template <> int LukeDantooinePlayer::RS_getMuzzleNode()
{
    return 0;
}

template <> void LukeDantooinePlayer::RS_update()
{
    RS_updatePlayer(frame_seconds);
    RS_lukeUpdate(*this);
}

template <> void LukeDantooinePlayer::RS_applyVelocity()
{
    RS_moveByVelocity(1, frame_seconds);
}

template <> void LukeDantooinePlayer::RS_draw(int mode)
{
    if (RS_isVisible())
        OBJcharacter::RS_draw(mode);
}

template <> void LukeDagobahPlayer::RS_delete()
{
    static_cast<PLAYER *>(this)->RS_free();
    RS_getCharacter()->RS_free();
    RS_freeModel();
    if (grenades) {
        PLAYERWeaponManager::RS_removeWeapon(grenades);
        delete grenades;
    }
    delete this;
}

template <> int LukeDagobahPlayer::RS_getMuzzleNode()
{
    return 0;
}

template <> void LukeDagobahPlayer::RS_update()
{
    RS_updatePlayer(frame_seconds);
    RS_lukeUpdate(*this);
}

template <> void LukeDagobahPlayer::RS_applyVelocity()
{
    RS_moveByVelocity(1, frame_seconds);
}

template <> void LukeDagobahPlayer::RS_draw(int mode)
{
    if (RS_isVisible())
        OBJcharacter::RS_draw(mode);
}

template <> void LukeEndorJediPlayer::RS_delete()
{
    static_cast<PLAYER *>(this)->RS_free();
    RS_getCharacter()->RS_free();
    RS_freeModel();
    if (grenades) {
        PLAYERWeaponManager::RS_removeWeapon(grenades);
        delete grenades;
    }
    delete this;
}

template <> int LukeEndorJediPlayer::RS_getMuzzleNode()
{
    return 0;
}

template <> void LukeEndorJediPlayer::RS_update()
{
    RS_updatePlayer(frame_seconds);
    RS_lukeUpdate(*this);
}

template <> void LukeEndorJediPlayer::RS_applyVelocity()
{
    RS_moveByVelocity(1, frame_seconds);
}

template <> void LukeEndorJediPlayer::RS_draw(int mode)
{
    if (RS_isVisible())
        OBJcharacter::RS_draw(mode);
}

template <> void LukeFarmboyPlayer::RS_delete()
{
    static_cast<PLAYER *>(this)->RS_free();
    RS_getCharacter()->RS_free();
    RS_freeModel();
    if (grenades) {
        PLAYERWeaponManager::RS_removeWeapon(grenades);
        delete grenades;
    }
    delete this;
}

template <> int LukeFarmboyPlayer::RS_getMuzzleNode()
{
    return 0;
}

template <> void LukeFarmboyPlayer::RS_update()
{
    RS_updatePlayer(frame_seconds);
    RS_lukeUpdate(*this);
}

template <> void LukeFarmboyPlayer::RS_applyVelocity()
{
    RS_moveByVelocity(1, frame_seconds);
}

template <> void LukeFarmboyPlayer::RS_draw(int mode)
{
    if (RS_isVisible())
        OBJcharacter::RS_draw(mode);
}

template <> void LukeFarmboyRegBeltPlayer::RS_delete()
{
    static_cast<PLAYER *>(this)->RS_free();
    RS_getCharacter()->RS_free();
    RS_freeModel();
    if (grenades) {
        PLAYERWeaponManager::RS_removeWeapon(grenades);
        delete grenades;
    }
    delete this;
}

template <> int LukeFarmboyRegBeltPlayer::RS_getMuzzleNode()
{
    return 0;
}

template <> void LukeFarmboyRegBeltPlayer::RS_update()
{
    RS_updatePlayer(frame_seconds);
    RS_lukeUpdate(*this);
}

template <> void LukeFarmboyRegBeltPlayer::RS_applyVelocity()
{
    RS_moveByVelocity(1, frame_seconds);
}

template <> void LukeFarmboyRegBeltPlayer::RS_draw(int mode)
{
    if (RS_isVisible())
        OBJcharacter::RS_draw(mode);
}

template <> void LukeJediPlayer::RS_delete()
{
    static_cast<PLAYER *>(this)->RS_free();
    RS_getCharacter()->RS_free();
    RS_freeModel();
    if (grenades) {
        PLAYERWeaponManager::RS_removeWeapon(grenades);
        delete grenades;
    }
    delete this;
}

template <> int LukeJediPlayer::RS_getMuzzleNode()
{
    return 0;
}

template <> void LukeJediPlayer::RS_update()
{
    RS_updatePlayer(frame_seconds);
    RS_lukeUpdate(*this);
}

template <> void LukeJediPlayer::RS_applyVelocity()
{
    RS_moveByVelocity(1, frame_seconds);
}

template <> void LukeJediPlayer::RS_draw(int mode)
{
    if (RS_isVisible())
        OBJcharacter::RS_draw(mode);
}

template <> void LukeYavinPlayer::RS_delete()
{
    static_cast<PLAYER *>(this)->RS_free();
    RS_getCharacter()->RS_free();
    RS_freeModel();
    if (grenades) {
        PLAYERWeaponManager::RS_removeWeapon(grenades);
        delete grenades;
    }
    delete this;
}

template <> int LukeYavinPlayer::RS_getMuzzleNode()
{
    return 0;
}

template <> void LukeYavinPlayer::RS_update()
{
    RS_updatePlayer(frame_seconds);
    RS_lukeUpdate(*this);
}

template <> void LukeYavinPlayer::RS_applyVelocity()
{
    RS_moveByVelocity(1, frame_seconds);
}

template <> void LukeYavinPlayer::RS_draw(int mode)
{
    if (RS_isVisible())
        OBJcharacter::RS_draw(mode);
}

template <> void LukeEndorPlayer::RS_delete()
{
    static_cast<PLAYER *>(this)->RS_free();
    RS_getCharacter()->RS_free();
    RS_freeModel();
    if (grenades) {
        PLAYERWeaponManager::RS_removeWeapon(grenades);
        delete grenades;
    }
    delete this;
}

template <> int LukeEndorPlayer::RS_getMuzzleNode()
{
    return 0;
}

template <> void LukeEndorPlayer::RS_update()
{
    RS_updatePlayer(frame_seconds);
    RS_lukeUpdate(*this);
}

template <> void LukeEndorPlayer::RS_applyVelocity()
{
    RS_moveByVelocity(1, frame_seconds);
}

template <> void LukeEndorPlayer::RS_draw(int mode)
{
    if (RS_isVisible())
        OBJcharacter::RS_draw(mode);
}

template <> void LukeRalltiirPlayer::RS_delete()
{
    static_cast<PLAYER *>(this)->RS_free();
    RS_getCharacter()->RS_free();
    RS_freeModel();
    if (grenades) {
        PLAYERWeaponManager::RS_removeWeapon(grenades);
        delete grenades;
    }
    delete this;
}

template <> int LukeRalltiirPlayer::RS_getMuzzleNode()
{
    return 0;
}

template <> void LukeRalltiirPlayer::RS_update()
{
    RS_updatePlayer(frame_seconds);
    RS_lukeUpdate(*this);
}

template <> void LukeRalltiirPlayer::RS_applyVelocity()
{
    RS_moveByVelocity(1, frame_seconds);
}

template <> void LukeRalltiirPlayer::RS_draw(int mode)
{
    if (RS_isVisible())
        OBJcharacter::RS_draw(mode);
}

template <> void LukePilotPlayer::RS_delete()
{
    static_cast<PLAYER *>(this)->RS_free();
    RS_getCharacter()->RS_free();
    RS_freeModel();
    if (grenades) {
        PLAYERWeaponManager::RS_removeWeapon(grenades);
        delete grenades;
    }
    delete this;
}

template <> int LukePilotPlayer::RS_getMuzzleNode()
{
    return 0;
}

template <> void LukePilotPlayer::RS_update()
{
    RS_updatePlayer(frame_seconds);
    RS_lukeUpdate(*this);
}

template <> void LukePilotPlayer::RS_applyVelocity()
{
    RS_moveByVelocity(1, frame_seconds);
}

template <> void LukePilotPlayer::RS_draw(int mode)
{
    if (RS_isVisible())
        OBJcharacter::RS_draw(mode);
}

template <> void WedgePlayer::RS_delete()
{
    static_cast<PLAYER *>(this)->RS_free();
    RS_getCharacter()->RS_free();
    RS_freeModel();
    if (grenades) {
        PLAYERWeaponManager::RS_removeWeapon(grenades);
        delete grenades;
    }
    delete this;
}

template <> int WedgePlayer::RS_getMuzzleNode()
{
    return 0;
}

template <> void WedgePlayer::RS_update()
{
    RS_updatePlayer(frame_seconds);
    RS_lukeUpdate(*this);
}

template <> void WedgePlayer::RS_applyVelocity()
{
    RS_moveByVelocity(1, frame_seconds);
}

template <> void WedgePlayer::RS_draw(int mode)
{
    if (RS_isVisible())
        OBJcharacter::RS_draw(mode);
}

template <> void LeiaBespinPlayer::RS_delete()
{
    static_cast<PLAYER *>(this)->RS_free();
    RS_getCharacter()->RS_free();
    RS_freeModel();
    if (grenades) {
        PLAYERWeaponManager::RS_removeWeapon(grenades);
        delete grenades;
    }
    delete this;
}

template <> int LeiaBespinPlayer::RS_getMuzzleNode()
{
    return 0;
}

template <> void LeiaBespinPlayer::RS_update()
{
    RS_updatePlayer(frame_seconds);
    OBJleiaCharacterIK__RS_update(*this);
}

template <> void LeiaBespinPlayer::RS_applyVelocity()
{
    RS_moveByVelocity(1, frame_seconds);
}

template <> void LeiaBespinPlayer::RS_draw(int mode)
{
    if (RS_isVisible())
        OBJcharacter::RS_draw(mode);
}

// Han is removed from the level: the player, his character, his model and his grenades.
template <> void HanEndorPlayer::RS_delete()
{
    static_cast<PLAYER *>(this)->RS_free();
    RS_getCharacter()->RS_free();
    RS_freeModel();
    if (grenades) {
        PLAYERWeaponManager::RS_removeWeapon(grenades);
        delete grenades;
    }
    delete this;
}

template <> HanEndorPlayer *HanEndorPlayer::RS_create(int object_type)
{
    return new HanEndorPlayer(object_type);
}

template <> int HanEndorPlayer::RS_getMuzzleNode()
{
    return 0;
}

template <> void HanEndorPlayer::RS_update()
{
    RS_updatePlayer(frame_seconds);
    OBJhanCharacterIK__RS_update(*this);
}

template <> void HanEndorPlayer::RS_applyVelocity()
{
    RS_moveByVelocity(1, frame_seconds);
}

template <> void HanEndorPlayer::RS_draw(int mode)
{
    if (RS_isVisible())
        OBJcharacter::RS_draw(mode);
}

// Han is removed from the level: the player, his character, his model and his grenades.
template <> void HanEmpirePlayer::RS_delete()
{
    static_cast<PLAYER *>(this)->RS_free();
    RS_getCharacter()->RS_free();
    RS_freeModel();
    if (grenades) {
        PLAYERWeaponManager::RS_removeWeapon(grenades);
        delete grenades;
    }
    delete this;
}

template <> HanEmpirePlayer *HanEmpirePlayer::RS_create(int object_type)
{
    return new HanEmpirePlayer(object_type);
}

template <> int HanEmpirePlayer::RS_getMuzzleNode()
{
    return 0;
}

template <> void HanEmpirePlayer::RS_update()
{
    RS_updatePlayer(frame_seconds);
    OBJhanCharacterIK__RS_update(*this);
}

template <> void HanEmpirePlayer::RS_applyVelocity()
{
    RS_moveByVelocity(1, frame_seconds);
}

template <> void HanEmpirePlayer::RS_draw(int mode)
{
    if (RS_isVisible())
        OBJcharacter::RS_draw(mode);
}
