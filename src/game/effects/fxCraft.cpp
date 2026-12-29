// The classes FXCraftEngineBase, FXCraftEnginePlasma and FXCraftContrail.

class type_info;
#pragma implementation "FXCraftEngineBase"
#pragma implementation "FXCraftEnginePlasma"
#pragma implementation "FXCraftContrail"

#include "ai/homing.h"
#include "animation/curve.h"
#include "audio/events.h"
#include "characters/character.h"
#include "effects/con_trail.h"
#include "effects/effect.h"
#include "effects/engine_glow.h"
#include "effects/fx_settings.h"
#include "globals.h"
#include "graphics/image.h"
#include "graphics/view.h"
#include "graphics_library.h"
#include "math_asm.h"
#include "models/model.h"
#include "objects/object.h"
#include "player/player.h"
#include "shading/color_mix.h"
#include "shading/tev.h"
#include "weapons/laser.h"

extern const char *const engine_glow_texture_names[ENGINE_GLOW_TEXTURE_COUNT]; // their names

// The textures of the glows of engines, not loaded yet.
LoadedTexture engine_glow_textures[ENGINE_GLOW_TEXTURE_COUNT];

// Prepares the graphics chip for drawing engine glows: transparent squares in the color of a register, with the glow's texture as alpha, and without
// writing to the z buffer.
void RS_engineGlowSetupDraw(Matrix34 view_matrix, const EngineGlow *glow)
{
    RS_shadingResetMaterial(shading_state);
    GXLoadPosMtxImm(view_matrix, 0);
    GXSetCurrentMtx(0);
    setTevColor(0, 15, 2, 8, 15, 0, 0, 1, 0, 0);
    setTevAlpha(0, 7, 1, 4, 7, 0, 0, 1, 0, 0);
    fn_7F63B978(0, 0, 0, 255);
    GXSetTexCoordGen2(0, 1, 4, 60, 0, 125);
    GXSetAlphaCompare(7, 0, 0, 7, 0);
    GXSetBlendMode(1, 4, 5, 0);
    GXSetZMode(1, 3, 0);
    GXSetZCompLoc(1);
    GXSetCullMode(2);
    GXSetNumChans(0);
    GXSetNumTevStages(1);
    GXSetNumTexGens(1);
    GXClearVtxDesc();
    GXSetVtxDesc(9, 1);
    GXSetVtxDesc(13, 1);
    GXSetVtxAttrFmt(0, 9, 1, 4, 0);
    GXSetVtxAttrFmt(0, 13, 1, 0, 0);
    fn_7F63A210(&engine_glow_textures[glow->texture].texture, 0);
}

// Draws an engine glow: a square that turns towards the camera, up to a point, and flickers. It is not seen from the front, and its corners flicker
// more from afar.
void RS_engineGlowDraw(const EngineGlow *glow, const Transform *place, int view)
{
    Vec3 corner_0;
    Vec3 corner_1;
    Vec3 corner_2;
    Vec3 corner_3;
    Vec3 middle;
    Vec3 x_axis;
    Vec3 y_axis;
    Vec3 turn_axis;
    Vec3 way;
    Quaternion turn;
    float sizes[4];
    ViewCamera *camera = RS_viewGet(view)->camera;

    way.RS_setDifference(place->position, camera->draw_position);
    fn_8003EEF8(&way);

    float distance = RS_vec3Distance(&place->position, &camera->draw_position) * camera->distance_factor;
    float cosine = place->rotation[2].RS_dot(way);

    if (cosine > 0.0f)
        return;

    float fade;

    if (cosine > -0.9f) {
        RS_vec3Cross(&turn_axis, &way, &place->rotation[2]);
        RS_quatFromAxisDeg(&turn, &turn_axis, (RS_clamp(cosine, -0.9f, 0.0f) + 0.9f) * 8.888889f);
        RS_vec3RotateByQuat(&x_axis, &place->rotation[0], &turn);
        RS_vec3RotateByQuat(&y_axis, &place->rotation[1], &turn);
        fade = 1.0f - (RS_clamp(cosine, -0.05f, -0.0f) + 0.05f) * 20.0f;
    } else {
        x_axis = place->rotation[0];
        y_axis = place->rotation[1];
        fade = 1.0f;
    }

    float part = RS_clamp((distance - 15.0f) * 0.018181818f, 0.0f, 1.0f) * 4.8f;
    unsigned int number = ((unsigned int)glow >> 5 ^ (unsigned int)glow >> 10) % ENGINE_FLICKER_COUNT;

    for (int i = 0; i < 4; i++) {
        sizes[i] = glow->size * 0.5f + engine_glow_flicker[number] * (glow->flicker + glow->flicker * part) * glow->size;
        number = (number + 1) % ENGINE_FLICKER_COUNT;
    }

    middle.RS_setAlong(place->position, place->rotation[2], glow->forward);
    middle.RS_setBehind(middle, way, 0.1f);
    corner_0.RS_setBehind(middle, x_axis, sizes[0] * glow->stretch);
    corner_0.RS_addScaled(y_axis, sizes[0]);
    corner_1.RS_setAlong(middle, x_axis, sizes[1] * glow->stretch);
    corner_1.RS_addScaled(y_axis, sizes[1]);
    corner_2.RS_setAlong(middle, x_axis, sizes[2] * glow->stretch);
    corner_2.RS_setBehind(corner_2, y_axis, sizes[2]);
    corner_3.RS_setBehind(middle, x_axis, sizes[3] * glow->stretch);
    corner_3.RS_setBehind(corner_3, y_axis, sizes[3]);

    Color color;

    color.r = color.g = color.b = 255;
    color.a = (u8)((float)glow->alpha * fade);
    GXSetTevColor(1, color);
    GXSetClipMode(0);
    GXBegin(0x80, 0, 4);
    RS_writePosition(corner_0.u.values[0], corner_0.u.values[1], corner_0.u.values[2]);
    RS_writeTexCoord(0, 0);
    RS_writePosition(corner_1.u.values[0], corner_1.u.values[1], corner_1.u.values[2]);
    RS_writeTexCoord(1, 0);
    RS_writePosition(corner_2.u.values[0], corner_2.u.values[1], corner_2.u.values[2]);
    RS_writeTexCoord(1, 1);
    RS_writePosition(corner_3.u.values[0], corner_3.u.values[1], corner_3.u.values[2]);
    RS_writeTexCoord(0, 1);
}

// Updates the glows of a ship's engines for one frame: the lights around them fade in or out, and the part of the model that shines is switched on or
// off with the engines.
void FXCraftEngineBase::RS_updateEngine(float seconds)
{
    const EngineGlows *glows = RS_getEngineGlows();
    unsigned int light = 0;

    for (unsigned int i = 0; i < glows->group_count; i++) {
        const EngineGlowGroup *group = &glows->groups[i];

        if (group->light) {
            if (!light_glows) {
                int count = 0;

                for (unsigned int j = i; j < glows->group_count; j++) {
                    if (glows->groups[j].light)
                        count += glows->groups[j].node_count;
                }
                light_glows = new LightGlow[count];
            }
            for (unsigned int j = 0; j < group->node_count; j++)
                RS_lightGlowUpdate(&light_glows[light++], group->light, seconds);
        }
    }

    if (craft->model_handle) {
        const char *name = RS_getEngineNodeName();

        if (name && !has_glow_node) {
            ModelParts parts;
            NamedNode node;

            RS_modelInstanceGetParts(craft->model_handle, &parts);
            if (RS_modelFindNamedNode(&node, parts.named_nodes, "userattrib", name)) {
                glow_node = node.index;
                sima_handler = dynamic_cast<SIMAhandler *>(craft);
                glow_flags = 255;
                has_glow_node = 1;
            }
        }
        if (has_glow_node) {
            AnimState *animation = RS_modelInstanceGetAnimation(craft->model_handle);

            if (glow_flags != flags) {
                RS_animSetTrackValue(animation, 0, glow_node, flags & ENGINE_ON ? 1.0f : 0.0f);
                if (sima_handler)
                    sima_handler->is_changed = 1;
                glow_flags = flags;
            }
        }
    }
}

// Draws the glows of a ship's engines in the current view, and the light around those that have one.
void FXCraftEngineBase::RS_drawEngine()
{
    if ((flags & ENGINE_ON) == 0 || !craft->model_handle)
        return;

    int view = current_view_number;

    if ((RS_modelInstanceGetVisibleViews(craft->model_handle) >> view & 1) == 0)
        return;

    ViewCamera *camera = current_view->camera;
    float (*view_matrix)[4] = camera->view_matrix[0];
    unsigned int light = 0;
    const EngineGlows *glows = RS_getEngineGlows();

    for (unsigned int i = 0; i < glows->group_count; i++) {
        const EngineGlowGroup *group = &glows->groups[i];

        RS_engineGlowSetupDraw(view_matrix, &group->glow);
        for (unsigned int j = 0; j < group->node_count; j++) {
            Transform place;

            RS_modelGetNodeTransform(&place, craft->model_handle, &craft->transform, group->nodes[j]);
            RS_engineGlowDraw(&group->glow, &place, view);
            if (group->light && light_glows)
                RS_lightGlowAddPicture(&light_glows[light++], &place.position, &place.rotation[2], camera, view, group->light);
        }
    }
}

// Prepares the graphics chip for drawing engine flames: triangles in the colors of their vertices, added to the picture, without a texture and without
// writing to the z buffer.
void RS_engineFlameSetupDraw()
{
    RS_shadingResetMaterial(shading_state);
    setTevColor(0, 15, 15, 15, 10, 0, 0, 1, 0, 0);
    setTevAlpha(0, 7, 7, 7, 5, 0, 0, 1, 0, 0);
    fn_7F63B978(0, 255, 255, 4);
    GXSetChanMatColor(4, engine_flame_color);
    fn_7F63965C(4, 1, 1, 0, 0, 0, 2);
    GXSetAlphaCompare(7, 0, 0, 7, 0);
    GXSetBlendMode(1, 1, 5, 0);
    GXSetZMode(1, 3, 0);
    GXSetZCompLoc(1);
    GXSetNumChans(1);
    GXSetNumTevStages(1);
    GXSetNumTexGens(0);
    GXClearVtxDesc();
    GXSetVtxDesc(9, 1);
    GXSetVtxDesc(11, 1);
    GXSetVtxAttrFmt(0, 9, 1, 4, 0);
    GXSetVtxAttrFmt(0, 11, 1, 5, 0);
    GXSetCullMode(0);
}

// The next of the numbers for flames, 0 to 1.
inline float RS_getFlicker()
{
    float value = engine_flame_flicker[next_flame_flicker];

    next_flame_flicker = (next_flame_flicker + 1) % FLAME_FLICKER_COUNT;
    return value;
}

// The way along the ring at a place of it.
inline void RS_setRingDirection(Vec3 &along, float x, float y, float height)
{
    if (y != 0.0f) {
        along.u.values[1] = -x / (y * height * height);
        along.u.values[2] = 0.0f;
        along.u.values[0] = RS_estimateInverseSqrt(along.u.values[1] * along.u.values[1] + 1.0f);
        along.u.values[1] *= along.u.values[0];
    } else {
        along.u.values[0] = along.u.values[2] = 0.0f;
        along.u.values[1] = 1.0f;
    }
}

inline void RS_dimColor(Color &result, const Color &color, float part)
{
    result.r = (u8)((float)color.r * part);
    result.g = (u8)((float)color.g * part);
    result.b = (u8)((float)color.b * part);
    result.a = (u8)((float)color.a * part);
}

inline void RS_writeFlameVertex(const Vec3 &place, const Color &color, u8 alpha)
{
    RS_writePosition(place.u.values[0], place.u.values[1], place.u.values[2]);
    RS_writeColor(color.r, color.g, color.b, alpha);
}

// Draws a flame of an engine: a ring of triangles that point backwards, with a second ring of smaller ones between them. Length, tips and colors flicker,
// and all start from the same random numbers in each flame. It gets longer when it is seen from behind or from the front.
void RS_engineFlameDraw(Matrix34 matrix, float width, float length, float radius, float flicker, unsigned int sides, const Color colors[4],
                        float alpha, float aspect)
{
    Vec3 place;
    Vec3 tip;
    Vec3 way;
    Vec3 ahead;
    Vec3 along;
    Vec3 outer_0;
    Vec3 outer_1;
    Vec3 outer_2;
    Vec3 inner_0;
    Vec3 inner_1;
    Vec3 inner_2;
    Vec3 away;
    float sines[2];
    float cosines[2];
    Color color_0;
    Color color_1;
    Color color_2;
    unsigned int i;
    float reach;

    away.u.values[0] = matrix[0][3];
    away.u.values[1] = matrix[1][3];
    away.u.values[2] = matrix[2][3];
    if (away.u.values[0] != 0.0f || away.u.values[1] != 0.0f || away.u.values[2] != 0.0f) {
        next_flame_flicker = 0;
        fn_8003EEF8(&away);

        float scale = 1.0f;

        ahead.u.values[0] = matrix[0][2];
        ahead.u.values[1] = matrix[1][2];
        ahead.u.values[2] = matrix[2][2];
        fn_8003EEF8(&ahead);

        float part = (RS_clamp(RS_abs(away.RS_dot(ahead)), 0.7f, 1.0f) - 0.7f) * 1.05f * 3.3333333f;

        length += length * part;
        flicker += flicker * part;
        tip.u.values[0] = 0.0f;
        tip.u.values[1] = 0.0f;
        tip.u.values[2] = length * 1.5f;
        width *= 0.5f;
        GXLoadPosMtxImm(matrix, 0);
        GXSetCurrentMtx(0);
        GXSetClipMode(0);
        GXBegin(144, 0, (u16)(sides * 6));

        int current = 0;

        sines[current] = 0.0f;
        cosines[current] = 1.0f;

        float angle = 0.0f;
        float step = 6.2831855f / sides;

        for (i = 0; i < sides; i++, angle += step) {
            // the sine and cosine of the next place are kept until its turn
            sines[current ^ 1] = fn_8003DD68(&cosines[current ^ 1], angle + step);

            // the outer triangle
            float x = sines[current] * radius * aspect;

            place.u.values[0] = x;

            float y = cosines[current] * radius;

            place.u.values[1] = y;
            place.u.values[2] = 0.0f;
            RS_setRingDirection(along, x, y, aspect);
            way.RS_setDifference(tip, place);
            fn_8003EEF8(&way);

            reach = length + scale * flicker * RS_getFlicker();
            outer_0.RS_setAlong(place, along, width);
            outer_1.RS_setBehind(place, along, width);
            outer_2.RS_setAlong(place, way, reach);
            outer_2.u.values[0] *= scale * (RS_getFlicker() * 0.8f + 0.6f);
            outer_2.u.values[1] *= scale * (RS_getFlicker() * 0.8f + 0.6f);

            // the inner one, halfway to the next place of the ring
            float middle_sine = (sines[current] + sines[current ^ 1]) * 0.5f;
            float middle_cosine = (cosines[current] + cosines[current ^ 1]) * 0.5f;
            float middle_x = middle_sine * radius * aspect;
            float middle_y = middle_cosine * radius;

            place.u.values[0] = middle_x;
            place.u.values[1] = middle_y;
            place.u.values[2] = 0.0f;
            RS_setRingDirection(along, middle_x, middle_y, aspect);
            way.RS_setDifference(tip, place);
            fn_8003EEF8(&way);

            reach = length + scale * flicker * RS_getFlicker();
            inner_0.RS_setAlong(place, along, width);
            inner_1.RS_setBehind(place, along, width);
            inner_2.RS_setAlong(place, way, reach); // not used: it is set again below, for a shorter triangle
            inner_0.RS_scale(0.8f);
            inner_1.RS_scale(0.8f);
            inner_2.RS_setAlong(place, way, reach * 0.7f);
            inner_2.u.values[0] *= scale * (RS_getFlicker() * 0.4f + 0.7f);
            inner_2.u.values[1] *= scale * (RS_getFlicker() * 0.4f + 0.7f);

            RS_dimColor(color_0, colors[2], alpha * (RS_getFlicker() * 0.3f + 0.3f));
            RS_dimColor(color_1, colors[2], alpha * (RS_getFlicker() * 0.3f + 0.3f));
            RS_dimColor(color_2, colors[3], alpha * (RS_getFlicker() * 0.2f + 0.1f));
            RS_writeFlameVertex(inner_0, color_0, (u8)(alpha * 150.0f));
            RS_writeFlameVertex(inner_1, color_1, (u8)(alpha * 150.0f));
            RS_writeFlameVertex(inner_2, color_2, 0);

            RS_dimColor(color_0, colors[0], alpha * (RS_getFlicker() * 0.3f + 0.3f));
            RS_dimColor(color_1, colors[0], alpha * (RS_getFlicker() * 0.3f + 0.3f));
            RS_dimColor(color_2, colors[1], alpha * (RS_getFlicker() * 0.2f + 0.1f));
            RS_writeFlameVertex(outer_0, color_0, (u8)(alpha * 90.0f));
            RS_writeFlameVertex(outer_1, color_1, (u8)(alpha * 90.0f));
            RS_writeFlameVertex(outer_2, color_2, 0);
            current ^= 1;
        }
    }
}

// Updates the flames of a ship's engines for one frame: they burn brightly while it accelerates.
void FXCraftEnginePlasma::RS_updateEngine(float seconds)
{
    FXCraftEngineBase::RS_updateEngine(seconds);

    const EngineFlames *flames = RS_getEngineFlames();

    if ((flags & ENGINE_ON) == 0 || lowest_speed == highest_speed) {
        for (unsigned int i = 0; i < flames->count; i++)
            brightness[i] = 0.0f;
        return;
    }

    float speed = craft->transform.speed;

    if (flags & ENGINE_DARK) {
        for (unsigned int i = 0; i < flames->count; i++)
            brightness[i] = 0.0f;
    } else {
        if (last_speed == 1e37f)
            last_speed = speed;

        float acceleration = RS_min((speed - last_speed) / (highest_speed - lowest_speed) * 50.0f, 1.0f);

        for (unsigned int i = 0; i < flames->count; i++) {
            const EngineFlame *flame = &flames->flames[i];
            float target = acceleration > flame->threshold ? 1.0f : idle_brightness;

            if (target != brightness[i]) {
                if (target > brightness[i])
                    brightness[i] = RS_min(brightness[i] + flame->rise_speed * seconds, target);
                else
                    brightness[i] = RS_clamp(brightness[i] - flame->fall_speed * seconds, target, 1.0f);
            }
        }
    }
    last_speed = speed;
}

// A color of a flame: from low (part = 0) over middle to high (part = 1).
inline void RS_getFlameColor(Color *color, const Color *low, const Color *middle, const Color *high, float part)
{
    if (part <= 0.5f) {
        part *= 2.0f;
        RS_colorBetween(color, low, middle, part);
    } else {
        part = (part - 0.5f) * 2.0f;
        RS_colorBetween(color, middle, high, part);
    }
}

// Draws the glows and the flames of a ship's engines in the current view. The colors of a flame go from those for no brightness over those for half
// of it to those for full brightness. UNUSED.
void FXCraftEnginePlasma::RS_drawEngine()
{
    if (!craft->model_handle)
        return;

    FXCraftEngineBase::RS_drawEngine();

    ViewCamera *camera = current_view->camera;
    const Transform *transform = &craft->transform;
    Sphere sphere;

    RS_modelInstanceGetWorldSphere(transform, craft->model_handle, &sphere);
    if (!RS_viewSeesSphere(camera, sphere.center, sphere.radius * 1.1f))
        return;

    float (*view_matrix)[4] = camera->view_matrix[0];
    const EngineFlames *flames = RS_getEngineFlames();

    for (unsigned int i = 0; i < flames->count; i++) {
        if (brightness[i] > 0.0f) {
            const EngineFlame *flame = &flames->flames[i];
            float scale = brightness[i] * flame->length;
            Matrix34 ship_matrix;
            Matrix34 matrix;
            Vec3 move;
            Color colors[4];

            // BUG: this uses i and not j, so the color of the flame is worked out four times, and the others keep what was in memory before.
            for (unsigned int j = 0; j < 4; j++)
                RS_getFlameColor(&colors[i], &flame->colors[0][i], &flame->colors[1][i], &flame->colors[2][i], brightness[i]);

            RS_engineFlameSetupDraw();

            Mtx43ToMtxScaled(transform, ship_matrix);
            move.RS_setScaled(transform->rotation[2], flame->forward);
            RS_mtxTranslate(ship_matrix, &move);
            for (unsigned int j = 0; j < flame->node_count; j++) {
                RS_modelInstanceGetPartMatrix(matrix, craft->model_handle, ship_matrix, flame->nodes[j]);
                PSMTXConcat(matrix, view_matrix, matrix);
                RS_engineFlameDraw(matrix, flame->width, flame->length * scale, flame->radius, flame->flicker * scale, flame->sides, colors, 1.0f,
                                   flame->height);
            }
        }
    }
}

// Updates the trails that a ship makes in cold air when it flies fast. It makes them only high up, if the level has air that is cold enough there, for some seconds
// at a time; then it has to fly slower first. The damper the air, the more there is to see. Now and then a trail tears off and begins again.
void RS_contrailUpdate(FXCraftContrail &contrail, float frame_time)
{
    if (!current_game || current_game->in_space)
        return;
    if (!contrail.always_shows && RS_objOwnerPlayerIndex(contrail.craft) < 0 && (((OBJcraft *)contrail.craft)->craft_flags & 1) == 0)
        return;

    if (!contrail.settings)
        contrail.settings = contrail.RS_getContrailSettings();

    const ContrailConditions &conditions = current_game->contrails;
    const Transform &transform = contrail.craft->transform;
    float speed = transform.speed;

    if (conditions.shortest_time > conditions.longest_time)
        return;

    float height_part;
    float speed_part;

    if (contrail.forced_time == 0.0f) {
        float height_range = conditions.upper_altitude - conditions.lower_altitude;

        if (height_range <= 0.0f)
            return;
        height_part = RS_clamp((transform.position.u.values[1] - conditions.lower_altitude) / height_range, 0.0f, 1.0f);

        float speed_range = contrail.settings->full_speed - contrail.settings->first_speed;

        if (speed_range > 0.0f)
            speed_part = RS_clamp((speed - contrail.settings->first_speed) / speed_range, 0.0f, 1.0f);
        else
            speed_part = 1.0f;
    } else {
        height_part = 1.0f;
        contrail.last_speed = 0.0f;
        speed = contrail.settings->full_speed;
        speed_part = 1.0f;
        contrail.forced_time -= frame_time;
        if (contrail.forced_time <= 0.0f)
            contrail.forced_time = 0.0f;
    }

    float temperature = (conditions.upper_temperature - conditions.lower_temperature) * height_part + conditions.lower_temperature;
    float humidity = (conditions.upper_humidity - conditions.lower_humidity) * height_part + conditions.lower_humidity;
    float strength = humidity * 0.01f;

    if (contrail.forced_alpha > 0.0f)
        strength = contrail.forced_alpha;

    int is_on = 0;

    if (temperature <= -20.0f)
        is_on = speed >= contrail.settings->full_speed;
    RS_curveStep(&contrail.strength, frame_time);
    strength *= RS_curveGetValue(&contrail.strength);
    if (contrail.time_left < 0.0f) {
        if (is_on && speed > contrail.last_speed)
            contrail.time_left = contrail.forced_time > 0.0f ? contrail.forced_time : RS_randRange(conditions.shortest_time, conditions.longest_time);
        else
            is_on = 0;
    } else if (contrail.time_left > 0.0f) {
        contrail.time_left -= frame_time;
        if (contrail.time_left <= 0.0f) {
            contrail.time_left = 0.0f;
            is_on = 0;
        }
    } else {
        if (speed < contrail.settings->full_speed)
            contrail.time_left = -1.0f;
        is_on = 0;
    }

    if (is_on) {
        if (RS_curveGetEnd(&contrail.strength) != 1.0f)
            RS_curveMoveTo(&contrail.strength, 1.0f, 0.5f, CURVE_LINEAR);
        for (int i = 0; i < contrail.settings->count; i++) {
            contrail.parts[i].time += frame_time;
            if (!contrail.parts[i].id) {
                if (contrail.parts[i].time >= 0.0f) {
                    contrail.parts[i].id = RS_conTrailAdd(32, contrail.craft, contrail.settings->nodes[i], contrail.settings->params);
                    RS_conTrailSetStrength(contrail.parts[i].id, strength);
                }
            } else if (RS_conTrailExists(contrail.parts[i].id)) {
                RS_conTrailSetStrength(contrail.parts[i].id, strength);
                if (contrail.parts[i].time > 2.0f && speed_part < 1.0f) {
                    if (RS_randIntMax(100) < 30) {
                        RS_conTrailStop(contrail.parts[i].id);
                        contrail.parts[i].id = 0;
                        contrail.parts[i].time = -retrace_seconds * 2.0f;
                    } else {
                        contrail.parts[i].time = 0.0f;
                    }
                }
            } else {
                contrail.parts[i].id = 0;
                contrail.parts[i].time = 0.0f;
            }
        }
    } else {
        if (RS_curveGetEnd(&contrail.strength) != 0.0f)
            RS_curveMoveTo(&contrail.strength, 0.0f, 0.5f, CURVE_LINEAR);
        for (int i = 0; i < contrail.settings->count; i++) {
            if (contrail.parts[i].id) {
                if (RS_curveGetValue(&contrail.strength) != 0.0f) {
                    RS_conTrailSetStrength(contrail.parts[i].id, strength);
                } else {
                    RS_conTrailStop(contrail.parts[i].id);
                    contrail.parts[i].id = 0;
                }
            }
        }
        if (contrail.time_left > 0.0f)
            contrail.time_left = 0.0f;
    }
    if (contrail.forced_alpha > 0.0f && contrail.forced_time == 0.0 && strength <= 0.0f)
        contrail.forced_alpha = 0.0f;
    contrail.last_speed = speed;
}

// Moves something one way or the other.
static inline float moveToSide(float value, float distance)
{
    if ((RS_randInt() & 1) == 0)
        return value - distance;
    return value + distance;
}

// The effects for a player's craft that is hit, or that touches something: those of the thing that it has hit. On water it leaves a wake, a little to one side at random.
void RS_craftStartHitEffects(OBJcraft *craft, const Message *message)
{
    if (!message->hit) {
        RS_eventPlayFromHitAtObject(craft, message, "VFX_defaultHitPlayer");
        return;
    }
    switch (message->hit->kind) {
    case HIT_KIND_TILE:
    case HIT_KIND_BUILDING:
    case HIT_KIND_LANDSCAPE:
        RS_eventPlayFromHitAtObject(craft, message, "VFX_defaultHitPlayerWorld");
        break;
    case HIT_KIND_WATER: {
        Matrix34 to_craft;
        Transform place;

        RS_mtxInverseNoScale(to_craft, craft->matrix);
        RS_transformReset(&place);
        PSMTXMultVec(&place.position, to_craft, &message->hit->position);

        place.position.u.values[0] = moveToSide(place.position.u.values[0], RS_randIntRange(1, 8) * 0.1f);
        RS_fxSpawnWaterWake(craft->handle, &place, -1, &fxparam_craft_hit_water_wake);
        break;
    }
    case 0: // an object
        RS_eventPlayFromHitAtObject(craft, message, "VFX_defaultHitPlayer");
        break;
    }
}

// The attribute by which FXCraftEngineBase::RS_updateEngine finds the part of the model that shines while the engines are on. Most ships have no such
// part; OBJaWingHangar::RS_getEngineNodeName is for those in the hangar.
const char *FXCraftEngineBase::RS_getEngineNodeName()
{
    return 0;
}

extern "C" {

// Loads the textures of the glows of engines, glows/glwXWingOut to glows/glwWhite.
void RS_fxEngineGlowsInit()
{
    for (unsigned int i = 0; i < ENGINE_GLOW_TEXTURE_COUNT; i++) {
        TextureFile *file = RS_packagesFindFile(engine_glow_texture_names[i], 0);

        RS_textureInit(&engine_glow_textures[i], file, 1);
    }
}

// Gives the textures of the engine glows back.
void RS_fxEngineGlowsFree()
{
    for (unsigned int i = 0; i < ENGINE_GLOW_TEXTURE_COUNT; i++)
        RS_textureFree(&engine_glow_textures[i]);
}

}

// Makes new random numbers from 0 to 1 for the flicker of engine glows, unless the game stands still.
void RS_engineGlowUpdateFlicker(float seconds)
{
    if (seconds == 0.0f)
        return;

    for (unsigned int i = 0; i < ENGINE_FLICKER_COUNT; i++)
        engine_glow_flicker[i] = (RS_randInt() & 0xffff) / 65535.0f;
}

// Constructors of the effects of a ship's engines.
FXCraftEngineBase::FXCraftEngineBase(R3Object *craft)
{
    this->craft = craft;
    flags = ENGINE_ON;
    light_glows = 0;
    has_glow_node = 0;
    sima_handler = 0;
}

FXCraftEngineBase::~FXCraftEngineBase()
{
    delete[] light_glows;
}

// Turns the glow of a ship's engines on or off. The strengths are not used here.
void FXCraftEngineBase::RS_setEngineState(int is_on, float, float)
{
    switch (is_on) {
    case 1:
        flags |= ENGINE_ON;
        break;
    case 0:
        flags &= ~ENGINE_ON;
        break;
    }
}

// Sets how the engines of a ship look: ENGINE_ON and ENGINE_DARK.
void FXCraftEngineBase::RS_setEngineFlags(int flags)
{
    this->flags = flags;
}

// Makes new random numbers from 0 to 1 for the flicker of engine glows, unless the game stands still.
void RS_engineFlameUpdateFlicker(float seconds)
{
    if (seconds == 0.0f)
        return;

    for (unsigned int i = 0; i < FLAME_FLICKER_COUNT; i++)
        engine_flame_flicker[i] = (RS_randInt() & 0xffff) / 65535.0f;
}

// Constructors of the effects of a ship's engines.
FXCraftEnginePlasma::FXCraftEnginePlasma(R3Object *craft, float new_idle_brightness, float new_lowest_speed, float new_highest_speed) : FXCraftEngineBase(craft)
{
    for (unsigned int i = 0; i < 2; i++)
        brightness[i] = 1.0f;
    idle_brightness = new_idle_brightness;
    lowest_speed = new_lowest_speed;
    last_speed = 1e37f;
    highest_speed = new_highest_speed;
}

FXCraftEnginePlasma::~FXCraftEnginePlasma()
{
}

// Turns the glow of a ship's engines on (1) or off (0), or makes it dark (3) or not (2). UNUSED.
void FXCraftEnginePlasma::RS_setEngineState(int state, float, float)
{
    switch (state) {
    case 1:
        flags |= ENGINE_ON;
        break;
    case 0:
        flags &= ~ENGINE_ON;
        break;
    }
    switch (state) {
    case 2:
        flags &= ~ENGINE_DARK;
        break;
    case 3:
        flags |= ENGINE_DARK;
        break;
    case 4:
        break;
    }
}

// Sets how the engines of a ship look: ENGINE_ON and ENGINE_DARK.
void FXCraftEnginePlasma::RS_setEngineFlags(int flags)
{
    this->flags = flags;
}

FXCraftContrail::FXCraftContrail(R3Object *craft, int always_shows)
{
    this->craft = craft;
    this->always_shows = always_shows;
    settings = 0;
    RS_curveStart(&strength, 0.0f, 0.0f, 0.0f, CURVE_LINEAR, 0);
    time_left = -1.0f;
    last_speed = 0.0f;
    forced_time = 0.0f;
    forced_alpha = 0.0f;
}

// Destructor of the trails behind a ship: each of its four parts ends the con trail that it has.
FXCraftContrail::~FXCraftContrail()
{
}

// Makes a craft leave contrails for so many seconds, whatever it does, or ends that.
void FXCraftContrail::RS_force(int is_forced, float seconds)
{
    forced_time = is_forced ? seconds : 0.0f;
    forced_alpha = is_forced ? 1.0f : 0.0f;
}
