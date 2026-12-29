// The classes FXPDLElectroSparks and FXPDLConcussionBlobs.

class type_info;
#pragma implementation "FXPDLElectroSparks"
#pragma implementation "FXPDLConcussionBlobs"

#include "effects/effect.h"
#include "effects/effect_params.h"
#include "effects/fx_events.h"
#include "effects/impact.h"
#include "graphics/display_list.h"
#include "graphics/rendering.h"
#include "graphics/view.h"
#include "graphics_library.h"
#include "landscape/landscape.h"
#include "math_asm.h"
#include "objects/object_table.h"
#include "particles/pdl_manager.h"
#include "player/player.h"
#include "shading/tev.h"
#include "weapons/laser.h"

// The settings for the alpha of the two texture stages, but for the bits that choose which channel of the picture it comes from.
enum {
    BLOB_FIRST_STAGE = 0xc108f370,
    BLOB_SECOND_STAGE = 0xc3089f00
};

// Sets up a new spark of an electric discharge.
void FXPDLElectroSparks::RS_emit(void *particle)
{
    ElectroSpark *spark = static_cast<ElectroSpark *>(particle);
    float value;

    positions.RS_getRandomPoint(&spark->position);
    value = size.RS_getRandom();
    RS_storeShort(spark->size.value, value, 7);
    value = size_grow.RS_getRandom();
    RS_storeShort(spark->size.speed, value, 7);
    spark->frame.value = 0;
    value = RS_randRange(params->fpsMin, params->fpsMax);
    RS_storeShort(spark->frame.speed, value, 7);
    value = RS_randRange(-3.1415927f, 3.1415927f);
    RS_storeShort(spark->angle.value, value, 7);
    value = RS_randSign(RS_toRadians(RS_randIntRange(params->rotSpeedMin, params->rotSpeedMax)));
    RS_storeShort(spark->angle.speed, value, 7);
    value = 1.0f;
    RS_storeShort(spark->alpha.value, value, 7);
    value = RS_randRange(params->alphaDecPerSecMin, params->alphaDecPerSecMax) * (1.0f / 255.0f);
    RS_storeShort(spark->alpha.speed, value, 7);
}

// Draws an electric spark: a square that faces the camera, with a picture of its animation fading into the next one.
void FXPDLElectroSparks::RS_drawParticle(void *particle, u8 **cursor)
{
    ElectroSpark *spark = (ElectroSpark *)particle;
    const Matrix34 &facing = pdl_views[pdl_view_number]->camera->facing_matrix[0];
    Vec3 right;
    Vec3 up;
    Vec3 corner_b;
    Vec3 corner_a;
    float frame = RS_loadShort(spark->frame.value, 7);
    float angle = RS_loadShort(spark->angle.value, 7);
    float cosine;
    float sine = RS_sinCos(&cosine, angle);

    RS_SET_FACING_AXES(right, up, facing, cosine, sine);

    float size = RS_loadShort(spark->size.value, 7);

    RS_SET_CORNERS(corner_a, corner_b, right, up, size);

    DisplayListWriter writer(*cursor);
    int whole_frame = (int)frame;

    writer.RS_setPixels(0, electric_pictures.spark_pixels[whole_frame]);
    writer.RS_setPixels(1, electric_pictures.spark_pixels[whole_frame + 1 > 7 ? whole_frame : whole_frame + 1]);

    // How much of the first picture there is.
    u8 share = (u8)((1.0f - (frame - fn_8003E69C(frame))) * 255.0f);
    Color color;

    color.r = color.g = color.b = color.a = share;

    Vec3 position = spark->position;

    position.u.values[0] = transform.position.u.values[0] + spark->position.u.values[0] * transform.rotation[0].u.values[0]
                           + spark->position.u.values[1] * transform.rotation[1].u.values[0]
                           + spark->position.u.values[2] * transform.rotation[2].u.values[0];
    position.u.values[1] = transform.position.u.values[1] + spark->position.u.values[0] * transform.rotation[0].u.values[1]
                           + spark->position.u.values[1] * transform.rotation[1].u.values[1]
                           + spark->position.u.values[2] * transform.rotation[2].u.values[1];
    position.u.values[2] = transform.position.u.values[2] + spark->position.u.values[0] * transform.rotation[0].u.values[2]
                           + spark->position.u.values[1] * transform.rotation[1].u.values[2]
                           + spark->position.u.values[2] * transform.rotation[2].u.values[2];

    writer.RS_setConstantColor(0, color);
    color.r = color.g = color.b = 255;
    color.r = color.g = color.b = color.a = (u8)(RS_loadShort(spark->alpha.value, 7) * 255.0f);
    writer.RS_setConstantColor(1, color);
    RS_WRITE_PLAIN_SQUARE(writer, position, corner_a, corner_b);
}

// Sets up the graphics chip for drawing electric sparks: two frames of their animation at once, one fading into the other.
void FXPDLElectroSparks::RS_preDraw()
{
    RS_shadingResetMaterial(shading_state);
    GXSetNumTevStages(3);
    fn_7F63B978(0, 0, 0, 255);
    fn_7F63B978(1, 0, 1, 255);
    fn_7F63B978(2, 255, 255, 255);
    fn_7F63B728(0, 12);
    fn_7F63B784(0, 28);
    fn_7F63B728(1, 12);
    fn_7F63B784(1, 28);
    fn_7F63B728(2, 13);
    fn_7F63B784(2, 29);
    setTevColor(0, 15, 8, 14, 15, 0, 0, 1, 0, 0);
    setTevColor(1, 8, 15, 14, 0, 0, 0, 1, 0, 0);
    setTevColor(2, 15, 0, 14, 15, 0, 0, 1, 0, 0);
    setTevAlpha(0, 7, 4, 6, 7, 0, 0, 1, 0, 0);
    setTevAlpha(1, 4, 7, 6, 0, 0, 0, 1, 0, 0);
    setTevAlpha(2, 7, 0, 6, 7, 0, 0, 1, 0, 0);
    GXSetNumTexGens(1);
    GXSetTexCoordGen2(0, 1, 4, 60, 0, 125);
    GXSetBlendMode(1, 4, 1, 0);
    GXSetZMode(1, 3, 0);
    GXSetZCompLoc(1);
    GXSetCullMode(0);
    GXSetNumChans(0);
    GXClearVtxDesc();
    GXSetVtxDesc(9, 1);
    GXSetVtxDesc(13, 1);
    GXSetVtxAttrFmt(0, 9, 1, 4, 0);
    GXSetVtxAttrFmt(0, 13, 1, 0, 0);
    fn_7F63A210(&electric_pictures.spark_textures[0], 0);
    fn_7F63A210(&electric_pictures.spark_textures[1], 1);
    GXLoadPosMtxImm(current_view->camera->view_matrix[0], 0);
    GXSetCurrentMtx(0);
}

// Makes the electric sparks of a hit with an ion weapon, on an object where it was hit.
void RS_fxSpawnElectroSparks(R3Object *object, const EffectPlace *place, const FXPARAM_ElectricDischargeIon *params)
{
    if (!object || !place->message || !place->message->hit)
        return;

    Transform transform = object->transform;

    transform.position = place->message->hit->position;
    RS_transformAimAxis(&transform, &place->message->hit->normal_2, 1);
    RS_MOVE_ALONG_AXES(transform, params->emitterOffset);
    if (!RS_fxBoundsAreSeen(&transform, &params->bsphere, 0.0f))
        return;

    int id = RS_pdlCreate<FXPDLElectroSparks>(6, 9, params->sizeOfPool);
    FXPDLElectroSparks *sparks = dynamic_cast<FXPDLElectroSparks *>(PDLManager::RS_getPtrById(id));

    if (sparks) {
        sparks->RS_setPlace(&transform);
        sparks->positions.RS_setRadius(params->emitRadiusMin, params->emitRadiusMax);
        sparks->size.RS_set(params->sizeMin, params->sizeMax);
        sparks->size_grow.RS_set(params->sizeGrowMin, params->sizeGrowMax);
        sparks->params = params;
        sparks->RS_setNoLifeTime();
        sparks->emit_count = params->numParticlesMin >= 0 ? RS_randIntRange(params->numParticlesMin, params->numParticlesMax) : -1;
        sparks->emit_rate = params->releasePerSecMin;
        sparks->emit_rate_random = params->releasePerSecMax - params->releasePerSecMin;
        sparks->RS_setEmitRateSteady();
        sparks->RS_attachToObject(place->owner);
        RS_pdlSetData(id, params);
    }
}

// Sets up a new blob of the shock wave of a concussion missile.
void FXPDLConcussionBlobs::RS_emit(void *particle)
{
    ConcussionBlob *blob = static_cast<ConcussionBlob *>(particle);
    float value;

    positions.RS_getRandomPoint(&blob->position);
    value = size.RS_getRandom();
    RS_storeShort(blob->size.value, value, 7);
    value = size_grow.RS_getRandom();
    RS_storeShort(blob->size.speed, value, 7);
    blob->frame.value = 0;
    value = RS_randRange(params->fpsMin, params->fpsMax);
    RS_storeShort(blob->frame.speed, value, 7);
    value = RS_randRange(-3.1415927f, 3.1415927f);
    RS_storeShort(blob->angle.value, value, 7);
    value = RS_randSign(RS_toRadians(RS_randIntRange(params->rotSpeedMin, params->rotSpeedMax)));
    RS_storeShort(blob->angle.speed, value, 7);
    value = RS_clamp(RS_randIntRange(params->initialAlphaMin, params->initialAlphaMax) * (1.0f / 255.0f),
            0.0f, 1.0f);
    RS_storeShort(blob->alpha.value, value, 7);
    value = RS_randRange(params->alphaDecPerSecMin, params->alphaDecPerSecMax) * (1.0f / 255.0f);
    RS_storeShort(blob->alpha.speed, value, 7);
    blob->channel_step = RS_randIntMax(3);
}

// Draws a blob of a concussion: a square that faces the camera, with a picture of its animation fading into the next one.
void FXPDLConcussionBlobs::RS_drawParticle(void *particle, u8 **cursor)
{
    ConcussionBlob *blob = (ConcussionBlob *)particle;
    const Matrix34 &facing = pdl_views[pdl_view_number]->camera->facing_matrix[0];
    Vec3 right;
    Vec3 up;
    Vec3 corner_b;
    Vec3 corner_a;
    float frame = RS_loadShort(blob->frame.value, 7);
    float angle = RS_loadShort(blob->angle.value, 7);
    float cosine;
    float sine = RS_sinCos(&cosine, angle);

    RS_SET_FACING_AXES(right, up, facing, cosine, sine);

    float size = RS_loadShort(blob->size.value, 7);

    RS_SET_CORNERS(corner_a, corner_b, right, up, size);

    DisplayListWriter writer(*cursor);
    int whole_frame = (int)frame;

    writer.RS_setPixels(0, electric_pictures.blob_pixels[whole_frame]);
    writer.RS_setPixels(1, electric_pictures.blob_pixels[whole_frame + 1 > 5 ? whole_frame : whole_frame + 1]);

    // How much of the first picture there is.
    u8 share = (u8)((1.0f - (frame - fn_8003E69C(frame))) * 255.0f);
    Color color;

    color.r = color.g = color.b = color.a = share;

    Vec3 position = blob->position;

    position.u.values[0] = transform.position.u.values[0] + blob->position.u.values[0] * transform.rotation[0].u.values[0]
                           + blob->position.u.values[1] * transform.rotation[1].u.values[0]
                           + blob->position.u.values[2] * transform.rotation[2].u.values[0];
    position.u.values[1] = transform.position.u.values[1] + blob->position.u.values[0] * transform.rotation[0].u.values[1]
                           + blob->position.u.values[1] * transform.rotation[1].u.values[1]
                           + blob->position.u.values[2] * transform.rotation[2].u.values[1];
    position.u.values[2] = transform.position.u.values[2] + blob->position.u.values[0] * transform.rotation[0].u.values[2]
                           + blob->position.u.values[1] * transform.rotation[1].u.values[2]
                           + blob->position.u.values[2] * transform.rotation[2].u.values[2];

    // Each picture is two in one, in different channels: which of them the stages show.
    switch (blob->channel_step) {
    case 0:
        writer.RS_loadDrawRegister(BLOB_FIRST_STAGE | 1 << 2);
        writer.RS_loadDrawRegister(BLOB_SECOND_STAGE | 1 << 2);
        break;
    case 1:
        writer.RS_loadDrawRegister(BLOB_FIRST_STAGE | 1 << 2);
        writer.RS_loadDrawRegister(BLOB_SECOND_STAGE | 2 << 2);
        break;
    case 2:
        writer.RS_loadDrawRegister(BLOB_FIRST_STAGE | 2 << 2);
        writer.RS_loadDrawRegister(BLOB_SECOND_STAGE | 2 << 2);
        break;
    case 3:
        writer.RS_loadDrawRegister(BLOB_FIRST_STAGE | 2 << 2);
        writer.RS_loadDrawRegister(BLOB_SECOND_STAGE | 1 << 2);
        break;
    }
    writer.RS_setConstantColor(0, color);
    color.r = color.g = color.b = 255;
    color.r = color.g = color.b = color.a = (u8)(RS_loadShort(blob->alpha.value, 7) * 255.0f);
    writer.RS_setConstantColor(1, color);
    RS_WRITE_PLAIN_SQUARE(writer, position, corner_a, corner_b);
}

// Sets up the graphics chip for drawing the blobs of a concussion: two frames of their animation at once, one fading into the other.
void FXPDLConcussionBlobs::RS_preDraw()
{
    RS_shadingResetMaterial(shading_state);
    GXSetNumTevStages(3);
    fn_7F63B978(0, 0, 0, 255);
    fn_7F63B978(1, 0, 1, 255);
    fn_7F63B978(2, 255, 255, 255);
    fn_7F63B728(0, 12);
    fn_7F63B784(0, 28);
    fn_7F63B728(1, 12);
    fn_7F63B784(1, 28);
    fn_7F63B728(2, 13);
    fn_7F63B784(2, 29);
    fn_7F63B828(1, 2, 1, 0, 3);
    fn_7F63B828(2, 2, 2, 0, 3);
    fn_7F63B828(3, 0, 2, 1, 3);
    setTevColor(0, 15, 8, 14, 15, 0, 0, 1, 0, 0);
    setTevColor(1, 8, 15, 14, 0, 0, 0, 1, 0, 0);
    setTevColor(2, 15, 0, 14, 15, 0, 0, 1, 0, 0);
    setTevAlphaSwap(0, 7, 4, 6, 7, 0, 0, 1, 0, 0, 1);
    setTevAlphaSwap(1, 4, 7, 6, 0, 0, 0, 1, 0, 0, 2);
    setTevAlpha(2, 7, 0, 6, 7, 0, 0, 1, 0, 0);
    GXSetNumTexGens(1);
    GXSetTexCoordGen2(0, 1, 4, 60, 0, 125);
    GXSetBlendMode(1, 4, 1, 0);
    GXSetZMode(1, 3, 0);
    GXSetZCompLoc(1);
    GXSetCullMode(0);
    GXSetNumChans(0);
    GXClearVtxDesc();
    GXSetVtxDesc(9, 1);
    GXSetVtxDesc(13, 1);
    GXSetVtxAttrFmt(0, 9, 1, 4, 0);
    GXSetVtxAttrFmt(0, 13, 1, 0, 0);
    fn_7F63A210(&electric_pictures.blob_textures[0], 0);
    fn_7F63A210(&electric_pictures.blob_textures[1], 1);
    GXLoadPosMtxImm(current_view->camera->view_matrix[0], 0);
    GXSetCurrentMtx(0);
}

// Makes the blobs of a concussion on an object where it was hit, with a light a little above.
void RS_fxSpawnConcussionBlobs(R3Object *object, const EffectPlace *place, const FXPARAM_ConcussionHit *params)
{
    if (!object || !place->message || !place->message->hit)
        return;

    Transform transform = object->transform;

    transform.position = place->message->hit->position;
    RS_transformAimAxis(&transform, &place->message->hit->normal_2, 1);
    RS_MOVE_ALONG_AXES(transform, params->emitterOffset);
    if (!RS_fxBoundsAreSeen(&transform, &params->bsphere, 0.0f))
        return;

    int id = RS_pdlCreate<FXPDLConcussionBlobs>(5, 8, params->sizeOfPool);
    FXPDLConcussionBlobs *blobs = dynamic_cast<FXPDLConcussionBlobs *>(PDLManager::RS_getPtrById(id));

    if (blobs) {
        blobs->RS_setPlace(&transform);
        blobs->positions.RS_setRadius(params->emitRadiusMin, params->emitRadiusMax);
        blobs->positions.RS_setHeight(0.0f, params->emitCylinderHeight);
        blobs->size.RS_set(params->sizeMin, params->sizeMax);
        blobs->size_grow.RS_set(params->sizeGrowMin, params->sizeGrowMax);
        blobs->params = params;
        blobs->RS_setNoLifeTime();
        blobs->emit_count = params->numParticlesMin >= 0 ? RS_randIntRange(params->numParticlesMin, params->numParticlesMax) : -1;
        blobs->emit_rate = params->releasePerSecMin;
        blobs->emit_rate_random = params->releasePerSecMax - params->releasePerSecMin;
        blobs->RS_setEmitRateSteady();
        blobs->RS_attachToObject(place->owner);
        RS_pdlSetData(id, params);

        transform.position.RS_addScaled(transform.rotation[1], 3.0f);

        LightEffect light;

        light.RS_setColor(&transform.position, 20.0f, 1);
        light.RS_setModulation(1, 20.0f, 0.0f);
        light.RS_setTime(0.6f, 0.2f);
        light.RS_attachToObject(place->owner);
        light.is_offset = 1;
        RS_lightEffectStart(&light);
    }
}

// Loads the pictures of electric sparks and those of the blobs of a concussion.
void RS_fxElectricInit(const int *)
{
    unsigned int size;

    RS_memClear(&electric_pictures, sizeof(electric_pictures));
    electric_pictures.is_loaded = 1;
    electric_pictures.spark_file = RS_packagesFindFile("electro", &size);

    // The pictures of all frames lie behind each other.
    unsigned char *pixels = electric_pictures.spark_file->pixels;

    size = (size - 32) / 8;
    for (int i = 0; i < 8; i++) {
        fn_7F63999C(&electric_pictures.spark_textures[i], pixels, electric_pictures.spark_file->width, electric_pictures.spark_file->height,
                    GX_TF_CMPR, 0, 0, 1);
        fn_7F639C30(&electric_pictures.spark_textures[i], 5, 1, 0.0f, electric_pictures.spark_file->mipmap_count - 1, 0.0f, 0, 0, 0);
        electric_pictures.spark_pixels[i] = pixels;
        pixels += size;
    }

    electric_pictures.blob_file = RS_packagesFindFile("ionblob", &size);
    pixels = electric_pictures.blob_file->pixels;
    size = (size - 32) / 6;
    for (int i = 0; i < 6; i++) {
        fn_7F63999C(&electric_pictures.blob_textures[i], pixels, electric_pictures.blob_file->width,
                    electric_pictures.blob_file->height, GX_TF_CMPR, 0, 0, 1);
        fn_7F639C30(&electric_pictures.blob_textures[i], 5, 1, 0.0f, electric_pictures.blob_file->mipmap_count - 1, 0.0f, 0, 0, 0);
        electric_pictures.blob_pixels[i] = pixels;
        pixels += size;
    }
}

const Sphere *FXPDLElectroSparks::RS_getDataBounds(float *growth_scale)
{
    if (data) {
        *growth_scale = data->bsphere.growth_scale;
        return &data->bsphere.RS_getSphere();
    }
    return 0;
}

FXPDLElectroSparks::FXPDLElectroSparks(int max_particles) : PDLSystem(sizeof(ElectroSpark), max_particles)
{
    flags |= PDLSYS_HAS_DRAW_UPDATE | PDLSYS_CAN_BE_DELETED;
}

FXPDLElectroSparks::~FXPDLElectroSparks()
{
    PDLSystem::RS_leaveManager();
}

void FXPDLElectroSparks::RS_setPackedFormats()
{
    RS_SET_PACKED_FORMATS(PACKED_FORMAT(PACKED_S16, 13), PACKED_FORMAT(PACKED_S16, 9));
}

// Moves the spark of an electric discharge for one frame: its animation, its angle, its size and how it fades. Returns whether it stays.
int FXPDLElectroSparks::RS_updateParticle(void *particle, float seconds)
{
    ElectroSpark *spark = (ElectroSpark *)particle;
    float frame;
    float frames_per_second;

    RS_LOAD_SHORT_PAIR(frame, frames_per_second, spark->frame);
    frame += frames_per_second * seconds;
    if (frame >= 8.0f)
        return 0;
    RS_storeShort(spark->frame.value, frame, 7);

    if (spark->angle.speed) {
        float angle;
        float speed;

        RS_LOAD_SHORT_PAIR(angle, speed, spark->angle);
        angle += speed * seconds;
        angle = RS_wrapRadians(angle);
        RS_storeShort(spark->angle.value, angle, 7);
    }

    if (spark->size.speed) {
        float size;
        float size_grow;

        RS_LOAD_SHORT_PAIR(size, size_grow, spark->size);
        size += size_grow * seconds;
        if (size <= 0.0f)
            return 0;
        RS_storeShort(spark->size.value, size, 7);
    }

    float alpha;
    float alpha_decrease;

    RS_LOAD_SHORT_PAIR(alpha, alpha_decrease, spark->alpha);
    alpha -= alpha_decrease * seconds;
    if (alpha <= 0.0f)
        return 0;
    RS_storeShort(spark->alpha.value, alpha, 7);
    return 1;
}

void FXPDLElectroSparks::RS_preDrawUpdate()
{
}

// Takes the constant colors out of the texture stages again, after the electric sparks have been drawn.
void FXPDLElectroSparks::RS_postDraw()
{
    fn_7F63B784(0, 0);
    fn_7F63B784(1, 0);
    fn_7F63B784(2, 0);
    RS_constantColorsClear();
}

const Sphere *FXPDLConcussionBlobs::RS_getDataBounds(float *growth_scale)
{
    if (data) {
        *growth_scale = data->bsphere.growth_scale;
        return &data->bsphere.RS_getSphere();
    }
    return 0;
}

FXPDLConcussionBlobs::FXPDLConcussionBlobs(int max_particles) : PDLSystem(sizeof(ConcussionBlob), max_particles)
{
    flags |= PDLSYS_HAS_DRAW_UPDATE | PDLSYS_CAN_BE_DELETED;
}

FXPDLConcussionBlobs::~FXPDLConcussionBlobs()
{
    PDLSystem::RS_leaveManager();
}

void FXPDLConcussionBlobs::RS_setPackedFormats()
{
    RS_SET_PACKED_FORMATS(PACKED_FORMAT(PACKED_S16, 13), PACKED_FORMAT(PACKED_S16, 9));
}

void FXPDLConcussionBlobs::RS_startUpdate(float seconds)
{
}

// Moves a blob of a concussion for one frame: its animation, its angle, its size and how it fades. Returns whether it stays.
int FXPDLConcussionBlobs::RS_updateParticle(void *particle, float seconds)
{
    ConcussionBlob *blob = (ConcussionBlob *)particle;
    float frame;
    float frames_per_second;

    RS_LOAD_SHORT_PAIR(frame, frames_per_second, blob->frame);
    frame += frames_per_second * seconds;
    if (frame >= 6.0f)
        return 0;
    RS_storeShort(blob->frame.value, frame, 7);

    if (blob->angle.speed) {
        float angle;
        float speed;

        RS_LOAD_SHORT_PAIR(angle, speed, blob->angle);
        angle += speed * seconds;
        angle = RS_wrapRadians(angle);
        RS_storeShort(blob->angle.value, angle, 7);
    }

    if (blob->size.speed) {
        float size;
        float size_grow;

        RS_LOAD_SHORT_PAIR(size, size_grow, blob->size);
        size += size_grow * seconds;
        if (size <= 0.0f)
            return 0;
        RS_storeShort(blob->size.value, size, 7);
    }

    float alpha;
    float alpha_decrease;

    RS_LOAD_SHORT_PAIR(alpha, alpha_decrease, blob->alpha);
    alpha -= alpha_decrease * seconds;
    if (alpha <= 0.0f)
        return 0;
    RS_storeShort(blob->alpha.value, alpha, 7);
    blob->channel_step = (blob->channel_step + 1) & 3;
    return 1;
}

void FXPDLConcussionBlobs::RS_preDrawUpdate()
{
}

// Takes the swapped channels and the constant colors out of the texture stages again, after the blobs of a concussion have been drawn.
void FXPDLConcussionBlobs::RS_postDraw()
{
    RS_gfxSetSwapTables(15);
    fn_7F63B784(0, 0);
    fn_7F63B784(1, 0);
    fn_7F63B784(2, 0);
    RS_constantColorsClear();
}

extern "C" {

void RS_fxElectricFree()
{
    RS_textureCacheRemoveAllTextures();
    RS_memClear(&electric_pictures, sizeof(electric_pictures));
}

}
