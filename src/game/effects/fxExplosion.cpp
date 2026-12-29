// The classes PDLGlowManager, PDLImageGlowManager, PDLExploManager, FXPDLFireBurst, FXPDLFireSmoke and more.

class type_info;
#pragma implementation "PDLGlowManager"
#pragma implementation "PDLImageGlowManager"
#pragma implementation "PDLExploManager"
#pragma implementation "FXPDLFireBurst"
#pragma implementation "FXPDLFireSmoke"
#pragma implementation "_FXPDLFireSmoke"
#pragma implementation "FXPDLExploArray"
#pragma implementation "OBJflakExploHarvey"

#include "effects/effect.h"
#include "effects/effect_params.h"
#include "effects/explosion.h"
#include "effects/fx.h"
#include "effects/fx_events.h"
#include "effects/fx_settings.h"
#include "effects/impact.h"
#include "effects/placed_effects.h"
#include "globals.h"
#include "graphics/display_list.h"
#include "graphics/image.h"
#include "graphics/view.h"
#include "graphics_library.h"
#include "landscape/landscape.h"
#include "level_data/level_data.h"
#include "math_asm.h"
#include "models/model.h"
#include "objects/object.h"
#include "objects/object_table.h"
#include "particles/pdl_manager.h"
#include "physics/physics.h"
#include "player/player.h"
#include "scripts/script.h"
#include "shading/tev.h"
#include "shading/texture_priority.h"
#include "weapons/laser.h"

// Adds a glow.
void PDLGlowManager::RS_add(const GlowSettings *settings, unsigned char texture)
{
    GlowParticle *glow = (GlowParticle *)RS_newParticle();

    if (glow) {
        glow->position = *settings->position;
        glow->texture = texture;
        RS_storeShort(glow->delay, settings->delay, 7);
        RS_storeShort(glow->life_time, settings->life_time, 7);
        RS_storeShort(glow->size, settings->size, 6);
        RS_storeShort(glow->size_speed, settings->size_speed, 6);
        glow->alpha = 0x7fff;
        RS_storeShort(glow->alpha_speed, settings->alpha_speed, 6);
        if (settings->color == 3)
            glow->color = *settings->custom_color;
        else
            glow->color = glow_colors[settings->color];

        Vec2 turn; // sine and cosine

        turn.values[0] = RS_sinCos(&turn.values[1], RS_randFloatMax(3.1415927f) - 1.5707964f);
        RS_storeShortPair(glow->turn, turn.values[0], turn.values[1], 7);
        if (settings->velocity) {
            RS_STORE_PACKED_VECTOR(glow->velocity, *settings->velocity);
        } else {
            glow->velocity.x = glow->velocity.y = glow->velocity.z = 0;
        }
        glow->distance_fade = settings->distance_fade;
        glow->attached_to = settings->attached_to;
        DCStoreRange(glow, particle_size);
    }
}

// Moves a glow for one frame, by itself or with the effect that it belongs to. Returns whether it stays.
int PDLGlowManager::RS_updateParticle(void *particle, float seconds)
{
    GlowParticle *glow = (GlowParticle *)particle;
    float delay = RS_loadShort(glow->delay, 7);

    if (delay > 0.0f) {
        delay -= seconds;
        if (delay > 0.0f) {
            RS_storeShort(glow->delay, delay, 7);
            return 1;
        }
    }

    float life_time = RS_loadShort(glow->life_time, 7);
    life_time -= seconds;
    if (life_time <= 0.0f)
        return 0;
    RS_storeShort(glow->life_time, life_time, 7);

    if (glow->alpha_speed) {
        float alpha = RS_loadShort(glow->alpha, 7);
        float alpha_speed = RS_loadShort(glow->alpha_speed, 6);

        alpha -= alpha_speed * seconds;
        if (alpha <= 0.0f)
            return 0;
        RS_storeShort(glow->alpha, alpha, 7);
    }

    if (glow->size_speed) {
        float size = RS_loadShort(glow->size, 6);
        float size_speed = RS_loadShort(glow->size_speed, 6);

        size += size_speed * seconds;
        if (size <= 0.0f)
            return 0;
        RS_storeShort(glow->size, size, 6);
    }

    if (glow->attached_to != -1) {
        PDLSystem *system = PDLManager::RS_getPtrById(glow->attached_to);

        if (system)
            glow->position = system->transform.position;
        else
            glow->attached_to = -1;
    } else {
        Vec3 velocity;

        RS_LOAD_PACKED_VECTOR(velocity, glow->velocity);
        glow->position.RS_addScaled(velocity, seconds);
    }
    return 1;
}

// Draws a glow: a square that faces the camera, turned by the angle of the glow.
void PDLGlowManager::RS_drawParticle(void *particle, u8 **cursor)
{
    GlowParticle *glow = (GlowParticle *)particle;

    if (glow->delay)
        return;

    u8 alpha = (u8)RS_loadShort(glow->alpha, 7) << 2;

    if (glow->distance_fade > 0.0f) {
        u8 loss = (u8)(RS_vec3DistanceSquared(&glow->position, &pdl_views[pdl_view_number]->camera->draw_position) * glow->distance_fade);

        alpha = (u8)RS_clamp(alpha - loss, 0.0f, 255.0f);
    }

    const Matrix34 &facing = pdl_views[pdl_view_number]->camera->facing_matrix[0];
    float sine;
    float cosine;
    Vec3 corner_b;
    Vec3 corner_a;
    Vec3 right;
    Vec3 up;

    RS_LOAD_SHORT_PAIR(sine, cosine, glow->turn);
    RS_SET_FACING_AXES(right, up, facing, sine, cosine);

    float half_size = RS_loadShort(glow->size, 6);

    half_size *= 0.5f;
    RS_SET_CORNERS(corner_a, corner_b, right, up, half_size);

    DisplayListWriter writer(*cursor);

    if (glow->texture)
        writer.RS_setPixels(0, fx_textures.glows.pictures[glow->texture - 1].pixels);
    writer.RS_loadTransformRegister(XF_CLIP_DISABLE, 0);
    RS_WRITE_SQUARE(writer, glow->position, corner_a, corner_b, glow->color.r, glow->color.g, glow->color.b, alpha);
}

// Sets up the graphics chip for drawing glows: flat pictures with a color for each corner, which make what is behind them brighter. Their picture is set by the caller.
void PDLGlowManager::RS_drawAll()
{
    fog = RS_vfxFogGet(1);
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
    GXLoadPosMtxImm(current_view->camera->view_matrix[0], 0);
    GXSetCurrentMtx(0);
}

extern "C" {

// Adds an explosion that moves with an object if owner is one, and a glow with it if create_glow is set.
void RS_explosionAdd(PDLExploManager *manager, int owner, const Vec3 *position, float diameter, float diameter_add, float speed,
                 float speed_add, int rotation_min, int rotation_max, float delay, bool create_light, bool create_detail, bool create_glow,
                 int (*callback)(void *callback_data, const Vec3 *position, float size, float progress), void *callback_data)
{
    ExploParticle *explosion = (ExploParticle *)manager->RS_newParticle();

    if (explosion) {
        explosion->position = *position;
        explosion->whole_frame = 0;
        explosion->animation_speed = speed + RS_randFloatMax(speed_add);
        explosion->size = (diameter + RS_randFloatMax(diameter_add)) * 0.5f;
        RS_storeShort(explosion->angle.value, RS_randFloatMax(6.2831855f) - 3.1415927f, 7);
        RS_storeShort(explosion->angle.speed, RS_randSide(RS_toRadians(RS_randIntRange(rotation_min, rotation_max))), 7);
        explosion->frame = -delay;
        if (create_light)
            explosion->create_light = 1;
        else
            explosion->create_light = 0;
        explosion->owner = owner;

        Transform *transform = RS_handleGetTransform(owner);
        if (transform) {
            Matrix34 matrix;

            RS_mtxInverseNoScale(matrix, *Mtx43ToMtxScaled(transform, matrix));
            PSMTXMultVec(&explosion->owner_position, matrix, position);
            explosion->velocity = transform->velocity;
        } else {
            explosion->velocity.RS_set(0.0f, 0.0f, 0.0f);
        }
        explosion->create_detail = create_detail;
        explosion->detail_size = explosion->size;
        explosion->callback = callback;
        explosion->detail = -1;
        explosion->callback_data = callback_data;
        DCStoreRange(explosion, manager->particle_size);

        if (create_glow) {
            GlowSettings glow;

            glow.RS_reset();
            glow.RS_setStill(position, retrace_seconds * 3.0f, explosion->size * 3.0f, 0.0f, 0.0f);
            glow.delay = delay;
            RS_glowAdd(&glow);
        }
    }
}

}

// Makes a cluster of explosions, at an object or where something was hit. Each may have a light, a glow and detail.
void RS_particleMgrStartAttached(PDLExploManager *manager, R3Object *owner, const EffectPlace *place, const FXPARAM_EXPLO_CLUSTER *params)
{
    Matrix34 shape;
    Vec3 center;
    float radius_scale;
    const Sphere *sphere;

    VecNormalize(&center, &params->scatterShape);
    RS_mtxFromScaleXyz(shape, &center);
    radius_scale = 1.0f;

    if (params->useObjPos && owner) {
        RS_transformPoint(&owner->transform, &center, &params->pOffset);
        if (params->usePropertyName) {
            int part = RS_modelInstanceFindName(owner->model_handle, params->usePropertyName);

            if (part != -1) {
                int node = RS_modelNamedNode(owner->model_handle, part);

                if (node != -1) {
                    Matrix34 matrix;

                    PSMTXConcat(matrix, owner->matrix, *RS_modelInstanceGetNodeMatrix(owner->model_handle, node, 0));
                    PSMTXMultVec(&center, matrix, &params->pOffset);
                }
            }
        }
    } else if (params->useObjBSphere && owner && (sphere = owner->RS_getSphere())) {
        RS_transformDirection(&owner->transform, &center, &params->pOffset);
        center.RS_add(sphere->center);
        radius_scale = sphere->radius;
    } else if (params->useClsnP && place->message && place->message->hit) {
        center.RS_setSum(place->message->hit->position, params->pOffset);
    } else if (place->transform) {
        center.RS_setSum(place->transform->position, params->pOffset);
    }

    if (owner)
        RS_mtxMultUnscaleFirst(shape, owner->matrix, shape);

    int count = RS_randIntRange(params->minCount, params->maxCount);
    bool create_light = params->createLight;
    bool create_detail = params->createDetail;
    bool create_glow = params->createGlow;

    for (int i = 0; i < count; i++) {
        Vec3 position;
        float distance;

        if (i == 0 && params->firstAtCenter) {
            distance = radius_scale;
            fn_8003E8E0(&position, shape, &params->firstDisplace);
            position.RS_add(center);
        } else {
            RS_randDirection(&position);
            distance = RS_randIntRange(params->radiusMinMul, params->radiusMaxMul) * params->radius * radius_scale;
            position.RS_scale(distance);
            if (params->useUpperSphereHalfOnly && position.u.values[1] < 0.0f)
                position.u.values[1] = -position.u.values[1];
            fn_8003E8E0(&position, shape, &position);
            position.RS_add(center);
        }

        float size = params->size * RS_randIntRange(params->sizeMinMul, params->sizeMaxMul);
        if (params->sizeRadRelative)
            size *= distance;
        if (i == 0)
            size *= params->firstExtraScale;

        float animation_speed = params->animSpeed * RS_randIntRange(params->animSpeedMinMul, params->animSpeedMaxMul);
        float rotation = params->rotate * RS_randIntRange(params->rotateMinMul, params->rotateMaxMul);
        float rotation_speed = rotation * ((RS_randInt() & 1) == 0 ? -0.017453292f : 0.017453292f);
        float delay = params->rndDelay * RS_randIntRange(params->rndDelayMinMul, params->rndDelayMaxMul);
        ExploParticle *explosion;

        if (i == 0) {
            if (params->firstFrameOffset > 0.0f)
                delay = -params->firstFrameOffset;
            explosion = (ExploParticle *)manager->RS_newParticle();
        } else {
            explosion = (ExploParticle *)manager->RS_addParticle();
        }

        if (explosion) {
            explosion->position = position;
            explosion->whole_frame = 0;
            explosion->animation_speed = animation_speed * (1.0f / 39.0f);
            explosion->detail_size = size;
            explosion->size = size;
            RS_storeShort(explosion->angle.value, RS_randFloatMax(6.2831855f) - 3.1415927f, 7);
            RS_storeShort(explosion->angle.speed, rotation_speed, 7);
            explosion->frame = -delay;
            if (create_light)
                explosion->create_light = 1;
            else
                explosion->create_light = 0;
            explosion->create_detail = create_detail;
            if (params->pAttached && owner) {
                Matrix34 matrix;

                RS_mtxInverseNoScale(matrix, *Mtx43ToMtxScaled(&owner->transform, matrix));
                PSMTXMultVec(&explosion->owner_position, matrix, &position);
                explosion->velocity = owner->transform.velocity;
                explosion->owner = owner->handle;
            } else {
                explosion->owner = -1;
                explosion->velocity.RS_clear();
                explosion->owner_position.RS_clear();
            }
            explosion->detail = -1;
            explosion->callback = 0;
            explosion->callback_data = 0;
            DCStoreRange(explosion, manager->particle_size);

            if (create_glow) {
                GlowSettings glow;

                glow.RS_reset();
                glow.RS_setStill(&explosion->position, retrace_seconds * 3.0f, size * params->glowScale, 0.0f, 0.0f);
                glow.delay = delay < 0.0f ? 0.0f : delay;
                RS_glowAdd(&glow);
            }
            if (create_light)
                create_light = params->createLightEvery;
            if (create_detail)
                create_detail = params->createDetailEvery;
            if (create_glow)
                create_glow = params->createGlowEvery;
        }
    }
}

// Makes one or more explosions around a place, with a glow for each if they have one.
void PDLExploManager::RS_addL3DExplosions(R3Object *owner, const EffectPlace *place, const FXPARAM_L3DCustomExplo *params)
{
    Transform transform = *place->transform;
    int count = RS_randIntRange(params->numExplosMin, params->numExplosMax);

    for (int i = 0; i < count; i++) {
        Vec3 position;
        float distance = params->scatterDistance * RS_randIntRange(params->scatterDistMinMul, params->scatterDistMaxMul);

        if (params->scatter3d) {
            RS_randDirection(&position);
            position.RS_setAlong(transform.position, position, distance);
        } else {
            position.u.values[0] = RS_sinCos(&position.u.values[2], RS_randFloatAroundZero(3.1415927f));
            position.u.values[0] *= distance;
            position.u.values[1] = 0.0f;
            position.u.values[2] *= distance;
            RS_transformPoint(&transform, &position, &position);
        }

        ExploParticle *explosion = (ExploParticle *)RS_newParticle();
        if (explosion) {
            explosion->position = position;
            explosion->whole_frame = 0;
            explosion->animation_speed = params->animSpeed * RS_randIntRange(params->animSpeedMinMul, params->animSpeedMaxMul) * (1.0f / 39.0f);
            if (explosion->animation_speed < 0.000001f)
                explosion->animation_speed = 1.0f;
            explosion->size = params->size * RS_randIntRange(params->sizeMinMul, params->sizeMaxMul);
            explosion->size = RS_clamp(explosion->size, 0.001f, 1000.0f);
            RS_storeShort(explosion->angle.value, RS_randFloatMax(6.2831855f) - 3.1415927f, 7);
            RS_storeShort(explosion->angle.speed,
                          RS_randSide(RS_toRadians(params->spinSpeed * RS_randIntRange(params->spinSpeedMinMul, params->spinSpeedMaxMul))), 7);
            explosion->frame = 0.0f;
            explosion->create_light = params->createLight;
            if (owner) {
                Matrix34 matrix;

                Transform *owner_transform = &owner->transform;

                explosion->owner = owner->handle;
                RS_mtxInverseNoScale(matrix, *Mtx43ToMtxScaled(owner_transform, matrix));
                PSMTXMultVec(&explosion->owner_position, matrix, &position);
                explosion->velocity = owner_transform->velocity;
            } else {
                explosion->owner = -1;
                explosion->velocity.RS_set(0.0f, 0.0f, 0.0f);
            }
            explosion->create_detail = params->createDetail && count == 1;
            explosion->detail_size = explosion->size;
            explosion->detail = -1;
            explosion->callback = 0;
            explosion->callback_data = 0;
            DCStoreRange(explosion, particle_size);

            if (params->glowScaleFactor > 0.0f) {
                GlowSettings glow;

                glow.RS_reset();
                glow.RS_setStill(&position, retrace_seconds * 3.0f, explosion->size * params->glowScaleFactor, 0.0f, 0.0f);
                RS_glowAdd(&glow);
            }
        }
    }
}

// Moves an explosion for one frame: its animation, its angle, its place, its light and its detail. Returns whether it stays.
int PDLExploManager::RS_updateParticle(void *particle, float seconds)
{
    ExploParticle *explosion = (ExploParticle *)particle;

    if (explosion->frame < 0.0f) {
        explosion->frame += seconds;
        if (explosion->frame < 0.0f)
            return 1;
        explosion->frame = 0.0f;
    }

    if (explosion->create_detail) {
        explosion->detail = RS_fxSpawnExploStreak(&explosion->position, &fxparam_explo_streak, explosion->detail_size * 0.1f);
        explosion->create_detail = 0;
    }

    explosion->frame += seconds * explosion->animation_speed * 19.5f;
    explosion->whole_frame = fn_8003E6C4(explosion->frame);
    if (explosion->whole_frame > 38)
        return 0;

    if (explosion->angle.speed) {
        float angle;
        float speed;

        RS_LOAD_SHORT_PAIR(angle, speed, explosion->angle);
        angle += speed * seconds;
        angle = RS_wrapRadians(angle);
        RS_storeShort(explosion->angle.value, angle, 7);
    }

    if (explosion->owner != -1) {
        Transform *transform = RS_handleGetTransform(explosion->owner);

        if (transform) {
            Matrix34 matrix;

            Mtx43ToMtxScaled(transform, matrix);
            PSMTXMultVec(&explosion->position, matrix, &explosion->owner_position);
        } else {
            explosion->owner = -1;
            explosion->position.RS_addScaled(explosion->velocity, seconds);
        }
    } else {
        explosion->position.RS_addScaled(explosion->velocity, seconds);
    }

    if (explosion->detail != -1) {
        PDLSystem *detail = PDLManager::RS_getPtrById(explosion->detail);

        if (detail)
            detail->transform.position = explosion->position;
        else
            explosion->detail = -1;
    }

    if (explosion->create_light) {
        if (explosion->whole_frame >= 1 && explosion->whole_frame <= 16)
            RS_lightAddPoint(level_light_sets, 0, &explosion_light_colors[explosion->whole_frame - 1], &explosion->position, explosion->size * 2.2f, 255);
    }

    if (explosion->callback
        && !explosion->callback(explosion->callback_data, &explosion->position, explosion->size * 0.5f, explosion->frame * (1.0f / 39.0f)))
        explosion->callback = 0;
    return 1;
}

// Draws an explosion: a square that faces the camera, with a picture of its animation fading into the next one.
void PDLExploManager::RS_drawParticle(void *particle, u8 **cursor)
{
    ExploParticle *explosion = (ExploParticle *)particle;

    if (explosion->frame < 0.0f)
        return;

    const Matrix34 &facing = pdl_views[pdl_view_number]->camera->facing_matrix[0];
    Vec3 corner_b;
    Vec3 corner_a;
    Vec3 right;
    Vec3 up;
    float angle = RS_loadShort(explosion->angle.value, 7);
    float cosine;
    angle = RS_sinCos(&cosine, angle);
    float half_size = explosion->size * 0.5f;

    RS_SET_FACING_AXES(right, up, facing, cosine, angle);
    RS_SET_CORNERS(corner_a, corner_b, right, up, half_size);

    DisplayListWriter writer(*cursor);

    writer.RS_loadTransformRegister(XF_CLIP_DISABLE, 0);
    writer.RS_setPixels(0, fx_textures.explosion_pictures[explosion->whole_frame]);
    writer.RS_setPixels(1, fx_textures.explosion_pictures[explosion->whole_frame > 37 ? explosion->whole_frame : explosion->whole_frame + 1]);

    // How much of the first picture there is.
    u8 share = (u8)((1.0f - (explosion->frame - fn_8003E69C(explosion->frame))) * 255.0f);

    RS_WRITE_SQUARE(writer, explosion->position, corner_a, corner_b, share, share, share, share);
}

// Sets up the graphics chip for drawing explosions: two frames of their animation at once, one fading into the other.
void PDLExploManager::RS_preDraw()
{
    fog = RS_vfxFogGet(0);
    RS_shadingResetMaterial(shading_state);
    GXSetNumTevStages(2);
    fn_7F63B978(0, 0, 0, 4);
    fn_7F63B978(1, 0, 1, 4);
    setTevColor(0, 15, 8, 10, 15, 0, 0, 1, 0, 0);
    setTevColor(1, 8, 15, 10, 0, 0, 0, 1, 0, 0);
    setTevAlphaSwap(0, 7, 4, 5, 7, 0, 0, 1, 0, 0, 2);
    setTevAlphaSwap(1, 4, 7, 5, 0, 0, 0, 1, 0, 0, 2);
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
    GXLoadPosMtxImm(current_view->camera->view_matrix[0], 0);
    GXSetCurrentMtx(0);
    fn_7F63A210(&fx_textures.textures[0], 0);
    fn_7F63A210(&fx_textures.textures[1], 1);
}

FXPDLFireBurst::~FXPDLFireBurst()
{
    PDLSystem::RS_leaveManager();
}

// Gives a burst of fire its settings.
void FXPDLFireBurst::RS_init(const FXPARAM_FireBurst *params)
{
    if (params->pProtected)
        flags |= PDLSYS_FLAG_REALLY_DELETE_PROTECTED;

    positions.RS_setRadius(params->emitRadiusMin, params->emitRadiusMax);
    directions.RS_setAngles(params->emitAngleMin, params->emitAngleMax, params->emitAngleMin, params->emitAngleMax);
    directions.RS_setSpeed(params->emitSpeedMin, params->emitSpeedMax - params->emitSpeedMin);
    size.RS_set(params->emitSizeMin, params->emitSizeMax);
    size_grow.RS_set(params->sizeGrowMin, params->sizeGrowMax);
    frame_speed.RS_set(params->animTimeScaleMin, params->animTimeScaleMax);
    size_squish.RS_set(params->sizeSquishMin, params->sizeSquishMax);
    emit_outward_only = params->emitOutwardOnly;
    new_life_time_random = 0.0f;
    new_life_time = 0.0f;
    emit_count = params->numParticlesMin >= 0 ? RS_randIntRange(params->numParticlesMin, params->numParticlesMax) : -1;
    emit_rate = params->releasePerSecMin;
    emit_rate_random = params->releasePerSecMax - params->releasePerSecMin;
    emit_rate_decrease_decrease = 0.0f;
    emit_rate_decrease = 0.0f;
    rotation_min = params->rotMinDPS;
    rotation_max = params->rotMaxDPS;
    enable_tint = params->enableTint;

    if (enable_tint) {
        for (int i = 0; i < 16; i++)
            params->tint.RS_random(&tints[i]);
    }

    lod = &params->lod;
    gravity = 0.0f;

    if (params->lightRadius > 0.0f)
        RS_createLight(params->lightRadius, params->lightSetting);
}

// Sets up a new flame of a burst of fire.
void FXPDLFireBurst::RS_emit(void *particle_data)
{
    FireBurstParticle *particle = static_cast<FireBurstParticle *>(particle_data);
    short speed;

    positions.RS_getRandomPoint(&particle->position);
    particle->speed = directions.RS_getPackedRandomDirection(&particle->direction.x, &particle->direction.y, &particle->direction.z, &speed, matrix,
                                                             emit_outward_only ? &particle->position : 0);
    PSMTXMultVec(&particle->position, matrix, &particle->position);
    RS_storeShort(particle->angle.value, RS_randFloatMax(6.2831855f) - 3.1415927f, 7);
    RS_storeShort(particle->angle.speed, RS_randSign(RS_toRadians(RS_randIntRange(rotation_min,
            rotation_max))), 7);
    RS_storeShort(particle->size, size.RS_getRandom(), 7);
    particle->frame = 0;
    RS_storeShort(particle->frame_speed, frame_speed.RS_getRandom(), 7);
    RS_storeShort(particle->size_grow, size_grow.RS_getRandom(), 7);
    RS_storeShort(particle->size_squish, size_squish.RS_getRandom(), 7);
    particle->tint = enable_tint ? RS_randIntMax(15) : 0;
}

// Draws a flame of a burst of fire: a square that faces the camera, with a picture of the animation of explosions.
void FXPDLFireBurst::RS_drawParticle(void *data, u8 **cursor)
{
    FireBurstParticle *particle = (FireBurstParticle *)data;
    int frame = (int)RS_loadShort(particle->frame, 7);

    if (frame > 38)
        return;

    const Matrix34 &facing = pdl_views[pdl_view_number]->camera->facing_matrix[0];
    Vec3 corner_b;
    Vec3 corner_a;
    Vec3 right;
    Vec3 up;
    float half_size = RS_loadShort(particle->size, 7) * 0.5f;
    float angle = RS_loadShort(particle->angle.value, 7);
    float cosine;

    angle = RS_sinCos(&cosine, angle);

    float width = RS_loadShort(particle->size_squish, 7);

    RS_SET_SQUISHED_AXES(right, up, facing, cosine, angle, width);
    RS_SET_CORNERS(corner_a, corner_b, right, up, half_size);

    const Color *color = enable_tint ? &tints[particle->tint] : &fire_burst_color;
    float time = frame;
    u8 alpha = time >= 32.0f ? (u8)(255.0f - (time - 32.0f) * (7.0f / 255.0f)) : 255;
    DisplayListWriter writer(*cursor);

    writer.RS_setPixels(0, fx_textures.explosion_pictures[frame]);
    writer.RS_loadTransformRegister(XF_CLIP_DISABLE, 0);
    RS_WRITE_SQUARE(writer, particle->position, corner_a, corner_b, color->r, color->g, color->b, alpha);
}

// Sets up the graphics chip for drawing a burst of fire.
void FXPDLFireBurst::RS_preDraw()
{
    fog = RS_vfxFogGet(3);
    RS_shadingResetMaterial(shading_state);
    GXSetNumTevStages(1);
    fn_7F63B978(0, 0, 0, 4);
    setTevColor(0, 15, 8, 10, 15, 0, 0, 1, 0, 0);
    setTevAlphaSwap(0, 7, 4, 5, 7, 0, 0, 1, 0, 0, 2);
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
    GXLoadPosMtxImm(current_view->camera->view_matrix[0], 0);
    GXSetCurrentMtx(0);
    fn_7F63A210(&fx_textures.textures[0], 0);
}

// Allocates the particles of fire with smoke, and makes a second effect that draws the smoke of the same particles. Returns whether there was room.
int FXPDLFireSmoke::RS_allocateParticles()
{
    if (!PDLSystem::RS_allocateParticles())
        return 0;

    int id = RS_pdlCreate<_FXPDLFireSmoke>(14, 18, max_particles);
    _FXPDLFireSmoke *smoke = dynamic_cast<_FXPDLFireSmoke *>(PDLManager::RS_getPtrById(id));

    if (smoke) {
        PDLSystem::RS_setChild(smoke);
        smoke_effect = id;
    }
    flags &= ~PDLSYS_MAKES_OTHERS;
    return 1;
}

// Destructor of fire with smoke: removes its child too, if the effect with the handle in smoke_effect is still there.
FXPDLFireSmoke::~FXPDLFireSmoke()
{
    if (PDLManager::RS_getPtrById(smoke_effect))
        delete child;
    PDLSystem::RS_leaveManager();
}

// Gives fire with smoke its settings.
void FXPDLFireSmoke::RS_init(const FXPARAM_FIRE_SMOKE *params)
{
    if (params->pProtected)
        flags |= PDLSYS_FLAG_REALLY_DELETE_PROTECTED;

    positions.RS_setRadius(params->emitRadiusMin, params->emitRadiusMax);
    directions.RS_setAngles(params->emitAngleMin, params->emitAngleMax, params->emitAngleMin, params->emitAngleMax);
    directions.RS_setSpeed(params->emitSpeedMin, params->emitSpeedMax - params->emitSpeedMin);
    size.RS_set(params->emitSizeMin, params->emitSizeMax);
    size_grow.RS_set(params->fireSizeGrowMin, params->fireSizeGrowMax);
    frame_speed.RS_set(params->fireAnimTimeScaleMin, params->fireAnimTimeScaleMax);
    emit_outward_only = params->emitOutwardOnly;
    new_life_time_random = 0.0f;
    new_life_time = 0.0f;
    emit_count = params->numParticlesMin >= 0 ? RS_randIntRange(params->numParticlesMin, params->numParticlesMax) : -1;
    emit_rate = params->releasePerSecMin;
    emit_rate_random = params->releasePerSecMax - params->releasePerSecMin;
    emit_rate_decrease_decrease = 0.0f;
    emit_rate_decrease = 0.0f;
    first_frame = params->renderExploFirstFrame;
    transition_frame = params->renderExploTransitionFrame;
    last_frame = params->renderExploLastFrame;
    transition_scale = params->renderSmokeTransitionScale;
    size_squish_min = params->sizeSquishMin;
    size_squish_max = params->sizeSquishMax;
    rotation_min = params->rotMinDPS;
    rotation_max = params->rotMaxDPS;

    for (int i = 0; i < 16; i++) {
        params->fireTint.RS_random(&fire_tints[i]);
        params->smokeTintS.RS_random(&smoke_start_tints[i]);
        params->smokeTintE.RS_random(&smoke_end_tints[i]);
    }

    // The child draws the smoke of the same particles, so it needs both kinds of smoke tints.
    FXPDLFireSmoke *child = (FXPDLFireSmoke *)this->child;

    if (child)
        RS_memCopy(child->smoke_start_tints, smoke_start_tints, sizeof(smoke_start_tints) + sizeof(smoke_end_tints));

    if (params->lightRadius > 0.0f)
        RS_createLight(params->lightRadius, params->lightSetting);
}

// Sets up a new flame of a fire. It turns into smoke later.
void FXPDLFireSmoke::RS_emit(void *particle_data)
{
    FireSmokeParticle *particle = static_cast<FireSmokeParticle *>(particle_data);
    short speed;

    RS_bitsSet(drawn_particles, particle_index);
    positions.RS_getRandomPoint(&particle->position);
    particle->speed = directions.RS_getPackedRandomDirection(&particle->direction.x, &particle->direction.y, &particle->direction.z, &speed, matrix,
                                                             emit_outward_only ? &particle->position : 0);
    PSMTXMultVec(&particle->position, matrix, &particle->position);
    RS_storeShort(particle->angle.value, RS_randFloatMax(6.2831855f) - 3.1415927f, 7);
    RS_storeShort(particle->angle.speed, RS_randSign(RS_toRadians(RS_randIntRange(rotation_min,
            rotation_max))), 7);
    RS_storeShort(particle->size, size.RS_getRandom(), 7);
    RS_storeShort(particle->frame, first_frame, 7);
    RS_storeShort(particle->frame_speed, frame_speed.RS_getRandom(), 7);
    RS_storeShort(particle->size_grow, size_grow.RS_getRandom(), 7);
    particle->tint = RS_randIntMax(15);
    RS_storeShort(particle->size_squish, RS_randRange(size_squish_min, size_squish_max), 7);
    particle->state = FIRE_SMOKE_IS_FIRE;
}

// Moves a flame of a fire for one frame. While its animation ends it turns into smoke, which _FXPDLFireSmoke draws: that has no particles of its
// own, only a bit for each of those that it shows. Returns whether it stays.
int FXPDLFireSmoke::RS_updateParticle(void *data, float seconds)
{
    FireSmokeParticle *particle = (FireSmokeParticle *)data;
    Vec3 direction;

    RS_LOAD_PACKED_VECTOR(direction, particle->direction);
    particle->position.RS_addScaled(direction, particle->speed * seconds);

    float frame = RS_loadShort(particle->frame, 7);
    float frame_speed = RS_loadShort(particle->frame_speed, 7);
    float frames = seconds * 39.0f;
    frame += frame_speed * frames;
    RS_storeShort(particle->frame, frame, 7);

    float size = RS_loadShort(particle->size, 7);
    float size_grow = RS_loadShort(particle->size_grow, 7);
    size += size_grow * seconds;
    RS_storeShort(particle->size, size, 7);

    if (particle->angle.speed) {
        float angle;
        float speed;

        RS_LOAD_SHORT_PAIR(angle, speed, particle->angle);
        angle += speed * seconds;
        angle = RS_wrapRadians(angle);
        RS_storeShort(particle->angle.value, angle, 7);
    }

    if (particle->state == FIRE_SMOKE_IS_FIRE && frame >= transition_frame) {
        particle->state = FIRE_SMOKE_IS_BOTH;
        particle->smoke_frame = 0;
        size *= transition_scale;
        RS_storeShort(particle->smoke_size, size, 7);

        const FXPARAM_FIRE_SMOKE *params = (const FXPARAM_FIRE_SMOKE *)this->data;

        RS_storeShort(particle->smoke_frame_speed, RS_randRange(params->smokeAnimTimeScaleMin, params->smokeAnimTimeScaleMax), 7);
        RS_storeShort(particle->smoke_size_grow, RS_randRange(params->smokeSizeGrowMin, params->smokeSizeGrowMax), 7);
        particle->smoke_tint = RS_randIntMax(255);
        particle->smoke_color = 0;
        RS_storeShort(particle->smoke_color_speed, RS_randRange(params->smokeTintSpeedMin, params->smokeTintSpeedMax), 7);
        RS_storeShort(particle->smoke_alpha, RS_randIntRange(params->smokeAlphaMin, params->smokeAlphaMax) * (1.0f / 255.0f), 7);
        RS_storeShort(particle->smoke_alpha_decrease,
            RS_randRange(params->smokeAlphaFadeSpeedMin, params->smokeAlphaFadeSpeedMax) * (1.0f / 255.0f), 7);
        RS_bitsSet(child->used_particles, particle_index);
        child->particle_count++;
    }

    if (particle->state == FIRE_SMOKE_IS_BOTH && frame >= last_frame) {
        particle->state = FIRE_SMOKE_IS_SMOKE;
        drawn_particles->RS_clear(particle_index);

        const FXPARAM_FIRE_SMOKE *params = (const FXPARAM_FIRE_SMOKE *)this->data;

        direction.RS_scale(particle->speed);
        direction.RS_addScaled(y_vector, RS_randRange(params->smokeSizeAscendMin, params->smokeSizeAscendMax));
        particle->speed = RS_vec3Normalize(&direction);
        RS_STORE_PACKED_VECTOR(particle->direction, direction);
    }

    if (particle->state != FIRE_SMOKE_IS_FIRE) {
        float smoke_frame = RS_loadShort(particle->smoke_frame, 7);
        float smoke_frame_speed = RS_loadShort(particle->smoke_frame_speed, 7);
        smoke_frame += smoke_frame_speed * fx_textures.smoke.texture_count * seconds;
        RS_storeShort(particle->smoke_frame, smoke_frame, 7);

        float smoke_size = RS_loadShort(particle->smoke_size, 7);
        float smoke_size_grow = RS_loadShort(particle->smoke_size_grow, 7);
        smoke_size += smoke_size_grow * seconds;
        RS_storeShort(particle->smoke_size, smoke_size, 7);

        float color = RS_loadShort(particle->smoke_color, 7);
        float color_speed = RS_loadShort(particle->smoke_color_speed, 7);
        color += color_speed * seconds;
        if (color > 1.0f)
            color = 1.0f;
        RS_storeShort(particle->smoke_color, color, 7);

        bool is_over = false;
        float alpha_decrease = RS_loadShort(particle->smoke_alpha_decrease, 7);
        float alpha = RS_loadShort(particle->smoke_alpha, 7);
        alpha -= alpha_decrease * seconds;
        is_over |= alpha <= 0.0f;
        RS_storeShort(particle->smoke_alpha, alpha, 7);
        is_over |= smoke_frame >= fx_textures.smoke.texture_count;
        if (is_over) {
            drawn_particles->RS_clear(particle_index);
            child->used_particles->RS_clear(particle_index);
            child->particle_count--;
            return 0;
        }
    }
    return 1;
}

// Draws the fire of FXPDLFireSmoke: a square that faces the camera, with a picture of the animation of explosions.
void FXPDLFireSmoke::RS_drawParticle(void *data, u8 **cursor)
{
    FireSmokeParticle *particle = (FireSmokeParticle *)data;
    int frame = (int)RS_loadShort(particle->frame, 7);

    if (frame > 38)
        return;

    const Matrix34 &facing = pdl_views[pdl_view_number]->camera->facing_matrix[0];
    Vec3 corner_b;
    Vec3 corner_a;
    Vec3 right;
    Vec3 up;
    float half_size = RS_loadShort(particle->size, 7);
    const Color *color = &fire_tints[particle->tint];
    half_size *= 0.5f;

    float time = frame;
    u8 alpha = time >= 32.0f ? (u8)(255.0f - (time - 32.0f) * (7.0f / 255.0f)) : 255;
    float angle = RS_loadShort(particle->angle.value, 7);
    float cosine;

    angle = RS_sinCos(&cosine, angle);

    float width = RS_loadShort(particle->size_squish, 7);

    RS_SET_SQUISHED_AXES(right, up, facing, cosine, angle, width);
    RS_SET_CORNERS(corner_a, corner_b, right, up, half_size);

    DisplayListWriter writer(*cursor);

    writer.RS_setPixels(0, fx_textures.explosion_pictures[frame]);
    RS_WRITE_SQUARE(writer, particle->position, corner_a, corner_b, color->r, color->g, color->b, alpha);
}

// Sets up the graphics chip for drawing fire that has smoke.
void FXPDLFireSmoke::RS_preDraw()
{
    fog = RS_vfxFogGet(3);
    RS_shadingResetMaterial(shading_state);
    GXSetNumTevStages(1);
    fn_7F63B978(0, 0, 0, 4);
    setTevColor(0, 15, 8, 10, 15, 0, 0, 1, 0, 0);
    setTevAlphaSwap(0, 7, 4, 5, 7, 0, 0, 1, 0, 0, 2);
    GXSetNumTexGens(1);
    GXSetTexCoordGen2(0, 1, 4, 60, 0, 125);
    GXSetNumChans(1);
    fn_7F63965C(4, 0, 1, 1, 0, 0, 2);
    GXSetBlendMode(1, 4, 1, 0);
    GXSetZMode(1, 3, 0);
    GXSetZCompLoc(1);
    GXSetCullMode(0);
    GXClearVtxDesc();
    GXSetVtxDesc(9, 1);
    GXSetVtxDesc(11, 1);
    GXSetVtxDesc(13, 1);
    GXSetVtxAttrFmt(0, 9, 1, 4, 0);
    GXSetVtxAttrFmt(0, 11, 1, 5, 0);
    GXSetVtxAttrFmt(0, 13, 1, 0, 0);
    GXLoadPosMtxImm(current_view->camera->view_matrix[0], 0);
    GXSetCurrentMtx(0);
    fn_7F63A210(&fx_textures.textures[0], 0);
}

// Draws the smoke of an explosion: a square that faces the camera, with a picture of the animation of smoke. It fades when it covers too much
// of the view.
void _FXPDLFireSmoke::RS_drawParticle(void *data, u8 **cursor)
{
    FireSmokeParticle *particle = (FireSmokeParticle *)data;

    if (current_game->in_space)
        return;

    const Matrix34 &facing = pdl_views[pdl_view_number]->camera->facing_matrix[0];
    int frame = (int)RS_loadShort(particle->smoke_frame, 7);

    if (frame >= fx_textures.smoke.texture_count)
        return;

    Vec3 right;
    Vec3 up;
    Vec3 corner_b;
    Vec3 corner_a;
    Vec3 view_position;
    Vec3 diagonal;
    Color color;
    float color_share = RS_loadShort(particle->smoke_color, 7);

    RS_colourLerp(&color, &smoke_start_tints[particle->smoke_tint >> 4], &smoke_end_tints[particle->smoke_tint & 15], color_share);

    float angle = RS_loadShort(particle->angle.value, 7);
    float cosine;

    angle = RS_sinCos(&cosine, angle);

    float width = RS_loadShort(particle->size_squish, 7);

    RS_SET_SQUISHED_AXES(right, up, facing, cosine, angle, width);

    float size = RS_loadShort(particle->smoke_size, 7);

    RS_SET_CORNERS(corner_a, corner_b, right, up, size);

    float alpha = RS_loadShort(particle->smoke_alpha, 7);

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
            alpha = 0.0f;
        else
            alpha *= 1.0f - (coverage - 0.5f);
    }
    color.a = (u8)(alpha * 255.0f);
    if (!color.a)
        return;

    DisplayListWriter writer(*cursor);

    writer.RS_setPixels(0, fx_textures.smoke.pixels[frame]);
    writer.RS_loadTransformRegister(XF_CLIP_DISABLE, 0);
    RS_WRITE_LIT_SQUARE(writer, particle->position, 0, corner_a, corner_b, color.r, color.g, color.b, color.a);
}

// Sets up the graphics chip for drawing the smoke of fire, with the haze of the air.
void _FXPDLFireSmoke::RS_preDraw()
{
    StageCounters counters;

    fog = RS_vfxFogGet(2);
    RS_shadingResetMaterial(shading_state);
    setTevColor(0, 15, 15, 15, 10, 0, 0, 1, 0, 0);
    setTevAlpha(0, 7, 4, 5, 7, 0, 0, 1, 0, 0);
    GXSetTexCoordGen2(0, 1, 4, 60, 0, 125);
    fn_7F63B978(0, 0, 0, 5);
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
    RS_stageCountersClear(&counters);
    counters.tev_stage = 1;
    counters.tex_coord = 1;
    counters.texture_map = 1;
    RS_effectAddFogStages(&counters, 9, 1);
    RS_stageCountersApply(&counters);
    GXSetBlendMode(1, 4, 5, 0);
    GXSetZMode(1, 3, 0);
    GXSetZCompLoc(1);
    GXSetCullMode(0);
    GXSetClipMode(0);
    GXLoadPosMtxImm(current_view->camera->view_matrix[0], 0);
    GXSetCurrentMtx(0);
    fn_7F63A210(fx_textures.smoke.textures, 0);
}

// Loads the pictures of the animation of an explosion and those of glows, and makes the effects for the explosions and glows that other code adds. max_explosions 0:
// there are none of them, only the pictures of smoke.
void RS_fxTexturesLoad(const int *max_explosions)
{
    RS_memClear(&fx_textures, sizeof(fx_textures));
    fx_textures.is_loaded = 1;
    PDLSmokeManager::RS_getFrames(&fx_textures.smoke.textures, &fx_textures.smoke.pixels, &fx_textures.smoke.texture_count,
                                  &fx_textures.smoke.frame_count);

    if (*max_explosions > 0) {
        unsigned int size;

        fx_textures.file = RS_packagesFindFile("explo", &size);

        // The pictures of all frames lie behind each other.
        unsigned char *pixels = fx_textures.file->pixels;

        size = (size - 32) / 39;
        for (int i = 0; i < 39; i++) {
            fn_7F63999C(&fx_textures.textures[i], pixels, fx_textures.file->width, fx_textures.file->height, GX_TF_CMPR, 0, 0, 1);
            fn_7F639C30(&fx_textures.textures[i], 5, 1, 0.0f, fx_textures.file->mipmap_count - 1, 0.0f, 0, 0, 0);
            fx_textures.explosion_pictures[i] = pixels;
            pixels += size;
        }

        int id = RS_pdlCreate<PDLExploManager>(31, 37, *max_explosions);

        fx_textures.explosions.manager = dynamic_cast<PDLExploManager *>(PDLManager::RS_getPtrById(id));

        TextureFile *file = RS_packagesFindFile("SFXLightFlash", &size);

        RS_textureInitFromFile(&fx_textures.explosions.flash_texture, 0, file, 0, 0, 0.0f);
        id = RS_pdlCreate<PDLGlowManager>(33, 38, 64);
        fx_textures.glows.manager = dynamic_cast<PDLGlowManager *>(PDLManager::RS_getPtrById(id));

        file = RS_packagesFindFile("glows/glwBlue", &size);
        RS_textureInitFromFile(&fx_textures.glows.pictures[0].texture, 0, file, 0, 0, 0.0f);
        fx_textures.glows.pictures[0].pixels = file->pixels;
        id = RS_pdlCreate<PDLImageGlowManager>(32, 30, 32);
        fx_textures.glows.image_manager = dynamic_cast<PDLImageGlowManager *>(PDLManager::RS_getPtrById(id));
    }
}

// Ends the managers of explosions and glows and forgets their pictures. RS_fxTexturesLoad makes them.
void RS_fxTexturesFree()
{
    delete fx_textures.explosions.manager;
    delete fx_textures.glows.manager;
    delete fx_textures.glows.image_manager;
    RS_textureCacheRemoveAllTextures();
    RS_memClear(&fx_textures, sizeof(fx_textures));
}

// Several explosions around a place.
static inline void scatterExplosions(int owner, const Vec3 &position, float radius, const FXPARAM_EXPLO_AT_OBJ_CENTER *params)
{
    float diameter = radius * params->minDiameterScale;
    float diameter_add = radius * params->diameterRndAddScale;
    float scatter_min = radius * params->minScatterRadiusScale;
    float scatter_max = radius * params->maxScatterRadiusScale;
    int count = RS_randIntRange(params->minCount, params->maxCount);
    bool create_glow = params->createGlowSingle;

    for (int i = 0; i < count; i++) {
        Vec3 place;

        RS_randDirection(&place);
        place.RS_setAlong(position, place, RS_randRange(scatter_min, scatter_max));

        float speed = params->speedScale + RS_randFloatAroundZero(params->speedScale * 0.2f);

        if (speed < 0.5f)
            speed = 0.5f;
        RS_explosionAdd(fx_textures.explosions.manager, owner, &place, diameter, RS_randFloatMax(diameter_add), speed, 0.4f, params->rotMinDPS,
            params->rotMaxDPS, params->startDelay, params->createLight, params->createDetail, create_glow, 0, 0);
        create_glow = params->createGlowEvery;
    }
}

// Makes the explosions of an effect event: one where something was hit, or one or more in the middle of an object or at a place.
void RS_fxSpawnExplosions(R3Object *object, const EffectPlace &place, const void *params, int is_at_hit)
{
    Vec3 position;

    if (is_at_hit) {
        const FXPARAM_EXPLO_AT_CLSN_P *hit_params = (const FXPARAM_EXPLO_AT_CLSN_P *)params;

        if (place.message && place.message->hit)
            position = place.message->hit->position;
        else if (place.transform)
            position = place.transform->position;
        else if (object)
            position = object->transform.position;
        else
            return;
        RS_explosionAdd(fx_textures.explosions.manager, -1, &position, hit_params->diameter, hit_params->diameterRndAdd, hit_params->speedScale,
            hit_params->speedScaleRndAdd, hit_params->rotMinDPS, hit_params->rotMaxDPS, hit_params->startDelay, hit_params->createLight,
            hit_params->createDetail, hit_params->createGlowSingle, 0, 0);
    } else {
        const FXPARAM_EXPLO_AT_OBJ_CENTER *center_params = (const FXPARAM_EXPLO_AT_OBJ_CENTER *)params;
        int owner = -1;
        int has_offset = 1;
        float radius = 1.0f;

        Sphere sphere;

        if (object) {
            object->RS_calcSphere(&sphere);
            if (center_params->atBSphereCenter) {
                position = sphere.center;
            } else if (center_params->pLocName) {
                int part = RS_modelInstanceFindName(object->model_handle, center_params->pLocName);

                if (part < 0)
                    return;

                Matrix34 matrix;

                has_offset = 0;
                RS_modelInstanceGetPartMatrix(matrix, object->model_handle, object->matrix, part);
                PSMTXMultVec(&position, matrix, &center_params->pOffset);
            } else {
                position = object->transform.position;
            }
            radius = sphere.radius;
            // BUG: the explosions move with the object only if the settings do not say so
            if (!center_params->pAttached)
                owner = object->handle;
        } else if (place.transform) {
            position = place.transform->position;
        } else if (place.message && place.message->hit) {
            position = place.message->hit->position;
        } else {
            return;
        }

        if (has_offset)
            position.RS_add(center_params->pOffset);

        if (!center_params->minCount && !center_params->maxCount) {
            RS_explosionAdd(fx_textures.explosions.manager, owner, &position, radius * center_params->minDiameterScale,
                radius * center_params->diameterRndAddScale, center_params->speedScale, center_params->speedScaleRndAdd, center_params->rotMinDPS,
                center_params->rotMaxDPS, center_params->startDelay, center_params->createLight, center_params->createDetail,
                center_params->createGlowSingle, 0, 0);
        } else {
            scatterExplosions(owner, position, radius, center_params);
        }
    }
}

// Makes a burst of fire at a place, in a random direction. velocity: of what burns, or 0 if the fire moves with something itself. Returns the effect's
// handle, or -1.
int RS_fxSpawnFireBurstAt(const Vec3 *position, const FXPARAM_FireBurst *params, const Vec3 *velocity, float gravity)
{
    int priority = 15;

    if (params->pPrio)
        priority = params->pPrio;

    int id = RS_pdlCreate<FXPDLFireBurst>(priority, 15, params->sizeOfPool);
    FXPDLFireBurst *burst = dynamic_cast<FXPDLFireBurst *>(PDLManager::RS_getPtrById(id));

    if (burst) {
        Transform place;

        if (params->pPrio)
            burst->flags |= PDLSYS_HAS_PRIORITY;
        place.position = *position;
        RS_randDirection(&place.rotation[1]);
        place.rotation[0].RS_setPerpendicular(place.rotation[1]);
        RS_vec3Cross(&place.rotation[2], &place.rotation[0], &place.rotation[1]);
        if (velocity) {
            place.velocity = *velocity;
            place.speed = RS_vec3Length(&place.velocity);
        } else {
            place.velocity.RS_clear();
            place.speed = 0.0f;
            burst->RS_setMovedFromOutside(1);
        }
        burst->RS_setTransform(&place);
        burst->RS_init(params);
        if (current_game->has_gravity)
            burst->gravity = gravity;
        else
            burst->gravity = 0.0f;
        RS_pdlSetData(id, params);
    }
    return id;
}

// Makes a burst of fire at an object, where something was hit, or at a place. is_allocated: params is freed with the effect, or at once if there is no room for
// it. velocity: of the fire, or 0: then it moves as its settings say (emitterMoveDir), or with the object if they attach it. Returns the effect's handle, or -1.
int RS_fxSpawnFireBurst(R3Object *object, const EffectPlace *place, const FXPARAM_FireBurst *params, int is_allocated, const Vec3 *velocity,
                        float gravity)
{
    int priority;

    if (params->pPrio)
        priority = params->pPrio;
    else
        priority = 15;

    int id = RS_pdlCreate<FXPDLFireBurst>(priority, 15, params->sizeOfPool);
    FXPDLFireBurst *burst = dynamic_cast<FXPDLFireBurst *>(PDLManager::RS_getPtrById(id));

    if (burst) {
        Transform transform;

        if (params->pPrio)
            burst->flags |= PDLSYS_HAS_PRIORITY;
        if (is_allocated)
            burst->RS_setOwnData(params);
        if (object) {
            transform = object->transform;
        } else if (place->message && place->message->hit) {
            transform.position = place->message->hit->position;
            transform.rotation[1] = place->message->hit->normal_2;
            transform.rotation[0].RS_setPerpendicular(transform.rotation[1]);
            RS_vec3Cross(&transform.rotation[2], &transform.rotation[0], &transform.rotation[1]);
        } else if (place->transform) {
            transform = *place->transform;
            transform.velocity.RS_clear();
            transform.speed = 0.0f;
            transform.scale = 1.0f;
        }
        if (velocity) {
            transform.velocity = *velocity;
        } else {
            transform.position.RS_add(params->offsetVector);
            transform.velocity = params->emitterMoveDir;
        }
        transform.speed = RS_vec3Length(&transform.velocity);
        burst->RS_setTransform(&transform);
        burst->RS_init(params);
        if (current_game->has_gravity)
            burst->gravity = gravity;
        else
            burst->gravity = 0.0f;
        if (params->attached && !velocity) {
            if (object && params->pLocName) {
                int part = RS_modelInstanceFindName(object->model_handle, params->pLocName);

                burst->RS_attachToPart(place->owner, part, 0, 0, &params->pOffset, 0);
            } else {
                burst->RS_attachToPart(place->owner, -1, 0, 0, 0, 1);
            }
        } else if (!object && place->owner != -1 && is_allocated) {
            burst->RS_attachToObject(place->owner);
        }
        RS_pdlSetData(id, params);
    } else if (is_allocated) {
        RS_memFree((void *)params);
    }
    return id;
}

// Makes several bursts of fire that fly away from random places on an object.
void RS_fxSpawnFireBurstShape(R3Object *object, const EffectPlace *, const FXPARAM_FireBurstShape *params)
{
    const Transform *object_place = &object->transform;
    int box_count;
    int sphere_count;
    float total_volume;
    PlacedVolume *volumes = RS_fxModelVolumes(&box_count, &sphere_count, &total_volume, object_place, object->model_handle, 0.0f);

    if (!volumes)
        return;

    int volume_count = box_count + sphere_count;

    if (volume_count <= 0)
        return;

    int count = RS_randIntRange(params->numberOfBurstMin, params->numberOfBurstMax);
    Transform transform;
    EffectPlace burst_place((const Transform *)0);

    int group = -1;

    RS_transformReset(&transform);
    burst_place.transform = &transform;

    for (int i = 0; i < count; i++) {
        int index = RS_randIntMax(volume_count - 1);
        Vec3 direction;

        switch (volumes[index].kind) {
        case PLACED_BOX:
            direction.u.values[0] = RS_randRange(-1.0f, 1.0f);
            direction.u.values[1] = RS_randRange(-1.0f, 1.0f);
            direction.u.values[2] = RS_randRange(-1.0f, 1.0f);
            direction.u.parts.xy.pair = direction.u.parts.xy.pair * volumes[index].half_size.u.parts.xy.pair;
            direction.u.parts.z *= volumes[index].half_size.u.parts.z;
            RS_boxPlace(transform.position, volumes[index], direction);
            break;
        case PLACED_SPHERE:
            // BUG: the radius of the sphere is not used, so all bursts start within 1 of its center.
            RS_randDirection(&direction);
            transform.position.RS_setAlong(volumes[index].center, direction, RS_randFloat());
            break;
        }

        direction.RS_setDifference(transform.position, object_place->position);
        if (RS_vec3Normalize(&direction) > 0.000001f)
            RS_randDirectionNear(&direction, &direction, 60.0f);
        else
            RS_randDirection(&direction);
        direction.RS_scale(RS_randRange(params->emitterSpeedMin, params->emitterSpeedMax));

        const void *burst_params = params->burstParam1 ? (&params->burstParam1)[RS_randIntMax(3)] : params->burstParam4;
        float gravity = RS_randIntMax(100) > 19 ? params->emitterGravity : 0.0f;

        RS_fxSpawnFireBurst(0, &burst_place, (const FXPARAM_FireBurst *)RS_chooseSettings(burst_params, &group), 0, &direction, gravity);
    }
}

// Throws a ring of 12 to 16 bursts of fire up and outwards, from the place of the effect. UNUSED.
void RS_fxSpawnFireBurstRing(R3Object *object, const EffectPlace *place, const FXPARAM_FireBurst *params)
{
    Vec3 position;

    if (place->transform)
        position = place->transform->position;
    else if (object)
        position = object->transform.position;
    else if (place->message && place->message->hit)
        position = place->message->hit->position;
    else
        return;

    Vec3 velocity;

    velocity.RS_set(0.0f, 5.0f, 15.0f);
    RS_rotateAroundAxisDeg(velocity, velocity, y_vector, RS_randIntMax(10) * 4);

    int count = RS_randIntRange(12, 16);

    for (int i = 0; i < count; i++) {
        RS_fxSpawnFireBurstAt(&position, params, &velocity, 16.0f);
        RS_rotateAroundAxisDeg(velocity, velocity, y_vector, 360.0f / count);
    }
}

// Makes fire with smoke at an object, where something was hit, or at a place. is_allocated: params is freed with the effect, or at once if there is no room for
// it. points_up: whatever way the object turns. Returns the effect's handle, or -1.
int RS_fxSpawnFireSmoke(R3Object *object, const EffectPlace &place, const FXPARAM_FIRE_SMOKE *params, int is_allocated, int points_up)
{
    int priority;

    if (params->pPrio)
        priority = params->pPrio;
    else
        priority = 13;

    int id = RS_pdlCreate<FXPDLFireSmoke>(priority, 17, params->sizeOfPool);
    FXPDLFireSmoke *smoke = dynamic_cast<FXPDLFireSmoke *>(PDLManager::RS_getPtrById(id));

    if (smoke) {
        Transform transform;

        if (params->pPrio)
            smoke->flags |= PDLSYS_HAS_PRIORITY;
        if (is_allocated)
            smoke->RS_setOwnData(params);
        if (object) {
            transform = object->transform;
        } else if (place.message && place.message->hit) {
            transform.position = place.message->hit->position;
            transform.rotation[1] = place.message->hit->normal_2;
            transform.rotation[0].RS_setPerpendicular(transform.rotation[1]);
            RS_vec3Cross(&transform.rotation[2], &transform.rotation[0], &transform.rotation[1]);
        } else if (place.transform) {
            transform = *place.transform;
            transform.velocity.RS_clear();
            transform.speed = 0.0f;
            transform.scale = 1.0f;
        }
        transform.velocity.RS_clear();
        transform.speed = 0.0f;
        RS_transformMoveLocal(&transform, &params->pOffset);
        smoke->RS_setTransform(&transform);
        smoke->RS_init(params);
        if (object) {
            if (params->pLocName) {
                int part = RS_modelInstanceFindName(object->model_handle, params->pLocName);

                smoke->RS_attachToPart(place.owner, part, points_up, 0, &params->pOffset, 0);
            } else if (params->pAttached) {
                smoke->RS_attachToPart(place.owner, -1, 0, 0, 0, 1);
            }
        } else if (place.owner != -1 && is_allocated) {
            smoke->RS_attachToObject(place.owner);
        }
        RS_pdlSetData(id, params);
    } else if (is_allocated) {
        RS_memFree((void *)params);
    }
    return id;
}

// Makes fire with smoke, for something that burns and flies. rises: it goes up, not in a random direction. Returns the effect's handle, or -1.
int RS_fxSpawnFireSmokeAt(const Vec3 *position, const FXPARAM_FIRE_SMOKE *params, int rises)
{
    int priority = 13;

    if (params->pPrio)
        priority = params->pPrio;

    int id = RS_pdlCreate<FXPDLFireSmoke>(priority, 17, params->sizeOfPool);
    FXPDLFireSmoke *smoke = dynamic_cast<FXPDLFireSmoke *>(PDLManager::RS_getPtrById(id));

    if (smoke) {
        Transform place;

        if (params->pPrio)
            smoke->flags |= PDLSYS_HAS_PRIORITY;
        if (rises) {
            RS_transformReset(&place);
            RS_randDirectionNear(&place.rotation[1], &place.rotation[1], 10.0f);
        } else {
            RS_randDirection(&place.rotation[1]);
            place.rotation[0].RS_setPerpendicular(place.rotation[1]);
            RS_vec3Cross(&place.rotation[2], &place.rotation[0], &place.rotation[1]);
        }
        place.position = *position;
        RS_transformMoveLocal(&place, &params->pOffset);
        smoke->RS_setPlace(&place);
        smoke->RS_setMovedFromOutside(1);
        smoke->RS_init(params);
        RS_pdlSetData(id, params);
    }
    return id;
}

// Makes the fire with smoke of some settings larger and faster.
void RS_fireSmokeParamsScale(FXPARAM_FIRE_SMOKE *params, const float size, float speed)
{
    params->bsphere.radius *= size;
    params->bsphere.center.RS_scale(size);
    params->sizeOfPool = (int)(params->sizeOfPool * (1.0f / size));
    params->releasePerSecMin *= 1.0f / size;
    params->releasePerSecMax *= 1.0f / size;
    params->lightRadius *= size;
    params->emitRadiusMin *= size;
    params->emitRadiusMax *= size;
    params->emitSizeMin *= size;
    params->emitSizeMax *= size;
    params->fireSizeGrowMin *= size;
    params->fireSizeGrowMax *= size;
    params->smokeSizeGrowMin *= size;
    params->smokeSizeGrowMax *= size;
    params->emitSpeedMin *= speed;
    params->emitSpeedMax *= speed;
    params->fireAnimTimeScaleMin *= speed;
    params->fireAnimTimeScaleMax *= speed;
    params->smokeAnimTimeScaleMin *= speed;
    params->smokeAnimTimeScaleMax *= speed;
    params->smokeSizeAscendMin *= speed;
    params->smokeSizeAscendMax *= speed;
    params->smokeAlphaFadeSpeedMin *= speed;
    params->smokeAlphaFadeSpeedMax *= speed;
}

// Makes explosions one after the other at an object, where something was hit, or at a place, and the first of them at once. Returns the effect's handle, or -1.
int RS_fxSpawnExploArray(R3Object *object, const EffectPlace *place, const FXPARAM_EXPLO_ARRAY *params)
{
    int id = RS_pdlCreate<FXPDLExploArray>(15, 15, 32);
    FXPDLExploArray *array = dynamic_cast<FXPDLExploArray *>(PDLManager::RS_getPtrById(id));

    if (array) {
        Transform transform;

        if (object) {
            transform = object->transform;
        } else if (place->message && place->message->hit) {
            transform.position = place->message->hit->position;
            transform.rotation[1] = place->message->hit->normal_2;
            transform.rotation[0].RS_setPerpendicular(transform.rotation[1]);
            RS_vec3Cross(&transform.rotation[2], &transform.rotation[0], &transform.rotation[1]);
        } else if (place->transform) {
            transform = *place->transform;
            transform.velocity.RS_clear();
            transform.speed = 0.0f;
            transform.scale = 1.0f;
        }

        Matrix34 matrix;
        Vec3 offset;
        Vec3 velocity;

        RS_mtxInverseNoScale(matrix, *Mtx43ToMtxScaled(&transform, matrix));
        fn_8003E8E0(&offset, matrix, &params->pOffset);
        transform.position.RS_add(offset);
        fn_8003E8E0(&velocity, matrix, &params->emitterMoveDir);
        transform.velocity.RS_add(velocity);
        transform.speed = RS_vec3Length(&transform.velocity);
        array->RS_setTransform(&transform);
        array->emit_count = RS_randIntRange(params->numExplosMin, params->numExplosMax);
        array->emit_rate = params->releasePerSecMin;
        array->emit_rate_random = params->releasePerSecMax - params->releasePerSecMin;
        array->emit_rate_decrease_decrease = 0.0f;
        array->emit_rate_decrease = 0.0f;
        array->params = params;

        EffectPlace explosion_place(&array->transform);

        RS_fxSpawnExplosions(0, explosion_place, params->exploParam, 0);
        RS_pdlSetData(id, params);
    }
    return id;
}

// Adds a glow: at an object, at the place of the effect or where something was hit. At an object that was hit it is as large as the object.
void RS_fxSpawnGlow(R3Object *object, const EffectPlace *place, const FXPARAM_GLOW *params)
{
    float size = 1.0f;
    Sphere sphere;
    Vec3 position;

    if (object) {
        if (params->pAttached) {
            object->RS_calcSphere(&sphere);
            position = object->transform.position;
            size = sphere.radius * 2.0f;
        } else {
            position = object->transform.position;
        }
    } else if (place->transform) {
        position = place->transform->position;
    } else if (place->message && place->message->hit) {
        position = place->message->hit->position;
    } else {
        return;
    }
    position.RS_add(params->pOffset);
    size *= params->sizeScale;

    GlowSettings glow;

    glow.RS_reset();
    glow.position = &position;
    glow.life_time = params->lifeTime;
    glow.size = size;
    glow.size_speed = params->sizeSpeed;
    glow.alpha_speed = params->alphaSpeed;
    glow.velocity = &params->dirAndSpeed;
    glow.delay = params->delay;
    if (params->customColor)
        glow.RS_setCustomColor(&params->color);
    glow_globals.image_manager->RS_add(&glow, params->customColor == false);
}

// Starts the explosions of a place in the level data that is a ball: takes over its numbers.
int OBJflakExploHarvey::RS_initBall(const L3DflakBall *l3d_ball)
{
    this->l3d_ball = l3d_ball;
    l3d_box = 0;
    RS_transformReset(&RS_changeTransform());
    transform.position = l3d_ball->position;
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
    diameter.RS_set(l3d_ball->numbers.radius_low * 2.0f, l3d_ball->numbers.radius_high * 2.0f);
    unk_190.RS_set(l3d_ball->numbers.unk_10, l3d_ball->numbers.unk_14);
    animation_speed.RS_set(l3d_ball->numbers.speed_low / 19.5f, l3d_ball->numbers.speed_high / 19.5f);
    rotation_low = l3d_ball->numbers.rotation_low;
    rotation_high = l3d_ball->numbers.rotation_high;
    explosion_count = 1.0f;
    return 1;
}

// Starts the explosions of a place in the level data that is a box: takes over its numbers. The velocity in its transforms is half the
// size of the box.
int OBJflakExploHarvey::RS_initBox(const L3DflakBox *l3d_box)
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
    diameter.RS_set(l3d_box->numbers.radius_low * 2.0f, l3d_box->numbers.radius_high * 2.0f);
    unk_190.RS_set(l3d_box->numbers.unk_10, l3d_box->numbers.unk_14);
    animation_speed.RS_set(l3d_box->numbers.speed_low / 19.5f, l3d_box->numbers.speed_high / 19.5f);
    rotation_low = l3d_box->numbers.rotation_low;
    rotation_high = l3d_box->numbers.rotation_high;
    explosion_count = 1.0f;
    return 1;
}

// Whether the explosions of a place appear now: if the level data names a flag, that has to be set, and if it names a counter, that has to be at
// least the minimum there. Without either of them they always appear.
int OBJflakExploHarvey::RS_isConditionMet() const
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

// Each frame: makes the explosions of a place in the level data, a random number of them at random places in the ball or the box, but
// only while one of the players can see the place. Also sends the message of an explosion that has hit a craft.
void OBJflakExploHarvey::RS_update()
{
    if (!OBJflakExploHarvey::RS_isConditionMet())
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

    explosion_count += RS_randRange(rate_low, rate_high) * frame_seconds;
    if (explosion_count > 1.0f) {
        int count = fn_8003E69C(explosion_count);

        while (count-- > 0) {
            Vec3 position;
            const Transform &transform = RS_changeTransform();

            if (l3d_ball) {
                RS_randDirection(&position);
                position.RS_setAlong(transform.position, position, RS_randFloatMax(l3d_ball->radius));
            } else {
                position.u.values[0] = RS_randFloatAroundZero(transform.velocity.u.values[0]);
                position.u.values[1] = RS_randFloatAroundZero(transform.velocity.u.values[1]);
                position.u.values[2] = RS_randFloatAroundZero(transform.velocity.u.values[2]);
                RS_transformPoint(&transform, &position, &position);
            }

            float diameter = this->diameter.RS_getRandom();
            if (RS_fxIsSphereVisible(&position, diameter * 2.0f, 10000.0f)) {
                float rotation = RS_randSign(RS_randIntRange(rotation_low, rotation_high));
                float speed = animation_speed.RS_getRandom();
                if (fx_textures.explosions.manager)
                    RS_explosionAdd(fx_textures.explosions.manager, -1, &position, diameter, 0.0f, speed, 0.0f, (int)rotation, 0, 0.0f, true,
                        false, true, RS_flakExplosionCallback, this);
            }
        }
        explosion_count = RS_floatFraction(explosion_count);
    }
}

// While an explosion is there: hits the craft of a player that it touches. The nearer the craft is, the more damage it takes. The message is only
// sent in the next frame. Returns 0 then, so that it is not called again.
int OBJflakExploHarvey::RS_hitCraft(const Vec3 *position, float size, float progress)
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

// Makes the flak explosions when a level starts: goes through both kinds of entries for them in the level data.
void RS_flakExplosionsCreate(void)
{
    int handle;

    for (handle = RS_l3dFindByClass(L3D_CLASS_FLAK_202, 0); handle != 0xffff; handle = RS_l3dFindByClass(L3D_CLASS_FLAK_202, handle)) {
        L3Dobject *l3d_obj = RS_l3dFromHandle(handle);
        if (l3d_obj != 0)
            (new OBJflakExploHarvey(GRP_AI))->RS_initBall((L3DflakBall *)l3d_obj);
    }

    for (handle = RS_l3dFindByClass(L3D_CLASS_FLAK_203, 0); handle != 0xffff; handle = RS_l3dFindByClass(L3D_CLASS_FLAK_203, handle)) {
        L3Dobject *l3d_obj = RS_l3dFromHandle(handle);
        if (l3d_obj != 0)
            (new OBJflakExploHarvey(GRP_AI))->RS_initBox((L3DflakBox *)l3d_obj);
    }
}

// Gives one of the pictures that effects use. Too high a number gives the last one.
TextureObject *RS_fxTextureGet(int picture)
{
    if (picture > 24)
        picture = 24;
    return &fx_textures.textures[picture];
}

PDLGlowManager::PDLGlowManager(int max_particles) : PDLSystem(48, max_particles)
{
    flags |= 0x110c;
    emit_rate = 0.0f;
    emit_rate_random = 0.0f;
    emit_rate_decrease = 0.0f;
    emit_rate_decrease_decrease = 0.0f;
    new_life_time_random = 0.0f;
    new_life_time = 0.0f;
    emit_count = -1;
}

PDLGlowManager::~PDLGlowManager()
{
    PDLSystem::RS_leaveManager();
}

void PDLGlowManager::RS_setPackedFormats()
{
    RS_SET_PACKED_FORMATS(PACKED_FORMAT(PACKED_S16, 4), PACKED_FORMAT(PACKED_S16, 9));
}

// Sets up the graphics chip for drawing the usual glows.
void PDLGlowManager::RS_preDraw()
{
    RS_drawAll();
    fn_7F63A210(&fx_textures.explosions.flash_texture, 0);
}

PDLImageGlowManager::PDLImageGlowManager(int max_particles) : PDLGlowManager(max_particles)
{
}

PDLImageGlowManager::~PDLImageGlowManager()
{
    PDLSystem::RS_leaveManager();
}

// Sets up the graphics chip for drawing the glows that have a picture of their own.
void PDLImageGlowManager::RS_preDraw()
{
    PDLGlowManager::RS_drawAll();
    fn_7F63A210(&fx_textures.glows.pictures[0].texture, 0);
}

// Sets the graphics chip back to the usual settings.
void PDLExploManager::RS_postDraw()
{
    RS_materialRestoreState(0);
}

PDLExploManager::PDLExploManager(int max_particles) : PDLSystem(76, max_particles)
{
    flags |= 0x110c;
    emit_rate = 0.0f;
    emit_rate_random = 0.0f;
    emit_rate_decrease = 0.0f;
    emit_rate_decrease_decrease = 0.0f;
    new_life_time_random = 0.0f;
    new_life_time = 0.0f;
    emit_count = -1;
}

PDLExploManager::~PDLExploManager()
{
    PDLSystem::RS_leaveManager();
}

void PDLExploManager::RS_setPackedFormats()
{
    RS_SET_PACKED_FORMATS(PACKED_FORMAT(PACKED_S8, 7), PACKED_FORMAT(PACKED_S16, 9));
}

// Removes an explosion of PDLExploManager, and the effect with its detail, if the object that it moves with is the one that is gone now.
// PDLExploManager::RS_onObjectRemoved has it called for each explosion.
void RS_explosionRemoveWithOwner(void *particle)
{
    ExploParticle *explosion = (ExploParticle *)particle;

    if (explosion->owner == explosion_removed_owner) {
        if (explosion->detail != -1) {
            PDLManager::RS_remove(explosion->detail);
            explosion->detail = -1;
        }
        explosion_removing_manager->used_particles->RS_clear(explosion_removing_manager->particle_index);
        explosion_removing_manager->particle_count--;
    }
}

// An object is gone, so its explosions have to go as well.
void PDLExploManager::RS_onObjectRemoved(int handle)
{
    explosion_removed_owner = handle;
    explosion_removing_manager = this;
    PDLSystem::RS_forEachParticle(RS_explosionRemoveWithOwner);
}

const Sphere *FXPDLFireBurst::RS_getDataBounds(float *growth_scale)
{
    if (data) {
        *growth_scale = data->bsphere.growth_scale;
        return &data->bsphere.RS_getSphere();
    }
    return 0;
}

FXPDLFireBurst::FXPDLFireBurst(int max_particles) : PDLSystem(sizeof(FireBurstParticle), max_particles)
{
    flags |= PDLSYS_CAN_BE_DELETED;
}

void FXPDLFireBurst::RS_setPackedFormats()
{
    RS_SET_PACKED_FORMATS(PACKED_FORMAT(PACKED_S8, 7), PACKED_FORMAT(PACKED_S16, 9));
}

// The whole burst falls.
void FXPDLFireBurst::RS_startUpdate(float seconds)
{
    if (gravity > 0.0f) {
        transform.velocity.u.values[1] -= seconds * gravity;
        transform.speed = RS_vec3Length(&transform.velocity);
    }
}

// Moves a particle of a burst of fire for one frame. Returns whether it stays.
int FXPDLFireBurst::RS_updateParticle(void *data, float seconds)
{
    FireBurstParticle *particle = (FireBurstParticle *)data;
    float frame = RS_loadShort(particle->frame, 7);
    float frame_speed = RS_loadShort(particle->frame_speed, 7);

    float frames = seconds * 39.0f;
    frame += frame_speed * frames;
    if (frame >= 39.0f)
        return 0;
    RS_storeShort(particle->frame, frame, 7);

    Vec3 direction;
    RS_LOAD_PACKED_VECTOR(direction, particle->direction);
    particle->position.RS_addScaled(direction, particle->speed * seconds);

    float size = RS_loadShort(particle->size, 7);
    float size_grow = RS_loadShort(particle->size_grow, 7);
    size += size_grow * seconds;
    RS_storeShort(particle->size, size, 7);

    if (particle->angle.speed) {
        float angle;
        float speed;

        RS_LOAD_SHORT_PAIR(angle, speed, particle->angle);
        angle += speed * seconds;
        angle = RS_wrapRadians(angle);
        RS_storeShort(particle->angle.value, angle, 7);
    }
    return 1;
}

// Makes the light at the middle of FXPDLFireBurst: with the third palette, flickering, and it fades out in half a second.
void FXPDLFireBurst::RS_createLight(float radius, int)
{
    LightEffect light;
    light.RS_setColor(&transform.position, radius, 3);
    light.RS_setModulation(2, 30.0f, RS_randFloatMax(2.0f));
    light.RS_setTime(0.5f, 0.5f);
    light.RS_attachToEffect(id);
    light.RS_setColorSpeed(50.0f);
    RS_lightEffectStart(&light);
}

// The owner is gone: the effect stays until its last particle is over, but makes no new ones.
int FXPDLFireBurst::RS_onOwnerGone()
{
    emit_count = 0;
    emit_rate_random = 0.0f;
    emit_rate = 0.0f;
    return 1;
}

const Sphere *FXPDLFireSmoke::RS_getDataBounds(float *growth_scale)
{
    if (data) {
        *growth_scale = data->bsphere.growth_scale;
        return &data->bsphere.RS_getSphere();
    }
    return 0;
}

// Whether it has a second effect that draws the smoke.
int FXPDLFireSmoke::RS_isComplete()
{
    if (child)
        return 1;
    return 0;
}

// Allocates its particles like any effect does, not like FXPDLFireSmoke, its base class (FXPDLFireSmoke::RS_allocateParticles). Returns whether there
// was room.
int _FXPDLFireSmoke::RS_allocateParticles()
{
    return PDLSystem::RS_allocateParticles();
}

// Sets the graphics chip back to the usual settings.
void _FXPDLFireSmoke::RS_postDraw()
{
    RS_materialRestoreState(0);
}

int _FXPDLFireSmoke::RS_isComplete()
{
    return 1;
}

// Constructor of the fire with smoke that has particles of its own.
_FXPDLFireSmoke::_FXPDLFireSmoke(int max_particles) : FXPDLFireSmoke(max_particles, 1)
{
    flags |= 4;
}

// Destructor of the second kind of fire with smoke. It starts no other effect any more, so it may go.
_FXPDLFireSmoke::~_FXPDLFireSmoke()
{
    flags &= ~PDLSYS_MAKES_OTHERS;
    PDLSystem::RS_leaveManager();
}

FXPDLFireSmoke::FXPDLFireSmoke(int max_particles) : PDLSystem(sizeof(FireSmokeParticle), max_particles)
{
    smoke_effect = -1;
    flags |= 0x104;
}

// The other constructor of the effect for fire with smoke, for the class that comes from it.
FXPDLFireSmoke::FXPDLFireSmoke(int max_particles, int unk_r5) : PDLSystem(0, max_particles)
{
    smoke_effect = -1;
    flags |= 0x100;
}

// Makes the light at the middle of FXPDLFireSmoke: with the third palette, flickering, and it fades out in half a second.
void FXPDLFireSmoke::RS_createLight(float radius, int)
{
    LightEffect light;
    light.RS_setColor(&transform.position, radius, 3);
    light.RS_setModulation(2, 30.0f, RS_randFloatMax(2.0f));
    light.RS_setTime(0.5f, 0.5f);
    light.RS_attachToEffect(id);
    light.RS_setColorSpeed(30.0f);
    RS_lightEffectStart(&light);
}

void FXPDLFireSmoke::RS_setPackedFormats()
{
    RS_SET_PACKED_FORMATS(PACKED_FORMAT(PACKED_S8, 7), PACKED_FORMAT(PACKED_S16, 9));
}

// The owner is gone: the effect stays until its last particle is over, but makes no new ones.
int FXPDLFireSmoke::RS_onOwnerGone()
{
    emit_count = 0;
    emit_rate_random = 0.0f;
    emit_rate = 0.0f;
    return 1;
}

extern "C" {

// Removes all explosions.
void RS_fxExplosionsRemoveAll()
{
    fx_textures.explosions.manager->RS_removeAllParticles();
}

}

// Adds an explosion that turns slowly.
void RS_fxSpawnExplo(int owner, const Vec3 *position, float diameter, float diameter_add, float speed, float speed_add, float delay,
                     bool create_light, bool create_glow)
{
    RS_explosionAdd(fx_textures.explosions.manager, owner, position, diameter, diameter_add, speed, speed_add, 12, 20, delay, create_light, false,
                    create_glow, 0, 0);
}

// Adds an explosion with a glow or an effect for its detail if wanted. owner: the handle of the object that it moves with, or -1. The other
// numbers are those of RS_explosionAdd.
void RS_fxSpawnExploWithRotation(int owner, const Vec3 *position, float diameter, float diameter_add, float speed, float speed_add, int rotation_min,
    int rotation_max, float delay, bool create_light, bool create_glow, bool create_detail)
{
    RS_explosionAdd(fx_textures.explosions.manager, owner, position, diameter, diameter_add, speed, speed_add, rotation_min, rotation_max,
        delay, create_light, create_detail, create_glow, 0, 0);
}

// Adds a glow, with the usual texture.
void RS_glowAdd(const GlowSettings *settings)
{
    glow_globals.manager->RS_add(settings, 0);
}

// This effect only starts others and draws nothing itself.
void FXPDLExploArray::RS_drawParticle(void *particle, u8 **cursor)
{
}

const Sphere *FXPDLExploArray::RS_getDataBounds(float *growth_scale)
{
    if (data) {
        *growth_scale = data->bsphere.growth_scale;
        return &data->bsphere.RS_getSphere();
    }
    return 0;
}

// Constructor of the effect that makes explosions one after the other. It has no particles of its own: each of them only counts one explosion.
FXPDLExploArray::FXPDLExploArray(int max_particles) : PDLSystem(1, max_particles)
{
    flags |= PDLSYS_CAN_BE_DELETED;
}

FXPDLExploArray::~FXPDLExploArray()
{
    PDLSystem::RS_leaveManager();
}

// Makes one of the explosions, and a puff of smoke if the parameters want it.
void FXPDLExploArray::RS_emit(void *)
{
    EffectPlace place;
    place.RS_set(&transform, -1, 0, 0);
    RS_fxSpawnExplosions(0, place, this->params->exploParam, 0);

    const FXPARAM_EXPLO_ARRAY *params = this->params;
    if (params->smoke)
        RS_fxSpawnSmokePuff(&transform.position, params->smkDiameter, params->smkDiameterAdd, params->smkGrowth, params->smkAniSpd,
            params->smkAniSpdAdd, params->smkStartFrm, params->smkDelay, params->smkFadeOut, 2, params->smkColors, 0, 0);
}

// The place where the explosions appear falls.
void FXPDLExploArray::RS_startUpdate(float seconds)
{
    float gravity = params->emitterGravity;

    if (gravity > 0.0f) {
        transform.velocity.u.values[1] -= seconds * gravity;
        transform.speed = RS_vec3Length(&transform.velocity);
    }
}

// A particle never stays.
int FXPDLExploArray::RS_updateParticle(void *particle, float time)
{
    return 0;
}

FXPARAM_FireBurst *RS_fireBurstParamsCopy(const FXPARAM_FireBurst *params)
{
    FXPARAM_FireBurst *copy = (FXPARAM_FireBurst *)RS_memAlloc(sizeof(FXPARAM_FireBurst), 0);
    RS_memCopy(copy, params, sizeof(FXPARAM_FireBurst));
    return copy;
}

// Makes the fire of some settings larger and faster. A larger one gets fewer particles.
void RS_fireBurstParamsScale(FXPARAM_FireBurst *params, const float size, float speed)
{
    params->bsphere.radius *= size;
    params->bsphere.center.RS_scale(size);
    params->sizeOfPool = (int)(params->sizeOfPool * (1.0f / size));
    params->releasePerSecMin *= 1.0f / size;
    params->releasePerSecMax *= 1.0f / size;
    params->emitSizeMin *= size;
    params->emitSizeMax *= size;
    params->sizeGrowMin *= size;
    params->sizeGrowMax *= size;
    params->emitRadiusMin *= size;
    params->emitRadiusMax *= size;
    params->lightRadius *= size;
    params->emitSpeedMin *= speed;
    params->emitSpeedMax *= speed;
    params->animTimeScaleMin *= speed;
    params->animTimeScaleMax *= speed;
}

FXPARAM_FIRE_SMOKE *RS_fireSmokeParamsCopy(const FXPARAM_FIRE_SMOKE *params)
{
    FXPARAM_FIRE_SMOKE *copy = (FXPARAM_FIRE_SMOKE *)RS_memAlloc(sizeof(FXPARAM_FIRE_SMOKE), 0);
    RS_memCopy(copy, params, sizeof(FXPARAM_FIRE_SMOKE));
    return copy;
}

void RS_fxSpawnCustomExplo(R3Object *owner, const EffectPlace *place, const FXPARAM_L3DCustomExplo *params)
{
    if (fx_textures.explosions.manager)
        fx_textures.explosions.manager->RS_addL3DExplosions(owner, place, params);
}

void RS_fxAttachToObject(R3Object *owner, const EffectPlace &place, const FXPARAM_EXPLO_CLUSTER *params)
{
    if (fx_textures.explosions.manager)
        RS_particleMgrStartAttached(fx_textures.explosions.manager, owner, &place, params);
}

// What an explosion of a place calls each frame while it is there: whether it hits a craft.
int RS_flakExplosionCallback(void *callback_data, const Vec3 *position, float size, float progress)
{
    return ((OBJflakExploHarvey *)callback_data)->RS_hitCraft(position, size, progress);
}

// The sphere around all explosions of a place, not only while there are some. Returns that there is one.
int OBJflakExploHarvey::RS_calcSphere(Sphere *result)
{
    if (result)
        *result = bounds;
    return 1;
}

// The sphere around all explosions of a place.
const Sphere *OBJflakExploHarvey::RS_getSphere()
{
    return &bounds;
}

// Gives the transform that turns a ball or box of size 1 into the whole place. Returns that there is one.
int OBJflakExploHarvey::RS_calcBox(Transform *result)
{
    if (result)
        *result = place;
    return 1;
}

void OBJflakExploHarvey::RS_delete()
{
    delete this;
}
