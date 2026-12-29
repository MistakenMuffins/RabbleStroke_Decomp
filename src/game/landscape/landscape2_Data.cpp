#include "graphics/view.h"
#include "landscape/ground_shading.h"
#include "landscape/landscape.h"
#include "levels/level.h"
#include "models/model.h"
#include "objects/object_table.h"
#include "console.h"
#include "graphics/display_list.h"
#include "shading/material_textures.h"
#include "shading/projected_light.h"
#include "system/memory_heap.h"
#include "vegetation/vegetation.h"
#include "weapons/laser.h"

#define MASK_SIZE 32 // how many pixels wide and high the masks are: each one lies on one cell

// 0 stays 0: the file does not have that part.
#define FIND_PART(part) \
    if (part) \
    part = file->RS_getPart(part)

// Finds the file about the ground of the level and turns the offsets in it into pointers. The masks become commands at once that give the graphics chip the
// address of their pixels. Three levels on Endor and Dagobah get another number of levels of detail.
void RS_landscapeDataInit()
{
    LandscapeFile *file = (LandscapeFile *)RS_packagesFindFile("h16/streamInfo", 0);
    LandscapeData *data = &file->data;
    unsigned int i;

    current_landscape->file = file;
    current_landscape->data = data;
    current_landscape->ray_space = &file->ray_space;

    FIND_PART(file->spans);
    FIND_PART(file->lines);
    FIND_PART(file->unk_5c);
    FIND_PART(file->unk_60);
    FIND_PART(file->unk_64);
    FIND_PART(file->unk_68);
    FIND_PART(file->unk_6c);
    FIND_PART(file->unk_70);
    FIND_PART(data->water);
    FIND_PART(data->map);
    FIND_PART(data->tiles);
    FIND_PART(data->textures);
    FIND_PART(data->materials);
    FIND_PART(data->masks);

    for (i = 0; i < data->water_count; i++)
        FIND_PART(data->water[i].cells);

    for (i = 0; i < data->map_count; i++) {
        FIND_PART(data->map[i].cells);
        FIND_PART(data->map[i].heights);
        FIND_PART(data->map[i].block_cells);
        FIND_PART(data->map[i].block_heights);
    }

    for (i = 0; i < data->material_count; i++) {
        FIND_PART(data->materials[i].unk_10);
        FIND_PART(data->materials[i].plants_name);
    }

    for (i = 0; i < data->mask_count; i++) {
        data->masks[i].command += (unsigned int)file;
        data->masks[i].command = OSCachedToPhysical(data->masks[i].command) >> 5 | BP_TEXTURE_PIXELS;
    }

    if (RS_stringCompareNoCase(current_level->folder, "B_04_Dagobah") == 0)
        data->grids[1].level_count = 3;
    if (RS_stringCompareNoCase(current_level->folder, "RAC_S_EndorSurface") == 0)
        data->grids[1].level_count = 2;
    if (RS_stringCompareNoCase(current_level->folder, "RAM_W_Endor") == 0)
        data->grids[1].level_count = 3;

    data->grids[0].first_level = 0;
    data->grids[1].first_level = MAX_LANDSCAPE_LEVELS;
}

// Makes what the ground is drawn with: its textures, with those for all of the ground (bumps, emboss, far detail and the shadows of clouds), and its shader.
void RS_landscapeCreateShader()
{
    LandscapeData *data = current_landscape->data;

    RS_landscapeChooseDrawFlags(data, RS_landscapeFindCloudLight(data));
    RS_landscapeTexturesInit(data);

    for (unsigned int i = 0; i < 2; i++) {
        // The second one is for three materials. Their pixels come later: LandscapeData::masks.
        fn_7F63999C(&data->mask_textures[i], 0, MASK_SIZE, MASK_SIZE, i ? GX_TF_IA4 : GX_TF_I4, WRAP_CLAMP, WRAP_CLAMP, 1);
        fn_7F639C30(&data->mask_textures[i], FILTER_LINEAR_BOTH_MIPMAPS, FILTER_LINEAR, 0.0f, 0.0f, 0.0f, 0, 0, ANISOTROPY_1);
    }

    const LandscapeSettings *settings = current_landscape->settings;
    const LandscapeDetailSettings *details = &settings->details;
    GroundTextures *textures = current_landscape->textures = new GroundTextures(data->materials, data->textures, data->mask_textures, data->flags);

    if (data->bump_texture != NO_LANDSCAPE_TEXTURE)
        RS_groundTexturesSetBumps(textures, &data->textures[data->bump_texture].object);
    if (data->emboss_texture != NO_LANDSCAPE_TEXTURE)
        RS_groundTexturesSetEmboss(textures, &data->textures[data->emboss_texture].object);
    if (data->far_detail_texture != NO_LANDSCAPE_TEXTURE)
        RS_groundTexturesSetFarDetail(textures, &data->textures[data->far_detail_texture].object, current_landscape->settings->replace_far_detail_map,
                                      details->far_detail_repeats);
    if (data->cloud_texture != NO_LANDSCAPE_TEXTURE)
        RS_groundTexturesSetClouds(textures, &data->textures[data->cloud_texture].object, details->cloud_repeats, details->cloud_aspect);
    if (current_landscape->cloud_light)
        RS_groundTexturesSetCloudLight(textures, current_landscape->cloud_light);
    RS_groundTexturesSetEmbossDetails(textures, details->emboss_repeats, details->emboss_depth);
    RS_groundTexturesSetCloudSpeed(textures, &settings->cloud_speed);
    RS_groundTexturesSetTextureWeight(textures, current_landscape->settings->texture_weight);
    current_landscape->shader = new GroundShader(textures);
}

// Makes the TextureObjects of all textures of the ground from the checksums that the file has in their place.
void RS_landscapeTexturesInit(LandscapeData *data)
{
    int far_detail = current_landscape->settings->replace_far_detail_map ? data->far_detail_texture : NO_LANDSCAPE_TEXTURE;

    for (unsigned int i = 0; i < data->texture_count; i++) {
        LandscapeTexture *texture = &data->textures[i];
        TextureObject *object = &texture->object;
        int bias_kind; // which one of TextureLodBiases the texture gets

        switch (texture->kind) {
        case 0:
            bias_kind = 6;
            break;
        case 1:
            bias_kind = 7;
            break;
        case 5: // the same as the default
            bias_kind = 0;
            break;
        default:
            bias_kind = 0;
            break;
        }
        if (i == far_detail) // it takes the place of the other textures far away
            bias_kind = 5;
        // In the file the checksum stands in the place of the object.
        RS_materialTextureInit((const TextureChecksum *)object, object, 0, texture->width, texture->height, texture->format, texture->mipmap_count,
                               bias_kind, WRAP_REPEAT, WRAP_REPEAT, "landscape");
    }
}

// Makes the ground of a level, and then the trees and plants on it.
void RS_landscapeGroundLoad(LandscapeSettings *settings)
{
    RS_landscapeCreate(settings);
    RS_landscapeCreateShader();
    RS_vegetationInitLookup();
}

// Takes the ground of a level away: hides it in all views and frees its textures and what draws it.
void RS_landscapeGroundFree()
{
    for (unsigned int i = 0; i < current_landscape->view_count; i++) {
        if (current_landscape->hide_counts[i] == 0)
            RS_landscapeSetViewportVisible(i, 0);
    }
    RS_landscapeTexturesFree(current_landscape->data);
    delete current_landscape->shader;
    delete current_landscape->textures;
    RS_memFree(current_landscape->shades);
    RS_memFree(current_landscape->pictures);
    RS_memFree(current_landscape);
}

// Whether the level has a ground with water.
int RS_landscapeFileHasWater()
{
    const LandscapeFile *file = (const LandscapeFile *)RS_packagesFindFile("h16/streamInfo", 0);

    if (file)
        return file->data.water_count != 0;
    return 0;
}

// Makes the Landscape of a level and shows it in all views.
void RS_landscapeCreate(LandscapeSettings *settings)
{
    current_landscape = (Landscape *)RS_memAlloc(sizeof(Landscape), MEMORY_FLAG_CLEAR);
    current_landscape->settings = settings;
    current_landscape->view_count = RS_viewGetCount();
    current_landscape->max_vertices = current_landscape->view_count * current_landscape->settings->max_vertices;
    current_landscape->shades = (LandscapeShade *)RS_memAlloc(MAX_LANDSCAPE_SHADES * sizeof(LandscapeShade), 0);
    current_landscape->pictures = (LandscapePicture *)RS_memAlloc(MAX_LANDSCAPE_PICTURES * sizeof(LandscapePicture), 0);
    RS_landscapeDataInit();

    for (unsigned int i = 0; i < current_landscape->view_count; i++) {
        current_landscape->hide_counts[i] = 1;
        RS_landscapeSetViewportVisible(i, 1);
    }
}

// If the ground has no texture for the shadows of clouds: looks whether the first light with a picture can be used instead, and notes it. Returns whether it
// can.
int RS_landscapeFindCloudLight(const LandscapeData *data)
{
    int has_light = 0;

    if (data->cloud_texture == NO_LANDSCAPE_TEXTURE) {
        ProjectedLight *light = RS_worldLightsGetLight(0);

        if (light && !(light->flags & PROJECTED_LIGHT_USES_NORMALS)) {
            current_landscape->cloud_light = light;
            has_light = 1;
        } else {
            has_light = 0; // it is 0 already
        }
    }
    return has_light;
}

// Works out what is drawn in each round of RS_landscapeDrawCells, from the textures that the ground has: relief only in the first one, the far detail in the
// third, where it gets weaker nearby, and in the fourth. The last one is for the cells that are mixed with what is there. has_cloud_light: whether a projected
// light makes the shadows of the clouds.
void RS_landscapeChooseDrawFlags(const LandscapeData *data, int has_cloud_light)
{
    // Any of the lowest four bits: LANDSCAPE_HAS_BUMPS, GROUND_HAS_BUMPS and GROUND_HAS_EMBOSS are among them.
    int relief = data->flags & 15 ? GROUND_DRAW_RELIEF : 0;
    int near_detail = data->far_detail_texture != NO_LANDSCAPE_TEXTURE ? GROUND_DRAW_FAR_DETAIL | GROUND_DRAW_FAR_DETAIL_FADES : 0;
    int far_detail = data->far_detail_texture != NO_LANDSCAPE_TEXTURE ? GROUND_DRAW_FAR_DETAIL : 0;
    int clouds = data->cloud_texture != NO_LANDSCAPE_TEXTURE ? GROUND_DRAW_CLOUDS : 0;

    int always = clouds;

    if (has_cloud_light)
        always = GROUND_DRAW_CLOUDS;

    current_landscape->draw_flags[4] = always | GROUND_DRAW_BLENDED;
    current_landscape->draw_flags[2] = always | near_detail;
    current_landscape->draw_flags[3] = always | far_detail;
    current_landscape->draw_flags[1] = always;
    current_landscape->draw_flags[0] = always | relief;
}

// The texture manager forgets the textures of the ground.
void RS_landscapeTexturesFree(LandscapeData *data)
{
    for (unsigned int i = 0; i < data->texture_count; i++)
        RS_textureUnlink(&data->textures[i].object);
}
