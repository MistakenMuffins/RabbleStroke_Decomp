// The classes FXPDLSurfaceSmokeTrail and FXPDLDirtSplash.

class type_info;
#pragma implementation "FXPDLSurfaceSmokeTrail"
#pragma implementation "FXPDLDirtSplash"

#include "audio/atmosphere.h"
#include "effects/effect.h"
#include "effects/effect_params.h"
#include "effects/fx.h"
#include "effects/fx_settings.h"
#include "effects/impact.h"
#include "effects/vfx_color.h"
#include "globals.h"
#include "graphics/display_list.h"
#include "graphics/image.h"
#include "graphics/view.h"
#include "graphics_library.h"
#include "landscape/water.h"
#include "math_asm.h"
#include "models/model.h"
#include "objects/object_table.h"
#include "particles/pdl_manager.h"
#include "player/player.h"
#include "shading/tev.h"
#include "weapons/laser.h"

FXPDLSurfaceSmokeTrail::~FXPDLSurfaceSmokeTrail()
{
    PDLSystem::RS_leaveManager();
}

// Sets up smoke from the ground, or a trail of it, from its settings. Its colors are the given ones, or those of the settings: these as they are, or 16 random shades
// between a pair of them.
void FXPDLSurfaceSmokeTrail::RS_init(const FXPARAM_SurfaceDigIn *params, const Color *colors, int color_count)
{
    positions.RS_setRadius(params->emitRadiusMin, params->emitRadiusMax);
    directions.RS_setAngles(0.0f, 15.0f, 5.0f, 15.0f);
    directions.RS_setSpeed(params->emitSpeedMin, params->emitSpeedMax - params->emitSpeedMin);
    size.RS_set(params->emitSizeMin, params->emitSizeMax);
    size_grow.RS_set(params->sizeGrowMin, params->sizeGrowMax);
    frame_speed.RS_set(params->animTimeScaleMin, params->animTimeScaleMax);
    rise_speed.RS_set(params->smokeSizeAscendMin, params->smokeSizeAscendMax);
    new_life_time_random = 0.0f;
    new_life_time = 0.0f;
    emit_count = params->numParticlesMin >= 0 ? RS_randIntRange(params->numParticlesMin, params->numParticlesMax) : -1;
    emit_rate = params->releasePerSecMin;
    emit_rate_random = params->releasePerSecMax - params->releasePerSecMin;
    emit_rate_decrease_decrease = 0.0f;
    emit_rate_decrease = 0.0f;
    alpha_decrease = params->smokeAlphaDecreasePerSec * (1.0f / 255.0f);
    camera_relative = params->cameraRelative;
    follows_ground = 0;
    unk_47c = 0;

    if (color_count == 0) {
        const Color *tints = &params->smokeTint01; // the eight of them are one after the other

        if (params->lerpColorPairs) {
            int pair = RS_randIntMax(params->numRandomColors / 2) - 1;

            for (int i = 0; i < 16; i++)
                RS_colourLerp(&this->colors[i], &tints[pair * 2], &tints[pair * 2 + 1], 1.0f / (i + 1));
            last_color = 15;
        } else {
            RS_memCopy(this->colors, tints, params->numRandomColors * sizeof(Color));
            last_color = params->numRandomColors - 1;
        }
    } else if (colors) {
        RS_memCopy(this->colors, colors, color_count * sizeof(Color));
        last_color = color_count - 1;
    } else {
        last_color = -1;
    }
}

// Sets up a new puff of a trail of smoke over the ground.
void FXPDLSurfaceSmokeTrail::RS_emit(void *particle_data)
{
    SurfaceSmokeParticle *particle = static_cast<SurfaceSmokeParticle *>(particle_data);
    short unused;
    Vec2 turn; // sine and cosine
    Color color;

    positions.RS_getRandomPoint(&particle->position);
    if (!unk_47c)
        particle->speed = directions.RS_getPackedRandomDirection(&particle->direction.x, &particle->direction.y, &particle->direction.z, &unused,
                                                                 matrix, &particle->position);
    else
        particle->speed = directions.RS_getPackedRandomDirection(&particle->direction.x, &particle->direction.y,
                                                                 &particle->direction.z, &unused, matrix, 0);
    PSMTXMultVec(&particle->position, matrix, &particle->position);

    float value = rise_speed.RS_getRandom();
    RS_storeShort(particle->rise_speed, value, 7);
    turn.values[0] = RS_sinCos(&turn.values[1], RS_randFloatMax(3.1415927f) - 1.5707964f);
    RS_storeTurn(particle->turn, turn.values[0], turn.values[1]);
    value = size.RS_getRandom();
    RS_storeShort(particle->size, value, 7);
    value = 0.0f;
    RS_storeShort(particle->frame, value, 7);
    float frame_speed; // later the alpha

    frame_speed = this->frame_speed.RS_getRandom();
    if (camera_relative)
        frame_speed += (1.0f - RS_clamp(RS_camerasGetNearestZoomedDistance(&particle->position) * 0.02f, 0.0f, 1.0f)) * 1.2f;
    RS_storeShort(particle->frame_speed, frame_speed, 7);
    value = size_grow.RS_getRandom();
    RS_storeShort(particle->size_grow, value, 7);

    if (last_color >= 0) {
        particle->color = RS_randIntMax(last_color);
        RS_storeByte(particle->alpha, (float)colors[particle->color].a * (1.0f / 255.0f));
    } else {
        RS_landscapeSampleColor(&color, &particle->position);
        RS_fxColorRandomize(&color, 0.01f, 0.1f, 0.05f);
        RS_vfxColorGetAtPlace(&color, 0, &particle->position);
        particle->red = color.r;
        particle->green = color.g;
        particle->blue = color.b;
        frame_speed = color.a * (1.0f / 255.0f);
        RS_storeByte(particle->alpha, frame_speed);
    }
}

// Moves a puff of a trail of smoke over the ground for one frame: it rises, grows, goes on in its animation and fades. Returns whether it stays.
int FXPDLSurfaceSmokeTrail::RS_updateParticle(void *data, float seconds)
{
    SurfaceSmokeParticle *particle = (SurfaceSmokeParticle *)data;
    Vec3 direction;

    RS_LOAD_PACKED_VECTOR(direction, particle->direction);
    particle->position.RS_addScaled(direction, particle->speed * seconds);
    particle->position.RS_addScaled(y_vector, RS_loadShort(particle->rise_speed, 7) * seconds);

    float frame = RS_loadShort(particle->frame, 7);
    float frame_speed = RS_loadShort(particle->frame_speed, 7);
    frame += frame_speed * dirt_pictures.smoke.texture_count * seconds;
    RS_storeShort(particle->frame, frame, 7);

    float size = RS_loadShort(particle->size, 7);
    float size_grow = RS_loadShort(particle->size_grow, 7);
    size += size_grow * seconds;
    RS_storeShort(particle->size, size, 7);

    bool is_over = false;
    float alpha = RS_loadByte(particle->alpha);
    alpha -= alpha_decrease * seconds;
    is_over |= alpha <= 0.0f;
    RS_storeByte(particle->alpha, alpha);
    is_over |= frame >= dirt_pictures.smoke.texture_count;
    return is_over == 0;
}

// Draws a puff of a trail of smoke over the ground: a square that faces the camera, with a picture of the animation of smoke.
void FXPDLSurfaceSmokeTrail::RS_drawParticle(void *data, u8 **cursor)
{
    SurfaceSmokeParticle *particle = (SurfaceSmokeParticle *)data;
    const Matrix34 &facing = pdl_views[pdl_view_number]->camera->facing_matrix[0];
    float frame = RS_loadShort(particle->frame, 7);
    Vec3 right;
    Vec3 up;
    Vec3 corner_b;
    Vec3 corner_a;
    Color color;

    if (last_color >= 0) {
        color = colors[particle->color];
    } else {
        color.r = particle->red;
        color.g = particle->green;
        color.b = particle->blue;
    }
    color.a = (u8)(RS_loadByte(particle->alpha) * 255.0f);

    float sine;
    float cosine;

    RS_LOAD_BYTE_PAIR(sine, cosine, particle->turn);
    RS_SET_FACING_AXES(right, up, facing, cosine, sine);

    float size = RS_loadShort(particle->size, 7);

    RS_SET_CORNERS(corner_a, corner_b, right, up, size);

    DisplayListWriter writer(*cursor);

    writer.RS_setPixels(0, dirt_pictures.smoke.pixels[(int)frame]);
    writer.RS_loadTransformRegister(XF_CLIP_DISABLE, 0);
    RS_WRITE_LIT_SQUARE(writer, particle->position, 0, corner_a, corner_b, color.r, color.g, color.b, color.a);
}

// Sets up the graphics chip for drawing the smoke over the ground, with the haze of the air.
void FXPDLSurfaceSmokeTrail::RS_preDraw()
{
    StageCounters counters;

    RS_shadingResetMaterial(shading_state);
    setTevColor(0, 15, 15, 15, 10, 0, 0, 1, 0, 0);
    setTevAlpha(0, 7, 4, 5, 7, 0, 0, 1, 0, 0);
    fn_7F63B978(0, 0, 0, 5);
    GXSetTexCoordGen2(0, 1, 4, 60, 0, 125);
    GXSetBlendMode(1, 4, 5, 0);
    GXSetZMode(1, 3, 0);
    GXSetZCompLoc(1);
    GXSetCullMode(0);
    fn_7F63965C(5, 0, 1, 1, 0, 0, 2);
    GXClearVtxDesc();
    GXSetVtxDesc(9, 1);
    GXSetVtxDesc(11, 1);
    GXSetVtxDesc(12, 1);
    GXSetVtxDesc(13, 1);
    GXSetVtxAttrFmt(0, 9, 1, 4, 0);
    GXSetVtxAttrFmt(0, 11, 1, 3, 0);
    GXSetVtxAttrFmt(0, 12, 1, 5, 0);
    GXSetVtxAttrFmt(0, 13, 1, 0, 0);
    GXLoadPosMtxImm(current_view->camera->view_matrix[0], 0);
    GXSetCurrentMtx(0);
    fn_7F63A210(dirt_pictures.smoke.textures, 0);
    RS_stageCountersClear(&counters);
    counters.tev_stage = 1;
    counters.tex_coord = 1;
    counters.texture_map = 1;
    RS_effectAddFogStages(&counters, 8, 1);
    RS_stageCountersApply(&counters);
}

// Gives dirt or water that is thrown up its settings and its colors. color_source: 0 for the color that the level has for it, if any; 1 for the color of
// its settings, changed like that of the water of the level.
void FXPDLDirtSplash::RS_init(const Message *message, const FXPARAM_SurfacePointSplash *params, int color_source)
{
    this->params = params;
    RS_fxGetHitTransform(&transform, message, params->impactDirVsNormal, 0);
    transform.velocity.RS_clear();
    transform.speed = 0.0f;
    new_life_time = params->lifeTimeMin;
    new_life_time_random = params->lifeTimeMax - params->lifeTimeMin;
    emit_count = used_particles->size;
    if (params->emitDuration == 0.0f)
        emit_rate = 1000000000.0f; // all at once
    else
        emit_rate = emit_count / params->emitDuration;
    emit_rate_decrease = emit_rate_decrease_decrease = emit_rate_random = 0.0f;
    positions.RS_setRadius(params->emitRadiusMin, params->emitRadiusMax);
    positions.RS_setHeight(params->emitHeightMin, params->emitHeightMax);

    int has_ground_color = 0;

    if (!params->useLandscapeColor || !(has_ground_color = RS_landscapeSampleColor(&colors[0], &transform.position)))
        colors[0] = params->baseColor;

    if (color_source == 0 && RS_vfxColorIsEnabled(VFX_COLOR_SURFACEDIRT)) {
        for (int i = 1; i < 16; i++) {
            colors[i] = colors[0];
            RS_vfxColorGetAtHit(&colors[i], VFX_COLOR_SURFACEDIRT, message);
        }
        RS_vfxColorGetAtHit(&colors[0], VFX_COLOR_SURFACEDIRT, message);
    } else {
        if (color_source == 1) {
            colors[0] = params->baseColor;
            RS_vfxColorGetAtHit(&colors[0], VFX_COLOR_WATER, message);
        }
        for (int i = 1; i < 16; i++) {
            colors[i] = colors[0];
            RS_fxColorRandomize(&colors[i], params->col_HUE_percentage, params->col_SAT_percentage, params->col_BRI_percentage);
        }
    }

    additive_blending = params->additiveBlending;
    gravity.RS_set(RS_randRange(-params->gravityXZ, params->gravityXZ), -params->gravityY, RS_randRange(-params->gravityXZ, params->gravityXZ));
    lod = &params->lod;
    if (has_ground_color)
        ground_height = RS_maxPlain(RS_landscapeGetWaterHeight(), RS_landscapeGetLowestHeight());
    else
        ground_height = -10000.0f;
    cause_water_ripples = params->causeWaterRipples;
    ripple_countdown = 0;
    ripple_interval = emit_count / 50;
    if (params->preRoll > 0.0f)
        PDLSystem::RS_preRoll(params->preRoll, retrace_seconds);
}

// Sets up a new bit of the dirt or water that splashes up where something hits the surface.
void FXPDLDirtSplash::RS_emit(void *particle_data)
{
    DirtSplashParticle *particle = static_cast<DirtSplashParticle *>(particle_data);
    Vec3 position;
    Vec3 velocity;

    positions.RS_getRandomPoint(&position);
    PSMTXMultVec(&position, matrix, &position);
    position.RS_setDifference(position, transform.position);
    RS_STORE_PACKED_VECTOR(particle->position, position);
    RS_storeShort(particle->life_time, life_time, 7);
    particle->color = RS_randIntMax(15);
    particle->alpha = RS_randIntRange(params->alphaMin, params->alphaMax);
    velocity.RS_setScaled(transform.rotation[1], RS_randRange(params->emitSpeedMin, params->emitSpeedMax));
    RS_randDirectionNear(&velocity, &velocity, RS_randFloatMax(params->emitDirJitter));
    velocity.u.values[1] += RS_randRange(params->emitSpeedYBoostMin, params->emitSpeedYBoostMax);
    RS_STORE_PACKED_VECTOR(particle->velocity, velocity);

    float scale = params->emitOutscale * RS_randIntRange(params->emitOutscaleMinMul, params->emitOutscaleMaxMul);
    if (scale > 0.0f) {
        position.RS_addScaled(velocity, scale);
        RS_STORE_PACKED_VECTOR(particle->position, position);
    }
}

// Moves a bit of the dirt or water that splashes up for one frame. Returns whether it stays: it goes when it falls back into the ground, and
// makes a ripple if that is water.
int FXPDLDirtSplash::RS_updateParticle(void *data, float seconds)
{
    DirtSplashParticle *particle = (DirtSplashParticle *)data;

    particle->alpha = (unsigned char)(particle->alpha - params->alphaDecPerSec * seconds);
    if (particle->alpha == 0)
        return 0;

    float life_time = RS_loadShort(particle->life_time, 7);
    life_time -= seconds;
    if (life_time <= 0.0f)
        return 0;
    RS_storeShort(particle->life_time, life_time, 7);

    Vec3 velocity;
    Vec3 position;

    RS_LOAD_PACKED_VECTOR(velocity, particle->velocity);
    RS_LOAD_PACKED_VECTOR(position, particle->position);
    position.RS_addScaled(velocity, seconds);
    if (this->transform.position.u.values[1] + position.u.values[1] < ground_height) {
        if (cause_water_ripples && ripple_countdown <= 0) {
            EffectPlace place;
            Transform transform;

            place.RS_clear();
            place.transform = &transform;
            place.owner = -1;
            place.message = 0;
            RS_transformReset(&transform);
            transform.position.RS_setSum(position, this->transform.position);
            transform.position.u.values[1] = ground_height;
            RS_fxSpawnWaterRipple(0, &place, &fxparam_water_ripple_water_droplet);
            RS_setPackedFormats();
            ripple_countdown = ripple_interval;
        }
        ripple_countdown--;
        return 0;
    }
    velocity.RS_addScaled(gravity, seconds);
    RS_STORE_PACKED_VECTOR(particle->position, position);
    RS_STORE_PACKED_VECTOR(particle->velocity, velocity);
    return 1;
}

// Draws a drop of dirt or water that is thrown up: a point in its color.
void FXPDLDirtSplash::RS_drawParticle(void *data, u8 **cursor)
{
    DirtSplashParticle *particle = (DirtSplashParticle *)data;

    colors[particle->color].a = particle->alpha;

    DisplayListWriter writer(*cursor);

    writer.RS_setConstantColor(0, colors[particle->color]);
    writer.RS_begin(DISPLAY_LIST_POINTS, 1);
    writer.RS_writePlace(particle->position.x, particle->position.y, particle->position.z);
}

// Sets up the graphics chip for drawing dirt and water that is thrown up.
void FXPDLDirtSplash::RS_preDraw()
{
    StageCounters counters;

    RS_shadingResetMaterial(shading_state);
    fn_7F63B728(0, 12);
    fn_7F63B784(0, 28);
    setTevColor(0, 15, 8, 14, 15, 0, 0, 1, 0, 0);
    setTevAlpha(0, 7, 4, 6, 7, 0, 0, 1, 0, 0);
    fn_7F63B978(0, 0, 0, 255);
    GXSetTexCoordGen2(0, 1, 4, 60, 0, 125);
    GXSetZMode(1, 3, 0);
    GXSetZCompLoc(1);
    GXSetCullMode(0);
    fn_7F63965C(5, 0, 0, 0, 0, 0, 2);
    GXSetVtxAttrFmt(0, 9, 1, 3, 6);
    GXSetVtxAttrFmt(0, 13, 1, 0, 0);
    fn_7F63A210(&dirt_pictures.texture, 0);
    GXEnableTexOffsets(0, 0, 1);
    GXSetCurrentMtx(0);
    GXSetCullMode(3);
    GXClearVtxDesc();
    GXSetVtxDesc(9, 1);
    GXSetVtxDesc(13, 1);
    GXBegin(144, 0, 3);
    GXWGFifo[0].as_s16 = 0;
    GXWGFifo[0].as_s16 = 0;
    GXWGFifo[0].as_s16 = -1000;
    GXWGFifo[0].as_u8 = 0;
    GXWGFifo[0].as_u8 = 0;
    GXWGFifo[0].as_s16 = 1000;
    GXWGFifo[0].as_s16 = 0;
    GXWGFifo[0].as_s16 = -1000;
    GXWGFifo[0].as_u8 = 0;
    GXWGFifo[0].as_u8 = 0;
    GXWGFifo[0].as_s16 = 0;
    GXWGFifo[0].as_s16 = -1000;
    GXWGFifo[0].as_s16 = -1000;
    GXWGFifo[0].as_u8 = 0;
    GXWGFifo[0].as_u8 = 0;
    GXSetCullMode(0);
    GXClearVtxDesc();
    GXSetVtxDesc(9, 1);
    RS_stageCountersClear(&counters);
    counters.tev_stage = 1;
    counters.tex_coord = 1;
    counters.texture_map = 1;
    RS_effectAddFogStages(&counters, 8, 0);
    RS_stageCountersApply(&counters);
}

// Makes smoke that comes out of the ground or a wall where something has hit it, but not below an overhang or on a steep wall. It leans away from where the shot
// came from, and goes the faster the more the shot went along the surface. colors: color_count of them, or 0 (-1: they come from the settings).
void RS_fxSpawnSurfaceSmoke(const Message *message, const Color *colors, int color_count, float speed, const FXPARAM_SurfaceDigIn *params)
{
    if (!message || !message->hit || !message->direction)
        return;

    Transform place;

    place.position = message->hit->position;
    place.rotation[1] = message->hit->normal_2;
    if (place.rotation[1].RS_dot(y_vector) < 0.38268343f)
        return;

    float along = place.rotation[1].RS_dot(*message->direction) + 1.0f;

    RS_vec3RemoveAxis(&place.rotation[2], message->direction, &place.rotation[1]);
    RS_transformStraightenAround(&place, 1);
    place.speed = speed * along;
    place.velocity.RS_setScaled(place.rotation[2], place.speed);
    place.scale = 1.0f;

    int id = RS_pdlCreate<FXPDLSurfaceSmokeTrail>(3, 2, params->sizeOfPool);
    FXPDLSurfaceSmokeTrail *smoke = dynamic_cast<FXPDLSurfaceSmokeTrail *>(PDLManager::RS_getPtrById(id));

    if (smoke) {
        smoke->RS_setMovesItself(1);
        smoke->RS_setTransform(&place);
        smoke->RS_init(params, colors, color_count);
        smoke->follows_ground = 1;
        smoke->unk_47c = 1;
        RS_pdlSetData(id, params);
    }
}

// Throws up dirt or water where something hit the ground.
void RS_dirtSplashThrow(const Message *message, const FXPARAM_SurfacePointSplash *params, int color_source)
{
    if (!message || !message->hit || !message->direction)
        return;

    int priority = 4;

    if (params->pPrio)
        priority = params->pPrio;

    int id = RS_pdlCreate<FXPDLDirtSplash>(priority, 3, params->sizeOfPool);
    FXPDLDirtSplash *splash = dynamic_cast<FXPDLDirtSplash *>(PDLManager::RS_getPtrById(id));

    if (splash) {
        splash->RS_init(message, params, color_source);
        if (params->pPrio)
            splash->flags |= PDLSYS_HAS_PRIORITY;
        RS_pdlSetData(id, params);
    }
}

// Makes the dirt that something throws up where it hits the ground, and a puff of smoke. How much there is depends on the size of what has hit it: the settings
// are copied, and scaled with it. color_source: as for FXPDLDirtSplash::RS_init.
void RS_fxSpawnDirtSplash(const Message *message, const FXPARAM_SurfacePointSplashScale *scale, float size, int color_source)
{
    const FXPARAM_SurfacePointSplash *unscaled = (const FXPARAM_SurfacePointSplash *)scale->linkedDirtStruct;

    if (!message || !message->hit || !message->direction)
        return;
    if (!RS_fxBoundsAreSeenAt(&message->hit->position, &unscaled->bsphere, unscaled->lod.distances[2]))
        return;

    FXPARAM_SurfacePointSplash *params = (FXPARAM_SurfacePointSplash *)RS_memAlloc(sizeof(FXPARAM_SurfacePointSplash), 0);

    RS_memCopy(params, unscaled, sizeof(FXPARAM_SurfacePointSplash));
    if (scale->poolScale > 0.0f)
        params->sizeOfPool = (int)RS_clamp(params->sizeOfPool * size * scale->poolScale, scale->poolMin, scale->poolMax);
    if (scale->durationScale > 0.0f)
        params->emitDuration = RS_clamp(params->emitDuration * size * scale->durationScale, scale->durationMin, scale->durationMax);
    if (scale->radiusScale > 0.0f) {
        params->emitRadiusMin = params->emitRadiusMin * size * scale->radiusScale;
        if (params->emitRadiusMin < scale->radiusMin)
            params->emitRadiusMin = scale->radiusMin;
        params->emitRadiusMax = params->emitRadiusMax * size * scale->radiusScale;
        if (params->emitRadiusMax > scale->radiusMax)
            params->emitRadiusMax = scale->radiusMax;
    }
    if (scale->heightScale > 0.0f) {
        params->emitHeightMin = params->emitHeightMin * size * scale->heightScale;
        if (params->emitHeightMin < scale->heightMin)
            params->emitHeightMin = scale->heightMin;
        params->emitHeightMax = params->emitHeightMax * size * scale->heightScale;
        if (params->emitHeightMax > scale->heightMax)
            params->emitHeightMax = scale->heightMax;
    }
    if (scale->speedScale > 0.0f) {
        params->emitSpeedMin = params->emitSpeedMin * size * scale->speedScale;
        if (params->emitSpeedMin < scale->speedMin)
            params->emitSpeedMin = scale->speedMin;
        params->emitSpeedMax = params->emitSpeedMax * size * scale->speedScale;
        if (params->emitSpeedMax > scale->speedMax)
            params->emitSpeedMax = scale->speedMax;
    }
    if (scale->speedboostScale > 0.0f) {
        params->emitSpeedYBoostMin = params->emitSpeedYBoostMin * size * scale->speedboostScale;
        if (params->emitSpeedYBoostMin < scale->speedboostMin)
            params->emitSpeedYBoostMin = scale->speedboostMin;
        params->emitSpeedYBoostMax = params->emitSpeedYBoostMax * size * scale->speedboostScale;
        if (params->emitSpeedYBoostMax > scale->speedboostMax)
            params->emitSpeedYBoostMax = scale->speedboostMax;
    }
    if (scale->gravityScale > 0.0f)
        params->gravityY = RS_clamp(params->gravityY * size * scale->gravityScale, scale->gravityMin, scale->gravityMax);
    if (scale->gravityScaleXZ > 0.0f)
        params->gravityXZ = RS_clamp(params->gravityXZ * size * scale->gravityScaleXZ, scale->gravityMinXZ, scale->gravityMaxXZ);

    int id = RS_pdlCreate<FXPDLDirtSplash>(4, 3, params->sizeOfPool);
    FXPDLDirtSplash *splash = dynamic_cast<FXPDLDirtSplash *>(PDLManager::RS_getPtrById(id));

    if (splash) {
        splash->RS_setOwnData(params);
        splash->RS_init(message, params, color_source);
        RS_pdlSetData(id, params);
    } else {
        RS_memFree(params);
    }

    // BUG: params is used here even if it was freed just now.
    Color color;

    if (params->useLandscapeColor)
        RS_landscapeSampleColor(&color, &message->hit->position);
    else if (current_game->has_dirt_color)
        color = current_game->dirt_color;
    else
        color = params->baseColor;

    Vec3 velocity;

    velocity.RS_set(0.0f, 0.5f, 0.0f);
    RS_fxSpawnSmokePuff(&message->hit->position, size * 2.0f, size * 0.2f, 1.0f, 12.0f, 4.0f, 0.0f, 0.0f, 30.0f, 1, &color, &velocity, 0);
}

const Sphere *FXPDLSurfaceSmokeTrail::RS_getDataBounds(float *growth_scale)
{
    if (data) {
        *growth_scale = data->bsphere.growth_scale;
        return &data->bsphere.RS_getSphere();
    }
    return 0;
}

FXPDLSurfaceSmokeTrail::FXPDLSurfaceSmokeTrail(int max_particles) : PDLSystem(sizeof(SurfaceSmokeParticle), max_particles)
{
    flags |= PDLSYS_CAN_BE_DELETED;
}

void FXPDLSurfaceSmokeTrail::RS_setPackedFormats()
{
    RS_SET_PACKED_FORMATS(PACKED_FORMAT(PACKED_S8, 7), PACKED_FORMAT(PACKED_S16, 9));
}

// Moves the place that smoke from the ground comes from. If it follows the ground, it stays on it.
void FXPDLSurfaceSmokeTrail::RS_moveEmitter(const float seconds)
{
    transform.position.RS_addScaledBy(transform.velocity, seconds);
    if (follows_ground) {
        float height;

        if (RS_landscapeSampleHeight(transform.position.u.values[0], transform.position.u.values[2], &height, 0))
            transform.position.u.values[1] = height;
    }
}

// The owner is gone: the effect stays until its last particle is over, but makes no new ones.
int FXPDLSurfaceSmokeTrail::RS_onOwnerGone()
{
    emit_count = 0;
    emit_rate_random = 0.0f;
    emit_rate = 0.0f;
    return 1;
}

// Resets the graphics chip after an effect has been drawn: the constant color of the first stage and the numbers of its stages.
void FXPDLDirtSplash::RS_postDraw()
{
    RS_constantColorsClear();
    fn_7F63B784(0, 0);
}

const Sphere *FXPDLDirtSplash::RS_getDataBounds(float *growth_scale)
{
    if (data) {
        *growth_scale = data->bsphere.growth_scale;
        return &data->bsphere.RS_getSphere();
    }
    return 0;
}

FXPDLDirtSplash::FXPDLDirtSplash(int max_particles) : PDLSystem(sizeof(DirtSplashParticle), max_particles)
{
    flags |= PDLSYS_HAS_DRAW_UPDATE | PDLSYS_CAN_BE_DELETED;
}

FXPDLDirtSplash::~FXPDLDirtSplash()
{
    PDLSystem::RS_leaveManager();
}

void FXPDLDirtSplash::RS_setPackedFormats()
{
    RS_SET_PACKED_FORMATS(PACKED_FORMAT(PACKED_S16, 6), PACKED_FORMAT(PACKED_S16, 9));
}

// Sets how dirt and water that is thrown up is blended, how big its points are, and its matrix.
void FXPDLDirtSplash::RS_preDrawUpdate()
{
    if (additive_blending)
        GXSetBlendMode(1, 4, 1, 0);
    else
        GXSetBlendMode(1, 4, 5, 0);
    RS_loadPointSizeAndMatrix();
}

// Sets how big the points of thrown up dirt and water are, by their distance to the camera, and the matrix from the place of the effect to the view.
void FXPDLDirtSplash::RS_loadPointSizeAndMatrix()
{
    Vec3 in_view;
    Matrix34 matrix;

    PSMTXMultVec(&in_view, pdl_views[pdl_view_number]->camera->view_matrix[0], &transform.position);

    float size = -pdl_views[pdl_view_number]->camera->projection[1][1] / in_view.u.values[2] * params->pointSizeCounterScale;

    GXSetPointSize((unsigned char)RS_clamp(size, params->pointSizeMin, params->pointSizeMax), 5);
    RS_mtxFromPosition(matrix, &transform.position);
    PSMTXConcat(matrix, pdl_views[pdl_view_number]->camera->view_matrix[0], matrix);
    GXLoadPosMtxImm(matrix, 0);
}

extern "C" {

// Gets the pictures of smoke and loads the texture of a blob, for the smoke behind missiles and the blobs of an exhaust.
void RS_fxDirtInit()
{
    RS_memClear(&dirt_pictures, sizeof(dirt_pictures));
    PDLSmokeManager::RS_getFrames(&dirt_pictures.smoke.textures, &dirt_pictures.smoke.pixels, &dirt_pictures.smoke.texture_count,
                                  &dirt_pictures.smoke.frame_count);
    RS_textureInitFromFile(&dirt_pictures.texture, 0, RS_packagesFindFile("SFXBlob", 0), 0, 0, 0.0f);
}

void RS_fxDirtFree()
{
    RS_textureCacheRemoveAllTextures();
    RS_memClear(&dirt_pictures, sizeof(dirt_pictures));
}

}
