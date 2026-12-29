#include "graphics/image.h"
#include "graphics/view.h"
#include "landscape/ground_shading.h"
#include "levels/level.h"
#include "objects/object_table.h"
#include "portals/portals.h"
#include "shading/light_set.h"
#include "shading/projected_light.h"

// Makes the lights of a level that throw a picture on everything: one with a texture and one whose color depends on how much a surface faces up or down.
void RS_worldLightsCreate(const LightTextureSettings *settings)
{
    WorldLights *lights = world_lights;
    unsigned int count = 0;
    ProjectedLight *light;

    RS_worldLightsFree();
    lights->settings = settings;
    lights->time = 0.0f;
    if (settings->flags & WORLD_LIGHT_TEXTURE) {
        TextureFile *file = RS_textureFind(settings->texture, 0);
        TextureFile *file_2 = settings->texture_2 ? RS_textureFind(settings->texture_2, 0) : 0;

        light = new ProjectedLight(file, file_2);
        RS_projectedLightSetModulatesAmbient(light, settings->modulates_ambient);
        lights->kinds[count] = WORLD_LIGHT_TEXTURE;
        lights->motions[count] = settings->motion;
        lights->lights[count++] = light;
    }
    if (settings->flags & WORLD_LIGHT_GRADIENT) {
        lights->kinds[count] = WORLD_LIGHT_GRADIENT;
        lights->gradient = RS_colorRampCreate(4, world_light_gradient_places, settings->colors);
        light = new ProjectedLight(&lights->gradient->texture);
        RS_projectedLightSetModulatesAmbient(light, settings->modulates_ambient);
        RS_projectedLightSetUsesNormals(light, 1);
        lights->lights[count++] = light;
    }

    LightList *list = lights->list;

    list->numbers = LIGHT_NUMBERS_NONE;
    list->count = 0;
    for (unsigned int i = 0; i < count; i++)
        RS_lightListAdd(lights->list, lights->lights[i]);
}

extern "C" {

// Moves the pictures of the lights that throw one on everything in the level: the shadows of the clouds go with those on the ground, some sway from side to
// side, some follow the camera, and the gradients change their colors.
void RS_worldLightsUpdate(float seconds)
{
    WorldLights *lights = world_lights;
    const LightTextureSettings *settings = lights->settings;

    if (settings) {
        lights->time += seconds;
        for (unsigned int i = 0; i < 2; i++) {
            ProjectedLight *light = lights->lights[i];

            if (light) {
                switch (lights->kinds[i]) {
                case WORLD_LIGHT_TEXTURE:
                    switch (lights->motions[i]) {
                    case WORLD_LIGHT_FOLLOWS_CAMERA:
                        RS_worldLightFollowCamera(light, lights->time * 25.0f, settings->camera_angle);
                        break;
                    case WORLD_LIGHT_SWAYS: {
                        float x = fn_8003E108(lights->time * 0.62f) * 0.0025f;
                        float z = fn_8003E1B4(lights->time * 0.51f) * 0.01f;

                        RS_worldLightSetGroundMatrix(light, settings->scale, x, z, settings->slope_x, settings->slope_y);
                        break;
                    }
                    case WORLD_LIGHT_MOVES_WITH_CLOUDS:
                        RS_worldLightSetGroundMatrix(light, settings->scale, ground_shader->cloud_x, ground_shader->cloud_z, settings->slope_x,
                                                     settings->slope_y);
                        break;
                    }
                    break;
                case WORLD_LIGHT_GRADIENT:
                    RS_colorRampUpdate(lights->gradient, seconds);
                    RS_worldLightSetGradientMatrix(light);
                    break;
                }
            }
        }
    }
}

// Has the light throw its picture along the way from a fixed place to the camera of the first view. The place is where the light of LEVEL_W_04_Omega4 comes
// from, the only level that uses this. offset: how far the picture has moved along. camera_angle: which way the camera is from there, in degrees; the
// picture is moved sideways by it.
void RS_worldLightFollowCamera(ProjectedLight *light, float offset, float camera_angle)
{
    Vec3 way;
    Vec3 center;
    Vec3 eye;
    Matrix34 matrix;

    center.RS_set(535.33f, 0.0f, 164.24f);
    eye = RS_viewGet(0)->camera->draw_position;
    eye.u.values[1] = 0.0f;
    way.RS_setDifference(eye, center);
    RS_vec3Normalize(&way);
    way.u.values[1] = following_light_slope;
    RS_vec3Normalize(&way);
    way.RS_scaleBy(500.0f);
    way.RS_add(center);
    RS_mtxLookAt(matrix, &center, &y_vector, &way, 0);
    matrix[0][3] += camera_angle * -8.8f;
    matrix[1][3] += offset;
    matrix[2][0] = matrix[2][1] = matrix[2][2] = 0.0f;
    matrix[2][3] = following_light_picture_scale;
    RS_projectedLightSetMatrix(light, matrix);
}

// Makes what the lights of a level that throw a picture are kept in.
void RS_worldLightsInit()
{
    WorldLights *lights = (WorldLights *)RS_memAlloc(sizeof(WorldLights), 256);
    LightList *list = new LightList;

    RS_lightListClear(list);
    list->is_off = 0;
    lights->list = list;
    world_lights = lights;
}

}

// One of the lights of the level that throw a picture, or 0.
ProjectedLight *RS_worldLightsGetLight(int i)
{
    return world_lights->lights[i];
}

// The lights of the level that throw a picture.
LightList *RS_worldLightsGetList()
{
    return world_lights->list;
}

// Frees the lights of the level that throw a picture.
void RS_worldLightsFree()
{
    WorldLights *lights = world_lights;

    for (unsigned int i = 0; i < 2; i++) {
        if (lights->lights[i]) {
            delete lights->lights[i];
            lights->lights[i] = 0;
        }
    }
    if (lights->gradient) {
        RS_colorRampFree(lights->gradient);
        lights->gradient = 0;
    }
}

// Has the light throw its picture straight down, so it repeats over the ground.
// scale: how often it fits into 128. The offsets move it, and the slopes move it with the height.
void RS_worldLightSetGroundMatrix(ProjectedLight *light, float scale, float offset_x, float offset_y, float slope_x, float slope_y)
{
    Matrix34 matrix;

    scale *= 1.0f / 128.0f;
    RS_mtxFromScaleFactors(matrix, scale, scale, 0.0f);
    matrix[0][2] = matrix[0][1];
    matrix[1][2] = matrix[1][1];
    matrix[0][3] = offset_x;
    matrix[1][3] = offset_y;
    matrix[0][1] = slope_x;
    matrix[1][1] = slope_y;
    matrix[2][0] = matrix[2][1] = matrix[2][2] = 0.0f;
    matrix[2][3] = 1.0f;
    RS_projectedLightSetMatrix(light, matrix);
}

// Has the light throw a picture whose color depends on which way a surface faces: up is the first one, down the last one.
void RS_worldLightSetGradientMatrix(ProjectedLight *light)
{
    Matrix34 matrix;

    RS_memClear(matrix, sizeof(matrix));
    matrix[1][1] = -0.5f;
    matrix[1][3] = 0.5f;
    matrix[2][3] = 1.0f;
    RS_projectedLightSetMatrix(light, matrix);
}

// Makes a list of lights empty.
void RS_lightListClear(LightList *list)
{
    list->count = 0;
    list->numbers = LIGHT_NUMBERS_NONE;
}

// Adds a light to a list.
void RS_lightListAdd(LightList *list, const ProjectedLight *light)
{
    if (!list->count)
        list->modulates_ambient = (light->flags & PROJECTED_LIGHT_MODULATES_AMBIENT) != 0;
    list->numbers &= ~(LIGHT_LIST_NONE << list->count * LIGHT_LIST_BITS);
    list->numbers |= light->number << list->count++ * LIGHT_LIST_BITS;
}

// Removes the last light of a list.
//
// UNUSED: the light, never read.
void RS_lightListRemoveLast(LightList *list, const ProjectedLight *)
{
    int shift = (list->count - 1) * LIGHT_LIST_BITS;

    list->count--;
    list->numbers |= LIGHT_LIST_NONE << shift;
}

// One of the lights of a list.
ProjectedLight *RS_lightListGet(const LightList *list, int i)
{
    return projected_lights->all_lights[list->numbers >> i * LIGHT_LIST_BITS & LIGHT_LIST_NONE];
}

// Puts a list of lights into one word, for a model to remember: the numbers, and modulates_ambient in the bit 30.
unsigned int RS_lightListPack(const LightList *list)
{
    unsigned int numbers = list->numbers & LIGHT_NUMBERS_MASK;

    if (list->modulates_ambient)
        numbers |= LIGHT_NUMBERS_MODULATE_AMBIENT;
    return numbers;
}

// Makes a list of lights again from what RS_lightListPack gave.
void RS_lightListUnpack(LightList *lights, unsigned int numbers)
{
    lights->numbers = numbers & LIGHT_NUMBERS_MASK;
    lights->modulates_ambient = numbers >> 30 & 1;
    lights->count = 0;
    while (lights->count < LIGHT_LIST_SIZE && (lights->numbers >> lights->count * LIGHT_LIST_BITS & LIGHT_LIST_NONE) != LIGHT_LIST_NONE)
        lights->count++;
}

inline TextureFile *RS_getBuiltInTexture(int number)
{
    switch (number) {
    case 0:
        return &built_in_dither_texture;
    case 1:
        return &built_in_line_texture;
    }
    return 0;
}

// One of the two textures that are a part of the program: 0 is the pattern for the dither, 1 that of lines.
TextureFile *RS_textureGetBuiltIn(int number)
{
    return RS_getBuiltInTexture(number);
}
