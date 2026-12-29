// The classes PDLWaterSplashManager, PDLWaterRippleManager, FXPDLWaterParticles and FXPDLWaterSmoke.

class type_info;
#pragma implementation "PDLWaterSplashManager"
#pragma implementation "PDLWaterRippleManager"
#pragma implementation "FXPDLWaterParticles"
#pragma implementation "FXPDLWaterSmoke"

#include "characters/character.h"
#include "effects/effect.h"
#include "effects/effect_params.h"
#include "effects/marks.h"
#include "effects/vfx_color.h"
#include "globals.h"
#include "graphics/display_list.h"
#include "graphics/image.h"
#include "graphics/view.h"
#include "graphics_library.h"
#include "hud/pause.h"
#include "math_asm.h"
#include "models/model.h"
#include "objects/object.h"
#include "objects/object_table.h"
#include "particles/pdl_manager.h"
#include "shading/tev.h"
#include "vegetation/vegetation.h"
#include "weapons/laser.h"

// Makes the effect for splashes of water, and loads their model. max_particles: how many there can be at once; 0: none.
void PDLWaterSplashManager::RS_init(int max_particles)
{
    RS_memClear(&water_splash_globals, sizeof(water_splash_globals));
    if (max_particles) {
        int id = RS_pdlCreate<PDLWaterSplashManager>(28, 34, max_particles);

        water_splash_globals.manager = dynamic_cast<PDLWaterSplashManager *>(PDLManager::RS_getPtrById(id));
        water_splash_globals.model = RS_miniInstanceCreate("SFXWaterSplash", 0);
        RS_modelBundleStart();
        RS_modelBundleAddModel(water_splash_globals.model, 0);
        water_splash_globals.bundle = RS_modelBundleCreate(1, 0, 0.0f);
    }
}

// Moves a splash of water for one frame: it rises and falls while it gets wider, and fades. Returns 0 when it is gone.
int PDLWaterSplashManager::RS_updateParticle(void *data, float seconds)
{
    WaterSplashParticle *splash = (WaterSplashParticle *)data;
    Curve *curve = &splash->growth;
    float growth = RS_curveStep(curve, seconds);

    if (curve->progress >= 1.0f)
        return 0;

    float start_x = RS_loadShort(splash->start_size.x, 7);
    float end_x = RS_loadShort(splash->end_size.x, 7);
    float start_y = RS_loadShort(splash->start_size.y, 7);
    float end_y = RS_loadShort(splash->end_size.y, 7);
    float start_z = RS_loadShort(splash->start_size.z, 7);
    float end_z = RS_loadShort(splash->end_size.z, 7);

    splash->size.u.values[0] = start_x + (end_x - start_x) * growth;
    splash->size.u.values[2] = start_z + (end_z - start_z) * growth;
    splash->size.u.values[1] = start_y + (end_y - start_y) * (growth < 0.5f ? growth * 2.0f : (1.0f - growth) * 2.0f);

    if (splash->tint_is_range)
        RS_colourLerp(&splash->color, &splash->tint_a, &splash->tint_b, growth);
    else
        splash->color.a = splash->tint_a.a;
    RS_vfxColorGetAtHit(&splash->color, VFX_COLOR_WATER, 0);

    if (growth >= splash->fade_start)
        splash->color.a = (u8)(splash->color.a * RS_getFade(growth, splash->fade_start));

    if (splash->speed) {
        Vec3 velocity;
        float speed = RS_loadShort(splash->speed);

        RS_LOAD_PACKED_VECTOR(velocity, splash->direction);
        velocity.RS_scale(speed);
        splash->position.RS_addScaled(velocity, seconds);
    }
    return 1;
}

// Draws a splash of water: its model, along its own axes and in its color.
void PDLWaterSplashManager::RS_drawParticle(void *data, u8 **)
{
    WaterSplashParticle *particle = (WaterSplashParticle *)data;
    Matrix34 matrix;

    particle->RS_getMatrix(matrix, particle->size.u.values[0], particle->size.u.values[1], particle->size.u.values[2]);
    PSMTXConcat(matrix, current_view->camera->view_matrix[0], matrix);
    GXLoadPosMtxImm(matrix, 0);
    GXLoadNrmMtxImm(matrix, 0);
    RS_constantColorSet(0, &particle->color);
    RS_constantColorSetAlpha(0, particle->color.a);

    const ModelDisplayList &display_list = water_splash_globals.bundle->parts[0].batch->display_list;

    RS_callDisplayList(display_list.commands, display_list.size);
}

// Starts a splash of water: where something was hit, at a place, or at an object.
void PDLWaterSplashManager::RS_spawn(R3Object *owner, const EffectPlace *place, const FXPARAM_WaterSplash *params)
{
    if (!owner && !(place->message && place->message->hit) && !place->transform)
        return;

    WaterSplashParticle *splash = (WaterSplashParticle *)RS_newParticle();

    if (!splash)
        return;

    Transform transform;

    if (place->message) {
        transform.position = place->message->hit->position;
        transform.rotation[1] = place->message->hit->normal_2;
        transform.rotation[0].RS_setPerpendicular(transform.rotation[1]);
        RS_vec3Cross(&transform.rotation[2], &transform.rotation[0], &transform.rotation[1]);
    } else if (place->transform) {
        transform = *place->transform;
    } else {
        transform = owner->transform;
    }
    RS_transformMoveLocal(&transform, &params->pOffset);
    splash->RS_setTransform(transform);

    RS_curveStart(&splash->growth, 0.0f, 1.0f, RS_randRange(params->timeMin, params->timeMax), CURVE_SINE_OUT, 0);
    RS_curveSetStartT(&splash->growth, params->timeIntoScale);
    RS_storeShort(splash->start_size.x, RS_randRange(params->startSizeMin, params->startSizeMax), 7);

    float size = RS_randRange(params->endSizeMin, params->endSizeMax);

    if (size == 0.0f)
        splash->end_size.x = splash->start_size.x;
    else
        RS_storeShort(splash->end_size.x, size, 7);
    splash->start_size.z = splash->start_size.x;
    splash->end_size.z = splash->end_size.x;
    size = RS_randRange(params->startHeightMin, params->startHeightMax);
    if (size == 0.0f)
        splash->start_size.y = splash->start_size.x;
    else
        RS_storeShort(splash->start_size.y, size, 7);
    size = RS_randRange(params->endHeightMin, params->endHeightMax);
    if (size == 0.0f)
        splash->end_size.y = splash->end_size.x;
    else
        RS_storeShort(splash->end_size.y, size, 7);

    splash->tint_is_range = params->tintIsRange;
    splash->tint_a = params->tintA;
    splash->tint_b = params->tintB;
    splash->color = splash->tint_a;
    splash->fade_start = params->timeAlphaFadeStart;

    Vec3 direction = params->dirAndSpeed;
    float speed = RS_vec3Normalize(&direction);

    if (speed > 0.000001f) {
        RS_storeShort(splash->speed, speed);
        RS_STORE_PACKED_VECTOR(splash->direction, direction);
    } else {
        splash->speed = 0;
    }
    RS_updateParticle(splash, 0.0f);
    DCStoreRange(splash, particle_size);
}

// Adds a splash of water.
void PDLWaterSplashManager::RS_add(const Transform *transform, const WaterSplashSettings *settings)
{
    WaterSplashParticle *splash = (WaterSplashParticle *)RS_newParticle();

    if (!splash)
        return;

    splash->RS_setTransform(*transform);
    RS_curveStart(&splash->growth, 0.0f, 1.0f, settings->time, CURVE_SINE_OUT, 0);
    RS_curveSetStartT(&splash->growth, settings->start_progress);
    RS_STORE_PACKED_SIZE(splash->start_size, settings->start_size);
    RS_STORE_PACKED_SIZE(splash->end_size, settings->end_size);
    splash->tint_is_range = settings->tint_is_range;
    splash->tint_a = settings->tint_a;
    splash->tint_b = settings->tint_b;
    splash->color = splash->tint_a;
    splash->fade_start = settings->fade_start;
    splash->direction.x = splash->direction.y = splash->direction.z = 0;
    splash->speed = 0;
    RS_updateParticle(splash, 0.0f);
    DCStoreRange(splash, particle_size);
}

// Makes the effect for rings on water, and loads their model. max_particles: how many there can be at once; 0: none.
void PDLWaterRippleManager::RS_init(int max_particles)
{
    RS_memClear(&water_ripple_globals, sizeof(water_ripple_globals));
    if (max_particles) {
        int id = RS_pdlCreate<PDLWaterRippleManager>(27, 33, max_particles);

        water_ripple_globals.manager = dynamic_cast<PDLWaterRippleManager *>(PDLManager::RS_getPtrById(id));
        water_ripple_globals.model = RS_miniInstanceCreate("SFXWaterRipple", 0x800);
        RS_modelBundleStart();
        RS_modelBundleAddModel(water_ripple_globals.model, 0);
        water_ripple_globals.bundle = RS_modelBundleCreate(1, 0, 0.0f);
    }
}

// Moves a ripple on the water for one frame: it rises and falls while it gets wider, and fades. Returns 0 when it is gone.
int PDLWaterRippleManager::RS_updateParticle(void *data, float seconds)
{
    WaterRippleParticle *ripple = (WaterRippleParticle *)data;

    ripple->delay -= seconds;
    if (ripple->delay > 0.0f)
        return 1;

    Curve *curve = &ripple->growth;
    float growth = RS_curveStep(curve, seconds);

    if (curve->progress >= 1.0f)
        return 0;

    float start_size = RS_loadShort(ripple->start_size.x, 7);
    float end_size = RS_loadShort(ripple->end_size.x, 7);
    float start_height = RS_loadShort(ripple->start_size.y, 7);
    float end_height = RS_loadShort(ripple->end_size.y, 7);

    ripple->size = start_size + (end_size - start_size) * growth;
    ripple->height = (start_height + (end_height - start_height) * (growth < 0.5f ? growth * 2.0f : (1.0f - growth) * 2.0f)) * 4.0f;

    if (ripple->tint_is_range)
        RS_colourLerp(&ripple->color, &ripple->tint_a, &ripple->tint_b, growth);
    ripple->color.a = ripple->alpha;
    RS_vfxColorGetAtHit(&ripple->color, VFX_COLOR_WATER, 0);

    if (growth >= ripple->fade_start)
        ripple->color.a = (u8)(ripple->color.a * RS_getFade(growth, ripple->fade_start));
    return 1;
}

// Draws a ripple on the water, if it has appeared yet: its model, along its own axes and in its color.
void PDLWaterRippleManager::RS_drawParticle(void *data, u8 **)
{
    WaterRippleParticle *particle = (WaterRippleParticle *)data;

    if (particle->delay > 0.0f)
        return;

    Matrix34 matrix;

    particle->RS_getMatrix(matrix, particle->size, particle->height, particle->size);
    PSMTXConcat(matrix, current_view->camera->view_matrix[0], matrix);
    GXLoadPosMtxImm(matrix, 0);
    GXLoadNrmMtxImm(matrix, 0);
    RS_constantColorSet(0, &particle->color);
    RS_constantColorSetAlpha(0, particle->color.a);

    const ModelDisplayList &display_list = water_ripple_globals.bundle->parts[0].batch->display_list;

    RS_callDisplayList(display_list.commands, display_list.size);
}

// Starts ripples on the water: where something was hit, at a place, or at an object. All but the last one come later.
void PDLWaterRippleManager::RS_spawn(R3Object *owner, const EffectPlace *place, const FXPARAM_WaterRipple *params)
{
    if (!owner && !(place->message && place->message->hit) && !place->transform)
        return;

    int count = RS_randIntRange(params->numMin, params->numMax);

    if (count <= 0)
        return;

    Transform transform;

    if (place->message && place->message->hit) {
        transform.position = place->message->hit->position;
        transform.rotation[1] = place->message->hit->normal_2;
        transform.rotation[0].RS_setPerpendicular(transform.rotation[1]);
        RS_vec3Cross(&transform.rotation[2], &transform.rotation[0], &transform.rotation[1]);
    } else if (place->transform) {
        transform = *place->transform;
    } else if (owner) {
        transform = owner->transform;
    } else {
        return;
    }
    RS_transformMoveLocal(&transform, &params->pOffset);

    while (count-- > 0) {
        WaterRippleParticle *ripple = (WaterRippleParticle *)RS_newParticle();
        Transform ripple_transform = transform;
        Vec3 way;

        way.u.values[1] = 0.0f;
        way.u.values[0] = RS_sinCos(&way.u.values[2], RS_randRange(-3.1415927f, 3.1415927f));
        way.RS_scale(params->displace * RS_randIntRange(params->displaceMinMul, params->displaceMaxMul));
        RS_transformMoveLocal(&ripple_transform, &way);

        if (ripple) {
            ripple->RS_setTransform(ripple_transform);
            RS_curveStart(&ripple->growth, 0.0f, 1.0f, RS_randRange(params->timeMin, params->timeMax), CURVE_SINE_OUT, 0);
            if (count == 0)
                ripple->delay = 0.0f;
            else
                ripple->delay = params->delay * RS_randIntRange(params->delayMinMul, params->delayMaxMul);
            RS_storeShort(ripple->start_size.x, RS_randRange(params->startSizeMin, params->startSizeMax), 7);

            float size = RS_randRange(params->endSizeMin, params->endSizeMax);

            if (size == 0.0f)
                ripple->end_size.x = ripple->start_size.x;
            else
                RS_storeShort(ripple->end_size.x, size, 7);
            size = RS_randRange(params->startHeightMin, params->startHeightMax);
            if (size == 0.0f)
                ripple->start_size.y = ripple->start_size.x;
            else
                RS_storeShort(ripple->start_size.y, size, 7);
            size = RS_randRange(params->endHeightMin, params->endHeightMax);
            if (size == 0.0f)
                ripple->end_size.y = ripple->end_size.x;
            else
                RS_storeShort(ripple->end_size.y, size, 7);

            ripple->tint_is_range = params->tintIsRange;
            ripple->tint_a = params->tintA;
            ripple->tint_b = params->tintB;
            ripple->alpha = RS_randIntRange(params->tintA.a, params->tintB.a);
            ripple->color = ripple->tint_a;
            ripple->fade_start = params->timeAlphaFadeStart;
            RS_updateParticle(ripple, 0.0f);
            DCStoreRange(ripple, particle_size);
        }
    }
}

// Sets up a new drop of water.
void FXPDLWaterParticles::RS_emit(void *particle_data)
{
    WaterDropParticle *particle = static_cast<WaterDropParticle *>(particle_data);
    short unused;
    float value; // of one number after another

    positions.RS_getRandomPoint(&particle->position);
    particle->speed = directions.RS_getPackedRandomDirection(&particle->direction.x, &particle->direction.y, &particle->direction.z, &unused, matrix,
                                                             params->outwardOnly ? &particle->position : 0);
    PSMTXMultVec(&particle->position, matrix, &particle->position);

    Vec3 velocity;

    RS_LOAD_PACKED_VECTOR(velocity, particle->direction);
    velocity.RS_scale(particle->speed);
    velocity.u.values[1] += params->verticalBoost * RS_randIntRange(params->verticalBoostMinMul, params->verticalBoostMaxMul);
    particle->speed = RS_vec3Normalize(&velocity);
    RS_STORE_PACKED_VECTOR(particle->direction, velocity);

    value = RS_randFloatMax(6.2831855f) - 3.1415927f;
    RS_storeShort(particle->angle.value, value, 7);
    RS_storeShort(particle->angle.speed, RS_randSign(RS_toRadians(RS_randRange(params->spinDegPerSecMin,
        params->spinDegPerSecMax))), 7);
    value = params->size * RS_randIntRange(params->sizeMinMul, params->sizeMaxMul);
    RS_storeShort(particle->size.value, value, 7);
    value = params->sizeGrow * RS_randIntRange(params->sizeGrowMinMul, params->sizeGrowMaxMul);
    RS_storeShort(particle->size.speed, value, 7);
    RS_colourLerp(&particle->tint, &params->tintA, &params->tintB, RS_randFloat());
    particle->tint.a = RS_randIntRange(params->tintA.a, params->tintB.a);
    RS_vfxColorGetAtHit(&particle->tint, VFX_COLOR_WATER, 0);
    value = 1.0f;
    RS_storeByte(particle->alpha, value);
    // BUG: always the lowest speed; alphaFadeSpeedMax is not used.
    value = RS_randRange(params->alphaFadeSpeedMin, params->alphaFadeSpeedMin) * (1.0f / 255.0f);
    RS_storeByte(particle->alpha_decrease, value);
}

// Moves a drop of water for one frame: it falls, grows, turns and fades. Returns whether it stays: it goes once it is below the effect with all
// of its size.
int FXPDLWaterParticles::RS_updateParticle(void *data, float seconds)
{
    WaterDropParticle *particle = (WaterDropParticle *)data;
    Vec3 velocity;

    RS_LOAD_PACKED_VECTOR(velocity, particle->direction);
    velocity.RS_scale(particle->speed);
    particle->position.RS_addScaled(velocity, seconds);
    velocity.RS_addScaled(minus_y_vector, params->gravity * seconds);
    particle->speed = RS_vec3Normalize(&velocity);
    RS_STORE_PACKED_VECTOR(particle->direction, velocity);

    float size = RS_loadShort(particle->size.value, 7);
    float size_grow = RS_loadShort(particle->size.speed, 7);
    size += size_grow * seconds;
    RS_storeShort(particle->size.value, size, 7);
    if (particle->position.u.values[1] + size * 0.5f < transform.position.u.values[1])
        return false;

    if (particle->angle.speed) {
        float angle;
        float speed;

        RS_LOAD_SHORT_PAIR(angle, speed, particle->angle);
        angle += speed * seconds;
        angle = RS_wrapRadians(angle);
        RS_storeShort(particle->angle.value, angle, 7);
    }

    bool is_over = false;
    float alpha = RS_loadByte(particle->alpha);
    float alpha_decrease = RS_loadByte(particle->alpha_decrease);
    alpha -= alpha_decrease * seconds;
    is_over |= alpha <= 0.0f;
    RS_storeByte(particle->alpha, alpha);
    return !is_over;
}

// Draws a drop of water: a square that faces the camera. It fades when it covers too much of the view.
void FXPDLWaterParticles::RS_drawParticle(void *data, u8 **cursor)
{
    WaterDropParticle *particle = (WaterDropParticle *)data;
    const Matrix34 &facing = pdl_views[pdl_view_number]->camera->facing_matrix[0];
    Vec3 right;
    Vec3 up;
    Vec3 corner_b;
    Vec3 corner_a;
    float angle = RS_loadShort(particle->angle.value, 7);
    float cosine;

    angle = RS_sinCos(&cosine, angle);
    float strength = RS_loadByte(particle->alpha);
    float tint_alpha = particle->tint.a;
    u8 alpha = (u8)(tint_alpha * strength);

    RS_SET_FACING_AXES(right, up, facing, cosine, angle);

    float size = RS_loadShort(particle->size.value, 7);

    RS_SET_CORNERS(corner_a, corner_b, right, up, size);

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

        if (coverage > params->covFadeBegin) {
            if (coverage >= params->covFadeEnd)
                alpha = 0;
            else
                alpha = (u8)(alpha * (1.0f - (coverage - params->covFadeBegin) / (params->covFadeEnd - params->covFadeBegin)));
        }
    }
    if (alpha) {
        DisplayListWriter writer(*cursor);

        writer.RS_loadTransformRegister(XF_CLIP_DISABLE, 0);
        writer.RS_begin(DISPLAY_LIST_QUADS, 4);
        if (!light_scatter) {
            RS_WRITE_SQUARE_CORNERS(writer, particle->position, corner_a, corner_b, particle->tint.r, particle->tint.g, particle->tint.b, alpha);
        } else {
            RS_WRITE_LIT_SQUARE_CORNERS(writer, particle->position, 0, corner_a, corner_b, particle->tint.r,
                                        particle->tint.g, particle->tint.b, alpha);
        }
    }
}

// Sets up the graphics chip for drawing drops of water. With light_scatter their corners have a second color and the haze of the air is added.
void FXPDLWaterParticles::RS_preDraw()
{
    StageCounters counters;

    water_particles_light_scatter = light_scatter;
    RS_shadingResetMaterial(shading_state);
    setTevColor(0, 15, 15, 15, 10, 0, 0, 1, 0, 0);
    setTevAlpha(0, 7, 4, 5, 7, 0, 0, 1, 0, 0);
    if (!light_scatter)
        fn_7F63B978(0, 0, 0, 4);
    else
        fn_7F63B978(0, 0, 0, 5);
    GXSetTexCoordGen2(0, 1, 4, 60, 0, 125);
    if (!params->additiveBlend)
        GXSetBlendMode(1, 4, 5, 0);
    else
        GXSetBlendMode(1, 4, 1, 0);
    GXSetZMode(1, 3, 0);
    GXSetZCompLoc(1);
    GXSetCullMode(0);
    if (!light_scatter) {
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
    if (light_scatter)
        GXSetVtxDesc(12, 1);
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
    fn_7F63A210(&water_drop_texture, 0);
    if (light_scatter) {
        RS_stageCountersClear(&counters);
        counters.tev_stage = 1;
        counters.tex_coord = 1;
        counters.texture_map = 1;
        RS_effectAddFogStages(&counters, 8, 1);
        RS_stageCountersApply(&counters);
    }
}

// Sets up a new puff of the smoke above water.
void FXPDLWaterSmoke::RS_emit(void *particle_data)
{
    WaterSmokeParticle *particle = static_cast<WaterSmokeParticle *>(particle_data);
    short unused;
    Vec2 turn;
    float alpha; // and how much it loses per second

    positions.RS_getRandomPoint(&particle->position);
    particle->speed = directions.RS_getPackedRandomDirection(&particle->direction.x, &particle->direction.y, &particle->direction.z, &unused, matrix,
                                                             params->outwardOnly ? &particle->position : 0);
    PSMTXMultVec(&particle->position, matrix, &particle->position);

    // Turned by up to 90 degrees to either side.
    turn.values[0] = RS_sinCos(&turn.values[1], RS_randFloatMax(3.1415927f) - 1.5707964f);
    RS_storeTurn(particle->turn, turn.values[0], turn.values[1]);
    RS_storeShort(particle->size, size.RS_getRandom(), 7);
    RS_storeShort(particle->frame, RS_randFloatMax(params->startFrameRnd), 7);
    RS_storeShort(particle->frame_speed, frame_speed.RS_getRandom(), 7);
    RS_storeShort(particle->size_grow, size_grow.RS_getRandom(), 7);
    RS_colourLerp(&particle->tint, &params->tintA, &params->tintB, RS_randFloat());
    particle->tint.a = RS_randIntRange(params->tintA.a, params->tintB.a);
    RS_vfxColorGetAtHit(&particle->tint, VFX_COLOR_WATER, 0);
    alpha = 1.0f;
    RS_storeByte(particle->alpha, alpha);
    // BUG: always the lowest speed; alphaFadeSpeedMax is not used.
    alpha = RS_randRange(params->alphaFadeSpeedMin, params->alphaFadeSpeedMin) * (1.0f / 255.0f);
    RS_storeByte(particle->alpha_decrease, alpha);
}

// Moves a puff of water smoke for one frame: it falls, grows, goes on in its animation and fades. Returns whether it stays.
int FXPDLWaterSmoke::RS_updateParticle(void *data, float seconds)
{
    WaterSmokeParticle *particle = (WaterSmokeParticle *)data;
    Vec3 velocity;

    RS_LOAD_PACKED_VECTOR(velocity, particle->direction);
    velocity.RS_scale(particle->speed);
    particle->position.RS_addScaled(velocity, seconds);
    velocity.RS_addScaled(minus_y_vector, params->gravity * seconds);
    particle->speed = RS_vec3Normalize(&velocity);
    RS_STORE_PACKED_VECTOR(particle->direction, velocity);

    float frame = RS_loadShort(particle->frame, 7);
    float frame_speed = RS_loadShort(particle->frame_speed, 7);
    frame += frame_speed * water_smoke_pictures.texture_count * seconds;
    RS_storeShort(particle->frame, frame, 7);

    float size = RS_loadShort(particle->size, 7);
    float size_grow = RS_loadShort(particle->size_grow, 7);
    size += size_grow * seconds;
    RS_storeShort(particle->size, size, 7);

    bool is_over = false;
    float alpha = RS_loadByte(particle->alpha);
    float alpha_decrease = RS_loadByte(particle->alpha_decrease);
    alpha -= alpha_decrease * seconds;
    is_over |= alpha <= 0.0f;
    RS_storeByte(particle->alpha, alpha);
    is_over |= frame >= water_smoke_pictures.texture_count;
    return is_over == 0;
}

// Draws a puff of water smoke: a square that faces the camera, with a picture of the animation of smoke. It fades when it covers too much of
// the view.
void FXPDLWaterSmoke::RS_drawParticle(void *data, u8 **cursor)
{
    WaterSmokeParticle *particle = (WaterSmokeParticle *)data;
    const Matrix34 &facing = pdl_views[pdl_view_number]->camera->facing_matrix[0];
    Vec3 right;
    Vec3 up;
    Vec3 corner_b;
    Vec3 corner_a;
    float sine;
    float cosine;

    RS_LOAD_BYTE_PAIR(sine, cosine, particle->turn);

    float frame = RS_loadShort(particle->frame, 7);
    float strength = RS_loadByte(particle->alpha);
    float tint_alpha = particle->tint.a;
    u8 alpha = (u8)(tint_alpha * strength);

    RS_SET_FACING_AXES(right, up, facing, cosine, sine);

    float size = RS_loadShort(particle->size, 7);

    RS_SET_CORNERS(corner_a, corner_b, right, up, size);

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

        if (coverage > params->covFadeBegin) {
            if (coverage >= params->covFadeEnd)
                alpha = 0;
            else
                alpha = (u8)(alpha * (1.0f - (coverage - params->covFadeBegin) / (params->covFadeEnd - params->covFadeBegin)));
        }
    }
    if (alpha) {
        DisplayListWriter writer(*cursor);

        writer.RS_setPixels(0, water_smoke_pictures.pixels[(int)frame]);
        writer.RS_loadTransformRegister(XF_CLIP_DISABLE, 0);
        writer.RS_begin(DISPLAY_LIST_QUADS, 4);
        if (!light_scatter) {
            RS_WRITE_SQUARE_CORNERS(writer, particle->position, corner_a, corner_b, particle->tint.r, particle->tint.g, particle->tint.b, alpha);
        } else {
            RS_WRITE_LIT_SQUARE_CORNERS(writer, particle->position, 0, corner_a, corner_b, particle->tint.r,
                                        particle->tint.g, particle->tint.b, alpha);
        }
    }
}

// Sets up the graphics chip for drawing the spray of water. With light_scatter its corners have a second color and the haze of the air is added.
void FXPDLWaterSmoke::RS_preDraw()
{
    StageCounters counters;

    water_smoke_light_scatter = light_scatter;
    RS_shadingResetMaterial(shading_state);
    setTevColor(0, 15, 15, 15, 10, 0, 0, 1, 0, 0);
    setTevAlpha(0, 7, 4, 5, 7, 0, 0, 1, 0, 0);
    if (!light_scatter)
        fn_7F63B978(0, 0, 0, 4);
    else
        fn_7F63B978(0, 0, 0, 5);
    GXSetTexCoordGen2(0, 1, 4, 60, 0, 125);
    if (!params->additiveBlend)
        GXSetBlendMode(1, 4, 5, 0);
    else
        GXSetBlendMode(1, 4, 1, 0);
    GXSetZMode(1, 3, 0);
    GXSetZCompLoc(1);
    GXSetCullMode(0);
    if (!light_scatter) {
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
    if (light_scatter)
        GXSetVtxDesc(12, 1);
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
    fn_7F63A210(water_smoke_pictures.textures, 0);
    if (light_scatter) {
        RS_stageCountersClear(&counters);
        counters.tev_stage = 1;
        counters.tex_coord = 1;
        counters.texture_map = 1;
        RS_effectAddFogStages(&counters, 8, 1);
        RS_stageCountersApply(&counters);
    }
}

// Makes smoke of water at a place, or where a hit was. Without both it does nothing.
void RS_fxSpawnWaterSmoke(R3Object *, const EffectPlace *place, const FXPARAM_WaterSmoke *params)
{
    if (!place->transform && (!place->message || !place->message->hit))
        return;

    int priority = 17;

    if (params->pPrio)
        priority = params->pPrio;

    int id = RS_pdlCreate<FXPDLWaterSmoke>(priority, 20, params->sizeOfPool);
    FXPDLWaterSmoke *smoke = dynamic_cast<FXPDLWaterSmoke *>(PDLManager::RS_getPtrById(id));

    if (!smoke)
        return;
    if (params->pPrio)
        smoke->flags |= PDLSYS_HAS_PRIORITY;

    Transform start;

    if (place->transform) {
        start = *place->transform;
    } else {
        start.position = place->message->hit->position;
        start.rotation[1] = place->message->hit->normal_2;
        start.rotation[0].RS_setPerpendicular(start.rotation[1]);
        RS_vec3Cross(&start.rotation[2], &start.rotation[0], &start.rotation[1]);
    }
    RS_transformMoveLocal(&start, &params->pOffset);
    smoke->RS_setPlace(&start);

    smoke->params = params;
    smoke->positions.RS_setRadius(params->scatterRadiusMin, params->scatterRadiusMax);
    smoke->directions.RS_setAngles(params->emitAngleMin, params->emitAngleMax, params->emitAngleMin, params->emitAngleMax);
    smoke->directions.RS_setSpeed(params->emitSpeedMin, params->emitSpeedMax - params->emitSpeedMin);
    smoke->size.RS_set(params->startSizeMin, params->startSizeMax);
    smoke->size_grow.RS_set(params->sizeGrowMin, params->sizeGrowMax);
    smoke->frame_speed.RS_set(params->animSpeedMin, params->animSpeedMax);
    smoke->emit_count = RS_randIntRange(params->numParticlesMin, params->numParticlesMax);
    smoke->RS_setSteadyRate(params->releaseRate);
    smoke->light_scatter = params->lightScatter;
    RS_pdlSetData(id, params);
    smoke->lod = &params->lod;
    if (params->preRoll > 0.0f)
        smoke->RS_preRoll(params->preRoll, retrace_seconds);
}

// Makes drops of water at a place, or where something was hit, and the smoke of water that belongs to them.
void RS_fxSpawnWaterParticles(R3Object *, const EffectPlace *place, const FXPARAM_WaterParticles *params)
{
    if (!place->transform && !(place->message && place->message->hit))
        return;

    if (params->linkedSmokeParam)
        RS_fxSpawnWaterSmoke(0, place, params->linkedSmokeParam);

    int priority = 17;

    if (params->pPrio)
        priority = params->pPrio;

    int id = RS_pdlCreate<FXPDLWaterParticles>(priority, 19, params->sizeOfPool);
    FXPDLWaterParticles *water = dynamic_cast<FXPDLWaterParticles *>(PDLManager::RS_getPtrById(id));

    if (water) {
        Transform transform;

        if (params->pPrio)
            water->flags |= PDLSYS_HAS_PRIORITY;
        if (place->transform) {
            transform = *place->transform;
        } else {
            transform.position = place->message->hit->position;
            transform.rotation[1] = place->message->hit->normal_2;
            transform.rotation[0].RS_setPerpendicular(transform.rotation[1]);
            RS_vec3Cross(&transform.rotation[2], &transform.rotation[0], &transform.rotation[1]);
        }
        RS_transformMoveLocal(&transform, &params->pOffset);
        water->RS_setPlace(&transform);
        water->params = params;
        water->positions.RS_setRadius(params->scatterRadiusMin, params->scatterRadiusMax);
        water->directions.RS_setAngles(params->emitAngleMin, params->emitAngleMax, params->emitAngleMin, params->emitAngleMax);
        water->directions.RS_setSpeedFactor(params->speed, params->speedMinMul, params->speedMaxMul);
        water->emit_count = RS_randIntRange(params->numParticlesMin, params->numParticlesMax);
        water->RS_setSteadyRate(params->releaseRate);
        water->light_scatter = params->lightScatter;
        RS_pdlSetData(id, params);
        water->lod = &params->lod;
        if (params->preRoll > 0.0f)
            water->RS_preRoll(params->preRoll, retrace_seconds);
    }
}

PDLWaterSplashManager::PDLWaterSplashManager(int max_particles) : PDLSystem(108, max_particles)
{
    flags |= 0x118c;
    emit_rate = 0.0f;
    emit_rate_random = 0.0f;
    emit_rate_decrease = 0.0f;
    emit_rate_decrease_decrease = 0.0f;
    new_life_time_random = 0.0f;
    new_life_time = 0.0f;
    emit_count = -1;
}

PDLWaterSplashManager::~PDLWaterSplashManager()
{
    PDLSystem::RS_leaveManager();
}

void PDLWaterSplashManager::RS_setPackedFormats()
{
    RS_SET_PACKED_FORMATS(PACKED_FORMAT(PACKED_S8, 7), PACKED_FORMAT(PACKED_U16, 7));
}

// Sets up the graphics chip for the model of water splashes.
void PDLWaterSplashManager::RS_preDraw()
{
    RS_setPackedFormats();
    RS_modelBundleSetupDraw(water_splash_globals.bundle);
    RS_modelBundleSetupMaterial(water_splash_globals.bundle, 0, &water_splash_model_color, 0x100000, 0, 0);
}

PDLWaterRippleManager::PDLWaterRippleManager(int max_particles) : PDLSystem(100, max_particles)
{
    flags |= 0x118c;
    emit_rate = 0.0f;
    emit_rate_random = 0.0f;
    emit_rate_decrease = 0.0f;
    emit_rate_decrease_decrease = 0.0f;
    new_life_time_random = 0.0f;
    new_life_time = 0.0f;
    emit_count = -1;
}

PDLWaterRippleManager::~PDLWaterRippleManager()
{
    PDLSystem::RS_leaveManager();
}

void PDLWaterRippleManager::RS_setPackedFormats()
{
    RS_SET_PACKED_FORMATS(PACKED_FORMAT(PACKED_S8, 7), PACKED_FORMAT(PACKED_U16, 7));
}

// Sets up the graphics chip for the model of ripples on water.
void PDLWaterRippleManager::RS_preDraw()
{
    RS_setPackedFormats();
    RS_modelBundleSetupDraw(water_ripple_globals.bundle);
    RS_modelBundleSetupMaterial(water_ripple_globals.bundle, 0, &water_ripple_model_color, 0x100000, 0, 0);
}

extern "C" {

// Lets a flock attack an object.
void RS_fxWaterRipplesInit(AIMOVEflock *flock, int is_added, int target)
{
    PDLWaterRippleManager::RS_init((int)(OBJflock *)flock->object);
}

// Removes the ripples and their model at the end of a level.
void RS_fxWaterRipplesFree()
{
    if (water_ripple_globals.manager) {
        RS_modelBundleFree(water_ripple_globals.bundle);
        RS_modelInstanceRemove((int)water_ripple_globals.model);
        delete water_ripple_globals.manager;
        RS_memClear(&water_ripple_globals, sizeof(water_ripple_globals));
    }
}

// Lets a flock attack an object.
void RS_fxWaterSplashesInit(AIMOVEflock *flock, int is_added, int target)
{
    PDLWaterSplashManager::RS_init((int)(OBJflock *)flock->object);
}

// Removes the ripples and their model at the end of a level.
void RS_fxWaterSplashesFree()
{
    if (water_splash_globals.manager) {
        RS_modelBundleFree(water_splash_globals.bundle);
        RS_modelInstanceRemove((int)water_splash_globals.model);
        delete water_splash_globals.manager;
        RS_memClear(&water_splash_globals, sizeof(water_splash_globals));
    }
}

}

void RS_fxSpawnWaterSplash(R3Object *owner, const EffectPlace *place, const FXPARAM_WaterSplash *params)
{
    if (water_splash_globals.manager)
        water_splash_globals.manager->RS_spawn(owner, place, params);
}

void RS_fxSpawnWaterRipple(R3Object *owner, const EffectPlace *place, const FXPARAM_WaterRipple *params)
{
    if (water_ripple_globals.manager)
        water_ripple_globals.manager->RS_spawn(owner, place, params);
}

// Makes a water splash at a place, if the level has any.
void RS_waterSplashAdd(const Transform *transform, const WaterSplashSettings *settings)
{
    if (water_splash_globals.manager)
        water_splash_globals.manager->RS_add(transform, settings);
}

const Sphere *FXPDLWaterParticles::RS_getDataBounds(float *growth_scale)
{
    if (data) {
        *growth_scale = data->bsphere.growth_scale;
        return &data->bsphere.RS_getSphere();
    }
    return 0;
}

FXPDLWaterParticles::FXPDLWaterParticles(int max_particles) : PDLSystem(sizeof(WaterDropParticle), max_particles)
{
    flags |= PDLSYS_HAS_DRAW_UPDATE | PDLSYS_CAN_BE_DELETED;
}

FXPDLWaterParticles::~FXPDLWaterParticles()
{
    PDLSystem::RS_leaveManager();
}

void FXPDLWaterParticles::RS_setPackedFormats()
{
    RS_SET_PACKED_FORMATS(PACKED_FORMAT(PACKED_S8, 7), PACKED_FORMAT(PACKED_S16, 9));
}

// Before each effect of this kind after the first one: sets how it is blended, or sets up the graphics chip again if the previous one was lit in another way.
void FXPDLWaterParticles::RS_preDrawUpdate()
{
    if (light_scatter == water_particles_light_scatter) {
        if (!params->additiveBlend)
            GXSetBlendMode(1, 4, 5, 0);
        else
            GXSetBlendMode(1, 4, 1, 0);
    } else {
        RS_preDraw();
    }
}

const Sphere *FXPDLWaterSmoke::RS_getDataBounds(float *growth_scale)
{
    if (data) {
        *growth_scale = data->bsphere.growth_scale;
        return &data->bsphere.RS_getSphere();
    }
    return 0;
}

FXPDLWaterSmoke::FXPDLWaterSmoke(int max_particles) : PDLSystem(sizeof(WaterSmokeParticle), max_particles)
{
    flags |= PDLSYS_HAS_DRAW_UPDATE | PDLSYS_CAN_BE_DELETED;
}

FXPDLWaterSmoke::~FXPDLWaterSmoke()
{
    PDLSystem::RS_leaveManager();
}

void FXPDLWaterSmoke::RS_setPackedFormats()
{
    RS_SET_PACKED_FORMATS(PACKED_FORMAT(PACKED_S8, 7), PACKED_FORMAT(PACKED_S16, 9));
}

// Before each effect of this kind after the first one: sets how it is blended, or sets up the graphics chip again if the previous one was lit in another way.
void FXPDLWaterSmoke::RS_preDrawUpdate()
{
    if (light_scatter == water_smoke_light_scatter) {
        if (!params->additiveBlend)
            GXSetBlendMode(1, 4, 5, 0);
        else
            GXSetBlendMode(1, 4, 1, 0);
    } else {
        RS_preDraw();
    }
}

extern "C" {

// Gets the pictures of the smoke of water and loads the texture of drops of water.
void RS_fxWaterInit()
{
    PDLSmokeManager::RS_getFrames(&water_smoke_pictures.textures, &water_smoke_pictures.pixels, &water_smoke_pictures.texture_count,
                                  &water_smoke_pictures.frame_count);
    RS_textureInitFromFile(&water_drop_texture, 0, RS_packagesFindFile("SFXWaterspray", 0), 0, 0, 0.0f);
}

// Does nothing.
void RS_fxWaterFree()
{
}

}
