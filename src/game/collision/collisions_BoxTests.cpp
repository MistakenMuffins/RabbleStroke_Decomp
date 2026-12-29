#include "collision/model_ray.h"
#include "math/vector.h"
#include "math_asm.h"

// The axes of a box that is not turned, for RS_boxFindClosestPoint.
Vec3 world_axes[3] = {x_vector, y_vector, z_vector};

// Fills the hit after a line has hit a box that is turned. If it starts inside of the box, the axis counts on which the start is the farthest out for the
// size of the box, and the normal is the one of the side that the line goes to on that axis. As the line goes out there, it only counts with
// RAY_STARTS_INSIDE, or if it runs along that side.
int RS_rayFillTurnedBoxHit(GroundHit *hit, const Vec3 *start, const Vec3 *direction, float length, const Vec3 *axes, const Vec3 *center,
                           const Vec3 *half_size, int flags, const TurnedBoxHit *box_hit)
{
    float fraction = box_hit->fraction;
    int side = box_hit->side;

    if (side == 0) {
        Vec3 place; // where the start is on each axis: 0 is the middle of the box, 1 its side
        Vec3 normal;

        place.u.values[0] = RS_abs(box_hit->start.u.values[0] / half_size->u.values[0]);
        place.u.values[1] = RS_abs(box_hit->start.u.values[1] / half_size->u.values[1]);
        place.u.values[2] = RS_abs(box_hit->start.u.values[2] / half_size->u.values[2]);

        int axis = place.u.values[0] > place.u.values[1] ? (place.u.values[0] > place.u.values[2] ? 0
                                                            : 2) : (place.u.values[1] > place.u.values[2] ? 1 : 2);

        if (*(box_hit->line.u.values + axis) > 0.0f)
            normal = axes[axis];
        else
            normal.RS_setNegative(axes[axis]);
        if (!(flags & RAY_STARTS_INSIDE) && normal.RS_dot(*direction) > 0.0f)
            return 0;
        hit->normal = normal;
        // BUG: line is a direction here, not a place, so this is not how far it is to the side.
        float way = length * (*(half_size->u.values + axis) - RS_abs(*(box_hit->line.u.values + axis)));
        hit->position.RS_setAlong(*start, hit->normal, way);
        hit->fraction = 0.0f;
        hit->hit_part = HIT_PART_VOLUME | HIT_PART_INSIDE;
    } else {
        hit->fraction = fraction;
        hit->hit_part = HIT_PART_VOLUME;

        const float reach = fraction * length;

        hit->position.RS_setAlong(*start, *direction, reach);
        if (side > 0) {
            int axis = side - 1;

            hit->normal = axes[axis];
        } else {
            int axis = -side - 1;

            hit->normal.RS_setNegative(axes[axis]);
        }
    }
    hit->normal_2 = hit->normal;
    hit->position_2 = hit->position;
    return 1;
}

// Fills the hit after something with a radius has hit a box that is not turned, if it really does: the edges and corners of the larger box are round. The
// same as RS_sweepFillTurnedBoxHit does for a box that is turned. normal is the one of a side of the box, normal_2 goes from the place that is hit to the
// middle of what hits it.
int RS_sweepFillBoxHit(GroundHit *hit, const Vec3 *start, const Vec3 *direction, const float length, const float radius, const Vec3 *low,
                       const Vec3 *high, int flags, const BoxHit *box_hit)
{
    int first_side = box_hit->side; // of the larger box
    Vec3 edge_place; // on the edge or the corner that it hits, from the middle of the box
    Vec3 center;
    Vec3 half_size;
    Vec3 box_start; // the start and the line, from the middle of the box
    Vec3 line;
    float fraction = box_hit->fraction;
    int side = first_side; // BOX_SIDE_EDGE if it hits an edge or a corner
    int axis;

    half_size.RS_setScaledDifference(*high, *low, 0.5f);
    center.RS_setSum(*low, half_size);
    line.RS_setScaled(*direction, length);
    box_start.RS_setDifference(*start, center);
    if (!RS_sweepHitsRoundedBox(&box_start, &line, radius, &half_size, &edge_place, &fraction, &side))
        return 0;

    if (side == 0) { // it touches the box already
        Vec3 place;
        Vec3 side_normal;
        Vec3 normal;

        RS_boxFindClosestPoint(&place, &side_normal, &normal, start, world_axes, &center, &half_size, &box_start);
        if (!(flags & RAY_STARTS_INSIDE) && normal.RS_dot(*direction) > 0.0f)
            return 0;
        hit->position = place;
        hit->normal = side_normal;
        hit->normal_2 = normal;
        hit->hit_part = HIT_PART_VOLUME | HIT_PART_INSIDE;
        hit->position_2.RS_setAlong(hit->position, hit->normal_2, radius);
        hit->fraction = 0.0f;
    } else {
        hit->fraction = fraction;
        hit->position_2.RS_setAlong(*start, line, fraction);
        hit->position = hit->position_2;
        hit->hit_part = HIT_PART_VOLUME;
        if (first_side == 0) { // it starts in the larger box, but outside of its round edge: only the normal of the side is used
            RS_boxFindClosestPoint(&hit->position, &hit->normal, &hit->normal_2, start, world_axes, &center, &half_size, &box_start);
            hit->position.RS_set(edge_place.u.values[0] + center.u.values[0], edge_place.u.values[1] + center.u.values[1],
                edge_place.u.values[2] + center.u.values[2]);
            hit->normal_2.RS_setDifference(hit->position_2, hit->position);
            RS_vec3Normalize(&hit->normal_2);
        } else if (side == BOX_SIDE_EDGE) {
            hit->normal.RS_clear();
            if (first_side > 0) {
                axis = first_side - 1;
                *(hit->normal.u.values + axis) = 1.0f;
            } else {
                axis = -first_side - 1;
                *(hit->normal.u.values + axis) = -1.0f;
            }
            hit->position.RS_set(edge_place.u.values[0] + center.u.values[0], edge_place.u.values[1] + center.u.values[1],
                edge_place.u.values[2] + center.u.values[2]);
            hit->normal_2.RS_setDifference(hit->position_2, hit->position);
            RS_vec3Normalize(&hit->normal_2);
        } else {
            hit->normal.RS_clear();
            if (first_side > 0) {
                axis = first_side - 1;
                *(hit->normal.u.values + axis) = 1.0f;
                hit->position.u.values[axis] -= radius;
            } else {
                axis = -first_side - 1;
                *(hit->normal.u.values + axis) = -1.0f;
                hit->position.u.values[axis] += radius;
            }
            hit->normal_2 = hit->normal;
        }
    }
    return 1;
}

// Fills the hit after something with a radius has hit a box that is turned, if it really does: the edges and corners of the larger box are round. See
// RS_sweepFillBoxHit.
int RS_sweepFillTurnedBoxHit(GroundHit *hit, const Vec3 *start, const Vec3 *direction, const float length, const float radius, const Vec3 *axes,
                             const Vec3 *center, const Vec3 *half_size, int flags, const TurnedBoxHit *box_hit)
{
    int first_side = box_hit->side;
    Vec3 edge_place; // these three: in the space of the box
    Vec3 box_start;
    Vec3 line; // later on it is a normal
    float fraction = box_hit->fraction;
    int side = first_side;

    box_start = box_hit->start;
    line.RS_setScaled(box_hit->line, length);
    if (!RS_sweepHitsRoundedBox(&box_start, &line, radius, half_size, &edge_place, &fraction, &side))
        return 0;

    if (side == 0) { // it touches the box already
        Vec3 place;
        Vec3 side_normal;
        Vec3 normal;

        if (!RS_boxFindClosestPoint(&place, &side_normal, &normal, start, axes, center, half_size, &box_start))
            RS_TURN_FROM_BOX(line, axes, normal);
        else
            line = normal;
        if (!(flags & RAY_STARTS_INSIDE) && line.RS_dot(*direction) > 0.0f)
            return 0;
        hit->normal_2 = line;
        RS_TURN_FROM_BOX(hit->normal, axes, side_normal);
        hit->position = place;
        hit->position_2.RS_setAlong(hit->position, hit->normal_2, radius);
        hit->fraction = 0.0f;
        hit->hit_part = HIT_PART_VOLUME | HIT_PART_INSIDE;
    } else {
        hit->fraction = fraction;
        hit->position_2.RS_setAlong(*start, *direction, length * fraction);
        hit->position = hit->position_2;
        hit->hit_part = HIT_PART_VOLUME;
        if (first_side == 0) { // it starts in the larger box, but outside of its round edge: only the normal of the side is used
            RS_boxFindClosestPoint(&hit->position, &hit->normal, &hit->normal_2, start, axes, center, half_size, &box_start);
            line = hit->normal;
            RS_TURN_FROM_BOX(hit->normal, axes, line);
            RS_LEAVE_BOX(hit->position, axes, center, edge_place);
            hit->normal_2.RS_setDifference(hit->position_2, hit->position);
            RS_vec3Normalize(&hit->normal_2);
        } else if (side == BOX_SIDE_EDGE) {
            if (first_side > 0) {
                int axis = first_side - 1;

                hit->normal = axes[axis];
            } else {
                int axis = -first_side - 1;

                hit->normal.RS_setNegative(axes[axis]);
            }
            RS_LEAVE_BOX(hit->position, axes, center, edge_place);
            hit->normal_2.RS_setDifference(hit->position_2, hit->position);
            RS_vec3Normalize(&hit->normal_2);
        } else {
            if (first_side > 0) {
                int axis = first_side - 1;

                hit->normal = axes[axis];
            } else {
                int axis = -first_side - 1;

                hit->normal.RS_setNegative(axes[axis]);
            }
            hit->position.RS_setAlong(hit->position_2, hit->normal, -radius);
            hit->normal_2 = hit->normal;
        }
    }
    return 1;
}

// Looks whether a ball that moves along a line hits a box, once its middle has reached the box that is larger by the radius. If it comes to a side of that
// one, it does. Near an edge or a corner it looks where the line enters the cylinder around the edge, or the ball around the corner. Both times that is the
// smaller t with square * t * t + 2 * along * t + distance - radius * radius = 0.
int RS_sweepHitsRoundedBox(const Vec3 *start, const Vec3 *line, float radius, const Vec3 *half_size, Vec3 *place, float *fraction, int *side)
{
    Vec3 corner; // the closest one; of an edge, its place on the axis along it does not matter
    Vec3 end; // the middle where it reaches the larger box
    float first = 0.0f; // where the part of the line begins that is beside the edge; in the end where it hits
    int axis = -1; // the one along the edge, or -1 for a corner
    int outside_count = 0; // on how many axes it is outside of the box there: 1 at a side, 2 at an edge, 3 at a corner
    int i;
    float along; // dot product of the way from the edge or corner to the start with the line; not below 0: it moves away
    float square; // of the length of the line; for an edge only of the part across it
    float distance; // from the edge or corner to the start, squared
    float discriminant; // below 0: the line goes past
    float way;
    float speed; // of the middle along the edge

    for (i = 0; i < 3; i++) {
        end.u.values[i] = *fraction * line->u.values[i] + start->u.values[i];
        if (end.u.values[i] > half_size->u.values[i]) {
            corner.u.values[i] = half_size->u.values[i];
            outside_count++;
        } else if (end.u.values[i] < -half_size->u.values[i]) {
            corner.u.values[i] = -half_size->u.values[i];
            outside_count++;
        } else {
            corner.u.values[i] = 0.0f;
            axis = i;
        }
    }
    if (outside_count <= 1)
        return 1;

    // It starts in the larger box: then it may touch the edge or the corner already.
    if (*side == 0) {
        float distance = 0.0f;

        for (i = 0; i < 3; i++) {
            if (i != axis) {
                float way = start->u.values[i] - corner.u.values[i];
                distance += way * way;
            }
        }
        if (distance <= radius * radius)
            return 1;
    }

    if (outside_count == 3) {
        // Finds the first axis on which the line stops being outside of the box, and where. If it misses the ball around the corner, it can only hit the edge
        // along that axis.
        for (i = 0; i < 3; i++) {
            if (line->u.values[i] != 0.0f) {
                float reach = (corner.u.values[i] - end.u.values[i]) / line->u.values[i];

                if (reach >= 0.0f && (axis == -1 || reach < first)) {
                    first = reach;
                    axis = i;
                }
            }
        }
        along = 0.0f;
        square = 0.0f;
        distance = 0.0f;
        for (i = 0; i < 3; i++) {
            way = start->u.values[i] - corner.u.values[i];

            float speed = line->u.values[i];

            square += speed * speed;
            distance += way * way;
            along += way * speed;
        }
        if (along >= 0.0f)
            return 0;
        discriminant = along * along - square * (distance - radius * radius);
        first += *fraction;
        if (discriminant >= 0.0f) {
            float way = -(square * first + along);

            // It enters the ball before that.
            if (way <= 0.0f || discriminant >= (way *= way)) {
                axis = -1;
                goto found;
            }
        }
        corner.u.values[axis] = -corner.u.values[axis]; // the other end of the edge
    } else {
        // The end of the edge that the line goes to.
        corner.u.values[axis] = line->u.values[axis] > 0.0f ? half_size->u.values[axis] : -half_size->u.values[axis];
    }

    along = 0.0f;
    square = 0.0f;
    distance = 0.0f;
    for (i = 0; i < 3; i++) {
        if (i != axis) {
            way = start->u.values[i] - corner.u.values[i];

            float speed = line->u.values[i];

            square += speed * speed;
            distance += way * way;
            along += way * speed;
        }
    }
    if (along >= 0.0f)
        return 0;
    discriminant = along * along - square * (distance - radius * radius);
    if (discriminant < 0.0f)
        return 0;

    speed = *(line->u.values + axis);

    if (speed != 0.0f) {
        float rest = -(square * ((corner.u.values[axis] - end.u.values[axis]) / speed + *fraction) + along);

        if (rest <= 0.0f || discriminant >= (rest *= rest)) {
            // It enters the cylinder before the end of the edge, but it must not do so before the beginning.
            rest = -(square * first + along);
            if (rest < 0.0f || discriminant > (rest *= rest))
                return 0;
        } else {
            // It is past the end of the edge by then: only the ball around the corner there is left.
            way = *(start->u.values + axis) - corner.u.values[axis];
            square += speed * speed;
            distance += way * way;
            along += way * speed;
            discriminant = along * along - square * (distance - radius * radius);
            if (discriminant < 0.0f)
                return 0;
            axis = -1;
        }
    }

found:
    first = (-along - RS_sqrt(discriminant)) / square;
    if (first > 1.0f)
        return 0;
    *fraction = first;
    *side = BOX_SIDE_EDGE;
    for (i = 0; i < 3; i++)
        place->u.values[i] = i != axis ? corner.u.values[i] : first * line->u.values[i] + start->u.values[i];
    return 1;
}

// Looks for the place on the surface of a box that is the closest to a place, and in which direction that place is from there. If the place is outside on
// more than one axis, and not too close to tell, it returns 1, and normal is in the space that the axes of the box are in. Else normal is the same as
// side, in the space of the box.
int RS_boxFindClosestPoint(Vec3 *place, Vec3 *side, Vec3 *normal, const Vec3 *start, const Vec3 *axes, const Vec3 *center, const Vec3 *half_size,
    const Vec3 *box_start)
{
    Vec3 closest; // in the space of the box
    Vec3 depth; // how far outside of the box it is on each axis; below 0: inside
    int is_direction = 0;
    int inside_axis = 0;
    int axis = 0; // the one of the side
    int outside_count = 0;

    for (int i = 0; i < 3; i++) {
        if (box_start->u.values[i] > half_size->u.values[i]) {
            closest.u.values[i] = half_size->u.values[i];
            outside_count++;
            axis = i;
        } else if (box_start->u.values[i] < -half_size->u.values[i]) {
            closest.u.values[i] = -half_size->u.values[i];
            outside_count++;
            axis = i;
        } else {
            closest.u.values[i] = box_start->u.values[i];
            inside_axis = i;
        }
    }

    side->RS_set(0.0f, 0.0f, 0.0f);
    if (outside_count) {
        RS_LEAVE_BOX(*place, axes, center, closest);
        if (outside_count == 1) {
            *(side->u.values + axis) = closest.u.values[axis] >= 0.0f ? 1.0f : -1.0f;
            *normal = *side;
        } else {
            depth.u.values[0] = RS_abs(box_start->u.values[0]) - half_size->u.values[0];
            depth.u.values[1] = RS_abs(box_start->u.values[1]) - half_size->u.values[1];
            depth.u.values[2] = RS_abs(box_start->u.values[2]) - half_size->u.values[2];
            if (outside_count == 2) {
                int other_axis;

                if (inside_axis == 0) {
                    axis = 1;
                    other_axis = 2;
                } else if (inside_axis == 1) {
                    axis = 0;
                    other_axis = 2;
                } else {
                    axis = 0;
                    other_axis = 1;
                }
                if (depth.u.values[axis] < depth.u.values[other_axis])
                    axis = other_axis;
            } else {
                axis = depth.u.values[0] > depth.u.values[1] ? (depth.u.values[0] > depth.u.values[2] ? 0
                                                                : 2) : (depth.u.values[1] > depth.u.values[2] ? 1 : 2);
            }
            *(side->u.values + axis) = closest.u.values[axis] >= 0.0f ? 1.0f : -1.0f;
            normal->RS_setDifference(*start, *place);
            if (RS_vec3Normalize(normal) < 0.000001f)
                *normal = *side;
            else
                is_direction = 1;
        }
    } else {
        depth.u.values[0] = RS_abs(box_start->u.values[0]) - half_size->u.values[0];
        depth.u.values[1] = RS_abs(box_start->u.values[1]) - half_size->u.values[1];
        depth.u.values[2] = RS_abs(box_start->u.values[2]) - half_size->u.values[2];
        axis = depth.u.values[0] > depth.u.values[1] ? (depth.u.values[0] > depth.u.values[2] ? 0
                                                        : 2) : (depth.u.values[1] > depth.u.values[2] ? 1 : 2); // the nearest side

        float size = half_size->u.values[axis];

        if (closest.u.values[axis] < 0.0f)
            size = -size;
        closest.u.values[axis] = size;
        *(side->u.values + axis) = closest.u.values[axis] >= 0.0f ? 1.0f : -1.0f;
        *normal = *side;
        RS_LEAVE_BOX(*place, axes, center, closest);
    }
    return is_direction;
}

// Whether something with a radius that moves along a line really hits a box that is not turned, after RS_rayHitsGrownBox has found that it hits the box that is
// larger by the radius.
int RS_sweepHitsBox(const Vec3 *start, const Vec3 *direction, const float length, float radius, const Vec3 *low, const Vec3 *high,
                    const BoxHit *box_hit)
{
    Vec3 edge_place;
    Vec3 center;
    Vec3 half_size;
    Vec3 box_start;
    Vec3 line;
    float fraction = box_hit->fraction;
    int side = box_hit->side;

    half_size.RS_setScaledDifference(*high, *low, 0.5f);
    center.RS_setSum(*low, half_size);
    line.RS_setScaled(*direction, length);
    box_start.RS_setDifference(*start, center);
    return RS_sweepHitsRoundedBox(&box_start, &line, radius, &half_size, &edge_place, &fraction, &side);
}
