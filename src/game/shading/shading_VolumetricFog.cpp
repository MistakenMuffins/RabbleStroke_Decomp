#include "effects/marks.h"
#include "globals.h"
#include "graphics/image.h"
#include "graphics/impostors.h"
#include "graphics/rendering.h"
#include "graphics/view.h"
#include "graphics/viewport.h"
#include "graphics_library.h"
#include "levels/level.h"
#include "math_asm.h"
#include "models/model.h"
#include "objects/object.h"
#include "objects/object_search.h"
#include "objects/object_table.h"
#include "objects/scroller.h"
#include "shading/layered_fog.h"
#include "shading/light_set.h"
#include "shading/shadow.h"
#include "shading/tev.h"
#include "shading/volumetric_fog.h"
#include "stdlib.h"

// How the model is drawn when only its shape counts: with the material that is set up already, and at once.
enum { FOG_MODEL_FLAGS = INSTANCE_FLAG_NO_MATERIAL | INSTANCE_FLAG_IN_VIEW | INSTANCE_FLAG_AT_ONCE };

// Makes what all fogs in the shape of a model share: a viewport and two white materials.
void RS_volumetricFogsInit()
{
    VolumetricFogs *fogs = (VolumetricFogs *)RS_memAlloc(sizeof(VolumetricFogs), 256);
    Viewport *viewport = new Viewport;

    fogs->viewport = viewport;
    viewport->RS_setDither(1);
    viewport->RS_setForTexture(1);

    Material *materials = (Material *)RS_memAlloc(2 * sizeof(Material), 0);

    fogs->materials[0] = &materials[0];
    fogs->materials[1] = &materials[1];
    RS_memClear(fogs->materials[0], 2 * sizeof(Material));
    fogs->materials[0]->kind = MATERIAL_KIND_PLAIN;
    fogs->materials[0]->flags = MATERIAL_UNLIT | MATERIAL_KEEPS_DEPTH;
    fogs->materials[0]->color.r = 255;
    fogs->materials[0]->color.g = 255;
    fogs->materials[0]->color.b = 255;
    fogs->materials[0]->color.a = 255;
    fogs->materials[1]->kind = MATERIAL_KIND_PLAIN;
    fogs->materials[1]->flags = MATERIAL_KEEPS_DEPTH | MATERIAL_BLENDED;
    fogs->materials[1]->color.r = 255;
    fogs->materials[1]->color.g = 255;
    fogs->materials[1]->color.b = 255;
    fogs->materials[1]->color.a = 255;
    volumetric_fogs = fogs;
}

// Makes a fog in the shape of a model. The textures are only made ready for the first fog that uses them.
VolumetricFog *RS_volumetricFogCreate(MiniInstance *model, const VolumetricFogSettings *settings, Matrix34 *matrix, float radius)
{
    VolumetricFogs *fogs = volumetric_fogs;
    VolumetricFog *fog = (VolumetricFog *)RS_memAlloc(sizeof(VolumetricFog), 256);

    radius *= 1.01f;
    fog->settings = *settings;
    fog->model = model;
    fog->noise_offset = RS_randFloat() * 360.0f;
    fog->radius = radius;
    fog->matrix = matrix;
    fog->fade_distance = settings->fade_distance > 0.0f ? settings->fade_distance : 1000000000.0f;
    if (++fogs->rim_uses[fog->settings.rim] == 1) {
        char name[32];

        sprintf(name, "volCloudRim%d", fog->settings.rim);

        TextureFile *file = RS_textureFind(fog->settings.rim ? name : "volCloudRim", 0);

        RS_textureInitFromFile(&fogs->rims[fog->settings.rim], 0, file, 0, 0, 0.0f);
    }
    if (++fogs->mask_uses == 1) {
        TextureFile *file = RS_textureFind("volCloudRimMask", 0);

        RS_textureInitFromFile(&fogs->mask, 0, file, 0, 0, 0.0f);
    }
    return fog;
}

// Draws a volumetric fog into its two pictures, as a camera sees it that looks at its middle, and adds it to those that the view draws.
// The first picture has the noise on the back of the model in its alpha, for a camera in the fog, and that on its front in its color, for one outside. The second one, half as
// large, has the light on it. A fog that is too far away, or that the layered fog around the camera hides, gets none.
void RS_volumetricFogDrawPictures(VolumetricFog *fog)
{
    int view = current_view_number;
    VolumetricFogs *fogs = volumetric_fogs;
    ViewCamera *camera = RS_viewGet(view)->camera;
    VolumetricFogView *fog_view = &fog->views[view];
    Vec3 eye;
    Vec3 way;
    Matrix34 matrix;
    float projection[4][4];

    RS_mtxGetColumn(&fog->position, 3, *fog->matrix);
    fog_view->distance = RS_vec3Distance(&fog->position, &camera->draw_position);

    float part = fog_view->distance / fog->radius;

    fog_view->is_inside = part <= 1.0f;

    float distance = RS_vec3Distance(&camera->position, &fog->position);
    float least = fog->radius * 2.0f;
    int is_near;

    if (distance < least) {
        distance = least;
        is_near = 1;
    } else {
        is_near = 0;
    }

    float angle = RS_toDegrees(fn_8003D55C(fog->radius / distance) * 2.0f);
    float near = distance - fog->radius;
    float far = distance + fog->radius;

    RS_mtx44Perspective(projection, tanf(angle * 0.0087266462f), 1.0f, near, far);
    RS_mtxLightPerspective(fog_view->texture_matrix, tanf(angle * 0.0087266462f), 1.0f, 0.49f, -0.49f, 0.5f, 0.5f);

    // It fades out over a quarter of fade_distance, and in the layered fog.
    float edge = RS_vec3Distance(&fog->position, &camera->draw_position) - fog->radius;

    if (edge >= fog->fade_distance) {
        float faded = (edge - fog->fade_distance) / (fog->fade_distance * 0.25f);

        if (faded > 1.0f)
            faded = 1.0f;
        fog_view->alpha = (unsigned char)((1.0f - faded) * 255.0f);
        if (!fog_view->alpha) {
            if (fog_view->pictures.density_pixels)
                RS_volumetricFogPicturesFree(&fog_view->pictures);
            return;
        }
    } else {
        fog_view->alpha = 255;
    }
    fog_view->alpha = (unsigned char)(fog_view->alpha * (1.0f - current_layered_fog->inside[view]));
    if (!fog_view->alpha)
        return;
    if (!fog_view->pictures.density_pixels)
        RS_volumetricFogPicturesCreate(&fog_view->pictures, fog->settings.size);
    fog_view->next = fogs->first[view];
    fogs->first[view] = fog;

    // From where the pictures see it. A camera that is nearer than two times the radius is moved back to there. In the fog it looks the way that the view does, and on the way
    // out it turns to the middle of the fog.
    way.RS_setDifference(fog->position, camera->draw_position);
    fn_8003EEF8(&way);

    float outside = RS_clamp((part - 1.0f) * 5.0f, 0.0f, 1.0f);

    fog_view->fade = (unsigned char)(RS_smoothStep(outside) * 255.0f);
    if (is_near) {
        Vec3 forward;

        if (way.RS_dot(camera->forward[0]) < 0.0f)
            forward.RS_setNegative(way);
        else
            forward = way;
        RS_vec3Lerp(&way, &forward, &camera->forward[0], outside);
        fn_8003EEF8(&way);
        eye.RS_setAlong(fog->position, way, fog->radius * -2.0f);
    } else {
        eye = camera->position;
    }
    RS_mtxLookAt(fog_view->view_matrix, &eye, &camera->up[0], &fog->position, 0);

    Viewport *viewport = fogs->viewport;

    // The first picture: the noise at one place, multiplied with that at the other.
    RS_viewportSetPixelFormat(viewport, PIXELS_RGBA6_DEPTH_24);
    RS_viewportSetRect(viewport, 0, 0, fog->settings.size, fog->settings.size, 0);
    viewport->has_border = 1;
    RS_viewportPushProjection(viewport, projection, 0, 1);
    RS_viewportPush(viewport, 0, 0);
    RS_materialPrepareDraw(0);
    RS_materialSetupDraw(fogs->materials[0], &render_state->white, 0, 0, DRAW_PLAIN, 0, 0.0f, 0);
    RS_gfxSetDepth(PASSES_ALWAYS, 0);
    RS_volumetricFogLoadNoiseMatrices(fog);
    fn_7F63A210(RS_materialGetTexture(&fog->model->materials->materials[0], 0), 0);
    fn_7F63A210(&shadow_textures->ramp, 1); // UNUSED: no stage reads it
    GXSetNumTexGens(2);
    GXSetTexCoordGen2(0, COORDS_BY_2X4, COORDS_OF_TEXTURE_0, TEXTURE_MATRIX_1, 0, SECOND_MATRIX_NONE);
    GXSetTexCoordGen2(1, COORDS_BY_2X4, COORDS_OF_TEXTURE_0, TEXTURE_MATRIX_2, 0, SECOND_MATRIX_NONE);
    GXSetNumTevStages(3);
    fn_7F63B978(0, 0, 0, CHANNEL_NONE);
    fn_7F63B978(1, 1, 0, CHANNEL_NONE);
    fn_7F63B978(2, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, CHANNEL_NONE);
    setTevColor(0, GX_CC_ZERO, GX_CC_TEXC, GX_CC_TEXC, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    setTevColor(1, GX_CC_ZERO, GX_CC_TEXC, GX_CC_TEXC, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVREG0);
    setTevColor(2, GX_CC_ZERO, GX_CC_CPREV, GX_CC_C0, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    setTevAlphaSwap(0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_TEXA, 0, 0, 1, 0, GX_TEVREG0, GX_TEV_SWAP1);
    setTevAlphaSwap(1, GX_CA_ZERO, GX_CA_A0, GX_CA_TEXA, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV, GX_TEV_SWAP1);
    setTevAlpha(2, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_APREV, 0, 0, 1, 0, GX_TEVPREV);
    PSMTXConcat(matrix, fog_view->view_matrix, *fog->matrix);
    if (fog_view->is_inside || fog_view->fade < 255) {
        RS_viewportSetWritesColor(viewport, 0);
        RS_viewportSetWritesAlpha(viewport, 1);
        RS_gfxSetCullMode(HIDE_FRONT_SIDES);
        RS_miniInstanceDraw(fog->model, matrix, 0, FOG_MODEL_FLAGS, DRAW_PLAIN, 0);
    }
    if (!fog_view->is_inside) {
        RS_viewportSetWritesColor(viewport, 1);
        RS_viewportSetWritesAlpha(viewport, 0);
        RS_gfxSetCullMode(HIDE_BACK_SIDES);
        RS_miniInstanceDraw(fog->model, matrix, 0, FOG_MODEL_FLAGS, DRAW_PLAIN, 0);
    }
    RS_viewportSetWritesColor(viewport, 1);
    RS_viewportSetWritesAlpha(viewport, 1);
    RS_viewportCopyToTexture(viewport, &fog_view->pictures.density, COPY_CLEARS_ALL, COPY_FORMAT_OF_TEXTURE, 0);
    RS_viewportPop(viewport);

    // The second picture: the light, and VolumetricFogSettings::fresnel where the noise is weak. Near the edge of the fog the back is mixed into the front.
    RS_viewportSetPixelFormat(viewport, PIXELS_RGB8_DEPTH_24);
    RS_materialSetupDraw(fogs->materials[1], &render_state->white, 0, 0, DRAW_PLAIN, 0, 0.0f, 0);
    RS_volumetricFogSetupLights(fog, view, fog_view->view_matrix, GX_TEVREG2);
    GXSetNumTexGens(1);
    GXSetTexCoordGen2(0, COORDS_BY_2X4, COORDS_OF_TEXTURE_0, TEXTURE_MATRIX_1, 0, SECOND_MATRIX_NONE);
    fn_7F63B978(0, 0, 0, CHANNEL_BOTH_0);
    setTevColor(0, GX_CC_C2, GX_CC_ZERO, GX_CC_TEXC, GX_CC_RASC, 0, 0, 1, 0, GX_TEVPREV);
    setTevAlpha(0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_A0, 0, 0, 1, 0, GX_TEVPREV);
    RS_viewportSetRect(viewport, 0, 0, fog->settings.size / 2, fog->settings.size / 2, 0);
    viewport->has_border = 0;
    RS_viewportPush(viewport, 0, 0);
    setTevRegisterAlpha(GX_TEVREG0, 255);
    RS_gfxSetCullMode(fog_view->is_inside ? HIDE_FRONT_SIDES : HIDE_BACK_SIDES);
    RS_miniInstanceDraw(fog->model, matrix, 0, FOG_MODEL_FLAGS, DRAW_PLAIN, 0);
    if (fog_view->is_inside || fog_view->fade < 255) {
        setTevRegisterAlpha(GX_TEVREG0, 255 - fog_view->fade);
        RS_gfxSetCullMode(HIDE_FRONT_SIDES);
        RS_miniInstanceDraw(fog->model, matrix, 0, FOG_MODEL_FLAGS, DRAW_PLAIN, 0);
    }
    RS_viewportCopyToTexture(viewport, &fog_view->pictures.light, fog->settings.blurs_color ? COPY_CLEARS_ALL | COPY_FILTERS : COPY_CLEARS_ALL, COPY_FORMAT_OF_TEXTURE, 0);
    RS_viewportPopProjection(viewport, 0);
    RS_viewportPop(viewport);
    RS_renderStateForgetMaterial(0);
}

// Sets the texture matrices for volumetric fog in the view that is drawn now: where a point is in the pictures of the fog, the rim of its model, which gets
// thicker with the distance, and the mask, which is narrower near by. only_pictures: only the first one.
void RS_volumetricFogLoadMatrices(VolumetricFog *fog, int only_pictures)
{
    int view = current_view_number;
    ViewCamera *camera = RS_viewGet(view)->camera;
    Matrix34 &facing = camera->facing_matrix[0];
    VolumetricFogView *fog_view = &fog->views[view];
    Matrix34 to_world;
    Matrix34 screen;

    PSMTXConcat(to_world, fog_view->view_matrix, facing);
    PSMTXConcat(screen, fog_view->texture_matrix, to_world);
    GXLoadTexMtxImm(screen, SECOND_MATRIX_14, MATRIX_IS_3X4);

    if (only_pictures)
        return;

    float rim_y;

    if (fog->settings.auto_rim_scale_d != 0.0f) {
        rim_y = RS_min(fog_view->distance / fog->settings.auto_rim_scale_d, 1.0f);
        rim_y = rim_y * fog->settings.auto_rim_scale_y + fog->settings.rim_scale_y;
    } else {
        rim_y = fog->settings.rim_scale_y;
    }

    Matrix34 mask;
    Matrix34 rim;
    Matrix34 result;
    Vec3 direction;
    Vec3 side;
    Vec3 up;
    Matrix34 look;
    Matrix34 rim_look;
    Matrix34 from_middle; // for the mask: which way a point lies from the middle of the fog, seen from the camera

    RS_memClear(rim, sizeof(rim));
    rim[0][0] = fog->settings.rim_scale_x;
    rim[1][1] = rim_y;
    rim[1][3] = 0.5f;
    rim[0][3] = 0.5f;
    rim[2][3] = 1.0f;

    direction.RS_setDifference(fog->position, camera->draw_position);
    RS_vec3Normalize(&direction);
    RS_vec3Cross(&side, &direction, &y_vector);
    RS_vec3Normalize(&side);
    RS_vec3Cross(&up, &side, &direction);
    RS_mtxLookAt(look, &camera->draw_position, &up, &fog->position, 0);
    PSMTXConcat(rim_look, rim, look);
    PSMTXConcat(result, rim_look, facing);
    GXLoadTexMtxImm(result, SECOND_MATRIX_18, MATRIX_IS_3X4);

    RS_memClear(mask, sizeof(mask));
    float nearness = fog_view->distance / fog->radius;
    nearness = 0.5f - RS_clamp(nearness - 1.3f, 0.0f, 0.5f);
    float shrink = nearness * 0.7f;
    float mask_x = RS_max(fog->settings.pos_rim_scale_x - shrink, 0.1f);
    float mask_y = RS_max(fog->settings.pos_rim_scale_y - shrink, 0.1f);

    mask[0][0] = 0.5f / mask_x;
    mask[1][1] = -0.5f / mask_y;
    mask[0][3] = 0.5f;
    mask[1][3] = 0.5f;
    mask[2][3] = 1.0f;
    GXLoadTexMtxImm(mask, SECOND_MATRIX_19, MATRIX_IS_3X4);

    PSMTXConcat(from_middle, look, *fog->matrix);
    from_middle[0][3] = from_middle[1][3] = from_middle[2][3] = 0.0f;
    GXLoadTexMtxImm(from_middle, TEXTURE_MATRIX_9, MATRIX_IS_3X4);
}

// Adds the stages that put the pictures of a volumetric fog on its model, for a camera outside of it. The alpha comes from how thick the fog is at each pixel
// (PictureMemory::alpha_texture, from RS_volumetricFogDrawInside; without it an eighth everywhere) and from the noise: thickness * 8 * (1 - noise) + (thickness - thin_factor) * 2.
// The mask, the fade near the fog and the rim make it less.
void RS_volumetricFogAddStages(VolumetricFog *fog, StageCounters *counters)
{
    int stage = counters->tev_stage;
    int density_stage = stage + 1;
    int edge_stage = stage + 2;
    int sum_stage = stage + 3;
    int mask_stage = stage + 4;
    int light_stage = stage + 5;
    int rim_stage = stage + 6;
    int map = counters->texture_map;
    VolumetricFogs *fogs = volumetric_fogs;
    VolumetricFogView *fog_view = &fog->views[current_view_number];

    RS_volumetricFogLoadMatrices(fog, 0);

    int density_coord = RS_stageCountersAddTexCoord(counters, COORDS_BY_3X4, COORDS_OF_POSITION, 0, 0, SECOND_MATRIX_14);
    int light_coord = RS_stageCountersAddTexCoord(counters, COORDS_BY_3X4, COORDS_OF_POSITION, 0, 0, SECOND_MATRIX_14);
    int mask_coord = RS_stageCountersAddTexCoord(counters, COORDS_BY_3X4, COORDS_OF_POSITION, TEXTURE_MATRIX_9, 1, SECOND_MATRIX_19);
    int rim_coord = RS_stageCountersAddTexCoord(counters, COORDS_BY_3X4, COORDS_OF_NORMAL, TEXTURE_MATRIX_0, 1, SECOND_MATRIX_18);
    int screen_coord = RS_stageCountersAddTexCoord(counters, COORDS_BY_3X4, COORDS_OF_POSITION, 0, 0, SECOND_MATRIX_15);

    fn_7F63A210(&fog_view->pictures.density, map);
    fn_7F63A210(&fog_view->pictures.light, map + 1);
    fn_7F63A210(&fogs->mask, map + 2);
    fn_7F63A210(&post_fx->alpha_texture, map + 3);
    fn_7F63A210(&fogs->rims[fog->settings.rim], map + 4);
    fn_7F63B978(stage, screen_coord, map + 3, CHANNEL_NONE);
    fn_7F63B978(density_stage, density_coord, map, CHANNEL_NONE);
    fn_7F63B978(edge_stage, screen_coord, map + 3, CHANNEL_NONE);
    fn_7F63B978(sum_stage, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, CHANNEL_NONE);
    fn_7F63B978(mask_stage, mask_coord, map + 2, CHANNEL_NONE);
    fn_7F63B978(light_stage, light_coord, map + 1, CHANNEL_NONE);
    fn_7F63B978(rim_stage, rim_coord, map + 4, CHANNEL_NONE);
    setTevColor(stage, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    setTevColor(density_stage, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    setTevColor(edge_stage, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    setTevColor(sum_stage, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    setTevColor(mask_stage, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    setTevColor(light_stage, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_TEXC, 0, 0, 1, 0, GX_TEVPREV);
    // BUG: these are inputs for the alpha. For the color 7 is the alpha of register 2 and not 0; it does not matter, as it is never the first stage.
    setTevColor(rim_stage, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, RS_previousAlpha(rim_stage), 0, 0, 1, 0, GX_TEVPREV);
    setTevRegisterAlpha(GX_TEVREG1, fog->settings.thin_factor);
    setTevRegisterAlpha(GX_TEVREG2, fog_view->fade);

    int thickness = GX_CA_KONST;

    if (current_view->viewport->pixel_format == PIXELS_RGBA6_DEPTH_24 && !fog->settings.no_density)
        thickness = GX_CA_TEXA;
    RS_setConstantAlpha(stage, ALPHA_CONSTANT_1_8);
    setTevAlpha(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, thickness, 0, 0, 1, 2, GX_TEVPREV);
    setTevAlphaSwap(density_stage, GX_CA_APREV, GX_CA_ZERO, GX_CA_TEXA, GX_CA_ZERO, 0, 0, 1, 1, GX_TEVPREV, GX_TEV_SWAP1);
    RS_setConstantAlpha(edge_stage, ALPHA_CONSTANT_1_8);
    setTevAlpha(edge_stage, GX_CA_A1, GX_CA_ZERO, GX_CA_ZERO, thickness, 0, 1, 1, 1, GX_TEVREG0);
    setTevAlpha(sum_stage, GX_CA_APREV, GX_CA_ZERO, GX_CA_ZERO, GX_CA_A0, 0, 0, 1, 0, GX_TEVPREV);
    setTevAlpha(mask_stage, GX_CA_ZERO, GX_CA_TEXA, GX_CA_APREV, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    setTevAlpha(light_stage, GX_CA_ZERO, GX_CA_APREV, GX_CA_A2, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    setTevAlpha(rim_stage, GX_CA_ZERO, GX_CA_TEXA, GX_CA_APREV, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    RS_stageCountersAdd(counters, 7, 0, 5, 0);
    if (fog_view->alpha < 255) {
        stage = counters->tev_stage;
        fn_7F63B978(stage, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, CHANNEL_NONE);
        setTevColor(stage, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, RS_previousAlpha(stage), 0, 0, 1, 0, GX_TEVPREV); // the same mistake
        fn_7F63B784(stage, ALPHA_CONSTANT_K0_A);
        RS_setHasConstantAlpha(stage, 1);
        setTevAlpha(stage, GX_CA_ZERO, GX_CA_APREV, GX_CA_KONST, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
        RS_constantColorSetAlpha(0, fog_view->alpha);
        RS_stageCountersAdd(counters, 1, 0, 0, 0);
    }
}

// Draws the volumetric fogs of a view, the farthest first. With the camera outside of a fog, its model is drawn as well, with the pictures of the fog on it
// (RS_volumetricFogAddStages, by RenderState::fog).
void RS_volumetricFogsDraw(int view)
{
    VolumetricFogs *fogs = volumetric_fogs;
    VolumetricFog *fog = fogs->first[view];

    if (!fog)
        return;

    unsigned int count = 0;
    unsigned int i;

    while (fog) {
        fogs->sorted[count++] = fog;
        fog = fog->views[view].next;
    }
    for (i = 0; i < count; i++) {
        for (unsigned int j = i + 1; j < count; j++) {
            VolumetricFog *first = fogs->sorted[i];
            VolumetricFog *second = fogs->sorted[j];

            if (first->views[view].distance < second->views[view].distance) {
                fogs->sorted[i] = second;
                fogs->sorted[j] = first;
            }
        }
    }
    RS_lightsUseNone();
    for (i = 0; i < count; i++) {
        fog = fogs->sorted[i];
        RS_volumetricFogDrawInside(fog, view);
        if (!fog->views[view].is_inside) {
            Matrix34 matrix;

            PSMTXConcat(matrix, current_view->camera->view_matrix[0], *fog->matrix);
            render_state->fog = fog;
            RS_renderStateForgetMaterial(0);
            RS_miniInstanceDraw(fog->model, matrix, 0, 1 | INSTANCE_FLAG_IN_VIEW | INSTANCE_FLAG_AT_ONCE, DRAW_WITHOUT_FOG_LAYERS, 0); // 1: the lights stay as they are
            render_state->fog = 0;
        }
    }
}

// Sets up the colors of a volumetric fog: the ambient light, the first light of the view as one from far away, and the color of its rim in a register.
void RS_volumetricFogSetupLights(VolumetricFog *fog, int view, Matrix34 view_matrix, int tev_register)
{
    Vec3 directions[2];
    Vec3 place;
    LightObject light;
    Color colors[2];

    RS_memClear(&light, sizeof(light));
    RS_lightsFindDirectional(1, view, 2, directions, colors, 1);
    fn_8003E8E0(&place, view_matrix, &directions[0]);
    place.RS_scaleBy(-1e10f);
    fn_7F639344(&light, place.u.values[0], place.u.values[1], place.u.values[2]);
    fn_7F6390E4(&light, 0.0f, SPOT_OFF);
    fn_7F639274(&light, 0.0f, 0.0f, DISTANCE_OFF);
    fn_7F639370(&light, fog->settings.directional);
    RS_lightsUseOnly(&light, 0);
    GXSetChanAmbColor(CHANNEL_COLOR_0, fog->settings.ambient);
    setTevRegister(tev_register, fog->settings.fresnel);
}

// Sets up the graphics chip for writing how far away something is into the alpha of the picture: from 0 at near to 1 at far.
void RS_volumetricFogSetupDrawDistances(float near, float far)
{
    RS_shadingResetMaterial(shading_state);

    float range = near - far;

    GXSetNumTexGens(2);
    GXSetTexCoordGen2(0, COORDS_BY_3X4, COORDS_OF_POSITION, 0, 0, SECOND_MATRIX_19);
    GXSetTexCoordGen2(1, COORDS_BY_2X4, COORDS_OF_TEXTURE_0, TEXTURE_MATRIX_NONE, 0, SECOND_MATRIX_NONE);
    GXSetNumTevStages(1);
    fn_7F63B978(0, 0, 0, CHANNEL_NONE);
    fn_7F63B978(1, 1, 1, CHANNEL_NONE);
    fn_7F63A210(&shadow_textures->ramp, 0);
    setTevColor(0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    setTevColor(1, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    setTevAlpha(0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_TEXA, 0, 0, 1, 0, GX_TEVPREV);
    // UNUSED: the second stage, which would leave out what has less than this in a second texture. Only one stage is on.
    setTevRegisterAlpha(GX_TEVREG0, 160);
    setTevAlphaOperation(1, GX_CA_TEXA, GX_CA_A0, GX_CA_APREV, GX_CA_ZERO, 0, GX_TEV_COMP_A8_GT, 1, 0, GX_TEVPREV);
    GXSetNumChans(0);
    fn_7F63965C(CHANNEL_BOTH_0, 0, COLOR_OF_REGISTER, COLOR_OF_REGISTER, 0, DIFFUSE_NONE, FALLOFF_NONE);
    fn_7F63965C(CHANNEL_BOTH_1, 0, COLOR_OF_REGISTER, COLOR_OF_REGISTER, 0, DIFFUSE_NONE, FALLOFF_NONE);
    GXSetAlphaCompare(PASSES_ALWAYS, 0, ALPHA_TESTS_BOTH, PASSES_ALWAYS, 0);
    GXSetBlendMode(GX_BM_NONE, GX_BL_ZERO, GX_BL_ZERO, LOGIC_OLD);
    GXSetZCompLoc(0);
    GXSetZMode(1, PASSES_IF_LESS_OR_EQUAL, 0);

    Matrix34 matrix;

    RS_memClear(matrix, sizeof(matrix));
    matrix[2][3] = 1.0f;
    matrix[0][2] = 1.0f / range;
    matrix[0][3] = near / range;
    GXLoadTexMtxImm(matrix, SECOND_MATRIX_19, MATRIX_IS_3X4);
}

// Draws the objects that are in or near a volumetric fog, for their distances: the players and what is drawn with and without the targeting computer.
void RS_volumetricFogDrawObjectDistances(VolumetricFog *fog)
{
    int types[] = {GRP_PLAYER, GRP_DRAW_IN_TGT_COMP, GRP_DRAW_NOT_IN_TGT_COMP};
    ObjectIterator iterator;

    GXSetCullMode(HIDE_NO_SIDES);
    RS_impostorsRunCommand(IMPOSTORS_BEGIN_FLAT, 255);
    for (unsigned int i = 0; i < 3; i++) {
        for (int handle = RS_objectIterFirst(types[i], &iterator); handle != NO_HANDLE; handle = RS_objectIterNext(&iterator)) {
            WObject *object = RS_handleResolve(handle);
            const Sphere *sphere = object->RS_getSphere();

            if (sphere && RS_vec3Distance(&sphere->center, &fog->position) < fog->radius * 1.2f + sphere->radius
                && RS_sphereInView(&sphere->center, sphere->radius, &current_view->camera->planes))
                object->RS_draw(10);
        }
    }
    RS_impostorsRunCommand(IMPOSTORS_FLUSH, 255);
    RS_impostorsRunCommand(IMPOSTORS_END_FLAT, 255);
    GXSetNumTevStages(1);
    GXSetAlphaCompare(PASSES_ALWAYS, 0, ALPHA_TESTS_BOTH, PASSES_ALWAYS, 0);
}

// Sets up the graphics chip for drawing the pictures of a volumetric fog over the view of a camera that is in it, or near its edge. texture: how thick the fog is at each
// pixel, if has_distances.
void RS_volumetricFogSetupDrawInside(VolumetricFog *fog, TextureObject *texture, int view, int has_distances)
{
    RS_shadingResetMaterial(shading_state);
    RS_volumetricFogLoadMatrices(fog, 1);
    GXSetTexCoordGen2(0, COORDS_BY_3X4, COORDS_OF_POSITION, 0, 0, SECOND_MATRIX_15);
    GXSetTexCoordGen2(1, COORDS_BY_3X4, COORDS_OF_POSITION, 0, 0, SECOND_MATRIX_14);
    GXSetTexCoordGen2(2, COORDS_BY_3X4, COORDS_OF_POSITION, 0, 0, SECOND_MATRIX_14);
    fn_7F63A210(texture, 0);
    fn_7F63A210(&fog->views[view].pictures.density, 1);
    fn_7F63A210(&fog->views[view].pictures.light, 2);
    fn_7F63B978(0, 0, 0, CHANNEL_NONE);
    fn_7F63B978(1, 1, 1, CHANNEL_NONE);
    fn_7F63B978(2, 2, 2, CHANNEL_NONE);
    setTevColor(0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    setTevColor(1, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    setTevColor(2, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_TEXC, 0, 0, 1, 0, GX_TEVPREV);
    // The alpha: how thick the fog is (or half) times inside_strength * 4, times the noise on its back, and less the farther the camera is outside.
    fn_7F63B784(0, ALPHA_CONSTANT_1_2);
    setTevAlpha(0, GX_CA_ZERO, has_distances ? GX_CA_TEXA : GX_CA_KONST, GX_CA_A1, GX_CA_ZERO, 0, 0, 1, 2, GX_TEVPREV);
    setTevAlpha(1, GX_CA_ZERO, GX_CA_APREV, GX_CA_TEXA, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    setTevAlpha(2, GX_CA_ZERO, GX_CA_A0, GX_CA_APREV, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    setTevRegisterAlpha(GX_TEVREG0, 255 - fog->views[view].fade);
    setTevRegisterAlpha(GX_TEVREG1, fog->settings.inside_strength);
    fn_7F63965C(CHANNEL_BOTH_0, 0, COLOR_OF_REGISTER, COLOR_OF_REGISTER, 0, DIFFUSE_NONE, FALLOFF_NONE);
    fn_7F63965C(CHANNEL_BOTH_1, 0, COLOR_OF_REGISTER, COLOR_OF_REGISTER, 0, DIFFUSE_NONE, FALLOFF_NONE);
    GXSetAlphaCompare(PASSES_ALWAYS, 0, ALPHA_TESTS_BOTH, PASSES_ALWAYS, 0);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, LOGIC_BLACK);
    GXSetZCompLoc(1);

    StageCounters counters;

    RS_stageCountersClear(&counters);
    counters.tev_stage = 3;
    counters.tex_coord = 3;
    counters.texture_map = 3;
    RS_effectAddFogStages(&counters, 4, 0);
    RS_stageCountersApply(&counters);
}

// Draws its model, only as a shape.
inline void RS_drawFogModel(VolumetricFog *fog, Matrix34 view_matrix)
{
    Matrix34 matrix;

    PSMTXConcat(matrix, view_matrix, *fog->matrix);
    RS_miniInstanceDraw(fog->model, matrix, 0, FOG_MODEL_FLAGS, DRAW_PLAIN, 0);
}

// First makes PictureMemory::alpha_texture, if the picture has an alpha for that and the fog's settings don't turn it off: how thick the fog is at each pixel. That is how far away its
// back or an object in front of that is, less how far away its front is. Then draws the fog over the view, for a camera that is in it, or near its edge.
void RS_volumetricFogDrawInside(VolumetricFog *fog, int view)
{
    Viewport *viewport = current_view->viewport;
    ViewCamera *camera = current_view->camera;
    TextureObject &texture = post_fx->alpha_texture;
    int has_distances;

    if (viewport->pixel_format == PIXELS_RGBA6_DEPTH_24 && !fog->settings.no_density) {
        float distance = RS_vec3Distance(&fog->position, &camera->draw_position);
        float near = distance - fog->radius;
        float far = distance + fog->radius;

        RS_viewportSetWritesColor(viewport, 0);
        RS_viewportSetWritesAlpha(viewport, 1);
        RS_volumetricFogSetupDrawDistances(near, far);
        RS_volumetricFogDrawObjectDistances(fog);
        GXSetCullMode(HIDE_FRONT_SIDES);
        RS_drawFogModel(fog, camera->view_matrix[0]);
        GXSetBlendMode(GX_BM_SUBTRACT, GX_BL_ZERO, GX_BL_ZERO, LOGIC_OLD);
        GXSetCullMode(HIDE_BACK_SIDES);
        RS_drawFogModel(fog, camera->view_matrix[0]);
        RS_viewportCopyToTexture(viewport, &texture, COPY_CLEARS_ALPHA, GX_CTF_A8, 0); // only the alpha
        RS_viewportSetWritesColor(viewport, 1);
        RS_viewportSetWritesAlpha(viewport, 0);
        has_distances = 1;
    } else {
        has_distances = 0;
    }
    if (fog->views[view].fade < 255) {
        Matrix34 &view_matrix = camera->view_matrix[0];

        GXSetZMode(0, PASSES_ALWAYS, 0);
        RS_volumetricFogSetupDrawInside(fog, &texture, view, has_distances);
        GXSetCullMode(HIDE_FRONT_SIDES);
        RS_drawFogModel(fog, view_matrix);
        fn_7F63B784(0, ALPHA_CONSTANT_1);
    }
}

// Frees what all volumetric fogs share.
void RS_volumetricFogsFree()
{
    VolumetricFogs *fogs = volumetric_fogs;

    delete fogs->viewport;
    RS_memFree(fogs->materials[0]);
    RS_memFree(fogs);
    volumetric_fogs = 0;
}

// Before a frame is drawn: no volumetric fogs in any view.
void RS_volumetricFogsStartFrame()
{
    VolumetricFogs *fogs = volumetric_fogs;

    if (!fogs)
        return;
    for (unsigned int i = 0; i < 2; i++)
        fogs->first[i] = 0;
}

extern "C" {

// Frees a volumetric fog. The shared textures have no memory of their own: the next fog that uses one makes it ready again (RS_volumetricFogCreate).
void RS_volumetricFogFree(VolumetricFog *fog)
{
    VolumetricFogs *fogs = volumetric_fogs;

    fogs->rim_uses[fog->settings.rim]--;
    fogs->mask_uses--;
    for (unsigned int i = 0; i < 2; i++) {
        VolumetricFogView *fog_view = &fog->views[i];

        if (fog_view->pictures.density_pixels)
            RS_volumetricFogPicturesFree(&fog_view->pictures);
    }
    RS_memFree(fog);
}

// Frees the pictures of a volumetric fog for the view that is drawn now.
void RS_volumetricFogFreeViewPictures(VolumetricFog *fog)
{
    VolumetricFogView *fog_view = &fog->views[current_view_number];

    if (fog_view->pictures.density_pixels)
        RS_volumetricFogPicturesFree(&fog_view->pictures);
}

}

// Moves the noise of a volumetric fog: its texture is read at two places, which go to the side at different speeds. At the second one it repeats twice as often.
void RS_volumetricFogLoadNoiseMatrices(VolumetricFog *fog)
{
    float time = shading_state->time;
    float first_speed = fog->settings.rotation_speed * 0.051f;
    float second_speed = fog->settings.rotation_speed * 0.033f;
    float first = time * first_speed + fog->noise_offset;
    float second = time * second_speed + fog->noise_offset;
    Matrix34 matrix;

    RS_mtxFromTranslation(matrix, RS_remainder(first, 1.0f), 0.0f, 0.0f);
    GXLoadTexMtxImm(matrix, TEXTURE_MATRIX_1, MATRIX_IS_2X4);
    RS_mtxFromScaleFactors(matrix, 2.0f, 1.0f, 0.0f);
    fn_8003ED90(matrix, RS_remainder(second, 1.0f), 0.0f, 0.0f);
    GXLoadTexMtxImm(matrix, TEXTURE_MATRIX_2, MATRIX_IS_2X4);
}

// Makes the two empty pictures of a volumetric fog in one view. size: how wide and high the first one is; the second one is half as large.
void RS_volumetricFogPicturesCreate(VolumetricFogPictures *pictures, unsigned int size)
{
    unsigned int half = size / 2;

    pictures->density_pixels = RS_memAlloc(size * size * 2, 14);
    fn_7F63999C(&pictures->density, pictures->density_pixels, size, size, GX_TF_IA8, WRAP_CLAMP, WRAP_CLAMP, 0);
    pictures->light_pixels = RS_memAlloc(half * half * 16, 14); // four times as much as its 4 bytes for each point need
    fn_7F63999C(&pictures->light, pictures->light_pixels, half, half, GX_TF_RGBA8, WRAP_CLAMP, WRAP_CLAMP, 0);
}

// Frees the pictures of a volumetric fog in one view.
void RS_volumetricFogPicturesFree(VolumetricFogPictures *pictures)
{
    RS_textureCacheRemoveTexture(&pictures->density);
    RS_textureCacheRemoveTexture(&pictures->light);
    RS_memFreeLater(pictures->density_pixels, 5);
    RS_memFreeLater(pictures->light_pixels, 5);
    pictures->light_pixels = 0;
    pictures->density_pixels = 0;
}
