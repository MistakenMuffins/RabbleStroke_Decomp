// The classes FXPDLMissileSmokeTrail and FXPDLExhaustPlasmaBlobs.

class type_info;
#pragma implementation "FXPDLMissileSmokeTrail"
#pragma implementation "FXPDLExhaustPlasmaBlobs"

#include "effects/effect.h"
#include "effects/effect_params.h"
#include "effects/fx_events.h"
#include "effects/vfx_color.h"
#include "globals.h"
#include "graphics/display_list.h"
#include "graphics/image.h"
#include "graphics/view.h"
#include "graphics_library.h"
#include "math/angle.h"
#include "math_asm.h"
#include "models/model.h"
#include "objects/object.h"
#include "objects/object_table.h"
#include "particles/pdl_manager.h"
#include "shading/tev.h"
#include "weapons/laser.h"

FXPDLMissileSmokeTrail::~FXPDLMissileSmokeTrail()
{
    PDLSystem::RS_leaveManager();
}

// Sets up a trail of smoke from its settings. colors can take the place of those in the settings; color_count is 0 if it doesn't.
void FXPDLMissileSmokeTrail::RS_init(const FXPARAM_MissileSmokeTrail *params, const Color *colors, int color_count)
{
    positions.RS_setRadius(params->emitRadiusMin, params->emitRadiusMax);
    directions.RS_setAngles(params->emitAngleMin, params->emitAngleMax, params->emitAngleMin, params->emitAngleMax);
    directions.RS_setSpeed(params->emitSpeedMin, params->emitSpeedMax - params->emitSpeedMin);
    size.RS_set(params->emitSizeMin, params->emitSizeMax);
    size_grow.RS_set(params->sizeGrowMin, params->sizeGrowMax);
    frame_speed.RS_set(params->animTimeScaleMin, params->animTimeScaleMax);
    rise_speed.RS_set(params->smokeSizeAscendMin, params->smokeSizeAscendMax);
    new_life_time = new_life_time_random = 0.0f;
    emit_count = params->numParticlesMin >= 0 ? RS_randIntRange(params->numParticlesMin, params->numParticlesMax) : -1;
    emit_rate = params->releasePerSecMin;
    emit_rate_random = params->releasePerSecMax - params->releasePerSecMin;
    emit_rate_decrease = emit_rate_decrease_decrease = 0.0f;
    alpha_decrease = params->smokeAlphaDecreasePerSec * (1.0f / 255.0f);
    camera_relative = params->cameraRelative;

    if (params->rotateDirRnd) {
        // Not really random: every other frame it is the other way around.
        this->rotation_speed = RS_randRange(RS_abs(params->rotateMinDegPerSec), RS_abs(params->rotateMaxDegPerSec));
        if (current_game->frame & 1)
            this->rotation_speed = -this->rotation_speed;
    } else {
        float rotation_speed = RS_randRange(RS_abs(params->rotateMinDegPerSec), RS_abs(params->rotateMaxDegPerSec));

        if (params->rotateMinDegPerSec < 0.0f)
            rotation_speed = -rotation_speed;
        this->rotation_speed = rotation_speed;
    }
    this->rotation_speed = RS_toRadians(this->rotation_speed);

    if (!color_count) {
        const Color *tints = params->smokeTints;

        if (params->lerpColorPairs) {
            int pair = RS_randIntMax(params->numRandomColors / 2 - 1) * 2;

            for (int i = 0; i <= 15; i++)
                RS_colourLerp(&this->colors[i], &tints[pair], &tints[pair + 1], i * (1.0f / 15.0f));
            last_color = 15;
        } else {
            RS_memCopy(this->colors, tints, params->numRandomColors * sizeof(Color));
            last_color = params->numRandomColors - 1;
        }
    } else if (colors) {
        RS_memCopy(this->colors, colors, color_count * sizeof(Color));
        last_color = color_count - 1;
    }

    light_scatter = 1;
    for (int i = 0; i <= last_color; i++) {
        if (RS_vfxColorGetAtHit(&this->colors[i], VFX_COLOR_MISSILESMOKE, 0))
            light_scatter = 0;
    }
}

// Sets up a new puff of smoke behind a missile. Close to a camera it is over sooner.
void FXPDLMissileSmokeTrail::RS_emit(void *particle_data)
{
    MissileSmokeParticle *particle = static_cast<MissileSmokeParticle *>(particle_data);
    short speed;

    positions.RS_getRandomPoint(&particle->position);
    particle->speed = directions.RS_getPackedRandomDirection(&particle->direction.x, &particle->direction.y, &particle->direction.z, &speed, matrix,
                                                             &particle->position);
    PSMTXMultVec(&particle->position, matrix, &particle->position);
    particle->rise_speed = rise_speed.RS_getRandom();
    RS_storeShort(particle->angle, RS_randRange(-3.1415927f, 3.1415927f), 6);
    RS_storeShort(particle->size, size.RS_getRandom(), 7);
    float frame_speed = 0.0f;
    RS_storeShort(particle->frame, frame_speed, 7);
    frame_speed = this->frame_speed.RS_getRandom();
    if (camera_relative)
        frame_speed += (1.0f - RS_clamp(RS_camerasGetNearestZoomedDistance(&particle->position) * 0.02f, 0.0f, 1.0f)) * 1.2f;
    RS_storeShort(particle->frame_speed, frame_speed, 7);
    RS_storeShort(particle->size_grow, size_grow.RS_getRandom(), 7);
    particle->color = RS_randIntMax(last_color);
    RS_storeShort(particle->alpha, (float)colors[particle->color].a * (1.0f / 255.0f), 6);
}

// Moves a puff of smoke behind a missile for one frame: it turns, rises, grows, goes on in its animation and fades. Returns whether it stays. BUG:
// this effect sets format 6 to 16 bits (FXPDLMissileSmokeTrail::RS_setPackedFormats), but its direction is in 8 bits. So the numbers that come out
// are not the direction: x is made of the bytes of x and y, and both y and z are made of z and the color.
int FXPDLMissileSmokeTrail::RS_updateParticle(void *data, float seconds)
{
    MissileSmokeParticle *particle = (MissileSmokeParticle *)data;
    float angle = RS_loadShort(particle->angle, 6);

    angle += rotation_speed * seconds;
    while (angle >= 3.1415927f)
        angle -= 6.2831855f;
    while (angle <= -3.1415927f)
        angle += 6.2831855f;
    RS_storeShort(particle->angle, angle, 6);

    Vec3 direction;
    RS_LOAD_PACKED_VECTOR(direction, particle->direction);
    particle->position.RS_addScaled(direction, particle->speed * seconds);
    particle->position.RS_addScaled(y_vector, particle->rise_speed * seconds);

    float frame = RS_loadShort(particle->frame, 7);
    float frame_speed = RS_loadShort(particle->frame_speed, 7);
    frame += frame_speed * missile_smoke_pictures.smoke.texture_count * seconds;
    RS_storeShort(particle->frame, frame, 7);

    float size = RS_loadShort(particle->size, 7);
    float size_grow = RS_loadShort(particle->size_grow, 7);
    size += size_grow * seconds;
    RS_storeShort(particle->size, size, 7);

    bool is_over = false;
    float alpha = RS_loadShort(particle->alpha, 6);
    alpha -= alpha_decrease * seconds;
    is_over |= alpha <= 0.0f;
    RS_storeShort(particle->alpha, alpha, 6);
    is_over |= frame >= missile_smoke_pictures.smoke.texture_count;
    return is_over == 0;
}

// Draws a puff of the trail of smoke behind a missile: a square that faces the camera, with a picture of the animation of smoke. It fades when
// it covers too much of the view.
void FXPDLMissileSmokeTrail::RS_drawParticle(void *data, u8 **cursor)
{
    MissileSmokeParticle *particle = (MissileSmokeParticle *)data;
    const Matrix34 &facing = pdl_views[pdl_view_number]->camera->facing_matrix[0];
    float frame = RS_loadShort(particle->frame, 7);

    if (frame >= missile_smoke_pictures.smoke.texture_count)
        return;

    Vec3 right;
    Vec3 up;
    Vec3 corner_b;
    Vec3 corner_a;
    Vec3 view_position;
    Vec3 diagonal;
    Color color = colors[particle->color];

    RS_setAlpha(&color, RS_loadShort(particle->alpha, 6));

    float angle = RS_loadShort(particle->angle, 6);
    float cosine;

    angle = RS_sinCos(&cosine, angle);
    RS_SET_FACING_AXES(right, up, facing, cosine, angle);

    float size = RS_loadShort(particle->size, 7);

    RS_SET_CORNERS(corner_a, corner_b, right, up, size);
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
            color.a = 0;
        else
            color.a = (u8)(color.a * (1.0f - (coverage - 0.5f)));
    }
    if (!color.a)
        return;

    DisplayListWriter writer(*cursor);
    u16 normal = 0;

    writer.RS_setPixels(0, missile_smoke_pictures.smoke.pixels[(int)frame]);
    writer.RS_begin(DISPLAY_LIST_QUADS, 4);
    if (light_scatter) {
        RS_WRITE_LIT_SQUARE_CORNERS(writer, particle->position, normal, corner_a, corner_b, color.r, color.g, color.b, color.a);
    } else {
        RS_WRITE_SQUARE_CORNERS(writer, particle->position, corner_a, corner_b, color.r, color.g, color.b, color.a);
    }
}

// Sets up the graphics chip for drawing the smoke behind a missile. With light_scatter its corners have a second color and the haze of the air is added.
void FXPDLMissileSmokeTrail::RS_preDraw()
{
    StageCounters counters;

    missile_smoke_light_scatter = light_scatter;
    RS_shadingResetMaterial(shading_state);
    setTevColor(0, 15, 15, 15, 10, 0, 0, 1, 0, 0);
    setTevAlpha(0, 7, 4, 5, 7, 0, 0, 1, 0, 0);
    if (!light_scatter)
        fn_7F63B978(0, 0, 0, 4);
    else
        fn_7F63B978(0, 0, 0, 5);
    GXSetTexCoordGen2(0, 1, 4, 60, 0, 125);
    GXSetBlendMode(1, 4, 5, 0);
    GXSetZMode(1, 3, 0);
    GXSetZCompLoc(1);
    GXSetCullMode(0);
    if (!light_scatter) {
        GXSetNumChans(1);
        GXSetNumTevStages(1);
        GXSetNumTexGens(1);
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
    fn_7F63A210(missile_smoke_pictures.smoke.textures, 0);
    if (light_scatter) {
        RS_stageCountersClear(&counters);
        counters.tev_stage = 1;
        counters.tex_coord = 1;
        counters.texture_map = 1;
        RS_effectAddFogStages(&counters, 8, 1);
        RS_stageCountersApply(&counters);
    }
}

// Starts the glowing drops of an exhaust: they come out behind the object that they belong to, for as long as it lasts.
void FXPDLExhaustPlasmaBlobs::RS_init(R3Object *object)
{
    unk_384 = 0;
    positions.RS_setRadius(0.0f, 0.6f);
    positions.RS_setHeight(0.0f, 0.1f);
    transform.rotation[1].RS_setNegative(object->transform.rotation[2]);
    transform.rotation[0].RS_setNegative(object->transform.rotation[0]);
    transform.rotation[2] = object->transform.rotation[1];
    transform.position.RS_setBehind(object->transform.position, object->transform.velocity, retrace_seconds);
    PDLSystem::RS_attachToObject(object->handle);
    new_life_time = 0.15f;
    new_life_time_random = 0.0f;
    emit_count = -1;
    emit_rate = 3400.0f;
    emit_rate_random = 0.0f;
    emit_rate_decrease_decrease = 0.0f;
    emit_rate_decrease = 0.0f;
}

// Draws a glowing blob of an exhaust: a point, which is larger the nearer it is.
void FXPDLExhaustPlasmaBlobs::RS_drawParticle(void *data, u8 **cursor)
{
    PlasmaBlob *particle = (PlasmaBlob *)data;
    Vec3 place;

    PSMTXMultVec(&place, pdl_views[pdl_view_number]->camera->view_matrix[0], &particle->position);

    ViewCamera *camera = pdl_views[pdl_view_number]->camera;

    if (place.u.values[2] < camera->near_distance) {
        u8 size = (u8)RS_clamp(-camera->projection[1][1] / place.u.values[2] * 500.0f, 12.0f, 192.0f);
        DisplayListWriter writer(*cursor);

        writer.RS_loadDrawRegister(BP_LINE_POINT_SIZE | size << 8);
        writer.RS_begin(DISPLAY_LIST_POINTS, 1);
        RS_WRITE_VECTOR(writer, place);
        writer.RS_write(particle->color.r, particle->color.g, particle->color.b, particle->color.a);
        writer.RS_write((u8)0, (u8)0);
    }
}

// Sets up the graphics chip for drawing the glowing blobs of an engine's exhaust.
void FXPDLExhaustPlasmaBlobs::RS_preDraw()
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
    fn_7F63A210(&missile_smoke_pictures.texture, 0);
    GXEnableTexOffsets(0, 0, 1);
    GXSetCurrentMtx(60);
}

// Makes the glowing blobs of an engine's exhaust.
void RS_fxSpawnExhaustPlasmaBlobs(int object_handle)
{
    R3Object *object = RS_handleToObject(object_handle);

    if (!object)
        return;

    int id = RS_pdlCreate<FXPDLExhaustPlasmaBlobs>(11, 13, 512);
    FXPDLExhaustPlasmaBlobs *blobs = dynamic_cast<FXPDLExhaustPlasmaBlobs *>(PDLManager::RS_getPtrById(id));

    if (blobs)
        blobs->RS_init(object);
}

// Makes the trail of smoke behind a missile.
void RS_fxSpawnMissileSmokeTrail(R3Object *object, const EffectPlace *place, const FXPARAM_MissileSmokeTrail *params)
{
    int id = RS_pdlCreate<FXPDLMissileSmokeTrail>(12, 14, params->sizeOfPool);
    FXPDLMissileSmokeTrail *trail = dynamic_cast<FXPDLMissileSmokeTrail *>(PDLManager::RS_getPtrById(id));

    if (trail) {
        Transform transform = object->transform;

        trail->RS_setPlace(&transform);
        trail->RS_init(params, 0, 0);
        trail->RS_attachToPart(place->owner, -1, 0, 0, &params->emitterOffset, 0);
        RS_pdlSetData(id, params);
    }
}

const Sphere *FXPDLMissileSmokeTrail::RS_getDataBounds(float *growth_scale)
{
    if (data) {
        *growth_scale = data->bsphere.growth_scale;
        return &data->bsphere.RS_getSphere();
    }
    return 0;
}

FXPDLMissileSmokeTrail::FXPDLMissileSmokeTrail(int max_particles) : PDLSystem(sizeof(MissileSmokeParticle), max_particles)
{
    flags |= 0x300;
}

void FXPDLMissileSmokeTrail::RS_setPackedFormats()
{
    RS_SET_PACKED_FORMATS(PACKED_FORMAT(PACKED_S16, 13), PACKED_FORMAT(PACKED_S16, 9));
}

// The owner is gone: the effect stays until its last particle is over, but makes no new ones.
int FXPDLMissileSmokeTrail::RS_onOwnerGone()
{
    emit_count = 0;
    emit_rate_random = 0.0f;
    emit_rate = 0.0f;
    return 1;
}

// Before each effect of this kind after the first one: sets up the graphics chip again if the previous one was lit in another way.
void FXPDLMissileSmokeTrail::RS_preDrawUpdate()
{
    if (missile_smoke_light_scatter != light_scatter)
        RS_preDraw();
}

const Sphere *FXPDLExhaustPlasmaBlobs::RS_getDataBounds(float *growth_scale)
{
    if (data) {
        *growth_scale = data->bsphere.growth_scale;
        return &data->bsphere.RS_getSphere();
    }
    return 0;
}

FXPDLExhaustPlasmaBlobs::FXPDLExhaustPlasmaBlobs(int max_particles) : PDLSystem(sizeof(PlasmaBlob), max_particles)
{
    flags |= PDLSYS_CAN_BE_DELETED;
}

FXPDLExhaustPlasmaBlobs::~FXPDLExhaustPlasmaBlobs()
{
    PDLSystem::RS_leaveManager();
}

void FXPDLExhaustPlasmaBlobs::RS_setPackedFormats()
{
    RS_SET_PACKED_FORMATS(PACKED_FORMAT(PACKED_S8, 7), PACKED_FORMAT(PACKED_S16, 9));
}

// Sets up a new blob of plasma in the exhaust of an engine.
void FXPDLExhaustPlasmaBlobs::RS_emit(void *particle)
{
    PlasmaBlob *blob = static_cast<PlasmaBlob *>(particle);

    positions.RS_getRandomPoint(&blob->position);
    PSMTXMultVec(&blob->position, matrix, &blob->position);
    RS_storeShort(blob->life_time, life_time, 7);
    RS_colourLerp(&blob->color, &plasma_blob_color_a, &plasma_blob_color_b, RS_randFloat());
    blob->color.a = 100;
}

// Lets a blob of plasma of an exhaust fade for one frame. Returns whether it stays.
int FXPDLExhaustPlasmaBlobs::RS_updateParticle(void *particle, float seconds)
{
    PlasmaBlob *blob = (PlasmaBlob *)particle;
    float life_time = RS_loadShort(blob->life_time, 7);

    life_time -= seconds;
    if (life_time <= 0.0f)
        return 0;
    RS_storeShort(blob->life_time, life_time, 7);
    blob->color.a = (unsigned char)(blob->color.a - seconds * 120.0f);
    if (blob->color.a == 0)
        return 0;
    return 1;
}

// The owner is gone: the effect stays until its last particle is over, but makes no new ones.
int FXPDLExhaustPlasmaBlobs::RS_onOwnerGone()
{
    emit_count = 0;
    emit_rate_random = 0.0f;
    emit_rate = 0.0f;
    return 1;
}

extern "C" {

// Gets the pictures of smoke and loads the texture of a blob, for the smoke behind missiles and the blobs of an exhaust.
void RS_fxMissileSmokeInit()
{
    RS_memClear(&missile_smoke_pictures, sizeof(missile_smoke_pictures));
    PDLSmokeManager::RS_getFrames(&missile_smoke_pictures.smoke.textures, &missile_smoke_pictures.smoke.pixels,
                                  &missile_smoke_pictures.smoke.texture_count, &missile_smoke_pictures.smoke.frame_count);
    RS_textureInitFromFile(&missile_smoke_pictures.texture, 0, RS_packagesFindFile("SFXBlob", 0), 0, 0, 0.0f);
}

void RS_fxMissileSmokeFree()
{
    RS_textureCacheRemoveAllTextures();
    RS_memClear(&missile_smoke_pictures, sizeof(missile_smoke_pictures));
}

}
