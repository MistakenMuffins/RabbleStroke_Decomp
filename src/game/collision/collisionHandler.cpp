// The class CLSNhandler.

class type_info;
#pragma implementation "CLSNhandler"

#include "ai/homing.h"
#include "characters/character.h"
#include "collision/clsn.h"
#include "math_asm.h"
#include "models/model.h"
#include "objects/object.h"
#include "objects/object_search.h"
#include "objects/object_table.h"
#include "physics/physics.h"
#include "player/mml_misc.h"
#include "player_craft/gun_handler.h"
#include "string.h"
#include "system/array.h"
#include "system/array_code.h"
#include "tiles/tile_map.h"

template void Array<unsigned int>::RS_clear();

// For one move.
enum {
    MOST_HITS = 4, // so many things it keeps that it has hit at the same place
    MOST_TRIES = 4 // of so many pieces its way can be
};

// Gives the velocity of what was hit. It counts as 0 for the landscape and for objects that others can stand on.
Vec3 RS_hitsGetSurfaceVelocity(const Array<GroundHit> *hits, int index)
{
    Vec3 velocity;
    Transform *transform;

    if (hits->RS_get(index).kind != HIT_KIND_OBJECT || hits->RS_get(index).object_handle == NO_HANDLE || !(transform = RS_objectGetTransform(hits->RS_get(index).object_handle))
        || dynamic_cast<StandOnBase *>(RS_handleResolve(hits->RS_get(index).object_handle)))
        velocity.RS_clear();
    else
        velocity = transform->velocity;
    return velocity;
}

// How fast it comes out of what it has hit; below 0 while it still moves into it.
inline float RS_getHitSpeed(const Array<GroundHit> *hits, const Vec3 &velocity, int index)
{
    Vec3 surface_velocity = RS_hitsGetSurfaceVelocity(hits, index);
    Vec3 relative;

    relative.RS_setDifference(velocity, surface_velocity);
    return hits->RS_get(index).normal_2.RS_dot(relative);
}

// Lets something bounce off what it has hit. Both can move: only the difference of their velocities counts. Along the surface it gets faster the way that it
// slides already, by friction times what it bounces with.
void RS_hitsBounceVelocity(const Array<GroundHit> *hits, Vec3 *velocity, int index, float restitution, float friction)
{
    Vec3 normal = hits->RS_get(index).normal_2;
    float speed = RS_getHitSpeed(hits, *velocity, index);
    float strength = -speed * (restitution + 1.0f);
    Vec3 slide;

    slide.RS_setDifference(*velocity, RS_hitsGetSurfaceVelocity(hits, index));
    velocity->RS_addScaled(normal, strength);
    if (!RS_isNear(slide, zero_vector)) {
        Vec3 change;
        Vec3 along;

        RS_vec3Cross(&along, &normal, &slide);
        RS_vec3Cross(&along, &along, &normal);
        RS_vec3Normalize(&along);
        change.RS_setScaled(along, strength * friction);
        velocity->RS_add(change);
    }
}

CLSNhandler::CLSNhandler(int shape_count) : shapes(shape_count), hits(MOST_HITS), hit_types(1), hidden_handles(1), hidden_object_types(1)
{
    shape.RS_reset();
    object_handle = NO_HANDLE;
    model_balls = 0;
    tries_whole_ball = 1;
    avoids_being_inside = 1;
    restitution = 0.0f;
    friction = 0.0f;
    model_ball_scale = 1.0f;
    radius_scale = 1.0f;
}

// Takes over the shape of an object's model: the balls that the model has for this, or one of half its size if there are none.
void CLSNhandler::RS_setObject(int new_handle)
{
    object_handle = new_handle;
    int model = RS_handleResolve(new_handle)->model_handle;

    shape.RS_reset();
    model_balls = new ModelBalls(model, SHAPE_COLLISIONSPHERES);
    if (!model_balls->count) {
        delete model_balls;
        model_balls = 0;

        ClsnShape ball;
        Sphere sphere;

        RS_modelInstanceGetLocalSphere(model, &sphere);
        ball.RS_setAtPlace(sphere.center, sphere.radius * 0.5f);
        shapes.RS_add(ball);
    } else {
        shapes.RS_resize(model_balls->count, 1);
        for (int i = 0; i < model_balls->count; i++) {
            ClsnShape ball;

            ball.RS_setModelBall(i);
            shapes.RS_add(ball);
        }
    }
}

// Works out where a shape is if its object is at matrix. Returns its radius.
float CLSNhandler::RS_getShapePlace(Vec3 *center, const ClsnShape *shape, Matrix34 matrix)
{
    CHECK(this);
    CHECK(center);
    CHECK(shape);
    CHECK(matrix);
    WObject *object = RS_handleResolve(object_handle);
    Sphere sphere;

    switch (shape->kind) {
    case CLSN_SHAPE_MODEL:
        RS_modelInstanceGetLocalSphere(object->model_handle, &sphere);
        PSMTXMultVec(center, matrix, &sphere.center);
        sphere.radius *= model_ball_scale;
        break;
    case CLSN_SHAPE_NODE: {
        Matrix34 node_matrix;

        RS_modelInstanceGetPartMatrix(node_matrix, object->model_handle, matrix, shape->node);
        center->RS_set(node_matrix[0][3], node_matrix[1][3], node_matrix[2][3]);
        sphere.radius = shape->radius;
        break;
    }
    case CLSN_SHAPE_PLACE:
        PSMTXMultVec(center, matrix, &shape->local_center);
        sphere.radius = shape->radius;
        break;
    case CLSN_SHAPE_MODEL_BALL:
        model_balls->RS_getBall(&sphere, shape->ball, matrix);
        *center = sphere.center;
        break;
    }
    sphere.radius *= radius_scale;
    return sphere.radius;
}

// Puts all shapes of a handler to where they are if its object has this place and rotation.
void CLSNhandler::RS_placeShapesAt(const Vec3 *position, const Quaternion *rotation)
{
    CHECK(this);
    CHECK(object_handle != NO_HANDLE);
    CHECK(position);
    CHECK(rotation);
    Matrix34 matrix;

    PSMTXQuat(matrix, rotation);
    RS_setPositionByRows(matrix, *position);
    RS_placeShapes(matrix);
}

// Lists the objects that it goes through: those that it was told, and all of certain types. There is only room for MOST_HIDDEN_HANDLES,
// which the first part does not check.
void CLSNhandler::RS_listHiddenObjects()
{
    clsn_hidden_handle_count = 0;
    for (unsigned int i = 0; i < hidden_handles.RS_getCount(); i++) {
        clsn_hidden_handles[i] = hidden_handles.RS_get(i);
        clsn_hidden_handle_count++;
    }

    for (unsigned int i = 0; i < hidden_object_types.RS_getCount(); i++) {
        ObjectIterator iterator;
        int handle = RS_objectIterFirst(hidden_object_types.RS_get(i), &iterator);
        while (handle != NO_HANDLE && clsn_hidden_handle_count < MOST_HIDDEN_HANDLES) {
            clsn_hidden_handles[clsn_hidden_handle_count++] = handle;
            handle = RS_objectIterNext(&iterator);
        }
        if (clsn_hidden_handle_count >= MOST_HIDDEN_HANDLES - 1)
            break;
    }
}

// Finds the first thing that any of the shapes runs into on a way. If the handler wants it (tries_whole_ball), the ball around everything is tried first.
int CLSNhandler::RS_sweepShapes(Matrix34 start, const Vec3 *way, GroundHit *hit, int *is_inside, int *first_shape)
{
    if (first_shape)
        *first_shape = -1;
    if (is_inside)
        *is_inside = 0;
    if (RS_isNear(*way, zero_vector, 0.0001f))
        return 0;

    int has_hit = 0;

    if (start)
        RS_placeShapes(start);

    // UNUSED: the direction back, and the place of each shape, are never read.
    Vec3 back = *way;
    RS_vec3Normalize(&back);
    back.RS_setNegative(back);
    Vec3 center;
    center.RS_set(0.0f, 0.0f, 0.0f);

    if (tries_whole_ball && shapes.RS_getCount() > 1 && !RS_sweepShape(&shape, way, hit))
        return 0;

    float closest = 1.0f;
    int inside = 0;
    GroundHit first;
    GroundHit other;

    for (unsigned int i = 0; i < shapes.RS_getCount(); i++) {
        center = shapes[i].world_center;
        &shapes[i]; // UNUSED
        if (RS_sweepShape(&shapes[i], way, hit) && hit->fraction <= closest) {
            first = *hit;
            closest = hit->fraction;
            if (first_shape)
                *first_shape = i;
            has_hit = 1;
        }
    }
    if (has_hit) {
        first.fraction -= 0.02f;
        first.fraction = RS_clamp(first.fraction, 0.0f, 1.0f);
    }
    // UNUSED: nothing sets inside or other before this.
    if (inside) {
        if (!has_hit) {
            first = other;
            first.fraction = closest = 0.0f;
            has_hit = 1;
        }
    }
    if (has_hit) {
        *hit = first;
        inside = RS_hitStartsInside(hit);
    }
    if (is_inside)
        *is_inside = inside;
    return has_hit;
}

inline int RS_isFinite(const GroundHit &hit)
{
    if (!RS_vec3IsValid(&hit.position) || !RS_vec3IsValid(&hit.normal_2) || RS_floatIsInvalid(hit.fraction))
        return 0;
    return 1;
}

inline const Vec3 *RS_getVelocityFromHit(Vec3 &result, const Vec3 &velocity, const GroundHit &hit)
{
    Transform *transform;

    result = velocity;
    if (hit.kind == HIT_KIND_OBJECT && hit.object_handle != NO_HANDLE && (transform = RS_objectGetTransform(hit.object_handle)))
        result.RS_subtract(transform->velocity);
    return &result;
}

inline int RS_addHit(Array<GroundHit> *hits, const GroundHit &hit)
{
    if (hits->RS_getCount() >= MOST_HITS)
        return 0;
    hits->RS_add(hit);
    return 1;
}

// Whether it would move into one of the things that it has hit, except for one of them.
inline int RS_movesIntoHit(const Array<GroundHit> *hits, const Vec3 &velocity, int except)
{
    for (int i = 0; i < hits->RS_getCount(); i++)
        if (i != except && hits->RS_get(i).normal_2.RS_dot(velocity) <= 0.0f)
            return 1;
    return 0;
}

// Moves something for so many seconds. When it hits something it goes on along that with what is left of its velocity, in up to MOST_TRIES pieces. Returns
// whether it has hit anything. asks: whether its handler decides what it goes through and what it does when it can't go on.
int CLSNhandler::RS_moveFromMatrix(Matrix34 start, const Vec3 *velocity, float seconds, Vec3 *new_position, Vec3 *new_velocity, int asks)
{
    hits.RS_clear();
    *new_velocity = *velocity;
    if (RS_isNear(RS_vec3Length(new_velocity), 0.0f, 0.0001f))
        new_velocity->RS_clear();

    float time_left = seconds;
    Matrix34 matrix;
    Vec3 old_place;
    Vec3 place;
    Vec3 way;
    Vec3 last_velocity;
    Vec3 first_velocity;
    GroundHit hit;
    Vec3 difference;
    Vec3 candidate;
    Vec3 edge; // where two surfaces meet; the end uses it for another difference
    int shape_index;
    int is_inside;

    if (start)
        memcpy(matrix, start, sizeof(matrix));
    else
        Mtx43ToMtxScaled(&RS_handleResolve(object_handle)->transform, matrix);
    RS_mtxGetPosition(&place, matrix);

    int has_hit = 0;

    old_place = place;
    last_velocity = *new_velocity;
    first_velocity = *new_velocity;
    if (avoids_being_inside && RS_isInside(matrix, &place, 0, &hit, &shape_index)) {
        float distance = 0.1f;

        if (shape_index != -1) {
            const Vec3 &surface = hit.position_2;

            difference.RS_setDifference(shapes[shape_index].world_center, surface);
            distance += RS_length(difference);
        }
        RS_moveInDirection(matrix, &hit.normal_2, distance, &place, 0);
    }

    int is_stopped = 0;

    for (unsigned int tries = 0; tries < MOST_TRIES; tries++) {
        way.RS_setScaled(*new_velocity, time_left);
        is_inside = 0;
        if (RS_isNear(RS_vec3Length(&way), 0.0f, 0.0001f))
            way.RS_clear();
        RS_setPositionByRows(matrix, place);
        if (!RS_sweepShapes(matrix, &way, &hit, &is_inside, &shape_index)) {
            place.RS_add(way);
            break;
        }
        has_hit = 1;
        if (!RS_isFinite(hit) && RS_onBadHit(new_velocity, &hit)) {
            is_stopped = 1;
            break;
        }
        if (asks) {
            if (!RS_onHit(RS_getVelocityFromHit(difference, *new_velocity, hit), &hit, 0)) {
                RS_passesThroughHit(&hit, 1);
                continue;
            }
        }
        if (hit.fraction > 0.0f) {
            hits.RS_clear();
            way.RS_scale(RS_vec3Normalize(&way) * hit.fraction - 0.01f);
            candidate.RS_setSum(place, way);
            if (!avoids_being_inside || !RS_isInside(matrix, &candidate, &way, 0, 0))
                place = candidate;
            last_velocity = *new_velocity;
        }
        if (!RS_addHit(&hits, hit)) {
            new_velocity->RS_clear();
            is_stopped = 1;
            break;
        }
        time_left -= time_left * hit.fraction;

        int i;

        for (i = 0; i < hits.RS_getCount(); i++) {
            candidate = last_velocity;
            if (hits.RS_get(i).normal_2.RS_dot(candidate) <= 0.0f)
                RS_hitsBounceVelocity(&hits, &candidate, i, restitution, friction);
            if (RS_movesIntoHit(&hits, candidate, i))
                break;
        }
        if (i == hits.RS_getCount()) {
            last_velocity = *new_velocity = candidate;
        } else {
            if (hits.RS_getCount() != 2 && RS_onStuck(new_velocity, &hit)) {
                is_stopped = 1;
                break;
            }

            const Vec3 &normal = hits.RS_get(0).normal_2;
            const Vec3 &other_normal = hits.RS_get(1).normal_2;

            RS_vec3Cross(&edge, &normal, &other_normal);
            new_velocity->RS_setScaled(edge, edge.RS_dot(*new_velocity));
        }
        if (new_velocity->RS_dot(first_velocity) < 0.0f && RS_onTurnBack(new_velocity, &hit)) {
            is_stopped = 1;
            break;
        }
    }

    if (new_position) {
        if (!is_stopped)
            *new_position = place;
        else
            *new_position = old_place;
        candidate = *new_position;

        if (avoids_being_inside && RS_isInside(matrix, &candidate, new_velocity, &hit, &shape_index)) {
            float distance = 0.01f;

            if (shape_index != -1) {
                const Vec3 &surface = hit.position_2;

                edge.RS_setDifference(shapes[shape_index].world_center, surface);
                distance += RS_length(edge);
            }
            RS_moveInDirection(matrix, &hit.normal_2, distance, new_position, 0);
        }
    }
    return has_hit;
}

// Turns something from one rotation to another if there is room for its shapes. angle, step and limit are half of what it turns by. It tries 20 degrees at
// first, then twice as many while nothing is in the way and half as many when something is, but only three times. Returns whether anything was in the way.
// BUG: three tries are too few to find how far it can turn, so it never stops on the way: when something is in the way it does not turn at all, but it
// does turn all the way if only the try for the whole turn has hit it. If there was room each time it turns all the way, too, although only 80 degrees
// were tried.
int CLSNhandler::RS_turn(const Vec3 *position, const Quaternion *from, const Quaternion *to, Quaternion *result)
{
    float angle = RS_abs(RS_toDegrees(RS_acos(from->w * to->w + from->vector.RS_dot(to->vector))));
    float step = RS_minPlain(angle, 10.0f);

    RS_placeShapesAt(position, from);

    float limit = angle;
    *result = *to;
    Quaternion rotation = *to;
    unsigned int tries = 0;
    int has_hit = 0;

    while (step <= limit && step > 0.1f) {
        float part = step / angle;

        if (part > 1.0f)
            part = 1.0f;
        if (RS_isNear(part, 0.0f, 0.001f) || tries > 2) {
            rotation = *from;
            break;
        }
        RS_quatSlerp(&rotation, from, to, part);

        int is_blocked = 0;
        Matrix34 matrix;
        Vec3 center;
        Vec3 way;
        GroundHit hit; // BUG: it is read below even if there are no shapes

        PSMTXQuat(matrix, &rotation);
        RS_setPosition(matrix, *position);
        for (unsigned int i = 0; i < shapes.RS_getCount(); i++) {
            RS_getShapePlace(&center, &shapes[i], matrix);
            way.RS_setDifference(shapes[i].world_center, center);
            if (RS_sweepShape(&shapes[i], &way, &hit)) {
                is_blocked = 1;
                break;
            }
        }
        if (RS_isHitInside(hit)) {
            rotation = *from;
            has_hit = 1;
            break;
        }
        if (is_blocked) {
            limit = step;
            has_hit = 1;
            step *= 0.5f;
        } else if (step < limit) {
            step += step;
            if (step > limit)
                step = limit;
        } else {
            step += step;
        }
        tries++;
        if (part == 1.0f)
            break;
    }
    if (has_hit) {
        if (tries <= 1)
            *result = *from;
        else
            *result = rotation;
    }
    return has_hit;
}

// Moves the object for so many seconds with its own velocity and turns it to target_rotation, if that isn't 0 and there is room. Where it is then goes
// to result, or to the object itself if that is 0, but only if something was in the way. Returns whether there was.
// BUG: the velocity that goes there is the old one.
int CLSNhandler::RS_moveObject(float seconds, const Quaternion *target_rotation, Transform *result)
{
    if (!RS_handleResolve(object_handle))
        return 0;

    Transform start = RS_handleResolve(object_handle)->transform;
    Transform end = start;
    Matrix34 matrix;

    Mtx43ToMtxScaled(&start, matrix);
    Vec3 velocity = start.velocity;
    int is_stopped = RS_moveFromMatrix(matrix, &velocity, seconds, &end.position, &velocity, 1);
    int is_held = 0;

    if (target_rotation) {
        Quaternion rotation;
        Quaternion new_rotation;

        RS_quatFromMtx(&rotation, matrix);
        is_held = RS_turn(&end.position, &rotation, target_rotation, &new_rotation);
        if (is_held) {
            Matrix34 new_matrix;

            PSMTXQuat(new_matrix, &new_rotation);
            RS_transformSetAxes(&end, new_matrix);
        }
    }
    if (is_stopped || is_held) {
        if (result)
            *result = end;
        else
            RS_handleResolve(object_handle)->RS_setTransform(&end);
    }
    return is_stopped || is_held;
}

// Works out where the object is after so many seconds with its own velocity, and to where it gets when it turns to target_rotation, if that isn't 0. Only what
// was changed by something in the way goes into the other parameters, which can be 0. Returns whether there was anything.
// BUG: new_velocity gets the old velocity.
int CLSNhandler::RS_testObjectMove(float seconds, const Quaternion *target_rotation, Vec3 *new_position, Quaternion *new_rotation, Vec3 *new_velocity)
{
    if (!RS_handleResolve(object_handle))
        return 0;

    Transform start = RS_handleResolve(object_handle)->transform;
    Transform end = start;
    Matrix34 matrix;

    Mtx43ToMtxScaled(&start, matrix);
    Vec3 velocity = start.velocity;
    int is_stopped = RS_moveFromMatrix(matrix, &velocity, seconds, &end.position, &velocity, 1);

    if (is_stopped) {
        if (new_position)
            *new_position = end.position;
        if (new_velocity)
            *new_velocity = end.velocity;
    }
    int is_held = 0;

    if (target_rotation) {
        Quaternion rotation;
        Quaternion turned;

        RS_quatFromMtx(&rotation, matrix);
        is_held = RS_turn(&end.position, &rotation, target_rotation, &turned);
        if (is_held && new_rotation)
            *new_rotation = turned;
    }
    return is_stopped || is_held;
}

// Moves something on a way until it hits anything. Returns how far it gets, from 0 to 1.
float CLSNhandler::RS_moveUntilHit(const Transform *start, const Vec3 *way, Vec3 *new_position, GroundHit *hit)
{
    RS_listHitTypes();
    RS_listHiddenObjects();
    RS_updateFlags();
    if (new_position)
        *new_position = start->position;
    if (RS_isNear(*way, zero_vector))
        return 1.0f;

    Matrix34 matrix;
    GroundHit first;

    Mtx43ToMtxScaled(start, matrix);
    if (!RS_sweepShapes(matrix, way, &first, 0, 0)) {
        if (new_position)
            new_position->RS_setSum(start->position, *way);
        return 1.0f;
    }
    if (new_position)
        new_position->RS_setAlong(start->position, *way, first.fraction);
    if (hit)
        *hit = first;
    return first.fraction;
}

// Moves something from its place in a direction for that distance, or until there is no more room. Returns how much of the distance it was, from 0 to 1; with
// bounces it is how much of its speed is left.
float CLSNhandler::RS_moveInDirection(Matrix34 start, const Vec3 *direction, float distance, Vec3 *new_position, int bounces)
{
    Vec3 way = *direction;

    if (!RS_isNear(way.RS_dot(way), 1.0f, 0.0002f)) {
        if (RS_isNear(way, zero_vector))
            return 1.0f;
        RS_vec3Normalize(&way);
    }
    if (start) {
        RS_listHitTypes();
        RS_listHiddenObjects();
        RS_updateFlags();
    }

    Vec3 place;

    RS_mtxGetPosition(&place, start);
    *new_position = place;
    if (RS_isNearZero(distance))
        return 1.0f;

    GroundHit hit;
    Vec3 velocity;

    velocity.RS_setScaled(way, distance);
    float nothing = 0.0f;
    float part = 0.0f;
    if (bounces) {
        RS_moveFromMatrix(start, &velocity, 1.0f, new_position, &velocity, 0);
        part = RS_clamp(RS_vec3Length(&velocity) / distance, 0.0f, 1.0f);
    } else {
        int is_inside = 0;

        if (!RS_sweepShapes(start, &velocity, &hit, &is_inside, 0)) {
            new_position->RS_add(velocity);
            return 1.0f;
        }
        if (!is_inside) {
            part = hit.fraction - 0.01f;
            part = RS_clamp(part, nothing, 1.0f);
            new_position->RS_addScaled(velocity, part);
            if (RS_isInside(start, new_position, &way, 0, 0)) {
                part = nothing;
                *new_position = place;
            }
        }
    }
    return part;
}

// Looks ahead for so many seconds, in steps, if something goes on with this acceleration and drag. Returns when it hits anything: from 0 for now to 1 for after
// that time; hit then gets the place where it is. It is also 0 if it does not move at all, or not forward. Only the ball around its whole shape counts.
float CLSNhandler::RS_getTimeToHit(const Transform *start, const Vec3 *acceleration, float drag, float seconds, GroundHit *hit, float step)
{
    if (RS_isNear(*acceleration, zero_vector) && RS_isNear(start->velocity, zero_vector))
        return 0.0f;

    Vec3 direction = start->velocity;

    RS_vec3Normalize(&direction);
    if (direction.RS_dot(start->rotation[2]) <= 0.5f)
        return 0.0f;

    float length;
    GroundHit own_hit;
    GroundHit *found;

    if (!hit)
        found = &own_hit;
    else
        found = hit;

    float drag_per_step = drag * step;
    float time = 0.0f;
    Vec3 velocity = start->velocity;
    Vec3 place = start->position;
    float radius = shape.radius;

    while (time <= seconds) {
        Vec3 way;
        Vec3 change;

        velocity.RS_addScaled(*acceleration, step);
        change.RS_setScaled(velocity, drag_per_step);
        velocity.RS_add(change);
        way.RS_setScaled(velocity, step);
        if (RS_isNear(way, zero_vector))
            break;

        length = RS_vec3Normalize(&way);

        if (RS_sweepBall(place, radius, way, length, found)) {
            RS_hitRoundToZero(found);
            return RS_clamp((step * found->fraction + time) / seconds, 0.0f, 1.0f);
        }
        time += step;
        place.RS_addScaled(way, length);
    }
    found->RS_setPlace(place);
    return 1.0f;
}

// Whether something is inside anything if it is at a place. Without a direction, it looks forward.
int CLSNhandler::RS_isInside(Matrix34 start, const Vec3 *place, const Vec3 *direction, GroundHit *hit, int *first_shape)
{
    Matrix34 matrix;
    GroundHit first;
    Vec3 way;

    memcpy(matrix, start, sizeof(matrix));
    RS_setPositionByRows(matrix, *place);
    if (direction && !RS_isNear(*direction, zero_vector)) {
        way = *direction;
        RS_vec3Normalize(&way);
    } else {
        RS_mtxGetColumn(&way, 2, matrix);
        if (RS_isNear(way, zero_vector))
            way = z_vector;
    }

    int old_flags = flags;
    int is_inside = 0;

    flags |= RAY_STARTS_INSIDE;
    if (!RS_sweepShapes(matrix, &way, &first, &is_inside, first_shape)) {
        flags = old_flags;
        return 0;
    }
    flags = old_flags;
    if (!is_inside)
        return 0;
    if (hit)
        *hit = first;
    return is_inside;
}

// Tries places on a line until there is one with room, more of them near its start than near its end.
int CLSNhandler::RS_findRoomOnLine(float nearest, float farthest, Matrix34 start, const Vec3 *place, const Vec3 *direction, unsigned int count,
                                   Vec3 *new_position)
{
    float step = 1.0f / (count - 1);
    float progress = 0.0f;
    Vec3 way;
    Vec3 try_place;
    Matrix34 matrix;
    GroundHit hit;
    int is_inside;

    memcpy(matrix, start, sizeof(matrix));
    float part = 0.0f;
    is_inside = 0;
    for (unsigned int i = 0; i < count; i++) {
        part = RS_clamp(progress, 0.0f, 1.0f);

        part *= part;
        way.RS_setScaled(*direction, RS_lerp(nearest, farthest, part));
        try_place.RS_setSum(*place, way);
        RS_setPosition(matrix, try_place);
        if (!RS_sweepShapes(matrix, direction, &hit, &is_inside, 0)) {
            *new_position = try_place;
            return 1;
        }
        progress += step;
    }
    return 0;
}

// Looks for a place with room around another one: behind it, to both sides, and above it.
int CLSNhandler::RS_findRoomAround(Matrix34 start, const Vec3 *place, Vec3 *new_position)
{
    Transform transform;

    *new_position = *place;
    RS_transformFromMtxWithSpeed(&transform, start);

    Vec3 direction = transform.rotation[2];

    direction.RS_setNegative(transform.rotation[2]);
    if (RS_findRoomOnLine(0.01f, 1.0f, start, place, &direction, 5, new_position))
        return 1;
    // BUG: the same direction again
    direction.RS_setNegative(transform.rotation[2]);
    if (RS_findRoomOnLine(0.01f, 1.0f, start, place, &direction, 5, new_position))
        return 1;
    direction = transform.rotation[0];
    if (RS_findRoomOnLine(0.01f, 1.0f, start, place, &direction, 5, new_position))
        return 1;
    direction.RS_setNegative(transform.rotation[0]);
    if (RS_findRoomOnLine(0.01f, 1.0f, start, place, &direction, 5, new_position))
        return 1;
    direction = transform.rotation[1];
    if (RS_findRoomOnLine(0.01f, 0.5f, start, place, &direction, 5, new_position))
        return 1;
    return 0;
}

void CLSNhandler::RS_updateFlags()
{
}

// It does not go through anything that it hits.
int CLSNhandler::RS_onHit(const Vec3 *velocity, const GroundHit *hit, int is_stuck)
{
    return 1;
}

// Whether an object is among what was hit.
int RS_hitsContainObject(const Array<GroundHit> *hits, int object_handle)
{
    if (!hits->RS_getCount())
        return 0;
    for (unsigned int i = 0; i < hits->RS_getCount(); i++) {
        if (hits->RS_get(i).kind == HIT_KIND_OBJECT && hits->RS_get(i).object_handle == object_handle)
            return 1;
    }
    return 0;
}

// Destructor of what an object collides with: also frees the balls that it has for its model.
CLSNhandler::~CLSNhandler()
{
    delete model_balls;
}

void CLSNhandler::RS_init()
{
}

// Adds a ball around each of these nodes of the object's model to the shape. The list ends with node -1.
void CLSNhandler::RS_addNodeBalls(const ClsnNode *nodes)
{
    for (int i = 0; nodes[i].node != -1; i++) {
        ClsnShape ball;
        ball.RS_setAtNode(nodes[i].node, nodes[i].radius);
        shapes.RS_add(ball);
    }
}

// Makes the shape out of balls that don't move with the object's model.
void CLSNhandler::RS_setBalls(const Sphere &first, const Sphere *others, unsigned int other_count)
{
    shape.RS_setAtPlace(first.center, first.radius);
    for (unsigned int i = 0; i < other_count; i++) {
        ClsnShape ball;
        ball.RS_setAtPlace(others[i].center, others[i].radius);
        shapes.RS_add(ball);
    }
}

// Lists the types of objects that it can hit. The search skips the objects that have none of these types (RS_collideNodeObjects).
void CLSNhandler::RS_listHitTypes()
{
    clsn_hit_type_count = 0;
    for (unsigned int i = 0; i < hit_types.RS_getCount(); i++) {
        clsn_hit_types[i] = hit_types.RS_get(i);
        clsn_hit_type_count++;
    }
}

// Whether what it has hit does not stop it: a rocket, or something that is destroyed and has no wreck. The next search does not find the latter
// any more. hides_any: any object is like that.
int CLSNhandler::RS_passesThroughHit(const GroundHit *hit, int hides_any)
{
    if (hit->kind == HIT_KIND_OBJECT) {
        if (hit->object_handle == NO_HANDLE)
            return 0;
        R3Object *object = RS_handleToObject(hit->object_handle);
        if (!object)
            return 0;
        if (RS_objectHasType(object, GRP_ROCKETS))
            return 1;
        if (hides_any || (!(object->object_flags & OBJECT_HAS_DESTROYED_MODEL) && !object->health)) {
            if (clsn_hidden_handle_count < MOST_HIDDEN_HANDLES - 1) {
                clsn_hidden_handles[clsn_hidden_handle_count++] = hit->object_handle;
                return 1;
            }
        }
    }
    return 0;
}

// Lets it go through an object until the lists are made again. Returns 0 if there is no room for it.
int CLSNhandler::RS_ignoreObject(int handle)
{
    if (clsn_hidden_handle_count < MOST_HIDDEN_HANDLES - 1) {
        clsn_hidden_handles[clsn_hidden_handle_count++] = handle;
        return 1;
    }
    return 0;
}

// Lists the types of objects that a handler can hit and the objects that it goes through, before it looks for something.
void CLSNhandler::RS_prepareSearch()
{
    RS_listHitTypes();
    RS_listHiddenObjects();
    RS_updateFlags();
}

// Finds the first thing on a way that stops the object. What doesn't is left out in the next search, but it looks only three times.
int CLSNhandler::RS_sweepBall(const Vec3 &start, float radius, const Vec3 &direction, float length, GroundHit *hit)
{
    int has_hit = 0;
    const int *types = 0;
    if (clsn_hit_type_count)
        types = clsn_hit_types;
    const int *handles = 0;
    if (clsn_hidden_handle_count)
        handles = clsn_hidden_handles;

    for (unsigned int i = 0; i < 3; i++) {
        if (RS_collideSweepRef(start, direction, length, radius, flags, hit, types, clsn_hit_type_count, handles, clsn_hidden_handle_count)) {
            if (!RS_passesThroughHit(hit, 0)) {
                has_hit = 1;
                RS_hitRoundToZero(hit);
                break;
            }
        } else {
            break;
        }
    }
    return has_hit;
}

// Finds the first thing that a shape runs into on a way, also if it is 0.01 behind the end of it.
int CLSNhandler::RS_sweepShape(const ClsnShape *shape, const Vec3 *way, GroundHit *hit)
{
    int has_hit;
    if (!RS_isNear(*way, zero_vector, 0.0001f)) {
        Vec3 direction = *way;
        float length = RS_vec3Normalize(&direction);
        has_hit = RS_sweepBall(shape->world_center, shape->radius, direction, length + 0.01f, hit);
    } else {
        has_hit = 0;
    }
    return has_hit;
}

// Whether something that was hit is an object, and not the landscape.
int RS_hitIsObject(const GroundHit *hit)
{
    if (hit->kind == HIT_KIND_OBJECT && hit->object_handle != hit_source.landscape_handle)
        return 1;
    return 0;
}

// RS_sweepShapes for something that has a place and a rotation.
int CLSNhandler::RS_sweepShapesFromPlace(const Vec3 *position, const Quaternion *rotation, const Vec3 *way, GroundHit *hit)
{
    Matrix34 start;
    PSMTXQuat(start, rotation);
    RS_setPositionByRows(start, *position);
    return RS_sweepShapes(start, way, hit, 0, 0);
}

int CLSNhandler::clsn_unk_78()
{
    return 0;
}

// Moves something that has a place and a rotation for so many seconds.
int CLSNhandler::RS_moveFromPlace(const Vec3 *position, const Quaternion *rotation, const Vec3 *velocity, float seconds, Vec3 *new_position,
                                  Vec3 *new_velocity)
{
    Matrix34 start;
    PSMTXQuat(start, rotation);
    RS_setPositionByRows(start, *position);
    return RS_moveFromMatrix(start, velocity, seconds, new_position, new_velocity, 1);
}

// Moves something from its place for so many seconds; gives where it is then and its new velocity.
int CLSNhandler::RS_move(const Transform *start, const Vec3 *velocity, float seconds, Vec3 *new_position, Vec3 *new_velocity)
{
    Matrix34 matrix;
    Mtx43ToMtxScaled(start, matrix);
    return RS_moveFromMatrix(matrix, velocity, seconds, new_position, new_velocity, 1);
}

// Moves and turns something for so many seconds. Its velocity and the rotation that it turns to are changed if something is in the way.
int CLSNhandler::RS_moveAndTurn(const Vec3 *position, const Quaternion *rotation, Vec3 *velocity, Quaternion *target_rotation, Vec3 *new_position,
                                float seconds)
{
    Vec3 new_velocity = *velocity;
    Vec3 place;
    Quaternion new_rotation = *target_rotation;

    int is_stopped = RS_moveFromPlace(position, rotation, velocity, seconds, &place, &new_velocity);
    int is_held = RS_turn(&place, rotation, target_rotation, &new_rotation);

    *velocity = new_velocity;
    *target_rotation = new_rotation;
    *new_position = place;
    return is_stopped || is_held;
}

// It is between more than two things and can't go on: stops it, and RS_onHit gets to know that it is stuck.
int CLSNhandler::RS_onStuck(Vec3 *velocity, const GroundHit *hit)
{
    velocity->RS_clear();
    RS_onHit(velocity, hit, 1);
    return 1;
}

// It would have to turn back: stops it, too.
int CLSNhandler::RS_onTurnBack(Vec3 *velocity, const GroundHit *hit)
{
    velocity->RS_clear();
    RS_onHit(velocity, hit, 1);
    return 1;
}

// The numbers of a hit make no sense, because one of them is infinite or not a number: stops it, too.
int CLSNhandler::RS_onBadHit(Vec3 *velocity, const GroundHit *hit)
{
    velocity->RS_clear();
    RS_onHit(velocity, hit, 1);
    return 1;
}

