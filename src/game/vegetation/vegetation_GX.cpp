#include "effects/marks.h"
#include "graphics/display_list.h"
#include "graphics/image.h"
#include "graphics/side_pictures.h"
#include "graphics/view.h"
#include "graphics_library.h"
#include "levels/level.h"
#include "models/model.h"
#include "portals/portals.h"
#include "shading/chip_lights.h"
#include "shading/layered_fog.h"
#include "shading/light_set.h"
#include "shading/projected_light.h"
#include "shading/tev.h"
#include "vegetation/vegetation.h"
#include "graphics_numbers.h"

// What all materials made here have but the one of the shadows: only the lights of a list shine on them, and what is not above the lowest alpha is left out
enum { OWN_MATERIAL_FLAGS = MATERIAL_UNLIT | MATERIAL_ALPHA_TESTED | MATERIAL_KEEPS_LIGHTS };

// Sets up the materials that the vegetation makes itself, and which lights it gets.
void RS_vegetationInitMaterials(GAME *level)
{
    TextureObject *texture;

    current_vegetation.light_set = level->light_set ? level->light_set : 1;
    current_vegetation.decoration_light_set = level->decoration_light_set ? level->decoration_light_set : 1;
    RS_memClear(current_vegetation.materials, VEGETATION_MATERIAL_COUNT * sizeof(Material));

    if (current_vegetation.trees) {
        texture = current_vegetation.tree_pictures->pictures[0]->textures;

        RS_vegetationInitMaterial(VEGETATION_MATERIAL_TREES, MATERIAL_KIND_TEXTURE, OWN_MATERIAL_FLAGS, texture, 1, 0);
        RS_vegetationInitMaterial(VEGETATION_MATERIAL_TREES_MIXED, MATERIAL_KIND_TWO_TEXTURES, OWN_MATERIAL_FLAGS, texture, 2, 0);
        if (current_vegetation.leaves_shader != 255) {
            TextureObject *leaves = RS_materialGetTexture(&RS_modelInstanceGetMaterials((int)current_vegetation.trees->model)->materials[current_vegetation.leaves_shader], 0);

            RS_vegetationInitMaterial(VEGETATION_MATERIAL_LEAVES, MATERIAL_KIND_TEXTURE, OWN_MATERIAL_FLAGS, leaves, 1, 0);
        }
    }

    if (current_vegetation.ferns && current_vegetation.fern_pictures) {
        texture = current_vegetation.fern_pictures->pictures[0]->textures;

        RS_vegetationInitMaterial(VEGETATION_MATERIAL_FERNS, MATERIAL_KIND_TEXTURE, OWN_MATERIAL_FLAGS, texture, 1, 0);
        RS_vegetationInitMaterial(VEGETATION_MATERIAL_FERNS_MIXED, MATERIAL_KIND_TWO_TEXTURES, OWN_MATERIAL_FLAGS, texture, 2, 0);
        if (current_vegetation.settings->fern_layer) {
            TextureFile *file = RS_textureFind("fernlayer", 0);
            texture = RS_materialGetTexture(&current_vegetation.materials[VEGETATION_MATERIAL_FERN_LAYER], 0);

            RS_textureInitFromFile(texture, 0, file, 0, 1, RS_lodBiasesGet()->color_bias);
            RS_vegetationInitMaterial(VEGETATION_MATERIAL_FERN_LAYER, MATERIAL_KIND_TEXTURE, OWN_MATERIAL_FLAGS, texture, 1, 128);
        }
    }

    if (current_vegetation.settings->canopy) {
        TextureFile *file = RS_textureFind("forestcanopy", 0);
        texture = RS_materialGetTexture(&current_vegetation.materials[VEGETATION_MATERIAL_CANOPY], 0);

        RS_textureInitFromFile(texture, 0, file, 0, 1, RS_lodBiasesGet()->color_bias);
        // Its alpha comes from a light: RS_vegetationSetupCanopy
        RS_vegetationInitMaterial(VEGETATION_MATERIAL_CANOPY, MATERIAL_KIND_TEXTURE,
                                  OWN_MATERIAL_FLAGS | MATERIAL_HAS_VERTEX_ALPHA | MATERIAL_BLENDED_ALPHA_TESTED | MATERIAL_OTHER_ALPHA, texture, 1, 0);
    }

    if (current_vegetation.ferns && current_vegetation.fern_pictures) {
        RS_vegetationInitMaterial(VEGETATION_MATERIAL_SHADOWS, MATERIAL_KIND_TEXTURE,
                                  MATERIAL_UNLIT | MATERIAL_KEEPS_DEPTH | MATERIAL_BLENDED | MATERIAL_BLACK | MATERIAL_KEEPS_LIGHTS,
                                  current_vegetation.fern_pictures->pictures[0]->textures, 1, 0);
        current_vegetation.materials[VEGETATION_MATERIAL_SHADOWS].color.a = 130;
    }
}

// Before the layer of ferns that covers the ground is drawn: sets up the graphics chip for it.
void RS_vegetationSetupFernLayer()
{
    RS_materialPrepareDraw(0);
    RS_lightsUseGlobal();

    float (*view_matrix)[4] = current_view->camera->view_matrix[0];

    GXSetCurrentMtx(POSITION_MATRIX_0);
    GXLoadPosMtxImm(view_matrix, POSITION_MATRIX_0);
    GXSetVtxAttrFmt(0, ATTRIBUTE_POSITION, POSITION_XYZ, NUMBER_F32, 0);
    GXSetVtxAttrFmt(0, ATTRIBUTE_TEXTURE_0, TEXTURE_ST, NUMBER_S8, 0);
    GXClearVtxDesc();
    GXSetVtxDesc(ATTRIBUTE_POSITION, STORED_DIRECTLY);
    GXSetVtxDesc(ATTRIBUTE_TEXTURE_0, STORED_DIRECTLY);

    Material *material = &current_vegetation.materials[VEGETATION_MATERIAL_FERN_LAYER];

    material->flags = OWN_MATERIAL_FLAGS;
    RS_materialSetupDraw(material, &vegetation_color, 0, 0, 0, 0, 0.0f, RS_layeredFogObjectMask(0, 0.0f, 100000.0f));
}

// Before the canopy is drawn: sets up the graphics chip for it. The squares are given in whole numbers, so the matrix makes them as large as those of the
// landscape. The canopy only gets its alpha from a light that hangs above it, over the camera, and shines straight down: so it is there over the camera and
// fades out all around.
void RS_vegetationSetupCanopy(const Vec3 *corner)
{
    Color ambient = {128, 128, 128, 0};
    Color own = {128, 128, 128, 255};
    Vec3 position;
    Vec3 direction;
    Matrix34 matrix;
    LightObject light;

    RS_materialPrepareDraw(0);
    RS_lightsUseGlobal();
    RS_memClear(matrix, sizeof(matrix));
    matrix[2][1] = matrix[0][0] = current_vegetation.cell_size; // the second number of a place is its row
    matrix[1][2] = 1.0f;
    RS_mtxTranslate(matrix, corner);
    PSMTXConcat(matrix, current_view->camera->view_matrix[0], matrix);
    GXSetCurrentMtx(POSITION_MATRIX_0);
    GXLoadPosMtxImm(matrix, POSITION_MATRIX_0);
    GXSetVtxAttrFmt(0, ATTRIBUTE_POSITION, POSITION_XY, NUMBER_S16, 0);
    GXSetVtxAttrFmt(0, ATTRIBUTE_TEXTURE_0, TEXTURE_ST, NUMBER_S8, 0);
    GXClearVtxDesc();
    GXSetVtxDesc(ATTRIBUTE_POSITION, STORED_DIRECTLY);
    GXSetVtxDesc(ATTRIBUTE_TEXTURE_0, STORED_DIRECTLY);
    RS_materialSetupDraw(&current_vegetation.materials[VEGETATION_MATERIAL_CANOPY], &vegetation_color, 1, 0, 0, 0, 0.0f, 0);

    position = current_view->camera->draw_position;
    position.u.values[1] = corner->u.values[1] + current_vegetation.settings->canopy_spot_height;
    PSMTXMultVec(&position, current_view->camera->view_matrix[0], &position);
    direction.RS_set(0.0f, -1.0f, 0.0f);
    fn_8003E8E0(&direction, current_view->camera->view_matrix[0], &direction);

    // A round spot that gets darker to its edge: nothing is left at the cutoff angle
    float cosine = cosf(current_vegetation.settings->canopy_spot_cutoff * 0.017453292f);
    float square = (1.0f - cosine) * (1.0f - cosine);

    canopy_light = RS_keptLightObtain();
    RS_memClear(&light, sizeof(light));
    fn_7F639370(&light, vegetation_color);
    fn_7F639344(&light, position.u.values[0], position.u.values[1], position.u.values[2]);
    fn_7F639354(&light, direction.u.values[0], direction.u.values[1], direction.u.values[2]);
    fn_7F6390C4(&light, cosine * (cosine - 2.0f) / square, 2.0f / square, -1.0f / square);
    fn_7F6390D4(&light, 1.0f, 0.0f, 0.0f);
    RS_chipLightSet(canopy_light, &light, 1);
    GXSetChanAmbColor(CHANNEL_ALPHA_0, ambient);
    GXSetChanMatColor(CHANNEL_ALPHA_0, own);
    fn_7F63965C(CHANNEL_ALPHA_0, 1, COLOR_OF_REGISTER, COLOR_OF_REGISTER, canopy_light, DIFFUSE_NONE, FALLOFF_SPOT);
}

// Before one of the passes draws trees as models: sets up the graphics chip for it. With streams the matrices come from their main list; else the caller loads
// them.
void RS_vegetationSetupTrees(int is_solid, int is_first, CacheStreams *streams, VegetationBundle *bundle, int pass, int shader)
{
    MatrixValue matrix;

    if (is_first) {
        RS_materialPrepareDraw(bundle->material_flags);
        GXSetCurrentMtx(POSITION_MATRIX_0);
        if (streams) {
            matrix = *(MatrixValue *)current_view->camera->view_matrix[0];
            GXLoadNrmMtxImm(matrix.matrix, POSITION_MATRIX_0); // for all of them: they are not turned
            RS_setColumn(matrix, 3, zero_vector);
            GXLoadTexMtxImm(matrix.matrix, TEXTURE_MATRIX_0, MATRIX_IS_3X4);
        }
        RS_vertexFormatsSet(&drawn_vertex_formats, bundle->vertex_formats, bundle->vertex_format_count, 0);
        RS_vertexFormatsSetArrays(&drawn_vertex_formats, bundle->parts[0].batch);
        if (streams)
            RS_setMatrixArrays(streams);
    }

    if (pass == TREE_PASS_LEAVES_BACK) {
        matrix = *(MatrixValue *)current_view->camera->view_matrix[0];
        fn_8003ED14(matrix.matrix, -1.0f);
        GXLoadNrmMtxImm(matrix.matrix, POSITION_MATRIX_0);
        RS_gfxSetCullMode(HIDE_FRONT_SIDES);
        fn_7F6377FC();
        return;
    }

    RS_vertexFormatsSetAttributes(&drawn_vertex_formats, bundle->attributes[shader], 1);
    if (pass == TREE_PASS_LEAVES)
        RS_lightSetUse(current_vegetation.light_set);
    RS_lightsUseGlobal();

    Material *material = bundle->shaders[shader];
    const float &farthest = 100000.0f;
    int fog = RS_layeredFogObjectMask(0, 0.0f, farthest);

    if (pass == TREE_PASS_LEAVES_DEPTH) {
        RS_materialSetupDraw(&current_vegetation.materials[VEGETATION_MATERIAL_LEAVES], &vegetation_color, 0, 0, DRAW_WITHOUT_LIGHTS | DRAW_WITHOUT_NORMAL_LIGHTS, 0, 0.0f, 0);
        RS_gfxSetCullMode(HIDE_NO_SIDES);
    } else if (pass == TREE_PASS_TRUNKS) {
        RS_materialSetupDraw(material, &vegetation_color, 0, 0, 0, 0, 0.0f, fog);
        if (!is_solid)
            RS_gfxSetBlending(BLENDING_ALPHA);
    } else {
        int is_alpha_tested = (material->flags & MATERIAL_ALPHA_TESTED) != 0;

        if (is_solid) {
            // The first pass has left out what is not above the lowest alpha and written the depth of the rest: only what has just that depth is drawn now
            if (is_alpha_tested)
                material->flags &= ~MATERIAL_ALPHA_TESTED;
            RS_materialSetupDraw(material, &vegetation_color, 0, 0, 0, 0, 0.0f, fog);
            if (is_alpha_tested) {
                material->flags |= MATERIAL_ALPHA_TESTED;
                RS_gfxSetDepth(PASSES_IF_EQUAL, 0); // it passes if the depth is the same
            }
        } else {
            if (is_alpha_tested)
                material->flags |= MATERIAL_BLENDED_ALPHA_TESTED;
            RS_materialSetupDraw(material, &vegetation_color, 0, 0, 0, 0, 0.0f, fog);
            if (is_alpha_tested)
                material->flags &= ~MATERIAL_BLENDED_ALPHA_TESTED;
            else
                RS_gfxSetBlending(BLENDING_ALPHA);
        }
    }
    fn_7F6377FC();
}

// Before the ferns are drawn as models: sets up the graphics chip for one of their shaders.
void RS_vegetationSetupFerns(int is_solid, CacheStreams *streams, VegetationBundle *bundle, int shader)
{
    RS_setMatrixArrays(streams);
    RS_materialPrepareDraw(bundle->material_flags);
    RS_lightsUseGlobal();
    GXSetCurrentMtx(POSITION_MATRIX_0);
    RS_vertexFormatsSet(&drawn_vertex_formats, bundle->vertex_formats, bundle->vertex_format_count, 0);
    RS_vertexFormatsSetAttributes(&drawn_vertex_formats, bundle->parts[0].batch->attributes, 1);
    RS_vertexFormatsSetArrays(&drawn_vertex_formats, bundle->parts[0].batch);

    if (current_vegetation.settings->fern_sway > 0.0f) {
        // They move in the wind: the positions for this moment, one of SWAY_FRAME_COUNT
        fn_7F637410(ATTRIBUTE_POSITION, (unsigned char *)bundle->parts[0].batch->positions + (unsigned char)current_vegetation.fern_time * bundle->frame_size,
                    3 * sizeof(short));
    }

    float height;
    float radius;

    if (current_vegetation.settings->clamp_fern_heights) {
        height = (current_vegetation.settings->max_fern_height + current_vegetation.settings->min_fern_height) * 0.5f;
        radius = (current_vegetation.settings->max_fern_height - current_vegetation.settings->min_fern_height) * 0.5f;
    } else {
        height = 0.0f;
        radius = 1e37f;
    }

    Material *material = bundle->shaders[shader];
    int fog = RS_layeredFogObjectMask(0, height, radius);

    if (!is_solid) {
        material->flags |= MATERIAL_BLENDED_ALPHA_TESTED;
        RS_materialSetupDraw(material, &vegetation_color, 0, 0, DRAW_WITHOUT_NORMAL_LIGHTS, 0, 0.0f, fog);
        material->flags &= ~MATERIAL_BLENDED_ALPHA_TESTED;
    } else
        RS_materialSetupDraw(material, &vegetation_color, 0, 0, DRAW_WITHOUT_NORMAL_LIGHTS, 0, 0.0f, fog);
    fn_7F6377FC();
}

// Before trees or ferns are drawn as pictures: sets up the graphics chip for one of the two materials that they have for that.
void RS_vegetationSetupSprites(int is_solid, CacheStreams *streams, SidePictures *pictures, int number)
{
    if (number == VEGETATION_MATERIAL_TREES || number == VEGETATION_MATERIAL_FERNS) {
        RS_materialPrepareDraw(0);
        RS_lightsUseNone();
        GXSetCurrentMtx(POSITION_MATRIX_0);

        ViewCamera *camera = current_view->camera;

        GXLoadPosMtxImm(camera->view_matrix[0], POSITION_MATRIX_0);
        GXLoadNrmMtxImm(camera->view_matrix[0], POSITION_MATRIX_0);
        // The corners of the pieces are in pixels. With this many bits behind the point they go from 0 to 1, for the places and for the texture.
        GXSetVtxAttrFmt(0, ATTRIBUTE_POSITION, POSITION_XY, NUMBER_S16, pictures->height_shift);
        GXSetVtxAttrFmt(0, ATTRIBUTE_TEXTURE_0, TEXTURE_ST, NUMBER_S16, pictures->height_shift);
        GXClearVtxDesc();
        GXSetVtxDesc(ATTRIBUTE_POSITION, STORED_AS_INDEX_16);
        GXSetVtxDesc(ATTRIBUTE_TEXTURE_0, STORED_AS_INDEX_16);
        fn_7F637410(ATTRIBUTE_POSITION, pictures->pieces, 2 * sizeof(short));
        fn_7F637410(ATTRIBUTE_TEXTURE_0, pictures->pieces, 2 * sizeof(short));
        RS_setMatrixArrays(streams);
    }

    Material *material = &current_vegetation.materials[number];
    int fog = RS_layeredFogObjectMask(0, 0.0f, 100000.0f);

    material->flags = is_solid ? OWN_MATERIAL_FLAGS : OWN_MATERIAL_FLAGS | MATERIAL_BLENDED_ALPHA_TESTED;
    RS_materialSetupDraw(material, &vegetation_color, 0, 0, 0, 0, 0.0f, fog);
    if (number == VEGETATION_MATERIAL_TREES)
        RS_vegetationSetTreeTextureMap();
    else if (number == VEGETATION_MATERIAL_FERNS)
        RS_vegetationSetFernTextureMap();
}

// Before RS_vegetationDrawFernShadows draws: sets up the graphics chip for flat pictures on the ground, whose corners follow one by one. Returns the texture
// map that they use.
int RS_vegetationSetupShadows()
{
    RS_materialPrepareDraw(0);
    RS_lightsUseNone();
    GXSetCurrentMtx(POSITION_MATRIX_0);
    GXLoadPosMtxImm(current_view->camera->view_matrix[0], POSITION_MATRIX_0);
    GXSetVtxAttrFmt(0, ATTRIBUTE_POSITION, POSITION_XYZ, NUMBER_F32, 0);
    GXSetVtxAttrFmt(0, ATTRIBUTE_TEXTURE_0, TEXTURE_ST, NUMBER_S8, 0);
    GXClearVtxDesc();
    GXSetVtxDesc(ATTRIBUTE_POSITION, STORED_DIRECTLY);
    GXSetVtxDesc(ATTRIBUTE_TEXTURE_0, STORED_DIRECTLY);

    Material *material = &current_vegetation.materials[VEGETATION_MATERIAL_SHADOWS];

    RS_materialSetupDraw(material, &material->color, 0, 0, 0, 0, 0.0f, 0);
    RS_viewportSetDepthOffset(current_view->viewport, 60.0f);
    return render_state->texture_map;
}

// UNUSED: does nothing. RS_vegetationFree still calls it.
void fn_7F3645D0()
{
}

// Before the vegetation is drawn: the first light with a picture uses its second texture for it, unless the level has
// VegetationSettings::uses_sprites or the light has PROJECTED_LIGHT_USES_NORMALS.
void RS_vegetationProjectedLightBegin()
{
    vegetation_projected_light = 0;
    if (current_vegetation.settings->uses_sprites)
        return;
    if (RS_worldLightsGetList()->RS_getCount() == 0)
        return;

    ProjectedLight *light = RS_worldLightsGetLight(0);

    vegetation_projected_light = light;
    if (!(light->flags & PROJECTED_LIGHT_USES_NORMALS))
        RS_projectedLightUseSecondTexture(light, 1);
    else
        vegetation_projected_light = 0;
}

// After the vegetation is drawn: its light with a picture is as before again.
void RS_vegetationProjectedLightEnd()
{
    if (vegetation_projected_light)
        RS_projectedLightUseSecondTexture(vegetation_projected_light, 0);
}

// Sets up one of the materials that the vegetation makes itself.
void RS_vegetationInitMaterial(unsigned int number, int kind, int flags, TextureObject *texture, unsigned char texture_count,
                               unsigned char lowest_alpha)
{
    Material *material = &current_vegetation.materials[number];

    material->kind = kind;
    material->flags = flags;
    material->lowest_alpha = lowest_alpha;
    material->color.r = 255;
    material->color.g = 255;
    material->color.b = 255;
    material->color.a = 255;
    for (unsigned int i = 0; i < texture_count; i++)
        RS_materialSetTexture(material, i == 0 ? 0 : 1, i, texture);
    RS_materialSetTextureCount(material, texture_count);
}

// After the canopy was drawn: gives back the light of the graphics chip that RS_vegetationSetupCanopy has taken for it.
void RS_vegetationEndCanopy()
{
    RS_keptLightRelease(canopy_light);
    canopy_light = 0;
    fn_7F63965C(CHANNEL_ALPHA_0, 0, COLOR_OF_REGISTER, COLOR_OF_REGISTER, 0, DIFFUSE_NONE, FALLOFF_SPOT);
}

// Which passes (TREE_PASS_...) it takes to draw the trees. is_solid: those that do not fade. Leaves with MATERIAL_ALPHA_TESTED are drawn from both sides,
// others only from the front; the solid ones of them also get a pass before the trunks, for their depth.
void RS_vegetationGetTreePasses(int *first, int *last, int is_solid, const VegetationBundle *bundle)
{
    unsigned char shader = current_vegetation.leaves_shader;
    const Material *leaves = bundle->shaders[shader];

    if (shader == 255 || !(leaves->flags & MATERIAL_ALPHA_TESTED)) {
        *first = TREE_PASS_TRUNKS;
        *last = TREE_PASS_LEAVES;
    } else {
        if (is_solid)
            *first = TREE_PASS_LEAVES_DEPTH;
        else
            *first = TREE_PASS_TRUNKS;
        *last = TREE_PASS_LEAVES_BACK;
    }
}

// All other things are drawn with the light set number 1 again.
void RS_vegetationEndTrees()
{
    RS_lightSetUse(1);
}

// Writes which texture maps the pictures of the trees are read from into the commands that choose them: the first one that is free now, and the next one for the
// picture of the next side. The highest byte of such a command is the number of the chip's register, one for each texture map.
void RS_vegetationSetTreeTextureMap()
{
    int texture_map = render_state->texture_map;
    unsigned int image = (BP_TEXTURE_PIXELS >> 24) + texture_map; // the register

    for (unsigned int i = 0; i < current_vegetation.tree_count; i++) {
        VegetationTree *tree = &current_vegetation.trees[i];

        for (int side = 0; side < VEGETATION_COLUMN_COUNT; side++) {
            tree->sprite.texture_commands[0][side] = tree->sprite.texture_commands[0][side] & 0xffffff | image << 24;
            tree->sprite.texture_commands[1][side] = tree->sprite.texture_commands[1][side] & 0xffffff | (image + 1) << 24;
        }
    }
}

// The same as RS_vegetationSetTreeTextureMap for the pictures of the ferns.
void RS_vegetationSetFernTextureMap()
{
    int texture_map = render_state->texture_map;
    unsigned int image = (BP_TEXTURE_PIXELS >> 24) + texture_map; // the register

    for (unsigned int i = 0; i < current_vegetation.fern_count; i++) {
        VegetationFern *fern = &current_vegetation.ferns[i];

        for (int side = 0; side < VEGETATION_COLUMN_COUNT; side++) {
            fern->sprite.texture_commands[0][side] = fern->sprite.texture_commands[0][side] & 0xffffff | image << 24;
            fern->sprite.texture_commands[1][side] = fern->sprite.texture_commands[1][side] & 0xffffff | (image + 1) << 24;
        }
    }
}
