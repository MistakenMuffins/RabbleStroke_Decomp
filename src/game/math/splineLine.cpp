#include "globals.h"
#include "level_data/level_data.h"
#include "level_data/level_objects.h"
#include "math/line_curve.h"
#include "math/path_line.h"

#define SOFT_PART 0.8f // of the greatest lean: that much before it the lean starts to grow more slowly

// The same as RS_getCurvePlace and RS_getCurveWay.
#define SET_CURVE_PLACE(result, a, b, c, d, time, value) \
    { \
        float cubic = 3.0f * b - a - 3.0f * c + d; \
        float square = 3.0f * a - 6.0f * b + 3.0f * c; \
        value = time * cubic; \
        square += value * 6.0f; \
        float start = a + 4.0f * b + c; \
        float linear = -3.0f * a + 3.0f * c; \
        value = time * square; \
        result = time * (value * 6.0f + linear) + start * LINE_SIXTH; \
    }

#define SET_CURVE_WAY(result, a, b, c, d, time, value) \
    { \
        float cubic = (3.0f * b - a - 3.0f * c + d) * 3.0f; \
        float square = 3.0f * a - 6.0f * b + 3.0f * c; \
        float linear = -3.0f * a + 3.0f * c; \
        value = time * cubic; \
        result = 2.0f * time * (value * 3.0f + square) + linear * LINE_SIXTH; \
    }

// Puts a place at a distance along its line and works out what an object there needs: position, direction, speed and how far it leans into the turn. The lean follows
// from the part of the acceleration that goes to the side.
void RS_linePlaceSetDistance(LinePlace *place, float distance, float speed)
{
    Vec3 way;
    Vec3 axis;
    Vec3 velocity;
    Vec3 acceleration;

    place->part = RS_linePlaceFindPart(place, distance);
    distance = RS_linePlaceGetPartTime(place, distance) * LINE_SIXTH;
    float value;
    const Vec3 *points = &place->points[place->part];
    SET_CURVE_PLACE(place->position.u.values[0], points[0].u.values[0], points[1].u.values[0], points[2].u.values[0],
                    points[3].u.values[0], distance, value);
    SET_CURVE_PLACE(place->position.u.values[1], points[0].u.values[1], points[1].u.values[1], points[2].u.values[1],
                    points[3].u.values[1], distance, value);
    SET_CURVE_PLACE(place->position.u.values[2], points[0].u.values[2], points[1].u.values[2], points[2].u.values[2],
                    points[3].u.values[2], distance, value);
    SET_CURVE_WAY(way.u.values[0], points[0].u.values[0], points[1].u.values[0], points[2].u.values[0], points[3].u.values[0], distance, value);
    SET_CURVE_WAY(way.u.values[1], points[0].u.values[1], points[1].u.values[1], points[2].u.values[1], points[3].u.values[1], distance, value);
    SET_CURVE_WAY(way.u.values[2], points[0].u.values[2], points[1].u.values[2], points[2].u.values[2], points[3].u.values[2], distance, value);
    place->forward.RS_setScaled(way, 1.0f / RS_vec3Length(&way));

    velocity.RS_setScaled(place->forward, speed);
    acceleration.RS_setDifference(velocity, place->velocity);
    if (frame_seconds > 0.0f)
        acceleration.RS_scale(1.0f / frame_seconds);

    float lean = place->lean_factor * (place->forward.u.values[0] * acceleration.u.values[2] - place->forward.u.values[2] * acceleration.u.values[0]);

    // Keep it between the two limits without an edge: near them it follows a parabola.
    float max_lean = place->max_lean;
    float soft = max_lean * SOFT_PART;
    if (lean > max_lean - soft) {
        float end = max_lean + soft;
        if (lean >= end) {
            lean = max_lean;
        } else {
            distance = lean - end; // how far from the parabola's end
            lean = -0.25f / soft * distance * distance + max_lean;
        }
    } else if (lean < -max_lean + soft) {
        if (lean <= -max_lean - soft) {
            lean = -max_lean;
        } else {
            distance = -lean - (max_lean + soft);
            lean = 0.25f / soft * distance * distance - max_lean;
        }
    }

    float change = lean - place->lean;
    float max_change = 0.034906585f; // 2 degrees per frame
    if (change > max_change)
        lean = place->lean + max_change;
    else if (change < -max_change)
        lean = place->lean - max_change;
    place->velocity = velocity;
    place->lean = lean;

    // The level direction to the right, turned around the line by the lean.
    axis = place->forward;
    float sine = sinf(lean);
    float cosine = cosf(lean);
    float x = axis.u.values[0];
    float y = axis.u.values[1];
    float z = axis.u.values[2];
    float other = 1.0f - cosine;
    place->right.u.values[0] = -(cosine * (1.0f - x * x) + x * x) * z + (other * x * z + sine * y) * x;
    place->right.u.values[1] = -(other * x * y + sine * z) * z + (other * y * z - sine * x) * x;
    place->right.u.values[2] = -(other * x * z - sine * y) * z + (cosine * (1.0f - z * z) + z * z) * x;
    RS_vec3Normalize(&place->right);
    place->speed = speed;
}

// How far along the line the place next to position is. It takes the nearest point of the line first and then goes along the line's direction a few times, as far as that
// brings it nearer. is_loop: whether a place in front of the start is on the last part.
float RS_linePlaceFindNearest(LinePlace *place, const Vec3 *position, const Vec3 *line_position, int is_loop)
{
    Vec3 nearest;
    Vec3 offset; // from the line's object
    Vec3 point;
    Vec3 way;
    Vec3 on_line;
    float length = place->RS_getLength();
    float nearest_distance = 1000000000.0f;
    int i;
    int nearest_point = 0;

    offset.RS_setDifference(*position, *line_position);
    nearest.RS_set(0.0f, 0.0f, 0.0f);
    for (i = 0; i < place->point_count - 3; i++) {
        RS_linePlaceGetPosition(place, &point, place->distances[i]);
        float distance = RS_vec3Distance(&point, &offset);
        if (distance < nearest_distance) {
            nearest_distance = distance;
            nearest_point = i;
            nearest = point;
        }
    }

    if (is_loop) {
        // Behind the point: it is on the part before that.
        RS_linePlaceGetDirection(place, &point, place->distances[nearest_point]);
        way.RS_setDifference(offset, nearest);
        if (point.RS_dot(way) < 0.0f) {
            if (nearest_point == 0)
                nearest_point = place->point_count - 4;
            else
                nearest_point--;
        }
    }

    float distance = place->distances[nearest_point];
    int count = 0;
    float step = 0.0f;
    do {
        distance = RS_clamp(distance, 0.0f, length);
        RS_linePlaceGetPosition(place, &on_line, distance);
        RS_linePlaceGetDirection(place, &point, distance);
        way.RS_setDifference(offset, on_line);
        step = point.RS_dot(way);
        distance += step;
        count++;
    } while (count <= 3 && RS_abs(step) > 1.0f);
    return distance;
}

// Where the line is at a distance from its start, seen from the line's object.
void RS_linePlaceGetPosition(const LinePlace *place, Vec3 *result, float distance)
{
    int part = RS_findPart(place, distance);
    const float *curve = place->curves + part * LINE_CURVE_SIZE;
    float start = place->distances[part];
    distance -= start;
    distance = RS_getChebyshev(curve, place->distances[part + 1] - start, distance);
    distance *= LINE_SIXTH;
    const Vec3 *points = &place->points[part];
    result->u.values[0] = RS_CURVE_PLACE(points, 0, distance);
    result->u.values[1] = RS_CURVE_PLACE(points, 1, distance);
    result->u.values[2] = RS_CURVE_PLACE(points, 2, distance);
}

// Which way the line goes at a distance from its start, with the length 1.
void RS_linePlaceGetDirection(const LinePlace *place, Vec3 *result, float distance)
{
    Vec3 way;
    int part = RS_findPart(place, distance);
    const float *curve = place->curves + part * LINE_CURVE_SIZE;
    float start = place->distances[part];
    distance -= start;
    distance = RS_getChebyshev(curve, place->distances[part + 1] - start, distance);
    distance *= LINE_SIXTH;
    const Vec3 *points = &place->points[part];
    way.u.values[0] = RS_CURVE_WAY(points, 0, distance);
    way.u.values[1] = RS_CURVE_WAY(points, 1, distance);
    way.u.values[2] = RS_CURVE_WAY(points, 2, distance);
    result->RS_setScaled(way, 1.0f / RS_vec3Length(&way));
}

// Which part of the line a distance is on. Tries the last known part and the one after it before it searches.
int RS_linePlaceFindPart(const LinePlace *place, float distance)
{
    if (distance >= place->distances[place->part] && distance <= place->distances[place->part + 1])
        return place->part;
    if (place->part == place->point_count - 4) {
        // It was at the end and has started again.
        if (distance <= place->distances[1])
            return 0;
    } else if (distance > place->distances[place->part + 1] && distance <= place->distances[place->part + 2]) {
        return place->part + 1;
    }
    return RS_findPart(place, distance);
}

// Sets where the data for the curves of all lines of the level starts. The lines say where theirs is from there, see RS_linePlaceInit.
void RS_linePlaceSetCurveData(void *curves)
{
    line_curve_data = (char *)curves;
}

// Puts a LinePlace onto the start of a line. In the level data of the line the number behind the last distance says where its points are, in bytes from the start of the
// data for the curves of all lines (RS_linePlaceSetCurveData); the numbers for the curves between them come right behind the points.
void RS_linePlaceInit(LinePlace *place, const L3Dline *l3d_line)
{
    int count = l3d_line->line.point_count;
    const Vec3 *points = (const Vec3 *)&line_curve_data[l3d_line->line.offsets[count - 2]];

    place->point_count = count;
    place->distances = l3d_line->line.distances;
    place->points = points;
    place->curves = (const float *)&points[count];
    place->part = 0;
}

// Sets how much something leans into the turns of its line.
void RS_linePlaceSetLean(LinePlace *place, float max_lean, float lean_factor)
{
    place->max_lean = max_lean * 0.017453292f; // to radians
    place->lean_factor = lean_factor;
}

// The transform of something that is on a line. line_position: where the line's object is, is added; may be 0.
void RS_linePlaceGetTransform(const LinePlace *place, Transform *result, const Vec3 *line_position)
{
    result->position = place->position;
    result->rotation[2] = place->forward;
    RS_vec3Cross(&result->rotation[1], &place->right, &place->forward);
    result->rotation[0].RS_setNegative(place->right);
    result->velocity.RS_setScaled(place->forward, place->speed);
    result->scale = 1.0f;
    result->speed = place->speed;
    if (line_position)
        result->position.RS_add(*line_position);
}

// How far along its part of the line a distance from the start of the line is, from 0 to 1.
float RS_linePlaceGetPartTime(const LinePlace *place, float distance)
{
    return RS_getPartTime(place, place->part, distance);
}
