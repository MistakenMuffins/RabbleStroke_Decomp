#include "globals.h"
#include "graphics/view.h"
#include "level_data/level_data.h"
#include "level_data/point_lights.h"
#include "levels/level.h"
#include "weapons/laser.h"

// Makes the lights of a level that stay where they are.
void RS_levelLightsInit()
{
    if (current_game->portal_flags & 2)
        return;
    level_light_count = 0;
    level_lights = 0;

    int handle;

    for (handle = RS_l3dFindByClass(L3D_CLASS_LIGHT, 0); handle != 0xffff; handle = RS_l3dFindByClass(L3D_CLASS_LIGHT, handle))
        level_light_count++;
    if (!level_light_count)
        return;

    PointLight *light = level_lights = (PointLight *)RS_memAlloc(level_light_count * sizeof(PointLight), 256);

    for (handle = RS_l3dFindByClass(L3D_CLASS_LIGHT, 0); handle != 0xffff; handle = RS_l3dFindByClass(L3D_CLASS_LIGHT, handle)) {
        L3Dobject *l3d_obj = RS_l3dFromHandle(handle);

        if (current_game->flags & GAME_LIGHTS_GLOW)
            light->glow = RS_postInstanceCreate(0, 3, 3, 0, 0, 0, 0);
        light->color.r = l3d_obj->light.color.r;
        light->color.g = l3d_obj->light.color.g;
        light->color.b = l3d_obj->light.color.b;
        light->position = l3d_obj->position;
        light->size = l3d_obj->radius;
        light->phase = RS_randFloat() * 500.0f;
        light->speed = (RS_randFloat() + 0.5f) * 0.1f;
        light++;
    }
}

// Draws the glows of the lights of a level that are near enough to the camera. Each one is turned towards it by the time, and grows and shrinks in height.
void RS_levelLightsDrawGlows()
{
    PointLight *light = level_lights;

    for (int i = 0; i < level_light_count; i++, light++) {
        if (light->glow && RS_vec3DistanceSquared(&light->position, &current_view->camera->draw_position) < 4500.0f * 4500.0f) {
            MatrixValue place;
            RS_mtxFromScaleFactors(place.matrix, light->size * 0.8f, sinf(light->phase) * 80.0f + 300.0f, light->size * 0.8f);
            RS_mtxRotY(place.matrix, -shading_state->time);
            RS_setColumn(place, 3, light->position);
            RS_postInstanceAdd(light->glow, 180, &level_light_glow_color, place.matrix, 0);
        }
    }
}

// Frees the lights of a level that stay where they are.
void RS_levelLightsFree()
{
    for (unsigned int i = 0; i < level_light_count; i++) {
        if (level_lights[i].glow)
            RS_postInstanceFree(level_lights[i].glow);
    }
    RS_memFree(level_lights);
    level_light_count = 0;
    level_lights = 0;
}

// Changes the height of the glows of a level's lights.
void RS_levelLightsUpdate(float seconds)
{
    PointLight *light = level_lights;

    for (unsigned int i = 0; i < level_light_count; i++, light++)
        light->phase += seconds * light->speed;
}

// Lets the lights of a level light what is around them.
void RS_levelLightsApply()
{
    PointLight *light = level_lights;

    for (int i = 0; i < level_light_count; i++, light++) {
        Color color;

        color.r = light->color.r;
        color.g = light->color.g;
        color.b = light->color.b;
        RS_lightAddPoint(level_light_sets, 2, &color, &light->position, light->size, 255);
    }
}
