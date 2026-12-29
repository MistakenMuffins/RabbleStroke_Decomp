#include "effects/marks.h"
#include "graphics/view.h"
#include "graphics/viewport_effects.h"
#include "graphics_library.h"
#include "levels/level.h"
#include "objects/object_table.h"
#include "portals/lightmaps.h"
#include "shading/shadow.h"
#include "shading/tev.h"

// Makes the lightmap of a room, without memory at first. A pixel stands for an eighth of a unit; the size is between 16 and 128 pixels.
RoomLightmap::RoomLightmap(Portals *portals, PortalLightmaps *lightmaps, const Room *new_room)
{
    Vec3 half_size;

    RS_memClear(this, sizeof(*this));
    current_lightmaps = lightmaps;
    lightmap_portals = portals;
    half_size.RS_setScaledDifference(new_room->bounds.box.maximum, new_room->bounds.box.minimum, 0.5f);

    unsigned int new_width = (unsigned int)half_size.u.values[0] << 4;
    unsigned int new_height = (unsigned int)half_size.u.values[2] << 4;

    width = new_width >= 16 ? (new_width > 128 ? 128 : new_width) : 16;
    height = new_height >= 16 ? (new_height > 128 ? 128 : new_height) : 16;
    room = new_room->index;
    detail = -1;
    light = new ProjectedLight(0);
    RS_projectedLightSetModulatesAmbient(light, 1);
    RS_projectedLightSetDirectional(light, &minus_y_vector, 0);
}

// Draws one step of a lightmap. Steps 1 to 3 darken the floor near what stands in the room, by drawing the room into the lightmap: from the side
// along z, the same along x, and from above. From the side each picture gives one strip of the lightmap; the picture that it is multiplied with makes
// things count less the farther they are from that strip. Step 0 does all three at once. RS_lightmapFinishStep finishes steps 0 and 4.
void RS_lightmapDrawStep(RoomLightmap *map, unsigned char step)
{
    const Room *room = &lightmap_portals->rooms[map->room];
    const PropModel *model = &lightmap_portals->models[room->model];
    Viewport *viewport = current_lightmaps->viewport;
    int is_last = 0;
    unsigned short width = fn_7F639E64(&map->texture);
    unsigned short height = fn_7F639E74(&map->texture);
    const LightmapOcclusion *occlusion = &lightmap_portals->lightmap_occlusions[room->lightmap_occlusion];
    Vec3 center;
    Vec3 place;
    Vec3 half_size;

    center.RS_setScaledSum(room->bounds.box.maximum, room->bounds.box.minimum, 0.5f);
    half_size.RS_setScaledDifference(room->bounds.box.maximum, room->bounds.box.minimum, 0.5f);

    float scale = 1.0f / occlusion->range;
    AnimState *animation = RS_modelInstanceGetAnimation(model->model);
    unsigned short x = 256 - width / 2;
    unsigned short y = 256 - height / 2;

    RS_viewportSetRect(viewport, x, y, width, height, 0);
    RS_viewportPush(viewport, 0, 0);
    if (step == 0 || step == 4)
        is_last = 1;
    if (is_last)
        RS_lightmapDrawTopDownShadow(map, room, &center, &half_size, viewport, animation, width, height);

    Matrix34 view_matrix;
    Matrix34 room_matrix;
    Matrix34 distance_matrix; // from the distance to a place in the picture that everything is multiplied with
    Matrix34 picture_matrix;
    Matrix34 inverse_view_matrix;
    float projection[4][4];

    RS_memClear(distance_matrix, sizeof(distance_matrix));
    distance_matrix[2][3] = 1.0f;

    if (step <= 3) {
        LightColor ambient_color = *RS_lightSetGetAmbientColor(1);
        unsigned int first;
        unsigned int end;

        RS_lightSetSetAmbientColor(1, (const LightColor *)&render_state->black);
        if (step == 0) {
            end = 3;
            first = 0;
        } else {
            end = step;
            first = step - 1;
            if (first != 0)
                RS_viewportDrawTexture(viewport, &map->texture, 255, 0);
        }

        for (unsigned int axis = first; axis < end; axis++) {
            unsigned int count;

            switch (axis) {
            case 0:
                place.RS_set(center.u.values[0], center.u.values[1], center.u.values[2] + half_size.u.values[2]);
                RS_mtx44Ortho(projection, half_size.u.values[1], -half_size.u.values[1], -half_size.u.values[0], half_size.u.values[0], -1.0f,
                            half_size.u.values[2] + half_size.u.values[2] + 1.0f);
                RS_mtxLookAt(view_matrix, &place, &y_vector, &center, 0);
                distance_matrix[0][0] = 0.0f;
                distance_matrix[0][2] = scale;
                count = RS_lightmapGetStripCount(map, height);
                render_state->picture_matrix = picture_matrix;
                render_state->picture_index = 0;
                break;
            case 1:
                place.RS_set(center.u.values[0] + half_size.u.values[0], center.u.values[1], center.u.values[2]);
                RS_mtx44Ortho(projection, half_size.u.values[1], -half_size.u.values[1], half_size.u.values[2], -half_size.u.values[2], -1.0f,
                            half_size.u.values[0] + half_size.u.values[0] + 1.0f);
                RS_mtxLookAt(view_matrix, &place, &y_vector, &center, 0);
                distance_matrix[0][0] = scale;
                distance_matrix[0][2] = 0.0f;
                count = RS_lightmapGetStripCount(map, width);
                render_state->picture_matrix = picture_matrix;
                render_state->picture_index = 0;
                break;
            default:
                place.RS_set(center.u.values[0], center.u.values[1] + half_size.u.values[1], center.u.values[2]);
                RS_mtx44Ortho(projection, half_size.u.values[2], -half_size.u.values[2], -half_size.u.values[0], half_size.u.values[0], -1.0f,
                            half_size.u.values[1] + half_size.u.values[1] + 1.0f);
                RS_mtxLookAt(view_matrix, &place, &minus_z_vector, &center, 0);
                count = 1;
                break;
            }

            PSMTXConcat(room_matrix, view_matrix, (float (*)[4])room->matrix);
            RS_mtxInverse(inverse_view_matrix, view_matrix);

            for (unsigned int i = 0; i < count; i++) {
                if (axis <= 1)
                    RS_viewportSetRect(viewport, 512, 0, 64, 32, 0);
                else
                    RS_viewportSetRect(viewport, x, y, width, height, 0);
                RS_viewportPushProjection(viewport, projection, 1, 1);

                // Where the strip lies in the room.
                float part;

                if (axis == 0) {
                    part = 1.0f - (float)i / ((float)count - 1.0f);
                    float offset = part * (half_size.u.values[2] + half_size.u.values[2]) - place.u.values[2];
                    distance_matrix[0][3] = offset * scale + 0.5f;
                } else if (axis == 1) {
                    part = 1.0f - (float)i / ((float)count - 1.0f);
                    float offset = part * (half_size.u.values[0] + half_size.u.values[0]) - place.u.values[0];
                    distance_matrix[0][3] = offset * scale + 0.5f;
                }
                PSMTXConcat(picture_matrix, distance_matrix, inverse_view_matrix);

                RS_materialPrepareDraw(0);
                RS_lightsUseNone();
                RS_gfxSetBlending(BLENDING_ADD);
                RS_gfxSetCullMode(0);
                RS_gfxSetDepth(7, 0);
                RS_gfxKeepStates(7);
                RS_animDraw(animation, room_matrix, 0, 0.0f, 0x100401 | INSTANCE_FLAG_IN_VIEW | INSTANCE_FLAG_AT_ONCE, 0, 0xc0001fbf, 0.0f, 0, 0, 0);

                TextureObject *texture = axis <= 1 ? &current_lightmaps->strip_texture : &map->texture;

                RS_viewportPopProjection(viewport, 1);
                RS_viewportCopyToTexture(viewport, texture, COPY_CLEARS_ALL, COPY_FORMAT_OF_TEXTURE, 0);
                RS_viewportBlurTexture(viewport, texture, occlusion->blur * 3.0f, 64);
                RS_gfxReleaseStates(255);
                if (axis <= 1) {
                    unsigned int size; // of the strip in the lightmap
                    unsigned int start;

                    RS_viewportCopyToTexture(viewport, texture, COPY_CLEARS_ALL, COPY_FORMAT_OF_TEXTURE, 0);
                    RS_viewportAddTextureLines(viewport, texture, occlusion->strength);
                    RS_viewportCopyToTexture(viewport, texture, COPY_CLEARS_ALL, COPY_FORMAT_OF_TEXTURE, 0);

                    if (axis == 0) {
                        size = height / count;
                        start = i * size;
                        RS_viewportSetRect(viewport, x, y + start, width, size, 0);
                        RS_viewportDrawTexture(viewport, texture, 255, 0);
                    } else {
                        size = width / count;
                        start = i * size;
                        RS_viewportSetRect(viewport, x + start, y, size, height, 0);
                        RS_viewportAddTexture(viewport, texture, 1, 0);
                    }
                }
            }
            render_state->picture_matrix = 0;
            render_state->picture_index = 0;
        }
        RS_lightSetSetAmbientColor(1, &ambient_color);
        RS_viewportSetRect(viewport, x, y, width, height, 0);
        RS_viewportCopyToTexture(viewport, &map->texture, COPY_CLEARS_ALL, COPY_FORMAT_OF_TEXTURE, 0);
        if (step == 3) {
            RS_viewportSetPixelFormat(viewport, 1);
            RS_viewportSetWritesAlpha(viewport, true);
            RS_viewportDrawTexture(viewport, &map->texture, 255, 1);
            RS_viewportCopyToTexture(viewport, &map->texture, COPY_CLEARS_ALL, COPY_FORMAT_OF_TEXTURE, 0);
            RS_viewportSetWritesAlpha(viewport, false);
            RS_viewportSetPixelFormat(viewport, 0);
        }
    }

    if (is_last)
        RS_lightmapFinishStep(map, room, &center, &half_size, width, height, viewport, step, x, y);
    RS_viewportPop(viewport);

    if (!map->is_complete)
        map->is_complete = is_last;
    if (!map->has_own_light)
        map->has_own_light = step == 0 || step == 3;
}

// The last part of a step of a lightmap: adds the light from the rooms around it, blurs it, draws the lights and shadows of the level into it, and
// makes it no darker than its room wants it.
void RS_lightmapFinishStep(RoomLightmap *map, const Room *room, const Vec3 *center, const Vec3 *half_size, unsigned short width,
                           unsigned short height, Viewport *viewport, int step, unsigned short x, unsigned short y)
{
    Vec3 place;
    Matrix34 view_matrix;
    Matrix34 light_matrix;
    Matrix34 matrix;
    float projection[4][4];
    short left;
    short top;
    short right;
    short bottom;

    RS_lightmapMeasureNeighbours(map, room, width, height, &left, &top, &right, &bottom);

    const LightmapBlur *blur = &lightmap_portals->lightmap_blurs[room->lightmap_blur];
    const LightmapOutside *outside = &lightmap_portals->lightmap_outsides[room->lightmap_outside];
    short full_width = right - left;
    short full_height = bottom - top;

    left += 256;
    top += 256;

    fn_7F639DC0(&map->texture, 0, 0);
    RS_viewportSetPixelFormat(viewport, 1);
    RS_viewportSetWritesAlpha(viewport, true);
    if (step == 4)
        RS_viewportDrawTextureAlpha(viewport, &map->texture);
    else
        RS_viewportDrawTexture(viewport, &map->texture, 255, 1);
    RS_viewportSetWritesAlpha(viewport, false);

    int has_others = 0;

    fn_7F639DC0(&map->texture, 1, 1);
    if (full_width <= 512 && full_height <= 512 && left >= 0 && top >= 0
        && GXGetTexBufferSize(full_width, full_height, 1, 0, 0) <= RS_postFxGetCopyBufferSize())
        has_others = RS_lightmapDrawNeighbours(map, room, viewport);

    if (has_others) {
        TextureObject *texture = &current_lightmaps->neighbours_texture;

        RS_textureCacheRemoveTexture(texture);
        fn_7F63999C(texture, post_fx->pixels, full_width, full_height, 1, 0, 0, 0);
        RS_viewportSetRect(viewport, left, top, full_width, full_height, 0);
        RS_viewportCopyToTexture(viewport, texture, COPY_CLEARS_COLOR | COPY_CLEARS_DEPTH, COPY_FORMAT_OF_TEXTURE, 0);
        RS_viewportBlurTexture(viewport, texture, blur->blur, blur->brightness);
        RS_viewportCopyToTexture(viewport, texture, COPY_CLEARS_COLOR | COPY_CLEARS_DEPTH, COPY_FORMAT_OF_TEXTURE, 0);
        RS_viewportBlurTexture(viewport, texture, blur->second_blur, blur->second_brightness);
        RS_viewportSetRect(viewport, x, y, width, height, 0);
    } else {
        RS_viewportBlurTexture(viewport, &map->texture, blur->blur, blur->brightness);
        RS_viewportCopyToTexture(viewport, &map->texture, COPY_CLEARS_COLOR | COPY_CLEARS_DEPTH, COPY_FORMAT_OF_TEXTURE, 0);
        RS_viewportBlurTexture(viewport, &map->texture, blur->second_blur, blur->second_brightness);
    }

    place.RS_set(center->u.values[0], center->u.values[1] + half_size->u.values[1], center->u.values[2]);
    RS_mtx44Ortho(projection, half_size->u.values[2], -half_size->u.values[2], -half_size->u.values[0], half_size->u.values[0], -1.0f,
                half_size->u.values[1] + half_size->u.values[1] + 1.0f);
    RS_mtxLookAt(view_matrix, &place, &minus_z_vector, center, 0);

    RS_viewportPushProjection(viewport, projection, 1, 1);
    viewport->has_dither = 1;
    RS_lightmapDrawLightsAndShadows(map, room, view_matrix, 1);
    viewport->has_dither = 0;
    RS_viewportPopProjection(viewport, 1);
    if (outside->strength && !(lightmap_portals->data->flags & PORTALS_DARKENS_LAST))
        RS_viewportDarkenByTexture(viewport, &current_lightmaps->top_down_shadow, outside->strength);
    RS_viewportCopyToTexture(viewport, &map->texture, COPY_CLEARS_COLOR | COPY_CLEARS_DEPTH, COPY_FORMAT_OF_TEXTURE, 0);

    Color least_color;

    least_color.r = room->least_red;
    least_color.g = room->least_green;
    least_color.b = room->least_blue;
    least_color.a = 255;
    RS_viewportDrawTextureWithMinimum(viewport, &map->texture, &least_color);
    if (outside->strength && lightmap_portals->data->flags & PORTALS_DARKENS_LAST)
        RS_viewportDarkenByTexture(viewport, &current_lightmaps->top_down_shadow, outside->strength);

    RS_viewportPushProjection(viewport, projection, 1, 1);
    viewport->has_dither = 1;
    RS_lightmapDrawLightsAndShadows(map, room, view_matrix, 0);
    viewport->has_dither = 0;
    RS_viewportPopProjection(viewport, 1);
    RS_viewportCopyToTexture(viewport, &map->texture, COPY_CLEARS_ALL, COPY_FORMAT_OF_TEXTURE, 0);
    RS_viewportSetPixelFormat(viewport, 0);
    if (has_others) {
        RS_viewportSetRect(viewport, left, top, full_width, full_height, 0);
        RS_viewportCopyToTexture(viewport, &current_lightmaps->neighbours_texture, COPY_CLEARS_ALL, COPY_FORMAT_OF_TEXTURE, 0); // probably only because this clears the picture
    }

    // How the drawing of the room finds its place on the lightmap.
    RS_mtxLightOrtho(light_matrix, half_size->u.values[2], -half_size->u.values[2], -half_size->u.values[0], half_size->u.values[0], 0.5f, -0.5f,
                     0.5f, 0.5f);
    PSMTXConcat(matrix, light_matrix, view_matrix);
    RS_projectedLightSetMatrix(map->light, matrix);
}

// Draws the lightmaps of the rooms around a room into the viewport, where they lie on its own one, whose middle is at (256, 256). Returns whether
// there were any.
int RS_lightmapDrawNeighbours(RoomLightmap *, const Room *room, Viewport *viewport)
{
    const Portal *portal = &lightmap_portals->portals[room->portal_index];
    int has_any = 0;

    for (unsigned int i = 0; i < room->num_portals; i++, portal++) {
        if (portal->flags & PORTAL_PF_LETS_LIGHT_THROUGH) {
            const Room *other = &lightmap_portals->rooms[portal->leads_to];
            RoomLightmap *map = RS_lightmapsGetLitMap(current_lightmaps, other);

            if (map) {
                int x;
                int y;
                int width;
                int height;

                RS_lightmapsGetRoomArea(current_lightmaps, room, other, &x, &y, &width, &height);
                x = x > 0 ? x - 1 : x + 1;
                y = y > 0 ? y - 1 : y + 1;
                x += 256;
                y += 256;
                x -= width >> 1;
                y -= height >> 1;
                if (x < 0)
                    x = 0;
                if (y < 0)
                    y = 0;
                if (x + width > 512)
                    width = 512 - x;
                if (y + height > 512)
                    height = 512 - y;
                RS_viewportSetRect(viewport, x, y, width, height, 1);
                RS_viewportAddTexture(viewport, &map->texture, 0, 1);
                has_any = 1;
            }
        }
    }
    return has_any;
}

// Works out how far the lightmaps of the rooms around a room reach, in the pixels of its own one and from the middle of that. Returns how many there
// are.
int RS_lightmapMeasureNeighbours(RoomLightmap *, const Room *room, unsigned short width, unsigned short height, short *left, short *top, short *right,
                                 short *bottom)
{
    int count = 0;

    *left = -(width >> 1);
    *top = -(height >> 1);
    *right = -*left;
    *bottom = -*top;

    const Portal *portal = &lightmap_portals->portals[room->portal_index];

    for (int i = 0; i < room->num_portals; i++, portal++) {
        if (portal->flags & PORTAL_PF_LETS_LIGHT_THROUGH) {
            int x;
            int y;
            int half_width;
            int half_height;

            RS_lightmapsGetRoomArea(current_lightmaps, room, &lightmap_portals->rooms[portal->leads_to], &x, &y, &half_width, &half_height);
            half_width >>= 1;
            half_height >>= 1;
            if (x - half_width < *left)
                *left = x - half_width;
            if (x + half_width > *right)
                *right = x + half_width;
            if (y - half_height < *top)
                *top = y - half_height;
            if (y + half_height > *bottom)
                *bottom = y + half_height;
            count++;
        }
    }
    *left = (*left - 1) & ~1; // even numbers
    *top = (*top - 1) & ~1;
    *right = (*right + 1) & ~1;
    *bottom = (*bottom + 1) & ~1;
    return count;
}

// Draws a room from above into the texture for the light from outside: dark below, bright above, between two heights over its floor. Then blurs it.
void RS_lightmapDrawTopDownShadow(RoomLightmap *, const Room *room, const Vec3 *center, const Vec3 *half_size, Viewport *viewport,
                                  AnimState *animation, unsigned short width, unsigned short height)
{
    const LightmapOutside *outside = &lightmap_portals->lightmap_outsides[room->lightmap_outside];

    if (!outside->strength)
        return;

    Vec3 place;
    Matrix34 view_matrix;
    Matrix34 room_matrix;
    Matrix34 picture_matrix;
    Matrix34 matrix;
    float projection[4][4];
    float depth = half_size->u.values[1] + half_size->u.values[1];

    place.RS_set(center->u.values[0], center->u.values[1] + half_size->u.values[1], center->u.values[2]);

    // As parts of the whole depth from above.
    float start = room->matrix[1][3] + outside->heights[0];
    float end = room->matrix[1][3] + outside->heights[1];

    start = (place.u.values[1] - start) / depth;
    end = (place.u.values[1] - end) / depth;
    float half_range = (end - start) * 0.5f;
    float middle = (start + end) * 0.5f;

    RS_mtx44Ortho(projection, half_size->u.values[2], -half_size->u.values[2], -half_size->u.values[0], half_size->u.values[0], -1.0f, depth + 1.0f);
    RS_mtxLookAt(view_matrix, &place, &minus_z_vector, center, 0);
    PSMTXConcat(room_matrix, view_matrix, (float (*)[4])room->matrix);

    RS_memClear(picture_matrix, sizeof(picture_matrix));
    picture_matrix[2][3] = 1.0f;

    float scale = 1.0f / ((half_range + half_range) * depth);

    picture_matrix[0][2] = scale;
    picture_matrix[0][3] = depth * middle * scale + 0.5f;
    render_state->picture_matrix = picture_matrix;
    render_state->picture_index = 1;

    RS_viewportPushProjection(viewport, projection, 1, 1);
    RS_materialPrepareDraw(0);
    RS_materialSetupDraw(&shadow_textures->model_material, &render_state->white, 0, 0, 8191, 0, 0.0f, 0);
    RS_gfxSetBlending(BLENDING_ADD);
    RS_gfxSetCullMode(0);
    RS_gfxSetDepth(7, 0);

    float distance = 0.01f;

    // Twice, a little moved, so that there are no gaps.
    for (unsigned int i = 0; i < 2; i++) {
        if (i == 0)
            RS_mtxFromTranslation(matrix, distance, distance, 0.0f);
        else
            RS_mtxFromTranslation(matrix, -distance, -distance, 0.0f);
        PSMTXConcat(matrix, matrix, room_matrix);
        RS_animDraw(animation, matrix, 0, 0.0f, 0x1404 | INSTANCE_FLAG_IN_VIEW | INSTANCE_FLAG_AT_ONCE, 0, 8191, 0.0f, 0, 0, 0);
    }
    RS_viewportPopProjection(viewport, 1);

    TextureObject *texture = &current_lightmaps->top_down_shadow;

    RS_textureCacheRemoveTexture(texture);
    fn_7F63999C(texture, current_lightmaps->top_down_shadow_pixels, width, height, 1, 0, 0, 0);
    RS_viewportCopyToTexture(viewport, texture, COPY_CLEARS_ALL, COPY_FORMAT_OF_TEXTURE, 0);
    RS_viewportBlurTexture(viewport, texture, outside->blur, outside->blur_brightness);
    RS_viewportCopyToTexture(viewport, texture, COPY_CLEARS_ALL, COPY_FORMAT_OF_TEXTURE, 0);
    render_state->picture_matrix = 0;
    render_state->picture_index = 0;
}

// Draws the lights and the shadows of one pass into the lightmap of a room. pass: the level data says for each one when it is drawn.
void RS_lightmapDrawLightsAndShadows(RoomLightmap *map, const Room *room, Matrix34 matrix, int pass)
{
    int is_first = 1;
    int handle;
    Color color;

    for (handle = RS_l3dFindByClass(L3D_CLASS_LIGHT, 0); handle != 0xffff; handle = RS_l3dFindByClass(L3D_CLASS_LIGHT, handle)) {
        const L3DfloorLight *light = (const L3DfloorLight *)RS_l3dFromHandle(handle);

        if (light->pass == pass && (light->kind == 1 || light->kind == 2) && RS_lightmapsLightReachesRoom(current_lightmaps, room, light)) {
            if (is_first) {
                RS_lightmapBeginSoftShapes(map);
                is_first = 0;
            }
            color.r = light->light.color.r;
            color.g = light->light.color.g;
            color.b = light->light.color.b;
            color.a = 255;
            setTevRegister(2, color);
            RS_gfxSetBlending(light->light.color.a ? 3 : 2);
            if (light->kind == 1)
                RS_lightmapDrawRoundLight(map, &light->position, light->radius, light->rotation[1], light->light.length, light->light.degrees,
                            light->softness, matrix);
            else if (light->kind == 2)
                RS_lightmapDrawBoxLight(map, &light->position, light->rotation[1], light->light.length, light->light.degrees, light->taper,
                            light->softness, light->full_end, matrix);
        }
    }
    if (!is_first)
        RS_gfxSetBlending(2);
    for (unsigned int i = 0; i < current_lightmaps->RS_getShadowCount(); i++) {
        PortalLightmaps *lightmaps = current_lightmaps;
        LightmapShadow *shadow = &lightmaps->shadows[i];

        if (shadow->part->pass == pass && RS_lightmapsShadowReachesRoom(lightmaps, room, shadow) && shadow->box) {
            if (is_first) {
                RS_lightmapBeginSoftShapes(map);
                is_first = 0;
            }
            color.r = shadow->part->red;
            color.g = shadow->part->green;
            color.b = shadow->part->blue;
            color.a = 255;
            setTevRegister(2, color);
            if (shadow->part->kind == 1)
                RS_lightmapDrawBoxShadow(map, shadow, matrix);
            else
                RS_lightmapDrawRoundShadow(map, shadow, matrix);
        }
    }
    if (!is_first)
        RS_lightmapEndSoftShapes(map);
}

// Draws a soft light with four corners. One end may be wider than the other, and it may fade from one end to the other.
void RS_lightmapDrawBoxLight(RoomLightmap *, const Vec3 *place, float width, float length, float degrees, float taper, float softness, int full_end,
                             Matrix34 matrix)
{
    float x[4];
    float z[4];
    Matrix34 light_matrix;
    Matrix34 result;

    RS_mtxFromRotY(light_matrix, -degrees);
    RS_setPosition(light_matrix, *place);
    PSMTXConcat(result, matrix, light_matrix);
    GXLoadPosMtxImm(result, 0);
    x[0] = -width * 0.5f;
    x[1] = width * 0.5f;
    x[2] = width * 0.5f;
    x[3] = -width * 0.5f;
    z[0] = -length * taper * 0.5f;
    z[1] = -length / taper * 0.5f;
    z[2] = length / taper * 0.5f;
    z[3] = length * taper * 0.5f;

    float core = 1.0f - softness;

    if (full_end == 0) {
        for (unsigned int i = 0; i < 4; i++) {
            unsigned int next = (i + 1) & 3;

            GXBegin(152, 0, 5);
            RS_writeSoftCorner(0.0f, 0.0f, 255);
            RS_writeSoftCorner(x[i] * core, z[i] * core, 255);
            RS_writeSoftCorner(x[next] * core, z[next] * core, 255);
            RS_writeSoftCorner(x[i], z[i], 0);
            RS_writeSoftCorner(x[next], z[next], 0);
        }
    } else {
        unsigned char second_alpha = full_end == 1 ? 255 : 0;
        unsigned char first_alpha = 255 - second_alpha;

        GXBegin(128, 0, 12);
        RS_writeSoftCorner(x[0], z[0] * core, first_alpha);
        RS_writeSoftCorner(x[1], z[1] * core, second_alpha);
        RS_writeSoftCorner(x[2], z[2] * core, second_alpha);
        RS_writeSoftCorner(x[3], z[3] * core, first_alpha);

        RS_writeSoftCorner(x[0], z[0], 0);
        RS_writeSoftCorner(x[1], z[1], 0);
        RS_writeSoftCorner(x[1], z[1] * core, second_alpha);
        RS_writeSoftCorner(x[0], z[0] * core, first_alpha);

        RS_writeSoftCorner(x[2], z[2] * core, second_alpha);
        RS_writeSoftCorner(x[2], z[2], 0);
        RS_writeSoftCorner(x[3], z[3], 0);
        RS_writeSoftCorner(x[3], z[3] * core, first_alpha);
    }
}

// Draws the soft shadow of something as the shape of the box around it.
void RS_lightmapDrawBoxShadow(RoomLightmap *, LightmapShadow *shadow, Matrix34 matrix)
{
    float x[4];
    float z[4];
    Matrix34 result;

    PSMTXConcat(result, matrix, shadow->matrix);
    GXLoadPosMtxImm(result, 0);
    x[0] = -shadow->half_axes[0].u.values[0] + shadow->half_axes[1].u.values[0] + shadow->box->center.u.values[0];
    z[0] = -shadow->half_axes[0].u.values[2] + shadow->half_axes[1].u.values[2] + shadow->box->center.u.values[2];
    x[1] = shadow->half_axes[0].u.values[0] + shadow->half_axes[1].u.values[0] + shadow->box->center.u.values[0];
    z[1] = shadow->half_axes[0].u.values[2] + shadow->half_axes[1].u.values[2] + shadow->box->center.u.values[2];
    x[2] = shadow->half_axes[0].u.values[0] - shadow->half_axes[1].u.values[0] + shadow->box->center.u.values[0];
    z[2] = shadow->half_axes[0].u.values[2] - shadow->half_axes[1].u.values[2] + shadow->box->center.u.values[2];
    x[3] = -shadow->half_axes[0].u.values[0] - shadow->half_axes[1].u.values[0] + shadow->box->center.u.values[0];
    z[3] = -shadow->half_axes[0].u.values[2] - shadow->half_axes[1].u.values[2] + shadow->box->center.u.values[2];

    float core = 1.0f - shadow->part->softness;

    for (unsigned int i = 0; i < 4; i++) {
        unsigned int next = (i + 1) & 3;

        GXBegin(152, 0, 5);
        RS_writeSoftCorner(0.0f, 0.0f, 255);
        RS_writeSoftCorner(x[i] * core, z[i] * core, 255);
        RS_writeSoftCorner(x[next] * core, z[next] * core, 255);
        RS_writeSoftCorner(x[i], z[i], 0);
        RS_writeSoftCorner(x[next], z[next], 0);
    }
}

// Frees the lightmap of a room.
RoomLightmap::~RoomLightmap()
{
    delete light;
    RS_textureCacheRemoveTexture(&texture);
}

// Works out how many blocks of memory a lightmap needs. detail below 0: as it is now.
unsigned short RS_lightmapGetBlockCount(RoomLightmap *map, int detail)
{
    if (detail < 0)
        detail = map->detail;
    return (GXGetTexBufferSize(map->width >> detail, map->height >> detail, detail ? 5 : 6, 0, 0) + LIGHTMAP_BLOCK_SIZE - 1) / LIGHTMAP_BLOCK_SIZE;
}

// Gives a lightmap memory, or takes it away (pixels is 0). The small ones have fewer colors.
void RS_lightmapSetMemory(RoomLightmap *map, void *pixels, int detail)
{
    if (pixels) {
        RS_textureCacheRemoveTexture(&map->texture);
        fn_7F63999C(&map->texture, pixels, map->width >> detail, map->height >> detail, detail ? 5 : 6, 0, 0, 0);
        map->detail = detail;
        RS_textureCacheInvalidateTexture(&map->texture);
    } else {
        map->has_own_light = 0;
        map->detail = -1;
        map->is_complete = 0;
    }
    RS_projectedLightSetTexture(map->light, &map->texture);
}

// Returns whether all rooms that a lightmap gets light from have their own light already.
int RS_lightmapAreNeighboursLit(RoomLightmap *map)
{
    const Room *room = &lightmap_portals->rooms[map->room];
    const Portal *portal = &lightmap_portals->portals[room->portal_index];

    for (unsigned int i = 0; i < room->num_portals; i++, portal++) {
        if ((portal->flags & PORTAL_PF_LETS_LIGHT_THROUGH) && !RS_lightmapsGetLitMap(current_lightmaps, &lightmap_portals->rooms[portal->leads_to]))
            return 0;
    }
    return 1;
}

// Sets up the drawing of soft shadows into a lightmap.
void RS_lightmapBeginSoftShapes(RoomLightmap *)
{
    RS_materialPrepareDraw(0);
    RS_materialSetupDraw(&current_lightmaps->material, &render_state->white, 1, 0, 8191, 0, 0.0f, 0);
    RS_gfxSetDepth(7, 0);
    RS_gfxSetCullMode(0);
    GXClearVtxDesc();
    GXSetVtxDesc(9, 1);
    GXSetVtxDesc(11, 1);
    GXSetVtxAttrFmt(0, 9, 1, 4, 0);
    GXSetVtxAttrFmt(0, 11, 1, 5, 0);
    GXSetCurrentMtx(0);
}

// Ends the drawing of soft shadows into a lightmap.
void RS_lightmapEndSoftShapes(RoomLightmap *)
{
    fn_7F63965C(2, 0, 0, 0, 0, 0, 2);
}

// Draws a soft shadow, longer than wide, at a place.
void RS_lightmapDrawRoundLight(RoomLightmap *, const Vec3 *place, float size, float width, float length, float degrees, float softness,
                               Matrix34 matrix)
{
    Matrix34 shadow_matrix;
    Matrix34 result;

    RS_mtxFromScaleFactors(shadow_matrix, size * width, 1.0f, size * length);
    RS_mtxRotY(shadow_matrix, -degrees);
    RS_setPositionByRows(shadow_matrix, *place);
    PSMTXConcat(result, matrix, shadow_matrix);
    GXLoadPosMtxImm(result, 0);
    RS_lightmapsDrawSoftCircle(current_lightmaps, 1.0f - softness);
}

// Draws the soft shadow of something as a circle around it.
void RS_lightmapDrawRoundShadow(RoomLightmap *, LightmapShadow *shadow, Matrix34 matrix)
{
    Matrix34 shadow_matrix;

    RS_mtxFromScale(shadow_matrix, shadow->sphere->radius + shadow->part->margin);
    RS_mtxTranslate(shadow_matrix, &shadow->sphere->center);
    PSMTXConcat(shadow_matrix, shadow->matrix, shadow_matrix);
    PSMTXConcat(shadow_matrix, matrix, shadow_matrix);
    GXLoadPosMtxImm(shadow_matrix, 0);
    RS_lightmapsDrawSoftCircle(current_lightmaps, 1.0f - shadow->part->softness);
}

// From how many places a room is drawn from the side to fill so many lines or columns of its lightmap: one for every eight, or 2 if that does not divide it.
unsigned int RS_lightmapGetStripCount(RoomLightmap *, unsigned int count)
{
    unsigned int part = count >> 3;

    if (part > 1 && count / part > 3 && count / part * part == count)
        return part;
    return 2;
}

// Makes the memory for the lightmaps of a level.
LightmapMemory::LightmapMemory(unsigned short block_count, unsigned short map_count)
{
    RS_memClear(this, sizeof(*this));
    blocks = (unsigned char(*)[LIGHTMAP_BLOCK_SIZE])RS_memAlloc(block_count * LIGHTMAP_BLOCK_SIZE, 14);

    // There can't be more free parts than every second block.
    if (map_count > int(block_count / 2 + 1))
        map_count = block_count / 2 + 1;
    allocator = new BlockAllocator(16, block_count, map_count);
    freed = (FreedLightmap *)RS_memAlloc(MAX_FREED_LIGHTMAPS * sizeof(FreedLightmap), 256);
}

// Frees the memory of the lightmaps.
LightmapMemory::~LightmapMemory()
{
    delete allocator;
    RS_memFree(blocks);
    RS_memFree(freed);
}

// Once a frame: frees the memory that the graphics chip no longer uses.
void RS_lightmapMemoryUpdate(LightmapMemory *memory)
{
    for (unsigned int i = 0; i < MAX_FREED_LIGHTMAPS; i++) {
        if (memory->freed[i].frames && --memory->freed[i].frames == 0) {
            memory->allocator->RS_giveBack(memory->freed[i].block, memory->freed[i].block_count);
            memory->freed_count--;
        }
    }
}

// Returns whether there is space for so many blocks one after the other.
int RS_lightmapMemoryHasSpace(LightmapMemory *memory, unsigned int count)
{
    return memory->allocator->RS_hasRoom(count);
}

// Gives out so many blocks, or returns 0.
void *RS_lightmapMemoryAlloc(LightmapMemory *memory, unsigned int count)
{
    int block = memory->allocator->RS_take(count);

    if (block == -1)
        return 0;
    return memory->blocks[block];
}

// Frees blocks in so many frames, or now if frames is 0 or too many are waiting.
void RS_lightmapMemoryFreeBlocks(LightmapMemory *memory, void *pixels, unsigned short count, unsigned char frames)
{
    int block = (unsigned char(*)[LIGHTMAP_BLOCK_SIZE])pixels - memory->blocks;

    if (frames) {
        unsigned int i;

        for (i = 0; i < MAX_FREED_LIGHTMAPS; i++) {
            if (!memory->freed[i].frames) {
                memory->freed[i].block = block;
                memory->freed[i].block_count = count;
                memory->freed[i].frames = frames;
                memory->freed_count++;
                break;
            }
        }
        if (i != MAX_FREED_LIGHTMAPS)
            return;
    }
    memory->allocator->RS_giveBack(block, count);
}

// Returns whether one more can be noted that is to be freed later.
int RS_lightmapMemoryCanFreeLater(LightmapMemory *memory)
{
    return memory->freed_count != MAX_FREED_LIGHTMAPS;
}
