#include "graphics/image.h"
#include "graphics/view.h"
#include "graphics/viewport.h"
#include "graphics_library.h"
#include "math_asm.h"
#include "objects/object_table.h"
#include "shading/chip_lights.h"
#include "shading/environment_map.h"
#include "shading/light_set.h"
#include "shading/tev.h"
#include "stdlib.h"
#include "system/memory_heap.h"
#include "graphics_numbers.h"

enum { BALL_LIST_SIZE = 0x5c00 }; // the most bytes that the commands may need

// Makes the environment of shiny things: a ball as a list of commands for the graphics chip, a picture that the ball is drawn into later, and
// the six pictures around it. Each point of the ball gets, in place of its real normal, the direction into which a ray from the viewer bounces off
// at that point, so the ball shows what a shiny thing with this normal reflects.
EnvironmentMap *RS_environmentMapCreate(u16 size, int steps, int format)
{
    float inner_angle;
    float outer_angle;
    float inner_radius;
    float inner_z;
    float inner_mirrored;
    float outer_radius;
    float outer_z;
    float outer_mirrored;
    float around;
    float x;
    float y;
    int step;
    int i; // the ring, and the picture at the end
    char name[128];
    float projection[4][4];
    EnvironmentMap *environment = (EnvironmentMap *)RS_memAlloc(sizeof(EnvironmentMap), MEMORY_FLAG_CLEAR);

    environment->ball = RS_memAlloc(BALL_LIST_SIZE, 6);
    DCInvalidateRange(environment->ball, BALL_LIST_SIZE);
    fn_7F63C184(environment->ball, BALL_LIST_SIZE);
    fn_7F637858();

    // A fan of triangles around the front pole of the ball.
    GXBegin(PRIMITIVE_TRIANGLE_FAN, 0, (u16)(steps + 2));
    outer_angle = 3.1415927f / steps;
    outer_radius = sinf(outer_angle);
    outer_z = cosf(outer_angle);
    outer_mirrored = 2.0f * outer_z * outer_z - 1.0f;
    inner_mirrored = 1.0f;
    RS_writePosition(0.0f, 0.0f, 1.0f);
    RS_writePosition(0.0f, 0.0f, inner_mirrored);
    around = 0.0f;
    for (step = 0; step <= steps;) {
        x = outer_radius * cosf(around);
        y = outer_radius * sinf(around);
        RS_writePosition(x, y, outer_z);
        RS_writePosition(2.0f * x * outer_z, 2.0f * y * outer_z, outer_mirrored);
        step++;
        around = -6.2831855f * step / steps;
    }

    // Rings around it, until they are nearly at the edge.
    for (i = 2; i < steps; i++) {
        outer_angle = 3.1415927f * i / steps;
        inner_angle = 3.1415927f * (i - 1) / steps;
        inner_radius = sinf(inner_angle);
        inner_z = cosf(inner_angle);
        outer_radius = sinf(outer_angle);
        outer_z = cosf(outer_angle);
        inner_mirrored = 2.0f * inner_z * inner_z - 1.0f;
        outer_mirrored = 2.0f * outer_z * outer_z - 1.0f;
        if (RS_abs(inner_z) < 0.01f || RS_abs(outer_z) < 0.01f)
            break;
        GXBegin(PRIMITIVE_TRIANGLE_STRIP, 0, (u16)((steps + 1) * 2));
        around = 0.0f;
        for (step = 0; step <= steps;) {
            x = outer_radius * cosf(around);
            y = outer_radius * sinf(around);
            RS_writePosition(x, y, outer_z);
            RS_writePosition(2.0f * x * outer_z, 2.0f * y * outer_z, outer_mirrored);
            float inner_x = inner_radius * cosf(around);
            float inner_y = inner_radius * sinf(around);
            RS_writePosition(inner_x, inner_y, inner_z);
            RS_writePosition(2.0f * inner_x * inner_z, 2.0f * inner_y * inner_z, inner_mirrored);
            step++;
            around = 6.2831855f * step / steps;
        }
    }
    environment->ball_size = fn_7F63C24C();

    environment->pixels = RS_memAlloc(GXGetTexBufferSize(size, size, format, 0, 0), 6);
    fn_7F63999C(&environment->texture, environment->pixels, size, size, format, WRAP_CLAMP, WRAP_CLAMP, 0);

    for (i = 0; i < ENVIRONMENT_PICTURE_COUNT; i++) {
        sprintf(name, "envMap/%s", environment_map_names[i]);
        RS_textureInitFromFile(&environment->level_textures[i], 0, RS_textureFind(name, 0), 0, 0, 0.0f);
        environment->pictures[i] = &environment->level_textures[i];
    }

    RS_mtx44Ortho(projection, 1.0f, -1.0f, -1.0f, 1.0f, 1.0f, 100.0f);
    Viewport *viewport = new Viewport;
    environment->viewport = viewport;
    RS_viewportSetRect(viewport, 512, 0, size, size, 0);
    viewport->is_for_texture = 1;
    RS_viewportSetPixelFormat(viewport, PIXELS_RGB8_DEPTH_24);
    viewport->has_dither = 0;
    RS_viewportPopProjection(viewport, 0);
    RS_viewportPushProjection(viewport, projection, 1, 0);
    return environment;
}

// Draws the ball of the environment as a camera sees it: once for each of the six pictures around it, which covers the part of the ball that reflects it. The
// result is copied into a texture that the materials use for what they reflect.
void RS_environmentMapDraw(EnvironmentMap *environment, Matrix34 camera, const Color *color)
{
    Matrix34 view;
    Matrix34 matrix;
    Matrix34 to_picture;
    LightObject light;

    RS_shadingResetMaterial(shading_state);
    // UNUSED: nothing reads the size and the format.
    fn_7F639E64(&environment->texture);
    GXGetTexObjFmt(&environment->texture);
    RS_viewportPush(environment->viewport, 0, 0);
    GXSetCullMode(HIDE_BACK_SIDES);
    RS_mtxLookAt(view, &environment_map_eye, &y_vector, &zero_vector, 0);
    GXLoadPosMtxImm(view, POSITION_MATRIX_0);

    // The light stands where the picture is that is drawn, for the directions of the ball are turned into the space of that picture first. Its alpha is 0 where
    // a direction points away from the picture: such a place would get the picture as well, mirrored.
    int chip_light = RS_keptLightObtain();
    GXSetNumChans(1);
    fn_7F63965C(CHANNEL_BOTH_0, 1, COLOR_OF_REGISTER, COLOR_OF_REGISTER, chip_light, DIFFUSE_NONE, FALLOFF_HIGHLIGHT);
    fn_7F63965C(CHANNEL_BOTH_1, 0, COLOR_OF_REGISTER, COLOR_OF_REGISTER, 0, DIFFUSE_NONE, FALLOFF_NONE);
    GXSetChanMatColor(CHANNEL_BOTH_0, render_state->white);
    GXSetChanAmbColor(CHANNEL_BOTH_0, render_state->black);
    fn_7F639370(&light, render_state->white);
    fn_7F6390C4(&light, 0.0f, 2.0f, 0.0f);
    fn_7F6390D4(&light, 0.0f, 1.0f, 0.0f);
    fn_7F639344(&light, 0.0f, 0.0f, -1.0f);
    fn_7F639354(&light, 0.0f, 0.0f, -1.0f);
    fn_7F63937C(&light, chip_light);

    // The texture times the color
    GXSetNumTevStages(1);
    fn_7F63B978(0, 0, 0, CHANNEL_BOTH_0);
    setTevColor(0, GX_CC_ZERO, GX_CC_TEXC, GX_CC_C0, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    setTevAlpha(0, GX_CA_ZERO, GX_CA_TEXA, GX_CA_RASA, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    setTevRegister(GX_TEVREG0, *color);
    RS_mtxLightFrustum(to_picture, 1.03f, -1.03f, -1.03f, 1.03f, 1.0f, 0.5f, 0.5f, 0.5f, 0.5f);
    GXSetZMode(0, PASSES_ALWAYS, 0);

    // The top one fills the whole picture first, so that nothing is empty around the ball.
    GXSetCurrentMtx(POSITION_MATRIX_0);
    GXClearVtxDesc();
    GXSetVtxDesc(ATTRIBUTE_POSITION, STORED_DIRECTLY);
    GXSetVtxDesc(ATTRIBUTE_TEXTURE_0, STORED_DIRECTLY);
    GXSetVtxAttrFmt(0, ATTRIBUTE_POSITION, POSITION_XYZ, NUMBER_F32, 0);
    GXSetVtxAttrFmt(0, ATTRIBUTE_TEXTURE_0, TEXTURE_ST, NUMBER_U8, 0);
    GXSetNumTexGens(1);
    GXSetTexCoordGen2(0, COORDS_BY_2X4, COORDS_OF_TEXTURE_0, TEXTURE_MATRIX_NONE, 0, SECOND_MATRIX_NONE);
    GXSetBlendMode(GX_BM_NONE, GX_BL_ZERO, GX_BL_ZERO, LOGIC_OLD);
    fn_7F63A210(environment->pictures[ENVIRONMENT_PICTURE_TOP], 0);
    GXBegin(PRIMITIVE_QUADS, 0, 4);
    RS_writePosition(-1.0f, 1.0f, -90.0f);
    RS_writeTexCoord(0, 0);
    RS_writePosition(1.0f, 1.0f, -90.0f);
    RS_writeTexCoord(1, 0);
    RS_writePosition(1.0f, -1.0f, -90.0f);
    RS_writeTexCoord(1, 1);
    RS_writePosition(-1.0f, -1.0f, -90.0f);
    RS_writeTexCoord(0, 1);

    GXClearVtxDesc();
    GXSetVtxDesc(ATTRIBUTE_POSITION, STORED_DIRECTLY);
    GXSetVtxDesc(ATTRIBUTE_NORMAL, STORED_DIRECTLY);
    GXSetVtxAttrFmt(0, ATTRIBUTE_POSITION, POSITION_XYZ, NUMBER_F32, 0);
    GXSetVtxAttrFmt(0, ATTRIBUTE_NORMAL, NORMAL_ALONE, NUMBER_F32, 0);
    GXSetTexCoordGen2(0, COORDS_BY_3X4, COORDS_OF_NORMAL, TEXTURE_MATRIX_0, 0, SECOND_MATRIX_NONE);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, LOGIC_OLD);
    for (int i = 0; i < ENVIRONMENT_PICTURE_COUNT; i++) {
        fn_7F63A210(environment->pictures[i], 0);
        if (i >= ENVIRONMENT_PICTURE_TOP)
            RS_mtxFromRotY(matrix, 180.0f);
        else
            RS_mtxFromRotZ(matrix, 180.0f);
        if (i < ENVIRONMENT_PICTURE_TOP)
            RS_mtxRotLocalY(matrix, environment_map_angles[i]);
        else
            RS_mtxRotLocalX(matrix, environment_map_angles[i]);
        PSMTXConcat(matrix, to_picture, matrix);
        RS_mtxMultUnscaleSecond(matrix, matrix, camera);
        GXLoadTexMtxImm(matrix, TEXTURE_MATRIX_0, MATRIX_IS_3X4);
        GXLoadNrmMtxImm(matrix, POSITION_MATRIX_0);
        GXCallDisplayList(environment->ball, environment->ball_size);
    }

    RS_viewportCopyToTexture(environment->viewport, &environment->texture, COPY_CLEARS_ALL, COPY_FORMAT_OF_TEXTURE, 0);
    RS_viewportPop(environment->viewport);
    RS_keptLightRelease(chip_light);
}

// Frees the environment of shiny things with everything that belongs to it.
void RS_environmentMapFree(EnvironmentMap *environment)
{
    if (environment) {
        RS_memFree(environment->ball);
        RS_memFree(environment->pixels);
        delete environment->viewport;
        RS_memFree(environment);
    }
}

// Gives the environment six other pictures, and keeps the ones that it had.
void RS_environmentMapPush(EnvironmentMap *environment, TextureFile **files)
{
    for (unsigned int i = 0; i < ENVIRONMENT_PICTURE_COUNT; i++) {
        RS_textureInitFromFile(&environment->own_pictures[i], 0, files[i], 0, 0, 0.0f);
        environment->level_pictures[i] = environment->pictures[i];
        environment->pictures[i] = &environment->own_pictures[i];
    }
    environment->has_own_pictures = 1;
}

// Gives the environment the pictures back that it had before RS_environmentMapPush.
void RS_environmentMapPop(EnvironmentMap *environment)
{
    for (unsigned int i = 0; i < ENVIRONMENT_PICTURE_COUNT; i++) {
        RS_textureCacheRemoveTexture(environment->pictures[i]);
        environment->pictures[i] = environment->level_pictures[i];
    }
    environment->has_own_pictures = 0;
}
