// The class FXPDLLeaves.

class type_info;
#pragma implementation "FXPDLLeaves"

#include "ai/homing.h"
#include "characters/character.h"
#include "effects/effect.h"
#include "effects/effect_params.h"
#include "effects/vfx_color.h"
#include "graphics/display_list.h"
#include "graphics/image.h"
#include "graphics/view.h"
#include "graphics_library.h"
#include "levels/level.h"
#include "math_asm.h"
#include "objects/object_table.h"
#include "particles/pdl_manager.h"
#include "shading/tev.h"
#include "shading/texture_priority.h"
#include "weapons/laser.h"

extern "C" {

// Sets up the leaves that fall from trees: their particle system, and their material, whose picture depends on the level.
void RS_leavesCreate(int max_particles)
{
    RS_memClear(&leaf_globals, sizeof(leaf_globals));
    if (!max_particles)
        return;

    int id = RS_pdlCreate<FXPDLLeaves>(23, 28, max_particles);
    leaf_globals.leaves = dynamic_cast<FXPDLLeaves *>(PDLManager::RS_getPtrById(id));

    TextureFile *file;
    int part;

    switch (RS_fxGetLevel(&part)) {
    // These three levels have palms.
    case 30:
    case 52:
    case 57:
        file = RS_packagesFindFile("SFXTreeLeafPalm", 0);
        break;
    default:
        file = RS_packagesFindFile("SFXTreeLeaf", 0);
        break;
    }
    RS_textureInitFromFile(&leaf_globals.texture, 0, file, 0, 0, 0.0f);

    Material *material = &leaf_globals.material;

    RS_memClear(material, sizeof(*material));
    material->kind = 2;
    material->flags = 0x1000b;
    material->color.r = 255;
    material->color.g = 255;
    material->color.b = 255;
    material->color.a = 255;
    RS_materialAddTexture(material, 0, 0, &leaf_globals.texture);
    RS_materialAddTexture(material, 2, 0, &leaf_globals.texture);
}

}

// Draws a leaf: a flat square along two of the leaf's own axes. It fades at the end of its life.
void FXPDLLeaves::RS_drawParticle(void *particle, u8 **cursor)
{
    static const Vec3 corners[4] = {VEC3(-0.25f, -0.5f, 0.0f), VEC3(0.25f, -0.5f, 0.0f), VEC3(0.25f, 0.5f, 0.0f), VEC3(-0.25f, 0.5f, 0.0f)};
    LeafParticle *leaf = (LeafParticle *)particle;
    Matrix34 matrix;

    leaf->RS_getMatrix(matrix);

    Vec3 places[4];

    for (int i = 0; i < 4; i++)
        PSMTXMultVec(&places[i], matrix, &corners[i]);

    float life_time = RS_loadShort(leaf->life_time, 7);
    float alpha = RS_loadShort(leaf->alpha.value, 7);
    DisplayListWriter writer(*cursor);
    Color color;

    color.r = leaf->color.r;
    color.g = leaf->color.g;
    color.b = leaf->color.b;
    float strength = leaf->color.a * alpha;

    // Weaker at the end of its life.
    u8 faded = life_time <= leaf->params->fadeOutWhenLifeBelow ? (u8)(strength * (life_time / leaf->params->fadeOutWhenLifeBelow))
                                                                       : (u8)strength;

    color.a = faded;
    writer.RS_setConstantColor(0, color);
    writer.RS_begin(DISPLAY_LIST_QUADS, 4);
    RS_WRITE_VECTOR(writer, places[0]);
    writer.RS_write((u8)0, (u8)0);
    RS_WRITE_VECTOR(writer, places[1]);
    writer.RS_write((u8)1, (u8)0);
    RS_WRITE_VECTOR(writer, places[2]);
    writer.RS_write((u8)1, (u8)1);
    RS_WRITE_VECTOR(writer, places[3]);
    writer.RS_write((u8)0, (u8)1);
}

// Moves a falling leaf for one frame. It slides to where it leans, slows down, spins and fades. Returns 0 when it is gone.
int FXPDLLeaves::RS_updateParticle(void *data, float seconds)
{
    LeafParticle *leaf = (LeafParticle *)data;
    const FXPARAM_TreeLeaf *params = leaf->params;
    float life_time = RS_loadShort(leaf->life_time, 7) - seconds;

    if (life_time <= 0.0f)
        return 0;
    RS_storeShort(leaf->life_time, life_time, 7);

    float alpha;
    float alpha_decrease;

    RS_LOAD_SHORT_PAIR(alpha, alpha_decrease, leaf->alpha);
    alpha -= alpha_decrease * seconds;
    if (alpha <= 0.0f)
        return 0;
    RS_storeShort(leaf->alpha.value, alpha, 7);

    Transform transform;
    Vec3 way;

    leaf->RS_getTransform(transform);
    RS_LOAD_PACKED_VECTOR(way, leaf->direction);

    float dot = RS_abs(way.RS_dot(transform.rotation[2]));

    way.RS_scale(leaf->speed);
    leaf->position.RS_addScaled(way, seconds);
    if (leaf->position.u.values[1] + 2.0f < RS_landscapeGetLowestHeight())
        return 0;

    Vec3 slide;

    slide.RS_setScaled(transform.rotation[2], 1.0f - dot);
    slide.u.values[1] = 0.0f;
    way.RS_addScaled(slide, params->slide * RS_randIntRange(params->slideMinMul, params->slideMaxMul) * seconds);
    way.u.values[1] -= leaf->params->gravity * (1.0f - RS_abs(transform.rotation[2].u.values[1])) * seconds;
    leaf->speed = RS_vec3Normalize(&way);
    RS_STORE_PACKED_VECTOR(leaf->direction, way);

    float decay = params->speedDecay * RS_randIntRange(params->speedDecayMinMul, params->speedDecayMaxMul);
    float speed_min = params->speedMin * RS_randIntRange(params->speedMinMinMul, params->speedMinMaxMul);

    float decay_scale;

    if (params->speedDecayDot)
        decay_scale = dot * params->speedDecayDotScale * RS_randIntRange(params->speedDecayDotScaleMinMul, params->speedDecayDotScaleMaxMul);
    else
        decay_scale = 1.0f;
    decay *= decay_scale;
    leaf->speed -= decay * seconds;
    if (leaf->speed < speed_min)
        leaf->speed = speed_min;

    Vec3 spin_axis;

    RS_LOAD_PACKED_VECTOR(spin_axis, leaf->spin_axis);

    float spin_speed = RS_loadShort(leaf->spin_speed, 7);

    spin_speed *= 57.29578f;
    if (params->spinBySpeed)
        spin_speed = RS_clamp(leaf->speed * params->spinBySpeedScale, params->spinSpeed * params->spinSpeedMinMul,
                              params->spinSpeed * params->spinSpeedMaxMul);
    RS_transformRotateAxisDeg(&transform, &spin_axis, spin_speed * seconds);
    RS_transformStraighten(&transform);
    leaf->RS_setAxes(transform);
    if (dot > 0.996f) {
        spin_axis.u.values[0] = RS_sinCos(&spin_axis.u.values[2], RS_randRange(-3.1415927f, 3.1415927f));
        RS_transformDirection(&transform, &spin_axis, &spin_axis);
        RS_vec3Normalize(&spin_axis);
        RS_STORE_PACKED_VECTOR(leaf->spin_axis, spin_axis);
        spin_speed += seconds * 10.0f;
    }
    spin_speed *= 0.017453292f;
    RS_storeShort(leaf->spin_speed, spin_speed, 7);
    return 1;
}

// Turns a direction by an angle around an axis across it, and by the same one around the axis across both.
inline void tilt(Vec3 *result, const Vec3 *direction, float angle)
{
    if (angle > 0.0f) {
        Vec3 axis_a;
        Vec3 axis_b;
        Quaternion turn_a;
        Quaternion turn_b;

        RS_vec3Perpendicular(&axis_a, direction);
        RS_vec3CrossNormalized(&axis_b, &axis_a, direction);
        RS_quatFromUnitAxisDeg(&turn_a, &axis_a, angle);
        RS_quatFromUnitAxisDeg(&turn_b, &axis_b, angle);
        RS_quatMult(&turn_a, &turn_a, &turn_b);
        RS_vec3RotateByQuat(result, direction, &turn_a);
    } else {
        *result = *direction;
    }
}

// A leaf flies away from a tree, if there is room for one more. owner: the place of what passes the tree.
void FXPDLLeaves::RS_spawn(const Vec3 *position, const Transform *owner, const FXPARAM_TreeLeaf *params)
{
    LeafParticle *leaf = (LeafParticle *)RS_newParticle();

    if (!leaf)
        return;

    Transform transform;

    leaf->params = params;
    transform.position = *position;
    RS_randDirection(&transform.rotation[1]);
    transform.rotation[0].RS_setPerpendicular(transform.rotation[1]);
    RS_vec3Cross(&transform.rotation[2], &transform.rotation[0], &transform.rotation[1]);
    leaf->RS_setTransform(transform);

    float size = params->size * RS_randIntRange(params->sizeMinMul, params->sizeMaxMul);

    RS_storeShortPair(leaf->size, size, size * (params->sizeDistort * RS_randIntRange(params->sizeDistortMinMul,
        params->sizeDistortMaxMul) + 1.0f), 7);
    RS_storeShort(leaf->life_time, params->lifeTime * RS_randIntRange(params->lifeTimeMinMul, params->lifeTimeMaxMul), 7);

    float speed = params->speed * RS_randIntRange(params->speedMinMul, params->speedMaxMul);

    if (params->scaleParentSpeed)
        speed *= owner->speed;
    leaf->speed = speed;

    Vec3 way = params->dir;
    float jitter = params->dirJitter * RS_randIntRange(params->dirJitterMinMul, params->dirJitterMaxMul);

    tilt(&way, &way, jitter);
    if (params->dirXformByParent)
        RS_transformDirection(owner, &way, &way);
    way.RS_scale(speed);
    way.u.values[1] += params->verticalBoost * RS_randIntRange(params->verticalBoostMinMul, params->verticalBoostMaxMul);
    RS_vec3Normalize(&way);
    RS_STORE_PACKED_VECTOR(leaf->direction, way);

    leaf->color = params->baseColor;
    RS_fxColorRandomizeRange(&leaf->color, params->col_HUE_percentage, params->col_SAT_percentageMin, params->col_SAT_percentageMax,
                             params->col_BRI_percentageMin, params->col_BRI_percentageMax);
    leaf->color.a = RS_randIntRange(params->alphaMin, params->alphaMax);

    float alpha = 1.0f;

    RS_storeShortPair(leaf->alpha, alpha, RS_randIntRange(params->alphaDecPerSecMin, params->alphaDecPerSecMax) * (1.0f / 255.0f), 7);

    Vec3 spin_axis;

    if (params->spinDirByParent) {
        spin_axis.RS_setPerpendicular(owner->rotation[2]);
        RS_rotateAroundAxisDeg(spin_axis, spin_axis, owner->rotation[2],
            RS_randSign(params->spinParentAngle * RS_randIntRange(params->spinParentAngleMinMul, params->spinParentAngleMaxMul)));
    } else {
        RS_randDirection(&spin_axis);
    }
    RS_STORE_PACKED_VECTOR(leaf->spin_axis, spin_axis);

    float spin_speed;

    if (params->spinBySpeed)
        spin_speed = RS_clamp(leaf->speed * params->spinBySpeedScale, params->spinSpeed * params->spinSpeedMinMul,
                              params->spinSpeed * params->spinSpeedMaxMul);
    else
        spin_speed = RS_toRadians(params->spinSpeed * RS_randIntRange(params->spinSpeedMinMul, params->spinSpeedMaxMul));
    RS_storeShort(leaf->spin_speed, spin_speed, 7);
    DCStoreRange(leaf, particle_size);
}

FXPDLLeaves::FXPDLLeaves(int max_particles) : PDLSystem(52, max_particles)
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

FXPDLLeaves::~FXPDLLeaves()
{
    PDLSystem::RS_leaveManager();
}

void FXPDLLeaves::RS_setPackedFormats()
{
    RS_SET_PACKED_FORMATS(PACKED_FORMAT(PACKED_S8, 7), PACKED_FORMAT(PACKED_S16, 7));
}

// Sets up the lights, the material and the graphics chip for drawing leaves.
void FXPDLLeaves::RS_preDraw()
{
    Material *material = &leaf_globals.material;
    float (*view_matrix)[4] = current_view->camera->view_matrix[0];

    RS_materialPrepareDraw(0);
    RS_lightsUseNone();
    RS_materialSetupDraw(material, &leaf_model_color, 0, 0, 0, 0, 0.0f, 0);
    GXSetCurrentMtx(0);
    GXLoadPosMtxImm(view_matrix, 0);
    GXClearVtxDesc();
    GXSetVtxDesc(9, 1);
    GXSetVtxDesc(13, 1);
    GXSetVtxAttrFmt(0, 9, 1, 4, 0);
    GXSetVtxAttrFmt(0, 13, 1, 0, 0);
}

extern "C" {

// Makes the leaves of a level that starts; count: how many there can be.
void RS_fxLeavesInit(const int *count)
{
    RS_leavesCreate(*count);
}

}

// Removes what the leaves need at the end of a level.
void RS_fxLeavesFree()
{
    delete leaf_globals.leaves;
    RS_textureCacheRemoveAllTextures();
    RS_memClear(&leaf_globals, sizeof(leaf_globals));
}

// Lets a leaf fly away from a tree that owner passes, if there are leaves in this level.
void RS_fxSpawnLeaf(const Vec3 *position, const Transform *owner, const FXPARAM_TreeLeaf *params)
{
    if (leaf_globals.leaves && params)
        leaf_globals.leaves->RS_spawn(position, owner, params);
}
