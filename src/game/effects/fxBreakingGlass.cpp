// The class FXPDLBreakingGlass.

class type_info;
#pragma implementation "FXPDLBreakingGlass"

#include "ai/homing.h"
#include "effects/effect.h"
#include "effects/effect_params.h"
#include "effects/impact.h"
#include "graphics/display_list.h"
#include "graphics/image.h"
#include "graphics/view.h"
#include "graphics_library.h"
#include "hud/target_computer.h"
#include "math_asm.h"
#include "objects/object_table.h"
#include "particles/pdl_manager.h"
#include "shading/tev.h"
#include "tiles/tile_map.h"
#include "weapons/laser.h"

// The pictures of splinters of glass, not loaded yet.
GlassPictures glass_pictures;

// Gives the effect for a window that breaks its settings and its place, and makes all the splinters: they lie in rows over the whole window. object: that the
// window is part of, or 0. message: the hit, or 0; what is near it flies along with the shot.
void FXPDLBreakingGlass::RS_init(R3Object *object, const Transform *place, const FXPARAM_BreakingGlass *params, const Message *message)
{
    Transform transform;

    this->params = params;
    transform = *place;
    RS_transformMoveLocal(&transform, &this->params->pOffset);
    PDLSystem::RS_setPlace(&transform);
    owner_handle = object ? object->handle : -1;
    new_life_time = this->params->lifeTimeMin;
    new_life_time_random = this->params->lifeTimeMax - this->params->lifeTimeMin;
    directions.RS_setAngles(this->params->emitAngleMin, this->params->emitAngleMax, this->params->emitAngleMin, this->params->emitAngleMax);
    directions.RS_setSpeedFactor(this->params->speed, this->params->speedMinMul, this->params->speedMaxMul);
    RS_setPackedFormats();

    Matrix34 matrix;

    Mtx43ToMtxScaled(&this->transform, matrix);

    const Vec3 *hit = 0;
    float half_width = this->params->sizeOfEmitBox.u.values[0] * 0.5f;
    float half_height = this->params->sizeOfEmitBox.u.values[1] * 0.5f;
    int columns = this->params->xSteps + 1;
    int rows = this->params->ySteps + 1;
    float column_step = 2.0f / columns;
    float row_step = 2.0f / rows;

    columns++;
    rows++;
    if (message && message->hit && message->direction)
        hit = &message->hit->position;

    float x = 0.0f;

    for (int column = 0; column < columns; column++) {
        float y = 0.0f;

        for (int row = 0; row < rows; row++) {
            GlassParticle *particle = (GlassParticle *)RS_addParticle();

            if (particle) {
                Vec3 direction;
                float side = (x + -1.0f) * half_width;
                float up = (y + -1.0f) * half_height;

                particle->position.u.values[0] = transform.rotation[0].u.values[0] * side + transform.position.u.values[0] + transform.rotation[1].u.values[0] * up;
                particle->position.u.values[1] = transform.rotation[0].u.values[1] * side + transform.position.u.values[1] + transform.rotation[1].u.values[1] * up;
                particle->position.u.values[2] = transform.rotation[0].u.values[2] * side + transform.position.u.values[2] + transform.rotation[1].u.values[2] * up;
                directions.RS_getRandomVelocity(&direction, 0);
                fn_8003E8E0(&direction, matrix, &direction);
                if (hit) {
                    float distance = RS_vec3Distance(&particle->position, hit);

                    if (distance > 0.000001f)
                        direction.RS_addScaled(*message->direction, this->params->impDirScale / distance);
                }
                particle->speed = RS_vec3Normalize(&direction);
                RS_STORE_PACKED_VECTOR(particle->direction, direction);
                RS_storeShort(particle->size, this->params->size * RS_randIntRange(this->params->sizeMinMul, this->params->sizeMaxMul), 7);
                RS_storeShort(particle->life_time, new_life_time + RS_randFloatMax(new_life_time_random), 7);
                RS_randDirection(&direction);
                RS_STORE_PACKED_VECTOR(particle->spin_axis, direction);
                particle->spin_speed = RS_randRange(this->params->spinDegPerSecMin, this->params->spinDegPerSecMax);
                RS_randDirection(&direction);

                Vec3 side_axis;

                RS_vec3Perpendicular(&side_axis, &direction);
                RS_STORE_PACKED_VECTOR(particle->axis_a, direction);
                RS_STORE_PACKED_VECTOR(particle->axis_b, side_axis);
                particle->picture = RS_randInt() & 3;
                particle->bounces = RS_randIntRange(this->params->minBounces, this->params->maxBounces);
                particle->alpha = RS_randIntRange(80, 160);
                RS_storeByte(particle->friction, RS_randRange(this->params->bounceFrictionScaleMin, this->params->bounceFrictionScaleMax));
                DCStoreRange(particle, particle_size);
            } else {
                // No room for more. BUG: with more columns than rows it goes on with the next ones.
                column = rows;
            }
            y += row_step;
        }
        x += column_step;
    }

    emit_count = 0;
    emit_rate = emit_rate_random = 0.0f;
    emit_rate_decrease = emit_rate_decrease_decrease = 0.0f;
    if (this->params->preRollSec > 0.0f)
        PDLSystem::RS_preRoll(this->params->preRollSec, retrace_seconds);
}

// Moves a splinter of glass: it falls, bounces off what it hits, and turns. Returns whether it stays; it goes at the end of its life, or far below.
int FXPDLBreakingGlass::RS_updateParticle(void *data, float seconds)
{
    GlassParticle *particle = (GlassParticle *)data;
    float life_time = RS_loadShort(particle->life_time, 7);

    life_time -= seconds;
    RS_storeShort(particle->life_time, life_time, 7);
    if (life_time <= 0.0f)
        return 0;

    if (particle->speed > 0.0f) {
        Vec3 vector; // its velocity at first, then its axes
        GroundHit hit;
        Vec3 direction;
        Quaternion turn;

        RS_LOAD_PACKED_VECTOR(vector, particle->direction);
        vector.RS_scale(particle->speed);
        VecNormalize(&direction, &vector);

        int is_hit = 0;

        if (owner_handle != -1)
            is_hit = RS_rayHitObject(owner_handle, &particle->position, &direction, particle->speed * seconds, 0.0f, 0, &hit);
        if (is_hit || RS_collideSweepRef(particle->position, direction, particle->speed * seconds, 0.0f, 28, &hit, &glass_hit_types, 1, 0, 0)) {
            if (particle->bounces-- == 0) {
                particle->speed = 0.0f;
                particle->position = hit.position;
            } else {
                if (particle_index & 1)
                    return 0;
                particle->position = hit.position;
                RS_randDirectionNear(&vector, &vector, 5.0f);
                RS_vec3Reflect(&vector, &hit.normal_2, &vector);
                RS_vec3Cross(&direction, &hit.normal_2, &vector);

                float length = RS_vec3Length(&direction);

                if (length > 0.000001f) {
                    direction.RS_scale(1.0f / length);
                    RS_STORE_PACKED_VECTOR(particle->spin_axis, direction);
                }
                vector.RS_scale(RS_loadByte(particle->friction));
                particle->spin_speed *= params->bounceSpinDecay;
                particle->position.RS_addScaled(vector, (1.0f - hit.fraction) * seconds);
                vector.u.values[1] -= params->gravity * seconds;
                particle->speed = RS_vec3Normalize(&vector);
            }
        } else {
            particle->position.RS_addScaled(vector, seconds);
            vector.u.values[1] -= params->gravity * seconds;
            particle->speed = RS_vec3Normalize(&vector);
        }
        RS_STORE_PACKED_VECTOR(particle->direction, vector);
        if (particle->position.u.values[1] < -100.0f)
            return 0;

        RS_LOAD_PACKED_VECTOR(vector, particle->spin_axis);
        RS_quatFromUnitAxisDeg(&turn, &vector, particle->spin_speed * seconds);
        RS_LOAD_PACKED_VECTOR(vector, particle->axis_a);
        RS_vec3RotateByQuat(&vector, &vector, &turn);
        if (current_game->frame & 1)
            fn_8003EEF8(&vector);
        RS_STORE_PACKED_VECTOR(particle->axis_a, vector);
        RS_LOAD_PACKED_VECTOR(vector, particle->axis_b);
        RS_vec3RotateByQuat(&vector, &vector, &turn);
        if (!(current_game->frame & 1))
            fn_8003EEF8(&vector);
        RS_STORE_PACKED_VECTOR(particle->axis_b, vector);
    }
    return 1;
}

// Draws a splinter of glass: a square with one of the four pictures. It fades in the last second of its life.
void FXPDLBreakingGlass::RS_drawParticle(void *data, u8 **cursor)
{
    GlassParticle *particle = (GlassParticle *)data;
    float size = RS_loadShort(particle->size, 7);
    Vec3 right;
    Vec3 up;
    Vec3 corner_a;
    Vec3 corner_b;
    Vec3 corner_c;
    Vec3 corner_d;

    RS_LOAD_PACKED_VECTOR(right, particle->axis_a);
    RS_LOAD_PACKED_VECTOR(up, particle->axis_b);
    corner_a.RS_setBehind(particle->position, right, size);
    corner_a.RS_setBehind(corner_a, up, size);
    corner_b.RS_setAlong(particle->position, right, size);
    corner_b.RS_setBehind(corner_b, up, size);
    corner_c.RS_setAlong(particle->position, right, size);
    corner_c.RS_setAlong(corner_c, up, size);
    corner_d.RS_setBehind(particle->position, right, size);
    corner_d.RS_setAlong(corner_d, up, size);

    float life_time = RS_loadShort(particle->life_time, 7);
    u8 alpha = (u8)(life_time > 1.0f ? particle->alpha : life_time * particle->alpha);

    DisplayListWriter writer(*cursor);

    writer.RS_setPixels(0, glass_pictures.pixels[particle->picture]);
    writer.RS_begin(DISPLAY_LIST_QUADS, 4);
    RS_WRITE_VECTOR(writer, corner_a);
    writer.RS_write(glass_color.r, glass_color.g, glass_color.b, alpha);
    writer.RS_write((u8)0, (u8)0);
    RS_WRITE_VECTOR(writer, corner_b);
    writer.RS_write(glass_color.r, glass_color.g, glass_color.b, alpha);
    writer.RS_write((u8)1, (u8)0);
    RS_WRITE_VECTOR(writer, corner_c);
    writer.RS_write(glass_color.r, glass_color.g, glass_color.b, alpha);
    writer.RS_write((u8)1, (u8)1);
    RS_WRITE_VECTOR(writer, corner_d);
    writer.RS_write(glass_color.r, glass_color.g, glass_color.b, alpha);
    writer.RS_write((u8)0, (u8)1);
}

// Sets up the graphics chip for drawing splinters of glass.
void FXPDLBreakingGlass::RS_preDraw()
{
    RS_shadingResetMaterial(shading_state);
    fn_7F63B978(0, 0, 0, 4);
    setTevColor(0, 15, 10, 8, 15, 0, 0, 1, 0, 0);
    setTevAlpha(0, 7, 5, 4, 7, 0, 0, 1, 0, 0);
    GXSetTexCoordGen2(0, 1, 4, 60, 0, 125);
    GXSetAlphaCompare(7, 0, 0, 7, 0);
    GXSetBlendMode(1, 4, 5, 0);
    GXSetZMode(1, 3, 0);
    GXSetZCompLoc(1);
    GXSetCullMode(0);
    GXSetNumChans(1);
    fn_7F63965C(4, 0, 1, 1, 0, 0, 2);
    GXSetNumTevStages(1);
    GXSetNumTexGens(1);
    GXClearVtxDesc();
    GXSetVtxDesc(9, 1);
    GXSetVtxDesc(11, 1);
    GXSetVtxDesc(13, 1);
    GXSetVtxAttrFmt(0, 9, 1, 4, 0);
    GXSetVtxAttrFmt(0, 11, 1, 5, 0);
    GXSetVtxAttrFmt(0, 13, 1, 0, 0);
    fn_7F63A210(&glass_pictures.textures[0].texture, 0);
    GXSetCurrentMtx(0);
    GXLoadPosMtxImm(current_view->camera->view_matrix[0], 0);
}

// Makes the splinters of a window that breaks. Returns the effect's handle, or -1.
int RS_fxSpawnBreakingGlass(R3Object *object, const Transform *place, const Message *message, const FXPARAM_BreakingGlass *params)
{
    if (glass_pictures.is_loaded) {
        int id = RS_pdlCreate<FXPDLBreakingGlass>(16, 4, params->sizeOfPool);
        FXPDLBreakingGlass *glass = dynamic_cast<FXPDLBreakingGlass *>(PDLManager::RS_getPtrById(id));

        if (glass) {
            glass->RS_init(object, place, params, message);
            RS_pdlSetData(id, params);
            return id;
        }
    }
    return PDL_INVALID_ID;
}

extern "C" {

// Loads the pictures of splinters of glass. If the first one is missing, glass does not break into splinters.
void RS_fxBreakingGlassInit()
{
    RS_memClear(&glass_pictures, sizeof(glass_pictures));
    for (u32 i = 0; i < 4; i++) {
        TextureFile *file = RS_textureFind(glass_texture_names[i], 0);

        if (!file && i == 0) {
            RS_memClear(&glass_pictures, sizeof(glass_pictures));
            return;
        }
        RS_textureInit(&glass_pictures.textures[i], file, 1);
        glass_pictures.pixels[i] = file->pixels;
    }
    glass_pictures.is_loaded = 1;
}

// Frees the pictures of splinters of glass.
void RS_fxBreakingGlassFree()
{
    if (glass_pictures.is_loaded) {
        for (u32 i = 0; i < 4; i++)
            RS_textureFree(&glass_pictures.textures[i]);
    }
    RS_memClear(&glass_pictures, sizeof(glass_pictures));
}

}

// Would set up a new particle.
void FXPDLBreakingGlass::RS_emit(void *particle)
{
}

const Sphere *FXPDLBreakingGlass::RS_getDataBounds(float *growth_scale)
{
    if (data) {
        *growth_scale = data->bsphere.growth_scale;
        return &data->bsphere.RS_getSphere();
    }
    return 0;
}

FXPDLBreakingGlass::FXPDLBreakingGlass(int max_particles) : PDLSystem(sizeof(GlassParticle), max_particles)
{
}

FXPDLBreakingGlass::~FXPDLBreakingGlass()
{
    PDLSystem::RS_leaveManager();
}

void FXPDLBreakingGlass::RS_setPackedFormats()
{
    RS_SET_PACKED_FORMATS(PACKED_FORMAT(PACKED_S8, 7), PACKED_FORMAT(PACKED_S16, 9));
}
