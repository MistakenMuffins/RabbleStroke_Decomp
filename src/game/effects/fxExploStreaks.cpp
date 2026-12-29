// The class FXPDLExploStreak.

class type_info;
#pragma implementation "FXPDLExploStreak"

#include "effects/effect.h"
#include "effects/effect_params.h"
#include "globals.h"
#include "graphics/display_list.h"
#include "graphics/image.h"
#include "graphics/view.h"
#include "graphics_library.h"
#include "math_asm.h"
#include "models/model.h"
#include "objects/object_table.h"
#include "particles/pdl_manager.h"
#include "shading/tev.h"
#include "weapons/laser.h"

// Makes the second coordinate in the picture 256 times smaller.
static const float picture_matrix[2][4] = {{1.0f, 0.0f, 0.0f, 0.0f}, {0.0f, 1.0f / 256.0f, 0.0f, 0.0f}};

// Gives the streaks of an explosion their settings, all of them for a size of 1. scale: how big it is.
void FXPDLExploStreak::RS_init(const FXPARAM_ExploStreak *params, float scale)
{
    this->params = params;
    this->scale = scale;
    positions.RS_setRadius(params->emitRadiusMin * scale, params->emitRadiusMax * scale);
    directions.RS_setAngles(params->emitAngleMin, params->emitAngleMax, params->emitAngleMin, params->emitAngleMax);
    directions.RS_setSpeed(params->emitSpeedMin * scale, (params->emitSpeedMax - params->emitSpeedMin) * scale);
    size.RS_set(params->emitSizeMin * scale, params->emitSizeMax * scale);
    size_grow.RS_set(params->sizeGrowMin * scale, params->sizeGrowMax * scale);
    new_life_time = params->lifeTimeMin * scale;
    new_life_time_random = (params->lifeTimeMax - params->lifeTimeMin) * scale;
    emit_count = params->numParticlesMin >= 0 ? (int)(RS_randIntRange(params->numParticlesMin, params->numParticlesMax) * scale) : -1;
    emit_rate = params->releasePerSecMin * scale;
    emit_rate_random = (params->releasePerSecMax - params->releasePerSecMin) * scale;
    emit_rate_decrease_decrease = 0.0f;
    emit_rate_decrease = 0.0f;
    gravity = params->gravity * scale;
    scaled_bounds.radius = this->params->bsphere.radius * scale;
    scaled_bounds.center.RS_setScaled(this->params->bsphere.center, scale);
}

// Sets up a new streak of an explosion.
void FXPDLExploStreak::RS_emit(void *particle)
{
    ExploStreakParticle *streak = static_cast<ExploStreakParticle *>(particle);
    Vec3 position;
    Vec3 velocity;
    const ColorRange *tints = params->tints;

    positions.RS_getRandomPoint(&position);
    directions.RS_getRandomVelocity(&velocity, &position);
    RS_STORE_PACKED_VECTOR(streak->position, position);
    RS_STORE_PACKED_VECTOR(streak->velocity, velocity);
    RS_storeShort(streak->size, size.RS_getRandom(), 7);
    RS_storeShort(streak->size_grow, size_grow.RS_getRandom(), 7);
    streak->tint = RS_randIntMax(3);
    RS_storeShort(streak->life_time, life_time, 7);
    RS_storeShort(streak->color, RS_randFloatMax(params->colorIterateMaxOffset), 7);
    RS_storeShort(streak->color_speed, RS_randRange(params->colorIterateSpeedMin, params->colorIterateSpeedMax), 7);
    RS_storeShort(streak->alpha_decrease, RS_randRange(params->alphaDecreasePerSecMin, params->alphaDecreasePerSecMax), 6);

    int from = tints[streak->tint].from.a;
    int to = tints[streak->tint].to.a;
    RS_storeShort(streak->alpha, RS_randIntRange(to > from ? from : to, from < to ? to : from) * (1.0f / 255.0f), 7);
    streak->is_line = RS_randIntMax(100) < params->oddsForLines;
}

// Moves a streak of an explosion for one frame. Returns whether it stays.
int FXPDLExploStreak::RS_updateParticle(void *particle, float seconds)
{
    ExploStreakParticle *streak = (ExploStreakParticle *)particle;
    float life_time = RS_loadShort(streak->life_time, 7);

    life_time -= seconds;
    if (life_time <= 0.0f)
        return 0;
    RS_storeShort(streak->life_time, life_time, 7);

    Vec3 velocity;
    Vec3 position;

    RS_LOAD_PACKED_VECTOR(velocity, streak->velocity);
    velocity.RS_setBehind(velocity, z_vector, gravity * seconds);
    RS_STORE_PACKED_VECTOR(streak->velocity, velocity);
    RS_LOAD_PACKED_VECTOR(position, streak->position);
    position.RS_addScaled(velocity, seconds);
    RS_STORE_PACKED_VECTOR(streak->position, position);

    float size = RS_loadShort(streak->size, 7) + RS_loadShort(streak->size_grow, 7) * seconds;
    size = RS_clamp(size, 0.0f, 42.5f);
    if (size <= 0.0f)
        return 0;
    RS_storeShort(streak->size, size, 7);

    float color = RS_loadShort(streak->color, 7);
    float color_speed = RS_loadShort(streak->color_speed, 7);
    color += color_speed * seconds;
    if (color > 1.0f)
        color = 1.0f;
    RS_storeShort(streak->color, color, 7);

    float alpha = RS_loadShort(streak->alpha, 7);
    float alpha_decrease = RS_loadShort(streak->alpha_decrease, 6);
    float step = seconds * (1.0f / 255.0f);
    alpha -= alpha_decrease * step;
    if (alpha < 0.0f)
        return 0;
    RS_storeShort(streak->alpha, alpha, 7);
    return 1;
}

// Draws a streak of an explosion: a line along the way it flies, or a point.
void FXPDLExploStreak::RS_drawParticle(void *data, u8 **cursor)
{
    ExploStreakParticle *streak = (ExploStreakParticle *)data;
    const ColorRange *tints = params->tints;
    Color color;

    float place = RS_loadShort(streak->color, 7);

    RS_colourLerp(&color, &tints[streak->tint].from, &tints[streak->tint].to, place);
    color.a = (u8)(RS_loadShort(streak->alpha, 7) * 255.0f);

    float size = RS_loadShort(streak->size, 7);

    size *= view_details[pdl_view_number].scale;
    if (size == 0.0f)
        return;

    Vec3 position;

    RS_LOAD_PACKED_VECTOR(position, streak->position);
    PSMTXMultVec(&position, view_details[pdl_view_number].matrix, &position);
    if (!streak->is_line) {
        DisplayListWriter writer(*cursor);

        writer.RS_loadTransformRegister(XF_CLIP_DISABLE, 0);
        writer.RS_loadDrawRegister(BP_LINE_POINT_SIZE | (u8)(RS_min(size * view_details[pdl_view_number].scale, 6.0f) * 6.0f) << 8);
        writer.RS_begin(DISPLAY_LIST_POINTS, 1);
        RS_WRITE_VECTOR(writer, position);
        writer.RS_write(color.r, color.g, color.b, color.a);
        writer.RS_write((u8)0, (u8)0);
    } else {
        Vec3 velocity;
        Vec3 end;

        RS_LOAD_PACKED_VECTOR(velocity, streak->velocity);
        fn_8003E8E0(&velocity, view_details[pdl_view_number].matrix, &velocity);
        end.RS_setBehind(position, velocity, retrace_seconds * 4.0f);

        DisplayListWriter writer(*cursor);

        writer.RS_loadTransformRegister(XF_CLIP_DISABLE, 0);
        writer.RS_loadDrawRegister(BP_LINE_POINT_SIZE | (u8)(RS_min(size * view_details[pdl_view_number].scale, 6.0f) * 6.0f));
        writer.RS_begin(DISPLAY_LIST_LINES, 2);
        RS_WRITE_VECTOR(writer, position);
        writer.RS_write(color.r, color.g, color.b, color.a);
        writer.RS_write((u8)0, (u8)127);
        RS_WRITE_VECTOR(writer, end);
        writer.RS_write(color.r, color.g, color.b, color.a);
        writer.RS_write((u8)0, (u8)0);
    }
}

// Turns the streaks of an explosion towards the camera of a view, and works out how big they are from there.
void FXPDLExploStreak::RS_updateView(int view)
{
    Transform *transform = &this->transform;
    PDLViewDetail *detail = &view_details[view];
    ViewCamera *camera = RS_viewGet(view)->camera;

    detail->scale = RS_vec3DistanceSquared(&this->transform.position, &camera->draw_position) * camera->distance_factor_squared;
    detail->scale = RS_estimateSqrt(detail->scale);
    detail->scale = 1.0f - RS_clamp(detail->scale - 1.0f, 0.0f, 250.0f) * 0.004f;
    detail->scale = RS_clamp(detail->scale, 0.25f, 1.0f);

    const float (*facing)[4] = camera->facing_matrix[0];

    this->transform.rotation[0].u.values[0] = facing[0][0];
    this->transform.rotation[0].u.values[1] = facing[1][0];
    this->transform.rotation[0].u.values[2] = facing[2][0];
    this->transform.rotation[2].u.values[0] = facing[0][1];
    this->transform.rotation[2].u.values[1] = facing[1][1];
    this->transform.rotation[2].u.values[2] = facing[2][1];
    RS_vec3Cross(&transform->rotation[1], &transform->rotation[2], &transform->rotation[0]);
    Mtx43ToMtxScaled(transform, detail->matrix);
}

// Sets up the graphics chip for drawing the streaks of an explosion.
void FXPDLExploStreak::RS_preDraw()
{
    RS_shadingResetMaterial(shading_state);
    GXSetNumTevStages(1);
    fn_7F63B978(0, 0, 0, 4);
    setTevColor(0, 15, 8, 10, 15, 0, 0, 1, 0, 0);
    setTevAlpha(0, 7, 4, 5, 7, 0, 0, 1, 1, 0);
    GXSetNumTexGens(1);
    GXLoadTexMtxImm((float (*)[4])picture_matrix, 30, 1);
    GXSetTexCoordGen2(0, 1, 4, 30, 0, 125);
    GXSetBlendMode(1, 4, 1, 0);
    GXSetZMode(1, 3, 0);
    GXSetZCompLoc(1);
    GXSetCullMode(0);
    GXSetClipMode(0);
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
    GXEnableTexOffsets(0, 1, 1);
    fn_7F63A210(&explo_streak_texture, 0);
}

// Makes the streaks of an explosion, unless it is too small to be seen. The bigger it is, the more streaks it has. Returns the effect's handle, or -1.
int RS_fxSpawnExploStreak(const Vec3 *position, const FXPARAM_ExploStreak *params, float scale)
{
    if (scale <= 1.0f)
        return PDL_INVALID_ID;

    Sphere sphere;

    sphere.radius = params->bsphere.radius * scale;
    sphere.center = *position;
    if (sphere.radius > 0.0f && !RS_visibleWithinRange(&sphere, 0.0f))
        return PDL_INVALID_ID;

    int max_particles = (int)(params->sizeOfPool * scale);

    // At most 10 KB of them.
    if (max_particles * sizeof(ExploStreakParticle) > 10 * 1024)
        max_particles = 10 * 1024 / sizeof(ExploStreakParticle);

    int id = RS_pdlCreate<FXPDLExploStreak>(1, 16, max_particles);
    FXPDLExploStreak *streaks = dynamic_cast<FXPDLExploStreak *>(PDLManager::RS_getPtrById(id));

    if (streaks) {
        Transform place;

        RS_transformReset(&place);
        place.position = *position;
        streaks->RS_setPlace(&place);
        streaks->RS_init(params, scale);
        streaks->RS_setMovedFromOutside(1);
        RS_pdlSetData(id, params);
    }
    return id;
}

FXPDLExploStreak::FXPDLExploStreak(int max_particles) : PDLSystem(sizeof(ExploStreakParticle), max_particles)
{
    flags |= 0x500;
}

FXPDLExploStreak::~FXPDLExploStreak()
{
    PDLSystem::RS_leaveManager();
}

// Its data's sphere in its own size.
const Sphere *FXPDLExploStreak::RS_getDataBounds(float *growth_scale)
{
    *growth_scale = 1.0f;
    return &scaled_bounds;
}

void FXPDLExploStreak::RS_setPackedFormats()
{
    RS_SET_PACKED_FORMATS(PACKED_FORMAT(PACKED_S16, 6), PACKED_FORMAT(PACKED_S16, 9));
}

extern "C" {

// Loads the texture for the streaks of explosions.
void RS_fxExploStreaksInit()
{
    RS_memClear(&explo_streak_texture, sizeof(explo_streak_texture));
    RS_textureInitFromFile(&explo_streak_texture, 0, RS_packagesFindFile("SFXLightFlash", 0), 0, 0, 0.0f);
}

void RS_fxExploStreaksFree()
{
    RS_textureCacheRemoveAllTextures();
    RS_memClear(&explo_streak_texture, sizeof(explo_streak_texture));
}

}
