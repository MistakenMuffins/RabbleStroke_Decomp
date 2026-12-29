// The class FXPDLWaterfallSpray.

class type_info;
#pragma implementation "FXPDLWaterfallSpray"

#include "effects/effect.h"
#include "effects/effect_params.h"
#include "effects/fx_settings.h"
#include "effects/vfx_color.h"
#include "globals.h"
#include "graphics/display_list.h"
#include "graphics/view.h"
#include "graphics_library.h"
#include "levels/level.h"
#include "math_asm.h"
#include "models/model.h"
#include "objects/object.h"
#include "objects/object_table.h"
#include "particles/pdl_manager.h"
#include "shading/tev.h"

// Reads a whole number, with or without a minus sign.
inline int RS_readNumber(const char *text)
{
    int number = 0;
    int is_negative = 0;

    if (*text == '-') {
        is_negative = 1;
        text++;
    }

    char c = *text++;

    while (c) {
        if (c < '0')
            break;
        if (c > '9')
            break;
        number *= 10;
        number += c - '0';
        c = *text++;
    }
    return is_negative ? -number : number;
}

// Sets up the spray along the edge of a waterfall. The edge goes through the parts of the waterfall's model that are called loc_wtr_spray_0 to 63: neighbours are joined
// by a line, and a number that is left out makes a gap.
void FXPDLWaterfallSpray::RS_init(int object_handle, const FXPARAM_WaterfallSpray *params)
{
    this->params = params;

    R3Object *object = RS_handleToObject(object_handle);

    transform = object->transform;
    transform.velocity.RS_clear();
    transform.speed = 0.0f;
    emit_count = -1;
    new_life_time_random = 0.0f;
    new_life_time = 0.0f;
    emit_rate = params->releasePerSecMin;
    emit_rate_random = params->releasePerSecMax - params->releasePerSecMin;
    emit_rate_decrease_decrease = 0.0f;
    emit_rate_decrease = 0.0f;
    lod = &params->lod;

    Matrix34 matrix;
    Matrix34 part_matrix;
    int has_place[WATERFALL_PLACES];

    Mtx43ToMtxScaled(&transform, matrix);
    RS_memClear(has_place, sizeof(has_place));

    ModelNodeSearch search;

    if (RS_modelNodeSearchStart(&search, object->model_handle, 0)) {
        do {
            if (RS_gsysStrncmpNoCase(search.name, "loc_wtr_spray_", sizeof("loc_wtr_spray_") - 1) == 0) {
                int place = RS_readNumber(search.name + sizeof("loc_wtr_spray_") - 1);

                has_place[place] = 1;
                RS_modelGetNodeMatrix(part_matrix, object->model_handle, matrix, search.index);
                RS_transformFromMtx(&places[place], part_matrix);
            }
        } while (RS_modelNodeSearchNext(&search));
    }

    int first = 0;

    while (first < WATERFALL_PLACES && !has_place[first])
        first++;
    line_count = 0;
    for (int from = first; from < WATERFALL_PLACES - 1; from++) {
        int to = from + 1;

        if (has_place[to]) {
            lines[line_count].from = from;
            lines[line_count].to = to;
            places[from].velocity.RS_setDifference(places[to].position, places[from].position);
            line_count++;
        } else {
            from = to;
            while (from < WATERFALL_PLACES - 1 && !has_place[from])
                from++;
        }
    }
}

// Sets up a new cloud of spray somewhere along one of the edges that the water falls over.
void FXPDLWaterfallSpray::RS_emit(void *data)
{
    WaterfallParticle *particle = (WaterfallParticle *)data;
    int from = lines[RS_randInt() % line_count].from;
    Vec3 velocity;

    particle->position.RS_setAlong(places[from].position, places[from].velocity, RS_randFloat());
    particle->position.RS_addScaled(places[from].rotation[1],
        RS_randIntRange(params->emitYOffsetMinMul, params->emitYOffsetMaxMul) * params->emitYOffset);
    if (params->maxZ_extrude != 0.0f)
        particle->position.RS_addScaled(places[from].rotation[2], RS_randRange(params->minZ_extrude, params->maxZ_extrude));
    RS_STORE_PACKED_VECTOR(particle->side, places[from].rotation[0]);
    RS_STORE_PACKED_VECTOR(particle->up, places[from].rotation[1]);
    RS_storeShort(particle->life_time, RS_randIntRange(params->lifetimeMinMul, params->lifetimeMaxMul) * params->lifetime, 7);

    RS_rotateAroundAxisDeg(velocity, places[from].rotation[1], places[from].rotation[0],
        RS_randIntRange(params->emitAngleMin, params->emitAngleMax));
    velocity.RS_scale(RS_randIntRange(params->speedMinMul, params->speedMaxMul) * params->speed);
    velocity.u.values[1] += RS_randIntRange(params->verticalBoostMinMul, params->verticalBoostMaxMul) * params->verticalBoost;
    particle->speed = RS_vec3Normalize(&velocity);
    RS_STORE_PACKED_VECTOR(particle->direction, velocity);

    RS_storeShort(particle->frame, RS_min(RS_randIntRange(params->startframeMinMul, params->startframeMaxMul) * params->startframe,
        waterfall_spray_pictures.texture_count), 7);
    particle->frame_speed = RS_randIntRange(params->animSpeedMinMul, params->animSpeedMaxMul) * params->animSpeed;
    particle->gravity = RS_randIntRange(params->gravityMinMul, params->gravityMaxMul) + params->gravity;
    particle->size = RS_randIntRange(params->sizeMinMul, params->sizeMaxMul) * params->size;
    particle->size_grow = RS_randIntRange(params->growMinMul, params->growMaxMul) * params->grow;
    RS_storeShort(particle->angle.value, RS_randRange(-3.1415927f, 3.1415927f), 7);
    RS_storeShort(particle->angle.speed, RS_randSign(RS_toRadians(RS_randRange(params->spinDegPerSecMin, params->spinDegPerSecMax))), 7);
    RS_storeShort(particle->alpha.value, 1.0f, 7);
    RS_storeShort(particle->alpha.speed,
        RS_randIntRange(params->alphaFadeMinMul, params->alphaFadeMaxMul) * params->alphaFade * (1.0f / 255.0f), 7);
    particle->tint = params->baseColor;
    RS_fxColorRandomizeRange(&particle->tint, params->col_HUE_percentage, params->col_SAT_percentageMin, params->col_SAT_percentageMax,
        params->col_BRI_percentageMin, params->col_BRI_percentageMax);
}

// Moves a puff of the spray of a waterfall for one frame: its animation, its size, its fall, how it fades and its angle. Returns whether it stays.
int FXPDLWaterfallSpray::RS_updateParticle(void *data, float seconds)
{
    WaterfallParticle *particle = (WaterfallParticle *)data;
    float frame = RS_loadShort(particle->frame, 7);

    frame += particle->frame_speed * seconds;
    if (frame >= waterfall_spray_pictures.texture_count)
        return 0;
    RS_storeShort(particle->frame, frame, 7);

    float life_time = RS_loadShort(particle->life_time, 7);
    life_time -= seconds;
    if (life_time <= 0.0f)
        return 0;
    RS_storeShort(particle->life_time, life_time, 7);

    particle->size += particle->size_grow * seconds;
    if (particle->size <= 0.0f)
        return 0;

    Vec3 velocity;
    RS_LOAD_PACKED_VECTOR(velocity, particle->direction);
    velocity.RS_scale(particle->speed);
    particle->position.RS_addScaled(velocity, seconds);
    velocity.u.values[1] -= particle->gravity * seconds;
    particle->speed = RS_vec3Normalize(&velocity);
    RS_STORE_PACKED_VECTOR(particle->direction, velocity);

    float alpha = RS_loadShort(particle->alpha.value, 7);
    float alpha_decrease = RS_loadShort(particle->alpha.speed, 7);
    alpha -= alpha_decrease * seconds;
    if (alpha <= 0.0f)
        return 0;
    RS_storeShort(particle->alpha.value, alpha, 7);

    float angle = RS_loadShort(particle->angle.value, 7);
    float rotation_speed = RS_loadShort(particle->angle.speed, 7);
    angle += rotation_speed * seconds;
    while (angle >= 3.1415927f)
        angle -= 6.2831855f;
    while (angle <= -3.1415927f)
        angle += 6.2831855f;
    RS_storeShort(particle->angle.value, angle, 7);
    return 1;
}

// Draws a puff of the spray of a waterfall: a square that faces the camera, with a picture of its animation fading into the next one. It fades
// at the end of its life, and when it covers too much of the view.
void FXPDLWaterfallSpray::RS_drawParticle(void *data, u8 **cursor)
{
    WaterfallParticle *particle = (WaterfallParticle *)data;

    if (!RS_sphereInView(&particle->position, particle->size, &pdl_views[pdl_view_number]->camera->planes))
        return;

    int scattering = params->scattering;
    const Matrix34 &facing = pdl_views[pdl_view_number]->camera->facing_matrix[0];
    Vec3 right;
    Vec3 up;
    Vec3 corner_b;
    Vec3 corner_a;
    Vec3 view_position;
    Vec3 diagonal;
    float cosine;
    float angle = RS_loadShort(particle->angle.value, 7);
    float sine = RS_sinCos(&cosine, angle);
    float size = particle->size;
    u8 alpha = particle->tint.a;

    RS_SET_FACING_AXES(right, up, facing, cosine, sine);
    RS_SET_CORNERS(corner_a, corner_b, right, up, size);

    float strength = RS_loadShort(particle->alpha.value, 7);

    if (params->fadeOutWhenLifeBelow > 0.0f) {
        float life_time = RS_loadShort(particle->life_time, 7);

        if (life_time <= params->fadeOutWhenLifeBelow)
            strength *= life_time / params->fadeOutWhenLifeBelow;
    }
    alpha = (u8)(alpha * strength);
    PSMTXMultVec(&view_position, pdl_views[pdl_view_number]->camera->view_matrix[1], &particle->position);

    const ViewCamera *camera = pdl_views[pdl_view_number]->camera;

    if (view_position.u.values[2] >= -camera->near_distance)
        return;

    const float (*projection)[4] = camera->projection;

    diagonal.RS_setDifference(corner_a, corner_b);

    float length = RS_vec3Length(&diagonal);
    float coverage = length * (-projection[1][1] / view_position.u.values[2]);

    if (coverage > params->coverageBegin) {
        if (coverage >= params->coverageEnd)
            alpha = 0;
        else
            alpha = (u8)(alpha * (1.0f - (coverage - params->coverageBegin) / (params->coverageEnd - params->coverageBegin)));
    }
    if (!alpha)
        return;

    float frame = RS_loadShort(particle->frame, 7);
    int next_picture = (int)frame;
    int picture = next_picture - 1;

    if (picture < 0)
        picture = waterfall_spray_pictures.frame_count - 1;

    // How much of the first picture there is.
    u8 share = (u8)((1.0f - (frame - next_picture)) * 255.0f);
    DisplayListWriter writer(*cursor);

    if (scattering) {
        Color color;

        color.a = share;
        writer.RS_setStageColor(1, color);
        color = particle->tint;
        color.a = alpha;
        writer.RS_setStageColor(2, color);
    }
    writer.RS_setPixels(0, waterfall_spray_pictures.pixels[picture]);
    writer.RS_setPixels(1, waterfall_spray_pictures.pixels[next_picture]);

    u8 black = 0;

    writer.RS_begin(DISPLAY_LIST_QUADS, 4);
    RS_WRITE_SUM(writer, particle->position, corner_a);
    RS_WRITE_BLENDED_CORNER(writer, scattering, black, share, particle->tint, alpha, (u8)0, (u8)0);
    RS_WRITE_SUM(writer, particle->position, corner_b);
    RS_WRITE_BLENDED_CORNER(writer, scattering, black, share, particle->tint, alpha, (u8)1, (u8)0);
    RS_WRITE_DIFFERENCE(writer, particle->position, corner_a);
    RS_WRITE_BLENDED_CORNER(writer, scattering, black, share, particle->tint, alpha, (u8)1, (u8)1);
    RS_WRITE_DIFFERENCE(writer, particle->position, corner_b);
    RS_WRITE_BLENDED_CORNER(writer, scattering, black, share, particle->tint, alpha, (u8)0, (u8)1);
}

// Sets up the graphics chip for drawing the spray of a waterfall: two frames of its animation at once, one fading into the other. With scattering the haze of the
// air is added.
void FXPDLWaterfallSpray::RS_preDraw()
{
    int scattering = params->scattering;
    StageCounters counters;

    RS_shadingResetMaterial(shading_state);
    if (!scattering) {
        GXSetNumTevStages(3);
        setTevColor(0, 15, 15, 15, 15, 0, 0, 1, 0, 0);
        setTevColor(1, 15, 15, 15, 15, 0, 0, 1, 0, 0);
        setTevColor(2, 15, 15, 15, 10, 0, 0, 1, 0, 0);
        setTevAlpha(0, 7, 4, 5, 7, 0, 0, 1, 0, 0);
        setTevAlpha(1, 4, 7, 5, 0, 0, 0, 1, 0, 0);
        setTevAlpha(2, 7, 0, 5, 7, 0, 0, 1, 0, 0);
        fn_7F63B978(0, 0, 0, 4);
        fn_7F63B978(1, 0, 1, 4);
        fn_7F63B978(2, 255, 255, 5);
        GXSetNumTexGens(1);
    } else {
        setTevColor(0, 15, 15, 15, 15, 0, 0, 1, 0, 0);
        setTevColor(1, 15, 15, 15, 15, 0, 0, 1, 0, 0);
        setTevColor(2, 15, 15, 15, 4, 0, 0, 1, 0, 0);
        setTevAlpha(0, 7, 4, 1, 7, 0, 0, 1, 0, 0);
        setTevAlpha(1, 4, 7, 1, 0, 0, 0, 1, 0, 0);
        setTevAlpha(2, 7, 0, 2, 7, 0, 0, 1, 0, 0);
        fn_7F63B978(0, 0, 0, 255);
        fn_7F63B978(1, 0, 1, 255);
        fn_7F63B978(2, 255, 255, 255);
    }
    GXSetTexCoordGen2(0, 1, 4, 60, 0, 125);
    GXSetBlendMode(1, 4, 5, 0);
    GXSetZMode(1, 3, 0);
    GXSetZCompLoc(1);
    GXSetCullMode(0);
    GXSetNumChans(0);
    fn_7F63965C(4, 0, 0, 0, 0, 0, 2);
    fn_7F63965C(5, 0, 0, 0, 0, 0, 2);
    GXClearVtxDesc();
    GXSetVtxDesc(9, 1);
    if (!scattering) {
        GXSetVtxDesc(11, 1);
        GXSetVtxDesc(12, 1);
    }
    GXSetVtxDesc(13, 1);
    GXSetVtxAttrFmt(0, 9, 1, 4, 0);
    if (!scattering) {
        GXSetVtxAttrFmt(0, 11, 1, 5, 0);
        GXSetVtxAttrFmt(0, 12, 1, 5, 0);
    }
    GXSetVtxAttrFmt(0, 13, 1, 0, 0);
    GXLoadPosMtxImm(current_view->camera->view_matrix[0], 0);
    GXSetCurrentMtx(0);
    fn_7F63A210(&waterfall_spray_pictures.textures[0], 0);
    fn_7F63A210(&waterfall_spray_pictures.textures[1], 1);
    if (scattering) {
        RS_stageCountersClear(&counters);
        counters.tev_stage = 3;
        counters.tex_coord = 1;
        counters.texture_map = 2;
        RS_effectAddFogStages(&counters, 4, 0);
        RS_stageCountersApply(&counters);
    }
}

// Makes the spray of a waterfall. params: 0 for the usual settings. Returns the effect's handle, or -1.
int RS_fxSpawnWaterfallSpray(int object_handle, const FXPARAM_WaterfallSpray *params)
{
    if (!params) {
        if (current_game->is_on_speeder_bike || !current_game->has_no_landscape)
            params = &fxparam_waterfall_spray_gnd;
        else
            params = &fxparam_waterfall_spray_flt;
    }

    int priority = 22;

    if (params->pPrio)
        priority = params->pPrio;

    int id = RS_pdlCreate<FXPDLWaterfallSpray>(priority, 27, params->sizeOfPool);
    FXPDLWaterfallSpray *spray = dynamic_cast<FXPDLWaterfallSpray *>(PDLManager::RS_getPtrById(id));

    if (spray) {
        if (params->pPrio)
            spray->flags |= PDLSYS_HAS_PRIORITY;
        if (params->pProtected)
            spray->flags |= PDLSYS_FLAG_REALLY_DELETE_PROTECTED;
        spray->RS_init(object_handle, params);
        RS_pdlSetData(id, params);
    }
    return id;
}

// Resets the graphics chip after an effect has been drawn: the constant color of the first stage and the numbers of its stages.
void FXPDLWaterfallSpray::RS_postDraw()
{
    RS_constantColorsClear();
    fn_7F63B784(0, 0);
}

const Sphere *FXPDLWaterfallSpray::RS_getDataBounds(float *growth_scale)
{
    if (data) {
        *growth_scale = data->bsphere.growth_scale;
        return &data->bsphere.RS_getSphere();
    }
    return 0;
}

FXPDLWaterfallSpray::FXPDLWaterfallSpray(int max_particles) : PDLSystem(sizeof(WaterfallParticle), max_particles)
{
    flags |= PDLSYS_IGNORES_ROOMS | PDLSYS_HAS_DRAW_UPDATE | PDLSYS_CAN_BE_DELETED;
}

FXPDLWaterfallSpray::~FXPDLWaterfallSpray()
{
    PDLSystem::RS_leaveManager();
}

void FXPDLWaterfallSpray::RS_setPackedFormats()
{
    RS_SET_PACKED_FORMATS(PACKED_FORMAT(PACKED_S8, 7), PACKED_FORMAT(PACKED_S16, 9));
}

void FXPDLWaterfallSpray::RS_startUpdate(float seconds)
{
}

void FXPDLWaterfallSpray::RS_preDrawUpdate()
{
}

extern "C" {

// Gets the pictures of smoke for the spray of waterfalls.
void RS_fxWaterfallSprayInit()
{
    RS_memClear(&waterfall_spray_pictures, sizeof(waterfall_spray_pictures));
    PDLSmokeManager::RS_getFrames(&waterfall_spray_pictures.textures, &waterfall_spray_pictures.pixels, &waterfall_spray_pictures.texture_count,
                                  &waterfall_spray_pictures.frame_count);
}

void RS_fxWaterfallSprayFree()
{
    RS_textureCacheRemoveAllTextures();
    RS_memClear(&waterfall_spray_pictures, sizeof(waterfall_spray_pictures));
}

}

// Whether a waterfall may have its effect now: always, except in the second part of level 23.
int RS_fxWaterfallSprayIsAllowed()
{
    int part;

    if (RS_fxGetLevel(&part) == 23 && part == 1)
        return 0;
    return 1;
}
