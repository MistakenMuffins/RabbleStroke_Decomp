// The class PLAYERcraft.

class type_info;
#pragma implementation "PLAYERcraft"

#include "animation/curve.h"
#include "audio/sound_emitter.h"
#include "camera/player_camera.h"
#include "collision/clsn.h"
#include "hud/hud.h"
#include "level_data/level_data.h"
#include "main/saved_game.h"
#include "math_asm.h"
#include "models/model.h"
#include "objects/object.h"
#include "objects/object_table.h"
#include "physics/physics.h"
#include "player/player.h"
#include "player/player_force.h"
#include "player/stats.h"
#include "player_craft/cockpit.h"
#include "player_craft/gun_handler.h"
#include "player_craft/player_gun.h"
#include "system/array.h"
#include "system/array_code.h"
#include "weapons/weapon.h"

// Gives all fields of a craft their first values, before it has any parts.
void PLAYERcraft::RS_resetCraft()
{
    RS_clearRotation(aligned_rotation);
    level_delay = 0.0f;
    level_turn.RS_clear();
    cockpit = 0;
    wings = 0;
    has_droid = 0;
    can_repair = 0;
    auto_level = 0;
    auto_roll = 0;
    can_auto_align = 0;
    are_wings_open = 0;
    yaws_around_own_axis = 0;
    auto_level_and_roll = 0;
    turns_around_own_axes = 0;
    is_nose_vertical = 0;
    field_6e0 = 0;
    time_beyond_height_limits = 0.0f;
    turnback.RS_reset();
    RS_memClear(&tight_turn, sizeof(tight_turn));
    slide_brake_time = 0.0f;
    slide_straight_time = 0.0f;
    speedup_progress = 0.0f;
    speedup_time = 0.0f;
    speedup_wait_scale = 0.0f;
    has_played_flyby_sound = 0;
}

// A craft gets what finds out where it ends up when it hits something.
void PLAYERcraft::RS_initClsnHandler()
{
    RS_initHealthSteps();

    PLAYERclsnHandler *handler = RS_createClsnHandler();

    handler->RS_initForPlayer(this);
    handler->hidden_object_types.RS_add(26);
    handler->restitution = RS_getConfig()->co_reflectance;
    handler->friction = RS_getConfig()->co_friction;
    handler->avoids_being_inside = 0;
    if (RS_getConfig()->walks)
        handler->flags = 0x280a;
    else
        handler->flags = 0x281e;
    RS_setClsnHandler(handler);
}

// Gives the craft its first values, or those that are asked for: its droid, its controls and wings, the forces that let it wobble and hover.
void PLAYERcraft::RS_resetValues(int flags, int kind)
{
    PLAYER::RS_resetValues(flags, kind);
    if (kind == PLAYER_RESET_FIRST || kind == PLAYER_RESET_AGAIN) {
        RS_setCanRepair(2);
        RS_setHasDroid(RS_getCraftConfig()->has_droid);
    }
    if (flags & PLAYER_RESET_STATE) {
        are_wings_open = 1;
        tight_turn.unk_0 = 0;
        tight_turn.unk_8 = 0;
        tight_turn.unk_4 = 0;
        tight_turn.is_on = 0;
        tight_turn.was_24_down = 0;
        tight_turn.was_16_down = 0;
        is_nose_vertical = 0;
        level_delay = RS_getCraftConfig()->auto_align_delay;
        time_beyond_height_limits = 0.0f;
        RS_resetTurnback(kind);
        turns_around_own_axes = 0;
        RS_resetGuns(kind);
        RS_endSpeedup();
        if (wings) {
            wings->RS_setWingsOpen();
            RS_ownerBroadcastWeaponEvent(this, WEAPON_EVENT_WINGS_OPEN, 0);
        }
    }
    if (flags & PLAYER_RESET_SPEED) {
        RS_removeAllForces();
        if (!RS_getConfig()->walks) {
            if (RS_getCraftConfig()->hovers) {
                PLAYERforce force;

                force.RS_setWobble(RS_getBobXMagnitude(), RS_getBobYMagnitude(), RS_getBobXSpeed(), RS_getBobYSpeed(), RS_getBobKSpring(),
                    RS_getBobKDamping());
                RS_addForce(&force);
                force.RS_reset();
                force.RS_setHover(RS_getHoverKSpring(), RS_getHoverKDamping());
                force.RS_setFlags(FORCE_IS_ENDLESS);
                RS_addForce(&force);
            } else {
                PLAYERforce force;

                force.RS_setWobble(RS_getBobXMagnitude(), RS_getBobYMagnitude(), RS_getBobXSpeed(), RS_getBobYSpeed(), RS_getBobKSpring(),
                    RS_getBobKDamping());
                RS_addForce(&force);
            }
        }
        slide_straight_time = slide_brake_time = 0.0f;
    }
    if (flags & PLAYER_RESET_PLACE)
        RS_resetTurnback(kind);
}

// Whether the camera of the player sees one of the objects that the level wants him to see.
int PLAYERcraft::RS_seesWatchedObject()
{
    if (player_manager->watched_l3d_objects.RS_getCount() == 0)
        return 0;
    for (unsigned int i = 0; i < player_manager->watched_l3d_objects.RS_getCount(); i++) {
        int handle = RS_recordObjectIterFirst(player_manager->watched_l3d_objects[i], 0);

        if (handle != NO_HANDLE) {
            R3Object *object = (R3Object *)RS_handleResolve(handle);
            Sphere sphere;

            if (object && object->RS_calcSphere(&sphere) && RS_getCameraManager()->RS_seesSphere(sphere.radius, &sphere.center))
                return 1;
        }
    }
    return 0;
}

// Whether the nose of the craft points to where down is for the player. Down is against the up axis of RS_getUpTransformConst, and there is none with
// RS_isInSpace. But if RS_getAlignTargetConst gives something, the place of RS_getUpTransformConst counts: the nose points up while the craft is
// below that place, or down while it is above it.
int PLAYERcraft::RS_isNoseDown()
{
    if (!RS_getAlignTargetConst()) {
        if (!RS_isInSpace() && RS_getTransform()->rotation[2].RS_dot(RS_getUpTransformConst()->rotation[1]) < 0.0f)
            return 1;
    } else {
        if ((RS_getTransform()->rotation[2].u.values[1] > 0.0f
             && RS_getTransform()->position.u.values[1] < RS_getUpTransformConst()->position.u.values[1]) || (RS_getTransform()->rotation[2].u.values[1] < 0.0f && RS_getTransform()->position.u.values[1] > RS_getUpTransformConst()->position.u.values[1]))
            return 1;
    }
    return 0;
}

// How much something that the craft flies into counts for its damage, by its size: from 0.2 for small objects to 1 for those
// of more than 2.5 times its own size and for all that is not an object.
float PLAYERcraft::RS_getCollisionDamageScale(const GroundHit *hit)
{
    if (hit && !hit->kind) {
        R3Object *object = (R3Object *)RS_handleResolve(hit->object_handle);

        if (object) {
            const Sphere *sphere = object->RS_getSphere();

            if (sphere)
                return RS_clamp(sphere->radius / (RS_getObjectConst()->RS_getSphere()->radius * 2.5f), 0.2f, 1.0f);
        }
    }
    return 1.0f;
}

// The damage that a craft gets when it flies into something: the more straight it hits it, the more. direction: how it flies.
float PLAYERcraft::RS_getCollisionDamage(const Vec3 &direction, const GroundHit *hit)
{
    float scale = RS_getCollisionDamageScale(hit);

    if (RS_isNear(direction, zero_vector))
        return 0.0f;

    Vec3 way = direction;

    RS_vec3Normalize(&way);

    float cosine = way.RS_dot(hit->normal_2);

    if (cosine > 0.0f)
        return 0.0f;

    float angle = 180.0f - RS_abs(RS_toDegrees(RS_acos(cosine)));
    float fatal_angle = RS_getFatalCollisionAngle(hit);
    int is_object = RS_hitIsObject(hit);

    if (angle < fatal_angle)
        return RS_playerGetHealthStep(this, 6);
    float sideways = 90.0f;

    if (angle >= sideways)
        return 0.0f;

    int upper = RS_getCraftConfigConst()->collision_upper_damage;
    int lower = RS_getCraftConfigConst()->collision_lower_damage;

    if (is_object) {
        upper = RS_getCraftConfigConst()->collision_object_upper_damage;
        lower = RS_getCraftConfigConst()->collision_object_lower_damage;
    }

    float upper_damage = RS_playerGetHealthStep(this, upper);
    float lower_damage = RS_playerGetHealthStep(this, lower);
    float part = RS_clamp(1.0f - angle / sideways, 0.0f, 1.0f);
    float damage = RS_lerp(lower_damage, upper_damage, part * part);

    if (RS_floatIsInvalid(damage))
        damage = RS_playerGetHealthStep(this, 4);
    return damage * scale;
}

// Takes over the settings of the game that a craft needs. A script can turn the first one off for a player (no_auto_level), and a level the camera
// that chases enemies (PLAYERS_NO_CHASE_CAMERA), whatever the player has set.
void PLAYERcraft::RS_applyGameSettings()
{
    auto_roll = current_saved_game.settings & GAME_SETTING_AUTO_ROLL ? 1 : 0;
    auto_level = current_saved_game.settings & GAME_SETTING_AUTO_LEVEL ? 1 : 0;
    RS_getCameraManager()->can_chase = current_saved_game.settings & GAME_SETTING_ENEMY_CAMERA ? 1 : 0;
    if (!auto_roll || !auto_level)
        auto_level_and_roll = 0;
    else
        auto_level_and_roll = 1;
    if (player_manager->RS_getInfo(player)->no_auto_level)
        auto_level = 0;
    if (player_manager->flags & PLAYERS_NO_CHASE_CAMERA)
        RS_getCameraManager()->can_chase = 0;
}

// Updates a craft for one frame, by what the player does now: while he plays the controls, his health, the ground and his weapons; else only
// the parts that go on then.
void PLAYERcraft::RS_updatePlayer(float seconds)
{
    RS_stopTurning();
    RS_startFrame();
    RS_applyGameSettings();
    RS_updateFlybySound();
    switch (RS_playerStateGet(&player_state)) {
    case PLAYER_STARTS:
        RS_setPlayTime(RS_getPlayTime() + seconds);
        RS_updateSpeedFactors(seconds);
        RS_updateAutopilot(seconds);
        if (RS_getPlayTime() > 0.5f && !RS_getCameraManager()->RS_isStartActive()) {
            RS_playerStateSet(&player_state, PLAYER_PLAYS);
            return;
        }
        break;
    case PLAYER_IN_SHOT:
        RS_updateCameraShot(seconds);
        return;
    case PLAYER_WAITS:
        RS_updateCraftSwitchWait(seconds);
        return;
    case PLAYER_FALLS:
        RS_updateDeath(seconds);
        if (RS_getDamageState() == DAMAGE_DESTROYED)
            return;
        break;
    case PLAYER_CHANGES_CRAFT:
        RS_updateHealth(seconds);
        RS_updateSpeedFactors(seconds);
        RS_updateCraftSwitch(seconds);
        break;
    case PLAYER_TAKES_OFF:
        RS_updateSpeedFactors(seconds);
        RS_updateTakeoff(seconds);
        if (RS_playerStateGet(&player_state) == PLAYER_PLAYS)
            return;
        break;
    case PLAYER_TURNS_BACK:
        RS_updateAutopilot(seconds);
        break;
    case PLAYER_PLAYS:
        RS_setPlayTime(RS_getPlayTime() + seconds);
        RS_updateControls(seconds);
        RS_updateHealth(seconds);
        RS_updateSpeedFactors(seconds);
        RS_updateAutopilot(seconds);
        break;
    case PLAYER_IS_DESTROYED:
        return;
    }
    RS_updateMovement(seconds);
    RS_updateGround(seconds);
    RS_getCameraManager()->RS_update(seconds);
    RS_updateGuns(seconds);
    PLAYERWeaponManager::RS_updateWeapons(seconds);
}

// Pushes a craft that is in the ground out of it. A walker stays where it is, and so does a craft in space.
void PLAYERcraft::RS_pushOutOfGround(float seconds)
{
    if (RS_isInSpace() || RS_getConfig()->walks)
        return;

    GroundHit hit;
    float height = RS_getHeightAboveGround(&hit);

    if (height > 0.0f)
        return;

    Matrix34 matrix;
    Vec3 position;

    Mtx43ToMtxScaled(RS_getTransform(), matrix);
    if (RS_getClsnHandler()->RS_moveInDirection(matrix, &y_vector, RS_abs(height) + 0.01f, &position, 1) < 1.0f) {
        position = RS_getTransform()->position;
        // BUG: height is 0 or less, so this is 0.02 less than the way above, which adds 0.01 after RS_abs. A craft that is deeper than 0.01 ends 0.01
        // below the ground.
        position.u.values[1] += RS_abs(height + 0.01f);
    }
    RS_setPosition(position);
}

// Looks for the ground below the craft. For one that hovers low the ground where it will be soon counts as well, the less the further it is away.
void PLAYERcraft::RS_findGround(float seconds, const Transform *transform, PlayerGround *ground)
{
    if (ground->is_found)
        ground->RS_keepLast();

    Vec3 down;
    Vec3 up = RS_getCurrentUpTransform()->rotation[1];
    GroundHit hit;

    down.RS_setScaled(up, -1.0f);
    ground->height = RS_getGroundHeight(2, &hit);
    ground->normal = hit.RS_getNormal();
    ground->distance = transform->position.RS_dot(up) - ground->height;
    ground->smooth_height = ground->height;
    ground->smooth_normal = ground->normal;
    ground->object_handle = hit.object_handle;

    float range = (RS_getCeilingHeight() - ground->smooth_height) * RS_getCraftConfig()->ground_range_part;

    if (RS_getHoverRoom() < 1.0f)
        ground->smooth_normal = up;
    if (!RS_getConfig()->walks && (ground->distance < RS_getCraftConfig()->hover_upper_height || RS_getCraftConfig()->hovers)) {
        float step = 0.25f; // seconds
        unsigned int count = 1;

        Vec3 place;

        ground->smooth_height = 0.0f;
        for (unsigned int i = 1; i <= 4; i++) {
            float share;

            place.RS_setAlong(transform->position, transform->velocity, i * step);

            float height = RS_playerGetGroundHeight(&place, &hit, RS_getConfig()->walks);

            if (RS_abs(hit.RS_getNormal().u.values[1]) > 0.3f && !(RS_abs(height - ground->height) > range)) {
                share = 1.0f - RS_responseCurve(0, RS_distance(hit.RS_getPosition(), transform->position), 0.0f, range, 0);
                count++;
                ground->smooth_height += (height - ground->height) * share;
                ground->smooth_normal.RS_addScaledBy(hit.RS_getNormal(), share);
            }
        }
        RS_getCraftConfig();
        if (count > 1) {
            float scale = 1.0f / count;

            ground->smooth_height *= scale;
            ground->smooth_normal.RS_scale(scale);
            RS_vec3Normalize(&ground->smooth_normal);
        }
        ground->smooth_height += ground->height;
    }
    RS_vec3Normalize(&ground->smooth_normal);
    if (RS_getHoverRoom() < 1.0f) {
        ground->smooth_normal = up;
        ground->normal = up;
    }
    ground->smooth_distance = transform->position.RS_dot(up) - ground->smooth_height;
    if (!ground->is_found) {
        ground->last_distance = ground->distance;
        ground->last_height = ground->height;
        ground->last_smooth_distance = ground->distance;
        ground->last_normal = ground->normal;
        ground->last_smooth_normal = ground->smooth_normal;
        ground->last_smooth_height = ground->smooth_height;
        RS_directionTurnerStart(&ground->turner, 90.0f, &up, &up);
        ground->last_object_handle = -1;
    } else {
        const Vec3 &direction = ground->turner.direction;
        float angle = RS_abs(RS_toDegrees(RS_acos(ground->smooth_normal.RS_dot(direction))));

        if (angle > 1.0f) {
            RS_directionTurnerSetTarget(&ground->turner, &ground->smooth_normal);
            RS_directionTurnerSetMinSpeed(&ground->turner, angle * 4.0f);
        }
        RS_directionTurnerUpdate(&ground->turner, seconds);
        ground->smooth_normal = direction;
        RS_vec3Normalize(&ground->smooth_normal);
    }
    ground->is_found = 1;
}

// Whether R2 is there and works.
int PLAYERcraft::RS_hasDroid()
{
    return has_droid;
}

// Sets whether R2 is there and works.
void PLAYERcraft::RS_setHasDroid(int new_has_droid)
{
    has_droid = new_has_droid;
}

// Whether the shields of the craft load again by themselves: with R2, or if it can do that without him.
int PLAYERcraft::RS_rechargesShields()
{
    return RS_hasDroid() || RS_getCraftConfigConst()->recharges_shields;
}

// Whether the player can still let R2 repair the craft.
int PLAYERcraft::RS_canRepair()
{
    return can_repair;
}

// Sets whether the player can still let R2 repair the craft.
void PLAYERcraft::RS_setCanRepair(int new_can_repair)
{
    can_repair = new_can_repair;
}

// Whether the wings of the craft are open.
int PLAYERcraft::RS_areWingsOpen()
{
    return are_wings_open;
}

// Whether the craft does not walk: every one but the AT-ST and the AT-PT.
int PLAYERcraft::RS_doesNotWalk()
{
    return !RS_getConfigConst()->walks;
}

// How many seconds ago the speed-up was started.
float PLAYERcraft::RS_getSpeedupTime()
{
    return speedup_time;
}

// Sets how many seconds ago the speed-up was started.
void PLAYERcraft::RS_setSpeedupTime(float time)
{
    speedup_time = time;
}

// How far the speed-up is: 0 to 1 while it is on, up to 1.5 while the craft slows down again.
float PLAYERcraft::RS_getSpeedupProgress()
{
    return speedup_progress;
}

// Sets how far the speed-up is.
void PLAYERcraft::RS_setSpeedupProgress(float progress)
{
    speedup_progress = progress;
}

// The factor for the time that the craft needs between two speed-ups.
float PLAYERcraft::RS_getSpeedupWaitScale()
{
    return speedup_wait_scale;
}

// Sets the factor for the time that the craft needs between two speed-ups.
void PLAYERcraft::RS_setSpeedupWaitScale(float scale)
{
    speedup_wait_scale = scale;
}

// How many seconds have to pass from the start of one speed-up to the next one.
float PLAYERcraft::RS_getSpeedupWait()
{
    return RS_getBoostRechargeTime() * RS_getSpeedupWaitScale();
}

// Whether a craft that hovers turns its nose away from the ground by itself when it flies low and points at it: a setting of the craft, on by
// default. PLAYERcraft::RS_updateRotation asks for it.
int PLAYERcraft::RS_avoidsGround()
{
    return RS_getCraftConfigConst()->avoids_ground;
}

// Whether the harpoon is out: only the snow speeder has one.
int PLAYERcraft::RS_isTowCableOut()
{
    return 0;
}

// The guns that shoot by themselves at what flies behind the craft.
const Array<PLAYERgunHandler *> &PLAYERcraft::RS_getGunsConst() const
{
    return guns;
}

Array<PLAYERgunHandler *> &PLAYERcraft::RS_getGuns()
{
    return guns;
}

// How many guns the craft has besides those that the player aims.
unsigned int PLAYERcraft::RS_getGunCount()
{
    return guns.RS_getCount();
}

// One of the guns of the craft.
const PLAYERgunHandler *PLAYERcraft::RS_getGunConst(int gun) const
{
    return guns[gun];
}

// One of the guns of the craft, to change it.
PLAYERgunHandler *PLAYERcraft::RS_getGun(int gun)
{
    return guns[gun];
}

// How much room a craft has left below the greatest height above the ground that it can hover at (hover_ceiling): 1 is enough, 0 none.
// Below 1 PLAYERcraft::RS_turnNoseFromGround turns its nose down. Always 1 here: only the snow speeder, the land speeder and the speeder bikes work it out.
float PLAYERcraft::RS_getHoverRoom()
{
    return 1.0f;
}

// What the craft does about things in its way, for one frame: nothing here, so result stays as it is. Only the speeder bikes have a version of their
// own (PLAYERcraftBikeBase::RS_slideAlongObstacle).
int PLAYERcraft::RS_slideAlongObstacle(float, const Vec3 *, Vec3 *)
{
    return 0;
}

void PLAYERcraft::RS_playFlybySound()
{
}

void PLAYERcraft::RS_playSpeedupEffect()
{
}

// Whether he gets another craft now: he is in one of the three states for that.
int PLAYERcraft::RS_isSwitchingCraft()
{
    if (RS_playerStateGet(&player_state) == PLAYER_CHANGES_CRAFT || RS_playerStateGet(&player_state) == PLAYER_WAITS
        || RS_playerStateGet(&player_state) == PLAYER_TAKES_OFF)
        return 1;
    return 0;
}

// Constructor of a player who flies, drives or shoots from something.
PLAYERcraft::PLAYERcraft(R3Object *craft) : PLAYER(craft), guns(0)
{
    RS_resetCraft();
    is_on_foot = 0;
    cockpit = 0;
    wings = 0;
    has_played_flyby_sound = 0;
    field_790 = 0;
}

PLAYERcraft::~PLAYERcraft()
{
}

// Makes the inside of the craft that the player sees. This one has none; nearly every craft has a version of its own.
void PLAYERcraft::RS_createCockpit()
{
    cockpit = 0;
}

// Removes the inside of the craft that the player sees.
void PLAYERcraft::RS_freeCockpit()
{
    if (cockpit) {
        RS_objectRemove(cockpit);
        cockpit = 0;
    }
}

// Sets a player up and makes the forces that act on his craft.
void PLAYERcraft::RS_createForces()
{
    PLAYER::RS_createForces();
    RS_setForces(new PLAYERforce[5]);
}

// Deletes the forces that move a player on foot, or in a craft.
void PLAYERcraft::RS_freeForces()
{
    if (RS_getForces()) {
        delete[] RS_getForces();
        RS_setForces(0);
    }
    PLAYER::RS_freeForces();
}

// Makes the parts of the craft: its wings, its guns and its inside, and lets the player use all of it.
void PLAYERcraft::RS_createParts()
{
    RS_findWings();
    RS_createGuns();
    RS_createCockpit();
    auto_level = 1;
    auto_roll = 1;
    auto_level_and_roll = 1;
    turns_around_own_axes = 0;
    can_auto_align = 1;
    field_6e0 = 0;
}

void PLAYERcraft::RS_freeParts()
{
    RS_freeGuns();
    RS_forgetWings();
    RS_freeCockpit();
}

// Finds the wings of the craft, if it is one that can open and close them.
void PLAYERcraft::RS_findWings()
{
    R3Object *craft = RS_getObject();
    WINGbase *craft_wings = craft ? dynamic_cast<WINGbase *>(craft) : 0;

    wings = craft_wings;
}

// Forgets the wings of the craft.
void PLAYERcraft::RS_forgetWings()
{
    wings = 0;
}

// Makes the guns of the craft that shoot by themselves. This one has none.
void PLAYERcraft::RS_createGuns()
{
    RS_getGuns().RS_clear();
}

// Deletes the guns of the craft that turn by themselves.
void PLAYERcraft::RS_freeGuns()
{
    unsigned int count = RS_getGunCount();

    for (unsigned int i = 0; i < count; i++)
        delete guns[i];
    RS_getGuns().RS_clear();
}

// Makes what finds out where the craft ends up when it hits something: walkers have a kind of their own.
PLAYERclsnHandler *PLAYERcraft::RS_createClsnHandler()
{
    if (!RS_getConfigConst()->walks)
        return new PLAYERclsnHandler(0);
    return new PLAYERclsnHandlerWalker(0);
}

// At the start of a frame: what the last one has found out about the player and his craft no longer counts.
void PLAYERcraft::RS_startFrame()
{
    PLAYER::RS_startFrame();
    player_flags &= ~PLAYER_FLAG_CRAFT_NEW_MASK;
}

// The craft no longer turns back, and nothing is known of where it was.
void PLAYERcraft::RS_resetTurnback(int)
{
    turnback.last_place.RS_clear();
    turnback.center.RS_clear();
    RS_transformReset(&turnback.start);
    turnback.time = 0.0f;
    turnback.has_last_place = 0;
    turnback.had_view_on = 0;
}

// Turns the guns of the craft back to where they are at first, whatever kind is.
void PLAYERcraft::RS_resetGuns(int kind)
{
    unsigned int i = 0;

    while (i < RS_getGunCount())
        RS_getGun(i++)->RS_center();
}

// Ends the speed-up. The next one can start at once.
void PLAYERcraft::RS_endSpeedup()
{
    RS_setSpeedupWaitScale(1.0f);
    RS_setSpeedupTime(RS_getSpeedupWait());
    RS_setSpeedupProgress(RS_getSpeedupTime() / RS_getCraftConfig()->boost_time);
}

// Whether PLAYERS_WITHOUT_GROUND is set without PLAYERS_FLAT_BORDER: then the height counts for the area of the level, and the craft does not look
// for the ground.
int PLAYERcraft::RS_isInSpace()
{
    return player_manager->RS_hasFlag(PLAYERS_WITHOUT_GROUND) && !player_manager->RS_hasFlag(PLAYERS_FLAT_BORDER);
}

// Whether PLAYERS_ONE_START_SHOT is set.
int PLAYERcraft::unk_930()
{
    if (player_manager->flags & PLAYERS_ONE_START_SHOT)
        return 1;
    return 0;
}

// Whether R2 stays, however badly the craft is damaged.
int PLAYERcraft::RS_isDroidSafe()
{
    if (player_manager->flags & PLAYERS_DROID_IS_SAFE)
        return 1;
    return 0;
}

// Whether the view that is drawn now shows the craft of the player: not while it is destroyed, nor in his own view while he looks out of the cockpit.
int PLAYERcraft::RS_isVisible()
{
    return PLAYER::RS_isVisible();
}

// The angle in degrees (0 to 90) between the line the craft points along and the direction that is up for the player.
float PLAYERcraft::RS_getAngleToVertical()
{
    const Transform *transform = RS_getTransform();
    const Transform *ground = RS_getUpTransformConst();
    return RS_acos(RS_abs(transform->rotation[2].RS_dot(ground->rotation[1]))) * 57.29578f;
}

// Up to which angle the craft is destroyed when it flies into something, in degrees: 0 is head-on, and at a greater one it only gets
// damage. There is one for objects and one for the landscape.
float PLAYERcraft::RS_getFatalCollisionAngle(const GroundHit *hit)
{
    if (RS_hitIsObject(hit))
        return RS_getCraftConfigConst()->fatal_object_collision_angle;
    return RS_getCraftConfigConst()->fatal_collision_angle;
}

void PLAYERcraft::RS_updateGuns(float)
{
}

// Where one of the guns of the craft is and how it is turned.
void PLAYERcraft::RS_getGunTransform(int gun, Transform *result) const
{
    RS_getGunConst(gun)->RS_getMuzzlePlace(result);
}

// Shows an effect once when the player comes into the level, and lets it happen again after he was shot down.
void PLAYERcraft::RS_updateFlybySound()
{
    if (RS_playerStateGet(&player_state) == PLAYER_FALLS)
        has_played_flyby_sound = 0;
    if (RS_playerStateGet(&player_state) == PLAYER_STARTS && !has_played_flyby_sound && !RS_pauseIsOpenOrOpening() && !RS_audioIsStartDelayed()) {
        RS_playFlybySound();
        has_played_flyby_sound = 1;
    }
    if (is_accelerating && !field_790)
        field_790 = 1;
}

extern "C" {

// Gives two numbers, 0 for both unless the craft has its own version, such as fn_7F448E34 of the X-wing.
void fn_7F43AA84(PLAYERcraft *, float *value_a, float *value_b)
{
    *value_a = 0.0f;
    *value_b = 0.0f;
}

}
