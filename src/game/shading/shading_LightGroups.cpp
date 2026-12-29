#include "graphics/view.h"
#include "objects/object_table.h"
#include "shading/chip_lights.h"
#include "shading/light_set.h"
#include "shading/tev.h"

// BUG: there is room for 8 lights here, but only for LIGHT_MAP_LIGHT_COUNT where RS_lightSetMapsSetLights puts them.
enum { MAX_LIGHTS = 8 };

extern "C" {

// Makes a light set and returns its bit, or 0 if all are used. Without options it has no flags and what no light reaches is black.
//
// BUG: the pictures get anisotropic_diffuse_atten twice, also where rim_diffuse_atten belongs, which is never used.
int RS_lightSetCreate(const char *name, const LightSetOptions *options)
{
    if (used_light_set_bits == 255)
        return 0;

    unsigned int i;
    for (i = 0; i < LIGHT_SET_COUNT; i++) {
        if (RS_isLightSetFree(i))
            break;
    }

    unsigned char bit = 1 << i;
    LightSet *set = &all_light_sets[i];
    used_light_set_bits |= bit;
    set->ambient_color = *(options ? &options->ambient_color : (const LightColor *)&render_state->black);
    set->ambient_color.alpha = 0;
    set->bit = bit;
    set->name = name;
    if (options)
        set->flags = options->flags;
    else
        set->flags = 0;
    set->normal_bending = options ? options->normal_bending : 1.0f; // 1 leaves the normals as they are
    set->direction = default_light_direction;
    set->view_direction = set->direction;
    if (set->flags & LIGHT_SET_HAS_MAPS)
        set->maps = RS_lightSetMapsCreate(options->anisotropic_angle, options->anisotropic_width, options->anisotropic_diffuse_atten,
                                          options->rim_angle, options->anisotropic_diffuse_atten, options->rim_intensity);
    else
        set->maps = 0;
    if (set->flags & LIGHT_SET_SCALE_2)
        set->full_brightness = 128;
    else if (set->flags & LIGHT_SET_OVERBRIGHT)
        set->full_brightness = 64;
    else
        set->full_brightness = 255;
    return bit;
}

// Before a view is drawn: gives each light set the direction of its light that shines from far away and is the main one.
void RS_lightSetsUpdateDirections(Matrix34 view_matrix, int view)
{
    unsigned int count;
    FrameLight *lights = RS_lightsGetAll(&count);
    Matrix34 turn;
    Matrix34 axes;
    Matrix34 inverse;
    Matrix34 to_light;

    RS_mtxFromRotX(turn, 90.0f);
    for (unsigned int i = 0; i < LIGHT_SET_COUNT; i++) {
        if (RS_isLightSetFree(i))
            continue;

        LightSet *set = &all_light_sets[i];
        const Vec3 *direction = &default_light_direction;
        unsigned int j;
        for (j = 0; j < count; j++) {
            const FrameLight *light = &lights[j];

            if (light->kind != FRAME_LIGHT_DIRECTION || !(light->light_sets & set->bit) || !(light->views >> view & 1))
                continue;
            if (light->flags & FRAME_LIGHT_MAIN) {
                direction = &light->direction;
                break;
            }
        }
        set->has_direction = j != count;
        set->direction = *direction;
        fn_8003E8E0(&set->view_direction, view_matrix, direction);
        RS_vec3Normalize(&set->view_direction);
        RS_vec3Normalize(&set->direction);
        RS_mtxFromZAxis(axes, &set->direction);
        PSMTXConcat(axes, axes, turn);
        RS_mtxInverse(set->light_matrix, axes);
        if (set->flags & LIGHT_SET_BENDS_NORMALS) {
            RS_mtxFromZAxis(to_light, &set->view_direction);
            RS_mtxInverseNoScale(inverse, to_light);
            inverse[2][0] *= set->normal_bending;
            inverse[2][1] *= set->normal_bending;
            inverse[2][2] *= set->normal_bending;
            PSMTXConcat(set->bent_normal_matrix, to_light, inverse);
            if (set == current_light_set)
                RS_meshDrawSetNormalMatrix(set->bent_normal_matrix);
        }
    }
}

// Removes all light sets.
void RS_lightSetsInit()
{
    current_light_set_bit = 0;
    used_light_set_bits = 0;
    current_light_set = 0;
    RS_memClear(all_light_sets, sizeof(all_light_sets));
    default_light_direction.RS_set(0.0f, -1.0f, 0.0f);
}

// Removes a light set.
void RS_lightSetFree(unsigned char light_set)
{
    LightSet *set = RS_lightSetFind(light_set);
    if (set->maps) {
        RS_lightSetMapsFree(set->maps, 0);
        set->maps = 0;
    }
    used_light_set_bits &= ~light_set;
}

// Frees the pictures of all light sets.
void RS_lightSetsFreeMaps()
{
    for (unsigned int i = 0; i < LIGHT_SET_COUNT; i++) {
        LightSet *set = &all_light_sets[i];
        if (!RS_isLightSetFree(i) && set->maps)
            RS_lightSetMapsFree(set->maps, 1);
    }
}

// Before a view is drawn: gives the lights that shine from far away to all light sets whose light comes from pictures.
void RS_lightSetsCollectLights(int view)
{
    ViewCamera *camera = RS_viewGet(view)->camera;

    for (unsigned int i = 0; i < LIGHT_SET_COUNT; i++) {
        LightSet *set = &all_light_sets[i];

        if (!RS_isLightSetFree(i) && set->maps) {
            Vec3 directions[MAX_LIGHTS];
            Color colors[MAX_LIGHTS];
            int count = RS_lightsFindDirectional(set->bit, view, MAX_LIGHTS, directions, colors, 0);

            RS_lightSetMapsSetLights(set->maps, view, &camera->view_matrix[0], &set->light_matrix, count, colors, directions);
        }
    }
}

// Has all pictures of all light sets done again.
void RS_lightSetsRedrawMaps()
{
    for (unsigned int i = 0; i < LIGHT_SET_COUNT; i++) {
        LightSet *set = &all_light_sets[i];
        if (!RS_isLightSetFree(i) && set->maps)
            RS_lightSetMapsMarkAll(set->maps);
    }
}

// Sets the picture of the light set in use that a material needs for its light: the plain, the anisotropic or the rim one as the view sees the lights, or the same
// one with a camera of its own (three further on). The last one is for what is drawn without a material.
void RS_lightSetLoadMap(const Material *material, int texture_map)
{
    LightMaps *maps = current_light_set->maps;
    int picture;

    if (material) {
        int flags = material->flags;

        if (flags & MATERIAL_LIGHT_PICTURE_1)
            picture = 1;
        else if (flags & MATERIAL_LIGHT_PICTURE_2)
            picture = 2;
        else
            picture = 0;
        if (flags & MATERIAL_XYZ_BUMPS)
            picture += 3;
    } else {
        picture = 6;
    }

    TextureObject *texture = &maps->textures[picture];
    maps->changes[picture] |= RS_isViewDrawn() ? 1 << current_view_number : (1 << MAX_LIGHT_VIEWS) - 1;
    fn_7F63A210(texture, texture_map);
}

// What is drawn from now on gets its light from this set.
void RS_lightSetUse(int light_set)
{
    LightSet *set = RS_lightSetFind(light_set);
    if (set) {
        if (light_set != current_light_set_bit) {
            current_light_set = set;
            current_light_set_bit = set->bit;
            RS_renderStateForgetView();
        }
        RS_meshDrawSetNormalMatrix(set->flags & LIGHT_SET_BENDS_NORMALS ? set->bent_normal_matrix : 0);
    }
}

// Sets the color of what no light of a set reaches.
void RS_lightSetSetAmbientColor(int light_set, const LightColor *color)
{
    LightSet *set = RS_lightSetFind(light_set);
    if (set) {
        set->ambient_color.red = color->red;
        set->ambient_color.green = color->green;
        set->ambient_color.blue = color->blue;
        set->ambient_color.alpha = 0;
    }
}

// Returns the color of what no light of a set reaches.
LightColor *RS_lightSetGetAmbientColor(int light_set)
{
    return &RS_lightSetFind(light_set)->ambient_color;
}

// Returns a light set.
LightSet *RS_lightSetGet(int light_set)
{
    return RS_lightSetFind(light_set);
}

// Returns what the colors on things in the light of this set are multiplied by, as RS_getColorScale does.
int RS_lightSetGetColorScale(int light_set)
{
    LightSet *set = RS_lightSetFind(light_set);
    if (set->flags & LIGHT_SET_SCALE_2)
        return SCALE_BY_2;
    if (set->flags & LIGHT_SET_OVERBRIGHT)
        return SCALE_BY_4;
    return SCALE_BY_1;
}

// Finds the light set with a bit.
// BUG: if there is none it returns what comes after the last one.
LightSet *RS_lightSetFind(int light_set)
{
    unsigned int i;
    for (i = 0; i < LIGHT_SET_COUNT; i++) {
        if (used_light_set_bits >> i & 1 && all_light_sets[i].bit == light_set)
            break;
    }
    return &all_light_sets[i];
}

// Reserves the lights of the graphics chip that are kept for other things than the lights of the frame.
void RS_keptLightsReserve()
{
    unsigned int i;

    used_kept_lights = 0;
    for (i = 0; i < KEPT_LIGHT_COUNT; i++)
        kept_lights[i] = RS_chipLightReserve("light_resource");
    for (i = 0; i < CHIP_LIGHT_COUNT; i++)
        chip_light_objects[i] = 0;
}

// Gives the lights of the graphics chip back that RS_keptLightsReserve has reserved.
void RS_keptLightsRelease()
{
    for (unsigned int i = 0; i < KEPT_LIGHT_COUNT; i++)
        RS_chipLightRelease(kept_lights[i]);
}

// Returns one of the kept lights that is not in use, and marks it as used. 0: there is none left.
int RS_keptLightObtain()
{
    for (unsigned int i = 0; i < KEPT_LIGHT_COUNT; i++) {
        if (!(used_kept_lights >> i & 1)) {
            used_kept_lights |= 1 << i;
            return kept_lights[i];
        }
    }
    return 0;
}

// One of the kept lights is not in use any more. BUG: this clears the bits of the light's number, not the one
// bit that RS_keptLightObtain has set.
void RS_keptLightRelease(int light)
{
    used_kept_lights &= ~(31 - fn_800186E0(light));
}

// Forgets what the first lights of the graphics chip were set to, so that RS_chipLightSet sets them again.
//
// BUG: the kept lights are not the first ones. RS_chipLightReserve gives away the last ones first, so what a kept light was set to is not forgotten.
void RS_keptLightsForgetObjects()
{
    for (unsigned int i = 0; i < KEPT_LIGHT_COUNT; i++)
        chip_light_objects[i] = 0;
}

// Sets a light of the graphics chip, unless it is set to this one already.
void RS_chipLightSet(int light, const LightObject *object, int is_forced)
{
    int number = 31 - fn_800186E0(light);

    if (is_forced || chip_light_objects[number] != object) {
        fn_7F63937C(object, light);
        chip_light_objects[number] = object;
    }
}

}
