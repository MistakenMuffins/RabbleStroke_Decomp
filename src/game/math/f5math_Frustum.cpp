#include "graphics/view.h"
#include "math/hull.h"
#include "math/vector.h"
#include "math_asm.h"
#include "models/model.h"
#include "player/player.h"
#include "system/random.h"

#define VIEW_ANGLE (62.5f * 0.017453292f) // half of the angle of the view, in radians

// The outline of some points, seen from above (Andrew's algorithm): sorts them, goes along one side to the last one and back along the other side.
void RS_hullFromPoints(const Vec3 *points, Vec3 *result, int *ends, int count)
{
    Vec3 old;
    Vec3 sorted[MAX_HULL_POINTS];
    Vec3 hull[14];
    int size;
    int i;

    RS_memCopy(sorted, points, count * sizeof(Vec3));
    for (size = count - 1; size > 0; size--) {
        for (i = 0; i < size; i++) {
            if (sorted[i].u.values[2] > sorted[i + 1].u.values[2]
                || (sorted[i].u.values[2] == sorted[i + 1].u.values[2] && sorted[i].u.values[0] > sorted[i + 1].u.values[0])) {
                old = sorted[i];
                sorted[i] = sorted[i + 1];
                sorted[i + 1] = old;
            }
        }
    }

    hull[0] = sorted[0];
    hull[1] = sorted[1];
    size = 2;
    for (i = 2; i < count; i++) {
        hull[size++] = sorted[i];
        while (size > 2 && !RS_hullTurnsToSide(&hull[size - 3])) {
            hull[size - 2] = hull[size - 1];
            size--;
        }
    }

    ends[SIDE_A_START] = 0;
    ends[SIDE_A_END] = ends[SIDE_B_END] = size - 1;
    hull[size++] = sorted[count - 2];
    for (i = count - 3; i >= 0; i--) {
        hull[size++] = sorted[i];
        while (size > ends[SIDE_A_END] + 2 && !RS_hullTurnsToSide(&hull[size - 3])) {
            hull[size - 2] = hull[size - 1];
            size--;
        }
    }
    ends[SIDE_B_START] = size - 1;
    RS_memCopy(result, hull, size * sizeof(Vec3));
}

// The number of a point in an outline, or that of the last one if it is not there.
inline int RS_findHullPoint(const Vec3 *place, const Vec3 *points, const int *ends)
{
    int i = 0;

    while (i < ends[1] && (place->u.values[0] != points[i].u.values[0] || place->u.values[2] != points[i].u.values[2]))
        i++;
    return i;
}

// How sharp the corner of an outline at one of its points is: the tangent of half the angle that the outline turns by there. A very high number if the point is not
// part of the outline, or if the outline turns back there.
float RS_hullGetCornerTangent(const Vec3 *place, const Vec3 *points, const int *ends)
{
    Vec3 before;
    Vec3 after;
    int i = RS_findHullPoint(place, points, ends);

    if (i != ends[1]) {
        int next;
        int previous;
        if (i == 0) {
            next = 1;
            previous = ends[1] - 1;
        } else {
            previous = i - 1;
            next = i + 1;
        }
        before.RS_set(points[previous].u.values[0] - place->u.values[0], 0.0f, points[previous].u.values[2] - place->u.values[2]);
        after.RS_set(points[next].u.values[0] - place->u.values[0], 0.0f, points[next].u.values[2] - place->u.values[2]);
        float length = RS_vec3Length(&before) * RS_vec3Length(&after);
        float cosine = (before.u.values[0] * after.u.values[0] + before.u.values[2] * after.u.values[2]) / length;
        float sine = (before.u.values[2] * after.u.values[0] - before.u.values[0] * after.u.values[2]) / length;
        if (cosine > -1.0f)
            return sine / (cosine + 1.0f);
    }
    return 1.0e37f;
}

// The planes of a box (8 corners: 4 of one side, then the 4 opposite) or a pyramid (5 corners: the top first), as heights and slopes over the map.
void RS_mapPlanesFromShape(const Vec3 *corners, int x, int z, int *down_count, int *up_count, float *heights, float *slopes_x, float *slopes_z,
                           int corner_count)
{
    Vec3 side_a;
    Vec3 side_b;
    int i;

    *down_count = 0;
    *up_count = 0;
    if (corner_count == 5) {
        side_a.RS_setDifference(corners[2], corners[1]);
        side_b.RS_setDifference(corners[4], corners[1]);
        RS_mapPlanesAdd(&side_a, &side_b, &corners[1], 5, x, z, down_count, up_count, heights, slopes_x, slopes_z);
        for (i = 1; i <= 4; i++) {
            side_a.RS_setDifference(corners[i % 4 + 1], corners[0]);
            side_b.RS_setDifference(corners[i], corners[0]);
            RS_mapPlanesAdd(&side_a, &side_b, &corners[0], corner_count, x, z, down_count, up_count, heights, slopes_x, slopes_z);
        }
    } else {
        side_a.RS_setDifference(corners[3], corners[0]);
        side_b.RS_setDifference(corners[1], corners[0]);
        RS_mapPlanesAdd(&side_a, &side_b, &corners[0], corner_count, x, z, down_count, up_count, heights, slopes_x, slopes_z);
        side_a.RS_setDifference(corners[5], corners[4]);
        side_b.RS_setDifference(corners[7], corners[4]);
        RS_mapPlanesAdd(&side_a, &side_b, &corners[4], corner_count, x, z, down_count, up_count, heights, slopes_x, slopes_z);
        for (i = 0; i <= 3; i++) {
            side_a.RS_setDifference(corners[(i + 1) % 4], corners[i]);
            side_b.RS_setDifference(corners[i + 4], corners[i]);
            RS_mapPlanesAdd(&side_a, &side_b, &corners[i], corner_count, x, z, down_count, up_count, heights, slopes_x, slopes_z);
        }
    }
}

// How many steps are enough for a view of some length: for its sides and for the far end between them.
int RS_viewCountSteps(float step, float distance)
{
    Vec3 left;
    Vec3 right;
    Vec3 far;

    left.RS_set(-tanf(VIEW_ANGLE), 0.0f, -1.0f);
    right.RS_set(tanf(VIEW_ANGLE), 0.0f, -1.0f);
    left.RS_scale(distance);
    right.RS_scale(distance);
    far.RS_setDifference(right, left);
    float side_steps = RS_vec3Length(&left) / step;
    float far_steps = RS_vec3Length(&far) / step;
    return fn_8003E69C(RS_maxPlain(side_steps, far_steps)) + 2;
}

// Finds the two of five planes that look up the most, and turns them into heights and slopes over the map.
void RS_mapPlanesFindTop(TwoPlanes *result, const Vec3 *normals, const float *distances)
{
    float highest = 0.0f;
    float second = 0.0f;
    int second_index = 0;
    int highest_index = 0;

    for (int i = 1; i < 5; i++) {
        float height = normals[i].u.values[1];
        if (height > highest) {
            second = highest;
            second_index = highest_index;
            highest = height;
            highest_index = i;
        } else if (height > second) {
            second = height;
            second_index = i;
        }
    }
    if (highest_index != 0 && second_index == 0)
        second_index = highest_index;

    float up = normals[highest_index].u.values[1];
    float height = distances[highest_index] / up;
    float slope_x = -normals[highest_index].u.values[0] / up;
    float slope_z = -normals[highest_index].u.values[2] / up;
    result->slope_z[0] = slope_z;
    result->height[0] = height;
    result->slope_x[0] = slope_x;
    up = normals[second_index].u.values[1];
    height = distances[second_index] / up;
    slope_x = -normals[second_index].u.values[0] / up;
    slope_z = -normals[second_index].u.values[2] / up;
    result->slope_z[1] = slope_z;
    result->height[1] = height;
    result->slope_x[1] = slope_x;
}

// Fills a table with numbers from 0 to count - 1, each as often as its share of the table says, and shuffles it.
void RS_randFillTable(unsigned char *table, unsigned int count, const float *shares, unsigned int size, unsigned int seed_a, unsigned int seed_b)
{
    unsigned int filled = 0;
    unsigned int i;

    for (i = 0; i < count; i++) {
        unsigned int places = (unsigned int)(size * shares[i] + 0.5f);
        for (unsigned int j = 0; j < places; j++) {
            if (filled < size)
                table[filled++] = i;
        }
    }
    while (filled < size)
        table[filled++] = count - 1;

    for (filled = 0; filled < size; filled++) {
        RS_randMixSeeds(&seed_a, &seed_b);
        unsigned char old = table[seed_a % size];
        table[seed_a % size] = table[seed_b % size];
        table[seed_b % size] = old;
    }
}

// The cosine of one angle, and the sine and cosine of another one; the angles are in degrees.
void RS_slopeLimitFromAngles(float *first_cosine, float *second_sine, float *second_cosine, float first, float second)
{
    first *= 0.017453292f;
    second *= 0.017453292f;
    *first_cosine = cosf(first);
    *second_sine = sinf(second);
    *second_cosine = cosf(second);
}

// Whether the way through three points turns to one side, seen from above.
int RS_hullTurnsToSide(const Vec3 *points)
{
    float x = points[0].u.values[0];
    float z = points[0].u.values[2];

    return (points[1].u.values[0] - x) * (points[2].u.values[2] - z) > (points[1].u.values[2] - z) * (points[2].u.values[0] - x);
}

// Turns one plane of a shape into a height over the map and what that changes by with each step in x and z. The lists are filled from both ends: a plane that looks
// down is added at the front, one that looks up at the back, and a vertical one not at all. In the square of the map that starts at x, z, the height is
// that of the corner where a plane that looks up is highest, or one that looks down lowest.
void RS_mapPlanesAdd(const Vec3 *side_a, const Vec3 *side_b, const Vec3 *corner, int count, int x, int z, int *down_count, int *up_count,
                     float *heights, float *slopes_x, float *slopes_z)
{
    Vec3 normal;

    RS_vec3CrossNormalized(&normal, side_a, side_b);
    float distance = normal.RS_dot(*corner);
    if (RS_abs(normal.u.values[1]) < 0.000001f)
        return;

    int is_up = normal.u.values[1] > 0.0f;
    int i;
    if (is_up) {
        int number = *up_count + 1;
        i = count - number;
        *up_count = number;
    } else {
        i = *down_count;
        *down_count = i + 1;
    }
    slopes_x[i] = -normal.u.values[0] / normal.u.values[1];
    slopes_z[i] = -normal.u.values[2] / normal.u.values[1];
    float height = slopes_x[i] * x + slopes_z[i] * z + distance / normal.u.values[1];
    if (is_up ? slopes_x[i] > 0.0f : slopes_x[i] < 0.0f)
        height += slopes_x[i];
    if (is_up ? slopes_z[i] > 0.0f : slopes_z[i] < 0.0f)
        height += slopes_z[i];
    heights[i] = height;
}
