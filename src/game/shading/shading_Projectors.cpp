#include "graphics/view.h"
#include "graphics_library.h"
#include "models/model.h"
#include "objects/object_table.h"
#include "shading/chip_lights.h"
#include "shading/light_set.h"
#include "shading/projected_light.h"
#include "shading/shadow.h"
#include "shading/tev.h"

// The alpha stays what it was.
static inline void RS_keepAlpha(int stage)
{
    setTevAlpha(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, RS_previousAlpha(stage), 0, 0, 1, 0, GX_TEVPREV);
}

// The picture that a light throws.
static inline void RS_loadLightTexture(ProjectedLight *light, int texture_map)
{
    if (light->other_texture)
        fn_7F63A210(light->other_texture, texture_map);
    else
        fn_7F63A210(light->flags & PROJECTED_LIGHT_USES_TEXTURE_2 ? &light->texture_2 : &light->texture, texture_map);
}

// Adds the stages for the lights that throw a picture on what is drawn (LightList): one for each light, one more for those that are also a light of the
// graphics chip, and one for those that get darker with the distance (distance_matrix). What the material has from the usual light is added on the way, by
// StageCounters::light_kinds. draw_flags: DRAW_WITHOUT_LIGHTS and DRAW_WITHOUT_NORMAL_LIGHTS leave out one of the two kinds of lights. color_input: what is there before.
void RS_lightListAddStages(LightList *lights, MaterialSetup *setup, int draw_flags, int color_input)
{
    unsigned int count = lights->RS_getCount();
    StageCounters *counters = setup->counters;
    int adds_light = counters->light_kinds != COUNTERS_UNLIT;
    int adds_white = counters->light_kinds == COUNTERS_UNLIT && !lights->RS_modulatesAmbient();
    int has_chip_light = 0;
    int stage;

    if (RS_lightListGet(lights, 0)->flags & PROJECTED_LIGHT_ADDITIVE && color_input == GX_CC_RASC) {
        stage = counters->tev_stage;
        fn_7F63B978(stage, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, CHANNEL_BOTH_0);
        setTevColor(stage, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_RASC, 0, 0, 1, 0, GX_TEVPREV);
        RS_keepAlpha(stage);
        RS_stageCountersAdd(counters, 1, 0, 0, 0);
        color_input = GX_CC_CPREV;
    }
    if (setup->has_vertex_light && counters->light_kinds == (COUNTERS_LIGHTS | COUNTERS_MODULATED_AMBIENT)) {
        stage = counters->tev_stage;
        fn_7F63B978(stage, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, CHANNEL_BOTH_0);
        fn_7F63B728(stage, COLOR_CONSTANT_K1);
        setTevColor(stage, GX_CC_KONST, GX_CC_ZERO, GX_CC_ZERO, color_input, 0, 0, 1, 0, GX_TEVPREV);
        RS_keepAlpha(stage);
        RS_stageCountersAdd(counters, 1, 0, 0, 0);
        color_input = GX_CC_CPREV;
    }

    int distance_map = GX_TEXMAP_NULL;

    for (unsigned int i = 0; i < count; i++) {
        ProjectedLight *light = RS_lightListGet(lights, i);
        int is_chip_light = (light->flags & (PROJECTED_LIGHT_DIRECTIONAL | PROJECTED_LIGHT_SPOT)) != 0;
        int gets_darker;
        int texture_coord;
        int texture_map;
        int picture;
        int added;

        if (light->flags & PROJECTED_LIGHT_USES_NORMALS ? draw_flags & DRAW_WITHOUT_NORMAL_LIGHTS : draw_flags & DRAW_WITHOUT_LIGHTS)
            continue;
        if ((light->flags & (PROJECTED_LIGHT_DIRECTIONAL | PROJECTED_LIGHT_HAS_DISTANCE_MATRIX)) == (PROJECTED_LIGHT_DIRECTIONAL
            | PROJECTED_LIGHT_HAS_DISTANCE_MATRIX)) {
            Matrix34 matrix;

            stage = counters->tev_stage;
            RS_stageCountersAdd(counters, 1, 0, 0, 0);
            if (distance_map == GX_TEXMAP_NULL) {
                distance_map = counters->texture_map;
                RS_stageCountersAdd(counters, 0, 0, 1, 0);
            }
            PSMTXConcat(matrix, light->distance_matrix, current_view->camera->facing_matrix[0]);
            fn_7F63A210(&shadow_textures->ramp, distance_map);
            GXLoadTexMtxImm(matrix, SECOND_MATRIX_19, MATRIX_IS_3X4);
            texture_coord = RS_stageCountersAddTexCoord(counters, COORDS_BY_3X4, COORDS_OF_POSITION, 0, 0, SECOND_MATRIX_19);
            fn_7F63B978(stage, texture_coord, distance_map, CHANNEL_BOTH_1);
            setTevColor(stage, GX_CC_RASA, GX_CC_ZERO, GX_CC_TEXC, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVREG2);
            RS_keepAlpha(stage);
            gets_darker = 1;
        } else {
            gets_darker = 0;
        }
        stage = counters->tev_stage;
        texture_map = counters->texture_map;
        RS_stageCountersAdd(counters, 0, 0, 1, 0);
        RS_projectedLightLoadMatrix(light, i);
        RS_loadLightTexture(light, texture_map);
        if (light->flags & PROJECTED_LIGHT_USES_NORMALS)
            texture_coord = RS_stageCountersAddTexCoord(counters, COORDS_BY_3X4, COORDS_OF_NORMAL, TEXTURE_MATRIX_0, 1, SECOND_MATRIX_11 + i * 3);
        else
            texture_coord = RS_stageCountersAddTexCoord(counters, COORDS_BY_3X4, COORDS_OF_POSITION, 0, 0, SECOND_MATRIX_11 + i * 3);
        if (is_chip_light) {
            int a;
            int b;

            if (!has_chip_light)
                RS_projectedLightLoadChipLight(light);
            fn_7F63B978(stage, texture_coord, texture_map, CHANNEL_BOTH_1);
            has_chip_light = 1;
            if (light->flags & PROJECTED_LIGHT_INVERTED) {
                a = GX_CC_TEXC;
                b = GX_CC_ZERO;
            } else {
                a = GX_CC_ZERO;
                b = GX_CC_TEXC;
            }
            added = GX_CC_ZERO;
            if (light->flags & PROJECTED_LIGHT_ADDITIVE) {
                if (color_input != GX_CC_RASC || i != 0) {
                    added = color_input;
                } else if (adds_light) {
                    added = GX_CC_RASC;
                    adds_light = 0;
                } else if (adds_white) {
                    added = GX_CC_KONST;
                    adds_white = 0;
                    fn_7F63B728(stage, COLOR_CONSTANT_K1);
                }
            }
            setTevColor(stage, a, b, gets_darker ? GX_CC_C2 : GX_CC_RASA, added, 0, 0, 1, 0,
                light->flags & PROJECTED_LIGHT_ADDITIVE ? GX_TEVPREV : GX_TEVREG2);
            RS_keepAlpha(stage);
            RS_stageCountersAdd(counters, 1, 0, 0, 0);
            if (light->flags & PROJECTED_LIGHT_ADDITIVE) {
                color_input = GX_CC_CPREV;
                continue;
            }
            stage = counters->tev_stage;
            texture_map = GX_TEXMAP_NULL;
            texture_coord = GX_TEXCOORD_NULL;
            picture = GX_CC_C2;
        } else {
            picture = GX_CC_TEXC;
        }
        added = GX_CC_ZERO;
        if (i == count - 1 && !(light->flags & PROJECTED_LIGHT_ADDITIVE)) {
            if (color_input != GX_CC_RASC && adds_light) {
                added = GX_CC_RASC;
                adds_light = 0;
            }
            if (added == GX_CC_ZERO && adds_white) {
                added = GX_CC_KONST;
                adds_white = 0;
                fn_7F63B728(stage, COLOR_CONSTANT_K1);
            }
        }
        fn_7F63B978(stage, texture_coord, texture_map, color_input == GX_CC_RASC ? CHANNEL_BOTH_0 : CHANNEL_BOTH_1);
        if (light->flags & PROJECTED_LIGHT_ADDITIVE)
            setTevColor(stage, picture, GX_CC_ZERO, GX_CC_ZERO, color_input, 0, 0, 1, 0, GX_TEVPREV);
        else
            setTevColor(stage, GX_CC_ZERO, color_input, picture, added, 0, 0, 1, 0, GX_TEVPREV);
        RS_keepAlpha(stage);
        RS_stageCountersAdd(counters, 1, 0, 0, 0);
        color_input = GX_CC_CPREV;
    }
    if (adds_light) {
        stage = counters->tev_stage;
        fn_7F63B978(stage, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, CHANNEL_BOTH_1);
        setTevColor(stage, GX_CC_CPREV, GX_CC_ZERO, GX_CC_ZERO, GX_CC_RASC, 0, 0, 1, 0, GX_TEVPREV);
        RS_keepAlpha(stage);
        RS_stageCountersAdd(counters, 1, 0, 0, 0);
    }
    if (adds_white) {
        stage = counters->tev_stage;
        fn_7F63B978(stage, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, CHANNEL_NONE);
        fn_7F63B728(stage, COLOR_CONSTANT_K1);
        setTevColor(stage, GX_CC_CPREV, GX_CC_ZERO, GX_CC_ZERO, GX_CC_KONST, 0, 0, 1, 0, GX_TEVPREV);
        RS_keepAlpha(stage);
        RS_stageCountersAdd(counters, 1, 0, 0, 0);
    }
}

// Gives the graphics chip the matrix from the view to a light's picture, for the i-th of the lights that something is drawn with.
void RS_projectedLightLoadMatrix(ProjectedLight *light, int i)
{
    ProjectedLights *lights = projected_lights;

    if (light->matrix_frame != shading_state->frame_count || light->matrix_view != current_view_number) {
        if (light->flags & PROJECTED_LIGHT_USES_NORMALS) {
            Matrix34 matrix;

            // A direction has no place, so the matrix only turns.
            __builtin_memcpy(matrix, current_view->camera->facing_matrix[0], sizeof(matrix));
            RS_setPositionByRows(matrix, zero_vector);
            PSMTXConcat(light->view_matrix, light->matrix, matrix);
        } else {
            PSMTXConcat(light->view_matrix, light->matrix, current_view->camera->facing_matrix[0]);
        }

        int frame = shading_state->frame_count;
        int view = current_view_number;

        light->matrix_view = view;
        light->matrix_frame = frame;
        for (unsigned int j = 0; j < LIGHT_LIST_SIZE; j++)
            lights->loaded_matrices[j] = 0;
    }
    if (lights->loaded_matrices[i] != &light->view_matrix) {
        GXLoadTexMtxImm(light->view_matrix, SECOND_MATRIX_11 + i * 3, MATRIX_IS_3X4);
        lights->loaded_matrices[i] = &light->view_matrix;
    }
}

// Gives the graphics chip a light that throws a picture as one of its lights.
void RS_projectedLightLoadChipLight(ProjectedLight *light)
{
    ProjectedLights *lights = projected_lights;
    int is_new;

    lights->chip_light = RS_keptLightObtain();
    if (light->light_frame != shading_state->frame_count || light->light_view != current_view_number) {
        Matrix34 &view_matrix = current_view->camera->view_matrix[0];
        Vec3 vector;

        if (light->flags & PROJECTED_LIGHT_DIRECTIONAL) {
            fn_8003E8E0(&vector, view_matrix, &light->direction);
            vector.RS_scaleBy(-1e10f);
            fn_7F639344(&light->light, vector.u.values[0], vector.u.values[1], vector.u.parts.z);
            fn_7F6390E4(&light->light, 0.0f, SPOT_OFF);
            fn_7F639274(&light->light, 0.0f, 0.0f, DISTANCE_OFF);
        } else {
            fn_8003E8E0(&vector, view_matrix, &light->direction);
            fn_7F639354(&light->light, vector.u.values[0], vector.u.values[1], vector.u.parts.z);
            PSMTXMultVec(&vector, view_matrix, &light->position);
            fn_7F639344(&light->light, vector.u.values[0], vector.u.values[1], vector.u.parts.z);
            RS_lightObjectSetRadius(&light->light, light->distance);
            fn_7F6390E4(&light->light, light->angle, SPOT_SHARP);
        }

        int frame = shading_state->frame_count;
        int view = current_view_number;

        light->light_view = view;
        light->light_frame = frame;
        is_new = 1;
    } else {
        is_new = 0;
    }
    RS_chipLightSet(lights->chip_light, &light->light, is_new);
    fn_7F63965C(CHANNEL_ALPHA_1, 1, COLOR_OF_REGISTER, COLOR_OF_REGISTER, lights->chip_light, DIFFUSE_CLAMPED, FALLOFF_SPOT);

    Color ambient;

    ambient.r = 0;
    ambient.g = 0;
    ambient.b = 0;
    ambient.a = light->ambient;
    GXSetChanAmbColor(CHANNEL_ALPHA_1, ambient);
}

extern "C" {

// Makes the list of all lights that throw a picture.
void RS_projectedLightsInit()
{
    projected_lights = (ProjectedLights *)RS_memAlloc(sizeof(ProjectedLights), 256);
}

}

// Makes a light that throws a picture, without a picture yet.
ProjectedLight::ProjectedLight()
{
    RS_projectedLightInit(this);
}

// Makes a light that throws a picture that belongs to something else.
ProjectedLight::ProjectedLight(TextureObject *texture)
{
    RS_projectedLightInit(this);
    other_texture = texture;
}

// Makes a light that throws one or two pictures.
ProjectedLight::ProjectedLight(TextureFile *file, TextureFile *file_2)
{
    RS_projectedLightInit(this);
    if (file)
        RS_textureInitFromFile(&texture, 0, file, 0, 1, 0.0f);
    if (file_2) {
        RS_textureInitFromFile(&texture_2, 0, file_2, 0, 1, 0.0f);
        flags |= PROJECTED_LIGHT_HAS_TEXTURE_2;
    }
}

// Takes the light's pictures out of the texture cache and gives its number back.
ProjectedLight::~ProjectedLight()
{
    ProjectedLights *lights = projected_lights;

    RS_textureCacheRemoveTexture(&texture);
    if (flags & PROJECTED_LIGHT_HAS_TEXTURE_2)
        RS_textureCacheRemoveTexture(&texture_2);
    lights->used_numbers[number >> 5] &= ~(1 << (number & 31));
    lights->all_lights[number] = 0;
}

// Has the light throw its second picture instead of the first one, if it has one, or the first one again.
void RS_projectedLightUseSecondTexture(ProjectedLight *light, int uses_texture_2)
{
    if (light->flags & PROJECTED_LIGHT_HAS_TEXTURE_2 && uses_texture_2)
        light->flags |= PROJECTED_LIGHT_USES_TEXTURE_2;
    else
        light->flags &= ~PROJECTED_LIGHT_USES_TEXTURE_2;
}

// Sets the matrix from a place in the world to one in the picture.
void RS_projectedLightSetMatrix(ProjectedLight *light, Matrix34 matrix)
{
    RS_memCopy(light->matrix, matrix, sizeof(light->matrix));
    light->matrix_frame = 0;
}

// Sets the matrix from a place in the world to one in the ramp that says how dark the light gets with the distance. 0: it does not get darker.
void RS_projectedLightSetDistanceMatrix(ProjectedLight *light, Matrix34 matrix)
{
    if (matrix) {
        RS_memCopy(light->distance_matrix, matrix, sizeof(light->distance_matrix));
        light->flags |= PROJECTED_LIGHT_HAS_DISTANCE_MATRIX;
    } else {
        light->flags &= ~PROJECTED_LIGHT_HAS_DISTANCE_MATRIX;
    }
}

// Has the light throw a picture that belongs to something else.
void RS_projectedLightSetTexture(ProjectedLight *light, TextureObject *texture)
{
    light->other_texture = texture;
    RS_renderStateForgetLights();
}

// Has the light shine from the same side everywhere. ambient: how bright its picture is on what faces away from it.
void RS_projectedLightSetDirectional(ProjectedLight *light, const Vec3 *direction, unsigned char ambient)
{
    light->direction = *direction;
    light->ambient = ambient;
    light->light_frame = 0;
    light->flags = light->flags & ~(PROJECTED_LIGHT_DIRECTIONAL | PROJECTED_LIGHT_SPOT) | PROJECTED_LIGHT_DIRECTIONAL;
    RS_renderStateForgetLights();
}

// Has the light shine from one place, up to a distance and into a cone with this angle. ambient: as above.
void RS_projectedLightSetSpot(ProjectedLight *light, const Vec3 *position, const Vec3 *direction, unsigned char ambient, float distance, float angle)
{
    light->position = *position;
    light->direction = *direction;
    light->ambient = ambient;
    light->distance = distance;
    light->angle = angle;
    light->light_frame = 0;
    light->flags = light->flags & ~(PROJECTED_LIGHT_DIRECTIONAL | PROJECTED_LIGHT_SPOT) | PROJECTED_LIGHT_SPOT;
    RS_renderStateForgetLights();
}

// Sets how bright the light is.
void RS_projectedLightSetBrightness(ProjectedLight *light, unsigned char brightness)
{
    Color color;

    color.r = color.g = color.b = color.a = brightness;
    light->brightness = brightness;
    fn_7F639370(&light->light, color);
}

// With this the picture of a light also colors the light that comes from everywhere.
void RS_projectedLightSetModulatesAmbient(ProjectedLight *light, int is_on)
{
    if (is_on)
        light->flags |= PROJECTED_LIGHT_MODULATES_AMBIENT;
    else
        light->flags &= ~PROJECTED_LIGHT_MODULATES_AMBIENT;
}

// With this what the light throws is added to the color instead of multiplied with it.
void RS_projectedLightSetAdditive(ProjectedLight *light, int is_on)
{
    if (is_on)
        light->flags |= PROJECTED_LIGHT_ADDITIVE;
    else
        light->flags &= ~PROJECTED_LIGHT_ADDITIVE;
}

// Sets whether the light's picture is there once or repeated.
void RS_projectedLightSetClamped(ProjectedLight *light, int clamps)
{
    int repeats = !clamps;

    if (light->other_texture)
        fn_7F639DA4(light->other_texture, repeats, repeats);
    fn_7F639DA4(&light->texture, repeats, repeats);
    fn_7F639DA4(&light->texture_2, repeats, repeats);
}

// With this the picture is read by which way the surface faces, not by its place.
void RS_projectedLightSetUsesNormals(ProjectedLight *light, int is_on)
{
    if (is_on)
        light->flags |= PROJECTED_LIGHT_USES_NORMALS;
    else
        light->flags &= ~PROJECTED_LIGHT_USES_NORMALS;
}

// Sets whether the light shines the same way everywhere, as from far away.
void RS_projectedLightSetDirectionalFlag(ProjectedLight *light, int is_on)
{
    if (is_on)
        light->flags |= PROJECTED_LIGHT_DIRECTIONAL;
    else
        light->flags &= ~PROJECTED_LIGHT_DIRECTIONAL;
}

// Sets whether the light shines from one place into a cone.
void RS_projectedLightSetSpotFlag(ProjectedLight *light, int is_on)
{
    if (is_on)
        light->flags |= PROJECTED_LIGHT_SPOT;
    else
        light->flags &= ~PROJECTED_LIGHT_SPOT;
}

// Sets up a light that throws a picture: white, straight down.
void RS_projectedLightInit(ProjectedLight *light)
{
    ProjectedLights *lights = projected_lights;

    RS_memClear(light, sizeof(ProjectedLight));
    light->number = RS_projectedLightsTakeNumber(lights);
    lights->all_lights[light->number] = light;
    light->matrix[0][0] = light->matrix[1][1] = light->matrix[2][2] = 1.0f;
    fn_7F639370(&light->light, render_state->white);
    light->brightness = 255;
    light->direction = minus_y_vector;
}

// Takes a free number for a light that throws a picture.
unsigned short RS_projectedLightsTakeNumber(ProjectedLights *lights)
{
    for (unsigned int i = 0; i < PROJECTED_LIGHT_COUNT; i++) {
        if (!(lights->used_numbers[i >> 5] & 1 << (i & 31))) {
            lights->used_numbers[i >> 5] |= 1 << (i & 31);
            return i;
        }
    }
    return PROJECTED_LIGHT_NONE;
}
