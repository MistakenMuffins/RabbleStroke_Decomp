// The classes WPNhomingClusterMissile, WPNbaseRocket, WPNgrenadeRocket, WPNprotonTorpedoEx, WPNralltiirSDMissile and more.

class type_info;
#pragma implementation "WPNhomingClusterMissile"
#pragma implementation "WPNrocket"
#pragma implementation "WPNconcussionMissile"
#pragma implementation "WPNclusterMissile"
#pragma implementation "WPNbaseRocket"
#pragma implementation "WPNgrenadeRocket"
#pragma implementation "WPNprotonTorpedoEx"
#pragma implementation "WPNralltiirSDMissile"
#pragma implementation "WPNconcussionMissileEx"
#pragma implementation "WPNprotonTorpedo"
#pragma implementation "WPNhomingProtonTorpedo"
#pragma implementation "WPNhomingConcussionMissile"
#pragma implementation "WPNrocketArc"
#pragma implementation "WPNrocketHoming"

#include "ai/homing.h"
#include "audio/events.h"
#include "characters/character.h"
#include "effects/blast_waves.h"
#include "effects/effect.h"
#include "globals.h"
#include "graphics/view.h"
#include "hud/target_computer.h"
#include "math_asm.h"
#include "models/model.h"
#include "objects/object.h"
#include "objects/object_search.h"
#include "objects/object_table.h"
#include "player/player.h"
#include "weapons/rocket.h"
#include "weapons/weapon.h"
#include "weapons/weapon_frame.h"

// How a missile leaves the cluster missile, along the axes of that one.
struct MissilePath {
    Vec3 end;
    Vec3 start;
    Vec3 direction;
};

extern const int wpn_rocket_hit_types[1]; // the type of the objects that it hits
extern const int rocket_hit_types[1]; // the type of the objects that rockets hit

// Sets up a rocket of the older kind. Which trail it gets depends on who fired it.
void RS_rocketInit(WPNrocket *rocket, const Transform *place, float speed, int damage, int owner_handle, const char *model_name)
{
    Transform &transform = rocket->RS_changeTransform();

    rocket->owner_handle = owner_handle;
    R3Object *owner = RS_handleToObject(owner_handle);
    if (owner)
        rocket->affiliation = owner->affiliation;
    RS_objectAddType(rocket, GRP_ROCKETS);
    RS_objectAddType(rocket, GRP_DRAW_IN_TGT_COMP);
    transform.rotation[2] = place->rotation[2];
    transform.rotation[0] = place->rotation[0];
    transform.rotation[1] = place->rotation[1];
    transform.position = place->position;
    transform.scale = 1.0f;
    transform.speed = speed;
    transform.velocity.RS_setScaled(transform.rotation[2], speed);
    rocket->time_left = 10.0f;
    rocket->damage = damage;
    rocket->is_stopped = 0;
    rocket->unk_168 = 0.0f;
    rocket->trail_time = RS_remainder(RS_randFloat(), 0.0275f);
    rocket->nearest_distance = 1000000.0f;
    rocket->RS_initHoming();
    rocket->fly_time = 30.0f;
    rocket->RS_applyTransform();
    RS_objectSetModelByName(rocket, model_name, 0, 0);

    if (!current_game->has_no_landscape || !current_game->in_space) {
        if (RS_objOwnerPlayerIndex(RS_handleToObject(owner_handle)) >= 0) {
            if (is_cluster_missile_splitting)
                RS_eventPlayAtObject(*rocket, "VFX_wpnPlyClusSmkTrail");
            else
                RS_eventPlayAtObject(*rocket, "VFX_wpnPlyMslSmkTrail");
        } else {
            RS_eventPlayAtObject(*rocket, "VFX_wpnMslSmkTrail");
        }
        return;
    }
    switch (rocket->RS_getKind()) {
    default:
        RS_eventPlayAtObject(*rocket, "VFX_conTrailBlue");
        break;
    case ROCKET_KIND_TORPEDO:
    case ROCKET_KIND_HOMING_TORPEDO:
        RS_torpedoTrailAdd(rocket);
        break;
    }
}

// Tells the object that was hit.
inline void RS_hitObject(WPNrocket *rocket, const Vec3 *direction, const GroundHit *hit)
{
    switch (hit->kind) {
    case 0:
    case HIT_KIND_TILE:
    case HIT_KIND_BUILDING:
    case HIT_KIND_LANDSCAPE:
    case HIT_KIND_WATER:
    case HIT_KIND_ROOM: {
        R3Object *object = RS_handleToObject(hit->object_handle);
        if (object) {
            Message message;
            message.RS_setHit(rocket->handle, rocket->affiliation, rocket->owner_handle, MESSAGE_ROCKET_HIT, rocket->damage, direction, hit);
            RS_objectSendMessage(&message, object);
        }
        break;
    }
    }
}

// Moves a cluster missile on for one frame.
void RS_clusterMissileUpdate(WPNrocket *rocket)
{
    Transform &transform = rocket->RS_changeTransform();

    RS_modelInstanceForgetSphere(rocket->model_handle);
    if (current_game->has_no_landscape && current_game->in_space) {
        rocket->trail_time += frame_seconds;
        if (rocket->trail_time > 0.0275f && rocket->nearest_distance < 90.0f) {
            rocket->trail_time -= 0.0275f;
            RS_blastWaveAdd(0, &rocket->transform);
        }
    }
    rocket->nearest_distance = 1000000.0f;

    if (!rocket->is_stopped) {
        rocket->time_left -= frame_seconds;
        if (rocket->time_left <= 0.0f && !rocket->RS_onTimeOut()) {
            RS_objectRemove(rocket);
            return;
        }
        rocket->RS_steer();

        GroundHit hit;
        if (!RS_collideRay(&transform.position, &transform.rotation[2], transform.speed * frame_seconds, 30, &hit, wpn_rocket_hit_types, 1,
                &rocket->owner_handle, 1)) {
            if (rocket->fly_time > 0.0f) {
                rocket->fly_time -= frame_seconds;
                transform.position.RS_addScaled(transform.velocity, frame_seconds);
                rocket->RS_onMoved();
                return;
            }
        } else {
            RS_hitObject(rocket, &transform.rotation[2], &hit);
            rocket->RS_onHit();
        }
        RS_objectRemove(rocket);
        return;
    }
    rocket->RS_onMoved();
}

// Breaks a cluster missile up when its time is over: the missiles fly away from it in a ring.
int WPNclusterMissile::RS_onTimeOut()
{
    const WeaponTarget *targets = RS_findTargets();
    Matrix34 matrix;
    Transform place = transform;
    Mtx43ToMtxScaled(&place, matrix);

    float step = 6.2831855f / (float)missile_count;
    float angle = 0.0f;
    for (unsigned char i = 0; i < missile_count; i++) {
        MissilePath path;
        Vec3 side;
        path.end.u.values[1] = fn_8003DD68(&path.end.u.values[0], angle);
        path.start.RS_setScaled(path.end, 0.5f);
        path.start.u.values[2] = 0.0f;
        path.end.u.values[2] = 7.5f;
        path.direction.RS_setDifference(path.end, path.start);
        RS_vec3Normalize(&path.direction);
        VecNormalize(&side, &path.end);
        fn_8003E9F8(&place.position, &place.rotation[2], &place.rotation[1], matrix, &path.start, &path.direction, &side);
        RS_vec3Cross(&place.rotation[0], &place.rotation[2], &place.rotation[1]);
        RS_transformStraighten(&place);
        is_cluster_missile_splitting = 1;
        if (targets)
            RS_makeMissile(&place, &targets[i]);
        else
            RS_makeMissile(&place, 0);
        is_cluster_missile_splitting = 0;
        angle += step;
    }
    time_left = 9.9f;
    return 0;
}

// Finds the targets for the missiles that come out of a homing cluster missile, in front of it. With fewer targets than missiles some get more than
// one. Returns 0 if there is no target.
const WeaponTarget *WPNhomingClusterMissile::RS_findTargets()
{
    ConeSearch search;
    WeaponTarget found[CLUSTER_TARGET_COUNT];
    Vec3 line;

    search.flags = 0x100;
    search.max_cosine = 1.0f;
    search.min_cosine = 0.9239f;
    search.min_distance = 0.0f;
    line.RS_setScaled(transform.rotation[2], homing.params.range);

    unsigned int count = RS_targetFindInShape(found, CLUSTER_TARGET_COUNT, &transform, &line, &search, target_types);

    if (count) {
        for (unsigned int i = 0; i < CLUSTER_TARGET_COUNT; i++)
            targets[i] = found[i % count];
        return targets;
    }
    return 0;
}

inline WPNconcussionMissile *RS_launchMissile(const Transform *place, float speed, int damage, int owner_handle)
{
    WPNconcussionMissile *missile = new WPNconcussionMissile(4);
    RS_rocketInit(missile, place, speed, damage, owner_handle, "SFXMissile");
    return missile;
}

inline WPNhomingConcussionMissile *RS_launchHomingMissile(const Transform *place, float speed, int damage, int owner_handle,
                                                          const ClusterMissileHoming *homing)
{
    WPNhomingConcussionMissile *missile = new WPNhomingConcussionMissile(4);
    RS_rocketInit(missile, place, speed, damage, owner_handle, "SFXMissile");
    if (homing->target_type != OBJECT_TYPE_COUNT)
        RS_targetFinderAddType(&missile->homing, homing->target_type);
    if (homing->target.object_handle != NO_HANDLE)
        RS_targetFinderAddObject(&missile->homing, homing->target.object_handle);
    missile->homing.turn_speed = homing->params.turn_speed;
    missile->homing.shortest_time = homing->params.shortest_time;
    missile->homing.longest_time = homing->params.longest_time;
    missile->homing.range = homing->params.range;
    missile->homing.max_cosine = homing->params.max_cosine;
    missile->homing.min_cosine = homing->params.min_cosine;
    return missile;
}

// Fires one of the missiles of a cluster missile. With a target it is a homing missile.
void WPNhomingClusterMissile::RS_makeMissile(const Transform *place, const WeaponTarget *target)
{
    if (target) {
        homing.target = *target;
        if (homing.target.object_handle != NO_HANDLE)
            RS_launchHomingMissile(place, transform.speed, damage, owner_handle, &homing);
        else
            RS_launchMissile(place, transform.speed, damage, owner_handle);
    } else {
        RS_launchMissile(place, transform.speed, damage, owner_handle);
    }
}

inline float RS_radians(float degrees) { return degrees * 0.0174532924f; }

inline float RS_getAngle(const Vec3 &a, const Vec3 &b) { return RS_acos(a.RS_dot(b)); }

// Turns a homing missile or torpedo towards its target for one frame, no faster than it can.
int RS_homingTurnToTarget(Homing *homing)
{
    int result;

    RS_targetFinderUpdate(homing, frame_seconds);
    RS_homingUpdateRadar(homing);

    if (homing->RS_hasTarget()) {
        WObject *owner = homing->object;
        Transform &transform = owner->RS_changeTransform();
        Vec3 direction;
        Vec3 axis;
        Quaternion rotation;
        Vec3 target;

        RS_handleToObject(homing->target.object_handle)->RS_getAimPoint(homing->target.point, &target);
        direction.RS_setDifference(target, transform.position);
        fn_8003EEF8(&direction);
        RS_vec3Cross(&axis, &transform.rotation[2], &direction);

        float step = homing->turn_speed * RS_radians(frame_seconds);
        float angle = RS_getAngle(transform.rotation[2], direction);

        angle = RS_min(step, angle);

        RS_quatFromAxisRad(&rotation, &axis, angle);
        RS_transformRotate(&transform, &rotation);
        transform.velocity.RS_setScaled(transform.rotation[2], transform.speed);
        RS_transformStraighten(&transform);
        homing->object->RS_applyTransform();
        result = true;
    } else {
        result = false;
    }
    return result;
}

// While the target of a homing rocket is a player or belongs to one, the rocket is on the radar and changes its color there twice a second. Returns
// whether it is so.
int RS_homingUpdateRadar(Homing *homing)
{
    int is_player = 0;

    if (homing->RS_hasTarget()) {
        R3Object *target = RS_handleToObject(homing->target.object_handle);

        if (target)
            is_player = RS_objOwnerPlayerIndex(target) >= 0;
    }
    if (is_player) {
        if (homing->signal_time == 0.0f) {
            RS_objectAddType(homing->object, GRP_RADAR_RED);
            homing->object->object_flags &= ~OBJECT_WHITE_ON_RADAR;
        }
        homing->signal_time -= frame_seconds * 2.0f;
        if (homing->signal_time <= 0.0f) {
            homing->signal_time += 1.0f;
            homing->object->object_flags ^= OBJECT_WHITE_ON_RADAR;
        }
    } else {
        if (homing->signal_time != 0.0f) {
            RS_objectRemoveType(homing->object, GRP_RADAR_RED);
            homing->signal_time = 0.0f;
        }
    }
    return is_player;
}

// What all rockets start with: owner, damage, model, and the types of objects that say which sides can hit it.
void RS_missileBaseInit(WPNbaseRocket *rocket, const Transform *place, int damage, int owner_handle, const char *model_name)
{
    R3Object *owner = RS_handleToObject(owner_handle);
    Transform &transform = rocket->RS_changeTransform();

    rocket->handles[0] = owner_handle;
    rocket->handles[1] = rocket->handle;
    rocket->handle_count = 2;
    rocket->damage = damage;
    rocket->only_target = -1;
    rocket->is_stopped = 0;
    rocket->has_path_offset = 0;
    rocket->cannot_be_shot_down = 0;
    rocket->player = -1;
    rocket->time_left = 10.0f;
    rocket->acceleration = 0.0f;
    rocket->top_speed = place->speed;
    rocket->launch_time = 0.5f;
    transform = *place;
    rocket->weapon_type = WEAPON_ID_NONE;
    RS_objectAddType(rocket, GRP_ROCKETS);
    RS_objectAddType(rocket, GRP_DRAW_IN_TGT_COMP);
    rocket->path = transform;
    rocket->RS_applyTransform();
    RS_objectSetModelByName(rocket, model_name, 0, 0);
    if (owner) {
        rocket->affiliation = owner->affiliation;
        rocket->player = RS_objOwnerPlayerIndex(owner);
    }
    if (rocket->player < 0)
        ai_rocket_count++;
    RS_objectSetHealth(rocket, 10, 0);

    switch (rocket->affiliation) {
    case SIDE_IMPERIAL:
        RS_objectAddType(rocket, GRP_AIMING_AID_TEAM_1);
        break;
    case SIDE_TEAM_1:
        RS_objectAddType(rocket, GRP_AIMING_AID_TEAM_2);
        RS_objectAddType(rocket, GRP_AIMING_AID_TEAM_3);
        RS_objectAddType(rocket, GRP_AIMING_AID_TEAM_4);
        break;
    case SIDE_TEAM_2:
        RS_objectAddType(rocket, GRP_AIMING_AID_TEAM_1);
        RS_objectAddType(rocket, GRP_AIMING_AID_TEAM_3);
        RS_objectAddType(rocket, GRP_AIMING_AID_TEAM_4);
        break;
    case SIDE_TEAM_3:
        RS_objectAddType(rocket, GRP_AIMING_AID_TEAM_1);
        RS_objectAddType(rocket, GRP_AIMING_AID_TEAM_2);
        RS_objectAddType(rocket, GRP_AIMING_AID_TEAM_4);
        break;
    case SIDE_TEAM_4:
        RS_objectAddType(rocket, GRP_AIMING_AID_TEAM_1);
        RS_objectAddType(rocket, GRP_AIMING_AID_TEAM_2);
        RS_objectAddType(rocket, GRP_AIMING_AID_TEAM_3);
        break;
    case SIDE_8:
        RS_objectAddType(rocket, GRP_AIMING_AID_TEAM_1);
        RS_objectAddType(rocket, GRP_AIMING_AID_TEAM_2);
        RS_objectAddType(rocket, GRP_AIMING_AID_TEAM_3);
        RS_objectAddType(rocket, GRP_AIMING_AID_TEAM_4);
        break;
    }
}

// Moves a rocket on for one frame and looks what it hits. Once it is away from its owner it can be shot down.
void RS_missileFlight(WPNbaseRocket *rocket)
{
    GroundHit hit;
    Vec3 way;
    Vec3 place;
    Transform &transform = rocket->RS_changeTransform();

    if (rocket->is_stopped)
        return;

    rocket->time_left -= frame_seconds;
    if (rocket->time_left <= 0.0f) {
        hit.RS_setNoObject(transform.position);
        rocket->RS_onImpact(&hit);
        RS_objectRemove(rocket);
        return;
    }

    if (rocket->acceleration > 0.0f) {
        rocket->path.speed += frame_seconds * rocket->acceleration;
        if (rocket->path.speed >= rocket->top_speed) {
            rocket->path.speed = rocket->top_speed;
            rocket->acceleration = 0.0f;
        }
        rocket->path.velocity.RS_setScaled(rocket->path.rotation[2], rocket->path.speed);
    }
    rocket->path.position.RS_addScaled(rocket->path.velocity, frame_seconds);
    if (rocket->has_path_offset) {
        Matrix34 matrix;
        Mtx43ToMtxScaled(&rocket->path, matrix);
        PSMTXMultVec(&place, matrix, &rocket->path_offset);
    } else {
        place = rocket->path.position;
    }
    way.RS_setDifference(place, transform.position);
    float length = RS_vec3Normalize(&way);

    int is_hit;
    // If the only target is gone, the rocket can hit everything.
    if (rocket->only_target != -1 && (RS_handleExists(rocket->only_target) || (rocket->only_target = -1, 0))) {
        is_hit = RS_rayHitObject(rocket->only_target, &transform.position, &way, length, 0.0f, 30, &hit);
    } else {
        is_hit = RS_collideRay(&transform.position, &way, length, 30, &hit, rocket_hit_types, 1, rocket->handles, rocket->handle_count);
    }
    if (is_hit) {
        transform.position = hit.position;
        if (!rocket->RS_onImpact(&hit))
            RS_objectRemove(rocket);
        return;
    }

    transform.position = place;
    transform.rotation[2] = way;
    transform.speed = length / frame_seconds;
    transform.velocity.RS_setScaled(way, transform.speed);
    RS_transformStraighten(&transform);
    rocket->RS_applyTransform();
    RS_modelInstanceForgetSphere(rocket->model_handle);

    if (rocket->launch_time > 0.0f) {
        rocket->launch_time -= frame_seconds;
        if (rocket->launch_time <= 0.0f) {
            int is_away = 1;
            R3Object *owner = RS_handleToObject(rocket->handles[0]);
            if (owner) {
                const Sphere *owner_sphere = owner->RS_getSphere();
                const Sphere *sphere = rocket->RS_getSphere();
                float gap = sphere->radius * 4.0f + owner_sphere->radius;
                gap -= RS_vec3Distance(&owner_sphere->center, &sphere->center);
                if (gap > 0.0f) {
                    is_away = 0;
                    rocket->launch_time = gap / rocket->top_speed;
                }
            }
            if (is_away) {
                RS_objectAddType(rocket, GRP_DESTRUCTIBLE);
                rocket->tree_item = RS_collideAddObject(rocket);
                RS_objectFindRooms(rocket);
                rocket->launch_time = 0.0f;
            }
        }
    }
}

// Handles a message for a rocket: it can be shot down. The one who fired it and those on his side can't do that. Returns its health,
// or -1 if the message does nothing.
int WPNbaseRocket::RS_handleMessage(Message *message)
{
    R3Object *sender = RS_handleToObject(message->sender_handle);

    if (cannot_be_shot_down || (sender && sender->affiliation == affiliation))
        return -1;
    if (!RS_objectChangeHealth(this, message->damage, 0)) {
        GroundHit hit;

        hit.RS_setNoObject(transform.position);
        RS_onImpact(&hit);
        RS_objectRemove(this);
    }
    return health;
}

// Sets up the part of a rocket that steers it. target may be 0; turn_speed: degrees per second.
void RS_homingInit(WPNrocketHoming &homing, const WeaponTarget *target, float turn_speed)
{
    homing.homing_level = 0;
    homing.turn_speed = turn_speed * 0.017453292f;
    RS_randDirection(&homing.drift);
    homing.drift_amount = 0.0f;
    homing.accurate_time = current_game->rocket_accurate_time;
    homing.drift_speed = current_game->rocket_drift_time;
    if (homing.drift_speed > 0.0f)
        homing.drift_speed = 1.0f / homing.drift_speed;

    if (!target) {
        homing.target.object_handle = -1;
        homing.target.point = 0;
        homing.target_player = -1;
    } else {
        homing.target.object_handle = target->object_handle;
        homing.target.point = target->point;
        R3Object *object = RS_handleToObject(homing.target.object_handle);
        if (object) {
            const Sphere *sphere = object->RS_getSphere();
            if (sphere)
                homing.drift.RS_scale(sphere->radius * 1.2f);
            homing.target_player = RS_objOwnerPlayerIndex(object);
            homing.target_model = object->model_handle;
            if (homing.target_player >= 0)
                RS_objectSetAiMode(homing.rocket, 1);
        } else {
            homing.target_model = 0;
            homing.target_player = -1;
        }
    }
    homing.weave = ROCKET_WEAVE_NONE;
}

// Steers a rocket for one frame: turns it towards its target, then moves it aside if it weaves. A rocket that no player fired gets off its
// target after a while.
void RS_homingUpdate(WPNrocketHoming &homing, float seconds)
{
    Vec3 place;

    if (!RS_homingTargetPoint(&homing, &place)) {
        if (homing.homing_level)
            RS_homingWeave(&homing, seconds);
        return;
    }

    homing.accurate_time -= seconds;
    if (homing.rocket->player < 0 && homing.accurate_time <= 0.0f && homing.drift_speed > 0.0f) {
        place.RS_addScaled(homing.drift, homing.drift_amount);
        homing.drift_amount += homing.drift_speed * seconds;
        if (homing.drift_amount > 1.0f)
            homing.drift_amount = 1.0f;
    }

    WPNbaseRocket *rocket = homing.rocket;
    Transform *path = &rocket->path;
    RS_transformTurnTowards(path, &place, homing.turn_speed * seconds);
    RS_transformStraighten(path);
    path->velocity.RS_setScaled(path->rotation[2], path->speed);
    RS_homingWeave(&homing, seconds);
    fn_7F30C728(&homing, seconds);
}

// Moves a rocket aside for one frame, in a spiral or in jumps from side to side. It does so fully only far from its owner and from its target.
void RS_homingWeave(WPNrocketHoming *homing, float seconds)
{
    Matrix34 matrix;
    float part;

    if (homing->weave == ROCKET_WEAVE_NONE)
        return;

    if (homing->fade_in < 1.0f) {
        R3Object *owner;
        if (homing->fade_in_distance > 0.0f && (owner = RS_handleToObject(homing->rocket->handles[0]))) {
            part = RS_vec3Distance(&owner->RS_getSphere()->center, &homing->rocket->path.position) / homing->fade_in_distance;
            if (part > 1.0f)
                part = 1.0f;
            homing->fade_in = (1.0f - RS_cos(part * 3.1415927f)) * 0.5f;
        } else {
            homing->fade_in += seconds * 2.0f;
        }
    }
    if (homing->fade_out > 0.0f) {
        Vec3 place;
        if (RS_homingTargetPoint(homing, &place)) {
            part = (homing->fade_out_distance - RS_vec3Distance(&place, &homing->rocket->path.position)) / homing->fade_out_distance;
            if (part < 0.0f)
                part = 0.0f;
            homing->fade_out = RS_cos(part * 3.1415927f) * 0.5f;
        }
    }

    switch (homing->weave) {
    case ROCKET_WEAVE_SPIRAL: {
        Vec3 offset;
        homing->spiral.angle += seconds * homing->spiral.speed;
        homing->spiral.angle = RS_remainder(homing->spiral.angle, 360.0f);
        RS_mtxFromRotZ(matrix, homing->spiral.angle);
        offset.RS_set(homing->weave_size * homing->fade_in * homing->fade_out, 0.0f, 0.0f);
        WPNbaseRocket *rocket = homing->rocket;
        rocket->has_path_offset = 1;
        PSMTXMultVec(&rocket->path_offset, matrix, &offset);
        break;
    }
    case ROCKET_WEAVE_JINK: {
        Vec3 offset;
        homing->jink.progress += homing->jink.rate * seconds;
        if (homing->jink.progress >= 1.0f) {
            homing->jink.from.RS_add(homing->jink.change);
            RS_mtxFromRotZ(matrix, RS_randFloatMax(360.0f));
            offset.RS_set(RS_randFloatMax(1.0f) * homing->weave_size, 0.0f, 0.0f);
            PSMTXMultVec(&offset, matrix, &offset);
            homing->jink.change.RS_setDifference(offset, homing->jink.from);
            part = RS_vec3Length(&homing->jink.change);
            if (part > 0.00001f)
                homing->jink.rate = homing->jink.speed / part;
            else
                homing->jink.rate = 1e11f;
            homing->jink.progress = 0.0f;
        }
        part = (1.0f - RS_cos(homing->jink.progress * 3.1415927f)) * 0.5f;
        offset.RS_setAlong(homing->jink.from, homing->jink.change, part);
        WPNbaseRocket *rocket = homing->rocket;
        rocket->has_path_offset = 1;
        rocket->path_offset.RS_setScaled(offset, homing->fade_in * homing->fade_out);
        break;
    }
    }
}

// Sets up the part of a grenade that steers it: it finds out when and how fast to turn.
void RS_grenadeHomingInit(WPNrocketArc &homing, const WeaponTarget *target)
{
    RS_homingInit(homing, target, 0.0f);
    homing.start_direction = homing.rocket->path.rotation[2];
    homing.blast_radius = 30.0f;
    homing.time = 0.0f;

    Vec3 place;
    if (homing.RS_getTargetPoint(&place)) {
        Vec3 way;
        way.RS_setDifference(place, homing.rocket->path.position);
        float ahead = way.RS_dot(homing.rocket->path.rotation[2]);
        float length = RS_vec3Length(&way);
        homing.turn_time = length * length / (ahead * homing.rocket->path.speed) * 0.75f;
        homing.turn_start = 0.0f;
    } else {
        homing.turn_start = 1e37f;
        homing.turn_time = 1.0f;
    }
}

// Steers a grenade for one frame: from the direction in which it was fired to that of its target.
void RS_grenadeHomingUpdate(WPNrocketArc &homing, float seconds)
{
    homing.time += seconds;
    if (homing.time > homing.turn_start) {
        Vec3 place;
        if (homing.RS_getTargetPoint(&place)) {
            WPNbaseRocket *rocket = homing.rocket;
            Transform *path = &rocket->path;
            float part = (homing.time - homing.turn_start) / homing.turn_time;
            if (part > 1.0f)
                part = 1.0f;

            Vec3 way;
            way.RS_setDifference(place, rocket->path.position);
            if (part >= 1.0f) {
                rocket->path.rotation[2] = way;
            } else {
                Quaternion turn;
                Vec3 axis;
                RS_vec3Normalize(&way);
                RS_vec3Cross(&axis, &homing.start_direction, &way);
                RS_quatFromAxisRad(&turn, &axis, RS_acos(homing.start_direction.RS_dot(way)) * part);
                RS_vec3RotateByQuat(&rocket->path.rotation[2], &homing.start_direction, &turn);
            }
            RS_transformStraighten(path);
            path->velocity.RS_setScaled(path->rotation[2], path->speed);
        }
    }
    RS_homingWeave(&homing, seconds);
}

// A grenade that flies like a rocket explodes: it hurts all objects near it, the nearer the more.
int WPNgrenadeRocket::RS_onImpact(const GroundHit *hit)
{
    Message message;
    ObjectIterator iterator;

    message.RS_set(this->handle, handles[0], affiliation, MESSAGE_EXPLOSION, damage,
        &transform.rotation[2], hit);
    message.weapon = weapon_type;
    message.shot_handle = -1;

    for (int handle = RS_objectIterFirst(GRP_DESTRUCTIBLE, &iterator); handle != NO_HANDLE; handle = RS_objectIterNext(&iterator)) {
        if (handle == handles[0])
            continue;
        R3Object *object = RS_handleToObject(handle);
        if (!object)
            continue;
        const Sphere *sphere = object->RS_getSphere();
        if (!sphere)
            continue;
        float distance = RS_vec3Distance(&sphere->center, &hit->position);
        if (distance > 0.00001f && handle != hit->object_handle) {
            float reach = sphere->radius + blast_radius;
            if (distance < reach) {
                float share = RS_clamp(reach - distance, 0.0f, reach) / reach;
                if (share > 0.0f) {
                    message.damage = (int)(damage * share);
                    RS_objectSendMessage(&message, object);
                }
            }
        } else {
            message.damage = damage;
            RS_objectSendMessage(&message, object);
        }
    }
    RS_fxSpawnExplo(hit->object_handle, &transform.position, 40.0f, 0.0f, 1.0f, 0.0f, 0.0f, true, true);
    return 0;
}

int WPNrocket::RS_getKind()
{
    return -1;
}

// When it is made; only for those with a target. Nothing here: the rockets that need it have their own.
void WPNrocket::RS_initHoming()
{
}

// Before it moves. Nothing here: the rockets that need it have their own.
void WPNrocket::RS_steer()
{
}

void WPNrocket::RS_onMoved()
{
}

// After it has hit something. Nothing here: the rockets that need it have their own.
void WPNrocket::RS_onHit()
{
}

// Its time is over. The usual one does not go on.
int WPNrocket::RS_onTimeOut()
{
    return 0;
}

int WPNprotonTorpedo::RS_getKind()
{
    return ROCKET_KIND_TORPEDO;
}

int WPNhomingProtonTorpedo::RS_getKind()
{
    return ROCKET_KIND_HOMING_TORPEDO;
}

int WPNconcussionMissile::RS_getKind()
{
    return ROCKET_KIND_MISSILE;
}

int WPNhomingConcussionMissile::RS_getKind()
{
    return ROCKET_KIND_HOMING_MISSILE;
}

int WPNclusterMissile::RS_getKind()
{
    return ROCKET_KIND_CLUSTER;
}

// The missiles of the usual one have no targets.
const WeaponTarget *WPNclusterMissile::RS_findTargets()
{
    return 0;
}

int WPNhomingClusterMissile::RS_getKind()
{
    return ROCKET_KIND_HOMING_CLUSTER;
}

void WPNprotonTorpedo::RS_delete()
{
    if (model_handle)
        RS_modelInstanceRemove(model_handle);
    delete this;
}

void RS_protonTorpedoesInit()
{
}

void RS_protonTorpedoesFree()
{
}

// Moves a torpedo on for one frame, as a cluster missile. UNUSED: the random numbers.
void WPNprotonTorpedo::RS_update()
{
    RS_randInt();
    RS_randInt();
    RS_clusterMissileUpdate(this);
}

// Draws the shot and keeps how near the camera it is.
void WPNprotonTorpedo::RS_draw(int mode)
{
    float distance = RS_vec3Distance(&transform.position, &current_view->camera->draw_position);
    if (nearest_distance > distance)
        nearest_distance = distance;
    RS_objectDrawModel(*this, mode, model_handle);
}

void WPNprotonTorpedo::RS_onMoved()
{
}

void WPNhomingProtonTorpedo::RS_delete()
{
    RS_modelInstanceRemove(model_handle);
    delete this;
}

// Lets a homing torpedo look for its target. The homing missile does the same.
void WPNhomingProtonTorpedo::RS_initHoming()
{
    RS_homingInitTargeting(&homing, this, -1, 0);
}

// Turns a homing torpedo towards its target before it moves. The homing missile does the same.
void WPNhomingProtonTorpedo::RS_steer()
{
    RS_homingTurnToTarget(&homing);
}

void WPNconcussionMissile::RS_delete()
{
    RS_modelInstanceRemove(model_handle);
    delete this;
}

void RS_concussionMissilesInit()
{
}

void RS_concussionMissilesFree()
{
}

// Draws the shot and keeps how near the camera it is.
void WPNconcussionMissile::RS_draw(int mode)
{
    float distance = RS_vec3Distance(&transform.position, &current_view->camera->draw_position);
    if (nearest_distance > distance)
        nearest_distance = distance;
    RS_objectDrawModel(*this, mode, model_handle);
}

void WPNconcussionMissile::RS_onMoved()
{
}

void WPNhomingConcussionMissile::RS_delete()
{
    RS_modelInstanceRemove(model_handle);
    delete this;
}

// Lets a homing rocket look for its target.
void WPNhomingConcussionMissile::RS_initHoming()
{
    RS_homingInitTargeting(&homing, this, -1, 0);
}

// Turns a homing rocket towards its target before it moves.
void WPNhomingConcussionMissile::RS_steer()
{
    RS_homingTurnToTarget(&homing);
}

void WPNclusterMissile::RS_delete()
{
    RS_modelInstanceRemove(model_handle);
    delete this;
}

// Fires one of the missiles of a cluster missile, with the same speed, damage and owner.
void WPNclusterMissile::RS_makeMissile(const Transform *place, const WeaponTarget *)
{
    float speed = transform.speed;
    int damage = this->damage;
    int owner_handle = this->owner_handle;
    WPNconcussionMissile *missile = new WPNconcussionMissile(4);
    RS_rocketInit(missile, place, speed, damage, owner_handle, "SFXMissile");
}

inline WPNclusterMissile *RS_launchCluster(const Transform *place, float speed, int damage, int owner_handle, int missile_count)
{
    WPNclusterMissile *missile = new WPNclusterMissile(4);
    RS_rocketInit(missile, place, speed, damage, owner_handle, "SFXMissile");
    missile->missile_count = missile_count;
    missile->time_left = 0.1f;
    return missile;
}

// Fires a cluster missile with six missiles in it.
WPNclusterMissile *RS_clusterMissileFire(const Transform *place, float speed, int damage, int owner_handle)
{
    return RS_launchCluster(place, speed, damage, owner_handle, 6);
}

void WPNhomingClusterMissile::RS_delete()
{
    RS_modelInstanceRemove(model_handle);
    delete this;
}

inline void RS_setClusterMissile(WPNclusterMissile *rocket, const Transform *place, float speed, int damage, int owner_handle, int missile_count)
{
    RS_rocketInit(rocket, place, speed, damage, owner_handle, "SFXMissile");
    rocket->missile_count = missile_count;
    rocket->time_left = 0.1f;
}

// Makes a cluster missile whose missiles find targets of their own.
WPNhomingClusterMissile *RS_clusterMissileCreate(const Transform *place, float speed, int damage, int owner_handle,
                                                 const ClusterMissileHoming *homing)
{
    WPNhomingClusterMissile *rocket = new WPNhomingClusterMissile(4);

    RS_setClusterMissile(rocket, place, speed, damage, owner_handle, 6);
    rocket->homing = *homing;
    rocket->target_types[1] = OBJECT_TYPE_COUNT;
    rocket->target_types[0] = rocket->homing.target_type;
    rocket->homing.target_type = OBJECT_TYPE_COUNT;
    return rocket;
}

// Sets up the part of a homing missile or torpedo that steers it.
void RS_homingInitTargeting(Homing *homing, R3Object *object, int muzzle, const void *record)
{
    RS_aiTargetingInit(homing, object, record, muzzle, 0);
    homing->turn_speed = 90.0f;
    homing->signal_time = 0.0f;
}

// No rockets of computer-controlled objects are under way at the start of a level.
void RS_rocketsResetCount()
{
    ai_rocket_count = 0;
}

// Releases what a rocket holds in model_handle, and takes it off the count in ai_rocket_count if no player has fired it.
void RS_rocketRelease(WPNbaseRocket *rocket)
{
    if (rocket->model_handle)
        RS_modelInstanceRemove(rocket->model_handle);
    if (rocket->player < 0)
        ai_rocket_count--;
}

// Gives a rocket another speed, straight ahead.
void RS_rocketSetSpeed(WPNbaseRocket *rocket, float speed)
{
    Transform &transform = rocket->RS_changeTransform();

    transform.velocity.RS_setScaled(transform.rotation[2], speed);
    transform.speed = speed;
    rocket->path = transform;
    rocket->RS_applyTransform();
}

// Does nothing.
void fn_7F30C728(WPNrocketHoming *homing, float seconds)
{
}

// Gives the place that a rocket steers at: one of the target's points, which it chooses again when the target gets another model.
// Returns 0 if there is no target.
int RS_homingTargetPoint(WPNrocketHoming *homing, Vec3 *result)
{
    return homing->RS_getTargetPoint(result);
}

// Lets a rocket fly to its target in a spiral. radius: in metres, speed: degrees per second.
void RS_homingSetSpiral(WPNrocketHoming *homing, float radius, float speed, float fade_in, float fade_out)
{
    homing->weave = ROCKET_WEAVE_SPIRAL;
    homing->weave_size = radius;
    homing->spiral.angle = 0.0f;
    homing->spiral.speed = speed;
    homing->fade_in_distance = fade_in;
    homing->fade_out_distance = fade_out;
    homing->fade_in = 0.0f;
    homing->fade_out = 1.0f;
}

// Lets a rocket jump from side to side on the way to its target. size: how far at most, speed: metres per second.
void RS_homingSetJink(WPNrocketHoming *homing, float size, float speed, float fade_in, float fade_out)
{
    homing->weave = ROCKET_WEAVE_JINK;
    homing->weave_size = size;
    homing->jink.from.RS_clear();
    homing->jink.change.RS_clear();
    homing->jink.progress = 1.0f;
    homing->jink.rate = 1.0f;
    homing->jink.speed = speed;
    homing->fade_in_distance = fade_in;
    homing->fade_out_distance = fade_out;
    homing->fade_in = 0.0f;
    homing->fade_out = 1.0f;
}

// Creates a rocket, sets it up and returns it.
WPNgrenadeRocket *WPNgrenadeRocket::RS_create(const Transform *place, int damage, int owner_handle, const WeaponTarget *target, int weapon_type)
{
    WPNgrenadeRocket *rocket = new WPNgrenadeRocket(4);

    rocket->RS_init(place, damage, owner_handle, target);
    rocket->weapon_type = weapon_type;
    return rocket;
}

// Sets up a grenade that flies like a rocket: speed, target and its trail of smoke.
void WPNgrenadeRocket::RS_init(const Transform *place, int damage, int owner_handle, const WeaponTarget *target)
{
    RS_missileBaseInit(this, place, damage, owner_handle, "SFXMissile");
    RS_grenadeHomingInit(*this, target);
    if (player >= 0)
        RS_eventPlayAtObject(*this, "VFX_wpnPlyMslSmkTrail");
    else
        RS_eventPlayAtObject(*this, "VFX_wpnMslSmkTrail");
}

// Releases what the rocket holds in model_handle, takes it off the count in ai_rocket_count if it was counted, then deletes it.
void WPNgrenadeRocket::RS_delete()
{
    if (model_handle)
        RS_modelInstanceRemove(model_handle);
    if (player < 0)
        ai_rocket_count--;
    delete this;
}

// Moves a grenade that flies like a rocket on for one frame.
void WPNgrenadeRocket::RS_update()
{
    RS_grenadeHomingUpdate(*this, frame_seconds);
    RS_missileFlight(this);
}

// Creates a rocket, sets it up and returns it.
WPNprotonTorpedoEx *WPNprotonTorpedoEx::RS_create(const Transform *place, int damage, int owner_handle, const WeaponTarget *target, int weapon_type)
{
    WPNprotonTorpedoEx *rocket = new WPNprotonTorpedoEx(4);

    rocket->RS_init(place, damage, owner_handle, target);
    rocket->weapon_type = weapon_type;
    return rocket;
}

// Sets up a proton torpedo: speed, target and its trail.
void WPNprotonTorpedoEx::RS_init(const Transform *place, int damage, int owner_handle, const WeaponTarget *target)
{
    RS_missileBaseInit(this, place, damage, owner_handle, "SFXProtonTorpedoe");
    RS_homingInit(*this, target, 90.0f);
    trail_time = RS_remainder(RS_randFloat(), 0.0275f);
    nearest_distance = 1e37f;
    RS_torpedoTrailAdd(this);
}

// Releases what the rocket holds in model_handle, takes it off the count in ai_rocket_count if it was counted, then deletes it.
void WPNprotonTorpedoEx::RS_delete()
{
    if (model_handle)
        RS_modelInstanceRemove(model_handle);
    if (player < 0)
        ai_rocket_count--;
    delete this;
}

// Moves a proton torpedo on for one frame and leaves a trail behind it while the camera is near.
void WPNprotonTorpedoEx::RS_update()
{
    RS_homingUpdate(*this, frame_seconds);
    RS_missileFlight(this);

    trail_time += frame_seconds;
    if (trail_time > 0.0275f && nearest_distance < 90.0f) {
        trail_time -= 0.0275f;
        RS_blastWaveAdd(0, &transform);
    }
    nearest_distance = 1e37f;
}

// Draws the shot and keeps how near the camera it is.
void WPNprotonTorpedoEx::RS_draw(int mode)
{
    float distance = RS_vec3Distance(&transform.position, &current_view->camera->draw_position);
    if (nearest_distance > distance)
        nearest_distance = distance;
    RS_objectDrawModel(*this, mode, model_handle);
}

int WPNprotonTorpedoEx::RS_onImpact(const GroundHit *hit)
{
    RS_rocketHit(this, hit);
    return 0;
}

// Creates a rocket, sets it up and returns it.
WPNralltiirSDMissile *WPNralltiirSDMissile::RS_create(const Transform *place, int damage, int owner_handle, const WeaponTarget *target, int weapon_type)
{
    WPNralltiirSDMissile *rocket = new WPNralltiirSDMissile(13);

    rocket->RS_init(place, damage, owner_handle, target);
    rocket->weapon_type = weapon_type;
    return rocket;
}

// Sets up the missile of the Star Destroyer over Ralltiir. It has no target and explodes after 30 seconds at the latest.
void WPNralltiirSDMissile::RS_init(const Transform *place, int damage, int owner_handle, const WeaponTarget *target)
{
    RS_missileBaseInit(this, place, damage, owner_handle, "SFXProtonTorpedoe");
    cannot_be_shot_down = 1;
    time_left = 30.0f;
    RS_missileTrailAdd(this);
}

// Releases what the rocket holds in model_handle, takes it off the count in ai_rocket_count if it was counted, then deletes it.
void WPNralltiirSDMissile::RS_delete()
{
    if (model_handle)
        RS_modelInstanceRemove(model_handle);
    if (player < 0)
        ai_rocket_count--;
    delete this;
}

// Moves the missile of the Star Destroyer over Ralltiir on for one frame.
void WPNralltiirSDMissile::RS_update()
{
    RS_missileFlight(this);
}

// Draws an object with its model: the shared version of all that draw nothing else.
void WPNralltiirSDMissile::RS_draw(int mode)
{
    RS_objectDrawModel(*this, mode, model_handle);
}

int WPNralltiirSDMissile::RS_onImpact(const GroundHit *hit)
{
    RS_rocketHit(this, hit);
    return 0;
}

// Creates a concussion missile and sets it up. smoke chooses its trail.
WPNconcussionMissileEx *WPNconcussionMissileEx::RS_create(const Transform *place, int damage, int owner_handle,
                                                          const WeaponTarget *target, int smoke, int weapon_type)
{
    WPNconcussionMissileEx *rocket = new WPNconcussionMissileEx(4);

    rocket->RS_init(place, damage, owner_handle, target, smoke);
    rocket->weapon_type = weapon_type;
    return rocket;
}

// Sets up a concussion missile: speed, target and its trail of smoke. smoke only counts in levels without a landscape that are in space.
void WPNconcussionMissileEx::RS_init(const Transform *place, int damage, int owner_handle, const WeaponTarget *target, int smoke)
{
    RS_missileBaseInit(this, place, damage, owner_handle, "SFXMissile");
    RS_homingInit(*this, target, 90.0f);

    if (!current_game->has_no_landscape || !current_game->in_space) {
        if (player >= 0)
            RS_eventPlayAtObject(*this, "VFX_wpnPlyMslSmkTrail");
        else
            RS_eventPlayAtObject(*this, "VFX_wpnMslSmkTrail");
        return;
    }

    switch (smoke) {
    case 3:
        RS_eventPlayAtObject(*this, "VFX_conTrailGreen");
        break;
    case 2:
        RS_eventPlayAtObject(*this, "VFX_conTrailRed");
        break;
    case 1:
        RS_eventPlayAtObject(*this, "VFX_conTrailWhite");
        break;
    default:
        RS_eventPlayAtObject(*this, "VFX_conTrailBlue");
        break;
    }
}

// Releases what the rocket holds in model_handle, takes it off the count in ai_rocket_count if it was counted, then deletes it.
void WPNconcussionMissileEx::RS_delete()
{
    if (model_handle)
        RS_modelInstanceRemove(model_handle);
    if (player < 0)
        ai_rocket_count--;
    delete this;
}

// Moves a concussion missile on for one frame.
void WPNconcussionMissileEx::RS_update()
{
    RS_homingUpdate(*this, frame_seconds);
    RS_missileFlight(this);
}

int WPNconcussionMissileEx::RS_onImpact(const GroundHit *hit)
{
    RS_rocketHit(this, hit);
    return 0;
}

// What a rocket does when it hits something. An object gets a message with the damage, and an effect if the rocket comes from the weapons 5 to 7.
int RS_rocketHit(WPNbaseRocket *rocket, const GroundHit *hit)
{
    switch (hit->kind) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
    case 5: {
        R3Object *object = RS_handleToObject(hit->object_handle);
        if (object) {
            Message message;

            message.RS_set(rocket->handle, rocket->handles[0], rocket->affiliation, MESSAGE_ROCKET_HIT, rocket->damage,
                &rocket->transform.rotation[2], hit);
            message.weapon = rocket->weapon_type;
            switch (rocket->weapon_type) {
            case WEAPON_ID_TORPEDO:
            case WEAPON_ID_CONCUSSION_MISSILE:
            case WEAPON_ID_CLUSTER_MISSILE:
                if (RS_objOwnerPlayerIndex(object) < 0)
                    RS_eventPlayFromHitAtObject(object, &message, "VFX_concussionHit");
                else
                    RS_eventPlayFromHitAtObject(object, &message, "VFX_concussionHitPlayer");
                RS_eventPlayFromHitAtObject(object, &message, "generic_xplo_small");
                break;
            // The other weapons have no effect.
            case WEAPON_ID_GRENADE_ROCKET:
            case WEAPON_ID_SONIC_MINE:
            case WEAPON_ID_RALLTIIR_MISSILE:
                break;
            }
            RS_objectSendMessage(&message, object);
        }
        break;
    }
    }
    return 0;
}
