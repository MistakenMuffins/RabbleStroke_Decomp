// The class WPNLightSaber.

class type_info;
#pragma implementation "WPNLightSaber"

#include "ai/homing.h"
#include "globals.h"
#include "graphics/image.h"
#include "graphics/view.h"
#include "graphics_library.h"
#include "math_asm.h"
#include "models/model.h"
#include "objects/object.h"
#include "objects/object_table.h"
#include "shading/tev.h"
#include "weapons/laser.h"
#include "weapons/light_saber.h"
#include "weapons/weapon_frame.h"

// The textures of light sabers, not loaded yet.
LoadedTexture light_saber_textures[SABER_COLOR_COUNT];

// Loads the textures of the light sabers for a level, and makes room for the noise that distorts them.
void RS_lightSabersInit()
{
    for (unsigned int i = 0; i <= SABER_COLOR_COUNT - 1; i++) {
        TextureFile *file = RS_packagesFindFile(light_saber_texture_names[i], 0);

        RS_textureInit(&light_saber_textures[i], file, 1);
    }
    for (unsigned int i = 0; i <= SABER_NOISE_COUNT - 1; i++) {
        light_saber_noise_pixels[i] = (unsigned char *)RS_memAlloc(SABER_NOISE_SIDE * SABER_NOISE_SIDE, 6);
        RS_memSet(light_saber_noise_pixels[i], 0, SABER_NOISE_SIDE * SABER_NOISE_SIDE);
        DCFlushRange(light_saber_noise_pixels[i], SABER_NOISE_SIDE * SABER_NOISE_SIDE);
        fn_7F63999C(&light_saber_noise_textures[i], light_saber_noise_pixels[i], SABER_NOISE_SIDE, SABER_NOISE_SIDE, 1, 1, 1, 0);
    }
    light_saber_wave_phase = 0.0f;
    light_saber_other_wave_phase = 1.0f;
    light_saber_needs_noise = 0;
}

// Makes new noise for the light sabers: a wave that moves along them, in one of three textures by turns.
void RS_lightSabersUpdateNoise(float seconds)
{
    float waves[SABER_NOISE_SIDE];

    if (!light_saber_needs_noise)
        return;

    float first = light_saber_wave_phase;
    float second = light_saber_other_wave_phase;
    float scale = RS_randByte() * (47.0f / 255.0f) + 80.0f;

    for (unsigned int i = 0; i <= SABER_NOISE_SIDE - 1; i++) {
        float wave = RS_sin(first);

        first += 0.19634955f;
        waves[i] = wave * RS_sin(second) * scale;
        second += 0.58904862f;
    }
    light_saber_wave_phase += seconds * 32.0f;
    light_saber_other_wave_phase += seconds * 9.6f;
    light_saber_noise_number = (unsigned int)current_game->frame % SABER_NOISE_COUNT;

    unsigned char *pixels = light_saber_noise_pixels[light_saber_noise_number];
    scale = -1.0f; // from -1 on one side to 1 on the other one

    for (unsigned int y = 0; y <= SABER_NOISE_SIDE - 1; y++) {
        for (unsigned int x = 0; x <= SABER_NOISE_SIDE - 1; x++) {
            unsigned char *tile = &pixels[((x >> 3) + (y >> 2) * 4) * 32]; // 8 x 4 pixels

            unsigned int inside = x & 7;

            inside += (y & 3) * 8;
            tile[inside] = (signed char)(scale * waves[x]) + 127;
        }
        scale += 2.0f / 31.0f;
    }
    DCFlushRange(pixels, SABER_NOISE_SIDE * SABER_NOISE_SIDE);
    RS_textureCacheInvalidateTexture(&light_saber_noise_textures[light_saber_noise_number]);
    light_saber_needs_noise = 0;
}

// Starts a light saber.
void WPNLightSaber::RS_init(const LightSaberParams *params)
{
    RS_changeTransform() = *params->place;
    newest = 0;
    for (unsigned char i = 0; i < SABER_HISTORY_COUNT; i++)
        Mtx43ToMtxScaled(&transform, history[i]);
    color = params->color;
    width = params->width;
    length = params->length;
    tint.r = tint.g = tint.b = tint.a = 255;
    light_strength = params->light_strength;
    light_size = params->light_size;
    noise_place = RS_randByte() * (1.0f / 255.0f);
    RS_objectAddType(this, GRP_LASERS);
    RS_objectAddType(this, GRP_FX_POST_RENDER);
    RS_objectAddType(this, GRP_ADD_LIGHTS);
    is_shown = 1;
}

// Draws a light saber. In pass 6 it only adds its light, halfway up the blade. In pass 2 the blade is drawn as a flat picture that turns to the camera
// around its length and is distorted by noise. If the blade turned fast since five pictures ago, it is drawn several times on the way, brightest in the
// middle.
void WPNLightSaber::RS_draw(int mode)
{
    if (!is_shown || length == 0.0f)
        return;

    switch (mode) {
    case 6: {
        if (light_strength <= 0.0f)
            return;

        float r, g, b;

        r = g = b = 0.0f;
        switch (this->color) {
        case 2:
            r = 0.3f;
            g = 0.3f;
            b = 0.6f;
            break;
        case 1:
            r = 0.6f;
            g = 0.3f;
            b = 0.3f;
            break;
        case 0:
            r = 0.3f;
            g = 0.6f;
            b = 0.3f;
            break;
        }

        Color light;
        Vec3 middle;

        light.r = (unsigned char)(tint.a * r * light_strength);
        light.g = (unsigned char)(tint.a * g * light_strength);
        light.b = (unsigned char)(tint.a * b * light_strength);
        light.a = 255;
        middle.RS_setAlong(transform.position, transform.rotation[2], length * 0.5f);
        RS_lightAddPoint(level_light_sets, 0, &light, &middle, light_size, 255);
        break;
    }
    case 2: {
        ViewCamera *camera = current_view->camera;
        const Transform *place_now = &transform;

        if (RS_vec3DistanceSquared(&place_now->position, &camera->draw_position) * camera->distance_factor_squared > 1000000.0f)
            return;

        Vec3 start;
        Vec3 end;
        Vec3 middle;
        Vec3 side;
        Vec3 turned;
        Vec3 directions[2]; // of the blade: five pictures ago and now
        Matrix34 old_matrix;
        Matrix34 matrix;
        Matrix34 unused_matrix; // UNUSED: the same as old_matrix
        Vec3 axis;

        Mtx43ToMtxScaled(place_now, history[newest]);
        PSMTXConcat(matrix, camera->view_matrix[0], history[newest]);
        start.u.values[0] = matrix[0][3];
        start.u.values[1] = matrix[1][3];
        start.u.values[2] = matrix[2][3];
        directions[1].u.values[0] = matrix[0][2];
        directions[1].u.values[1] = matrix[1][2];
        directions[1].u.values[2] = matrix[2][2];

        float half_length = length * 0.5f;

        middle.RS_setAlong(start, directions[1], half_length);
        if (!RS_viewContainsSphere(&middle, &camera->planes, half_length))
            return;

        unsigned char oldest = newest <= 4 ? newest + 15 : newest - 5;

        PSMTXConcat(old_matrix, camera->view_matrix[0], history[oldest]);
        directions[0].u.values[0] = old_matrix[0][2];
        directions[0].u.values[1] = old_matrix[1][2];
        directions[0].u.values[2] = old_matrix[2][2];

        float angle = RS_acos(directions[0].RS_dot(directions[1]));
        float start_angle;

        if (angle > 0.52359879f) {
            start_angle = angle - 0.52359879f;
            angle = 0.52359879f;
        } else {
            start_angle = 0.0f;
        }

        unsigned int count = (unsigned int)RS_clamp(RS_toDegrees(angle), 1.0f, 1e37f);

        RS_vec3Cross(&axis, &directions[0], &directions[1]);
        RS_vec3Normalize(&axis);

        float indirect_matrix[2][3];

        RS_shadingResetMaterial(shading_state);
        fn_7F63B17C(0, 1, 1);
        fn_7F63AE54(0, 0, 0, 3, 1, 0, 0, 0, 0, 0);

        float strength = 0.8f;

        RS_memClear(indirect_matrix, sizeof(indirect_matrix));
        indirect_matrix[1][1] = strength * 0.99f;
        fn_7F63AEC0(1, indirect_matrix, -7);
        setTevColor(0, 15, 3, 8, 15, 0, 0, 1, 0, 0);
        setTevAlpha(0, 7, 7, 7, 7, 0, 0, 1, 0, 0);
        GXSetTexCoordGen2(0, 1, 4, 60, 0, 125);
        GXSetTexCoordGen2(1, 1, 5, 60, 0, 125);
        GXSetAlphaCompare(7, 0, 0, 7, 0);
        GXSetBlendMode(1, 1, 1, 0);
        GXSetZMode(1, 3, 0);
        GXSetZCompLoc(1);
        GXSetCullMode(0);
        GXSetNumChans(0);
        GXSetNumTevStages(1);
        GXSetNumTexGens(2);
        fn_7F63B268(1);
        GXClearVtxDesc();
        GXSetVtxDesc(9, 1);
        GXSetVtxDesc(13, 1);
        GXSetVtxDesc(14, 1);
        GXSetVtxAttrFmt(0, 9, 1, 4, 0);
        GXSetVtxAttrFmt(0, 13, 1, 4, 0);
        GXSetVtxAttrFmt(0, 14, 1, 4, 0);
        fn_7F63A210(&light_saber_textures[this->color], 0);
        fn_7F63A210(&light_saber_noise_textures[light_saber_noise_number], 1);
        fn_7F63B978(0, 0, 0, 255);
        GXSetCurrentMtx(60);
        PSMTXConcat(unused_matrix, camera->view_matrix[0], history[oldest]);

        float place; // from 0 at the first one to 1 at the last one
        float step;

        if (count == 1) {
            place = 1.0f;
            step = 0.0f;
        } else {
            place = 0.0f;
            step = 1.0f / (count - 1);
        }

        for (unsigned int i = 0; i < count; i++) {
            Quaternion turn;
            Color color;
            const Vec3 *current;

            if (angle != 0.0f) {
                RS_quatFromUnitAxisRad(&turn, &axis, place * angle + start_angle);
                RS_vec3RotateByQuat(&turned, &directions[0], &turn);
                current = &turned;
            } else {
                current = &directions[1];
            }

            end.RS_setAlong(start, *current, length);
            RS_vec3Cross(&side, current, &start);
            side.u.values[2] = 0.0f;
            RS_vec3Normalize(&side);
            color.a = (unsigned char)((float)tint.a * ((2.0f - place) * place));
            side.u.values[0] *= width;
            side.u.values[1] *= width;
            place += step;

            GXSetTevColor(1, color);
            GXSetClipMode(0);
            GXBegin(128, 0, 4);
            RS_writePosition(start.u.values[0] + side.u.values[0], start.u.values[1] + side.u.values[1], start.u.values[2]);
            RS_writeFlatPosition(0.0f, 0.0f);
            RS_writeFlatPosition(noise_place, 0.0f);
            RS_writePosition(end.u.values[0] + side.u.values[0], end.u.values[1] + side.u.values[1], end.u.values[2]);
            RS_writeFlatPosition(1.0f, 0.0f);
            RS_writeFlatPosition(noise_place + 4.0f, 0.0f);
            RS_writePosition(end.u.values[0] - side.u.values[0], end.u.values[1] - side.u.values[1], end.u.values[2]);
            RS_writeFlatPosition(1.0f, 1.0f);
            RS_writeFlatPosition(noise_place + 4.0f, 1.0f);
            RS_writePosition(start.u.values[0] - side.u.values[0], start.u.values[1] - side.u.values[1], start.u.values[2]);
            RS_writeFlatPosition(0.0f, 1.0f);
            RS_writeFlatPosition(noise_place, 1.0f);
        }
        fn_7F63B268(0);
        fn_7F63B28C(0);
        break;
    }
    }
}

// Frees the textures of the light sabers and the noise that distorts them, after a level.
void RS_lightSabersFree()
{
    for (unsigned int i = 0; i <= SABER_NOISE_COUNT - 1; i++) {
        RS_textureCacheRemoveTexture(&light_saber_noise_textures[i]);
        RS_memFree(light_saber_noise_pixels[i]);
    }
    for (unsigned int i = 0; i <= SABER_COLOR_COUNT - 1; i++)
        RS_textureFree(&light_saber_textures[i]);
}

WPNLightSaber *WPNLightSaber::RS_create(int type)
{
    return new WPNLightSaber(type);
}

void WPNLightSaber::RS_delete()
{
    delete this;
}

// Its opacity flickers and its trail goes on, unless the game stands still.
void WPNLightSaber::RS_update()
{
    if (frame_seconds > 0.0f) {
        tint.a = RS_randInt() | 240;
        newest = (newest + 1) % SABER_HISTORY_COUNT;
    }
    light_saber_needs_noise = 1;
}
