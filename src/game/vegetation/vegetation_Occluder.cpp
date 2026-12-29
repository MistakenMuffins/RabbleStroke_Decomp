#include "graphics/view.h"
#include "vegetation/vegetation.h"
#include "vegetation/vegetation_occluder.h"

// Whether an upright cylinder can be seen: it is in the picture, and what stands nearer does not hide all of it. With hides it hides what is behind it from now on.
int RS_vegetationOccluderCanSee(VegetationOccluder *occluder, const Vec3 *place, int hides, float radius)
{
    Vec3 seen;

    PSMTXMultVec(&seen, occluder->world_to_view, place);

    float distance = RS_sqrt(seen.u.values[0] * seen.u.values[0] + seen.u.values[2] * seen.u.values[2]);
    float left;
    float right;
    float ahead;
    float side;

    // Which columns it takes: those from its left side to its right side. side and ahead lead from its middle to the right one, at right angles to the way to
    // the view, and the other way to the left one
    if (seen.u.values[2] <= radius) {
        // It is beside the view, around it or behind it: only one of the two sides counts, and from there it goes on to the edge of the picture
        if (distance == 0.0f) {
            left = -occluder->half_width;
            right = occluder->half_width - 1;
        } else {
            side = radius * seen.u.values[2] / distance;
            ahead = -radius * seen.u.values[0] / distance;

            if (seen.u.values[0] <= 0.0f) {
                float depth = seen.u.values[2] + ahead;

                if (depth <= 0.0f)
                    return 0;
                left = -occluder->half_width;
                right = occluder->scale * (seen.u.values[0] + side) / depth;
            } else {
                float depth = seen.u.values[2] - ahead;

                if (depth <= 0.0f)
                    return 0;
                left = occluder->scale * (seen.u.values[0] - side) / depth;
                right = occluder->half_width - 1;
            }
        }
    } else {
        ahead = -radius * seen.u.values[0] / distance;
        side = radius * seen.u.values[2] / distance;

        left = occluder->scale * (seen.u.values[0] - side) / (seen.u.values[2] - ahead);
        right = occluder->scale * (seen.u.values[0] + side) / (seen.u.values[2] + ahead);
    }

    int first = (int)left;
    int last = (int)right;

    if (first >= occluder->half_width || last < -occluder->half_width)
        return 0;
    if (first < -occluder->half_width)
        first = -occluder->half_width;
    if (last > occluder->half_width - 1)
        last = occluder->half_width - 1;

    if (!RS_vegetationOccluderAreColumnsHidden(occluder->middle, first, last)) {
        if (hides)
            RS_vegetationOccluderHideColumns(occluder->middle, first, last);
        return 1;
    }
    return 0;
}

// An upright cylinder hides what is behind it from now on, unless the view is in it or close to it. With checks_height it only does so if its top, which is
// place, is not below the upper edge of the picture. Which columns it takes is worked out as in RS_vegetationOccluderCanSee.
void RS_vegetationOccluderAddCylinder(VegetationOccluder *occluder, const Vec3 *place, float radius, int checks_height)
{
    Vec3 seen;

    PSMTXMultVec(&seen, occluder->world_to_view, place);

    float distance = RS_sqrt(seen.u.values[0] * seen.u.values[0] + seen.u.values[2] * seen.u.values[2]);

    if (distance <= radius * 1.5f)
        return;

    float left;
    float right;
    float ahead;
    float side;

    // Which columns it takes: those from its left side to its right side. side and ahead lead from its middle to the right one, at right angles to the way to
    // the view, and the other way to the left one
    if (seen.u.values[2] <= radius) {
        // It is beside the view, around it or behind it: only one of the two sides counts, and from there it goes on to the edge of the picture
        if (distance == 0.0f) {
            left = -occluder->half_width;
            right = occluder->half_width - 1;
        } else {
            side = radius * seen.u.values[2] / distance;
            ahead = -radius * seen.u.values[0] / distance;

            if (seen.u.values[0] <= 0.0f) {
                float depth = seen.u.values[2] + ahead;

                if (depth <= 0.0f)
                    return;
                left = -occluder->half_width;
                right = occluder->scale * (seen.u.values[0] + side) / depth;
            } else {
                float depth = seen.u.values[2] - ahead;

                if (depth <= 0.0f)
                    return;
                left = occluder->scale * (seen.u.values[0] - side) / depth;
                right = occluder->half_width - 1;
            }
        }
    } else {
        ahead = -radius * seen.u.values[0] / distance;
        side = radius * seen.u.values[2] / distance;

        left = occluder->scale * (seen.u.values[0] - side) / (seen.u.values[2] - ahead);
        right = occluder->scale * (seen.u.values[0] + side) / (seen.u.values[2] + ahead);
    }

    int first = (int)left;
    int last = (int)right;

    if (first >= occluder->half_width || last < -occluder->half_width)
        return;
    if (first < -occluder->half_width)
        first = -occluder->half_width;
    if (last > occluder->half_width - 1)
        last = occluder->half_width - 1;
    if (checks_height) {
        float x = place->u.values[0];
        float z = place->u.values[2];
        float edge = occluder->top.height[0] + occluder->top.slope_x[0] * x + occluder->top.slope_z[0] * z;
        float other_edge = occluder->top.height[1] + occluder->top.slope_x[1] * x + occluder->top.slope_z[1] * z;

        if (edge > other_edge)
            edge = other_edge;
        if (place->u.values[1] < edge)
            return;
    }
    RS_vegetationOccluderHideColumns(occluder->middle, first, last);
}

// Takes over where a view is and which way it looks along the ground, and works out into how many columns its picture is divided. What ViewCamera::side_slope
// says, how far it sees to each side at a distance of 1, is 256 columns. width is the same as seen from above: each half gets as many columns as that takes,
// but not more than OCCLUDER_MAX_HALF_WIDTH.
void RS_vegetationOccluderSetCamera(VegetationOccluder *occluder, const ViewCamera *camera, float width)
{
    Vec3 side;
    Vec3 up;
    Vec3 ahead;
    Vec3 place;

    RS_mapPlanesFindTop(&occluder->top, camera->plane_normals, camera->plane_distances);

    ahead.RS_set(camera->forward[1].u.values[0], 0.0f, camera->forward[1].u.values[2]);

    float length = RS_vec3Length(&ahead);

    if (length == 0.0f)
        ahead.RS_set(1.0f, 0.0f, 0.0f); // it looks straight up or down: any way will do
    else
        ahead.RS_set(ahead.u.values[0] / length, 0.0f, ahead.u.values[2] / length);
    side.RS_set(-ahead.u.values[2], 0.0f, ahead.u.values[0]);
    RS_vec3Cross(&up, &side, &ahead);
    place.RS_set(camera->position.u.values[0], 0.0f, camera->position.u.values[2]);
    RS_mtxFromColumns(occluder->world_to_view, &side, &up, &ahead, &place);
    RS_mtxInverseNoScale(occluder->world_to_view, occluder->world_to_view);

    occluder->scale = 256.0f / camera->side_slope;

    float half_width = width * occluder->scale;

    if (half_width < (float)OCCLUDER_MAX_HALF_WIDTH)
        occluder->half_width = (int)(half_width + 0.5f);
    else
        occluder->half_width = OCCLUDER_MAX_HALF_WIDTH;
}

// Makes the record of what the near trees of a view hide, with nothing in it.
VegetationOccluder *RS_vegetationOccluderCreate()
{
    VegetationOccluder *occluder = (VegetationOccluder *)RS_memAlloc(sizeof(VegetationOccluder), 0);

    RS_memClear(occluder, sizeof(VegetationOccluder));
    occluder->middle = &occluder->words[OCCLUDER_WORD_COUNT / 2];
    return occluder;
}

// Frees the record of what the near trees hide.
void RS_vegetationOccluderFree(VegetationOccluder *occluder)
{
    RS_memFree(occluder);
}

// Before a view's trees are looked at: takes over where the view is, and nothing is hidden yet.
void RS_vegetationOccluderBegin(VegetationOccluder *occluder, const ViewCamera *camera, float width)
{
    RS_vegetationOccluderSetCamera(occluder, camera, width);
    RS_vegetationOccluderClearColumns(occluder->middle, -occluder->half_width, occluder->half_width - 1);
}

// Divides an upright cylinder into strips, from the right to the left, and finds out which of them can be seen.
void RS_vegetationOccluderGetVisibleStrips(VegetationOccluder *occluder, const Vec3 *place, unsigned int *visible_strips, unsigned int count,
                                           float radius)
{
    Vec3 seen;

    PSMTXMultVec(&seen, occluder->world_to_view, place);

    float distance = RS_sqrt(seen.u.values[0] * seen.u.values[0] + seen.u.values[2] * seen.u.values[2]);
    float ahead = -radius * seen.u.values[0] / distance;
    float side = radius * seen.u.values[2] / distance;
    float half_count = count / 2;
    float side_step = side / half_count;
    float ahead_step = ahead / half_count;
    float column = occluder->scale * (seen.u.values[0] + side) / (seen.u.values[2] + ahead);
    int first = (int)column + 1;

    *visible_strips = 0;
    for (unsigned int i = 0; i < count; i++) {
        int last = first - 1;

        side -= side_step;
        ahead -= ahead_step;
        column = occluder->scale * (seen.u.values[0] + side) / (seen.u.values[2] + ahead);
        first = (int)column;
        if (first >= occluder->half_width || last < -occluder->half_width)
            continue;
        if (first < -occluder->half_width)
            first = -occluder->half_width;
        if (last > occluder->half_width - 1)
            last = occluder->half_width - 1;
        if (last >= first && !RS_vegetationOccluderAreColumnsHidden(occluder->middle, first, last))
            *visible_strips |= 1 << i;
    }
}

// Marks the columns from first to last as hidden. >> 5: a word has 32 of them.
void RS_vegetationOccluderHideColumns(unsigned int *words, int first, int last)
{
    int first_word = first >> 5;
    int last_word = last >> 5;
    unsigned int *word = &words[first_word];
    int bits; // how many there are in a word, then which ones

    first &= OCCLUDER_WORD_BITS - 1;
    last &= OCCLUDER_WORD_BITS - 1;
    if (first_word == last_word) {
        int before = first - 1;

        bits = last - before;
        bits = ~(-1 << bits);
        bits <<= OCCLUDER_WORD_BITS - 1 - last;
        *word |= bits;
    } else if (first_word == last_word - 1) {
        bits = OCCLUDER_WORD_BITS - first;
        bits = ~(-1 << bits);
        word[0] |= bits;
        bits = last + 1;
        bits = ~(-1 << bits);
        bits <<= OCCLUDER_WORD_BITS - 1 - last;
        word[1] |= bits;
    } else {
        int count = last_word - first_word;
        int i;

        bits = OCCLUDER_WORD_BITS - first;
        bits = ~(-1 << bits);
        word[0] |= bits;
        for (i = 1; i < count; i++)
            word[i] = ~0;
        bits = last + 1;
        bits = ~(-1 << bits);
        bits <<= OCCLUDER_WORD_BITS - 1 - last;
        word[i] |= bits;
    }
}

// Marks the columns from first to last as not hidden: the opposite of RS_vegetationOccluderHideColumns.
void RS_vegetationOccluderClearColumns(unsigned int *words, int first, int last)
{
    int first_word = first >> 5;
    int last_word = last >> 5;
    unsigned int *word = &words[first_word];
    int bits; // how many there are in a word, then which ones

    first &= OCCLUDER_WORD_BITS - 1;
    last &= OCCLUDER_WORD_BITS - 1;
    if (first_word == last_word) {
        int before = first - 1;

        bits = last - before;
        bits = ~(-1 << bits);
        bits <<= OCCLUDER_WORD_BITS - 1 - last;
        *word &= ~bits;
    } else if (first_word == last_word - 1) {
        bits = OCCLUDER_WORD_BITS - first;
        bits = ~(-1 << bits);
        word[0] &= ~bits;
        bits = last + 1;
        bits = ~(-1 << bits);
        bits <<= OCCLUDER_WORD_BITS - 1 - last;
        word[1] &= ~bits;
    } else {
        int count = last_word - first_word;
        int i;

        bits = OCCLUDER_WORD_BITS - first;
        bits = ~(-1 << bits);
        word[0] &= ~bits;
        for (i = 1; i < count; i++)
            word[i] = 0;
        bits = last + 1;
        bits = ~(-1 << bits);
        bits <<= OCCLUDER_WORD_BITS - 1 - last;
        word[i] &= ~bits;
    }
}
