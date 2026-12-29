// The classes PDLShockwaveManager and PDLShocksphereManager.

class type_info;
#pragma implementation "PDLShockwaveManager"
#pragma implementation "PDLShocksphereManager"

#include "characters/character.h"
#include "effects/effect.h"
#include "effects/fx.h"
#include "effects/marks.h"
#include "effects/shockwaves.h"
#include "globals.h"
#include "graphics/view.h"
#include "graphics_library.h"
#include "math_asm.h"
#include "models/model.h"
#include "objects/object.h"
#include "objects/object_table.h"
#include "particles/pdl_manager.h"
#include "shading/tev.h"
#include "vegetation/vegetation.h"
#include "weapons/laser.h"

// One corner: its place, the normal straight up, the color and the place in the texture.
#define RS_WRITE_CORNER(x, y, z, alpha, s, t) \
    RS_writePosition(x, y, z); \
    RS_writeNormal(0, 1, 0); \
    RS_writeColor(0, 0, 0, alpha); \
    RS_writeTexCoordFloat(s, t)

// Draws a flat shockwave: a square that is centred on it, in black, for the texture and the material to color. In its last second it fades.
void RS_flatShockwaveDraw(const Shockwave *wave)
{
    u8 alpha;

    if (wave->time_left > 1.0f)
        alpha = 255;
    else
        alpha = (u8)(wave->time_left * 255.0f);

    GXBegin(128, 0, 4);
    RS_WRITE_CORNER(wave->position.u.values[0] + wave->side.u.values[0] * wave->radius,
                    wave->position.u.values[1] + wave->side.u.values[1] * wave->radius, wave->position.u.values[2] + wave->side.u.values[2] * wave->radius, alpha, 0.0f, 0.0f);
    RS_WRITE_CORNER(wave->position.u.values[0] + wave->forward.u.values[0] * wave->radius,
                    wave->position.u.values[1] + wave->forward.u.values[1] * wave->radius, wave->position.u.values[2] + wave->forward.u.values[2] * wave->radius, alpha, 0.0f, 2.0f);
    RS_WRITE_CORNER(wave->position.u.values[0] - wave->side.u.values[0] * wave->radius,
                    wave->position.u.values[1] - wave->side.u.values[1] * wave->radius, wave->position.u.values[2] - wave->side.u.values[2] * wave->radius, alpha, 2.0f, 2.0f);
    RS_WRITE_CORNER(wave->position.u.values[0] - wave->forward.u.values[0] * wave->radius,
                    wave->position.u.values[1] - wave->forward.u.values[1] * wave->radius, wave->position.u.values[2] - wave->forward.u.values[2] * wave->radius, alpha, 2.0f, 0.0f);
}

// Draws the flat shockwaves.
void Shockwaves::RS_draw()
{
    ShockwaveGroup *group = groups;

    if (group) {
        float (*view_matrix)[4] = current_view->camera->view_matrix[0];

        RS_materialPrepareDraw(0);
        RS_lightsUseGlobal();
        RS_materialSetupDraw(&material, &material.color, 1, 0, 0, 0, 0.0f, 0);
        GXSetCurrentMtx(0);
        GXLoadPosMtxImm(view_matrix, 0);
        GXLoadNrmMtxImm(view_matrix, 0);
        GXClearVtxDesc();
        GXSetVtxDesc(9, 1);
        GXSetVtxDesc(10, 1);
        GXSetVtxDesc(11, 1);
        GXSetVtxDesc(13, 1);
        GXSetVtxAttrFmt(0, 9, 1, 4, 0);
        GXSetVtxAttrFmt(0, 10, 0, 1, 0);
        GXSetVtxAttrFmt(0, 11, 1, 5, 0);
        GXSetVtxAttrFmt(0, 13, 1, 4, 0);
        fn_7F639DA4(&texture.texture, 2, 2);
        fn_7F63A210(&texture.texture, render_state->texture_map);
        RS_gfxSetCullMode(0);

        do {
            for (int i = 0; i < SHOCKWAVES_IN_GROUP; i++) {
                const Shockwave *wave = &group->waves[i];

                if (wave->time_left != 0.0f)
                    RS_flatShockwaveDraw(wave);
            }
            group = group->next;
        } while (group);
    }

    if (groups) {
        fn_7F63965C(2, 0, 0, 0, 0, 0, 2);
        RS_gfxSetCullMode(2);
    }
}

// Makes the effect for shock waves, and loads their model. max_particles: how many there can be at once; 0: none.
void PDLShockwaveManager::RS_init(int max_particles)
{
    RS_memClear(&shockwave_globals, sizeof(shockwave_globals));
    if (max_particles) {
        int id = RS_pdlCreate<PDLShockwaveManager>(25, 31, max_particles);

        shockwave_globals.manager = dynamic_cast<PDLShockwaveManager *>(PDLManager::RS_getPtrById(id));
        shockwave_globals.model = RS_miniInstanceCreate("SFXShockWave", 0x800);
        RS_modelBundleStart();
        RS_modelBundleAddModel(shockwave_globals.model, 0);
        shockwave_globals.bundle = RS_modelBundleCreate(1, 0, 0.0f);
    }
}

// Moves a shock wave for one frame: it grows, changes its color, fades and turns. Returns 0 when it is gone.
int PDLShockwaveManager::RS_updateParticle(void *data, float seconds)
{
    ShockwaveParticle *wave = (ShockwaveParticle *)data;
    Curve *curve = &wave->growth;
    float growth = RS_curveStep(curve, seconds);

    if (curve->progress >= 1.0f)
        return 0;

    Vec3 start_size;
    Vec3 end_size;
    Vec3 size;

    RS_LOAD_SHORT_PAIR(start_size.u.values[0], start_size.u.values[1], wave->start_size);
    start_size.u.values[2] = 0.0f;
    RS_LOAD_SHORT_PAIR(end_size.u.values[0], end_size.u.values[1], wave->end_size);
    end_size.u.values[2] = 0.0f;
    RS_vec3Lerp(&size, &end_size, &start_size, growth);
    wave->size = size.u.values[0];
    wave->height = size.u.values[1];

    if (!wave->tints) {
        if (wave->tint_is_range)
            RS_colourLerp(&wave->color, &wave->tint_a, &wave->tint_b, growth);
        else
            wave->color.a = wave->tint_a.a;
    } else {
        float place = growth * 16.0f;
        float share = RS_remainder(place, 1.0f);

        RS_fxColorRowBlend(&wave->color, wave->tints, 16, 0, (int)place, share);
    }

    if (growth >= wave->fade_start)
        wave->color.a = (u8)(wave->color.a * RS_getFade(growth, wave->fade_start));

    if (wave->spin != 0.0f) {
        Transform transform;

        wave->RS_getTransform(transform);
        RS_mtxRotateLocalAxisDeg(&transform, 1, wave->spin * seconds);
        wave->RS_setTransform(transform);
    }
    wave->position.RS_addScaled(wave->velocity, seconds);
    return 1;
}

extern "C" {

// Draws a shock wave: its model, along its own axes and in its color.
void PDLShockwaveManager__RS_drawParticle(PDLShockwaveManager *, void *data)
{
    ShockwaveParticle *particle = (ShockwaveParticle *)data;
    Matrix34 matrix;

    particle->RS_getMatrix(matrix, particle->size, particle->height, particle->size);
    PSMTXConcat(matrix, current_view->camera->view_matrix[0], matrix);
    GXLoadPosMtxImm(matrix, 0);
    GXLoadNrmMtxImm(matrix, 0);
    RS_constantColorSet(0, &particle->color);

    const ModelDisplayList &display_list = shockwave_globals.bundle->parts[0].batch->display_list;

    RS_callDisplayList(display_list.commands, display_list.size);
}

}

// Starts a shock wave at an object.
void PDLShockwaveManager::RS_spawn(R3Object *owner, const EffectPlace *place, const FXPARAM_Shockwave3DO *params)
{
    if (!owner)
        return;

    ShockwaveParticle *wave = (ShockwaveParticle *)RS_newParticle();

    if (!wave)
        return;

    RS_setPackedFormats();
    wave->RS_setTransform(owner->transform);
    RS_curveStart(&wave->growth, 0.0f, 1.0f, RS_randRange(params->timeMin, params->timeMax), params->timeIntrPol ? CURVE_SQUARE : CURVE_SQRT, 0);
    RS_storeShort(wave->start_size.x, RS_randRange(params->startSizeMin, params->startSizeMax), 7);
    RS_storeShort(wave->end_size.x, RS_randRange(params->endSizeMin, params->endSizeMin), 7);

    float height = RS_randRange(params->startHeightMin, params->startHeightMax);

    if (height == 0.0f)
        wave->start_size.y = wave->start_size.x;
    else
        RS_storeShort(wave->start_size.y, height, 7);
    height = RS_randRange(params->endHeightMin, params->endHeightMax);
    if (height == 0.0f)
        wave->end_size.y = wave->end_size.x;
    else
        RS_storeShort(wave->end_size.y, height, 7);

    if (params->customTint) {
        wave->tint_is_range = params->tintIsRange;
        wave->tint_a = params->tintA;
        wave->tint_b = params->tintB;
        wave->color = wave->tint_a;
        wave->tints = 0;
    } else {
        wave->tints = default_shockwave_tints;
    }

    if (params->attach2Object) {
        wave->owner = owner->handle;
        wave->owner_offset[0] = wave->owner_offset[1] = wave->owner_offset[2] = 0;
    } else {
        wave->owner = -1;
    }
    wave->fade_start = params->timeAlphaFadeStart;
    wave->spin = RS_randRange(params->minSpinDeg, params->maxSpinDeg);
    if (current_game->frame & 1)
        wave->spin = -wave->spin;
    wave->velocity = params->dirAndSpeed;
    RS_updateParticle(wave, 0.0f);
    DCStoreRange(wave, particle_size);
}

// Makes the effect for shock spheres, and loads their model. max_particles: how many there can be at once; 0: none.
void PDLShocksphereManager::RS_init(int max_particles)
{
    RS_memClear(&shocksphere_globals, sizeof(shocksphere_globals));
    if (max_particles) {
        int id = RS_pdlCreate<PDLShocksphereManager>(26, 32, max_particles);

        shocksphere_globals.manager = dynamic_cast<PDLShocksphereManager *>(PDLManager::RS_getPtrById(id));
        shocksphere_globals.model = RS_miniInstanceCreate("SFXBlackHole", 0);
        RS_modelBundleStart();
        RS_modelBundleAddModel(shocksphere_globals.model, 0);
        shocksphere_globals.bundle = RS_modelBundleCreate(1, 0, 0.0f);

        RS_memClear(&shocksphere_globals.material, sizeof(Material));
        shocksphere_globals.material.kind = 2;
        shocksphere_globals.material.flags = 0x10000;
        shocksphere_globals.material.color.r = 255;
        shocksphere_globals.material.color.g = 255;
        shocksphere_globals.material.color.b = 255;
        shocksphere_globals.material.color.a = 255;
        RS_materialAddTexture(&shocksphere_globals.material, 0, 0, RS_fxTextureGet(0));
    }
}

// Moves a shock sphere for one frame: it grows, changes its color, fades and turns. Returns 0 when it is gone.
int PDLShocksphereManager::RS_updateParticle(void *data, float seconds)
{
    ShocksphereParticle *sphere = (ShocksphereParticle *)data;
    Curve *curve = &sphere->growth;
    float growth = RS_curveStep(curve, seconds);

    if (curve->progress >= 1.0f)
        return 0;

    if (!sphere->tints) {
        if (sphere->tint_is_range)
            RS_colourLerp(&sphere->color, &sphere->tint_a, &sphere->tint_b, growth);
        else
            sphere->color.a = sphere->tint_a.a;
    } else {
        float place = growth * 16.0f;
        float share = RS_remainder(place, 1.0f);

        RS_fxColorRowBlend(&sphere->color, sphere->tints, 16, 0, (int)place, share);
    }

    float fade_start = RS_loadByte(sphere->fade_start);

    if (growth >= fade_start)
        sphere->color.a = (u8)(sphere->color.a * RS_getFade(growth, fade_start));

    if (sphere->spin != 0.0f) {
        Transform transform;
        Vec3 spin_axis;

        RS_LOAD_PACKED_VECTOR(spin_axis, sphere->spin_axis);
        sphere->RS_getTransform(transform);
        RS_transformRotateAxisDeg(&transform, &spin_axis, sphere->spin * seconds);
        RS_transformStraighten(&transform);
        sphere->RS_setTransform(transform);
    }
    sphere->position.RS_addScaled(sphere->velocity, seconds);
    if (sphere->has_animated_texture) {
        sphere->texture += sphere->texture_speed * seconds;
        if (sphere->texture > 17.0f)
            sphere->texture = 8.0f;
    }
    return 1;
}

// Draws a shock sphere: its model along its own axes, as large as it is now, with its color and one of two materials. One that expands and retracts is the largest
// in the middle of its life.
void PDLShocksphereManager::RS_drawParticle(void *data, u8 **)
{
    ShocksphereParticle *sphere = (ShocksphereParticle *)data;
    Matrix34 matrix;
    Vec3 shape;

    float growth = sphere->growth.value;
    RS_vec3Lerp(&shape, &sphere->end_shape, &sphere->start_shape, sphere->expands_and_retracts && growth >= 0.5f ? 1.0f - growth : growth);
    sphere->RS_getMatrix(matrix, shape);
    PSMTXConcat(matrix, current_view->camera->view_matrix[0], matrix);
    GXLoadPosMtxImm(matrix, 0);
    GXLoadNrmMtxImm(matrix, 0);

    int material = sphere->has_animated_texture;

    if (material != unk_384) {
        if (material == 0) {
            RS_modelBundleSetupMaterial(shocksphere_globals.bundle, 0, &shocksphere_model_color, 0, 0, 0);
            unk_384 = material;
        } else if (material == 1) {
            RS_materialSetupDraw(&shocksphere_globals.material, &shocksphere_model_color, 0, 0, 0x1fff, 0, 0.0f, 0);
            RS_modelBundleSetupMaterial(shocksphere_globals.bundle, 0, 0, 0, 1, 0);
            unk_384 = material;
        }
    }
    RS_constantColorSet(0, &sphere->color);
    if (material == 1)
        fn_7F63A210(RS_fxTextureGet((u16)sphere->texture), render_state->texture_map);

    const ModelDisplayList &display_list = shocksphere_globals.bundle->parts[0].batch->display_list;

    RS_callDisplayList(display_list.commands, display_list.size);
}

static inline void RS_avoidZero(Vec3 &size)
{
    if (RS_abs(size.u.values[0]) == 0.0f)
        size.u.values[0] = 0.000001f;
    if (RS_abs(size.u.values[1]) == 0.0f)
        size.u.values[1] = 0.000001f;
    if (RS_abs(size.u.values[2]) == 0.0f)
        size.u.values[2] = 0.000001f;
}

// Starts a shock sphere: at an object, or at a place.
void PDLShocksphereManager::RS_spawn(R3Object *owner, const EffectPlace *place, const FXPARAM_Shocksphere *params)
{
    ShocksphereParticle *sphere = (ShocksphereParticle *)RS_newParticle();

    if (!sphere)
        return;

    Transform transform;

    if (owner) {
        transform = owner->transform;
    } else if (place->transform) {
        transform = *place->transform;
    } else if (place->message && place->message->hit) {
        Transform hit_transform; // BUG: nothing uses this one, so the place of the hit is lost;
                                 // the effect starts at transform

        RS_transformReset(&hit_transform);
        hit_transform.position = place->message->hit->position;
    } else {
        RS_transformReset(&transform);
    }

    if (params->alwaysUpright) {
        transform.rotation[0] = x_vector;
        transform.rotation[1] = y_vector;
        transform.rotation[2] = z_vector;
    }
    if (params->atBSphereCenter && owner) {
        const Sphere *bounds = owner->RS_getSphere();

        if (bounds)
            transform.position = bounds->center;
    }
    RS_transformMoveLocal(&transform, &params->pOffset);
    sphere->RS_setTransform(transform);

    sphere->expands_and_retracts = params->expandRetract;
    if (sphere->expands_and_retracts)
        RS_curveStart(&sphere->growth, 0.0f, 1.0f, RS_randRange(params->timeMin, params->timeMax), CURVE_HALF_SINE, 0);
    else
        RS_curveStart(&sphere->growth, 0.0f, 1.0f, RS_randRange(params->timeMin, params->timeMax), CURVE_SQRT, 0);
    RS_curveSetStartT(&sphere->growth, params->timeIntoScale);

    if (params->useObjectShape && owner) {
        BoundingBox box;
        Vec3 size;

        RS_modelInstanceGetBox(owner->model_handle, &box);
        size.RS_setDifference(box.maximum, box.minimum);
        sphere->start_shape.RS_setScaled(size, RS_randRange(params->startSizeMin, params->startSizeMax));
        sphere->end_shape.RS_setScaled(size, RS_randRange(params->endSizeMin, params->endSizeMax));
    } else {
        VecNormalize(&sphere->start_shape, &params->startShape);
        VecNormalize(&sphere->end_shape, &params->endShape);
        sphere->start_shape.RS_scale(RS_randRange(params->startSizeMin, params->startSizeMax));
        sphere->end_shape.RS_scale(RS_randRange(params->endSizeMin, params->endSizeMax));
    }

    RS_avoidZero(sphere->start_shape);
    RS_avoidZero(sphere->end_shape);

    if (params->customTint) {
        sphere->tint_is_range = params->tintIsRange;
        sphere->tint_a = params->tintA;
        sphere->tint_b = params->tintB;
        sphere->color = sphere->tint_a;
        sphere->tints = 0;
    } else {
        sphere->tints = default_shockwave_tints;
    }
    RS_storeByte(sphere->fade_start, params->timeAlphaFadeStart);

    Vec3 spin_axis;

    if (params->spinMajorAxisOnly) {
        if (sphere->end_shape.u.values[0] > sphere->end_shape.u.values[1] && sphere->end_shape.u.values[0] > sphere->end_shape.u.values[2])
            spin_axis = transform.rotation[0];
        else if (sphere->end_shape.u.values[1] > sphere->end_shape.u.values[0] && sphere->end_shape.u.values[1] > sphere->end_shape.u.values[2])
            spin_axis = transform.rotation[1];
        else
            spin_axis = transform.rotation[2];
    } else {
        RS_randDirection(&spin_axis);
    }
    RS_STORE_PACKED_VECTOR(sphere->spin_axis, spin_axis);
    sphere->spin = RS_randRange(params->minSpinDeg, params->maxSpinDeg);
    if (current_game->frame & 1)
        sphere->spin = -sphere->spin;

    // One that is much longer than wide does not spin.
    float smallest = sphere->end_shape.u.values[2] > sphere->end_shape.u.values[1] ? sphere->end_shape.u.values[1] : sphere->end_shape.u.values[2];
    smallest = smallest > sphere->end_shape.u.values[0] ? sphere->end_shape.u.values[0] : smallest;
    float largest = sphere->end_shape.u.values[2] < sphere->end_shape.u.values[1] ? sphere->end_shape.u.values[1] : sphere->end_shape.u.values[2];
    largest = largest < sphere->end_shape.u.values[0] ? sphere->end_shape.u.values[0] : largest;

    if (largest / smallest > 1.5f)
        sphere->spin = 0.0f;

    sphere->velocity = params->dirAndSpeed;
    if (!params->alternateTexture) {
        sphere->has_animated_texture = 0;
    } else {
        sphere->has_animated_texture = 1;
        sphere->texture = 8.0f;
        sphere->texture_speed = 80.0f;
    }
    RS_updateParticle(sphere, 0.0f);
    DCStoreRange(sphere, particle_size);
}

inline bool RS_loadTexture(Shockwaves *shockwaves)
{
    TextureFile *file = RS_textureFind("shockwave", 0);
    if (!file)
        return false;

    RS_textureInit(&shockwaves->texture, file, 1);

    RS_memClear(&shockwaves->material, sizeof(shockwaves->material));
    shockwaves->material.kind = 2;
    shockwaves->material.flags = 0x2010000;
    shockwaves->material.color.r = 240;
    shockwaves->material.color.g = 240;
    shockwaves->material.color.b = 240;
    shockwaves->material.color.a = 255;
    RS_materialAddTexture(&shockwaves->material, 0, 0, &shockwaves->texture.texture);
    return true;
}

extern "C" {

// Gets the flat shockwaves ready at the start of a level. There are none if their texture is not loaded.
void RS_fxFlatShockwavesInit()
{
    Shockwaves *shockwaves = new Shockwaves;
    flat_shockwaves = shockwaves;
    if (!RS_loadTexture(shockwaves))
        RS_fxFlatShockwavesFree();
}

// Removes all flat shockwaves at the end of a level and frees their memory.
void RS_fxFlatShockwavesFree()
{
    if (flat_shockwaves) {
        delete flat_shockwaves;
        flat_shockwaves = 0;
    }
}

// Lets the flat shockwaves grow, and removes the groups in which all are over.
void RS_flatShockwavesUpdate(float seconds)
{
    if (!flat_shockwaves)
        return;

    ShockwaveGroup **link = &flat_shockwaves->groups;

    ShockwaveGroup *group = *link;

    while (group) {
        int is_over = 1;

        for (int i = 0; i < SHOCKWAVES_IN_GROUP; i++) {
            Shockwave *wave = &group->waves[i];

            if (wave->time_left != 0.0f) {
                wave->time_left -= seconds;
                wave->radius += wave->growth * seconds;
                if (wave->time_left <= 0.0f)
                    wave->time_left = 0.0f;
                is_over = 0;
            }
        }

        if (is_over) {
            *link = group->next;
            delete group;
            group = *link;
        } else {
            link = &group->next;
            group = *link;
        }
    }
}

// Draws the flat shockwaves, if there can be any in this level.
void RS_flatShockwavesDraw()
{
    if (flat_shockwaves)
        flat_shockwaves->RS_draw();
}

}

PDLShockwaveManager::PDLShockwaveManager(int max_particles) : PDLSystem(116, max_particles)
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

PDLShockwaveManager::~PDLShockwaveManager()
{
    PDLSystem::RS_leaveManager();
}

void PDLShockwaveManager::RS_setPackedFormats()
{
    RS_SET_PACKED_FORMATS(PACKED_FORMAT(PACKED_S8, 7), PACKED_FORMAT(PACKED_U16, 7));
}

// Sets up the graphics chip for the model of shock waves.
void PDLShockwaveManager::RS_preDraw()
{
    RS_setPackedFormats();
    RS_modelBundleSetupDraw(shockwave_globals.bundle);
    RS_modelBundleSetupMaterial(shockwave_globals.bundle, 0, &shockwave_model_color, 0, 0, 0);
}

extern "C" {

void RS_fxSpawnShockwave3DO(R3Object *owner, const EffectPlace *place, const FXPARAM_Shockwave3DO *params)
{
    if (shockwave_globals.manager)
        shockwave_globals.manager->RS_spawn(owner, place, params);
}

// Lets a flock attack an object.
void RS_fxShockwavesInit(AIMOVEflock *flock, int is_added, int target)
{
    PDLShockwaveManager::RS_init((int)(OBJflock *)flock->object);
}

// Removes the shockwaves at the end of a level.
void RS_fxShockwavesFree()
{
    if (shockwave_globals.manager) {
        RS_modelBundleFree(shockwave_globals.bundle);
        RS_modelInstanceRemove((int)shockwave_globals.model);
        delete shockwave_globals.manager;
    }

    RS_memClear(&shockwave_globals, sizeof(shockwave_globals));
}

}

PDLShocksphereManager::PDLShocksphereManager(int max_particles) : PDLSystem(128, max_particles)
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

PDLShocksphereManager::~PDLShocksphereManager()
{
    PDLSystem::RS_leaveManager();
}

void PDLShocksphereManager::RS_setPackedFormats()
{
    RS_SET_PACKED_FORMATS(PACKED_FORMAT(PACKED_S8, 7), PACKED_FORMAT(PACKED_U16, 7));
}

// Sets up the graphics chip for the model of shock spheres.
void PDLShocksphereManager::RS_preDraw()
{
    RS_setPackedFormats();
    RS_modelBundleSetupDraw(shocksphere_globals.bundle);
    unk_384 = 2;
}

extern "C" {

// Lets a flock attack an object.
void RS_fxShockspheresInit(AIMOVEflock *flock, int is_added, int target)
{
    PDLShocksphereManager::RS_init((int)(OBJflock *)flock->object);
}

// Removes the shock spheres at the end of a level.
void RS_fxShockspheresFree()
{
    if (shocksphere_globals.manager) {
        RS_modelBundleFree(shocksphere_globals.bundle);
        RS_modelInstanceRemove((int)shocksphere_globals.model);
        delete shocksphere_globals.manager;
    }

    RS_memClear(&shocksphere_globals, sizeof(shocksphere_globals));
}

void RS_fxSpawnShocksphere(R3Object *owner, const EffectPlace *place, const FXPARAM_Shocksphere *params)
{
    if (shocksphere_globals.manager)
        shocksphere_globals.manager->RS_spawn(owner, place, params);
}

}
