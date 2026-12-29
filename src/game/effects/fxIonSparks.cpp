// The classes OBJfxHull and OBJfxIonSparks.

class type_info;
#pragma implementation "OBJfxHull"
#pragma implementation "OBJfxIonSparks"

#include "effects/effect.h"
#include "effects/ion_sparks.h"
#include "globals.h"
#include "graphics/view.h"
#include "graphics_library.h"
#include "models/model.h"
#include "objects/object.h"
#include "weapons/laser.h"

// The textures of sparks of ions, not loaded yet.
IonTexture ion_textures[ION_KIND_COUNT];

extern "C" {

// Sets up ion sparks on an object: five parts that turn at random speeds.
int RS_ionSparksInit(OBJfxIonSparks *sparks, int object_handle, int kind, int is_temporary)
{
    sparks->RS_set(object_handle, kind != 3 ? is_temporary : 0, 5);
    RS_objectAddType(sparks, GRP_HARMLESS);
    RS_objectAddType(sparks, GRP_LASER_IONFX);
    sparks->kind = kind;
    sparks->is_flickering = kind != 3 ? 1 : 0;

    for (unsigned int i = 0; i < 5; i++) {
        sparks->angles[i].u.values[0] = RS_randByte() * (360.0f / 255.0f);
        sparks->angles[i].u.values[1] = RS_randByte() * (360.0f / 255.0f);
        sparks->angles[i].u.values[2] = RS_randByte() * (360.0f / 255.0f);
        sparks->turn_speeds[i].u.values[0] = RS_randByte() * (1000.0f / 255.0f) - 500.0f;
        sparks->turn_speeds[i].u.values[1] = RS_randByte() * (1000.0f / 255.0f) - 500.0f;
        sparks->turn_speeds[i].u.values[2] = RS_randByte() * (1000.0f / 255.0f) - 500.0f;
    }
    return 1;
}

}

// Updates ion sparks for one frame: turns their parts, lets them flicker, and removes them when the object is gone or no longer needs them.
void OBJfxIonSparks::RS_update()
{
    float seconds = frame_seconds;
    for (unsigned int i = 0; i < 5; i++)
        angles[i].RS_setAlong(angles[i], turn_speeds[i], seconds);

    if (is_flickering) {
        texture_scale_s = RS_randByte() * (0.2f / 255.0f) + 0.7f - 0.1f;
        texture_scale_t = RS_randByte() * (0.2f / 255.0f) + 0.7f - 0.1f;
    } else {
        texture_scale_t = texture_scale_s = 0.7f;
    }

    R3Object *object = RS_handleToObject(object_handle);
    if (!object || (is_temporary && !RS_isNeeded(object)))
        RS_objectRemove(this);
}

// Sets up the graphics chip for lightning on an object: five layers of the same texture, each turned by its own angles, are multiplied with a color and added to the
// picture.
void RS_ionSparksSetupDraw(const Vec3 *angles, float scale_s, float scale_t, int kind)
{
    Matrix34 matrices[ION_LAYERS];

    for (unsigned int i = 0; i < ION_LAYERS; i++) {
        RS_mtxFromRotX(matrices[i], angles[i].u.values[0]);
        RS_mtxRotY(matrices[i], angles[i].u.values[1]);
    }
    ion_hull_texture_matrix[0][0] = scale_s;
    ion_hull_texture_matrix[1][1] = scale_t;
    RS_shadingResetMaterial(shading_state);
    GXLoadTexMtxImm(ion_hull_texture_matrix, 118, 0);
    GXLoadTexMtxImm(matrices[0], 57, 0);
    GXLoadTexMtxImm(matrices[1], 54, 0);
    GXLoadTexMtxImm(matrices[2], 51, 0);
    GXLoadTexMtxImm(matrices[3], 48, 0);
    GXLoadTexMtxImm(matrices[4], 45, 0);
    GXSetNumChans(0);
    GXSetNumTexGens(ION_LAYERS);
    GXSetTexCoordGen2(0, 0, 0, 57, 1, 118);
    GXSetTexCoordGen2(1, 0, 0, 54, 1, 118);
    GXSetTexCoordGen2(2, 0, 0, 51, 1, 118);
    GXSetTexCoordGen2(3, 0, 0, 48, 1, 118);
    GXSetTexCoordGen2(4, 0, 0, 45, 1, 118);
    GXSetNumTevStages(ION_LAYERS);
    fn_7F63B978(0, 0, 0, CHANNEL_NONE);
    fn_7F63B978(1, 1, 0, CHANNEL_NONE);
    fn_7F63B978(2, 2, 0, CHANNEL_NONE);
    fn_7F63B978(3, 3, 0, CHANNEL_NONE);
    fn_7F63B978(4, 4, 0, CHANNEL_NONE);
    setTevColor(0, GX_CC_ZERO, GX_CC_A0, GX_CC_TEXC, GX_CC_ZERO, 0, 0, 1, 0, 0);
    setTevColor(1, GX_CC_ZERO, GX_CC_A0, GX_CC_TEXC, GX_CC_CPREV, 0, 0, 1, 0, 0);
    setTevColor(2, GX_CC_ZERO, GX_CC_A0, GX_CC_TEXC, GX_CC_CPREV, 0, 0, 1, 0, 0);
    setTevColor(3, GX_CC_ZERO, GX_CC_A0, GX_CC_TEXC, GX_CC_CPREV, 0, 0, 1, 0, 0);
    setTevColor(4, GX_CC_ZERO, GX_CC_A0, GX_CC_TEXC, GX_CC_CPREV, 0, 0, 1, 0, 0);
    setTevAlpha(0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, 0, 0, 1, 0, 0);
    setTevAlpha(1, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, 0, 0, 1, 0, 0);
    setTevAlpha(2, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, 0, 0, 1, 0, 0);
    setTevAlpha(3, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, 0, 0, 1, 0, 0);
    setTevAlpha(4, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, 0, 0, 1, 0, 0);
    GXSetAlphaCompare(7, 0, 0, 7, 0);
    GXSetBlendMode(1, 1, 1, 0);
    GXSetZMode(1, 3, 0);
    GXSetZCompLoc(1);
    GXSetCullMode(2);
    if (kind == ION_KIND_NO_SCALE) {
        GXSetTevColor(1, ion_colors[0]);
        fn_7F63A210(&ion_textures[0].texture, 0);
    } else {
        GXSetTevColor(1, ion_colors[kind]);
        fn_7F63A210(&ion_textures[kind].texture, 0);
    }
}

// Whether a view shows it.
inline int RS_isSeen(const Vec3 &center, float radius, int view)
{
    return RS_sphereInView(&center, radius, &RS_viewGet(view)->camera->planes);
}

// Adds a beam between two places to those that are drawn in this frame, if one of the players can see it.
void RS_ionBeamAdd(const Vec3 *start, const Vec3 *end, float width)
{
    if (ion_beam_count >= ION_BEAM_COUNT)
        return;

    Vec3 middle;
    Vec3 way;

    middle.RS_setScaledSum(*start, *end, 0.5f);
    way.RS_setDifference(*start, *end);

    float radius = RS_vec3Length(&way) * 0.5f;

    for (unsigned int i = 0; i < RS_viewGetCount(); i++) {
        if (RS_isSeen(middle, radius, i)) {
            IonBeam *beam = &ion_beam_list[ion_beam_count++];

            beam->start = *start;
            beam->end = *end;
            beam->width = width;
            return;
        }
    }
}

extern "C" {

// Draws the beams of this frame: each is a flat strip that is turned to the camera, with five layers of the lightning's texture. They fade out far away.
void RS_ionBeamsDraw()
{
    static const int matrix_ids[ION_LAYERS] = {57, 54, 51, 48, 45};

    Matrix34 layer_matrix;

    if (ion_beam_count == 0)
        return;

    for (unsigned int i = 0; i < ION_LAYERS; i++) {
        // In degrees per second, around x and z.
        static Vec3 turn_speeds[ION_LAYERS] = {
            VEC3(300.0f, 80.0f, 0.0f), VEC3(100.0f, 35.0f, 0.0f), VEC3(-100.0f, -45.0f, 0.0f), VEC3(50.0f, 60.0f, 0.0f), VEC3(-200.0f, -70.0f, 0.0f)};
        static Vec3 angles[ION_LAYERS] = {
            VEC3(0.0f, 0.0f, 0.0f), VEC3(100.0f, 80.0f, 0.0f), VEC3(180.0f, 130.0f, 0.0f), VEC3(80.0f, 270.0f, 0.0f), VEC3(230.0f, 100.0f, 0.0f)};

        RS_mtxFromRotX(layer_matrix, angles[i].u.values[0]);
        RS_mtxRotZ(layer_matrix, angles[i].u.values[1]);
        GXLoadTexMtxImm(layer_matrix, matrix_ids[i], 0);
        angles[i].u.values[0] += turn_speeds[i].u.values[0] * frame_seconds;
        angles[i].u.values[1] += turn_speeds[i].u.values[1] * frame_seconds;
    }

    RS_shadingResetMaterial(shading_state);
    GXLoadTexMtxImm(ion_beam_texture_matrix, 118, 0);
    GXSetTexCoordGen2(0, 0, 1, 57, 1, 118);
    GXSetTexCoordGen2(1, 0, 1, 54, 1, 118);
    GXSetTexCoordGen2(2, 0, 1, 51, 1, 118);
    GXSetTexCoordGen2(3, 0, 1, 48, 1, 118);
    GXSetTexCoordGen2(4, 0, 1, 45, 1, 118);
    fn_7F63B978(0, 0, 0, CHANNEL_NONE);
    fn_7F63B978(1, 1, 0, CHANNEL_NONE);
    fn_7F63B978(2, 2, 0, CHANNEL_NONE);
    fn_7F63B978(3, 3, 0, CHANNEL_NONE);
    fn_7F63B978(4, 4, 0, CHANNEL_NONE);
    setTevColor(0, GX_CC_ZERO, GX_CC_A0, GX_CC_TEXC, GX_CC_ZERO, 0, 0, 1, 0, 0);
    setTevColor(1, GX_CC_ZERO, GX_CC_A0, GX_CC_TEXC, GX_CC_CPREV, 0, 0, 1, 0, 0);
    setTevColor(2, GX_CC_ZERO, GX_CC_A0, GX_CC_TEXC, GX_CC_CPREV, 0, 0, 1, 0, 0);
    setTevColor(3, GX_CC_ZERO, GX_CC_A0, GX_CC_TEXC, GX_CC_CPREV, 0, 0, 1, 0, 0);
    setTevColor(4, GX_CC_ZERO, GX_CC_A0, GX_CC_TEXC, GX_CC_CPREV, 0, 0, 1, 0, 0);
    setTevAlpha(0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, 0, 0, 1, 0, 0);
    setTevAlpha(1, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, 0, 0, 1, 0, 0);
    setTevAlpha(2, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, 0, 0, 1, 0, 0);
    setTevAlpha(3, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, 0, 0, 1, 0, 0);
    setTevAlpha(4, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_KONST, 0, 0, 1, 0, 0);
    fn_7F63A210(&ion_textures[0].texture, 0);
    GXSetAlphaCompare(7, 0, 0, 7, 0);
    GXSetBlendMode(1, 4, 1, 0);
    GXSetZMode(1, 3, 0);
    GXSetZCompLoc(1);
    GXSetCullMode(2);
    GXSetNumChans(0);

    StageCounters counters;

    RS_stageCountersClear(&counters);
    counters.tev_stage = ION_LAYERS;
    counters.tex_coord = ION_LAYERS;
    counters.texture_map = 1;
    RS_effectAddFogStages(&counters, 17, 0);
    RS_stageCountersApply(&counters);
    GXClearVtxDesc();
    GXSetVtxDesc(9, 1);
    GXSetVtxDesc(10, 1);
    GXSetVtxAttrFmt(0, 9, 1, 4, 0);
    GXSetVtxAttrFmt(0, 10, 0, 4, 0);
    GXSetCurrentMtx(0);

    ViewCamera *camera = current_view->camera;

    for (unsigned int beam = 0; beam < ion_beam_count; beam++) {
        Vec3 middle;
        Vec3 way;

        way.RS_setDifference(ion_beam_list[beam].end, ion_beam_list[beam].start);

        float length = RS_vec3Normalize(&way);

        middle.RS_setScaledSum(ion_beam_list[beam].start, ion_beam_list[beam].end, 0.5f);
        if (!RS_viewSeesSphere(camera, middle, length * 0.5f))
            continue;

        Vec3 to_camera;

        to_camera.RS_setDifference(camera->draw_position, ion_beam_list[beam].start);
        ion_beam_color.a = (u8)((1.0f - (RS_clamp(RS_vec3Distance(&middle, &camera->draw_position), 8000.0f, 8500.0f) - 8000.0f) * 0.002f) * 110.0f);
        if (!ion_beam_color.a)
            continue;

        Vec3 side;
        Vec3 normal;
        Matrix34 matrix;
        Matrix34 view_matrix;

        RS_vec3Cross(&side, &to_camera, &way);
        fn_8003EEF8(&side);
        RS_vec3Cross(&normal, &side, &way);
        fn_8003EEF8(&normal);
        RS_mtxFromColumns(matrix, &side, &normal, &way, &ion_beam_list[beam].start);
        PSMTXConcat(view_matrix, current_view->camera->view_matrix[0], matrix);
        GXSetTevColor(1, ion_beam_color);
        GXLoadPosMtxImm(view_matrix, 0);
        GXSetClipMode(0);

        // The normals only choose the place in the texture: 0.577 is 1 / sqrt(3).
        GXBegin(128, 0, 4);

        float width = ion_beam_list[beam].width;

        RS_writePosition(width, 0.0f, 0.0f);
        RS_writePosition(0.5773503f, 0.5773503f, -0.5773503f);
        RS_writePosition(width, 0.0f, length);
        RS_writePosition(0.5773503f, 0.5773503f, 0.5773503f);
        RS_writePosition(-width, 0.0f, length);
        RS_writePosition(-0.5773503f, 0.5773503f, 0.5773503f);
        RS_writePosition(-width, 0.0f, 0.0f);
        RS_writePosition(-0.5773503f, 0.5773503f, -0.5773503f);
    }
    RS_materialRestoreState(0);
}

}

void OBJfxHull::RS_delete()
{
    delete this;
}

// Updates an effect that covers an object, for one frame: removes it when the object is gone, or when it was made to go away by
// itself and is no longer needed.
void OBJfxHull::RS_update()
{
    R3Object *object = RS_handleToObject(object_handle);
    if (!object || (is_temporary && !RS_isNeeded(object)))
        RS_objectRemove(this);
}

// Draws the model of the object once more, over it, with the effect.
void OBJfxHull::RS_draw(int mode)
{
    if (mode != draw_mode)
        return;

    R3Object *object = RS_handleToObject(object_handle);

    if (object && object->model_handle && RS_modelInstanceExists(object->model_handle)) {
        Matrix34 matrix;

        RS_setupDraw(object, matrix);
        RS_modelInstanceDraw(object->model_handle, 0, 0, matrix, 76, 0.0f, 2);
    }
}

// Puts ion sparks on an object and gives their handle.
int RS_ionSparksAdd(int object_handle, int kind, int is_temporary)
{
    OBJfxIonSparks *sparks = OBJfxIonSparks::RS_create(GRP_HANGAR);
    RS_ionSparksInit(sparks, object_handle, kind, is_temporary);
    return sparks->handle;
}

OBJfxIonSparks *OBJfxIonSparks::RS_create(int type)
{
    return new OBJfxIonSparks(type);
}

// Whether an object still needs its sparks: only while it is alive and switched off by an ion weapon.
int OBJfxIonSparks::RS_isNeeded(R3Object *object)
{
    if (object->health <= 0)
        return 0;
    return (object->object_flags & OBJECT_ION_DISABLED) != 0;
}

extern "C" {

// Loads the textures of the lightning.
void RS_ionSparksLoadTextures()
{
    for (unsigned int i = 0; i < ION_KIND_COUNT; i++) {
        TextureFile *file = RS_packagesFindFile(ion_texture_names[i], 0);

        if (file) {
            RS_textureInit(&ion_textures[i].texture, file, 1);
            ion_textures[i].is_loaded = 1;
        } else {
            ion_textures[i].is_loaded = 0;
        }
    }
}

// Frees the textures of the lightning.
void RS_ionSparksFreeTextures()
{
    for (unsigned int i = 0; i < ION_KIND_COUNT; i++) {
        if (ion_textures[i].is_loaded)
            RS_textureFree(&ion_textures[i].texture);
    }
}

}

// Sets up the drawing of an object's lightning: the graphics chip, and the matrix for the object's model. It is a little larger than the object, so that it lies over it.
void OBJfxIonSparks::RS_setupDraw(R3Object *object, Matrix34 matrix)
{
    Matrix34 scale;

    RS_ionSparksSetupDraw(angles, texture_scale_s, texture_scale_t, kind);
    Mtx43ToMtxScaled(&object->transform, matrix);
    if (kind != ION_KIND_NO_SCALE) {
        RS_mtxFromScale(scale, kind != 3 ? 1.1f : 1.03f);
        PSMTXConcat(matrix, matrix, scale);
    }
}

// Forgets the beams of this frame.
void RS_ionBeamsClear()
{
    ion_beam_count = 0;
}
