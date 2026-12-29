// The classes EndorTrap, OBJendorRollingLog, OBJendorCatapult, OBJendorCatapultAmmo, OBJendorSmashingLog and more.

class type_info;
#pragma implementation "EndorTrap"
#pragma implementation "OBJendorRollingLog"
#pragma implementation "OBJendorCatapult"
#pragma implementation "OBJendorCatapultAmmo"
#pragma implementation "OBJendorSmashingLog"
#pragma implementation "AItargeting"

#include "ai/homing.h"
#include "animation/animation.h"
#include "audio/atmosphere.h"
#include "audio/events.h"
#include "characters/character.h"
#include "collision/model_ray.h"
#include "globals.h"
#include "level_data/level_data.h"
#include "math_asm.h"
#include "models/model.h"
#include "objects/object.h"
#include "objects/object_search.h"
#include "objects/object_table.h"
#include "player/player.h"
#include "player_craft/player_walker.h"
#include "tiles/tile_map.h"
#include "weapons/weapon.h"

enum {
    LOG_POINTS = 4, // along the log, where it can touch the ground
    MAX_LOG_POINTS = 10
};

extern const int rolling_log_wait_types[1]; // the types of objects that it waits for
extern const int rolling_log_hit_types[2]; // the types of objects that it can hit
extern const AnimationSet catapult_animations;
extern const char *const catapult_animation_names[];
extern const int catapult_stone_hit_types[1]; // the types of objects that it can hit
extern const NodeNames smashing_log_node_names;
extern const AnimationSet smashing_log_animations;
extern const char *const smashing_log_animation_names[];
extern const int smashing_log_wait_types[1]; // the types of objects that it waits for
extern const int smashing_log_hit_types[2]; // the types of objects that it can hit

inline void RS_trapCallMember(EndorTrap *trap)
{
    if (trap->flock_handle == NO_HANDLE)
        return;
    OBJflock *flock = dynamic_cast<OBJflock *>(RS_handleToObject(trap->flock_handle));
    if (!flock) {
        trap->flock_handle = NO_HANDLE;
        return;
    }
    AIMOVE *member = RS_flockTakeLast(flock);
    if (member) {
        trap->member_handle = member->object->handle;
        member->free_roaming->RS_startGoToTrap(trap->object->handle);
    }
}

// Updates a trap for one frame. While it waits, somebody of its flock is on the way to set it off; if that one is gone, the next one comes.
// After it has been set off it waits again, once the one who did it is gone and if it can.
void RS_trapUpdate(EndorTrap *trap)
{
    if (trap->state == TRAP_WAITS) {
        if (!RS_handleToObject(trap->member_handle)) {
            trap->member_handle = NO_HANDLE;
            RS_trapCallMember(trap);
        }
    } else if (trap->state == TRAP_SET_OFF) {
        if (trap->RS_canGoAgain() && !RS_handleToObject(trap->member_handle)) {
            trap->state = TRAP_WAITS;
            trap->member_handle = NO_HANDLE;
            trap->RS_stop();
            RS_trapCallMember(trap);
        }
    }
}

inline OBJendorRollingLog *RS_createRollingLog(int priority)
{
    return new OBJendorRollingLog(priority);
}

// Sets up the first log of a stack on Endor and makes the others: they lie on top of each other, each turned a little further.
void OBJendorRollingLog::RS_init(L3Dobject *record)
{
    L3DendorRollingLog *l3d_obj = static_cast<L3DendorRollingLog *>(record);

    RS_logStackInitLog(this, l3d_obj);
    Transform start = transform;
    Transform &place = start;
    BoundingBox box;
    OBJendorRollingLog *previous = this;
    RS_modelInstanceGetBox(model_handle, &box);
    for (int stack = 0; stack < l3d_obj->stack_count; stack++) {
        int first;
        if (stack == 0)
            first = 1; // log itself is the lowest one
        else {
            first = 0;
            place.position.RS_addScaled(place.rotation[2], (box.maximum.u.values[2] - box.minimum.u.values[2]) * 1.3f);
        }
        for (int i = first; i < l3d_obj->height; i++) {
            OBJendorRollingLog *next = RS_createRollingLog(priority);
            Transform &next_transform = next->transform;
            RS_logStackInitLog(next, l3d_obj);
            next->flags |= TRANSFORM_CHANGED;
            next_transform = place;
            float height = i * 1.2f;
            next_transform.position.RS_addScaled(y_vector, (box.maximum.u.values[1] - box.minimum.u.values[1]) * height);
            RS_transformRotateAxisDeg(&next_transform, &y_vector, i);
            RS_transformStraighten(&next_transform);
            Mtx43ToMtxScaled(&next_transform, next->matrix);
            next->RS_applyTransform();
            previous->next_handle = next->handle;
            next->previous_handle = previous->handle;
            previous = next;
        }
    }
    RS_objectAddType(this, GRP_RADAR_GREEN);
}

// The shortest way from the middle line of a log to a place.
inline void RS_getWayFromLog(Vec3 &way, const Transform &log, const Vec3 &place)
{
    way.RS_setDifference(place, log.position);
    way.RS_setAlong(log.position, log.rotation[0], way.RS_dot(log.rotation[0]));
    way.RS_setDifference(place, way);
}

// Updates one log of a stack on Endor for one frame. The first one waits until an AT-ST is about to come in front of it. Then they all
// roll down the slope, push each other and crush what is in their way, until all of them lie still.
void OBJendorRollingLog::RS_update()
{
    EndorTrap &trap = *this;
    RS_trapUpdate(&trap);
    if (is_waiting) {
        GroundHit hit;
        Vec3 place;
        Vec3 way;

        place.RS_setAlong(this->transform.position, this->transform.rotation[2], 15.0f);
        if (RS_collideSweep(&this->transform.position, &this->transform.rotation[2], 15.0f, 30.0f, RAY_OBJECTS, &hit, rolling_log_wait_types, 1, 0, 0)) {
            const GroundHit *found = &hit;
            if (found->kind == 0) {
                OBJaTST *walker = dynamic_cast<OBJaTST *>(RS_handleToObject(found->object_handle));
                if (walker) {
                    way.RS_setDifference(walker->transform.position, place);
                    way.u.values[1] = 0.0f;
                    float distance = RS_vec3Normalize(&way);
                    float speed = walker->transform.velocity.RS_dot(way);
                    if (speed <= 0.0f) {
                        float time = speed == 0.0f ? 0.0f : distance / -speed;
                        if (time < 4.0f)
                            RS_logStackRoll(this, NO_HANDLE);
                    }
                }
            }
        }
    }

    if (is_rolling == 1) {
        BoundingBox box;
        float heights[MAX_LOG_POINTS]; // of its lower side
        float ground_heights[MAX_LOG_POINTS];
        Vec3 point;
        Vec3 step;
        Vec3 normals[MAX_LOG_POINTS];
        Vec3 slopes[MAX_LOG_POINTS]; // which way it goes down there
        Vec3 slope;
        Vec3 axis;
        Vec3 way;
        Vec3 end;
        int count = LOG_POINTS;
        int i;

        Transform &transform = RS_changeTransform();
        RS_modelInstanceGetBox(model_handle, &box);
        transform.velocity.u.values[1] -= frame_seconds * 40.0f;
        transform.position.RS_addScaled(transform.velocity, frame_seconds);

        // How deep it is in the ground.
        float depth = 0.0f;
        point.RS_setAlong(transform.position, transform.rotation[0], box.minimum.u.values[0]);
        step.RS_setScaled(transform.rotation[0], (box.maximum.u.values[0] - box.minimum.u.values[0]) / (count + 1));
        for (i = 0; i < count; i++) {
            point.RS_add(step);
            if (!RS_landscapeSampleHeight(point.u.values[0], point.u.values[2], &ground_heights[i], &normals[i]))
                ground_heights[i] = transform.position.u.values[1];
            heights[i] = point.u.values[1] + box.minimum.u.values[1];
            float point_depth = ground_heights[i] - heights[i];
            if (point_depth > depth)
                depth = point_depth;
            if (normals[i].u.values[1] > 0.98f)
                normals[i] = y_vector;
            RS_vec3Cross(&slopes[i], &normals[i], &transform.rotation[0]);
            if (slopes[i].u.values[1] > 0.0f)
                slopes[i].RS_setNegative(slopes[i]);
        }
        transform.position.u.values[1] += depth;

        float turn = 0.0f;
        slope.u.values[0] = 0.0f;
        slope.u.values[1] = 0.0f;
        slope.u.values[2] = 0.0f;
        int lies_flat = true;
        int touching_count = 0;
        for (i = 0; i < count; i++) {
            heights[i] += depth;
            if (heights[i] > ground_heights[i] + box.maximum.u.values[1]) {
                lies_flat = false;
                turn -= (i - (count - 1) * 0.5f) * 10.0f;
            } else {
                touching_count++;
                slope.RS_add(slopes[i]);
            }
        }
        if (touching_count) {
            float push;
            slope.RS_scale(1.0f / touching_count);
            float strength = RS_abs(transform.speed);
            if (strength < 1.0f)
                strength = 1.0f;
            strength = 60.0f / strength;
            push = -slope.u.values[1] * frame_seconds * strength;
            if (push > 0.1f)
                transform.velocity.RS_addScaled(slope, push);
        }
        if (lies_flat) {
            roll_speed *= -0.8f;
            transform.velocity.u.values[1] = 0.0f;
        }
        transform.velocity.RS_scale(1.0f - game_frame_rate * 0.01f * frame_seconds);
        transform.speed = RS_vec3Length(&transform.velocity);
        roll_speed += turn * frame_seconds;
        roll_speed *= 0.95f;
        RS_vec3Cross(&axis, &transform.rotation[0], &y_vector);
        RS_transformRotateAxisDeg(&transform, &axis, roll_speed);

        for (i = 0; i <= 1; i++) {
            OBJendorRollingLog *other;
            if (i == 0)
                other = (OBJendorRollingLog *)RS_handleToObject(previous_handle);
            else
                other = (OBJendorRollingLog *)RS_handleToObject(next_handle);
            if (other) {
                Transform &other_transform = other->RS_changeTransform();
                end.RS_setAlong(transform.position, transform.rotation[0], box.maximum.u.values[0]);
                RS_getWayFromLog(way, other_transform, end);
                int touches = RS_vec3Length(&way) < box.maximum.u.values[2] * 2.0f;
                end.RS_setAlong(transform.position, transform.rotation[0], box.minimum.u.values[0]);
                RS_getWayFromLog(way, other_transform, end);
                if (RS_vec3Length(&way) < box.maximum.u.values[2] * 2.0f || touches) {
                    way.RS_setDifference(transform.position, other->transform.position);
                    if (way.RS_dot(transform.velocity) < 0.0f)
                        transform.velocity.RS_scale(-0.2f);
                    else
                        transform.velocity.RS_addScaled(other->transform.velocity, 0.2f);
                }
                other->RS_applyTransform();
            }
        }

        RS_mtxRotateLocalAxisDeg(&transform, 0, axis.RS_dot(transform.velocity) * 5.1f);
        RS_transformStraighten(&transform);
        Mtx43ToMtxScaled(&transform, matrix);
        if (RS_abs(transform.speed) > 1.0f)
            RS_logHitObjects(this, &transform, &box);

        if (previous_handle == NO_HANDLE) {
            int is_moving = true;
            OBJendorRollingLog *still = this;
            while (RS_abs(still->transform.speed) < 0.01f) {
                still = (OBJendorRollingLog *)RS_handleToObject(still->next_handle);
                if (!still) {
                    is_moving = false;
                    break;
                }
            }
            if (!is_moving) {
                OBJendorRollingLog *other = this;
                while (true) {
                    other->is_rolling = 2;
                    RS_objectSetAiMode(other, 0);
                    OBJendorRollingLog *next = (OBJendorRollingLog *)RS_handleToObject(other->next_handle);
                    if (!next)
                        break;
                    other = next;
                }
            }
        }
    }
    OBJsimple::RS_update();
}

// A rolling log on Endor crushes what is in front of it. AT-STs get a sound of their own.
void RS_logHitObjects(OBJendorRollingLog *log, const Transform *transform, const BoundingBox *box)
{
    GroundHit hit;
    Vec3 start;
    Message message;

    float width = box->maximum.u.values[0] - box->minimum.u.values[0];
    start.RS_setAlong(transform->position, transform->rotation[0], width * -0.5f);
    float radius = (box->maximum.u.values[2] - box->minimum.u.values[2]) * 0.5f;
    if (!RS_collideSweep(&start, &transform->rotation[0], width, radius, RAY_OBJECTS, &hit, rolling_log_hit_types, 2, 0, 0))
        return;
    const GroundHit *found = &hit;
    R3Object *object = RS_handleToObject(found->object_handle);
    if (!object)
        return;
    if (dynamic_cast<OBJaTST *>(object))
        RS_eventPlayAtPlace(&log->transform, "endor_log_hit_atst_foot");
    message.RS_setHit(NO_HANDLE, 0, NO_HANDLE, 0, 5000, 0, found);
    message.weapon = 14;
    message.sender_handle = log->starter_handle;
    RS_objectSendMessage(&message, object);
}

// Sets up a catapult of the Ewoks from the level data. It attacks the Empire's ground units.
void OBJendorCatapult::RS_setUp(L3DendorCatapult *l3d_obj)
{
    const L3DgunPart *gun_part = l3d_obj->RS_getTargetPart();
    RS_simpleObjectInit(this, l3d_obj);

    AstHandler &animation = *this;
    RS_astLoadAnimations(animation, 43, &catapult_animations, "endorCatapult", catapult_animation_names, catapult_animations.name_count, 0);
    RS_astStartPlaying(animation);
    RS_astSetProgress(animation, 1.0f);
    RS_astSetEventCallback(animation, RS_throwStep);

    affiliation = SIDE_REBEL;
    RS_objectAddType(this, GRP_AI_NEUTRAL);

    TargetFinder &finder = *this;
    RS_aiTargetingInit(&finder, this, l3d_obj, -1, 0);
    RS_targetFinderClear(&finder);
    RS_targetFinderAddType(&finder, GRP_AI_IMPERIAL_GROUND);

    reload_time = gun_part->burst_gap;
    time_left = 0.0f;
    throws = true;
    throws_once = false;
    stone_count = gun_part->burst_size;
    spread = l3d_obj->spread;
    unk_234 = l3d_obj->unk_bc;
    RS_objectAddDrawFlags(this, 0, DRAW_FADES_NEARER);
    has_thrown = false;
    is_off = false;
    RS_eventTurnOnAtObject(*this, "catapult_ewok_engine");
    RS_objectAddType(this, GRP_RADAR_GREEN);
    RS_objectSetAiMode(this, 3);
}

// Updates a catapult of the Ewoks for one frame. It throws again as soon as it has a target, its time is over and its animation has ended.
void OBJendorCatapult::RS_updateFrame()
{
    EndorTrap &trap = *this;
    RS_trapUpdate(&trap);
    TargetFinder &finder = *this;
    RS_targetFinderUpdate(&finder, frame_seconds);

    float end = 0.0f;
    if (reload_time != end && time_left > end)
        time_left -= frame_seconds;
    if (time_left <= end && (throws || throws_once) && !is_off
        && RS_handleToObject(target.object_handle) && !RS_astIsPlaying(*this)) {
        RS_astRestart(*this);
        time_left = reload_time;
        if (time_left == 0.0f)
            time_left = 1.0f;
        throws_once = false;
        RS_eventPlayAtPlace(&transform, "catapult_fire");
    }
    RS_astUpdate(*this);
}

// A catapult of the Ewoks throws its stones: the first one at the place where its target will be, the others around it.
void OBJendorCatapult::RS_throwStones(AnimEvent *)
{
    Vec3 place;
    Vec3 aim;

    TargetFinder &finder = *this;
    R3Object *target = RS_handleToObject(finder.target.object_handle);
    if (!target)
        return;

    const Transform &target_transform = target->transform;
    float speed = RS_vec3Distance(&target->transform.position, &this->transform.position) * 0.6f;
    const Transform &transform = this->transform;
    if (!target->RS_getAimPoint(finder.target.point, &place))
        place = target->transform.position;
    place.RS_subtract(target->transform.position);
    RS_getLeadPlace(&transform, &target_transform, &aim, speed);
    aim.RS_add(place);
    for (int i = 0; i < stone_count; i++) {
        if (i == 0)
            place = aim;
        else {
            place.u.values[0] = RS_randRange(-spread, spread);
            place.u.values[1] = RS_randRange(-spread, spread);
            place.u.values[2] = RS_randRange(-spread, spread);
            place.RS_add(aim);
        }
        RS_catapultThrowStone(this, &place);
    }
}

// A catapult of the Ewoks throws one stone at a place: always half way between flat and straight up. From the distance and the height it works out the speed that the
// stone needs.
void RS_catapultThrowStone(OBJendorCatapult *catapult, const Vec3 *target)
{
    Vec3 start;
    Vec3 direction;

    L3DendorCatapult *l3d_obj = (L3DendorCatapult *)catapult->l3d_obj;
    const char *model_name = (const char *)l3d_obj->RS_getAddress(l3d_obj->ammo_model);
    OBJendorCatapultAmmo *stone = OBJendorCatapultAmmo::RS_create(catapult->priority);
    Transform &transform = stone->transform;
    RS_catapultStoneInit(stone, model_name);
    stone->catapult_handle = catapult->handle;
    stone->flags |= TRANSFORM_CHANGED;

    start = catapult->transform.position;
    start.u.values[1] += 5.0f;
    direction.u.values[0] = target->u.values[0] - start.u.values[0];
    direction.u.values[1] = 0.0f;
    direction.u.values[2] = target->u.values[2] - start.u.values[2];
    RS_vec3Normalize(&direction);
    direction.u.values[1] = 1.0f;
    RS_vec3Normalize(&direction);

    float gravity = 0.5f * -30.0f; // half of it, as the way is 0.5 * gravity * time * time
    float fall = -(target->u.values[1] - start.u.values[1]);
    float x = target->u.values[0] - start.u.values[0];
    float z = target->u.values[2] - start.u.values[2];
    float speed;
    if (RS_abs(x) > RS_abs(z))
        speed = -gravity * x * x / (fall * direction.u.values[0] * direction.u.values[0] + x * direction.u.values[1] * direction.u.values[0]);
    else
        speed = -gravity * z * z / (fall * direction.u.values[2] * direction.u.values[2] + z * direction.u.values[1] * direction.u.values[2]);
    speed = RS_sqrt(speed);
    transform.velocity.RS_setScaled(direction, speed);
    transform.position = start;
    stone->RS_applyTransform();
    if (catapult->has_thrown != true)
        catapult->has_thrown = true;
}

// A catapult of the Ewoks is hit. If it was a player, its script runs.
int OBJendorCatapult::RS_handleMessage(Message *message)
{
    RS_showHit(message);
    if (RS_isPlayer(message->sender_handle)) {
        R3Object *player = RS_handleToObject(message->sender_handle);
        if (player)
            RS_vec3Distance(&player->transform.position, &transform.position); // the other traps look how near the player is
        L3Dobject *l3d_obj = this->l3d_obj;
        int script = l3d_obj->RS_getPickupPart()->hit_script;
        if (script)
            RS_scriptRun(l3d_obj->RS_getAddress(script), 1, l3d_obj, l3d_obj);
    }
    return -1;
}

// Updates a stone that a catapult of the Ewoks has thrown, for one frame. It is gone when it falls onto the ground.
void OBJendorCatapultAmmo::RS_update()
{
    float height;

    Transform &transform = RS_changeTransform();
    transform.velocity.u.values[1] += frame_seconds * -30.0f;
    transform.speed = RS_vec3Length(&transform.velocity);
    transform.position.RS_addScaled(transform.velocity, frame_seconds);
    RS_catapultStoneCheckHit(this, &transform);
    if (RS_landscapeSampleHeight(transform.position.u.values[0], transform.position.u.values[2], &height, 0)
        && transform.position.u.values[1] <= height) {
        RS_eventPlayAtPlace(&transform, "endor_stone_hit_ground");
        RS_objectRemove(this);
    } else
        Mtx43ToMtxScaled(&transform, matrix);
}

// Looks whether a stone of a catapult hits one of the Empire's ground units. It bounces off if that is large, else it damages it.
void RS_catapultStoneCheckHit(OBJendorCatapultAmmo *stone, Transform *transform)
{
    BoundingBox box;
    GroundHit hit;

    RS_modelInstanceGetBox(stone->model_handle, &box);
    float length = transform->speed * frame_seconds;
    if (length <= 0.001f)
        length = 0.001f;
    int hidden_handles[2];
    hidden_handles[0] = stone->handle;
    hidden_handles[1] = stone->catapult_handle;
    if (!RS_collideSweep(&transform->position, &transform->rotation[2], length, box.maximum.u.values[0], RAY_OBJECTS | RAY_WATER, &hit, catapult_stone_hit_types, 1,
                         hidden_handles, 2))
        return;

    int bounces = true;
    R3Object *object = RS_handleToObject(hit.object_handle);
    if (object && object->model_handle) {
        BoundingBox object_box;
        RS_modelInstanceGetBox(object->model_handle, &object_box);
        bounces = object_box.maximum.u.values[0] >= 1.0f;
    }
    if (bounces) {
        Vec3 glance;
        Vec3 direction;
        VecNormalize(&direction, &transform->velocity);
        RS_getGlanceDirection(&transform->position, &transform->rotation[2], &hit, &glance);
        transform->speed *= 0.5f;
        transform->velocity.RS_setScaled(glance, transform->speed);
    } else if (object) {
        Message message;
        if (dynamic_cast<OBJaTST *>(object))
            RS_eventPlayAtPlace(&stone->transform, "endor_stone_hit_atst");
        message.RS_setHit(NO_HANDLE, 0, NO_HANDLE, 0, 50, 0, &hit);
        RS_objectSendMessage(&message, object);
    }
}

// Sets up a log on Endor that hangs on ropes and swings when a trap is set off.
void OBJendorSmashingLog::RS_setUp(L3Dobject *l3d_obj)
{
    node_names = &smashing_log_node_names;
    Transform &transform = this->transform;
    RS_simpleObjectInit(this, l3d_obj);
    const L3DendorSmashingLog *record = (const L3DendorSmashingLog *)this->l3d_obj;
    flags |= TRANSFORM_CHANGED;
    if (RS_landscapeSampleHeight(transform.position.u.values[0], transform.position.u.values[2], &transform.position.u.values[1], 0))
        Mtx43ToMtxScaled(&transform, matrix);
    ground_height = transform.position.u.values[1] - 10.0f;
    RS_applyTransform();

    AstHandler &animation = *this;
    RS_astLoadAnimations(animation, 44, &smashing_log_animations, "endorSmashingLog", smashing_log_animation_names,
                         smashing_log_animations.name_count, 0);
    RS_astStartPlaying(animation);
    RS_astSetSpeed(animation, 0.0f, 0);
    angle = record->angle * 0.017453292f;
    if (!record->is_right)
        angle = -angle;
    turn_speed = 0.0f;
    swing_state = SMASHING_LOG_HANGS;
    RS_astSetPartValue(animation, 0, angle);
    RS_astUpdate(animation);

    start_distance = record->start_distance;
    start_delay = 0.0f;
    fall_delay = 0.0f;
    has_hit = false;
    is_right = record->is_right;
    is_waiting = false;
    RS_objectAddDrawFlags(this, 0, DRAW_FADES_NEARER);
    RS_objectAddType(this, GRP_RADAR_GREEN);
    RS_objectSetAiMode(this, 3);
    starter_handle = NO_HANDLE;
}

// Updates a log on Endor that hangs on ropes, for one frame. While it waits for an AT-ST, it starts to swing when one is about to come under it.
void OBJendorSmashingLog::RS_updateFrame()
{
    GroundHit hit;
    Vec3 start;
    Vec3 way;

    EndorTrap &trap = *this;
    RS_trapUpdate(&trap);
    if (is_waiting) {
        const Transform &transform = this->transform;
        start.RS_setAlong(transform.position, transform.rotation[2], -15.0f);
        RS_debugTextPrintAt(&start, 0, "P");
        if (RS_collideSweep(&start, &transform.rotation[2], 30.0f, 5.0f, RAY_OBJECTS, &hit, smashing_log_wait_types, 1, 0, 0)) {
            const GroundHit *found = &hit;
            if (found->kind == 0) {
                OBJaTST *walker = dynamic_cast<OBJaTST *>(RS_handleToObject(found->object_handle));
                if (walker) {
                    way.RS_setDifference(walker->transform.position, transform.position);
                    float distance = RS_vec3Normalize(&way);
                    float speed = walker->transform.velocity.RS_dot(way);
                    if (speed <= 0.0f) {
                        float time = speed == 0.0f ? 0.0f : distance / -speed;
                        if (time < 1.5f)
                            RS_smashingLogsStart(this, NO_HANDLE);
                    }
                }
            }
        }
    }

    if (start_delay != 0.0f) {
        start_delay -= frame_seconds;
        if (start_delay <= 0.0f) {
            swing_state = SMASHING_LOG_SWINGS;
            start_delay = 0.0f;
            RS_eventPlayAtPlace(&this->transform, "endor_log_start_swing");
        }
    }

    if (swing_state == SMASHING_LOG_SWINGS || swing_state == SMASHING_LOG_FALLS) {
        turn_speed -= angle * frame_seconds * 1.5f;
        turn_speed *= 0.99f;
        angle += turn_speed * frame_seconds;
        AstHandler &animation = *this;
        RS_astSetPartValue(animation, 0, angle);
        RS_astUpdate(animation);
        RS_checkHit();
        if (swing_state == SMASHING_LOG_FALLS) {
            Transform &transform = RS_changeTransform();
            transform.velocity.u.values[1] -= frame_seconds * 0.3f;
            transform.position.u.values[1] += transform.velocity.u.values[1];
            transform.speed = -transform.velocity.u.values[1];
            Mtx43ToMtxScaled(&transform, matrix);
            if (transform.position.u.values[1] < ground_height) {
                RS_eventPlayAtPlace(&transform, "endor_log_hit_ground");
                RS_objectRemove(this);
            }
        } else {
            if ((RS_abs(turn_speed) < 0.01f && RS_abs(angle) < 0.0017453292f) || (is_right == 0 && angle > 0.5235988f)
                || (is_right == 1 && angle < 0.5235988f))
                swing_state = SMASHING_LOG_FALLS;
            if (fall_delay != 0.0f) {
                fall_delay -= frame_seconds;
                if (fall_delay <= 0.0f)
                    swing_state = SMASHING_LOG_FALLS;
            }
        }
    }
}

// Looks whether a log on Endor that swings hits something: it bounces back, and what it has hit gets a lot of damage.
void OBJendorSmashingLog::RS_checkHit()
{
    GroundHit hit;
    Transform first_end;
    Transform second_end;
    Vec3 direction;
    Vec3 start;
    Message message;

    RS_modelGetNodeTransform(&first_end, model_handle, &transform, 1);
    RS_modelGetNodeTransform(&second_end, model_handle, &transform, 2);
    int own_handle = handle;
    direction.RS_setDifference(second_end.position, first_end.position);
    float length = RS_vec3Normalize(&direction);
    start.RS_setSum(first_end.position, direction);
    if (!RS_collideSweep(&first_end.position, &direction, length - 2.0f, 1.0f, RAY_OBJECTS, &hit, smashing_log_hit_types, 2, &own_handle, 1))
        return;

    turn_speed = -turn_speed * 0.5f;
    const GroundHit *found = &hit;
    R3Object *object = RS_handleToObject(found->object_handle);
    if (object) {
        if (dynamic_cast<OBJaTST *>(object))
            RS_eventPlayAtPlace(&object->transform, "endor_log_smash_atst");
        message.RS_setHit(NO_HANDLE, 0, NO_HANDLE, 0, 5000, 0, found);
        message.sender_handle = starter_handle;
        message.weapon = 15;
        RS_objectSendMessage(&message, object);
        has_hit = true;
        fall_delay = 1.0f;
    }
    RS_astSetSpeed(*this, 1.0f, 0);
}

// Makes a log on Endor and its partner swing, the partner up to a tenth of a second later.
void OBJendorSmashingLog::RS_goWithoutFlock()
{
    RecordObjectIterator iterator;

    RS_smashingLogStartAfter(this, 0.0001f, NO_HANDLE);
    L3Dobject *l3d_obj = RS_l3dFromHandle(((L3DendorSmashingLog *)this->l3d_obj)->partner);
    OBJendorSmashingLog *partner = l3d_obj ? (OBJendorSmashingLog *)RS_handleToObject(RS_recordObjectIterFirst(l3d_obj, &iterator)) : 0;
    if (partner)
        RS_smashingLogStartAfter(partner, RS_randRange(0.0f, 0.1f), NO_HANDLE);
}

EndorTrap::EndorTrap(R3Object *object)
{
    this->object = object;
    state = 0;
    flock_handle = -1;
    member_handle = -1;
}

// Assigns a flock to a trap on Endor: it goes there and sets the trap off.
void RS_aiAssignToTrap(EndorTrap *trap, R3Object *object)
{
    OBJflock *flock = dynamic_cast<OBJflock *>(object);
    if (!flock) {
        RS_debugPrint("LD Error: assigning an object to a trap that isnt a flock!\n");
        return;
    }
    trap->flock_handle = flock->handle;
    trap->RS_stop();
}

// Switches a trap on: a member of its flock comes to set it off.
void RS_trapSwitchOn(EndorTrap *trap)
{
    if (trap->state == TRAP_OFF) {
        if (trap->flock_handle == -1) {
            trap->RS_goWithoutFlock();
        } else {
            trap->state = TRAP_WAITS;
            RS_trapSendFlockMember(trap);
        }
    }
}

// Sends the last member of the flock that belongs to a trap to it, to set it off. The trap forgets the flock if that is gone.
void RS_trapSendFlockMember(EndorTrap *trap)
{
    if (trap->flock_handle == NO_HANDLE)
        return;
    OBJflock *flock = dynamic_cast<OBJflock *>(RS_handleToObject(trap->flock_handle));
    if (!flock) {
        trap->flock_handle = NO_HANDLE;
        return;
    }
    AIMOVE *member = RS_flockTakeLast(flock);
    if (member) {
        trap->member_handle = member->object->handle;
        member->free_roaming->RS_startGoToTrap(trap->object->handle);
    }
}

// Sets off a trap.
void RS_trapSetOff(EndorTrap *trap)
{
    trap->state = TRAP_SET_OFF;
    trap->RS_go();
}

void EndorTrap::RS_go()
{
}

// It waits for somebody again: a flock has been assigned to it, or the one who has set it off is gone. Does nothing in this class.
void EndorTrap::RS_stop()
{
}

void EndorTrap::RS_goWithoutFlock()
{
}

// Where to go to set off a trap of the Ewoks: to the trap itself.
void EndorTrap::RS_getPlace(Vec3 *result)
{
    *result = object->transform.position;
}

// Whether it can be set off again.
int EndorTrap::RS_canGoAgain()
{
    return 1;
}

OBJendorRollingLog *OBJendorRollingLog::RS_create(int type)
{
    return new OBJendorRollingLog(type);
}

// Sets up a log of a stack on Endor from the level data.
void RS_logStackInitLog(OBJendorRollingLog *log, L3DendorRollingLog *l3d_log)
{
    RS_simpleObjectInit(log, l3d_log);
    log->previous_handle = NO_HANDLE;
    log->next_handle = NO_HANDLE;
    log->starter_handle = NO_HANDLE;
    log->roll_speed = 0.0f;
    log->is_rolling = 0;
    log->start_distance = l3d_log->start_distance;
    RS_objectSetHealth(log, 0, 0);
    RS_objectAddDrawFlags(log, 0, DRAW_FADES_NEARER);
    log->is_waiting = 0;
    RS_objectSetAiMode(log, 3);
}

// Deletes one of a stack of rolling logs on Endor. The next log goes too, and so the rest of the stack.
void OBJendorRollingLog::RS_delete()
{
    OBJendorRollingLog *next = dynamic_cast<OBJendorRollingLog *>(RS_handleResolve(next_handle));
    if (next) {
        RS_objectRemove(next);
        next_handle = NO_HANDLE;
    }
    OBJsimple::RS_free();
    delete this;
}

// A log on Endor is hit: if it was a player from near enough, the whole stack starts to roll.
int OBJendorRollingLog::RS_handleMessage(Message *message)
{
    RS_showHit(message);
    if (!is_rolling && RS_isPlayer(message->sender_handle)) {
        R3Object *player = RS_handleToObject(message->sender_handle);
        if (player && RS_vec3Distance(&player->transform.position, &transform.position) <= start_distance)
            RS_logStackRoll(this, message->sender_handle);
    }
    return -1;
}

void OBJendorRollingLog::RS_showHit(Message *message)
{
    RS_eventPlayFromHitAtObject(this, message, "VFX_rollingLogHit");
    RS_hitPlaySound(message);
}

int OBJendorRollingLog::RS_destroyed(Message *message)
{
    RS_eventPlayFromHitAtObject(this, message, "VFX_rollingLogXplo");
    return 1;
}

// Makes a whole stack of logs on Endor roll: this log and all those before and after it.
void RS_logStackRoll(OBJendorRollingLog *log, int starter_handle)
{
    RS_eventPlayAtPlace(&log->transform, "endor_logs_rolling");
    log->is_waiting = 0;
    log->is_rolling = 1;
    log->starter_handle = starter_handle;

    OBJendorRollingLog *other = log;
    do {
        other = (OBJendorRollingLog *)RS_handleToObject(other->previous_handle);
        if (other) {
            other->is_rolling = 1;
            other->starter_handle = starter_handle;
        }
    } while (other);
    other = log;
    do {
        other = (OBJendorRollingLog *)RS_handleToObject(other->next_handle);
        if (other) {
            other->is_rolling = 1;
            other->starter_handle = starter_handle;
        }
    } while (other);
}

// A stack of logs on Endor waits for somebody, unless it rolls (EndorTrap::RS_stop).
void OBJendorRollingLog::RS_go()
{
    if (!is_rolling)
        is_waiting = 1;
}

// A stack of logs on Endor does not wait for anybody any more.
void OBJendorRollingLog::RS_stop()
{
    is_waiting = 0;
}

// Makes a whole stack of logs on Endor roll without anybody having hit it.
void OBJendorRollingLog::RS_goWithoutFlock()
{
    RS_eventPlayAtPlace(&transform, "endor_logs_rolling");
    int starter_handle = NO_HANDLE;
    is_waiting = 0;
    is_rolling = 1;
    this->starter_handle = starter_handle;

    OBJendorRollingLog *other = this;
    do {
        other = (OBJendorRollingLog *)RS_handleToObject(other->previous_handle);
        if (other) {
            other->is_rolling = 1;
            other->starter_handle = starter_handle;
        }
    } while (other);
    other = this;
    do {
        other = (OBJendorRollingLog *)RS_handleToObject(other->next_handle);
        if (other) {
            other->is_rolling = 1;
            other->starter_handle = starter_handle;
        }
    } while (other);
}

// Whether a stack of logs on Endor can still be set off: it does not roll yet.
int OBJendorRollingLog::RS_canGoAgain()
{
    return !is_rolling;
}

OBJendorCatapult *OBJendorCatapult::RS_create(int type)
{
    return new OBJendorCatapult(type);
}

void OBJendorCatapult::RS_delete()
{
    RS_eventTurnOffAtObject(*this, "catapult_ewok_engine");
    OBJsimple::RS_free();
    delete this;
}

// The animation of the catapult of the Ewoks has come to the step where it throws: the stones fly.
void OBJendorCatapult::RS_throwStep(AnimEvent *event)
{
    static_cast<OBJendorCatapult *>(event->player->handler)->RS_throwStones(event);
}

void OBJendorCatapult::RS_showHit(Message *message)
{
    RS_eventPlayFromHitAtObject(this, message, "VFX_catapultHit");
    RS_hitPlaySound(message);
}

int OBJendorCatapult::RS_destroyed(Message *message)
{
    RS_eventPlayFromHitAtObject(this, message, "VFX_catapultXplo");
    return 1;
}

// Somebody sets off a catapult of the Ewoks: it throws its stones from now on.
void OBJendorCatapult::RS_go()
{
    throws = true;
}

// A catapult on Endor does not throw by itself any more.
void OBJendorCatapult::RS_stop()
{
    throws = false;
}

// Whether a catapult on Endor can be set off.
int OBJendorCatapult::RS_canGoAgain()
{
    return !has_thrown;
}

OBJendorCatapultAmmo *OBJendorCatapultAmmo::RS_create(int type)
{
    return new OBJendorCatapultAmmo(type);
}

// Sets up what a catapult on Endor throws, with the model of this name. It has no size and no place yet.
void RS_catapultStoneInit(OBJendorCatapultAmmo *ammo, const char *model_name)
{
    RS_objectAddType(ammo, GRP_AI);
    RS_objectAddType(ammo, GRP_HARMLESS);
    RS_objectAddType(ammo, GRP_DRAW_IN_TGT_COMP);
    RS_transformReset(&ammo->RS_changeTransform());
    Mtx43ToMtxScaled(&ammo->transform, ammo->matrix);
    ammo->RS_applyTransform();
    RS_objectSetModelByName(ammo, model_name, 0, 0);
    ammo->tree_item = RS_collideAddObject(ammo);
    RS_objectFindRooms(ammo);
    RS_objectAddDrawFlags(ammo, 0, DRAW_FADES_NEARER);
}

void OBJendorCatapultAmmo::RS_delete()
{
    OBJsimple::RS_free();
    delete this;
}

OBJendorSmashingLog *OBJendorSmashingLog::RS_create(int type)
{
    return new OBJendorSmashingLog(type);
}

void OBJendorSmashingLog::RS_delete()
{
    OBJsimple::RS_free();
    delete this;
}

// A smashing log on Endor is hit: if it was a player from near enough, it and the next one start to swing.
int OBJendorSmashingLog::RS_handleMessage(Message *message)
{
    RS_showHit(message);
    if (swing_state == SMASHING_LOG_HANGS && RS_isPlayer(message->sender_handle)) {
        R3Object *player = RS_handleToObject(message->sender_handle);
        if (player && RS_vec3Distance(&player->transform.position, &transform.position) <= start_distance)
            RS_smashingLogsStart(this, NO_HANDLE);
    }
    return -1;
}

void OBJendorSmashingLog::RS_showHit(Message *message)
{
    RS_eventPlayFromHitAtObject(this, message, "VFX_smashingLogHit");
    RS_hitPlaySound(message);
}

int OBJendorSmashingLog::RS_destroyed(Message *message)
{
    RS_eventPlayFromHitAtObject(this, message, "VFX_smashingLogXplo");
    return 1;
}

// Starts a smashing log on Endor and, a moment later, the one that belongs to it.
void RS_smashingLogsStart(OBJendorSmashingLog *log, int starter_handle)
{
    RS_smashingLogStartAfter(log, 0.0001f, starter_handle);
    L3Dobject *l3d_other = RS_l3dFromHandle(static_cast<L3DendorSmashingLog *>(log->l3d_obj)->partner);
    OBJendorSmashingLog *other;
    if (l3d_other) {
        RecordObjectIterator iterator;
        other = (OBJendorSmashingLog *)RS_handleToObject(RS_recordObjectIterFirst(l3d_other, &iterator));
    } else {
        other = 0;
    }
    if (other)
        RS_smashingLogStartAfter(other, RS_randRange(0.0f, 0.1f), starter_handle);
}

// Lets a smashing log on Endor start after some seconds. starter_handle: who made it, or -1.
void RS_smashingLogStartAfter(OBJendorSmashingLog *log, float delay, int starter_handle)
{
    log->start_delay = delay;
    log->is_waiting = 0;
    log->starter_handle = starter_handle;
}

// A smashing log on Endor waits for somebody, unless it swings (EndorTrap::RS_stop).
void OBJendorSmashingLog::RS_go()
{
    if (swing_state == SMASHING_LOG_HANGS)
        is_waiting = 1;
}

// A smashing log on Endor does not wait for anybody any more.
void OBJendorSmashingLog::RS_stop()
{
    is_waiting = 0;
}

// Whether a smashing log on Endor can still be set off: it does not swing yet.
int OBJendorSmashingLog::RS_canGoAgain()
{
    return swing_state == SMASHING_LOG_HANGS;
}

// Where to stand to set off a trap on Endor: 10 metres to its side.
void OBJendorSmashingLog::RS_getPlace(Vec3 *result)
{
    const R3Object *object = EndorTrap::object;
    result->RS_setAlong(object->transform.position, object->transform.rotation[0], -10.0f);
}
