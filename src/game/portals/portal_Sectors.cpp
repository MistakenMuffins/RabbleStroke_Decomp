#include "graphics/view.h"
#include "math_asm.h"
#include "models/model.h"
#include "portals/portals.h"
#include "shading/projected_light.h"

// Works out how large a room is in the world, from the box of its model and the corners of its openings.
void RS_roomCalcBounds(Portals *portals, Room *room)
{
    PropModel *model = &portals->models[room->model];
    RoomBounds *bounds = &room->bounds;
    Vec3 corner;
    Sphere sphere;
    BoundingBox box;
    unsigned int i;

    RS_modelInstanceGetBox(model->model, &box);
    bounds->box.minimum.RS_set(1.0e9f, 1.0e9f, 1.0e9f);
    bounds->box.maximum.RS_set(-1.0e9f, -1.0e9f, -1.0e9f);
    bounds->floor_height = 1.0e9f;
    for (i = 0; i < 8; i++) {
        corner.u.values[0] = i & 1 ? box.minimum.u.values[0] : box.maximum.u.values[0];
        corner.u.values[1] = i & 2 ? box.minimum.u.values[1] : box.maximum.u.values[1];
        corner.u.values[2] = i & 4 ? box.minimum.u.values[2] : box.maximum.u.values[2];
        PSMTXMultVec(&corner, room->matrix, &corner);
        ROOM_BOUNDS_INCLUDE(bounds, corner);
    }

    float floor_height = box.maximum.u.values[1];

    if (floor_height > box.minimum.u.values[1])
        floor_height = box.minimum.u.values[1];
    bounds->floor_height = floor_height + room->matrix[1][3];

    for (i = 0; i < room->num_portals; i++) {
        Portal *portal = &portals->portals[i + room->portal_index];
        PortalShape *shape = &portals->portal_shapes[portal->based_on];
        Matrix34 matrix;

        PSMTXConcat(matrix, room->matrix, portals->portal_matrices[portal->matrix]);
        for (unsigned int j = 0; j < shape->num_points; j++) {
            const Vec2 *point = &portals->points[shape->points[j]];
            Vec3 place;

            place.RS_set(point->values[0], point->values[1], 0.0f);
            PSMTXMultVec(&place, matrix, &place);
            ROOM_BOUNDS_INCLUDE(bounds, place);
        }
    }

    RS_modelInstanceGetLocalSphere(model->model, &sphere);
    bounds->sphere.radius = sphere.radius;
    PSMTXMultVec(&bounds->sphere.center, room->matrix, &sphere.center);
}

// Draws a room of the levels that are made of rooms, with the lights that reach it. One that is far away is drawn
// more transparent.
void RS_roomDraw(Portals *portals, Room *room, float distance, int effect)
{
    PropModel *model = &portals->models[room->model];
    int instance = model->model;
    int flags = 0x20000420;
    Matrix34 matrix;

    if (room->flags & PORTAL_SF_UNK_1)
        flags = 0x20000620;
    if (room->flags & PORTAL_SF_UNK_2)
        flags |= 0x400008;
    if (portals->data->flags & PORTALS_UNK_200)
        flags |= 2;

    if (!(room->flags & PORTAL_SF_IS_REFLECTIVE_GEOM)) {
        RS_mtxFromScale(matrix, portals->data->scale);
        PSMTXConcat(matrix, room->matrix, matrix);
    } else {
        __builtin_memcpy(matrix, room->matrix, sizeof(matrix));
    }

    unsigned int lights = RS_roomSetLights(room->index, 1);

    if (room->flags & PORTAL_SF_IS_REFLECTIVE_GEOM) {
        if (model->flags & PROP_HAS_GLOW)
            model->glow->color.a = 255;
        RS_renderStateSetAlphaScale(0, 2);
        RS_modelInstanceDraw(instance, 0, 0, matrix, flags, 0.0f, 0);
        RS_renderStateSetAlphaScale(0, 0);
        if (model->flags & PROP_HAS_GLOW)
            model->glow->color.a = 0;
    } else {
        bool is_fading = false;

        if (distance > portals->data->fade_distance && !(portals->data->flags & PORTALS_NO_FADING)) {
            float opacity = distance - portals->data->fade_distance;

            opacity /= portals->data->fade_distance * 0.7f;
            opacity = 1.0f - RS_min(opacity, 1.0f);

            if (opacity > 0.0f && opacity < 1.0f) {
                is_fading = true;
                shading_state->bump_scale = opacity;
            }
        }

        if (effect) {
            RS_portalFxFlashShield(model, room, effect);
            RS_modelInstanceDraw(instance, 1, 0, matrix, flags | 0x40, 0.0f, 0);
        } else {
            RS_modelInstanceDraw(instance, 0, 0, matrix, flags, 0.0f, 0);
        }

        if (is_fading)
            shading_state->bump_scale = 1.0f;
    }

    RS_lightListUnpack(RS_worldLightsGetList(), lights);
}

// Makes a box from the size of a room, to compare it with others that are turned.
void RS_roomGetBox(PortalBox *result, const Room *room)
{
    result->axes[0] = x_vector;
    result->axes[1] = y_vector;
    result->axes[2] = z_vector;
    result->half_size.RS_setScaledDifference(room->bounds.box.maximum, room->bounds.box.minimum, 0.5f);
    result->center.RS_setScaledSum(room->bounds.box.maximum, room->bounds.box.minimum, 0.5f);
}

// Makes the four corners of an opening that takes all of a room's floor: its reflection is seen through it.
void RS_roomGetFloorCorners(Vec2 *points, Portals *portals, const Room *room)
{
    PropModel *model = &portals->models[room->model];
    BoundingBox box;

    RS_modelInstanceGetBox(model->model, &box);
    box.maximum.u.values[1] = 0.0f;
    box.minimum.u.values[1] = 0.0f;
    points[0].values[0] = box.minimum.u.values[0];
    points[0].values[1] = box.minimum.u.values[2];
    points[1].values[0] = box.minimum.u.values[0];
    points[1].values[1] = box.maximum.u.values[2];
    points[2].values[0] = box.maximum.u.values[0];
    points[2].values[1] = box.maximum.u.values[2];
    points[3].values[0] = box.maximum.u.values[0];
    points[3].values[1] = box.minimum.u.values[2];
}

// Finds the room that a place is in, or 0, by looking at all of them.
Room *RS_portalsFindRoomWithoutGrid(Portals *portals, const Vec3 *place)
{
    for (unsigned int i = 0; i < portals->num_sectors; i++) {
        if (RS_roomContainsPoint(&portals->rooms[i], place, 0.0f))
            return &portals->rooms[i];
    }
    return 0;
}

// Whether a place is in a room, or not farther outside of it than a margin.
int RS_roomContainsPoint(const Room *room, const Vec3 *place, float margin)
{
    const RoomBounds *bounds = &room->bounds;

    margin += 0.01f;
    if (place->u.values[0] < bounds->box.minimum.u.values[0] - margin || place->u.values[1] < bounds->box.minimum.u.values[1] - margin
        || place->u.values[2] < bounds->box.minimum.u.values[2] - margin)
        return 0;
    if (place->u.values[0] > bounds->box.maximum.u.values[0] + margin || place->u.values[1] > bounds->box.maximum.u.values[1] + margin
        || place->u.values[2] > bounds->box.maximum.u.values[2] + margin)
        return 0;
    return 1;
}

// Turns on the light and the projectors that shine into a room, and returns the lights that were on before.
unsigned int RS_roomSetLights(int number, int is_directional)
{
    LightList *lights = RS_worldLightsGetList();
    unsigned int old_lights = RS_lightListPack(lights);

    if (number >= 0) {
        Portals *portals = current_portals;
        const Room *room = &portals->rooms[number];
        ProjectedLight *light = RS_lightmapsGetProjectedLight(number);

        if (light) {
            RS_projectedLightSetDirectionalFlag(light, room->flags & PORTAL_SF_UNK_20 ? is_directional : 0);
            RS_lightListAdd(lights, light);
        }
        if (portals->data->projectors)
            portals->data->projectors->RS_addRoomLights(lights, number);
    }
    return old_lights;
}
