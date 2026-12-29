#include "characters/character.h"
#include "effects/con_trail.h"
#include "effects/effect_params.h"
#include "effects/fx.h"
#include "effects/fx_events.h"
#include "graphics/image.h"
#include "graphics/view.h"
#include "graphics_library.h"
#include "hud/target_computer.h"
#include "math_asm.h"
#include "objects/object.h"
#include "shading/tev.h"
#include "weapons/laser.h"
#include "weapons/rocket.h"

// Where a corner of the trail is at one of its points: x to the side and y up from there.
#define RS_SET_TRAIL_CORNER(corner, point, x, y) \
    (corner).u.values[0] = (x) * (point).side.u.values[0] + (point).position.u.values[0] + (y) * (point).up.u.values[0]; \
    (corner).u.values[1] = (x) * (point).side.u.values[1] + (point).position.u.values[1] + (y) * (point).up.u.values[1]; \
    (corner).u.values[2] = (x) * (point).side.u.values[2] + (point).position.u.values[2] + (y) * (point).up.u.values[2]

#define RS_WRITE_TRAIL_VERTEX(corner, color) \
    RS_writePosition((corner).u.values[0], (corner).u.values[1], (corner).u.values[2]); \
    RS_writeColor((color).r, (color).g, (color).b, (color).a)

// Makes the numbers of the points, which are whole, 256 times smaller.
static const float texture_scale[2][4] = {{1.0f / 256.0f, 0.0f, 0.0f, 0.0f}, {0.0f, 1.0f / 256.0f, 0.0f, 0.0f}};

// Puts one of the points of a con trail where its object is now, or the part of it that has the trail.
void RS_conTrailSetPoint(ConTrail *trail, int index, R3Object *object)
{
    Transform node_transform;
    const Transform *transform = &object->transform;

    if (trail->node == -1) {
        RS_toWorld(trail->points[index].position, *transform, trail->params->emitterOffset);
    } else {
        RS_modelGetNodeTransform(&node_transform, object->model_handle, transform, trail->node);
        RS_toWorld(trail->points[index].position, node_transform, trail->params->emitterOffset);
        transform = &node_transform;
    }

    if (trail->rot_loc_90 == (signed char)trail->flip_loc_hdg) {
        trail->points[index].side = transform->rotation[0];
        trail->points[index].up = transform->rotation[1];
    } else if (trail->flip_loc_hdg) {
        trail->points[index].side.RS_setNegative(transform->rotation[0]);
        trail->points[index].up = transform->rotation[1];
    } else {
        trail->points[index].side = transform->rotation[1];
        trail->points[index].up.RS_setNegative(transform->rotation[0]);
    }
}

// Updates a con trail: it gets new points where its owner is, and the old ones fade out. When the owner is gone all of it does.
void RS_conTrailUpdatePoints(ConTrail *trail, int place, float seconds)
{
    if (trail->owner != -1) {
        R3Object *object = RS_handleToObject(trail->owner);

        if (object && !trail->is_stopping) {
            RS_conTrailSetPoint(trail, trail->newest, object);
            trail->points[trail->newest].life = 1.0f;
            if (trail->is_textured) {
                trail->texture_matrix[1][3] -= trail->params->texShiftSpeed * seconds;
                if (trail->texture_matrix[1][3] < 0.0f)
                    trail->texture_matrix[1][3] += 1.0f;
                else if (trail->texture_matrix[1][3] > 1.0f)
                    trail->texture_matrix[1][3] -= 1.0f;
            }
            trail->sample_time -= seconds;
            while (trail->sample_time <= 0.0f) {
                trail->sample_time += trail->params->sampleTime;
                trail->previous = trail->newest;
                trail->newest = (trail->newest + 1) % trail->num_points;
                trail->points[trail->newest] = trail->points[trail->previous];
                trail->points[trail->newest].is_torn = 0;
                if (trail->params->flatTrail && RS_randIntMax(100) < trail->odds_for_tear)
                    trail->points[trail->newest].is_torn = 1;
                trail->num_used++;
                if (trail->num_used >= trail->num_points)
                    trail->num_used = trail->num_points;
            }
        } else {
            trail->owner = -1;
        }
    } else {
        trail->fade -= seconds * 2.0f;
        if (trail->fade <= 0.0f) {
            trail->RS_stop();
            RS_placeListGiveBack(effect_trails.con_trail_places, place);
            return;
        }
    }

    int index = trail->previous;

    for (int i = 0; i < trail->num_used - 1; i++) {
        if ((trail->points[index].life -= seconds * trail->params->ageTimeScale) < 0.0f)
            trail->points[index].life = 0.0f;
        if (--index < 0)
            index = trail->num_used - 1;
    }
}

// Prepares the graphics chip for drawing con trails: only with the colors of their points, or with a texture too.
void RS_conTrailSetupDraw(int is_textured)
{
    RS_shadingResetMaterial(shading_state);
    if (!is_textured) {
        GXSetNumTevStages(1);
        setTevColor(0, 15, 15, 15, 10, 0, 0, 1, 0, 0);
        setTevAlpha(0, 7, 7, 7, 5, 0, 0, 1, 0, 0);
        fn_7F63B978(0, 255, 255, 4);
        GXSetBlendMode(1, 4, 1, 0);
        GXSetZMode(1, 3, 0);
        GXSetZCompLoc(1);
        GXSetNumChans(1);
        fn_7F63965C(4, 0, 1, 1, 0, 0, 2);
        GXClearVtxDesc();
        GXSetVtxDesc(9, 1);
        GXSetVtxDesc(11, 1);
        GXSetVtxAttrFmt(0, 9, 1, 4, 0);
        GXSetVtxAttrFmt(0, 11, 1, 5, 0);
        GXLoadPosMtxImm(current_view->camera->view_matrix[0], 0);
        GXSetCurrentMtx(0);
        GXSetClipMode(0);
    } else {
        GXSetNumTevStages(2);
        fn_7F63B978(0, 0, 0, 4);
        fn_7F63B978(1, 1, 0, 4);
        setTevColor(0, 15, 8, 10, 15, 0, 0, 1, 0, 0);
        setTevAlpha(0, 7, 4, 5, 7, 0, 0, 1, 0, 0);
        setTevColor(1, 15, 8, 10, 0, 0, 0, 1, 0, 0);
        setTevAlpha(1, 7, 4, 5, 0, 0, 0, 1, 0, 0);
        GXSetNumTexGens(2);
        GXLoadTexMtxImm((float (*)[4])texture_scale, 30, 1);
        GXSetTexCoordGen2(0, 1, 4, 30, 0, 125);
        GXSetTexCoordGen2(1, 1, 4, 33, 0, 125);
        GXSetBlendMode(1, 4, 1, 0);
        GXSetZMode(1, 3, 0);
        GXSetZCompLoc(1);
        GXSetCullMode(0);
        GXSetNumChans(1);
        fn_7F63965C(4, 0, 1, 1, 0, 0, 2);
        GXClearVtxDesc();
        GXSetVtxDesc(9, 1);
        GXSetVtxDesc(11, 1);
        GXSetVtxDesc(13, 1);
        GXSetVtxAttrFmt(0, 9, 1, 4, 0);
        GXSetVtxAttrFmt(0, 11, 1, 5, 0);
        GXSetVtxAttrFmt(0, 13, 1, 0, 0);
        GXLoadPosMtxImm(current_view->camera->view_matrix[0], 0);
        GXSetCurrentMtx(0);
        fn_7F63A210(&effect_trails.con_trail_texture, 0);
        GXSetClipMode(0);
    }
}

// The same for a flat trail.
inline void RS_setTrailCorner(Vec3 &corner, const ConTrail *trail, int index, const Vec3 &offset)
{
    RS_SET_TRAIL_CORNER(corner, trail->points[index], offset.u.values[0], offset.u.values[1]);
}

// All corners of a round trail at one of its points.
inline void RS_setRoundCorners(Vec3 *corners, const ConTrail *trail, int index, float size)
{
    int count = trail->tessel_level;
    const Vec2 *polygon = con_trail_polygons[count - 3];

    for (int i = 0; i < count; i++) {
        RS_SET_TRAIL_CORNER(corners[i], trail->points[index], polygon[i].values[0] * size, polygon[i].values[1] * size);
    }
}

// The two edges of a flat trail that faces the camera, at one of its points.
inline void RS_setFacingEdges(Vec3 &left, Vec3 &right, const ConTrail *trail, int index, float size)
{
    ViewCamera *camera = current_view->camera;
    float (*view_matrix)[4] = camera->view_matrix[0];
    float (*facing_matrix)[4] = camera->facing_matrix[0];
    Vec3 forward;
    Vec3 place;
    Vec3 across;

    RS_vec3Cross(&forward, &trail->points[index].side, &trail->points[index].up);
    fn_8003E978(&place, &forward, view_matrix, &trail->points[index].position, &forward);
    RS_vec3Cross(&across, &forward, &place);
    across.u.values[2] = 0.0f;
    fn_8003EEF8(&across);
    forward.RS_setAlong(place, across, -size);
    PSMTXMultVec(&left, facing_matrix, &forward);
    forward.RS_setAlong(place, across, size);
    PSMTXMultVec(&right, facing_matrix, &forward);
}

// Draws a con trail, from its newest point to its oldest: a flat one as a strip, which can turn towards the camera, or a round one as a tube with both
// ends closed. Its width and its color change along the way.
void RS_conTrailDraw(ConTrail *trail)
{
    if (trail->num_used > 1) {
        int ring = 0;
        Vec3 rings[2][trail->tessel_level]; // the corners at a point and those at the next one, in turn
        Color colors[2];
        Vec3 offset;

        if (trail->params->flatTrail)
            GXSetCullMode(0);
        else
            GXSetCullMode(2);

        offset.RS_clear();

        int index = trail->newest;
        float size_step = (trail->params->sizeAtEnd - trail->params->sizeAtFront) / (trail->num_used - 1);
        float size = trail->params->sizeAtFront;
        float next_size;

        for (int i = 0; i < trail->num_used - 1; i++) {
            int next_ring = ring ^ 1;
            int next = index - 1;

            if (next < 0)
                next += trail->num_used;

            next_size = size + size_step;

            if (i == 0) {
                RS_fxColorRowGet(&colors[ring], &trail->params->col01, trail->params->numColors, 0,
                                 (1.0f - trail->points[index].life) * trail->params->numColors);
                colors[ring].a = (u8)(colors[ring].a * trail->fade * trail->strength);
            }
            RS_fxColorRowGet(&colors[next_ring], &trail->params->col01, trail->params->numColors, 0,
                             (1.0f - trail->points[next].life) * trail->params->numColors);
            colors[next_ring].a = (u8)(colors[next_ring].a * trail->fade * trail->strength);

            if (trail->params->flatTrail) {
                if (trail->params->flatFacesCamera) {
                    if (i == 0)
                        RS_setFacingEdges(rings[ring][0], rings[ring][1], trail, index, size);
                    RS_setFacingEdges(rings[next_ring][0], rings[next_ring][1], trail, next, next_size);
                } else {
                    if (i == 0) {
                        offset.u.values[0] = -size;
                        RS_setTrailCorner(rings[ring][0], trail, index, offset);
                        offset.u.values[0] = size;
                        RS_setTrailCorner(rings[ring][1], trail, index, offset);
                    }
                    offset.u.values[0] = -next_size;
                    RS_setTrailCorner(rings[next_ring][0], trail, next, offset);
                    offset.u.values[0] = next_size;
                    RS_setTrailCorner(rings[next_ring][1], trail, next, offset);
                }
                if (trail->points[index].is_torn)
                    colors[next_ring].a = 0;
                if (!trail->is_textured) {
                    GXSetClipMode(0);
                    GXBegin(128, 0, 4);
                    RS_WRITE_TRAIL_VERTEX(rings[ring][0], colors[ring]);
                    RS_WRITE_TRAIL_VERTEX(rings[ring][1], colors[ring]);
                    RS_WRITE_TRAIL_VERTEX(rings[next_ring][1], colors[next_ring]);
                    RS_WRITE_TRAIL_VERTEX(rings[next_ring][0], colors[next_ring]);
                } else {
                    GXLoadTexMtxImm(trail->texture_matrix, 33, 1);
                    GXBegin(128, 0, 4);
                    RS_WRITE_TRAIL_VERTEX(rings[ring][0], colors[ring]);
                    RS_writeSignedTexCoord(0, 0);
                    RS_WRITE_TRAIL_VERTEX(rings[ring][1], colors[ring]);
                    RS_writeSignedTexCoord(-1, 0);
                    RS_WRITE_TRAIL_VERTEX(rings[next_ring][1], colors[next_ring]);
                    RS_writeSignedTexCoord(-1, -1);
                    RS_WRITE_TRAIL_VERTEX(rings[next_ring][0], colors[next_ring]);
                    RS_writeSignedTexCoord(0, -1);
                }
            } else {
                if (i == 0)
                    RS_setRoundCorners(rings[ring], trail, index, size);
                RS_setRoundCorners(rings[next_ring], trail, next, next_size);
                GXSetClipMode(0);
                GXBegin(152, 0, (u16)((trail->tessel_level << 1) + 2));
                for (int j = 0; j < trail->tessel_level; j++) {
                    RS_WRITE_TRAIL_VERTEX(rings[next_ring][j], colors[next_ring]);
                    RS_WRITE_TRAIL_VERTEX(rings[ring][j], colors[ring]);
                }
                RS_WRITE_TRAIL_VERTEX(rings[next_ring][0], colors[next_ring]);
                RS_WRITE_TRAIL_VERTEX(rings[ring][0], colors[ring]);
                if (i == 0) {
                    GXBegin(160, 0, (u16)trail->tessel_level);
                    for (int j = trail->tessel_level - 1; j >= 0; j--) {
                        RS_WRITE_TRAIL_VERTEX(rings[ring][j], colors[ring]);
                    }
                } else if (i == trail->num_used - 2) {
                    GXBegin(160, 0, (u16)trail->tessel_level);
                    for (int j = 0; j < trail->tessel_level; j++) {
                        RS_WRITE_TRAIL_VERTEX(rings[next_ring][j], colors[next_ring]);
                    }
                }
            }

            index = next;
            size = next_size;
            ring ^= 1;
        }
    }
}

// Updates the glow behind a proton torpedo: it stays with its owner, and when that is gone it gets shorter and fades out.
void RS_torpedoTrailUpdate(TorpedoTrail *trail, float seconds, int place)
{
    if (trail->owner != -1) {
        R3Object *object = RS_handleToObject(trail->owner);

        if (object) {
            for (int i = 0; i < trail->num_glows; i++) {
                trail->glows[i].time -= seconds;
                if (trail->glows[i].time <= 0.0f)
                    trail->RS_startGlow(i);
            }
            if (trail->num_glows < TorpedoTrail::MAX_GLOWS) {
                trail->RS_startGlow(trail->num_glows);
                trail->num_glows++;
            }
            trail->transform = object->transform;
            trail->length_scale += seconds;
            if (trail->length_scale > 1.0f)
                trail->length_scale = 1.0f;
            trail->age += seconds * 0.5f;
            if (trail->age > 1.0f)
                trail->age = 1.0f;
        } else {
            trail->owner = -1;
        }
    } else {
        trail->length_scale -= seconds * 2.0f;
        trail->alpha -= seconds * 1024.0f;
        int is_over = trail->length_scale <= 0.0f;
        if (trail->alpha <= 0.0f)
            is_over = 1;
        if (is_over)
            RS_placeListGiveBack(effect_trails.pool_2c.used, place);
    }
}

// Prepares the graphics chip for drawing the engine glows of proton torpedoes: additive, with a color per vertex and one
// texture, and without writing to the z buffer.
void RS_torpedoTrailSetupDraw()
{
    RS_shadingResetMaterial(shading_state);

    GXSetNumTevStages(1);
    fn_7F63B978(0, 0, 0, 4);
    setTevColor(0, 15, 8, 10, 15, 0, 0, 1, 0, 0);
    setTevAlpha(0, 7, 4, 5, 7, 0, 0, 1, 0, 0);
    GXSetNumTexGens(1);
    GXSetTexCoordGen2(0, 1, 4, 60, 0, 125);

    GXSetBlendMode(1, 4, 1, 0);
    GXSetZMode(1, 3, 0);
    GXSetZCompLoc(1);
    GXSetCullMode(0);
    GXSetNumChans(1);
    fn_7F63965C(4, 0, 1, 1, 0, 0, 2);

    GXClearVtxDesc();
    GXSetVtxDesc(9, 1);
    GXSetVtxDesc(11, 1);
    GXSetVtxDesc(13, 1);
    GXSetVtxAttrFmt(0, 9, 1, 4, 0);
    GXSetVtxAttrFmt(0, 11, 1, 5, 0);
    GXSetVtxAttrFmt(0, 13, 1, 0, 0);
    GXSetCurrentMtx(60);

    fn_7F63A210(&effect_trails.pool_2c.texture, 0);
    GXSetClipMode(0);
}

// Draws the glow behind a proton torpedo: strips that point backwards and turn to the camera, and also as dots for someone who looks along them.
void RS_torpedoTrailDraw(TorpedoTrail *trail)
{
    Vec3 place;
    Vec3 direction;
    Vec3 side;
    Vec3 tail;
    ViewCamera *camera = current_view->camera;
    float distance = RS_vec3Distance(&trail->transform.position, &camera->draw_position) * camera->distance_factor;
    float (*matrix)[4] = camera->view_matrix[0];
    float size = RS_clamp(RS_getSeenDistance(trail->transform.position) * 0.01f, 0.0f, 8.0f);

    if (size < 1.0f)
        size = 1.0f;

    float length = size > 1.0f ? (size - 1.0f) * 0.5f + 1.0f : size;

    length *= trail->length_scale;

    float half = length * 17.5f;

    place.RS_setBehind(trail->transform.position, trail->transform.rotation[2], half);
    size *= RS_clamp(1.0f / (trail->age * trail->age), 1.0f, 5.0f);
    if (!RS_sphereInView(&place, half, &current_view->camera->planes))
        return;

    fn_8003E978(&place, &direction, matrix, &trail->transform.position, &trail->transform.rotation[2]);

    float dot = direction.RS_dot(place);
    float cosine = dot / RS_vec3Length(&place);
    int is_end_seen = 0;

    if (cosine >= 0.996f)
        is_end_seen = distance < 3000.0f;

    float fade = 1.0f;

    if (distance >= 2000.0f)
        fade -= (distance - 2000.0f) * 0.001f;
    if (is_end_seen) {
        GXSetPointSize((unsigned char)(fade * 24.0f), 5);
        GXEnableTexOffsets(0, 0, 1);
    }

    unsigned char alpha = (unsigned char)trail->alpha;

    for (int i = 0; i < trail->num_glows; i++) {
        place.u.values[0] = trail->transform.rotation[0].u.values[0] * trail->glows[i].place.u.values[0] + trail->transform.position.u.values[0]
            + trail->transform.rotation[1].u.values[0] * trail->glows[i].place.u.values[1] + trail->transform.rotation[2].u.values[0] * trail->glows[i].place.u.values[2];
        place.u.values[1] = trail->transform.rotation[0].u.values[1] * trail->glows[i].place.u.values[0] + trail->transform.position.u.values[1]
            + trail->transform.rotation[1].u.values[1] * trail->glows[i].place.u.values[1] + trail->transform.rotation[2].u.values[1] * trail->glows[i].place.u.values[2];
        place.u.values[2] = trail->transform.rotation[0].u.values[2] * trail->glows[i].place.u.values[0] + trail->transform.position.u.values[2]
            + trail->transform.rotation[1].u.values[2] * trail->glows[i].place.u.values[1] + trail->transform.rotation[2].u.values[2] * trail->glows[i].place.u.values[2];
        PSMTXMultVec(&place, matrix, &place);
        tail.RS_setBehind(place, direction, trail->glows[i].length * length);
        RS_vec3Cross(&side, &direction, &place);
        side.u.values[2] = 0.0f;
        fn_8003EEF8(&side);

        float width = trail->glows[i].width * size;

        side.u.values[0] *= width;
        side.u.values[1] *= width;
        GXBegin(0x80, 0, 4);
        RS_writePosition(place.u.values[0] - side.u.values[0], place.u.values[1] - side.u.values[1], place.u.values[2]);
        RS_writeColor(255, 255, 255, alpha);
        RS_writeTexCoord(0, 0);
        RS_writePosition(tail.u.values[0] - side.u.values[0], tail.u.values[1] - side.u.values[1], tail.u.values[2]);
        RS_writeColor(255, 255, 255, alpha);
        RS_writeTexCoord(1, 0);
        RS_writePosition(tail.u.values[0] + side.u.values[0], tail.u.values[1] + side.u.values[1], tail.u.values[2]);
        RS_writeColor(255, 255, 255, alpha);
        RS_writeTexCoord(1, 1);
        RS_writePosition(place.u.values[0] + side.u.values[0], place.u.values[1] + side.u.values[1], place.u.values[2]);
        RS_writeColor(255, 255, 255, alpha);
        RS_writeTexCoord(0, 1);
        if (is_end_seen) {
            GXBegin(0xb8, 0, 1);
            RS_writePosition(place.u.values[0], place.u.values[1], place.u.values[2]);
            RS_writeColor(255, 255, 255, alpha);
            RS_writeTexCoord(0, 0);
        }
    }
}

// Updates the glow behind Ralltiir's missile: it stays with its owner, and when that is gone it gets shorter and fades out.
void RS_missileTrailUpdate(MissileTrail *trail, float seconds, int place)
{
    if (trail->owner != -1) {
        R3Object *object = RS_handleToObject(trail->owner);

        if (object) {
            for (int i = 0; i < trail->num_glows; i++) {
                trail->glows[i].time -= seconds;
                if (trail->glows[i].time <= 0.0f)
                    trail->RS_startGlow(i);
            }
            if (trail->num_glows < MissileTrail::MAX_GLOWS) {
                trail->RS_startGlow(trail->num_glows);
                trail->num_glows++;
            }
            trail->transform = object->transform;
            trail->length_scale += seconds;
            if (trail->length_scale > 1.0f)
                trail->length_scale = 1.0f;
            trail->age += seconds * 0.5f;
            if (trail->age > 1.0f)
                trail->age = 1.0f;
        } else {
            trail->owner = -1;
        }
    } else {
        trail->length_scale -= seconds * 2.0f;
        trail->alpha -= seconds * 1024.0f;
        int is_over = trail->length_scale <= 0.0f;
        if (trail->alpha <= 0.0f)
            is_over = 1;
        if (is_over)
            RS_placeListGiveBack(effect_trails.pool_54.used, place);
    }
}

// Prepares the graphics chip for drawing the engine glows of proton torpedoes: additive, with a color per vertex and one texture, and without writing to the z buffer.
void RS_missileTrailSetupDraw()
{
    RS_shadingResetMaterial(shading_state);

    GXSetNumTevStages(1);
    fn_7F63B978(0, 0, 0, 4);
    setTevColor(0, 15, 8, 10, 15, 0, 0, 1, 0, 0);
    setTevAlpha(0, 7, 4, 5, 7, 0, 0, 1, 0, 0);
    GXSetNumTexGens(1);
    GXSetTexCoordGen2(0, 1, 4, 60, 0, 125);

    GXSetBlendMode(1, 4, 1, 0);
    GXSetZMode(1, 3, 0);
    GXSetZCompLoc(1);
    GXSetCullMode(0);
    GXSetNumChans(1);
    fn_7F63965C(4, 0, 1, 1, 0, 0, 2);

    GXClearVtxDesc();
    GXSetVtxDesc(9, 1);
    GXSetVtxDesc(11, 1);
    GXSetVtxDesc(13, 1);
    GXSetVtxAttrFmt(0, 9, 1, 4, 0);
    GXSetVtxAttrFmt(0, 11, 1, 5, 0);
    GXSetVtxAttrFmt(0, 13, 1, 0, 0);
    GXSetCurrentMtx(60);

    fn_7F63A210(&effect_trails.pool_54.texture, 0);
    GXSetClipMode(0);
}

// Draws the glow behind Ralltiir's missile: strips that point backwards and turn to the camera.
void RS_missileTrailDraw(MissileTrail *trail)
{
    Vec3 place;
    Vec3 direction;
    Vec3 side;
    Vec3 tail;
    ViewCamera *camera = current_view->camera;
    float (*matrix)[4] = camera->view_matrix[0];
    float size = RS_clamp(RS_getSeenDistance(trail->transform.position) * 0.01f, 0.0f, 2.0f);

    if (size < 1.0f)
        size = 1.0f;

    float length = size > 1.0f ? (size - 1.0f) * 0.5f + 1.0f : size;

    length *= trail->length_scale;

    float half = length * 75.0f;

    place.RS_setBehind(trail->transform.position, trail->transform.rotation[2], half);
    size *= RS_clamp(1.0f / (trail->age * trail->age), 1.0f, 5.0f);
    if (!RS_sphereInView(&place, half, &current_view->camera->planes))
        return;

    fn_8003E978(&place, &direction, matrix, &trail->transform.position, &trail->transform.rotation[2]);

    unsigned char alpha = (unsigned char)trail->alpha;

    for (int i = 0; i < trail->num_glows; i++) {
        place.u.values[0] = trail->transform.rotation[0].u.values[0] * trail->glows[i].place.u.values[0] + trail->transform.position.u.values[0]
            + trail->transform.rotation[1].u.values[0] * trail->glows[i].place.u.values[1] + trail->transform.rotation[2].u.values[0] * trail->glows[i].place.u.values[2];
        place.u.values[1] = trail->transform.rotation[0].u.values[1] * trail->glows[i].place.u.values[0] + trail->transform.position.u.values[1]
            + trail->transform.rotation[1].u.values[1] * trail->glows[i].place.u.values[1] + trail->transform.rotation[2].u.values[1] * trail->glows[i].place.u.values[2];
        place.u.values[2] = trail->transform.rotation[0].u.values[2] * trail->glows[i].place.u.values[0] + trail->transform.position.u.values[2]
            + trail->transform.rotation[1].u.values[2] * trail->glows[i].place.u.values[1] + trail->transform.rotation[2].u.values[2] * trail->glows[i].place.u.values[2];
        PSMTXMultVec(&place, matrix, &place);
        tail.RS_setBehind(place, direction, trail->glows[i].length * length);
        RS_vec3Cross(&side, &direction, &place);
        side.u.values[2] = 0.0f;
        fn_8003EEF8(&side);

        float width = trail->glows[i].width * size;

        side.u.values[0] *= width;
        side.u.values[1] *= width;
        GXBegin(0x80, 0, 4);
        RS_writePosition(place.u.values[0] - side.u.values[0], place.u.values[1] - side.u.values[1], place.u.values[2]);
        RS_writeColor(255, 255, 255, alpha);
        RS_writeTexCoord(0, 0);
        RS_writePosition(tail.u.values[0] - side.u.values[0], tail.u.values[1] - side.u.values[1], tail.u.values[2]);
        RS_writeColor(255, 255, 255, alpha);
        RS_writeTexCoord(1, 0);
        RS_writePosition(tail.u.values[0] + side.u.values[0], tail.u.values[1] + side.u.values[1], tail.u.values[2]);
        RS_writeColor(255, 255, 255, alpha);
        RS_writeTexCoord(1, 1);
        RS_writePosition(place.u.values[0] + side.u.values[0], place.u.values[1] + side.u.values[1], place.u.values[2]);
        RS_writeColor(255, 255, 255, alpha);
        RS_writeTexCoord(0, 1);
    }
}

// Updates all con trails and the glows behind torpedoes and missiles.
void RS_trailsUpdate(float seconds)
{
    int place;

    if (effect_trails.con_trail_places && seconds > 0.0f) {
        for (place = RS_placeListFirst(effect_trails.con_trail_places); place != NO_INDEX;) {
            int next = RS_placeListNext(effect_trails.con_trail_places, place);

            RS_conTrailUpdatePoints(&effect_trails.con_trails[place], place, seconds);
            place = next;
        }
    }
    if (effect_trails.pool_2c.used && seconds > 0.0f) {
        for (place = RS_placeListFirst(effect_trails.pool_2c.used); place != NO_INDEX;) {
            int next = RS_placeListNext(effect_trails.pool_2c.used, place);

            RS_torpedoTrailUpdate(&effect_trails.pool_2c.elements[place], seconds, place);
            place = next;
        }
    }
    if (effect_trails.pool_54.used && seconds > 0.0f) {
        for (place = RS_placeListFirst(effect_trails.pool_54.used); place != NO_INDEX;) {
            int next = RS_placeListNext(effect_trails.pool_54.used, place);

            RS_missileTrailUpdate(&effect_trails.pool_54.elements[place], seconds, place);
            place = next;
        }
    }
}

// Draws all con trails, first those without a texture, and the glows behind torpedoes and missiles.
void RS_trailsDraw()
{
    int place;

    if (effect_trails.con_trail_places) {
        int has_textured = 0;
        int is_prepared = 0;

        for (place = RS_placeListFirst(effect_trails.con_trail_places); place != NO_INDEX;
             place = RS_placeListNext(effect_trails.con_trail_places, place)) {
            if (!effect_trails.con_trails[place].is_textured) {
                if (!is_prepared) {
                    RS_conTrailSetupDraw(0);
                    is_prepared = 1;
                }
                RS_conTrailDraw(&effect_trails.con_trails[place]);
            } else {
                has_textured = 1;
            }
        }
        if (has_textured) {
            RS_conTrailSetupDraw(1);
            for (place = RS_placeListFirst(effect_trails.con_trail_places); place != NO_INDEX;
                 place = RS_placeListNext(effect_trails.con_trail_places, place)) {
                if (effect_trails.con_trails[place].is_textured)
                    RS_conTrailDraw(&effect_trails.con_trails[place]);
            }
        }
    }
    if (effect_trails.pool_2c.used) {
        RS_torpedoTrailSetupDraw();
        for (place = RS_placeListFirst(effect_trails.pool_2c.used); place != NO_INDEX;
             place = RS_placeListNext(effect_trails.pool_2c.used, place))
            RS_torpedoTrailDraw(&effect_trails.pool_2c.elements[place]);
    }
    if (effect_trails.pool_54.used) {
        RS_missileTrailSetupDraw();
        for (place = RS_placeListFirst(effect_trails.pool_54.used); place != NO_INDEX;
             place = RS_placeListNext(effect_trails.pool_54.used, place))
            RS_missileTrailDraw(&effect_trails.pool_54.elements[place]);
    }
}

// Sets up the con trails and the glows behind torpedoes and missiles, for as many as the level needs.
void RS_fxTrailsInit(const int *num_con_trails, const int *num_torpedo_trails, const int *has_missiles)
{
    RS_memClear(&effect_trails, sizeof(effect_trails));
    if (*num_con_trails) {
        RS_textureInitFromFile(&effect_trails.con_trail_texture, 0, RS_packagesFindFile("SFXAirstream", 0), 0, 1, 0.0f);
        effect_trails.con_trail_places = RS_placeListCreate(*num_con_trails);
        effect_trails.con_trails = (ConTrail *)RS_memAlloc(*num_con_trails * sizeof(ConTrail), 256);
        effect_trails.con_trail_uses = (unsigned short *)RS_memAlloc(*num_con_trails * sizeof(unsigned short), 257);
    }
    if (*num_torpedo_trails) {
        effect_trails.pool_2c.used = RS_placeListCreate(*num_torpedo_trails);
        effect_trails.pool_2c.elements = (TorpedoTrail *)RS_memAlloc(*num_torpedo_trails * sizeof(TorpedoTrail), 0);
        RS_textureInitFromFile(&effect_trails.pool_2c.texture, 0, RS_packagesFindFile("SFXPrTorpEng", 0), 0, 0, 0.0f);
    }
    if (*has_missiles) {
        effect_trails.pool_54.used = RS_placeListCreate(32);
        effect_trails.pool_54.elements = (MissileTrail *)RS_memAlloc(32 * sizeof(MissileTrail), 0);
        RS_textureInitFromFile(&effect_trails.pool_54.texture, 0, RS_packagesFindFile("SFXPrTorpEngGr", 0), 0, 0, 0.0f);
    }
}

// Removes all con trails and the glows behind torpedoes and missiles, and frees their memory.
void RS_fxTrailsFree()
{
    if (effect_trails.con_trail_places) {
        for (int place = RS_placeListFirst(effect_trails.con_trail_places); place != NO_INDEX;
             place = RS_placeListNext(effect_trails.con_trail_places, place))
            effect_trails.con_trails[place].RS_stop();
        RS_placeListClear(effect_trails.con_trail_places);
    }
    if (effect_trails.pool_2c.used)
        RS_placeListClear(effect_trails.pool_2c.used);
    if (effect_trails.pool_54.used)
        RS_placeListClear(effect_trails.pool_54.used);
    if (effect_trails.con_trail_places) {
        RS_memFree(effect_trails.con_trail_uses);
        RS_memFree(effect_trails.con_trails);
        RS_placeListDestroy(effect_trails.con_trail_places);
    }
    if (effect_trails.pool_2c.used) {
        RS_memFree(effect_trails.pool_2c.elements);
        RS_placeListDestroy(effect_trails.pool_2c.used);
    }
    if (effect_trails.pool_54.used) {
        RS_memFree(effect_trails.pool_54.elements);
        RS_placeListDestroy(effect_trails.pool_54.used);
    }
    RS_textureCacheRemoveAllTextures();
    RS_memClear(&effect_trails, sizeof(effect_trails));
}

// Gives an object a con trail, if there is room for another one.
void RS_fxSpawnConTrail(R3Object *object, const EffectPlace *, const FXPARAM_ConTrail *params)
{
    if (!object || !effect_trails.con_trail_places)
        return;

    int index = RS_placeListTake(effect_trails.con_trail_places);

    if (index == 0xffff)
        return;

    effect_trails.con_trails[index].RS_start(params, object, -1);
    if (!++effect_trails.con_trail_uses[index])
        effect_trails.con_trail_uses[index]++;
}

// Gives an object a con trail and returns a number for it. If there is no room, another one with the same or a lower priority goes away.
unsigned int RS_conTrailAdd(int priority, R3Object *object, int node, const FXPARAM_ConTrail *params)
{
    if (object && effect_trails.con_trail_places) {
        int place;

        // BUG: if all others have a higher priority, this never ends.
    again:
        place = RS_placeListTake(effect_trails.con_trail_places);
        if (place != NO_INDEX) {
            effect_trails.con_trails[place].RS_start(params, object, node, priority);
            if (!++effect_trails.con_trail_uses[place])
                effect_trails.con_trail_uses[place]++;
            return effect_trails.con_trail_uses[place] << 16 | place;
        }
        for (place = RS_placeListFirst(effect_trails.con_trail_places); place != NO_INDEX; place = RS_placeListNext(effect_trails.con_trail_places, place)) {
            if (effect_trails.con_trails[place].priority <= priority) {
                effect_trails.con_trails[place].RS_stop();
                RS_placeListGiveBack(effect_trails.con_trail_places, place);
                break;
            }
        }
        goto again;
    }
    return 0;
}

// Gives a proton torpedo its glow, if there is room for another one.
void RS_torpedoTrailAdd(R3Object *rocket)
{
    if (!rocket || !effect_trails.pool_2c.used)
        return;

    int place = RS_placeListTake(effect_trails.pool_2c.used);

    if (place == 0xffff)
        return;

    effect_trails.pool_2c.elements[place].RS_start(rocket);
    RS_fxSpawnExhaustPlasmaBlobs(rocket->handle);
}

// Gives Ralltiir's missile its glow, if there is room for another one.
void RS_missileTrailAdd(R3Object *rocket)
{
    if (!rocket || !effect_trails.pool_54.used)
        return;

    int place = RS_placeListTake(effect_trails.pool_54.used);

    if (place == 0xffff)
        return;

    effect_trails.pool_54.elements[place].RS_start(rocket);
}

// Starts one of the glows of a torpedo's trail at a new place.
void RS_torpedoTrailStartGlow(TorpedoTrail *trail, int index)
{
    trail->glows[index].place.u.values[0] = RS_randRange(-0.4f, 0.4f);
    trail->glows[index].place.u.values[1] = RS_randRange(-0.4f, 0.4f);
    trail->glows[index].place.u.values[2] = 0.0f;
    trail->glows[index].time += retrace_seconds;
    trail->glows[index].length = RS_randRange(10.0f, 35.0f);
    trail->glows[index].width = RS_randRange(0.2f, 0.5f);
}

// Starts one of the glows of a missile's trail at a new place.
void RS_missileTrailStartGlow(MissileTrail *trail, int index)
{
    trail->glows[index].place.u.values[0] = RS_randRange(-3.0f, 3.0f);
    trail->glows[index].place.u.values[1] = RS_randRange(-3.0f, 3.0f);
    trail->glows[index].place.u.values[2] = 0.0f;
    trail->glows[index].time += retrace_seconds;
    trail->glows[index].length = RS_randRange(20.0f, 150.0f);
    trail->glows[index].width = RS_randRange(0.7f, 1.4f);
}

// Lets a con trail end, if it is still the one that RS_conTrailAdd gave this number.
void RS_conTrailStop(unsigned int id)
{
    if (!effect_trails.con_trail_places)
        return;

    int place = id & 0xffff;

    if (effect_trails.con_trail_uses[place] == id >> 16 && effect_trails.con_trails[place].is_active)
        effect_trails.con_trails[place].is_stopping = 1;
}

// Changes how strong a con trail is, if it is still the one that RS_conTrailAdd gave this number. Returns how strong it was.
float RS_conTrailSetStrength(unsigned int id, float strength)
{
    ConTrail *trail = RS_conTrailGetById(id);

    if (trail) {
        float old_strength = trail->strength;

        trail->strength = RS_clamp(strength, 0.0f, 1.0f);
        return old_strength;
    }
    return no_trail_strength;
}

// Finds out whether a con trail is still the one that RS_conTrailAdd gave this number.
int RS_conTrailExists(unsigned int id)
{
    return RS_conTrailGetById(id) != 0;
}
