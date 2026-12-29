// The classes PDLSmokeManager, FXPDLSmoke, FXPDLSmokeBlend and OBJflakSmokeHarvey.

class type_info;
#pragma implementation "PDLSmokeManager"
#pragma implementation "FXPDLSmoke"
#pragma implementation "FXPDLSmokeBlend"
#pragma implementation "OBJflakSmokeHarvey"

#include "audio/atmosphere.h"
#include "cutscene/cutscene.h"
#include "effects/effect.h"
#include "effects/effect_params.h"
#include "effects/explosion.h"
#include "effects/fx.h"
#include "effects/fx_settings.h"
#include "effects/impact.h"
#include "effects/placed_effects.h"
#include "effects/vfx_color.h"
#include "globals.h"
#include "graphics/display_list.h"
#include "graphics/view.h"
#include "graphics_library.h"
#include "hud/pause.h"
#include "level_data/level_data.h"
#include "levels/level.h"
#include "math/angle.h"
#include "math_asm.h"
#include "models/model.h"
#include "objects/object.h"
#include "objects/object_table.h"
#include "particles/pdl_manager.h"
#include "physics/physics.h"
#include "scripts/script.h"
#include "shading/tev.h"

// A number and how much it may differ, as a part of it, become the lowest number and the size of the range. least: if the lowest one is not above 0.
#define SET_RANGE(low, range, value, variation, least) \
    range = (value) * (variation); \
    low = (value) - range; \
    if (!(low > 0.0f)) \
        low = least; \
    range += range

// Adds one puff of smoke, if there is room. colors: that it goes through, or 0 for one of its own.
void PDLSmokeManager::RS_spawn(const Vec3 *position, float diameter, float diameter_add, float ani_speed, float ani_speed_add, float growth,
                               float rotation_speed, float delay, float start_frame, float fade_out, int color_count, const Color *colors, const Vec3 *velocity, const Vec3 *acceleration, const SmokeStart *start)
{
    ManagedSmokeParticle *smoke = (ManagedSmokeParticle *)RS_newParticle();

    if (!smoke)
        return;

    float value; // one variable for all of them
    Vec2 turn; // sine and cosine

    RS_setPackedFormats();
    smoke->position = *position;
    smoke->size = (diameter + RS_randFloatMax(diameter_add)) * 0.5f;
    value = 1.0f;
    RS_storeByte(smoke->size_scale, value);
    value = 0.25f;
    RS_storeByte(smoke->size_squish, value);
    smoke->frame_speed = (u16)RS_min((ani_speed + RS_randFloatMax(ani_speed_add)) * 128.0f, 65535.0f);
    value = RS_randFloatMax(6.2831855f) - 3.1415927f;
    RS_storeShort(smoke->angle, value, 7);
    turn.values[0] = RS_sinCos(&turn.values[1], value);
    RS_storeTurn(smoke->turn, turn.values[0], turn.values[1]);
    if (rotation_speed >= SMOKE_RANDOM_ROTATION)
        value = RS_randSign(RS_toRadians(RS_randIntRange(rotation_speed_min, rotation_speed_max)));
    else
        value = RS_toRadians(rotation_speed);
    RS_storeShort(smoke->angle_speed, value, 7);

    start_frame = RS_clamp(start_frame, 0.0f, 20.0f);
    if (delay > 0.0f)
        smoke->frame = -delay;
    else
        smoke->frame = start_frame;
    smoke->first_frame = (u16)(start_frame * 2048.0f);
    RS_storeShort(smoke->size_grow, growth, 7);
    smoke->strength_decrease = fade_out * (1.0f / 255.0f);
    smoke->strength = 1.0f;
    smoke->colors = 0;
    smoke->color_count = color_count;
    if (!colors) {
        smoke->color = default_smoke_color;
    } else if (color_count == 1) {
        smoke->color = *colors;
    } else {
        smoke->colors = colors;
        smoke->color = *colors;
    }
    smoke->alpha = smoke->color.a;
    if (velocity)
        smoke->velocity = *velocity;
    else
        smoke->velocity.RS_clear();
    if (acceleration)
        smoke->acceleration = *acceleration;
    else
        smoke->acceleration.RS_clear();
    if (start) {
        smoke->callback = start->callback;
        smoke->callback_data = start->callback_data;
        smoke->stays_visible = start->stays_visible;
    } else {
        smoke->callback = 0;
        smoke->callback_data = 0;
        smoke->stays_visible = 0;
    }
    if (start && start->age > 0.0f) {
        if (!RS_updateParticle(smoke, start->age))
            RS_removeParticle();
        DCStoreRange(smoke, particle_size);
    } else {
        DCStoreRange(smoke, particle_size);
    }
}

// Moves a puff of smoke of PDLSmokeManager for one frame: it grows, turns, changes its color and fades. Returns 0 when it is gone.
int PDLSmokeManager::RS_updateParticle(void *data, float seconds)
{
    ManagedSmokeParticle *particle = (ManagedSmokeParticle *)data;

    if (particle->frame < 0.0f) {
        particle->frame += seconds;
        if (particle->frame < 0.0f)
            return 1;
        particle->frame = particle->first_frame * (1.0f / 2048.0f);
    }

    float frame_time = 1.0f / 128.0f;

    frame_time *= seconds;
    particle->frame += frame_time * particle->frame_speed;
    if (fn_8003E6C4(particle->frame) > 19)
        return 0;
    particle->size += RS_loadShort(particle->size_grow, 7) * seconds;
    if (particle->size <= 0.0f)
        return 0;
    particle->position.RS_addScaled(particle->velocity, seconds);
    particle->velocity.RS_addScaled(particle->acceleration, seconds);
    if (particle->angle_speed) {
        float angle;
        float speed;
        Vec2 turn;

        RS_LOAD_SHORT_PAIR(angle, speed, particle->angle);
        angle += speed * seconds;
        while (angle > 3.1415927f)
            angle -= 6.2831855f;
        while (angle < -3.1415927f)
            angle += 6.2831855f;
        RS_storeShort(particle->angle, angle, 7);
        turn.values[0] = RS_sinCos(&turn.values[1], angle);
        RS_storeTurn(particle->turn, turn.values[0], turn.values[1]);
    }
    if (particle->color_count > 1) {
        float place = particle->color_count * 0.05f;

        RS_fxColorRowGet(&particle->color, particle->colors, particle->color_count, 0, particle->frame * place);
        particle->alpha = particle->color.a;
    }
    particle->strength -= particle->strength_decrease * seconds;
    if (particle->strength <= 0.0f)
        return 0;
    particle->color.a = (u8)(particle->alpha * particle->strength);
    if (particle->callback) {
        if (!particle->callback(particle->callback_data, &particle->position, particle->size, particle->frame * 0.05f))
            particle->callback = 0;
    }
    return 1;
}

// Draws a puff of the smoke that PDLSmokeManager keeps: a square that faces the camera, with a picture of the animation of smoke fading into the next one. It fades when
// it covers too much of the view.
void PDLSmokeManager::RS_drawParticle(void *data, u8 **cursor)
{
    ManagedSmokeParticle *particle = (ManagedSmokeParticle *)data;

    if (particle->frame < 0.0f)
        return;

    const Matrix34 &facing = pdl_views[pdl_view_number]->camera->facing_matrix[0];
    Vec3 right;
    Vec3 up;
    Vec3 corner_b;
    Vec3 corner_a;
    float sine;
    float cosine;

    RS_LOAD_BYTE_PAIR(sine, cosine, particle->turn);

    float scale = RS_loadByte(particle->size_squish);

    scale *= 4.0f;

    RS_SET_SQUISHED_AXES(right, up, facing, cosine, sine, scale);

    scale = particle->size * RS_loadByte(particle->size_scale);

    RS_SET_CORNERS(corner_a, corner_b, right, up, scale);

    if (!RS_gamehubIsStopped() && !particle->stays_visible) {
        Vec3 view_position;
        Vec3 diagonal;

        PSMTXMultVec(&view_position, pdl_views[pdl_view_number]->camera->view_matrix[0], &particle->position);

        const ViewCamera *camera = pdl_views[pdl_view_number]->camera;

        if (view_position.u.values[2] >= -camera->near_distance)
            return;

        const float (*projection)[4] = camera->projection;

        diagonal.RS_setDifference(corner_a, corner_b);

        float length = RS_vec3Length(&diagonal);
        float coverage = length * (-projection[1][1] / view_position.u.values[2]);

        if (coverage > 0.5f) {
            if (coverage >= 1.5f)
                particle->color.a = 0;
            else
                particle->color.a = (u8)(particle->color.a * (1.0f - (coverage - 0.5f)));
        }
    }
    if (particle->color.a) {
        float frame = particle->frame;
        int next_picture = (int)frame;
        int picture = next_picture - 1;

        if (picture < 0)
            picture = 6;

        // How much of the first picture there is.
        u8 blend = (u8)((1.0f - (frame - next_picture)) * 255.0f);
        DisplayListWriter writer(*cursor);
        Color color;

        color.a = blend;
        writer.RS_setStageColor(1, color);
        writer.RS_setStageColor(2, particle->color);
        writer.RS_setPixels(0, smoke_globals.pixels[picture]);
        writer.RS_setPixels(1, smoke_globals.pixels[next_picture]);
        RS_WRITE_PLAIN_SQUARE(writer, particle->position, corner_a, corner_b);
    }
}

// Sets up the graphics chip for drawing smoke that other code adds: two frames of its animation at once, one fading into the other, and the haze of the air.
void PDLSmokeManager::RS_preDraw()
{
    StageCounters counters;

    fog = RS_vfxFogGet(2);
    RS_shadingResetMaterial(shading_state);
    setTevColor(0, 15, 15, 15, 15, 0, 0, 1, 0, 0);
    setTevColor(1, 15, 15, 15, 15, 0, 0, 1, 0, 0);
    setTevColor(2, 15, 15, 15, 4, 0, 0, 1, 0, 0);
    setTevAlpha(0, 7, 4, 1, 7, 0, 0, 1, 0, 0);
    setTevAlpha(1, 4, 7, 1, 0, 0, 0, 1, 0, 0);
    setTevAlpha(2, 7, 0, 2, 7, 0, 0, 1, 0, 0);
    fn_7F63B978(0, 0, 0, 255);
    fn_7F63B978(1, 0, 1, 255);
    fn_7F63B978(2, 255, 255, 255);
    GXSetTexCoordGen2(0, 1, 4, 60, 0, 125);
    GXSetBlendMode(1, 4, 5, 0);
    GXSetZMode(1, 3, 0);
    GXSetZCompLoc(1);
    GXSetCullMode(0);
    GXClearVtxDesc();
    GXSetVtxDesc(9, 1);
    GXSetVtxDesc(13, 1);
    GXSetVtxAttrFmt(0, 9, 1, 4, 0);
    GXSetVtxAttrFmt(0, 13, 1, 0, 0);
    GXLoadPosMtxImm(current_view->camera->view_matrix[0], 0);
    GXSetCurrentMtx(0);
    fn_7F63A210(&smoke_globals.textures[0], 0);
    fn_7F63A210(&smoke_globals.textures[12], 1);
    RS_stageCountersClear(&counters);
    counters.tev_stage = 3;
    counters.tex_coord = 1;
    counters.texture_map = 2;
    RS_effectAddFogStages(&counters, 5, 0);
    RS_stageCountersApply(&counters);
}

// Sets smoke up from its settings, and fixes it to its object, or to a part of it.
void FXPDLSmoke::RS_init(const Transform *transform, R3Object *object, const EffectPlace *place, const FXPARAM_Smoke *params)
{
    this->params = params;
    if (params->pProtected)
        flags |= PDLSYS_FLAG_REALLY_DELETE_PROTECTED;
    PDLSystem::RS_setTransform(transform);
    positions.RS_setRadius(params->emitRadiusMin, params->emitRadiusMax);
    directions.RS_setAngles(params->emitAngleMin, params->emitAngleMax, params->emitAngleMin, params->emitAngleMax);
    emit_count = params->numParticles;
    SET_RANGE(emit_rate, emit_rate_random, params->releasePerSec, params->releasePerSecVariation, 0.000001f);
    emit_rate_decrease_decrease = params->releaseDecrease * params->releaseDecreaseVariation;
    emit_rate_decrease = params->releaseDecrease - emit_rate_decrease_decrease;
    if (emit_rate_decrease < 0.0f)
        emit_rate_decrease = 0.0f;
    emit_rate_decrease_decrease += emit_rate_decrease_decrease;
    SET_RANGE(new_life_time, new_life_time_random, params->lifeTime, params->lifeTimeVariation, 0.000001f);
    SET_RANGE(speed, speed_range, params->speed, params->speedVariation, 0.0f);
    rise = RS_randRange(params->riseMin, params->riseMax);
    rise_scale = 1.0f;
    size_range = params->size * params->sizeVariation;
    size = params->size - size_range;
    if (!(size > 0.0f))
        size = 0.000001f;
    end_size_range = params->endSize * params->endSizeVariation;
    end_size = params->endSize - end_size_range;
    if (end_size < size)
        end_size = size;
    size_scale = params->sizeScale;
    size_scale_grow = params->sizeScaleGrow;
    size_squish_min = params->sizeSquish;
    size_squish_max = params->sizeSquish;
    rotation_min = params->rotMinDPS;
    rotation_max = params->rotMaxDPS;
    SET_RANGE(frame_speed, frame_speed_range, params->frameSpeed, params->frameSpeedVariation, 0.0f);
    alpha_decrease = params->alphaDecrease * (1.0f / 255.0f);
    stops_looping_early = params->stopsLoopingEarly;
    start_color = params->colors[0];
    end_color = params->colors[1];
    additive_blend = params->additiveBlend;
    stops_without_owner = params->stopsWithoutOwner;

    if (params->attachToObject && object) {
        int part = params->attachPartName ? RS_modelInstanceFindName(object->model_handle, params->attachPartName) : -1;

        if (params->useOffset)
            PDLSystem::RS_attachToPart(place->owner, part, 0, 0, &params->attachOffset, 0);
        else
            PDLSystem::RS_attachToPart(place->owner, part, 0, 0, 0, 1);
    } else if (!object && place->owner != -1 && own_data) {
        PDLSystem::RS_attachToObject(place->owner);
    }

    Color haze;

    linked_effect = -1;
    light_scatter = 1;
    if (RS_vfxColorGetAtHit(&haze, VFX_COLOR_SMOKE, 0))
        light_scatter = 0;
}

static inline float RS_randomSign(float value)
{
    if (RS_randInt() & 1)
        return value;
    return -value;
}

// Sets up a new puff of smoke.
void FXPDLSmoke::RS_emit(void *particle_data)
{
    SmokeParticle *particle = static_cast<SmokeParticle *>(particle_data);
    short unused;
    Vec2 turn;

    RS_storeShort(particle->life_time, life_time, 7);
    positions.RS_getRandomPoint(&particle->position);
    directions.RS_getPackedRandomDirection(&particle->direction.x, &particle->direction.y, &particle->direction.z, &unused, matrix, 0);
    PSMTXMultVec(&particle->position, matrix, &particle->position);
    particle->speed = speed + RS_randFloatMax(speed_range);

    float angle = RS_randFloatMax(6.2831855f) - 3.1415927f;

    RS_storeShort(particle->angle, angle, 7);
    turn.values[0] = RS_sinCos(&turn.values[1], angle);
    RS_storeTurn(particle->turn, turn.values[0], turn.values[1]);

    float angle_speed = RS_randomSign(RS_randIntRange(rotation_min, rotation_max) * 0.017453292f);

    RS_storeShort(particle->angle_speed, angle_speed, 7);
    particle->frame = 0.0f;
    particle->is_ending = 0;
    particle->frame_speed = (u16)RS_min((frame_speed + RS_randFloatMax(frame_speed_range)) * 128.0f, 65535.0f);
    particle->size = size + RS_randFloatMax(size_range);
    particle->size_grow = (u16)RS_min((end_size + RS_randFloatMax(end_size_range) - particle->size) * 2048.0f, 65535.0f);
    RS_storeByte(particle->size_scale, size_scale);
    RS_storeByte(particle->size_squish, RS_randRange(size_squish_min, size_squish_max) * 0.25f);

    float share = RS_randFloat();
    float rest = 1.0f - share;

    particle->color.r = (u8)(start_color.r * rest + end_color.r * share);
    particle->color.g = (u8)(start_color.g * rest + end_color.g * share);
    particle->color.b = (u8)(start_color.b * rest + end_color.b * share);
    RS_vfxColorGetAtHit(&particle->color, VFX_COLOR_SMOKE, 0);
    share = RS_randFloat();
    rest = 1.0f - share;
    share = (start_color.a * rest + end_color.a * share) * (1.0f / 255.0f);
    RS_storeShort(particle->alpha, share, 7);
}

// Moves a puff of smoke for one frame: it grows, turns, and fades once its time is over. Returns 0 when it is gone.
int FXPDLSmoke::RS_updateParticle(void *data, float seconds)
{
    SmokeParticle *particle = (SmokeParticle *)data;
    float life_time = RS_loadShort(particle->life_time, 7);
    float alpha = RS_loadShort(particle->alpha, 7);

    life_time -= seconds;
    if (life_time < 0.0f) {
        alpha -= alpha_decrease * seconds;
        if (alpha < 0.0f)
            return 0;
        if (stops_looping_early || alpha < 64.0f / 255.0f)
            particle->is_ending = 1;
        RS_storeShort(particle->alpha, alpha, 7);
    }
    RS_storeShort(particle->life_time, life_time, 7);

    float size_scale = RS_loadByte(particle->size_scale);

    size_scale = size_scale_grow * seconds + size_scale;
    if (size_scale > 1.0f)
        size_scale = 1.0f;
    RS_storeByte(particle->size_scale, size_scale);

    // The animation goes through its first frames again and again until the end.
    float frame_time = 1.0f / 128.0f;
    frame_time *= seconds;

    particle->frame += particle->frame_speed * frame_time;
    if (!particle->is_ending) {
        if (particle->frame >= 7.0f)
            particle->frame -= 7.0f;
    }
    if (fn_8003E6C4(particle->frame) > 19)
        return 0;

    float size_time = 1.0f / 2048.0f;

    size_time *= seconds;
    particle->size += particle->size_grow * size_time;
    particle->color.a = (u8)(alpha * 255.0f);

    Vec3 direction;
    Vec2 turn;

    RS_LOAD_PACKED_VECTOR(direction, particle->direction);

    float distance = particle->speed * seconds;

    particle->position.RS_addScaled(direction, distance);
    particle->position.u.values[1] += rise * seconds * rise_scale;
    if (particle->angle_speed) {
        float angle;
        float speed;

        RS_LOAD_SHORT_PAIR(angle, speed, particle->angle);
        angle += speed * seconds;
        while (angle > 3.1415927f)
            angle -= 6.2831855f;
        while (angle < -3.1415927f)
            angle += 6.2831855f;
        RS_storeShort(particle->angle, angle, 7);
        turn.values[0] = RS_sinCos(&turn.values[1], angle);
        RS_storeTurn(particle->turn, turn.values[0], turn.values[1]);
    }
    return 1;
}

// Draws a puff of smoke: a square that faces the camera, with a picture of the animation of smoke. It fades when it covers too much of
// the view.
void FXPDLSmoke::RS_drawParticle(void *data, u8 **cursor)
{
    SmokeParticle *particle = (SmokeParticle *)data;

    if (particle->frame < 0.0f)
        return;

    const Matrix34 &facing = pdl_views[pdl_view_number]->camera->facing_matrix[0];
    Vec3 right;
    Vec3 up;
    Vec3 corner_b;
    Vec3 corner_a;
    float sine;
    float cosine;

    RS_LOAD_BYTE_PAIR(sine, cosine, particle->turn);

    float scale = RS_loadByte(particle->size_squish);

    scale *= 4.0f;

    RS_SET_SQUISHED_AXES(right, up, facing, cosine, sine, scale);

    scale = particle->size * RS_loadByte(particle->size_scale);

    RS_SET_CORNERS(corner_a, corner_b, right, up, scale);

    if (!RS_gamehubIsStopped()) {
        Vec3 view_position;
        Vec3 diagonal;

        PSMTXMultVec(&view_position, pdl_views[pdl_view_number]->camera->view_matrix[0], &particle->position);

        const ViewCamera *camera = pdl_views[pdl_view_number]->camera;

        if (view_position.u.values[2] >= -camera->near_distance)
            return;

        const float (*projection)[4] = camera->projection;

        diagonal.RS_setDifference(corner_a, corner_b);

        float length = RS_vec3Length(&diagonal);
        float coverage = length * (-projection[1][1] / view_position.u.values[2]);
        float share = 1.0f;

        if (coverage > 0.5f) {
            if (coverage >= 1.5f)
                share = 0.0f;
            else
                share -= coverage - 0.5f;
        }
        if (linked_effect != -1 && drawn_count == 0)
            RS_twisterSetStrength(linked_effect, share);
        particle->color.a = (u8)(particle->color.a * share);
    }
    drawn_count++;
    if (particle->color.a) {
        DisplayListWriter writer(*cursor);
        u16 normal = 0;

        writer.RS_setPixels(0, smoke_globals.pixels[(int)particle->frame]);
        writer.RS_begin(DISPLAY_LIST_QUADS, 4);
        if (light_scatter) {
            RS_WRITE_LIT_SQUARE_CORNERS(writer, particle->position, normal, corner_a, corner_b, particle->color.r, particle->color.g,
                                        particle->color.b, particle->color.a);
        } else {
            RS_WRITE_SQUARE_CORNERS(writer, particle->position, corner_a, corner_b, particle->color.r, particle->color.g, particle->color.b,
                                    particle->color.a);
        }
    }
}

// Sets up the graphics chip for drawing puffs of smoke. With light_scatter their corners have a second color and the haze of the air is added.
void FXPDLSmoke::RS_preDraw()
{
    StageCounters counters;

    smoke_light_scatter = light_scatter;
    fog = RS_vfxFogGet(2);
    RS_shadingResetMaterial(shading_state);
    if (!light_scatter) {
        GXSetNumTevStages(1);
        setTevColor(0, 15, 15, 15, 10, 0, 0, 1, 0, 0);
        setTevAlpha(0, 7, 4, 5, 7, 0, 0, 1, 0, 0);
        fn_7F63B978(0, 0, 0, 4);
        GXSetNumTexGens(1);
    } else {
        setTevColor(0, 15, 15, 15, 10, 0, 0, 1, 0, 0);
        setTevAlpha(0, 7, 4, 5, 7, 0, 0, 1, 0, 0);
        fn_7F63B978(0, 0, 0, 5);
    }
    GXSetTexCoordGen2(0, 1, 4, 60, 0, 125);
    GXSetZMode(1, 3, 0);
    GXSetZCompLoc(1);
    GXSetCullMode(0);
    if (!light_scatter) {
        GXSetNumChans(1);
        fn_7F63965C(4, 0, 1, 1, 0, 0, 2);
    } else {
        fn_7F63965C(5, 0, 1, 1, 0, 0, 2);
    }
    GXClearVtxDesc();
    GXSetVtxDesc(9, 1);
    if (!light_scatter) {
        GXSetVtxDesc(11, 1);
    } else {
        GXSetVtxDesc(11, 1);
        GXSetVtxDesc(12, 1);
    }
    GXSetVtxDesc(13, 1);
    GXSetVtxAttrFmt(0, 9, 1, 4, 0);
    if (!light_scatter) {
        GXSetVtxAttrFmt(0, 11, 1, 5, 0);
    } else {
        GXSetVtxAttrFmt(0, 11, 1, 3, 0);
        GXSetVtxAttrFmt(0, 12, 1, 5, 0);
    }
    GXSetVtxAttrFmt(0, 13, 1, 0, 0);
    GXLoadPosMtxImm(current_view->camera->view_matrix[0], 0);
    GXSetCurrentMtx(0);
    fn_7F63A210(&smoke_globals.textures[0], 0);
    if (light_scatter) {
        RS_stageCountersClear(&counters);
        counters.tev_stage = 1;
        counters.tex_coord = 1;
        counters.texture_map = 1;
        RS_effectAddFogStages(&counters, 4, 1);
        RS_stageCountersApply(&counters);
    }
}

// Sets up the graphics chip for drawing puffs of smoke with two frames of their animation at once, one fading into the other. With light_scatter the haze of the air is
// added.
void FXPDLSmokeBlend::RS_preDraw()
{
    StageCounters counters;

    smoke_blend_light_scatter = light_scatter;
    fog = RS_vfxFogGet(2);
    RS_shadingResetMaterial(shading_state);
    if (!light_scatter) {
        GXSetNumTevStages(3);
        setTevColor(0, 15, 15, 15, 15, 0, 0, 1, 0, 0);
        setTevColor(1, 15, 15, 15, 15, 0, 0, 1, 0, 0);
        setTevColor(2, 15, 15, 15, 10, 0, 0, 1, 0, 0);
        setTevAlpha(0, 7, 4, 5, 7, 0, 0, 1, 0, 0);
        setTevAlpha(1, 4, 7, 5, 0, 0, 0, 1, 0, 0);
        setTevAlpha(2, 7, 0, 5, 7, 0, 0, 1, 0, 0);
        fn_7F63B978(0, 0, 0, 4);
        fn_7F63B978(1, 0, 1, 4);
        fn_7F63B978(2, 255, 255, 5);
        GXSetNumTexGens(1);
        GXSetNumChans(2);
        fn_7F63965C(4, 0, 1, 1, 0, 0, 2);
        fn_7F63965C(5, 0, 1, 1, 0, 0, 2);
    } else {
        setTevColor(0, 15, 15, 15, 15, 0, 0, 1, 0, 0);
        setTevColor(1, 15, 15, 15, 15, 0, 0, 1, 0, 0);
        setTevColor(2, 15, 15, 15, 4, 0, 0, 1, 0, 0);
        setTevAlpha(0, 7, 4, 1, 7, 0, 0, 1, 0, 0);
        setTevAlpha(1, 4, 7, 1, 0, 0, 0, 1, 0, 0);
        setTevAlpha(2, 7, 0, 2, 7, 0, 0, 1, 0, 0);
        fn_7F63B978(0, 0, 0, 255);
        fn_7F63B978(1, 0, 1, 255);
        fn_7F63B978(2, 255, 255, 255);
    }
    GXSetTexCoordGen2(0, 1, 4, 60, 0, 125);
    GXSetBlendMode(1, 4, 5, 0);
    GXSetZMode(1, 3, 0);
    GXSetZCompLoc(1);
    GXSetCullMode(0);
    GXClearVtxDesc();
    GXSetVtxDesc(9, 1);
    if (!light_scatter) {
        GXSetVtxDesc(11, 1);
        GXSetVtxDesc(12, 1);
    }
    GXSetVtxDesc(13, 1);
    GXSetVtxAttrFmt(0, 9, 1, 4, 0);
    if (!light_scatter) {
        GXSetVtxAttrFmt(0, 11, 1, 5, 0);
        GXSetVtxAttrFmt(0, 12, 1, 5, 0);
    }
    GXSetVtxAttrFmt(0, 13, 1, 0, 0);
    GXLoadPosMtxImm(current_view->camera->view_matrix[0], 0);
    GXSetCurrentMtx(0);
    fn_7F63A210(&smoke_globals.textures[0], 0);
    fn_7F63A210(&smoke_globals.textures[12], 1);
    if (light_scatter) {
        RS_stageCountersClear(&counters);
        counters.tev_stage = 3;
        counters.tex_coord = 1;
        counters.texture_map = 2;
        RS_effectAddFogStages(&counters, 5, 0);
        RS_stageCountersApply(&counters);
    }
}

// Draws a puff of smoke: a square that faces the camera, with a picture of the animation of smoke fading into the next one. It fades when it covers too much of
// the view.
void FXPDLSmokeBlend::RS_drawParticle(void *data, u8 **cursor)
{
    SmokeParticle *particle = (SmokeParticle *)data;

    if (particle->frame < 0.0f)
        return;

    const Matrix34 &facing = pdl_views[pdl_view_number]->camera->facing_matrix[0];
    Vec3 right;
    Vec3 up;
    Vec3 corner_b;
    Vec3 corner_a;
    float sine;
    float cosine;

    RS_LOAD_BYTE_PAIR(sine, cosine, particle->turn);

    float scale = RS_loadByte(particle->size_squish);

    scale *= 4.0f;

    RS_SET_SQUISHED_AXES(right, up, facing, cosine, sine, scale);

    scale = particle->size * RS_loadByte(particle->size_scale);

    RS_SET_CORNERS(corner_a, corner_b, right, up, scale);

    if (!RS_gamehubIsStopped()) {
        Vec3 view_position;
        Vec3 diagonal;

        PSMTXMultVec(&view_position, pdl_views[pdl_view_number]->camera->view_matrix[0], &particle->position);

        const ViewCamera *camera = pdl_views[pdl_view_number]->camera;

        if (view_position.u.values[2] >= -camera->near_distance)
            return;

        const float (*projection)[4] = camera->projection;

        diagonal.RS_setDifference(corner_a, corner_b);

        float length = RS_vec3Length(&diagonal);
        float coverage = length * (-projection[1][1] / view_position.u.values[2]);
        float share = 1.0f;

        if (coverage > 0.5f) {
            if (coverage >= 1.5f)
                share = 0.0f;
            else
                share -= coverage - 0.5f;
        }
        if (linked_effect != -1 && drawn_count == 0)
            RS_twisterSetStrength(linked_effect, share);
        particle->color.a = (u8)(particle->color.a * share);
    }
    drawn_count++;
    if (particle->color.a) {
        float frame = particle->frame;
        int next_picture = (int)frame;
        int picture = next_picture - 1;

        if (picture < 0)
            picture = 6;

        // How much of the first picture there is.
        u8 blend = (u8)((1.0f - (frame - next_picture)) * 255.0f);
        DisplayListWriter writer(*cursor);

        if (light_scatter) {
            Color color;

            color.a = blend;
            writer.RS_setStageColor(1, color);
            writer.RS_setStageColor(2, particle->color);
        }
        writer.RS_setPixels(0, smoke_globals.pixels[picture]);
        writer.RS_setPixels(1, smoke_globals.pixels[next_picture]);

        u8 zero = 0; // for the first color and the corners of the picture

        writer.RS_begin(DISPLAY_LIST_QUADS, 4);
        if (light_scatter) {
            RS_WRITE_SUM(writer, particle->position, corner_a);
            writer.RS_write(zero, zero);
            RS_WRITE_SUM(writer, particle->position, corner_b);
            writer.RS_write((u8)1, zero);
            RS_WRITE_DIFFERENCE(writer, particle->position, corner_a);
            writer.RS_write((u8)1, (u8)1);
            RS_WRITE_DIFFERENCE(writer, particle->position, corner_b);
            writer.RS_write(zero, (u8)1);
        } else {
            RS_WRITE_SUM(writer, particle->position, corner_a);
            RS_WRITE_BLENDED_CORNER(writer, false, zero, blend, particle->color, particle->color.a, zero, zero);
            RS_WRITE_SUM(writer, particle->position, corner_b);
            RS_WRITE_BLENDED_CORNER(writer, false, zero, blend, particle->color, particle->color.a, (u8)1, zero);
            RS_WRITE_DIFFERENCE(writer, particle->position, corner_a);
            RS_WRITE_BLENDED_CORNER(writer, false, zero, blend, particle->color, particle->color.a, (u8)1, (u8)1);
            RS_WRITE_DIFFERENCE(writer, particle->position, corner_b);
            RS_WRITE_BLENDED_CORNER(writer, false, zero, blend, particle->color, particle->color.a, zero, (u8)1);
        }
    }
}

// Loads the pictures of the animation of smoke, and makes the effect for smoke that other code adds, if it may have particles.
void PDLSmokeManager::RS_init(const int *max_particles)
{
    unsigned int size;

    RS_memClear(&smoke_globals, sizeof(smoke_globals));
    smoke_globals.unk_2d4 = 1;
    smoke_globals.file = RS_packagesFindFile("smoke", &size);

    // The pictures of all frames lie behind each other.
    unsigned char *pixels = smoke_globals.file->pixels;

    size = (size - 32) / 20;
    for (int i = 0; i < 20; i++) {
        fn_7F63999C(&smoke_globals.textures[i], pixels, smoke_globals.file->width, smoke_globals.file->height, 0, 0, 0, 1);
        fn_7F639C30(&smoke_globals.textures[i], 5, 1, 0.0f, smoke_globals.file->mipmap_count - 1, 0.0f, 0, 0, 0);
        smoke_globals.pixels[i] = pixels;
        pixels += size;
    }
    if (*max_particles > 0) {
        int id = RS_pdlCreate<PDLSmokeManager>(30, 36, *max_particles);

        smoke_globals.manager = dynamic_cast<PDLSmokeManager *>(PDLManager::RS_getPtrById(id));
    }
}

// Makes smoke at an object, where something was hit, or at a place; not in space. is_allocated: params is freed with the effect, or at once if there is no
// room for it. Returns the effect's handle, or -1.
int RS_fxSpawnSmoke(R3Object *object, const EffectPlace &place, const FXPARAM_Smoke *params, int is_allocated)
{
    if (current_level->in_space) {
        if (is_allocated)
            RS_memFree((void *)params);
        return PDL_INVALID_ID;
    }

    Transform transform;

    if (!params->startsAtHit) {
        if (object) {
            transform = object->transform;
        } else if (place.message && place.message->hit) {
            transform.position = place.message->hit->position;
            transform.rotation[1] = place.message->hit->normal_2;
            transform.rotation[0].RS_setPerpendicular(transform.rotation[1]);
            RS_vec3Cross(&transform.rotation[2], &transform.rotation[0], &transform.rotation[1]);
            transform.velocity.RS_clear();
            transform.speed = 0.0f;
            transform.scale = 1.0f;
        } else if (place.transform) {
            transform = *place.transform;
            transform.velocity.RS_clear();
            transform.speed = 0.0f;
            transform.scale = 1.0f;
        }
    } else {
        if (place.message && place.message->hit) {
            transform.position = place.message->hit->position;
            transform.rotation[1] = place.message->hit->normal_2;
            transform.rotation[0].RS_setPerpendicular(transform.rotation[1]);
            RS_vec3Cross(&transform.rotation[2], &transform.rotation[0], &transform.rotation[1]);
            transform.velocity.RS_clear();
            transform.speed = 0.0f;
            transform.scale = 1.0f;
        } else if (object) {
            transform = object->transform;
        } else if (place.transform) {
            transform = *place.transform;
            transform.velocity.RS_clear();
            transform.speed = 0.0f;
            transform.scale = 1.0f;
        }
    }

    if (params->isUpright) {
        transform.rotation[0] = x_vector;
        transform.rotation[1] = y_vector;
        transform.rotation[2] = z_vector;
    }

    int heat = PDL_INVALID_ID;

    if (params->withHeat)
        heat = RS_fxSpawnTwister(object, &place, &fxparam_smoke_detail_twister);

    int id;

    if (params->blend)
        id = RS_pdlCreate<FXPDLSmokeBlend>(9, 12, params->sizeOfPool);
    else
        id = RS_pdlCreate<FXPDLSmoke>(8, 11, params->sizeOfPool);

    FXPDLSmoke *smoke = dynamic_cast<FXPDLSmoke *>(PDLManager::RS_getPtrById(id));

    if (smoke) {
        if (is_allocated)
            smoke->RS_setOwnData(params);
        smoke->RS_init(&transform, object, &place, params);
        RS_pdlSetData(id, params);
        smoke->linked_effect = heat;
        smoke->lod = &params->lod;
        if (params->preRollSec > 0.0f)
            smoke->RS_preRoll(params->preRollSec, retrace_seconds);
    } else if (is_allocated) {
        RS_memFree((void *)params);
        PDLManager::RS_remove(heat);
    }
    return id;
}

// Makes the smoke of something that crashes or burns, with the settings of RS_fxSpawnSmoke filled in from simpler ones.
int RS_fxSpawnCrashSmoke(const CrashSmokeParams *params, const Transform *place)
{
    FXPARAM_Smoke *smoke = (FXPARAM_Smoke *)RS_memAlloc(sizeof(FXPARAM_Smoke), 256);

    smoke->lod.distances[0] = 1000.0f;
    smoke->lod.distances[1] = 3000.0f;
    smoke->lod.distances[2] = 10000.0f;
    smoke->startsAtHit = 0;
    smoke->isUpright = 1;
    smoke->blend = 1;
    smoke->additiveBlend = 0;
    smoke->numParticles = -1;
    smoke->preRollSec = 0.0f;
    smoke->emitRadiusMin = params->emit_radius_min;
    smoke->emitRadiusMax = params->emit_radius_max;
    smoke->emitAngleMin = params->emit_angle_min;
    smoke->emitAngleMax = params->emit_angle_max;
    smoke->speed = params->speed_min + (params->speed_max - params->speed_min) * 0.5f;
    if (params->speed_min > 0.0f)
        smoke->speedVariation = (params->speed_max - params->speed_min) * 0.5f / params->speed_min;
    else
        smoke->speedVariation = 0.0f;
    smoke->riseMin = params->rise_min;
    smoke->riseMax = params->rise_max;
    smoke->releasePerSec = params->release_per_second;
    smoke->releasePerSecVariation = 0.05f;
    if (params->frame_speed > 0.0f)
        smoke->sizeOfPool = fn_8003E6C4((smoke->releasePerSec
                                         + smoke->releasePerSec * smoke->releasePerSecVariation) * (20.0f / params->frame_speed) * 1.05f);
    else
        smoke->sizeOfPool = 256;
    if (smoke->sizeOfPool < 32)
        smoke->sizeOfPool = 32;
    smoke->releaseDecrease = 0.0f;
    smoke->releaseDecreaseVariation = 0.0f;
    smoke->lifeTime = 0.0f;
    smoke->lifeTimeVariation = 0.0f;
    if (params->size > 0.0f) {
        smoke->size = params->size + params->size_random * 0.5f;
        smoke->sizeVariation = params->size_random * 0.5f / params->size;
    } else {
        smoke->size = 1.0f;
        smoke->sizeVariation = 0.0f;
    }
    smoke->endSize = smoke->size + params->growth * smoke->size;
    smoke->endSizeVariation = 0.0f;
    smoke->sizeScale = 1.0f;
    smoke->sizeScaleGrow = 0.0f;
    smoke->sizeSquish = 1.0f;
    smoke->unk_9c = 1.0f;
    if (params->frame_speed > 0.0f) {
        smoke->frameSpeed = params->frame_speed + params->frame_speed_random * 0.5f;
        smoke->frameSpeedVariation = params->frame_speed_random * 0.5f / params->frame_speed;
    } else {
        smoke->frameSpeed = 20.0f;
        smoke->frameSpeedVariation = 0.0f;
    }
    smoke->rotMinDPS = 12;
    smoke->rotMaxDPS = 20;
    smoke->alphaDecrease = 0.0f;
    smoke->stopsLoopingEarly = 1;
    smoke->colors[0] = *params->color_1;
    smoke->colors[1] = params->color_2 ? *params->color_2 : *params->color_1;
    smoke->withHeat = 0;
    smoke->useOffset = 0;
    smoke->attachToObject = 1;
    smoke->stopsWithoutOwner = 1;

    R3Object *object = RS_handleToObject(params->object_handle);
    EffectPlace smoke_place;

    smoke_place.RS_clear();
    if (object) {
        smoke_place.owner = params->object_handle;
        smoke_place.transform = object->flags & OBJECT_NEW ? 0 : &object->transform;
        return RS_fxSpawnSmoke(object, smoke_place, smoke, 1);
    }
    if (!place) {
        RS_memFree(smoke);
        return -1;
    }
    smoke_place.transform = place;
    return RS_fxSpawnSmoke(0, smoke_place, smoke, 1);
}

extern "C" {

// Adds one puff of smoke at an object, where something was hit, or at a place; not in space.
void RS_fxSpawnSmokeMaverick(R3Object *object, const EffectPlace *place, const FXPARAM_SmokeMaverick *params)
{
    if (current_level->in_space)
        return;

    Transform transform;

    if (!params->startsAtHit) {
        if (object) {
            transform = object->transform;
        } else if (place->message && place->message->hit) {
            transform.position = place->message->hit->position;
            transform.rotation[1] = place->message->hit->normal_2;
            transform.rotation[0].RS_setPerpendicular(transform.rotation[1]);
            RS_vec3Cross(&transform.rotation[2], &transform.rotation[0], &transform.rotation[1]);
            transform.velocity.RS_clear();
            transform.speed = 0.0f;
            transform.scale = 1.0f;
        } else if (place->transform) {
            transform = *place->transform;
            transform.velocity.RS_clear();
            transform.speed = 0.0f;
            transform.scale = 1.0f;
        }
    } else {
        if (place->message && place->message->hit) {
            transform.position = place->message->hit->position;
            transform.rotation[1] = place->message->hit->normal_2;
            transform.rotation[0].RS_setPerpendicular(transform.rotation[1]);
            RS_vec3Cross(&transform.rotation[2], &transform.rotation[0], &transform.rotation[1]);
            transform.velocity.RS_clear();
            transform.speed = 0.0f;
            transform.scale = 1.0f;
        } else if (object) {
            transform = object->transform;
        } else if (place->transform) {
            transform = *place->transform;
            transform.velocity.RS_clear();
            transform.speed = 0.0f;
            transform.scale = 1.0f;
        }
    }

    Matrix34 matrix;
    Vec3 position;
    Vec3 velocity;

    RS_mtxInverseNoScale(matrix, *Mtx43ToMtxScaled(&transform, matrix));
    fn_8003E8E0(&position, matrix, &params->pOffset);
    position.RS_add(transform.position);
    fn_8003E8E0(&velocity, matrix, &params->velocity);
    velocity.RS_addScaled(transform.velocity, params->parentObjSpeedScale);

    SmokeStart start;

    start.stays_visible = 1;
    smoke_globals.manager->RS_spawn(&position, params->diameter, params->diameterAdd, params->aniSpd, params->aniSpdAdd, params->growth, 0.0f,
                                    params->delay, params->startFrm, params->fadeOut, 2, params->colors, &velocity, 0, &start);
}

}

OBJflakSmokeHarvey *OBJflakSmokeHarvey::RS_create(int type)
{
    return new OBJflakSmokeHarvey(type);
}

// Starts the smoke of a place in the level data that is a ball: takes over its numbers.
int OBJflakSmokeHarvey::RS_initBall(const L3DsmokeBall *l3d_ball)
{
    this->l3d_ball = l3d_ball;
    l3d_box = 0;
    RS_transformReset(&RS_changeTransform());
    transform.position = l3d_ball->position;
    height_range = l3d_ball->numbers.height_high - l3d_ball->numbers.height_low;
    RS_objectAddType(this, GRP_PARTICLE_EMITTERS);

    RS_resetMessage();
    bounds.center = l3d_ball->position;
    bounds.radius = l3d_ball->radius;
    RS_transformReset(&place);
    place.position = l3d_ball->position;
    place.velocity.RS_set(l3d_ball->radius, l3d_ball->radius, l3d_ball->radius);
    RS_applyTransform();

    damage = l3d_ball->numbers.hit.damage;
    is_dangerous = l3d_ball->numbers.hit.is_dangerous != 0;
    hit_radius = l3d_ball->numbers.hit.radius;
    rate_low = l3d_ball->numbers.rate_low;
    rate_high = l3d_ball->numbers.rate_high;
    size.RS_set(l3d_ball->numbers.size_low, l3d_ball->numbers.size_high);
    growth.RS_set(l3d_ball->numbers.growth_low, l3d_ball->numbers.growth_high);
    speed.RS_set(l3d_ball->numbers.speed_low, l3d_ball->numbers.speed_high);
    angle.RS_set(l3d_ball->numbers.angle_low, l3d_ball->numbers.angle_high);
    life_time.RS_set(l3d_ball->numbers.life_time_low, l3d_ball->numbers.life_time_high);
    rotation_low = l3d_ball->numbers.rotation_low;
    rotation_high = l3d_ball->numbers.rotation_high;
    particle_count = 1.0f;
    return 1;
}

// Starts the smoke of a place in the level data that is a box: takes over its numbers. The velocity in its transforms is half the
// size of the box.
int OBJflakSmokeHarvey::RS_initBox(const L3DsmokeBox *l3d_box)
{
    this->l3d_box = l3d_box;
    l3d_ball = 0;
    Transform &transform = RS_changeTransform();
    RS_transformReset(&transform);

    Matrix34 matrix;
    RS_mtxFromRotX(matrix, this->l3d_box->rotation[0]);
    RS_mtxRotY(matrix, this->l3d_box->rotation[1]);
    RS_mtxRotZ(matrix, this->l3d_box->rotation[2]);
    RS_mtxGetAxes(matrix, &transform.rotation[0], &transform.rotation[1], &transform.rotation[2]);
    transform.velocity.RS_setScaled(this->l3d_box->size, 0.5f);
    transform.position.u.values[0] = this->l3d_box->position.u.values[0] + transform.rotation[0].u.values[0] * transform.velocity.u.values[0]
        + transform.rotation[1].u.values[0] * transform.velocity.u.values[1] + transform.rotation[2].u.values[0] * transform.velocity.u.values[2];
    transform.position.u.values[1] = this->l3d_box->position.u.values[1] + transform.rotation[0].u.values[1] * transform.velocity.u.values[0]
        + transform.rotation[1].u.values[1] * transform.velocity.u.values[1] + transform.rotation[2].u.values[1] * transform.velocity.u.values[2];
    transform.position.u.values[2] = this->l3d_box->position.u.values[2] + transform.rotation[0].u.values[2] * transform.velocity.u.values[0]
        + transform.rotation[1].u.values[2] * transform.velocity.u.values[1] + transform.rotation[2].u.values[2] * transform.velocity.u.values[2];
    height_range = this->l3d_box->numbers.height_high - this->l3d_box->numbers.height_low;
    RS_objectAddType(this, GRP_PARTICLE_EMITTERS);

    RS_resetMessage();
    place = transform;
    bounds.center = transform.position;
    bounds.radius = RS_vec3Length(&transform.velocity);
    RS_applyTransform();

    damage = l3d_box->numbers.hit.damage;
    is_dangerous = l3d_box->numbers.hit.is_dangerous != 0;
    hit_radius = l3d_box->numbers.hit.radius;
    rate_low = l3d_box->numbers.rate_low;
    rate_high = l3d_box->numbers.rate_high;
    size.RS_set(l3d_box->numbers.size_low, l3d_box->numbers.size_high);
    growth.RS_set(l3d_box->numbers.growth_low, l3d_box->numbers.growth_high);
    speed.RS_set(l3d_box->numbers.speed_low, l3d_box->numbers.speed_high);
    angle.RS_set(l3d_box->numbers.angle_low, l3d_box->numbers.angle_high);
    life_time.RS_set(l3d_box->numbers.life_time_low, l3d_box->numbers.life_time_high);
    rotation_low = l3d_box->numbers.rotation_low;
    rotation_high = l3d_box->numbers.rotation_high;
    particle_count = 1.0f;
    return 1;
}

// Whether the puffs of smoke of a place appear now: if the level data names a flag, that has to be set, and if it names a counter, that has to be
// at least the minimum there. Without either of them they always appear.
int OBJflakSmokeHarvey::RS_isConditionMet() const
{
    int number;

    if (l3d_box) {
        number = RS_getHandleIndex(l3d_box->condition.flag);
        if (number >= 0 && !RS_isFlagSet(number))
            return 0;
        number = RS_getHandleIndex(l3d_box->condition.counter);
        if (number >= 0 && RS_getCounter(number) < l3d_box->condition.minimum)
            return 0;
    } else {
        number = RS_getHandleIndex(l3d_ball->condition.flag);
        if (number >= 0 && !RS_isFlagSet(number))
            return 0;
        number = RS_getHandleIndex(l3d_ball->condition.counter);
        if (number >= 0 && RS_getCounter(number) < l3d_ball->condition.minimum)
            return 0;
    }
    return 1;
}

inline float sinCos(float *cosine, float angle) { return RS_sinCos(cosine, angle); }

// Each frame: makes the puffs of smoke of a place in the level data, a random number of them at random places in the ball or the box, but
// only while one of the players can see the place. Also sends the message of a puff that has hit a craft.
void OBJflakSmokeHarvey::RS_update()
{
    if (!OBJflakSmokeHarvey::RS_isConditionMet())
        return;

    const Sphere *sphere = RS_getSphere();
    float radius = sphere->radius;
    if (radius < current_game->has_no_landscape)
        radius = current_game->has_no_landscape;
    if (!RS_visibleWithinRange(sphere, radius != 0.0f ? 5000.0f : 1000.0f))
        return;

    if (sends_message)
        RS_objectSendMessageByHandle(&message, target_handle);
    sends_message = 0;

    particle_count += RS_randRange(rate_low, rate_high) * frame_seconds;
    if (particle_count > 1.0f) {
        int count = fn_8003E69C(particle_count);
        float age_step = 1.0f / (count + 1);
        float age = 0.0f;

        while (count-- > 0) {
            Vec3 position;
            const Transform &transform = RS_changeTransform();

            if (l3d_ball) {
                switch (l3d_ball->numbers.place_kind) {
                case SMOKE_PLACE_GROUND:
                case SMOKE_PLACE_HEIGHT: {
                    float distance = RS_randFloatMax(l3d_ball->radius);
                    float cosine;
                    float sine = sinCos(&cosine, RS_randFloatAroundZero(3.1415927f)) * distance;

                    cosine *= distance;
                    float height = RS_randFloatMax(height_range) + l3d_ball->numbers.height_low;

                    position.u.values[0] = transform.position.u.values[0] + sine * transform.rotation[0].u.values[0] + cosine * transform.rotation[2].u.values[0];
                    position.u.values[2] = transform.position.u.values[2] + sine * transform.rotation[0].u.values[2] + cosine * transform.rotation[2].u.values[2];
                    if (l3d_ball->numbers.place_kind == SMOKE_PLACE_GROUND) {
                        RS_landscapeSampleHeight(position.u.values[0], position.u.values[2], &position.u.values[1], 0);
                        position.u.values[1] += height;
                    } else {
                        position.u.values[1] = RS_randRange(l3d_ball->numbers.height_low, l3d_ball->numbers.height_high);
                    }
                    break;
                }
                case SMOKE_PLACE_ANY: {
                    Vec3 direction;

                    RS_randDirection(&direction);
                    position.RS_setAlong(transform.position, direction, RS_randFloat() * l3d_ball->radius);
                    break;
                }
                }
            } else {
                switch (l3d_box->numbers.place_kind) {
                case SMOKE_PLACE_GROUND:
                case SMOKE_PLACE_HEIGHT: {
                    float x = RS_randFloatAroundZero(transform.velocity.u.values[0]);
                    float z = RS_randFloatAroundZero(transform.velocity.u.values[2]);
                    float height = RS_randFloatMax(height_range) + l3d_box->numbers.height_low;

                    position.u.values[0] = transform.position.u.values[0] + transform.rotation[0].u.values[0] * x + transform.rotation[2].u.values[0] * z;
                    position.u.values[2] = transform.position.u.values[2] + transform.rotation[0].u.values[2] * x + transform.rotation[2].u.values[2] * z;
                    if (l3d_box->numbers.place_kind == SMOKE_PLACE_GROUND) {
                        RS_landscapeSampleHeight(position.u.values[0], position.u.values[2], &position.u.values[1], 0);
                        position.u.values[1] += height;
                    } else {
                        position.u.values[1] = RS_randRange(l3d_box->numbers.height_low, l3d_box->numbers.height_high);
                    }
                    break;
                }
                case SMOKE_PLACE_ANY: {
                    Vec3 offset;

                    offset.u.values[0] = RS_randFloatAroundZero(transform.velocity.u.values[0]);
                    offset.u.values[1] = RS_randFloatAroundZero(transform.velocity.u.values[1]);
                    offset.u.values[2] = RS_randFloatAroundZero(transform.velocity.u.values[2]);
                    RS_transformPoint(&transform, &position, &offset);
                    break;
                }
                }
            }

            float size = this->size.RS_getRandom();
            if (RS_fxIsSphereVisible(&position, size * 2.0f, 10000.0f)) {
                float growth = this->growth.RS_getRandom();
                float rotation = RS_randSign(RS_randIntRange(rotation_low, rotation_high));
                float life_time = this->life_time.RS_getRandom();
                Vec3 velocity;

                velocity.RS_set(0.0f, speed.RS_getRandom(), 0.0f);
                RS_randDirectionNear(&velocity, &velocity, angle.RS_getRandom());
                if (smoke_globals.manager) {
                    SmokeStart start;
                    start.age = age;

                    start.callback = is_dangerous ? RS_flakSmokeCallback : 0;
                    start.callback_data = this;
                    smoke_globals.manager->RS_spawn(&position, size, 0.0f, life_time, 0.0f, growth, rotation, 0.0f, 0.0f,
                                                    0.0f, 0, 0, &velocity, 0, &start);
                }
            }
            age += age_step;
        }
        particle_count = RS_floatFraction(particle_count);
    }
}

// While a puff of smoke is there: hits the craft of a player that it touches. The nearer the craft is, the more damage it takes. The message is only
// sent in the next frame. Returns 0 then, so that it is not called again.
int OBJflakSmokeHarvey::RS_hitCraft(const Vec3 *position, float size, float progress)
{
    float radius = size * hit_radius;

    for (unsigned int i = 0; i < player_manager->RS_getCount(); i++) {
        PLAYER *player = player_manager->RS_getPlayer(i);
        if (!player)
            continue;
        R3Object *craft = player->RS_getObject();
        if (!craft)
            continue;
        const Sphere *sphere = craft->RS_getSphere();
        if (!sphere)
            continue;

        hit_direction.RS_setDifference(sphere->center, *position);
        float distance = hit_direction.RS_dot(hit_direction);
        if (distance < (radius + sphere->radius) * (radius + sphere->radius) && progress < 0.8f) {
            float radius_squared = radius * radius;
            if (radius_squared > 0.0f) {
                message.damage = (int)(damage * (radius_squared - distance) / radius_squared);
                RS_vec3Normalize(&hit_direction);
            } else {
                message.damage = 0;
                hit_direction = y_vector;
            }
            message.direction = &hit_direction;
            sends_message = 1;
            target_handle = craft->handle;
            return 0;
        }
    }
    return 1;
}

// Makes the objects for smoke when a level starts: goes through both kinds of entries for it in the level data.
void RS_flakSmokesCreate(void)
{
    int handle;

    for (handle = RS_l3dFindByClass(L3D_CLASS_SMOKE_BALL, 0); handle != 0xffff; handle = RS_l3dFindByClass(L3D_CLASS_SMOKE_BALL, handle)) {
        L3Dobject *l3d_obj = RS_l3dFromHandle(handle);
        if (l3d_obj != 0)
            (OBJflakSmokeHarvey::RS_create(GRP_AI))->RS_initBall((L3DsmokeBall *)l3d_obj);
    }

    for (handle = RS_l3dFindByClass(L3D_CLASS_SMOKE_BOX, 0); handle != 0xffff; handle = RS_l3dFindByClass(L3D_CLASS_SMOKE_BOX, handle)) {
        L3Dobject *l3d_obj = RS_l3dFromHandle(handle);
        if (l3d_obj != 0)
            (OBJflakSmokeHarvey::RS_create(GRP_AI))->RS_initBox((L3DsmokeBox *)l3d_obj);
    }
}

// Gives the pictures of smoke: 20 of them, of which most effects use 7 as an animation.
void PDLSmokeManager::RS_getFrames(TextureObject **textures, void ***pixels, int *texture_count, int *frame_count)
{
    *textures = smoke_globals.textures;
    *pixels = smoke_globals.pixels;
    *texture_count = 20;
    *frame_count = 7;
}

// Sets the graphics chip back to the usual settings.
void PDLSmokeManager::RS_postDraw()
{
    RS_materialRestoreState(0);
}

PDLSmokeManager::PDLSmokeManager(int max_particles) : PDLSystem(sizeof(ManagedSmokeParticle), max_particles)
{
    flags |= 0x110c;
    emit_rate = 0.0f;
    emit_rate_random = 0.0f;
    emit_rate_decrease = 0.0f;
    emit_rate_decrease_decrease = 0.0f;
    new_life_time_random = 0.0f;
    new_life_time = 0.0f;
    emit_count = -1;
    rotation_speed_min = 12;
    rotation_speed_max = 20;
}

PDLSmokeManager::~PDLSmokeManager()
{
    PDLSystem::RS_leaveManager();
}

void PDLSmokeManager::RS_setPackedFormats()
{
    RS_SET_PACKED_FORMATS(PACKED_FORMAT(PACKED_S8, 7), PACKED_FORMAT(PACKED_S16, 10));
}

void FXPDLSmoke::RS_postDraw()
{
}

const Sphere *FXPDLSmoke::RS_getDataBounds(float *growth_scale)
{
    if (data) {
        *growth_scale = data->bsphere.growth_scale;
        return &data->bsphere.RS_getSphere();
    }
    return 0;
}

FXPDLSmoke::FXPDLSmoke(int max_particles) : PDLSystem(sizeof(SmokeParticle), max_particles)
{
    linked_effect = -1;
    flags |= PDLSYS_HAS_VIEW_UPDATE | PDLSYS_HAS_DRAW_UPDATE;
}

// The effect that fades with it goes as well.
FXPDLSmoke::~FXPDLSmoke()
{
    if (linked_effect != -1)
        PDLManager::RS_remove(linked_effect);
    PDLSystem::RS_leaveManager();
}

// The owner of the smoke is gone: with stops_without_owner it makes no new particles from now on. It always stays until the last ones are gone.
int FXPDLSmoke::RS_onOwnerGone()
{
    if (stops_without_owner) {
        emit_count = 0;
        emit_rate_random = 0.0f;
        emit_rate = 0.0f;
    }
    return 1;
}

// Turns the smoke upright again, if its settings want that.
void FXPDLSmoke::RS_afterMove(float)
{
    if (params->isUpright) {
        transform.rotation[0] = x_vector;
        transform.rotation[1] = y_vector;
        transform.rotation[2] = z_vector;
    }
}

void FXPDLSmoke::RS_setPackedFormats()
{
    RS_SET_PACKED_FORMATS(PACKED_FORMAT(PACKED_S8, 7), PACKED_FORMAT(PACKED_S16, 10));
}

// Works out how fast the smoke rises, once in each frame (for the first view): the more it already goes up or down by itself, the less.
void FXPDLSmoke::RS_updateView(int view)
{
    if (view == 0)
        rise_scale = 1.0f - RS_abs(minus_y_vector.RS_dot(transform.rotation[1]));
}

// Before each effect of this kind after the first one: sets up the graphics chip again if the previous one was lit in another way, and sets how it is blended.
void FXPDLSmoke::RS_preDrawUpdate()
{
    if (light_scatter != smoke_light_scatter)
        RS_preDraw();
    if (additive_blend)
        GXSetBlendMode(1, 4, 1, 0);
    else
        GXSetBlendMode(1, 4, 5, 0);
    drawn_count = 0;
}

// Sets the graphics chip back to the usual settings.
void FXPDLSmokeBlend::RS_postDraw()
{
    RS_materialRestoreState(0);
}

const Sphere *FXPDLSmokeBlend::RS_getDataBounds(float *growth_scale)
{
    if (data) {
        *growth_scale = data->bsphere.growth_scale;
        return &data->bsphere.RS_getSphere();
    }
    return 0;
}

// Constructor of the other effect for smoke, FXPDLSmokeBlend.
FXPDLSmokeBlend::FXPDLSmokeBlend(int max_particles) : FXPDLSmoke(max_particles, sizeof(SmokeParticle))
{
    flags |= PDLSYS_HAS_VIEW_UPDATE | PDLSYS_HAS_DRAW_UPDATE;
}

FXPDLSmokeBlend::~FXPDLSmokeBlend()
{
    PDLSystem::RS_leaveManager();
}

// Before each effect of this kind after the first one: sets up the graphics chip again if the previous one was lit in another way, and sets how it is blended.
void FXPDLSmokeBlend::RS_preDrawUpdate()
{
    if (light_scatter != smoke_blend_light_scatter)
        RS_preDraw();
    if (additive_blend)
        GXSetBlendMode(1, 4, 1, 0);
    else
        GXSetBlendMode(1, 4, 5, 0);
    drawn_count = 0;
}

extern "C" {

// Removes the smoke that other code adds, at the end of a level, and forgets the pictures of smoke.
void RS_fxSmokeFree()
{
    delete smoke_globals.manager;
    RS_textureCacheRemoveAllTextures();
    RS_memClear(&smoke_globals, sizeof(smoke_globals));
}

}

// Adds one puff of smoke to the usual manager.
void RS_fxSpawnSmokePuff(const Vec3 *position, float diameter, float diameter_add, float growth, float ani_speed, float ani_speed_add,
                         float start_frame, float delay, float fade_out, int color_count, const Color *colors, const Vec3 *velocity, const Vec3 *acceleration)
{
    if (smoke_globals.manager)
        smoke_globals.manager->RS_spawn(position, diameter, diameter_add, ani_speed, ani_speed_add, growth, 1e9f, delay, start_frame, fade_out,
                                        color_count, colors, velocity, acceleration, 0);
}

// Removes all smoke that other code has added.
void RS_fxSmokePuffsRemoveAll()
{
    if (smoke_globals.manager)
        smoke_globals.manager->RS_removeAllParticles();
}

FXPARAM_Smoke *RS_smokeParamsCopy(const FXPARAM_Smoke *params)
{
    FXPARAM_Smoke *copy = (FXPARAM_Smoke *)RS_memAlloc(sizeof(FXPARAM_Smoke), 0);
    RS_memCopy(copy, params, sizeof(FXPARAM_Smoke));
    return copy;
}

// Makes the smoke of some settings larger and faster. If that changes anything, it is without heat.
void RS_smokeParamsScale(FXPARAM_Smoke *params, const float size, float speed)
{
    params->bsphere.radius *= size;
    params->bsphere.center.RS_scale(size);
    params->sizeOfPool = (int)(params->sizeOfPool * (1.0f / size));
    params->releasePerSec *= 1.0f / size;
    params->emitRadiusMin *= size;
    params->emitRadiusMax *= size;
    params->size *= size;
    params->endSize *= size;
    params->speed *= speed;
    params->frameSpeed *= speed;
    params->alphaDecrease *= speed;
    if (size != 1.0f || speed != 1.0f)
        params->withHeat = 0;
}

// What a puff of smoke of a place calls each frame while it is there: whether it hits a craft.
int RS_flakSmokeCallback(void *callback_data, const Vec3 *position, float size, float progress)
{
    return ((OBJflakSmokeHarvey *)callback_data)->RS_hitCraft(position, size, progress);
}

// The sphere around all smoke of a place, not only while there are some. Returns that there is one.
int OBJflakSmokeHarvey::RS_calcSphere(Sphere *result)
{
    if (result)
        *result = bounds;
    return 1;
}

// The sphere around all smoke of a place.
const Sphere *OBJflakSmokeHarvey::RS_getSphere()
{
    return &bounds;
}

// Gives the transform that turns a ball or box of size 1 into the whole place. Returns that there is one.
int OBJflakSmokeHarvey::RS_calcBox(Transform *result)
{
    if (result)
        *result = place;
    return 1;
}

void OBJflakSmokeHarvey::RS_delete()
{
    delete this;
}
