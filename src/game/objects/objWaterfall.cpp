
class type_info;
#pragma implementation "OBJwaterfall"

#include "audio/events.h"
#include "effects/effect.h"
#include "globals.h"
#include "graphics/image.h"
#include "graphics/rendering.h"
#include "graphics/view.h"
#include "graphics_library.h"
#include "level_data/level_data.h"
#include "level_data/object_create.h"
#include "math/vector.h"
#include "models/model.h"
#include "objects/object.h"
#include "objects/object_table.h"
#include "shading/light_set.h"
#include "shading/tev.h"
#include "shading/texture_priority.h"
#include "weapons/laser.h"

enum { DOTS_SIZE = 8, DOTS_FORMAT = 1 }; // of the random dots; GX_TF_I8

extern const Color waterfall_material_color; // white
extern const Color waterfall_ambient_color; // black

// The textures of the waterfalls, not loaded yet.
LoadedTexture waterfall_textures[2];

// Gets the textures of the waterfalls ready, for the first one. Counts the waterfalls.
int RS_waterfallsLoad(L3Dobject *l3d_obj)
{
    if (!waterfall_count) {
        for (unsigned int i = 0; i < 2; i++)
        {
            TextureFile *file = RS_textureFind(waterfall_texture_names[i], 0);

            RS_textureInit(&waterfall_textures[i], file, 0);
        }
        waterfall_dots = (unsigned char *)RS_memAlloc(DOTS_SIZE * DOTS_SIZE, 6);

        // the shape is random, but the random numbers of the game go on as if it had used none
        int seed = RS_randGetSeed();

        for (unsigned int i = 0; i < DOTS_SIZE * DOTS_SIZE; i++)
            waterfall_dots[i] = RS_randInt();
        DCFlushRange(waterfall_dots, DOTS_SIZE * DOTS_SIZE);
        RS_randSetSeed(seed);
        fn_7F63999C(&waterfall_dots_texture, waterfall_dots, DOTS_SIZE, DOTS_SIZE, DOTS_FORMAT, 1, 1, 0);
        fn_7F639C30(&waterfall_dots_texture, 1, 1, 0.0f, 0.0f, 0.0f, 0, 0, 0);
    }
    waterfall_count++;
    return 1;
}

// Sets up a waterfall from the level data.
void OBJwaterfall::RS_initFromLevel(L3Dobject *l3d_obj)
{
    RS_l3dGetTransform(&RS_changeTransform(), l3d_obj);
    RS_applyTransform();

    L3Dcommon *common = l3d_obj->RS_getCommon();

    if (common) {
        RS_objectAddType(this, GRP_DRAW_IN_TGT_COMP);
        if (common->vrml) {
            RS_objectSetModelByName(this, common->vrml, 0, 0);
            RS_waterfallCountSprayPlaces(this);
            if (model_handle)
                RS_modelInstanceChangeFlags(model_handle, INSTANCE_FLAG_AT_ONCE | INSTANCE_FLAG_NO_MATERIAL, 0);
        }
    }
    RS_objectAddType(this, GRP_HARMLESS);
    RS_objectAddType(this, GRP_FX_POST_RENDER);
    RS_setSoundOn(1);

    L3Dwaterfall *data = (L3Dwaterfall *)l3d_obj;

    has_foam = data->has_foam ? 1 : 0;
    first_shift = 0.0f;
    second_shift = 0.0f;
    third_shift = 0.0f;
    distortion_shift_x = 0.0f;
    distortion_shift_y = 0.0f;
    distortion_angle = 0.0f;
    texture_strength = data->texture_strength;
    foam_strength = data->foam_strength;
    plain_strength = data->plain_strength;
    color.r = data->red;
    color.g = data->green;
    color.b = data->blue;
    color.a = 255;
    first_speed = data->first_speed;
    foam_second_speed = data->foam_second_speed;
    foam_third_speed = data->foam_third_speed;
    plain_second_speed = data->plain_second_speed;
    plain_third_speed = data->plain_third_speed;
    first_scale = data->first_scale;
    foam_second_scale = data->foam_second_scale;
    foam_third_scale = data->foam_third_scale;
    plain_second_scale = data->plain_second_scale;
    plain_third_scale = data->plain_third_scale;
    foam_third_offset = data->foam_third_offset;
    plain_third_offset = data->plain_third_offset;
    effect = -1;
}

static inline void startEffect(OBJwaterfall *waterfall)
{
    if (waterfall->spray_count > 1)
        waterfall->effect = RS_fxSpawnWaterfallSpray(waterfall->handle, 0);
}

// Updates a waterfall: moves its textures down and what distorts the picture behind it around, and keeps its effect alive.
void OBJwaterfall::RS_update()
{
    WObject::RS_update();

    float seconds = frame_seconds;

    first_shift -= seconds * first_speed;
    if (has_foam) {
        second_shift -= seconds * foam_second_speed;
        third_shift -= seconds * foam_third_speed;
    } else {
        second_shift -= seconds * plain_second_speed;
        third_shift -= seconds * plain_third_speed;
    }

    float time = frame_seconds * 2.0f;
    distortion_shift_x += time * 0.05f;
    distortion_shift_y += time * 0.1f;
    distortion_angle += time * 0.025f;

    RS_mtxIdentity(texture_matrices[0]);
    texture_matrices[0][1][1] = -1.0f;
    texture_matrices[0][1][3] = 1.0f;
    fn_8003ED14(texture_matrices[0], first_scale);
    fn_8003ED90(texture_matrices[0], 0.0f, first_shift, 0.0f);

    RS_mtxIdentity(texture_matrices[1]);
    texture_matrices[1][1][1] = -1.0f;
    texture_matrices[1][1][3] = 1.0f;
    fn_8003ED14(texture_matrices[1], has_foam ? foam_second_scale : plain_second_scale);
    fn_8003ED90(texture_matrices[1], 0.0f, second_shift, 0.0f);

    RS_mtxIdentity(texture_matrices[2]);
    texture_matrices[2][1][1] = -1.0f;
    texture_matrices[2][1][3] = 1.0f;
    fn_8003ED14(texture_matrices[2], has_foam ? foam_third_scale : plain_third_scale);
    fn_8003ED90(texture_matrices[2], has_foam ? foam_third_offset : plain_third_offset, third_shift, 0.0f);

    RS_mtxFromScale(texture_matrices[3], 1.0f);
    fn_8003ED90(texture_matrices[3], distortion_shift_x, distortion_shift_y, 0.0f);
    RS_mtxRotZ(texture_matrices[3], distortion_angle);

    if (RS_fxWaterfallSprayIsAllowed()) {
        if (effect == -1) {
            startEffect(this);
        } else if (!PDLManager::RS_getPtrById(effect)) {
            effect = -1;
            startEffect(this);
        }
    }
}

// How many times the light of the light set in use is doubled.
static inline int getLightScale()
{
    if (current_light_set->flags & LIGHT_SET_SCALE_2)
        return 1;
    if (current_light_set->flags & LIGHT_SET_OVERBRIGHT)
        return 2;
    return 0;
}

static inline void useTexture(LoadedTexture *texture, int texture_map)
{
    fn_7F63A210(&texture->texture, texture_map);
}

// Draws a waterfall: up to three textures that move at different speeds, over a distorted copy of its own texture. With a second layer of
// water it needs two more stages. The light that falls on it is multiplied with its color.
void OBJwaterfall::RS_draw(int mode)
{
    int stages;
    int texture_coords;
    int textures;
    int light_channels;

    if (mode != 2)
        return;

    RS_viewportPopFog(current_view->viewport);
    int has_haze = RS_scatteringIsOn();
    RS_shadingResetMaterial(shading_state);

    setTevColor(0, 15, 15, 15, 15, 0, 0, 1, 0, 0);
    setTevAlpha(0, 7, 7, 7, 4, 0, 0, 1, 0, 3);
    fn_7F63B978(0, 0, 0, 255);
    GXSetTexCoordGen2(0, 1, 4, 51, 0, 125);
    setTevColor(1, 15, 15, 15, 15, 0, 0, 1, 0, 0);
    setTevAlphaSwap(1, 7, 7, 7, 4, 0, 0, 1, 0, 0, 1);
    fn_7F63B978(1, 1, 1, 255);
    GXSetTexCoordGen2(1, 1, 4, 54, 0, 125);
    setTevColor(2, 15, 15, 15, 15, 0, 0, 1, 0, 0);
    setTevAlphaSwap(2, 0, 4, 3, 7, 0, 0, 1, 0, 3, 1);
    fn_7F63B978(2, 2, 1, 255);
    GXSetTexCoordGen2(2, 1, 4, 57, 0, 125);

    if (has_foam) {
        setTevColor(3, 15, 8, 10, 15, 0, 0, 1, getLightScale(), 0);
        setTevAlphaSwap(3, 7, 4, 1, 7, 0, 0, 1, 0, 0, 1);
        fn_7F63B978(3, 3, 3, has_haze ? 5 : 4);
        GXSetTexCoordGen2(3, 1, 4, 48, 0, 125);
        setTevColor(4, 15, 7, 10, 15, 0, 0, 1, getLightScale(), 3);
        setTevAlpha(4, 7, 3, 2, 7, 0, 0, 1, 0, 3);
        fn_7F63B978(4, 255, 255, has_haze ? 5 : 4);
        setTevColor(5, 0, 6, 7, 15, 0, 0, 1, 0, 0);
        setTevAlpha(5, 3, 7, 7, 0, 0, 0, 1, 0, 0);
        fn_7F63B978(5, 255, 255, 255);
        setTevColor(6, 15, 15, 15, 0, 0, 0, 1, 0, 0);
        setTevAlphaSwap(6, 7, 0, 4, 7, 0, 0, 1, 0, 0, 1);
        fn_7F63B978(6, 4, 2, 255);
        GXSetTexCoordGen2(4, 1, 4, 60, 0, 125);
        stages = 7;
        texture_coords = 5;
        textures = 4;
    } else {
        setTevColor(3, 15, 7, 10, 15, 0, 0, 1, getLightScale(), 0);
        setTevAlpha(3, 7, 3, 2, 7, 0, 0, 1, 0, 0);
        fn_7F63B978(3, 255, 255, has_haze ? 5 : 4);
        setTevColor(4, 15, 15, 15, 0, 0, 0, 1, 0, 0);
        setTevAlphaSwap(4, 7, 0, 4, 7, 0, 0, 1, 0, 0, 1);
        fn_7F63B978(4, 3, 2, 255);
        GXSetTexCoordGen2(3, 1, 4, 60, 0, 125);
        stages = 5;
        texture_coords = 4;
        textures = 3;
    }

    Sphere sphere;
    RS_modelInstanceGetLocalSphere(model_handle, &sphere);
    RS_lightsUseForSphere(&sphere.center, 0, sphere.radius);
    RS_shadingResetChanCtrl(0);

    Color ambient = current_light_set->ambient_color.RS_asColor();
    ambient.r = (unsigned int)color.r * ambient.r / 255;
    ambient.g = (unsigned int)color.g * ambient.g / 255;
    ambient.b = (unsigned int)color.b * ambient.b / 255;
    ambient.a = (unsigned int)color.a * ambient.a / 255;
    if (has_haze) {
        light_channels = 5;
        GXSetChanAmbColor(0, waterfall_ambient_color);
        GXSetChanMatColor(0, waterfall_material_color);
        GXSetChanAmbColor(1, ambient);
        GXSetChanMatColor(1, color);
    } else {
        light_channels = 1;
        GXSetChanAmbColor(0, ambient);
        GXSetChanMatColor(0, color);
        GXSetChanAmbColor(1, waterfall_ambient_color);
        GXSetChanMatColor(1, waterfall_material_color);
    }
    RS_shadingSetChanCtrl(light_channels, 0, 0, 1, has_haze);
    if (has_haze) {
        StageCounters counters;

        RS_stageCountersClear(&counters);
        counters.tev_stage = stages;
        counters.tex_coord = texture_coords;
        counters.texture_map = textures;
        RS_effectAddFogStages(&counters, 4, 1);
        RS_stageCountersApply(&counters);
    } else {
        GXSetNumTevStages(stages);
        GXSetNumTexGens(texture_coords);
    }

    Color strength;
    strength.a = texture_strength;
    GXSetTevColor(1, strength);
    strength.a = has_foam ? foam_strength : plain_strength;
    GXSetTevColor(2, strength);
    GXSetAlphaCompare(7, 0, 0, 7, 0);
    GXSetBlendMode(1, 4, 5, 0);
    GXSetZMode(1, 3, 0);
    GXSetZCompLoc(1);
    GXSetCullMode(0);

    fn_7F63A210(&waterfall_dots_texture, 0);
    useTexture(&waterfall_textures[1], 1);
    fn_7F63A210(RS_materialGetTexture(&RS_modelInstanceGetMaterials(model_handle)->materials[0], 0), 2);
    if (has_foam)
        useTexture(&waterfall_textures[0], 3);
    if (has_foam)
        GXLoadTexMtxImm(texture_matrices[0], 48, 1);
    GXLoadTexMtxImm(texture_matrices[1], 54, 1);
    GXLoadTexMtxImm(texture_matrices[2], 57, 1);
    GXLoadTexMtxImm(texture_matrices[3], 51, 1);
    RS_modelInstanceDraw(model_handle, 1, 0, matrix, 0, 0.0f, 0);
    RS_viewportPushFog(current_view->viewport, 0, 0.0f, 0.0f, 0);
}

OBJwaterfall *OBJwaterfall::RS_create(int type)
{
    return new OBJwaterfall(type);
}

// Removes a waterfall. With the last one, the textures of the waterfalls go away.
void OBJwaterfall::RS_delete()
{
    RS_setSoundOn(0);
    if (model_handle) {
        RS_modelInstanceRemove(model_handle);
        model_handle = 0;
    }
    if (--waterfall_count == 0) {
        for (unsigned int i = 0; i < 2; i++)
            RS_textureFree(&waterfall_textures[i]);
        RS_memFreeLater(waterfall_dots, 4);
        RS_textureCacheRemoveTexture(&waterfall_dots_texture);
    }
    delete this;
}

// Counts the places in the model of a waterfall where its spray comes from.
void RS_waterfallCountSprayPlaces(OBJwaterfall *waterfall)
{
    ModelNodeSearch search;

    waterfall->spray_count = 0;
    if (RS_modelNodeSearchStart(&search, waterfall->model_handle, 0)) {
        do {
            if (!RS_gsysStrncmpNoCase(search.name, "loc_wtr_spray_", 14))
                waterfall->spray_count++;
        } while (RS_modelNodeSearchNext(&search));
    }
}

// Starts or stops the sound of a waterfall. Only two levels have one: Dantooine, and Omega 4, where it depends on the part.
void OBJwaterfall::RS_setSoundOn(int is_on)
{
    int part;

    switch (RS_levelHistoryGet(&part, 0)) {
    case 16:
        if (is_on)
            RS_eventTurnOnAtObject(*this, "dantooine_waterfall");
        else
            RS_eventTurnOffAtObject(*this, "dantooine_waterfall");
        break;
    case 23:
        if (part == 0) {
            if (is_on)
                RS_eventTurnOnAtObject(*this, "omega4_waterfall_ext");
            else
                RS_eventTurnOffAtObject(*this, "omega4_waterfall_ext");
        } else {
            if (is_on)
                RS_eventTurnOnAtObject(*this, "omega4_waterfall_int");
            else
                RS_eventTurnOffAtObject(*this, "omega4_waterfall_int");
        }
        break;
    }
}
