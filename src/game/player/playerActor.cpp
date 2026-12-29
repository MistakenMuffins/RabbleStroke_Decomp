// The class PLAYERactor.

#define Transform ST

class type_info;
#pragma implementation "PLAYERactor"

#include "audio/events.h"
#include "characters/character.h"
#include "collision/clsn.h"
#include "hud/target_computer.h"
#include "math_asm.h"
#include "models/model.h"
#include "physics/physics.h"
#include "player/player.h"
#include "player_craft/player_gun.h"
#include "tiles/tile_map.h"

PLAYERactor::PLAYERactor(OBJcharacter *object) : PLAYER(object), first_controller(this), second_controller(this)
{
    RS_initFields();
    is_on_foot = 1;
    character = 0;
    aim_target.object_handle = -1;
    keeps_aim_target = 0;
    lock_count = 0;
    main_lock = -1;
    int *handle = locked_objects;
    for (int i = 0; i < ACTOR_LOCK_COUNT; i++)
        *handle++ = -1;
    lock_state = ACTOR_LOCK_WAITS;
    lock_time = 0.0f;
    gets_health_back = 0;
    targeting = new PLAYERactorTargeting(this);
}

// The first values of what a player on foot keeps, for its constructor: he has no state and no way that he walks yet, holds no weapon, aims at nothing and has
// locked on nothing.
void PLAYERactor::RS_initFields()
{
    actor_state = ACTOR_STATE_COUNT;
    is_aiming = 2; // neither on nor off yet: whatever RS_setAiming gets first counts as a change
    way = ACTOR_WAY_COUNT;
    aim_time = 0.0f;
    aim_time_left = 0.0f;
    aim_yaw = 0.0f;
    aim_pitch = 0.0f;
    aim_range_part = 0.0f;
    aim_target.point = -1;
    aim_target.object_handle = -1;
    keeps_aim_target = 0;
    unk_6f4 = 0;
    local_aim_direction.RS_clear();
    wanted_body_direction.RS_clear();
    local_look_direction.RS_clear();
    look_angles.RS_clear();
    added_velocity.RS_clear();
    jump_time = 0.0f;
    fall_time = 0.0f;
    held_weapon_type = ACTOR_NO_WEAPON;
    uses_first_point = 0;
    uses_second_point = 0;
    is_animation_locked = 0;
    fall_speed = 0.0f;
    climb_speed = 0.0f;
    targeting = 0;
    lock_count = 0;
    main_lock = -1;
    for (int i = 0; i < ACTOR_LOCK_COUNT; i++) {
        locked_objects[i] = -1;
        unk_14a4[i] = -1;
    }
    lock_state = ACTOR_LOCK_WAITS;
    lock_time = 0.0f;
    is_locking = 0;
    gets_health_back = 0;
}

// A player on foot gets what finds out where he ends up when he hits something.
void PLAYERactor::RS_initClsnHandler()
{
    RS_initHealthSteps();

    PLAYERclsnHandler *handler = RS_createClsnHandler();

    handler->RS_initForPlayer(this);
    handler->flags = 0x280e;
    handler->friction = RS_getConfig()->co_friction;
    handler->restitution = RS_getConfig()->co_reflectance;
    RS_setClsnHandler(handler);
}

// The values that a player on foot starts with: he stands, looks ahead, and has no target.
void PLAYERactor::RS_resetActorState(int kind)
{
    RS_directionTurnerStart(&aim_turner, RS_getAimTurnSpeed(), &z_vector, &z_vector);
    RS_directionTurnerStart(&look_turner, 150.0f, &z_vector, &z_vector);
    aim_time = 0.0f;
    aim_time_left = 0.0f;
    RS_setAimYaw(0.0f);
    RS_setAimPitch(0.0f);
    if (kind == PLAYER_RESET_FIRST) {
        is_aiming = 0;
        unk_930(0);
    } else {
        RS_setAiming(0);
    }
    RS_getCharacter()->RS_stopAiming();
    RS_setWay(ACTOR_WAY_NONE);
    RS_characterResetActions(*RS_getCharacter());
    fall_time = 0.0f;
    RS_changeActorState(ACTOR_STANDS, 0, 16);
    RS_setAimRangePart(1.0f);
    *RS_getLocalAimDirection() = z_vector;
    RS_getMoveDirection()->RS_clear();
    RS_getWantedBodyDirection()->RS_clear();
    RS_getLocalLookDirection()->RS_clear();
    RS_getLookAngles()->RS_clear();
    RS_setAimPointUsed(0);
    RS_setLookPointUsed(0);
    jump_time = 0.0f;
    RS_setAnimationLocked(0);
    RS_setIdleState(0);
    RS_astFadeOutOverlay(*RS_playerGetAnimation(), 0.0f);

    OBJcharacterType2 *character2 = dynamic_cast<OBJcharacterType2 *>(RS_getCharacter());

    if (character2)
        character2->RS_stopBlocking();
    if (RS_getFirstController())
        RS_getFirstController()->RS_resetFilter();
    if (RS_getSecondController())
        RS_getSecondController()->RS_resetFilter();
}

// Gives a player on foot his first values again: with PLAYER_RESET_STATE what makes his movement smooth and his weapon, with PLAYER_RESET_SPEED he
// stands.
void PLAYERactor::RS_resetValues(int flags, int reason)
{
    PLAYER::RS_resetValues(flags, reason);
    if (flags & 2) {
        filter.RS_reset();
        filter.times[0] = 0.01f;
        filter.times[1] = 0.1f;
        filter.times[2] = 0.3f;
        filter.times[3] = 1.0f;
        filter.times[4] = 2.0f;
        filter.times[5] = 5.0f;
        if (RS_getFirstController())
            RS_getFirstController()->is_stick_slow = RS_hasSlowStick();
        RS_setLocking(0);
        RS_selectBestWeapon(flags, reason);
    }
    if (flags & 1) {
        added_velocity.RS_clear();
        RS_setFallSpeed(0.0f);
    }
}

// A player on foot, for one frame: what he does depends on his state (PLAYER_...). His weapon is hidden while he moves, so that he does not run into it.
void PLAYERactor::RS_updatePlayer(float frame_time)
{
    RS_stopTurning();
    RS_startFrame();
    RS_applyGameSettings();
    switch (RS_playerStateGet(&player_state)) {
    case PLAYER_IS_DESTROYED:
    case PLAYER_TURNS_BACK:
    case PLAYER_TAKES_OFF:
    case PLAYER_WAITS:
        return;
    case PLAYER_STARTS:
        RS_updateSpeedFactors(frame_time);
        RS_setPlayTime(RS_getPlayTime() + frame_time);
        break;
    case PLAYER_IN_SHOT:
        RS_updateCameraShot(frame_time);
        return;
    case PLAYER_CHANGES_CRAFT:
        RS_updateCraftSwitch(frame_time);
        break;
    case PLAYER_FALLS:
        RS_updateDeath(frame_time);
        if (RS_getDamageState() == DAMAGE_DESTROYED)
            return;
        break;
    case PLAYER_PLAYS:
        RS_getCharacter()->RS_undoLegOffset();
        RS_setPlayTime(RS_getPlayTime() + frame_time);
        RS_updateControls(frame_time);
        RS_updateHealth(frame_time);
        RS_updateSpeedFactors(frame_time);
        break;
    }

    OBJcharacterWeapon *weapon = RS_characterGetWeapon(RS_getCharacter());

    if (weapon)
        weapon->RS_hide(1);
    RS_updateMovement(frame_time);
    weapon = RS_characterGetWeapon(RS_getCharacter());
    if (weapon)
        weapon->RS_hide(0);
    RS_updateGround(frame_time);
    RS_getCameraManager()->RS_update(frame_time);
    PLAYERWeaponManager::RS_updateWeapons(frame_time);
}

// A player on foot stands on the ground that was found below one of his points: it counts for him.
void PLAYERactor::RS_takePointGround(float seconds, const Transform *transform, const PlayerGround *point_ground, PlayerGround *ground)
{
    if (ground->is_found)
        ground->RS_keepLast();

    Vec3 up = RS_getCurrentUpTransform()->rotation[1];

    ground->height = point_ground->height;
    ground->normal = point_ground->normal;
    ground->distance = transform->position.RS_dot(up) - ground->height;
    ground->object_handle = point_ground->object_handle;
    if (!ground->is_found)
        ground->RS_start(up, 90.0f);
    else
        ground->RS_smooth(transform, up, seconds);
    ground->is_found = 1;
}

// A player on foot looks for the ground below a place. He only counts as standing on an object while he is less than 0.2 above it.
void PLAYERactor::RS_findGround(float seconds, const Transform *transform, PlayerGround *ground)
{
    if (ground->is_found)
        ground->RS_keepLast();

    Vec3 down; // not used
    Vec3 up = RS_getCurrentUpTransform()->rotation[1];
    GroundHit hit;
    int is_there = 0;
    down.RS_setScaled(up, -1.0f);
    if (RS_playerFindGroundHeight(&transform->position, &ground->height, &hit, 1)) {
        ground->normal = hit.normal;
        ground->distance = transform->position.RS_dot(up) - ground->height;
        if (ground->distance < 0.2f)
            ground->object_handle = hit.object_handle;
        is_there = 1;
    }
    const Vec3 &u = up;
    if (!ground->is_found) {
        if (is_there)
            ground->RS_start(u, 90.0f);
    } else {
        ground->RS_smooth(transform, up, seconds);
    }
    if (is_there)
        ground->is_found = 1;
}

// A player on foot looks for the ground, for one frame: below himself and below each of his points. If the highest one of the points is
// higher than what is below himself, it counts for him.
void PLAYERactor::RS_updateGround(float seconds)
{
    float highest = -1000000.0f;
    int highest_point = -1;

    for (unsigned int i = 0; i < points.RS_getCount(); i++) {
        RS_tagPointUpdate(&points[i].point, seconds, 0);
        RS_findGround(seconds, &points[i].point.RS_getTransform(), &points[i].ground);
        if (points[i].ground.height > highest) {
            highest = points[i].ground.height;
            highest_point = i;
        }
    }
    RS_findGround(seconds, RS_getTransform(), RS_getGround());
    if (highest_point != -1 && RS_getGround()->height <= highest && points[highest_point].ground.is_found)
        RS_takePointGround(seconds, RS_getTransform(), &points[highest_point].ground, RS_getGround());
    RS_getCharacter()->ground_height = RS_getGround()->height;
}

// A player on foot changes to the view from inside or back. Inside he cannot use his weapons.
void PLAYERactor::RS_setInsideView(int is_inside)
{
    PLAYER::RS_setInsideView(is_inside);
    if (is_inside) {
        RS_setWeaponButtons(0, 1);
        RS_getInput()->RS_setButtonOff(BUTTON_SABER, 1);
        RS_getInput()->RS_setButtonOff(BUTTON_FIRE, 1);
        RS_getInput()->RS_setButtonOff(BUTTON_SECOND_WEAPON, 1);
        RS_getInput()->RS_setButtonOff(BUTTON_AIM, 1);
        RS_getInput()->RS_setButtonOff(BUTTON_CHANGE_WEAPON, 1);
        RS_targetCompSetTapFlag(&target_computer_switch, player, 1, 1);
    } else {
        if (RS_getBestGun() == ACTOR_NO_WEAPON)
            RS_setWeaponButtons(1, 1);
        else
            RS_setWeaponButtons(0, 1);
        RS_getInput()->RS_setButtonOff(BUTTON_CHANGE_WEAPON, 0);
        RS_targetCompSetTapFlag(&target_computer_switch, player, 0, 0);
    }
}

// A player on foot is destroyed: he falls down dead with a cry, lets go of his weapon, and his controller shakes.
void PLAYERactor::RS_destroy(const GroundHit *hit, Message *message)
{
    if (RS_getDamageState() == DAMAGE_FALLS)
        RS_setDeathTimeLeft(RS_getDefaultDeathTime());
    if (RS_getGround()->is_found && RS_getGround()->distance > 0.05f)
        RS_putOnGround(0, 0.0f);
    RS_setVelocity(zero_vector);
    RS_getCharacter()->RS_fallDead(0, -1);

    OBJcharacterType2 *character2 = dynamic_cast<OBJcharacterType2 *>(RS_getCharacter());

    if (character2)
        character2->RS_stopBlocking();
    RS_setActorState(ACTOR_IS_DESTROYED);

    CharacterSpeech speech;

    speech.kind = SPEECH_KIND_PLAYER;
    speech.place = RS_getTransform()->position;
    speech.chance = 100;
    speech.min_volume = 60;
    speech.max_volume = 127;
    speech.curve = 1.0f;
    speech.max_distance = 100.0f;
    speech.unk_20 = 0;
    speech.unk_24 = 255;
    RS_speechPlayForCharacter(&speech, 0);
    RS_setAiming(0);
    RS_getCharacter()->RS_stopAiming();
    RS_setDamageState(DAMAGE_DESTROYED);
    RS_rumbleStart(rumble, RUMBLE_DESTROYED);

    for (unsigned int i = 0; i < RS_getForceCount(); i++) {
        if (RS_isForceOn(RS_getForces()[i]) && RS_getForces()[i].kind == 2)
            RS_getForces()[i].flags &= ~FORCE_IS_ON;
    }
}

// A player on foot, for one frame: looks for the ground. If he stands on an object that others can stand on, it is told so.
void PLAYERactor::RS_updateDeath(float seconds)
{
    PLAYER::RS_updateDeath(seconds);
    RS_updateGround(seconds);
    if (RS_getGround()->is_found) {
        R3Object *object = RS_handleToObject(RS_getGround()->object_handle);

        if (object) {
            StandOnBase *base = dynamic_cast<StandOnBase *>(object);

            if (base)
                base->RS_addObject(RS_getObject()->handle, &RS_getTransform()->position);
        }
    }
}

// A player on foot gets his health back slowly while he stands still, in levels where that is allowed.
void PLAYERactor::RS_updateHealth(float seconds)
{
    PLAYER::RS_updateHealth(seconds);
    if (RS_isHealing() && RS_getActorState() == ACTOR_STANDS && RS_isNearZero(RS_getTransform()->speed)) {
        float health = RS_getHealth() + RS_getMaxHealth() / RS_getHealTime() * seconds;

        if (health > RS_getMaxHealth())
            health = RS_getMaxHealth();
        RS_setHealth(health);
    }
}

void PLAYERactor::RS_setGrenadeCount(int)
{
}

OBJcharacter* PLAYERactor::RS_getCharacterConst()
{
    return character;
}

OBJcharacter* PLAYERactor::RS_getCharacter()
{
    return character;
}

AstHandler *PLAYERactor::RS_getAnimation()
{
    return RS_playerGetAnimationConst();
}

AstHandler *PLAYERactor::RS_getAnimationConst()
{
    return RS_playerGetAnimation();
}

PLAYERcontrollerInfo *PLAYERactor::RS_getFirstController()
{
    return &first_controller;
}

PLAYERcontrollerInfo *PLAYERactor::RS_getFirstControllerConst()
{
    return &first_controller;
}

int PLAYERactor::RS_hasSlowStick()
{
    return 0;
}

PLAYERcontrollerInfo *PLAYERactor::RS_getSecondController()
{
    return &second_controller;
}

PLAYERcontrollerInfo *PLAYERactor::RS_getSecondControllerConst()
{
    return &second_controller;
}

ActorState PLAYERactor::RS_getActorState()
{
    return actor_state;
}

void PLAYERactor::RS_setActorState(ActorState value)
{
    actor_state = value;
}

void PLAYERactor::RS_changeActorState(ActorState value, const Transform *, int)
{
    actor_state = value;
}

float PLAYERactor::RS_getAimTime()
{
    return aim_time;
}

void PLAYERactor::RS_setAimTime(float seconds)
{
    aim_time = seconds;
}

float PLAYERactor::RS_getAimTimeLeft()
{
    return aim_time_left;
}

void PLAYERactor::RS_setAimTimeLeft(float seconds)
{
    aim_time_left = seconds;
}

int PLAYERactor::RS_isAiming()
{
    return is_aiming;
}

// By so many degrees per second his aim turns, at least (RS_directionTurnerStart).
float PLAYERactor::RS_getAimTurnSpeed()
{
    return 300.0f;
}

float PLAYERactor::RS_getAimYaw()
{
    return aim_yaw;
}

void PLAYERactor::RS_setAimYaw(float yaw)
{
    aim_yaw = yaw;
}

float PLAYERactor::RS_getAimPitch()
{
    return aim_pitch;
}

void PLAYERactor::RS_setAimPitch(float value)
{
    aim_pitch = value;
}

float PLAYERactor::RS_getAimRangePart()
{
    return aim_range_part;
}

void PLAYERactor::RS_setAimRangePart(float value)
{
    aim_range_part = value;
}

// Where he aims, in his own axes, but it only turns there slowly.
Vec3 *PLAYERactor::RS_getSmoothAimDirection()
{
    return &aim_turner.direction;
}

// Where he aims, in his own axes.
Vec3 *PLAYERactor::RS_getLocalAimDirection()
{
    return &local_aim_direction;
}

Vec3 *PLAYERactor::RS_getWantedBodyDirection()
{
    return &wanted_body_direction;
}

// The direction that he aims in, in his own axes.
Vec3 *PLAYERactor::RS_getLocalLookDirection()
{
    return &local_look_direction;
}

// Two angles for the same, in degrees.
Vec3 *PLAYERactor::RS_getLookAngles()
{
    return &look_angles;
}

TAGpoint &PLAYERactor::RS_playerGetAimPoint()
{
    return first_point;
}

TAGpoint *PLAYERactor::RS_getAimPointConst()
{
    return &first_point;
}

void PLAYERactor::RS_setAimPoint(const TAGpoint *aim)
{
    first_point = *aim;
}

int PLAYERactor::RS_isAimPointUsed()
{
    return uses_first_point;
}

void PLAYERactor::RS_setAimPointUsed(int value)
{
    uses_first_point = value;
}

extern "C" {

int fn_7F490578(PLAYERactor *owner)
{
    return owner->unk_6f4;
}

void fn_7F490580(PLAYERactor *owner, int value)
{
    owner->unk_6f4 = value;
}

}

TAGpoint &PLAYERactor::RS_getLookPoint()
{
    return second_point;
}

TAGpoint *PLAYERactor::RS_getLookPointConst()
{
    return &second_point;
}

void PLAYERactor::RS_setLookPoint(const TAGpoint *point)
{
    second_point = *point;
}

int PLAYERactor::RS_isLookPointUsed()
{
    return uses_second_point;
}

void PLAYERactor::RS_setLookPointUsed(int value)
{
    uses_second_point = value;
}

TAGpoint &PLAYERactor::RS_getRopePoint()
{
    return third_point;
}

TAGpoint *PLAYERactor::RS_getRopePointConst()
{
    return &third_point;
}

int PLAYERactor::RS_isAnimationLocked()
{
    return is_animation_locked;
}

void PLAYERactor::RS_setAnimationLocked(int value)
{
    is_animation_locked = value;
}

int PLAYERactor::RS_getHeldWeaponType()
{
    return held_weapon_type;
}

const List<OBJcharacterWeapon::WEAPON_TYPE> *PLAYERactor::RS_getWeaponTypesConst()
{
    return &weapon_types;
}

List<OBJcharacterWeapon::WEAPON_TYPE> *PLAYERactor::RS_getWeaponTypes()
{
    return &weapon_types;
}

// The ammo that a player on foot has left for a type of weapon; -1: he does not have it.
int PLAYERactor::RS_playerGetAmmo(int weapon_type)
{
    return amounts[weapon_type];
}

void PLAYERactor::RS_playerSetAmmo(int weapon_type, int amount)
{
    amounts[weapon_type] = amount;
}

ActorWay PLAYERactor::RS_getWay()
{
    return way;
}

void PLAYERactor::RS_setWay(ActorWay value)
{
    way = value;
}

float PLAYERactor::RS_getFallSpeed()
{
    return fall_speed;
}

void PLAYERactor::RS_setFallSpeed(float value)
{
    fall_speed = value;
}

int PLAYERactor::RS_isLocking()
{
    return is_locking;
}

void PLAYERactor::RS_setLocking(int value)
{
    is_locking = value;
}

int PLAYERactor::RS_getIdleState()
{
    return idle_state;
}

void PLAYERactor::RS_setIdleState(int value)
{
    idle_state = value;
}

int PLAYERactor::RS_isHealing()
{
    return gets_health_back;
}

void PLAYERactor::RS_setHealing(int value)
{
    gets_health_back = value;
}

extern "C" {

float fn_7F4906BC(PLAYERactor *)
{
    return 0.0f;
}

}

int PLAYERactor::RS_getMuzzleNode()
{
    return 0;
}

// Destructor of a player on foot: also deletes what picks his targets.
PLAYERactor::~PLAYERactor()
{
    delete targeting;
}

// Sets a player on foot up and makes the forces that act on him.
void PLAYERactor::RS_createForces()
{
    PLAYER::RS_createForces();
    RS_setForces(new PLAYERforce[5]);
}

// Deletes the forces that move a player on foot, or in a craft.
void PLAYERactor::RS_freeForces()
{
    if (RS_getForces()) {
        delete[] RS_getForces();
        RS_setForces(0);
    }
    PLAYER::RS_freeForces();
}

// A player on foot: makes what finds out whether he touches something.
PLAYERclsnHandler *PLAYERactor::RS_createClsnHandler()
{
    return new PLAYERclsnHandlerActor(0);
}

// A player on foot gets the weapons that he starts with.
void PLAYERactor::RS_createParts()
{
    RS_giveStartWeapons();
    RS_getCharacter()->unk_213 = 127;
}

void PLAYERactor::RS_freeParts()
{
    return RS_removeAllWeaponTypes();
}

void PLAYERactor::RS_startFrame()
{
    PLAYER::RS_startFrame();
}

float PLAYERactor::RS_getCollisionDamage(const Vec3 &, const GroundHit *)
{
    return 0.0f;
}

// A player on foot is pushed out of the ground: the deeper he is in it, the faster.
void PLAYERactor::RS_pushOutOfGround(float seconds)
{
    GroundHit hit;
    float height = RS_getHeightAboveGround(&hit);

    if (height > 0.0f)
        return;
    RS_getVelocity()->RS_setAlong(*RS_getVelocity(), hit.normal, RS_abs(height) / seconds);
}

// What happens when a player on foot has no health left. If he is more than 4 above the ground he falls, to the place on the
// ground below him.
int PLAYERactor::RS_getDeathKind(const Message *message, int kind, Vec3 *place)
{
    if (RS_getGround()->is_found && RS_getGround()->distance > 4.0f) {
        *place = RS_getTransform()->position;
        place->u.values[1] = RS_getGround()->height;

        int result = 2;

        if (kind)
            result = kind;
        return result;
    }
    return PLAYER::RS_getDeathKind(message, kind, place);
}

// A player on foot whose health has run out starts to fall. If he was falling for that reason already, he is destroyed.
void PLAYERactor::RS_startDeathFall(const GroundHit *hit)
{
    if (RS_getDamageState() == DAMAGE_FALLS) {
        RS_setDeathTimeLeft(2.0f);
        RS_destroy(hit, 0);
    } else {
        RS_setDamageState(DAMAGE_FALLS);
        RS_startFall();
    }
}
