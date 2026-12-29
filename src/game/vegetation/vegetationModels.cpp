#include "effects/effect.h"
#include "graphics/display_list.h"
#include "graphics/side_pictures.h"
#include "levels/level.h"
#include "models/model.h"
#include "objects/object.h"
#include "shading/material_textures.h"
#include "stdlib.h"
#include "vegetation/veg_type.h"

// Makes a range larger for another one that has to be in it.
// BUG: only one end is ever moved, so another range that sticks out at both ends is not all in it afterwards. A range that is empty before, like that for the first
// model, only gets its lower end. It makes no difference: nothing reads VEGTypeModels::minimum and maximum.
inline void RS_includeRange(float &low, float &high, const float &other_low, const float &other_high)
{
    if (low > other_low)
        low = other_low;
    else if (high < other_high)
        high = other_high;
}

// Loads the models of a kind of small plants and makes their pictures for far away, or reads those from the file of an earlier time. A kind without models only
// needs its pictures, which are in memory already.
void RS_vegTypeModelsInit(VEGTypeModels *models, const VEGTypeInfo *info)
{
    models->count = info->model_count;
    models->models = new VEGTypeModel[models->count];
    if (info->model_names) {
        char file_name[256];

        for (unsigned int i = 0; i < models->count; i++)
            models->models[i].model = RS_miniInstanceCreate(info->model_names[i], 0);

        models->minimum.u.values[0] = models->minimum.u.values[1] = models->minimum.u.values[2] = 9.9999999e36f;
        models->maximum.u.values[0] = models->maximum.u.values[1] = models->maximum.u.values[2] = -9.9999999e36f;
        RS_modelBundleStart();
        for (unsigned int i = 0; i < models->count; i++) {
            RS_modelBundleAddModel(models->models[i].model, 0);
            RS_modelInstanceGetLocalSphere((int)models->models[i].model, &models->models[i].sphere);

            Vec3 low;
            Vec3 high;

            low.u.values[0] = models->models[i].sphere.center.u.values[0] - models->models[i].sphere.radius;
            low.u.values[1] = models->models[i].sphere.center.u.values[1] - models->models[i].sphere.radius;
            low.u.values[2] = models->models[i].sphere.center.u.values[2] - models->models[i].sphere.radius;
            high.u.values[0] = models->models[i].sphere.center.u.values[0] + models->models[i].sphere.radius;
            high.u.values[1] = models->models[i].sphere.center.u.values[1] + models->models[i].sphere.radius;
            high.u.values[2] = models->models[i].sphere.center.u.values[2] + models->models[i].sphere.radius;
            RS_includeRange(models->minimum.u.values[0], models->maximum.u.values[0], low.u.values[0], high.u.values[0]);
            RS_includeRange(models->minimum.u.values[1], models->maximum.u.values[1], low.u.values[1], high.u.values[1]);
            RS_includeRange(models->minimum.u.values[2], models->maximum.u.values[2], low.u.values[2], high.u.values[2]);
        }
        models->bundle = RS_modelBundleCreate(1, 0, 0.0f);

        sprintf(file_name, "%s_%02ld_%s", current_level->folder, RS_levelGetPart(current_level), info->name);
        models->pictures = new SidePictureList(file_name, models->count, 4);
        if (!RS_sidePictureListLoad(models->pictures)) {
            SidePictureMaker maker;
            Vec3 light_directions[2];
            unsigned int light_count = 1;

            if (info->uses_level_light && current_game->light_set)
                light_count = 2;
            for (unsigned int i = 0; i < light_count; i++)
                RS_lightAnglesToDirection(&light_directions[i], &current_level->light_angles[i]);
            RS_sidePictureMakerSetColumns(&maker, info->sprite_rotation_count, 360.0f);
            RS_sidePictureMakerSetLights(&maker, &current_level->ambient_color, &light_directions[0], &current_level->light_colors[0],
                                         light_count == 2 ? &light_directions[1] : 0, &current_level->light_colors[1]);
            RS_sidePictureMakerSetPieces(&maker, info->strip_count, info->max_pieces);
            RS_sidePictureMakerSetPitch(&maker, info->world_height);
            RS_sidePictureMakerSetSize(&maker, GX_TF_RGB5A3, info->width, info->height, info->level_count, info->world_width);
            for (unsigned int i = 0; i < models->count; i++)
                new SidePictures(models->pictures, &maker, models->models[i].model, info->model_names[i]);
            RS_sidePictureListWriteConfig(models->pictures);
        }
        models->pixels = 0;
    } else {
        unsigned char size_shifts;
        unsigned char skipped_levels;
        unsigned char number;

        models->pixels = (const void **)RS_memAlloc(models->count * sizeof(void *), 0);
        skipped_levels = 0;
        for (unsigned int i = 0; i < models->count; i++) {
            models->models[i].model = 0;

            // The sphere around the picture, which stands on the ground
            float width = info->world_width;
            float height = info->world_height;

            models->models[i].sphere.center.u.values[0] = 0.0f;
            height *= 0.5f;
            models->models[i].sphere.center.u.values[1] = height;
            models->models[i].sphere.center.u.values[2] = 0.0f;
            models->models[i].sphere.radius = RS_sqrt(width * width + height * height);
            models->pixels[i] = RS_textureBanksFindPixels(&info->texture_ids[i], &size_shifts, &skipped_levels, &number);
        }
        fn_7F63999C(&models->texture, (void *)models->pixels[0], info->sprite_width >> skipped_levels, info->sprite_height >> skipped_levels,
                    GX_TF_CMPR, WRAP_CLAMP, WRAP_CLAMP, 0);
        models->bundle = 0;
        models->pictures = 0;
    }

    if (info->model_names) {
        models->sprite_rotation_count = info->sprite_rotation_count;
        for (unsigned int i = 0; i < models->count; i++) {
            SidePictures *pictures = models->pictures->pictures[i];
            float radius = models->models[i].sphere.radius;
            float middle = models->models[i].sphere.center.u.values[1];
            float top = middle + radius;
            float bottom = middle - radius;
            float right = pictures->width_scale * radius;

            float left = -right;

            // The picture starts at its upper left corner
            RS_mtxIdentity(models->models[i].sprite_matrix);
            models->models[i].sprite_matrix[0][0] = right - left;
            models->models[i].sprite_matrix[0][3] = left;
            models->models[i].sprite_matrix[1][1] = bottom - top;
            models->models[i].sprite_matrix[1][3] = top;
            for (unsigned int j = 0; j < models->sprite_rotation_count; j++) {
                models->models[i].texture_commands[j] = pictures->RS_getTexture(j)->address & 0xffffff | BP_TEXTURE_PIXELS;
                models->models[i].next_texture_commands[j] = pictures->RS_getTexture((j + 1) % models->sprite_rotation_count)->address & 0xffffff
                    | (BP_TEXTURE_PIXELS + BP_NEXT_REGISTER);
            }
        }
    } else {
        models->sprite_rotation_count = 1;
        for (unsigned int i = 0; i < models->count; i++) {
            RS_mtxFromTranslation(models->models[i].sprite_matrix, -0.5f, 0.0f, 0.0f);
            RS_mtxScaleAxes(models->models[i].sprite_matrix, info->world_width, info->world_height, 1.0f);
            models->models[i].texture_commands[0] = (unsigned int)models->pixels[i] >> 5 & 0xffffff | BP_TEXTURE_PIXELS;
            models->models[i].next_texture_commands[0] = 0; // there is no other side
        }
    }
}

// Constructor of the models of a kind of plants.
VEGTypeModels::VEGTypeModels()
{
    pictures = 0;
    pixels = 0;
    bundle = 0;
    models = 0;
}

// Destructor of the models of a kind of plants.
VEGTypeModels::~VEGTypeModels()
{
    if (models) {
        for (unsigned int i = 0; i < count; i++) {
            if (models[i].model)
                RS_modelInstanceRemove((int)models[i].model);
        }
        delete[] models;
    }
    if (bundle)
        RS_modelBundleFree(bundle);
    if (pictures)
        delete pictures;
    if (pixels)
        RS_memFree(pixels);
}
