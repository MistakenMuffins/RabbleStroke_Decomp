// The class FXPDLWaterWake.

class type_info;
#pragma implementation "FXPDLWaterWake"

#include "effects/effect.h"
#include "effects/effect_params.h"
#include "effects/fx_settings.h"
#include "effects/vfx_color.h"
#include "graphics/image.h"
#include "graphics/view.h"
#include "graphics_library.h"
#include "math_asm.h"
#include "models/model.h"
#include "objects/object_table.h"
#include "particles/pdl_manager.h"
#include "shading/tev.h"
#include "shading/texture_priority.h"
#include "tiles/tile_map.h"
#include "weapons/laser.h"

// The corners of a half of a wake on water.
Vec3 water_wake_corners[4] = {
    VEC3(0.0f, 0.4f, 0.0f),
    VEC3(0.0f, 0.2f, -0.4f),
    VEC3(0.0f, 0.0f, -1.0f),
    VEC3(0.0f, 0.0f, 0.3f),
};

// Gives the wake of something in the water its settings. place: where it starts, seen from the object, if the settings have no offset of their own.
void FXPDLWaterWake::RS_init(int object_handle, const FXPARAM_WaterWake *params, const Transform *place)
{
    this->params = params;
    transform = RS_handleToObject(object_handle)->transform;
    transform.velocity.RS_clear();
    transform.speed = 0.0f;
    if (params->useLocalOffset)
        RS_transformMoveLocal(&transform, &params->localOffset);
    else
        RS_transformMoveLocal(&transform, &place->position);
    PDLSystem::RS_attachToObject(object_handle);

    if (params->useSpeedRelease) {
        emit_rate = RS_clamp(params->releasePerSecMin * params->releaseSpeedMul, params->releaseClampMin, params->releaseClampMax);
        emit_rate_random = RS_clamp(params->releasePerSecMax * params->releaseSpeedMul, params->releaseClampMin, params->releaseClampMax) - emit_rate;
    } else {
        emit_rate = params->releasePerSecMin;
        emit_rate_random = params->releasePerSecMax - params->releasePerSecMin;
    }
    emit_count = -1;
    emit_rate_decrease = emit_rate_decrease_decrease = 0.0f;
    new_life_time = new_life_time_random = 0.0f;
    emit_time = params->emitTime * RS_randIntRange(params->emitTimeMinMul, params->emitTimeMaxMul);
    particles_left = RS_randIntRange(params->emitParticleMin, params->emitParticleMax);
    lod = &params->lod;
}

// Sets up a new piece of a ship's wake, unless the ship is too far from the water for that.
void FXPDLWaterWake::RS_emit(void *data)
{
    WaterWakeParticle *particle = (WaterWakeParticle *)data;

    if (particles_left > 0 && --particles_left == 0)
        flags |= PDLSYS_IS_STOPPING;

    particle->position = transform.position;
    if (params->alwaysUpright) {
        transform.rotation[1] = y_vector;
        RS_vec3CrossNormalized(&transform.rotation[0], &transform.rotation[1], &transform.rotation[2]);
        RS_vec3Cross(&transform.rotation[2], &transform.rotation[0], &transform.rotation[1]);
    }
    RS_STORE_PACKED_VECTOR(particle->up, transform.rotation[1]);
    RS_STORE_PACKED_VECTOR(particle->forward, transform.rotation[2]);

    if (!has_surface || transform.position.u.values[1] < surface - params->maxUnderWaterDepth
        || transform.position.u.values[1] > surface + params->maxAboveWater) {
        if (params->loseIfAbove && transform.position.u.values[1] > surface + params->maxAboveWater)
            RS_onOwnerGone();
        particle->life_time = 0;
        return;
    }

    if (params->alwaysOnSurface)
        particle->position.u.values[1] = surface;
    particle->position.u.values[1] += params->surfaceOffset;

    float height;
    float length;

    RS_storeShort(particle->life_time, params->lifetime * RS_randIntRange(params->lifetimeMinMul, params->lifetimeMaxMul), 7);
    height = params->height * RS_randIntRange(params->heightMinMul, params->heightMaxMul);
    if (params->useSpeedYScale)
        height = RS_clamp(height * transform.speed * params->yScaleSpeedMul, params->yScaleClampMin, params->yScaleClampMax);
    RS_storeShort(particle->height.value, height, 7);
    RS_storeShort(particle->height.speed, params->heightGrow * RS_randIntRange(params->heightGrowMinMul, params->heightGrowMaxMul), 7);
    length = params->length * RS_randIntRange(params->lengthMinMul, params->lengthMaxMul);
    // BUG: useSpeedZScale is the setting for the length, but the one for the height is asked again.
    if (params->useSpeedYScale)
        length = RS_clamp(length * transform.speed * params->zScaleSpeedMul, params->zScaleClampMin, params->zScaleClampMax);
    RS_storeShort(particle->length.value, length, 7);
    RS_storeShort(particle->length.speed, params->lengthGrow * RS_randIntRange(params->lengthGrowMinMul, params->lengthGrowMaxMul), 7);

    RS_storeShort(particle->frame.value, RS_randFloatMax(6.0f), 7);
    RS_storeShort(particle->frame.speed, params->animSpeed * RS_randIntRange(params->animSpeedMinMul, params->animSpeedMaxMul), 7);
    RS_storeShort(particle->alpha.value, 1.0f, 7);
    RS_storeShort(particle->alpha.speed,
        params->alphaFade * RS_randIntRange(params->alphaFadeMinMul, params->alphaFadeMaxMul) * (1.0f / 255.0f), 7);

    float tilt = RS_toRadians(params->tiltStart * RS_randIntRange(params->tiltStartMinMul, params->tiltStartMaxMul));
    float tilt_speed = RS_toRadians(params->tiltSpeed * RS_randIntRange(params->tiltSpeedMinMul, params->tiltSpeedMaxMul));
    float tilt_end = RS_toRadians(params->tiltEnd * RS_randIntRange(params->tiltEndMinMul, params->tiltEndMaxMul));

    RS_storeShort(particle->tilt.value, tilt, 7);
    RS_storeShort(particle->tilt.speed, tilt_speed, 7);
    RS_storeShort(particle->tilt_end, tilt_end, 7);
    RS_storeShort(particle->side_offset, params->xDisplace * RS_randIntRange(params->xDisplaceMinMul, params->xDisplaceMaxMul), 7);
    RS_storeShort(particle->front_lead, params->frontLead * RS_randIntRange(params->frontLeadMinMul, params->frontLeadMaxMul), 7);
    RS_storeShort(particle->skew, RS_toRadians(params->skew * RS_randIntRange(params->skewMinMul, params->skewMaxMul)), 7);

    particle->tint = params->baseColor;
    RS_fxColorRandomizeRange(&particle->tint, params->col_HUE_percentage, params->col_SAT_percentageMin, params->col_SAT_percentageMax,
        params->col_BRI_percentageMin, params->col_BRI_percentageMax);
    particle->tint.a = RS_randIntRange(params->alphaMin, params->alphaMax);
    RS_vfxColorGetAtPlace(&particle->tint, 4, &particle->position);
}

// The first part of the update of a wake: how many new pieces it makes, by the speed of its owner if its settings say so, whether its time is over, and
// how high the water is below it.
void FXPDLWaterWake::RS_startUpdate(float seconds)
{
    if (params->useSpeedRelease && (flags & PDLSYS_IS_STOPPING) == 0) {
        emit_rate = RS_clamp(transform.speed * params->releasePerSecMin * params->releaseSpeedMul, params->releaseClampMin,
            params->releaseClampMax);
        emit_rate_random = RS_clamp(transform.speed * params->releasePerSecMax * params->releaseSpeedMul,
            params->releaseClampMin, params->releaseClampMax) - emit_rate;
    }
    if ((flags & PDLSYS_IS_STOPPING) == 0 && emit_time > 0.0f) {
        emit_time -= seconds;
        if (emit_time <= 0.0f) {
            flags |= PDLSYS_IS_STOPPING;
            emit_rate = emit_rate_random = 0.0f;
        }
    }

    float ground_height; // UNUSED: never read

    has_surface = RS_landscapeGetHeights(transform.position.u.values[0], transform.position.u.values[2], &ground_height, &surface, 0, 0);
}

// Draws a piece of the wake of something in the water: two halves, one to each side, that lean outwards. The picture is the strongest at the inner
// side of the front, and goes down to nothing at the end.
void FXPDLWaterWake::RS_drawParticle(void *particle_data, u8 **)
{
    WaterWakeParticle *particle = static_cast<WaterWakeParticle *>(particle_data);
    int is_scattering = params->scattering && RS_scatteringIsOn();
    int frame = (int)RS_loadShort(particle->frame.value, 7);
    unsigned char alpha = particle->tint.a;
    float strength = RS_loadShort(particle->alpha.value, 7);

    if (params->fadeOutWhenLifeBelow > 0.0f) {
        float life_time = RS_loadShort(particle->life_time, 7);

        if (life_time <= params->fadeOutWhenLifeBelow)
            strength *= life_time / params->fadeOutWhenLifeBelow;
    }
    alpha = (u8)(alpha * strength);

    float height = RS_loadShort(particle->height.value, 7);
    float length = RS_loadShort(particle->length.value, 7);
    float tilt = RS_loadShort(particle->tilt.value, 7);
    float skew = RS_loadShort(particle->skew, 7);
    float side_offset = RS_loadShort(particle->side_offset, 7);
    float front_lead = RS_loadShort(particle->front_lead, 7);

    Matrix34 left;
    Matrix34 right;
    Matrix34 matrix;
    Transform place;

    place.position = particle->position;
    RS_LOAD_PACKED_VECTOR(place.rotation[1], particle->up);
    RS_LOAD_PACKED_VECTOR(place.rotation[2], particle->forward);
    RS_vec3Cross(&place.rotation[0], &place.rotation[1], &place.rotation[2]);
    place.scale = 1.0f;
    Mtx43ToMtxScaled(&place, matrix);

    RS_mtxFromTranslation(left, -side_offset, 0.0f, 0.0f);
    RS_mtxScaleAxes(left, 1.0f, height, length);
    RS_mtxRotZRad(left, tilt);
    RS_mtxRotYRad(left, -skew);
    PSMTXConcat(left, matrix, left);

    RS_mtxFromTranslation(right, side_offset, 0.0f, 0.0f);
    RS_mtxScaleAxes(right, 1.0f, height, length);
    RS_mtxRotZRad(right, -tilt);
    RS_mtxRotYRad(right, skew);
    PSMTXConcat(right, matrix, right);

    Vec3 corners[2][4];

    water_wake_corners[3].u.values[2] = front_lead;
    for (int i = 0; i < 4; i++) {
        PSMTXMultVec(&corners[0][i], left, &water_wake_corners[i]);
        PSMTXMultVec(&corners[1][i], right, &water_wake_corners[i]);
    }

    fn_7F63A210(&water_wake_pictures.textures[frame], 0);

    Color alphas; // not a color: the alpha of each corner, a for the last one

    alphas.r = (u8)(alpha * 0.3f);
    alphas.g = (u8)(alpha * 0.1f);
    alphas.b = 0;
    alphas.a = (u8)(alpha * 0.8f);

    for (int i = 0; i < 2; i++) {
        GXSetClipMode(0);
        GXBegin(160, 0, 4);
        // BUG: the length is used here in its packed form, a whole number, and not as the length that it stands for.
        if (is_scattering) {
            RS_writePosition(corners[i][1].u.values[0], corners[i][1].u.values[1], corners[i][1].u.values[2]);
            RS_writePackedColor(0);
            RS_writeColor(particle->tint.r, particle->tint.g, particle->tint.b, alphas.g);
            RS_writeTexCoordFloat(particle->length.value * 0.05f, 0.5f);
            RS_writePosition(corners[i][0].u.values[0], corners[i][0].u.values[1], corners[i][0].u.values[2]);
            RS_writePackedColor(0);
            RS_writeColor(particle->tint.r, particle->tint.g, particle->tint.b, alphas.r);
            RS_writeTexCoordFloat(0.0f, 0.0f);
            RS_writePosition(corners[i][3].u.values[0], corners[i][3].u.values[1], corners[i][3].u.values[2]);
            RS_writePackedColor(0);
            RS_writeColor(particle->tint.r, particle->tint.g, particle->tint.b, alphas.a);
            RS_writeTexCoordFloat(0.0f, 1.0f);
            RS_writePosition(corners[i][2].u.values[0], corners[i][2].u.values[1], corners[i][2].u.values[2]);
            RS_writePackedColor(0);
            RS_writeColor(particle->tint.r, particle->tint.g, particle->tint.b, alphas.b);
            RS_writeTexCoordFloat(particle->length.value * 0.1f, 1.0f);
        } else {
            RS_writePosition(corners[i][1].u.values[0], corners[i][1].u.values[1], corners[i][1].u.values[2]);
            RS_writeColor(particle->tint.r, particle->tint.g, particle->tint.b, alphas.g);
            RS_writeTexCoordFloat(particle->length.value * 0.05f, 0.5f);
            RS_writePosition(corners[i][0].u.values[0], corners[i][0].u.values[1], corners[i][0].u.values[2]);
            RS_writeColor(particle->tint.r, particle->tint.g, particle->tint.b, alphas.r);
            RS_writeTexCoordFloat(0.0f, 0.0f);
            RS_writePosition(corners[i][3].u.values[0], corners[i][3].u.values[1], corners[i][3].u.values[2]);
            RS_writeColor(particle->tint.r, particle->tint.g, particle->tint.b, alphas.a);
            RS_writeTexCoordFloat(0.0f, 1.0f);
            RS_writePosition(corners[i][2].u.values[0], corners[i][2].u.values[1], corners[i][2].u.values[2]);
            RS_writeColor(particle->tint.r, particle->tint.g, particle->tint.b, alphas.b);
            RS_writeTexCoordFloat(particle->length.value * 0.1f, 1.0f);
        }
    }
}

// Sets up the graphics chip for drawing the wake of something in the water. If the haze of the air is on, its corners have a second color.
void FXPDLWaterWake::RS_preDraw()
{
    StageCounters counters;

    RS_setPackedFormats();

    int is_scattering = params->scattering && RS_scatteringIsOn();

    this->is_scattering = is_scattering;
    RS_shadingResetMaterial(shading_state);
    setTevColor(0, 15, 15, 15, 10, 0, 0, 1, 0, 0);
    setTevAlpha(0, 7, 4, 5, 7, 0, 0, 1, 0, 0);
    if (!is_scattering)
        fn_7F63B978(0, 0, 0, 4);
    else
        fn_7F63B978(0, 0, 0, 5);
    GXSetTexCoordGen2(0, 1, 4, 60, 0, 125);
    GXSetZMode(1, 3, 0);
    GXSetZCompLoc(1);
    GXSetCullMode(0);
    if (!is_scattering) {
        GXSetNumChans(1);
        GXSetNumTevStages(1);
        GXSetNumTexGens(1);
        fn_7F63965C(4, 0, 1, 1, 0, 0, 2);
    } else {
        fn_7F63965C(5, 0, 1, 1, 0, 0, 2);
    }
    GXClearVtxDesc();
    GXSetVtxDesc(9, 1);
    if (!is_scattering) {
        GXSetVtxDesc(11, 1);
    } else {
        GXSetVtxDesc(11, 1);
        GXSetVtxDesc(12, 1);
    }
    GXSetVtxDesc(13, 1);
    GXSetVtxAttrFmt(0, 9, 1, 4, 0);
    if (!is_scattering) {
        GXSetVtxAttrFmt(0, 11, 1, 5, 0);
    } else {
        GXSetVtxAttrFmt(0, 11, 1, 3, 0);
        GXSetVtxAttrFmt(0, 12, 1, 5, 0);
    }
    GXSetVtxAttrFmt(0, 13, 1, 4, 0);
    GXLoadPosMtxImm(current_view->camera->view_matrix[0], 0);
    GXSetCurrentMtx(0);
    fn_7F63A210(&water_wake_pictures.textures[0], 0);
    if (is_scattering) {
        RS_stageCountersClear(&counters);
        counters.tev_stage = 1;
        counters.tex_coord = 1;
        counters.texture_map = 1;
        RS_effectAddFogStages(&counters, 8, 1);
        RS_stageCountersApply(&counters);
    }
}

extern "C" {

// Loads the pictures of the wake of something in the water. They stand one after the other in one file.
void RS_fxWaterWakeInit()
{
    RS_memClear(&water_wake_pictures, sizeof(water_wake_pictures));

    unsigned int size;

    water_wake_pictures.file = RS_packagesFindFile("wtrwake", &size);
    size = (size - 32) / WATER_WAKE_FRAMES; // without what stands before the pixels

    unsigned char *pixels = water_wake_pictures.file->pixels;

    for (int i = 0; i < WATER_WAKE_FRAMES; i++) {
        fn_7F63999C(&water_wake_pictures.textures[i], pixels, water_wake_pictures.file->width, water_wake_pictures.file->height, 0, 1, 0, 1);
        fn_7F639C30(&water_wake_pictures.textures[i], 5, 1, 0.0f, water_wake_pictures.file->mipmap_count - 1, 0.0f, 0, 0, 0);
        water_wake_pictures.pixels[i] = pixels;
        pixels += size;
    }
}

}

// Makes the wake of something in the water. params: 0 for the usual settings. Returns the effect's handle, or -1.
int RS_fxSpawnWaterWake(int object_handle, const Transform *place, int, const FXPARAM_WaterWake *params)
{
    if (!params)
        params = &fxparam_water_wake;
    if (!RS_handleToObject(object_handle))
        return PDL_INVALID_ID;

    int id = RS_pdlCreate<FXPDLWaterWake>(10, 21, params->sizeOfPool);
    FXPDLWaterWake *wake = dynamic_cast<FXPDLWaterWake *>(PDLManager::RS_getPtrById(id));

    if (wake) {
        wake->RS_init(object_handle, params, place);
        RS_pdlSetData(id, params);
    }
    return id;
}

// Resets the graphics chip after an effect has been drawn: the constant color of the first stage and the numbers of its stages.
void FXPDLWaterWake::RS_postDraw()
{
    RS_constantColorsClear();
    fn_7F63B784(0, 0);
}

const Sphere *FXPDLWaterWake::RS_getDataBounds(float *growth_scale)
{
    if (data) {
        *growth_scale = data->bsphere.growth_scale;
        return &data->bsphere.RS_getSphere();
    }
    return 0;
}

FXPDLWaterWake::FXPDLWaterWake(int max_particles) : PDLSystem(sizeof(WaterWakeParticle), max_particles)
{
    flags |= PDLSYS_DRAWS_EACH | PDLSYS_HAS_DRAW_UPDATE;
}

FXPDLWaterWake::~FXPDLWaterWake()
{
    PDLSystem::RS_leaveManager();
}

// The owner of a wake is gone: it stays where it is and stops. Returns that it stays until its particles are gone.
int FXPDLWaterWake::RS_onOwnerGone()
{
    emit_count = 0;
    emit_rate = emit_rate_random = 0.0f;
    transform.velocity.RS_clear();
    transform.speed = 0.0f;
    flags |= PDLSYS_IS_STOPPING;
    return 1;
}

void FXPDLWaterWake::RS_setPackedFormats()
{
    RS_SET_PACKED_FORMATS(PACKED_FORMAT(PACKED_S8, 7), PACKED_FORMAT(PACKED_S16, 9));
}

// Moves a particle of a ship's wake for one frame. Returns whether it stays.
int FXPDLWaterWake::RS_updateParticle(void *data, float seconds)
{
    WaterWakeParticle *particle = (WaterWakeParticle *)data;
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

    float frame;
    float frame_speed;
    RS_LOAD_SHORT_PAIR(frame, frame_speed, particle->frame);
    while ((frame += frame_speed * seconds) >= 6.0f)
        frame -= 6.0f;
    RS_storeShort(particle->frame.value, frame, 7);

    float tilt;
    float tilt_speed;
    RS_LOAD_SHORT_PAIR(tilt, tilt_speed, particle->tilt);
    float tilt_end = RS_loadShort(particle->tilt_end, 7);
    tilt += tilt_speed * seconds;
    if (tilt > tilt_end)
        tilt = tilt_end;
    RS_storeShort(particle->tilt.value, tilt, 7);

    float height;
    float height_grow;
    RS_LOAD_SHORT_PAIR(height, height_grow, particle->height);
    height += height_grow * seconds;
    RS_storeShort(particle->height.value, height, 7);
    float length;
    float length_grow;
    RS_LOAD_SHORT_PAIR(length, length_grow, particle->length);
    length += length_grow * seconds;
    RS_storeShort(particle->length.value, length, 7);
    return 1;
}

// Before each effect of this kind after the first one: sets up the graphics chip again if the haze of the air was switched on or off, and sets how it is blended.
void FXPDLWaterWake::RS_preDrawUpdate()
{
    int is_scattering = params->scattering && RS_scatteringIsOn();

    if (this->is_scattering != is_scattering)
        RS_preDraw();
    if (params->additive)
        GXSetBlendMode(1, 4, 1, 0);
    else
        GXSetBlendMode(1, 4, 5, 0);
}

extern "C" {

void RS_fxWaterWakeFree()
{
    RS_textureCacheRemoveAllTextures();
    RS_memClear(&water_wake_pictures, sizeof(water_wake_pictures));
}

}
