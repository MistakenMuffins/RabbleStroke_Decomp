#include "graphics/view.h"
#include "math_asm.h"
#include "portals/portals.h"
#include "weapons/laser.h"

// Works out the plane that an opening is in: its normal, a point and the distance.
void RS_portalCalcPlane(Portals *portals, Portal *portal)
{
    const PortalShape *shape = &portals->portal_shapes[portal->based_on];
    Room *room = &portals->rooms[portal->host_sector];
    Matrix34 *portal_matrix = &portals->portal_matrices[portal->matrix];
    Matrix34 matrix;

    RS_mtxGetColumn(&portal->normal, 2, *portal_matrix);
    fn_8003E8E0(&portal->normal, room->matrix, &portal->normal);

    const Vec2 *point = &portals->points[shape->points[0]];

    portal->point.RS_set(point->values[0], point->values[1], 0.0f);
    PSMTXConcat(matrix, room->matrix, *portal_matrix);
    PSMTXMultVec(&portal->point, matrix, &portal->point);
    if (portal->flags & PORTAL_PF_IS_REVERSED)
        portal->normal.RS_setNegative(portal->normal);
    portal->distance = portal->normal.u.values[0] * portal->point.u.values[0] + portal->normal.u.values[1] * portal->point.u.values[1]
        + portal->normal.u.values[2] * portal->point.u.values[2];
}

// Works out which part of the picture an opening is in. Returns 0 if it is not in the picture at all or is seen from behind.
// What is behind the camera is cut off, so that it is not turned upside down by the projection.
int RS_portalGetWindow(PortalWindow *result, Portals *portals, ViewCamera *camera, const Portal *portal, Room *room, int is_start, int ignores_side)
{
    Vec3 point;
    Vec3 first;
    Vec3 last;
    Vec3 seen; // the point, or where the edge that leads to it is cut off
    Matrix34 matrix;
    unsigned int i;
    const PortalShape *shape = &portals->portal_shapes[portal->based_on];
    const float (*projection)[4] = camera->projection;
    int last_behind = 0;
    int first_behind = 0;
    int is_behind = 0;

    if (!ignores_side) {
        const Vec3 &place = camera->position;
        float distance = RS_dotPlain(portal->normal, place) - portal->distance;

        if (is_start && RS_abs(distance) < 0.01f) {
            result->left = result->bottom = -1.0f;
            result->right = result->top = 1.0f;
            return 1;
        }
        if (distance < 0.0f)
            return 0;
    }

    PSMTXConcat(matrix, room->matrix, portals->portal_matrices[portal->matrix]);
    PSMTXConcat(matrix, camera->view_matrix[1], matrix);

    int is_last_edge = 0;
    float bottom = 1000000.0f;
    float top = -1000000.0f;
    float left = bottom;
    float right = top;

    // The last edge goes through the parts for the point and for the cut once more, by jumping back to them.
    for (i = 0; i < shape->num_points; i++) {
        const Vec2 *corner = &portals->points[shape->points[i]];
        int is_cut;

        point.RS_set(corner->values[0], corner->values[1], 0.0f);
        PSMTXMultVec(&point, matrix, &point);
        is_behind = point.u.values[2] > -0.00001f;
        seen = point;
        is_cut = 0;
        if (!is_behind) {
include_point:
            float factor = -1.0f / seen.u.values[2];
            float x = projection[0][0] * seen.u.values[0] * factor;
            float y = -projection[1][1] * seen.u.values[1] * factor;

            if (x < left)
                left = x;
            if (y < bottom)
                bottom = y;
            if (x > right)
                right = x;
            if (y > top)
                top = y;
            if (is_last_edge)
                goto done;
            if (is_cut)
                goto next;
        }
        if (i) {
            if (is_behind != last_behind) {
cut_edge:
                float part = (-0.00001f - last.u.values[2]) / (point.u.values[2] - last.u.values[2]);

                seen.RS_set(last.u.values[0] + part * (point.u.values[0] - last.u.values[0]),
                            last.u.values[1] + part * (point.u.values[1] - last.u.values[1]), -0.00001f);
                is_cut = 1;
                goto include_point;
            }
        } else {
            first = point;
            first_behind = is_behind;
        }
next:
        last = point;
        last_behind = is_behind;
    }
    if (first_behind != last_behind) {
        point = first;
        is_last_edge = 1;
        goto cut_edge;
    }

done:
    if (right <= -1.0f || left >= 1.0f || top <= -1.0f || bottom >= 1.0f)
        return 0;
    result->left = RS_maxPlain(left, -1.0f);
    result->bottom = RS_maxPlain(bottom, -1.0f);
    result->right = RS_minPlain(right, 1.0f);
    result->top = RS_minPlain(top, 1.0f);
    return 1;
}

// Closes or opens the way through an opening, from both sides, and also in the reflection of the rooms.
void RS_portalSetClosed(Portal *portal, int is_closed)
{
    if (!portal)
        return;

    Portals *portals = current_portals;
    Portal *other_side = &portals->portals[portal->leads_to_portal];

    if (is_closed) {
        portal->flags |= PORTAL_PF_IS_CLOSED;
        other_side->flags |= PORTAL_PF_IS_CLOSED;
    } else {
        portal->flags &= ~PORTAL_PF_IS_CLOSED;
        other_side->flags &= ~PORTAL_PF_IS_CLOSED;
    }

    if (portal->mirror_copy != PORTAL_LT_UNCONNECTED) {
        portal = &portals->portals[portal->mirror_copy];
        other_side = &portals->portals[other_side->mirror_copy];
        if (is_closed) {
            portal->flags |= PORTAL_PF_IS_CLOSED;
            other_side->flags |= PORTAL_PF_IS_CLOSED;
        } else {
            portal->flags &= ~PORTAL_PF_IS_CLOSED;
            other_side->flags &= ~PORTAL_PF_IS_CLOSED;
        }
    }
}

// Finds the opening between two rooms that is nearest to a place.
Portal *RS_portalsFindNearest(Portals *portals, const Vec3 *place)
{
    float nearest_distance = 1.0e9f;
    unsigned int nearest = 0;
    Portal *portal = portals->portals;

    for (unsigned int i = 0; i < portals->num_portals; i++, portal++) {
        if (portal->flags & (PORTAL_PF_UNK_2 | PORTAL_PF_IS_REVERSED))
            continue;

        const Room *room = &portals->rooms[portal->host_sector];
        Vec3 center;

        if ((room->flags & PORTAL_SF_IS_REFLECTIVE_GEOM) || portal->leads_to == PORTAL_LT_UNCONNECTED)
            continue;
        RS_portalGetCenter(&center, portals, portal);

        float distance = RS_vec3DistanceSquared(&center, place);

        if (distance < nearest_distance) {
            nearest_distance = distance;
            nearest = i;
        }
    }
    return &portals->portals[nearest];
}

// Where the middle of an opening is in the world.
void RS_portalGetCenter(Vec3 *result, Portals *portals, const Portal *portal)
{
    Room *room = &portals->rooms[portal->host_sector];
    const PortalShape *shape = &portals->portal_shapes[portal->based_on];

    fn_8003E710(result, room->matrix, portals->portal_matrices[portal->matrix], &shape->sphere.center);
}

// Where an opening is in the world and how it stands, with its z axis turned around.
void RS_portalGetMatrix(Matrix34 result, Portals *portals, const Portal *portal)
{
    Room *room = &portals->rooms[portal->host_sector];

    PSMTXConcat(result, room->matrix, portals->portal_matrices[portal->matrix]);
    result[0][2] = -result[0][2];
    result[1][2] = -result[1][2];
    result[2][2] = -result[2][2];
}
