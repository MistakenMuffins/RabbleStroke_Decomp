#include "effects/light_glow.h"
#include "effects/screen_flash.h"
#include "globals.h"
#include "graphics/view.h"
#include "graphics_library.h"
#include "math_asm.h"
#include "shading/tev.h"
#include "weapons/laser.h"

// The textures of glows, not loaded yet, and the flash of the screen, which is off.
LoadedTexture light_glow_textures[LIGHT_GLOW_TEXTURE_COUNT];

ScreenFlash view_flashes;

extern "C" {

// Gets the glows around lamps ready for a level: no pictures yet, and the textures loaded.
void RS_fxLightGlowsInit()
{
    RS_lightGlowFreeAll();

    for (unsigned int i = 0; i < LIGHT_GLOW_TEXTURE_COUNT; i++) {
        TextureFile *file = RS_packagesFindFile(light_glow_texture_names[i], 0);
        RS_textureInit(&light_glow_textures[i], file, 1);
    }
}

// Fades the glow of a lamp in and out, for each view: it is there while the lamp can be seen, and grows while the lamp dazzles.
void RS_lightGlowUpdate(LightGlow *glow, const LightGlowType *type, float seconds)
{
    if (seconds == 0.0f)
        return;

    for (unsigned int i = 0; i < RS_viewGetCount(); i++) {
        if (glow->is_visible[i]) {
            if (glow->opacity[i] != 1.0f) {
                glow->opacity[i] += seconds * 6.0f;
                if (glow->opacity[i] > 1.0f)
                    glow->opacity[i] = 1.0f;
            }
        } else {
            if (glow->opacity[i] != 0.0f) {
                glow->opacity[i] -= seconds * 12.0f;
                if (glow->opacity[i] < 0.0f)
                    glow->opacity[i] = 0.0f;
            }
        }

        if (glow->is_dazzling[i] && type->grows) {
            if (glow->scale[i] < 1.5f) {
                glow->scale[i] += seconds * 1.5f;
                if (glow->scale[i] > 1.5f)
                    glow->scale[i] = 1.5f;
            }
        } else {
            if (glow->scale[i] > 1.0f) {
                glow->scale[i] -= seconds * 0.25f;
                if (glow->scale[i] < 1.0f)
                    glow->scale[i] = 1.0f;
            }
        }
    }
}

// Adds the glow of a lamp to what is drawn, and finds out whether the lamp dazzles: it has to be near, on the way in which the
// camera looks, and has to point at the camera.
void RS_lightGlowAddPicture(LightGlow *glow, const Vec3 *position, const Vec3 *direction, ViewCamera *camera, int view,
    const LightGlowType *type)
{
    Vec3 view_place;
    Vec3 to_camera;
    Vec3 place;
    Vec4 screen;

    place.RS_setAlong(*position, *direction, type->offset);

    if (view == 0) {
        for (unsigned int i = 0; i < RS_viewGetCount(); i++) {
            if (glow->test.RS_isAnswered(i))
                glow->is_visible[i] = glow->test.RS_isVisible(i);
        }
        if (glow->needs_test) {
            if (type->test_offset == 0.0f)
                glow->test_position = place;
            else
                glow->test_position.RS_setAlong(place, *direction, type->test_offset);
            RS_pointTestStart(&glow->test);
            glow->needs_test = 0;
        }
    }

    LightGlowPicture *picture = free_light_glow_pictures;

    if (!picture)
        return;

    PSMTXMultVec(&view_place, camera->view_matrix[0], &place);
    if (-view_place.u.values[2] < camera->near_distance || -view_place.u.values[2] > camera->far_distance)
        return;

    RS_mtx44MultVec3(&screen, camera->projection, &view_place);
    if (RS_abs(screen.x * 0.5f) > screen.w || RS_abs(screen.y * 0.5f) > screen.w)
        return;

    to_camera.RS_setDifference(camera->draw_position, place);
    fn_8003EEF8(&to_camera);

    float distance = RS_vec3Distance(&place, &camera->draw_position) * camera->distance_factor;

    glow->is_dazzling[view] = 0;

    float facing = direction->RS_dot(to_camera);

    if (facing > 0.0f) {
        float range = type->dazzle_range;

        if (range != 0.0f && distance < range) {
            float nearness = 1.0f - (RS_clamp(distance, range * 0.25f, range) - range * 0.25f) / (range * 0.75f);
            float closeness = 1.0f - RS_clamp(distance, 0.0f, range * 0.15f) / (range * 0.15f);
            float strength = nearness * 0.5f + closeness;
            // The nearer the lamp, the less exact it needs to be.
            float width = (1.0f - distance / range) * 0.08f + 0.02f;
            float ahead = (RS_clamp(-direction->RS_dot(camera->forward[0]), 1.0f - width, 1.0f) - (1.0f - width)) / width;

            if (ahead > 0.0f) {
                // BUG: this mixes a place in the view with one in the world.
                Vec3 way;

                way.RS_setBehind(view_place, *direction, type->size * 1.742f);
                way.RS_setDifference(camera->draw_position, way);
                RS_vec3Normalize(&way);

                float aim = direction->RS_dot(way);

                if (aim >= 0.0f) {
                    width = (1.0f - distance / type->dazzle_range) * 0.01f + 0.002f;
                    if (strength * ahead * (RS_clamp(aim, 1.0f - width, 1.0f) - (1.0f - width)) / width > 0.25f)
                        glow->is_dazzling[view] = 1;
                }
            }
        }
        glow->needs_test = 1;
        facing = RS_min(facing, 0.1f) * 10.0f;
    } else {
        glow->is_visible[view] = 0;
        facing = 0.0f;
    }

    if (glow->opacity[view] != 0.0f) {
        free_light_glow_pictures = free_light_glow_pictures->next;
        picture->next = light_glow_pictures_to_draw[view][type->texture];
        light_glow_pictures_to_draw[view][type->texture] = picture;

        picture->x = screen.x / screen.w;
        picture->y = screen.y / screen.w;
        picture->size = glow->scale[view] * type->size / screen.w;

        float length = RS_sqrt(picture->x * picture->x + picture->y * picture->y);

        if (length != 0.0f)
            picture->angle = -RS_acos(picture->y / length) * type->turn;
        else
            picture->angle = 0.0f;
        picture->alpha = (unsigned char)((float)type->alpha * glow->opacity[view] * facing);
    }
}

// One corner of the picture. The first two are the corner's place turned around the middle, in parts: x is a - b, y is c + d.
inline void RS_writeGlowCorner(const LightGlowPicture *picture, float aspect, float a, float b, float c, float d)
{
    float x = picture->x + aspect * (a - b);
    float y = picture->y + c + d;

    GXWGFifo[0].as_f32 = x;
    GXWGFifo[0].as_f32 = y;
}

// Draws the glows of the lamps that can be seen in a view, on top of everything else.
void RS_lightGlowsDraw(int view)
{
    int is_first = 1;
    float aspect = 1.3333334f / RS_viewGet(view)->camera->aspect;

    for (unsigned int i = 0; i < LIGHT_GLOW_TEXTURE_COUNT; i++) {
        LightGlowPicture *picture = light_glow_pictures_to_draw[view][i];

        if (!picture)
            continue;

        if (is_first) {
            RS_shadingResetMaterial(shading_state);
            setTevColor(0, 15, 3, 8, 15, 0, 0, 1, 0, 0);
            setTevAlpha(0, 7, 7, 7, 7, 0, 0, 1, 0, 0);
            fn_7F63B978(0, 0, 0, 255);
            GXSetTexCoordGen2(0, 1, 4, 60, 0, 125);
            GXSetAlphaCompare(7, 0, 0, 7, 0);
            GXSetBlendMode(1, 1, 1, 0);
            GXSetZMode(0, 7, 0);
            GXSetZCompLoc(1);
            GXSetCullMode(0);
            GXSetNumChans(0);
            GXSetNumTevStages(1);
            GXSetNumTexGens(1);
            GXClearVtxDesc();
            GXSetVtxDesc(9, 1);
            GXSetVtxDesc(13, 1);
            GXSetVtxAttrFmt(0, 9, 0, 4, 0);
            GXSetVtxAttrFmt(0, 13, 1, 0, 0);
            GXSetCurrentMtx(60);
        }

        fn_7F63A210(&light_glow_textures[i].texture, 0);

        Color color;

        do {
            if (is_first || color.a != picture->alpha) {
                color.a = picture->alpha;
                GXSetTevColor(1, color);
                GXSetClipMode(0);
            }

            float cosine;
            float sine = fn_8003DD68(&cosine, picture->angle);
            float size = picture->size * 0.5f;

            GXBegin(128, 0, 4);

            float x = cosine * size;
            float y = sine * size;

            RS_writeGlowCorner(picture, aspect, -x, -y, -y, -x);
            RS_writeTexCoord(0, 0);
            RS_writeGlowCorner(picture, aspect, x, -y, y, -x);
            RS_writeTexCoord(1, 0);
            RS_writeGlowCorner(picture, aspect, x, y, y, x);
            RS_writeTexCoord(1, 1);
            RS_writeGlowCorner(picture, aspect, -x, y, -y, x);
            RS_writeTexCoord(0, 1);
            picture = picture->next;
        } while (picture);

        is_first = 0;
    }
}

// Frees the textures for the glows around lamps, at the end of a level.
void RS_fxLightGlowsFree()
{
    for (unsigned int i = 0; i < LIGHT_GLOW_TEXTURE_COUNT; i++)
        RS_textureFree(&light_glow_textures[i]);
}

}

// Constructor of the glow around a lamp: it is not seen yet.
LightGlow::LightGlow()
{
    RS_pointTestInit(&test, &test_position);

    for (unsigned int view = 0; view < 2; view++) {
        is_visible[view] = 0;
        opacity[view] = 0.0f;
        scale[view] = 1.0f;
    }

    needs_test = 0;
}

// Drops all glows that were to be drawn.
void RS_lightGlowsClear()
{
    RS_lightGlowFreeAll();
}

// Takes away the flashes of all views.
void RS_screenFlashClear(ScreenFlash *flash)
{
    flash->RS_clear();
}

extern "C" {

// Starts a level without a flash in any view.
void RS_fxScreenFlashInit()
{
    view_flashes.RS_clear();
}

// Makes a view flash in this frame, if nothing brighter does so already.
void RS_screenFlashRequest(int view, float brightness)
{
    if (brightness > view_flashes.target[view])
        view_flashes.target[view] = brightness * 0.7f;
}

// Draws the flash of the view that is drawn now.
void RS_screenFlashDraw()
{
    view_flashes.RS_updateAndDraw();
}

}

// Moves the flash of the view that is drawn now towards its target, twice as fast to a brighter one, and draws it over everything.
void ScreenFlash::RS_updateAndDraw()
{
    int view = current_view_number;

    if (target[view] != brightness[view]) {
        if (target[view] > brightness[view]) {
            brightness[view] += frame_seconds * 0.25f;
            if (brightness[view] > target[view])
                brightness[view] = target[view];
        } else {
            brightness[view] -= frame_seconds * 0.125f;
            if (brightness[view] < target[view])
                brightness[view] = target[view];
        }
    }

    if (brightness[view] != 0.0f) {
        Color color;
        color.r = color.g = color.b = color.a = (unsigned char)(brightness[view] * 255.0f);
        RS_viewportAddColor(RS_viewGet(view)->viewport, &color);
    }

    target[view] = 0.0f;
}
