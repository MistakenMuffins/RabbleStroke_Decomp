// The classes FXCraftSurfaceDust and FXPDLCraftDustSurface.

class type_info;
#pragma implementation "FXCraftSurfaceDust"
#pragma implementation "FXPDLCraftDustSurface"

#include "effects/craft_dust.h"
#include "effects/effect.h"
#include "effects/effect_params.h"
#include "effects/vfx_color.h"
#include "globals.h"
#include "graphics/display_list.h"
#include "graphics/image.h"
#include "graphics/view.h"
#include "graphics_library.h"
#include "landscape/water.h"
#include "math_asm.h"
#include "models/model.h"
#include "objects/object.h"
#include "objects/object_table.h"
#include "particles/pdl_manager.h"
#include "physics/physics.h"
#include "player/player.h"
#include "shading/tev.h"
#include "tiles/tile_map.h"
#include "weapons/laser.h"

// Adds a particle to the dust or water that a craft stirs up as it flies low.
void FXPDLCraftDustSurface::RS_addDust(const Vec3 *position, const Vec3 *velocity, int over_water, const Color *color, float time)
{
    CraftDustParticle *particle = (CraftDustParticle *)RS_addParticle();

    if (particle) {
        float value;

        particle->position = *position;
        value = params->lifetime * RS_randIntRange(params->lifetimeMinMul, params->lifetimeMaxMul);
        RS_storeShort(particle->life_time, value, 7);
        RS_STORE_PACKED_VECTOR(particle->velocity, *velocity);
        particle->color = *color;
        value = params->size * RS_randIntRange(params->sizeMinMul, params->sizeMaxMul);
        RS_storeShort(particle->size.value, value, 7);
        value = params->grow * RS_randIntRange(params->growMinMul, params->growMaxMul);
        RS_storeShort(particle->size.speed, value, 7);
        value = 1.0f;
        RS_storeShort(particle->alpha.value, value, 7);
        value = params->fade * RS_randIntRange(params->fadeMinMul, params->fadeMaxMul) * (1.0f / 255.0f);
        RS_storeShort(particle->alpha.speed, value, 7);
        value = RS_randRange(-3.1415927f, 3.1415927f);
        RS_storeShort(particle->angle, value, 7);
        has_color = RS_vfxColorGetAtPlace(&particle->color, over_water ? VFX_COLOR_CRAFTDUST_WATER : VFX_COLOR_CRAFTDUST_LAND,
                                      &particle->position);
        if (!RS_updateParticle(particle, time))
            RS_removeParticle();
        DCStoreRange(particle, particle_size);
    }
}

// Moves a particle of the dust or water that a craft stirs up for one frame, and turns it at random. Returns whether it stays.
int FXPDLCraftDustSurface::RS_updateParticle(void *data, float seconds)
{
    CraftDustParticle *particle = (CraftDustParticle *)data;
    float life_time = RS_loadShort(particle->life_time, 7);

    life_time -= seconds;
    if (life_time <= 0.0f)
        return 0;
    RS_storeShort(particle->life_time, life_time, 7);

    float alpha;
    float alpha_decrease;
    RS_LOAD_SHORT_PAIR(alpha, alpha_decrease, particle->alpha);
    alpha -= alpha_decrease * seconds;
    if (alpha <= 0.0f)
        return 0;
    RS_storeShort(particle->alpha.value, alpha, 7);

    float size;
    float size_grow;
    RS_LOAD_SHORT_PAIR(size, size_grow, particle->size);
    size += size_grow * seconds;
    if (size <= 0.0f)
        return 0;
    RS_storeShort(particle->size.value, size, 7);

    Vec3 velocity;
    RS_LOAD_PACKED_VECTOR(velocity, particle->velocity);
    particle->position.RS_addScaled(velocity, seconds);
    if (particle->position.u.values[1] <= min_height)
        return 0;
    velocity.RS_addScaled(acceleration, seconds);
    RS_STORE_PACKED_VECTOR(particle->velocity, velocity);
    RS_storeShort(particle->angle, RS_randRange(-3.1415927f, 3.1415927f), 7);
    return 1;
}

// Draws a puff of the dust that a craft blows up from the ground: a square that faces the camera. It fades when it covers too much of the view.
void FXPDLCraftDustSurface::RS_drawParticle(void *data, u8 **cursor)
{
    CraftDustParticle *particle = (CraftDustParticle *)data;
    const Matrix34 &facing = pdl_views[pdl_view_number]->camera->facing_matrix[0];
    Vec3 right;
    Vec3 up;
    Vec3 corner_b;
    Vec3 corner_a;
    Vec3 view_position;
    Vec3 diagonal;
    float angle = RS_loadShort(particle->angle, 7);
    float cosine;

    angle = RS_sinCos(&cosine, angle);

    float strength = RS_loadShort(particle->alpha.value, 7);
    float color_alpha = particle->color.a;
    u8 alpha = (u8)(color_alpha * strength);

    RS_SET_FACING_AXES(right, up, facing, cosine, angle);

    float size = RS_loadShort(particle->size.value, 7);

    RS_SET_CORNERS(corner_a, corner_b, right, up, size);
    PSMTXMultVec(&view_position, pdl_views[pdl_view_number]->camera->view_matrix[0], &particle->position);

    const ViewCamera *camera = pdl_views[pdl_view_number]->camera;

    if (view_position.u.values[2] >= -camera->near_distance)
        return;

    const float (*projection)[4] = camera->projection;

    diagonal.RS_setDifference(corner_a, corner_b);

    float length = RS_vec3Length(&diagonal);
    float coverage = length * (-projection[1][1] / view_position.u.values[2]);

    if (coverage > params->covFadeBegin) {
        if (coverage >= params->covFadeEnd)
            alpha = 0;
        else
            alpha = (u8)(alpha * (1.0f - (coverage - params->covFadeBegin) / (params->covFadeEnd - params->covFadeBegin)));
    }
    if (!alpha)
        return;

    DisplayListWriter writer(*cursor);

    writer.RS_loadTransformRegister(XF_CLIP_DISABLE, 0);
    writer.RS_begin(DISPLAY_LIST_QUADS, 4);
    if (!has_color) {
        RS_WRITE_SQUARE_CORNERS(writer, particle->position, corner_a, corner_b, particle->color.r, particle->color.g, particle->color.b, alpha);
    } else {
        RS_WRITE_LIT_SQUARE_CORNERS(writer, particle->position, 0, corner_a, corner_b, particle->color.r,
                                    particle->color.g, particle->color.b, alpha);
    }
}

// Sets up the graphics chip for drawing the dust that a craft whirls up. With has_color its corners have a second color and the haze of the air is added.
void FXPDLCraftDustSurface::RS_preDraw()
{
    StageCounters counters;

    RS_shadingResetMaterial(shading_state);
    setTevColor(0, 15, 15, 15, 10, 0, 0, 1, 0, 0);
    setTevAlpha(0, 7, 4, 5, 7, 0, 0, 1, 0, 0);
    if (!has_color)
        fn_7F63B978(0, 0, 0, 4);
    else
        fn_7F63B978(0, 0, 0, 5);
    GXSetTexCoordGen2(0, 1, 4, 60, 0, 125);
    GXSetBlendMode(1, 4, 5, 0);
    GXSetZMode(1, 3, 0);
    GXSetZCompLoc(1);
    GXSetCullMode(0);
    if (!has_color) {
        GXSetNumTevStages(1);
        GXSetNumChans(1);
        GXSetNumTexGens(1);
        fn_7F63965C(4, 0, 1, 1, 0, 0, 2);
    } else {
        fn_7F63965C(5, 0, 1, 1, 0, 0, 2);
    }
    GXClearVtxDesc();
    GXSetVtxDesc(9, 1);
    GXSetVtxDesc(11, 1);
    if (has_color)
        GXSetVtxDesc(12, 1);
    GXSetVtxDesc(13, 1);
    GXSetVtxAttrFmt(0, 9, 1, 4, 0);
    if (!has_color) {
        GXSetVtxAttrFmt(0, 11, 1, 5, 0);
    } else {
        GXSetVtxAttrFmt(0, 11, 1, 3, 0);
        GXSetVtxAttrFmt(0, 12, 1, 5, 0);
    }
    GXSetVtxAttrFmt(0, 13, 1, 0, 0);
    GXLoadPosMtxImm(current_view->camera->view_matrix[0], 0);
    GXSetCurrentMtx(0);
    fn_7F63A210(&craft_dust_texture, 0);
    if (has_color) {
        RS_stageCountersClear(&counters);
        counters.tev_stage = 1;
        counters.tex_coord = 1;
        counters.texture_map = 1;
        RS_effectAddFogStages(&counters, 8, 1);
        RS_stageCountersApply(&counters);
    }
}

static inline void setup(FXPDLCraftDustSurface *system, const FXPARAM_CraftSurfaceDust *params)
{
    system->params = params;
    system->lod = &params->lod;
    system->acceleration.RS_set(0.0f, params->gravityY, 0.0f);

    float height = RS_landscapeGetWaterHeight();
    float other_height = RS_landscapeGetLowestHeight();

    if (height < other_height)
        height = other_height;
    system->min_height = height;
    system->min_height -= 10.0f;
}

// Makes the particle system of the dust that a craft stirs up, if there is none or if it is over, and sets how its particles fall. They disappear 10 units below the
// surface of the water or of the lava, whichever is higher.
void RS_craftDustCreateSystem(CraftDust *dust)
{
    dust->system = (FXPDLCraftDustSurface *)PDLManager::RS_getPtrById(dust->effect);
    if (dust->system)
        return;

    dust->effect = RS_pdlCreate<FXPDLCraftDustSurface>(21, 25, dust->params->poolSize);

    FXPDLCraftDustSurface *system = dynamic_cast<FXPDLCraftDustSurface *>(PDLManager::RS_getPtrById(dust->effect));

    dust->system = system;
    if (system) {
        setup(system, dust->params);
        RS_pdlSetData(dust->effect, dust->params);
    }
}

// Makes the dust or the water of a frame that a craft stirs up. For each line on the ground that was there in the last frame, too, particles start somewhere between
// its old place and the new one, spread over the length of the frame. They fly along with the craft, turned up and to the sides at random.
void RS_craftDustEmit(CraftDust *dust, float seconds)
{
    Vec3 side; // level, at right angles to the flight

    RS_vec3RemoveAxis(&side, &dust->place.velocity, &y_vector);
    RS_vec3Cross(&side, &side, &y_vector);

    float side_length = RS_vec3Length(&side);

    for (int i = 0, bit = 1; i < dust->line_count; i++, bit <<= 1) {
        if (!(dust->used_lines & dust->old_lines & bit))
            continue;

        const CraftDustLine &line = dust->lines[i];
        int count = fn_8003E6C4((float)dust->params->releasePerSec * seconds / (float)dust->moved_count);
        Vec3 end;
        Vec3 old_end;
        Vec3 from;
        Vec3 to;
        Vec3 position;
        Color colors[CRAFT_DUST_COLOR_COUNT]; // for land

        end.RS_setSum(line.start, line.way);
        old_end.RS_setSum(line.old_start, line.old_way);
        if (!line.is_water) {
            Vec3 middle;

            if (RS_landscapeSampleColor(&colors[0], RS_vec3Lerp(&middle, &line.old_start, &end, 0.5f))) {
                colors[0].a = RS_randIntRange(dust->params->colorAlphaMin, dust->params->colorAlphaMax);
                for (int j = 1; j < CRAFT_DUST_COLOR_COUNT; j++) {
                    colors[j] = colors[j - 1];
                    RS_fxColorRandomizeRange(&colors[j], 0.01f, -0.1f, 0.1f, 0.1f, 0.3f);
                    colors[j].a = RS_randIntRange(dust->params->colorAlphaMin, dust->params->colorAlphaMax);
                }
            } else {
                RS_memClear(colors, sizeof(colors));
            }
        }

        float time = 0.0f;
        float step = seconds / count;

        for (int j = 0; j < count; j++) {
            float across = RS_randRange(-dust->params->edgeScale, dust->params->edgeScale);
            float part = RS_randFloat();
            Vec3 velocity;
            Vec3 way;

            RS_vec3Lerp(&from, &line.old_start, &line.start, part);
            RS_vec3Lerp(&to, &old_end, &end, part);
            way.RS_setDifference(to, from);
            position.RS_setAlong(from, way, across);
            velocity.RS_setScaled(dust->place.velocity, dust->params->speedScaleObj);
            if (side_length > 0.1f)
                RS_rotateAroundAxisDeg(velocity, velocity, side,
                                       dust->params->upliftRot * RS_randIntRange(dust->params->upliftMinMul, dust->params->upliftMaxMul));
            RS_rotateAroundAxisDeg(velocity, velocity, y_vector,
                                   RS_randSide(dust->params->sideRot * RS_randIntRange(dust->params->sideMinMul, dust->params->sideMaxMul)));
            position.RS_addScaled(y_vector, dust->params->yScale * dust->params->maxHeightAbove * RS_randFloat() * (1.0f - line.height)
                                                    + dust->params->yBias);
            if (dust->system) {
                dust->system->RS_setPackedFormats();
                dust->system->RS_addDust(&position, &velocity, line.is_water, line.is_water ? &dust->colors[RS_randIntMax(CRAFT_DUST_COLOR_COUNT
                    - 1)] : &colors[RS_randIntMax(CRAFT_DUST_COLOR_COUNT - 1)], time);
            }
            time += step;
        }
    }
    dust->old_lines = dust->used_lines;
}

// Where a line meets a plane, from 0 (its start) to 1 (its end). Returns whether it does.
static inline int hitsPlane(float *result, const Vec3 &start, const Vec3 &direction, float length, const Vec3 &point, const Vec3 &normal)
{
    float slope = normal.u.values[0] * direction.u.values[0] + normal.u.values[1] * direction.u.values[1] + normal.u.values[2] * direction.u.values[2];
    if (slope != 0.0f) {
        Vec3 way;
        way.u.values[0] = point.u.values[0] - start.u.values[0];
        way.u.values[1] = point.u.values[1] - start.u.values[1];
        way.u.values[2] = point.u.values[2] - start.u.values[2];
        float part = normal.RS_dot(way) / (slope * length);
        if (part >= 0.0f && part <= 1.0f) {
            *result = part;
            return 1;
        }
    }
    return 0;
}

// Begins without any lines. Each of the colors is changed a little at random from the one before it.
static inline void initDust(CraftDust *dust, const FXPARAM_CraftSurfaceDust *params, int line_count)
{
    dust->old_lines = 0;
    dust->used_lines = 0;
    dust->line_count = line_count;
    dust->params = params;
    RS_craftDustCreateSystem(dust);
    dust->colors[0].r = dust->colors[0].g = dust->colors[0].b = dust->colors[0].a = 255;
    RS_vfxColorGetAtHit(&dust->colors[0], VFX_COLOR_CRAFTDUST_WATER, 0);
    dust->colors[0].a = RS_randIntRange(params->waterAlphaMin, params->waterAlphaMax);
    for (int i = 1; i < CRAFT_DUST_COLOR_COUNT; i++) {
        dust->colors[i] = dust->colors[i - 1];
        RS_fxColorRandomizeRange(&dust->colors[i], 0.01f, -0.1f, 0.1f, 0.05f, 0.1f);
        dust->colors[i].a = RS_randIntRange(params->waterAlphaMin, params->waterAlphaMax);
    }
}

// Begins a new frame.
static inline void startFrame(CraftDust *dust, const Transform &place, float min_height)
{
    RS_craftDustCreateSystem(dust);
    dust->place = place;
    if (dust->system) {
        dust->system->transform = place;
        dust->system->min_height = min_height;
    }
    dust->used_lines = 0;
    dust->moved_count = 0;
}

// Sets the line of an edge. If it had one in the last frame, too, that one is kept as the old one. height: as in CraftDustLine.
static inline void setLine(CraftDust *dust, int index, const Vec3 &start, const Vec3 &way, float height, int is_water)
{
    CraftDustLine &line = dust->lines[index];

    if (!(dust->old_lines & (1 << index))) {
        line.old_start = line.start = start;
        line.way = line.old_way = way;
        line.height = height;
        line.is_water = is_water;
    } else {
        line.old_start = line.start;
        line.old_way = line.way;
        line.start = start;
        line.way = way;
        line.height = height;
        line.is_water = is_water;
        dust->moved_count++;
    }
    dust->used_lines |= 1 << index;
}

// Finds out where a craft that flies low stirs up dust or water, and makes it. The craft's settings name some nodes of its model as the corners of an outline. Of each
// edge between two of them the part counts that is low enough over the ground and does not stand too steeply; the line below it on the ground goes to the CraftDust of
// the craft.
void RS_surfaceDustUpdate(FXCraftSurfaceDust &dust, float frame_time)
{
    if (!current_game || current_game->in_space)
        return;
    if (RS_objOwnerPlayerIndex(dust.craft) < 0)
        return;

    PLAYER *player = player_manager->entries[RS_objOwnerPlayerIndex(dust.craft)].player;
    if (!player || RS_playerStateGet(&player->player_state))
        return;

    if (!dust.settings)
        dust.settings = dust.RS_getDustSettings();
    if (dust.settings->count <= 1)
        return;

    const FXPARAM_CraftSurfaceDust *params = dust.settings->params;
    Vec3 corners[dust.settings->count];
    Vec3 edges[dust.settings->count]; // each to the next corner
    Vec3 normals[dust.settings->count]; // of the areas that the edges sweep over; not of length 1
    float lengths[dust.settings->count]; // of the edges
    float parts[dust.settings->count]; // how far below maxHeightAbove a corner is: 1 is on the ground
    float heights[dust.settings->count]; // of the corners above the ground or the water
    float grounds[dust.settings->count];
    int over_water[dust.settings->count];
    Transform place = dust.craft->transform;
    Matrix34 matrix;
    Vec3 back;

    if (params->pAttached) {
        const Sphere *sphere = dust.craft->RS_getSphere();
        if (sphere)
            place.position = sphere->center;
    }
    RS_transformMoveLocal(&place, &params->pOffset);

    int i = 0;
    int other = -1; // the edge's other end
    float lowest;

    Mtx43ToMtxScaled(&place, matrix);
    back.RS_setNegative(place.rotation[2]);
    lowest = 1e37f;
    for (; i < dust.settings->count; i++, other++) {
        Matrix34 node;
        float ground_height;
        float water_height;

        RS_modelInstanceGetPartMatrix(node, dust.craft->model_handle, matrix, dust.settings->nodes[i]);
        corners[i].RS_set(node[0][3], node[1][3], node[2][3]);
        if (!RS_landscapeGetHeights(corners[i].u.values[0], corners[i].u.values[2], &ground_height, &water_height, 0, 0))
            return;
        over_water[i] = water_height > ground_height;
        grounds[i] = water_height >= ground_height ? water_height : ground_height;
        if (grounds[i] < lowest)
            lowest = grounds[i];
        heights[i] = corners[i].u.values[1] - grounds[i];
        parts[i] = (params->maxHeightAbove - heights[i]) / params->maxHeightAbove;
        if (i > 0) {
            edges[other].RS_setDifference(corners[i], corners[other]);
            lengths[other] = RS_vec3Length(&edges[other]);
            RS_vec3Cross(&normals[other], &back, &edges[other]);
        }
    }
    edges[other].RS_setDifference(corners[0], corners[other]);
    lengths[other] = RS_vec3Length(&edges[other]);
    RS_vec3Cross(&normals[other], &back, &edges[other]);

    unsigned int falling = 0; // edges whose second end is the lower one, a bit for each
    unsigned int used = 0;
    unsigned int bit = 1;
    for (i = 0; i < dust.settings->count; i++, bit <<= 1) {
        other = (i + 1) % dust.settings->count;

        float part;

        if (lengths[i] < params->edgeMinLen1)
            continue;
        if (normals[i].u.values[1] >= 0.0f) // only those that face down count
            continue;
        if (RS_abs(edges[i].u.values[1]) > lengths[i] * 0.9962f) // less than 5 degrees from straight up or down
            continue;
        if (heights[i] > params->maxHeightAbove && heights[other] > params->maxHeightAbove)
            continue;
        if (heights[i] > params->maxHeightAbove || heights[other] > params->maxHeightAbove) {
            int rises = heights[i] < params->maxHeightAbove && edges[i].u.values[1] > 0.0f;

            if (rises || (heights[i] > params->maxHeightAbove && edges[i].u.values[1] < 0.0f)) {
                Vec3 direction;
                Vec3 point;

                point.RS_set(corners[i].u.values[0], grounds[i], corners[i].u.values[2]);
                direction.RS_setScaledBy(edges[i], 1.0f / lengths[i]);
                if (hitsPlane(&part, corners[i], direction, lengths[i], point, rises ? minus_y_vector : y_vector)) {
                    lengths[i] *= part;
                    edges[i].RS_setScaledBy(edges[i], part);
                    corners[other].RS_setSum(corners[i], edges[i]);
                }
                if (lengths[i] < params->edgeMinLen1)
                    continue;
            } else {
                rises = heights[other] < params->maxHeightAbove && edges[i].u.values[1] > 0.0f;
                if (rises || (heights[other] > params->maxHeightAbove && edges[i].u.values[1] < 0.0f)) {
                    Vec3 direction;
                    Vec3 point;

                    point.RS_set(corners[other].u.values[0], grounds[other], corners[other].u.values[2]);
                    direction.RS_setScaledBy(edges[i], -1.0f / lengths[i]);
                    if (hitsPlane(&part, corners[other], direction, lengths[i], point, rises ? minus_y_vector : y_vector)) {
                        const float rest = 1.0f - part;

                        lengths[i] *= rest;
                        edges[i].RS_setScaledBy(edges[i], rest);
                        corners[other].RS_setSum(corners[i], edges[i]);
                    }
                    if (lengths[i] < params->edgeMinLen1)
                        continue;
                } else {
                    continue;
                }
            }
        }

        float flatness = 1.0f - RS_abs(edges[i].u.values[1] / lengths[i]);
        lengths[i] *= flatness;
        if (lengths[i] < params->edgeMinLen2)
            continue;
        edges[i].RS_scaleBy(flatness);
        if (edges[i].u.values[1] < 0.0f)
            falling |= bit;
        used |= bit;
    }

    if (!dust.dust) {
        dust.dust = new CraftDust;
        initDust(dust.dust, params, dust.settings->count);
    }
    startFrame(dust.dust, place, lowest - 5.0f);
    if (used) {
        for (i = 0, bit = 1; i < dust.settings->count; i++, bit <<= 1) {
            other = (i + 1) % dust.settings->count;

            if (!(used & bit))
                continue;
            corners[i].u.values[1] = grounds[i];
            corners[other].u.values[1] = grounds[other];
            lengths[i] = RS_vec3Length(RS_vec3RemoveAxis(&edges[i], &edges[i], &y_vector));
            if (lengths[i] < params->edgeMinLen4)
                continue;
            if (!(falling & bit)) {
                setLine(dust.dust, i, corners[i], edges[i], parts[i], over_water[i]);
            } else {
                Vec3 start;

                start.RS_setDifference(corners[other], edges[i]);
                setLine(dust.dust, i, start, edges[i], parts[i], over_water[i]);
            }
        }
    }
    RS_craftDustEmit(dust.dust, frame_time);
}

// Resets the graphics chip after an effect has been drawn: the constant color of the first stage and the numbers of its stages.
void FXPDLCraftDustSurface::RS_postDraw()
{
    RS_constantColorsClear();
    fn_7F63B784(0, 0);
}

const Sphere *FXPDLCraftDustSurface::RS_getDataBounds(float *growth_scale)
{
    if (data) {
        *growth_scale = data->bsphere.growth_scale;
        return &data->bsphere.RS_getSphere();
    }
    return 0;
}

FXPDLCraftDustSurface::FXPDLCraftDustSurface(int max_particles) : PDLSystem(36, max_particles)
{
    flags |= 0x300;
    emit_rate = 0.0f;
    emit_rate_random = 0.0f;
    emit_rate_decrease = 0.0f;
    emit_rate_decrease_decrease = 0.0f;
    new_life_time_random = 0.0f;
    new_life_time = 0.0f;
    emit_count = -1;
    min_height = 1e37f;
    has_color = 1;
    PDLSystem::RS_setMovedFromOutside(1);
}

FXPDLCraftDustSurface::~FXPDLCraftDustSurface()
{
    PDLSystem::RS_leaveManager();
}

void FXPDLCraftDustSurface::RS_setPackedFormats()
{
    RS_SET_PACKED_FORMATS(PACKED_FORMAT(PACKED_S16, 6), PACKED_FORMAT(PACKED_S16, 9));
}

void FXPDLCraftDustSurface::RS_preDrawUpdate()
{
}

extern "C" {

// Loads the texture for the dust below a craft: the picture of the spray of water.
void RS_fxCraftDustInit()
{
    RS_memClear(&craft_dust_texture, sizeof(craft_dust_texture));
    RS_textureInitFromFile(&craft_dust_texture, 0, RS_packagesFindFile("SFXWaterspray", 0), 0, 0, 0.0f);
}

void RS_fxCraftDustFree()
{
    RS_textureCacheRemoveAllTextures();
    RS_memClear(&craft_dust_texture, sizeof(craft_dust_texture));
}

}

FXCraftSurfaceDust::FXCraftSurfaceDust(R3Object *craft)
{
    this->craft = craft;
    settings = 0;
    dust = 0;
}

// Destructor of the dust that a ship raises: removes the effect as well (CraftDust's own destructor).
FXCraftSurfaceDust::~FXCraftSurfaceDust()
{
    delete dust;
    dust = 0;
}
