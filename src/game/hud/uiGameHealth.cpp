#include "graphics/view.h"
#include "graphics/viewport.h"
#include "hud/hud.h"
#include "math/vector.h"
#include "math_asm.h"
#include "models/model.h"
#include "objects/object.h"
#include "objects/object_table.h"
#include "player/player.h"
#include "shading/tev.h"

// Whether there are health displays: RS_healthDisplaysInit makes them.
HealthDisplaySwitch health_display_switch;

// The displays and their pictures.
HealthDisplayData health_display_data;

// Makes the health displays of all players and loads their pictures.
void RS_healthDisplaysInit(HealthDisplaySwitch *displays)
{
    health_display_data.outer.RS_init("sLfOuter", 1);
    health_display_data.inner.RS_init("sLfInner", 1);
    RS_imageSetAlphaTexture(&health_display_data.inner, "sLfCCycleA");
    health_display_data.cycle.RS_init("sLfCCycle", 1);
    health_display_data.cycle.RS_addFlag(IMAGE_ADDITIVE);
    health_display_data.numbers.RS_init("sLfNumbers", 1);
    health_display_data.boost.RS_init("sLfBoost", 1);
    RS_imageSetAlphaTexture(&health_display_data.boost, "sLfBoostA");
    for (unsigned int i = 0; i < game_hud.player_count; i++) {
        HealthDisplay *display = health_display_data.displays[i] = new HealthDisplay;

        for (unsigned int j = 0; j < HEALTH_HIT_COUNT; j++)
            display->hit_times[j] = 0.0f;
        display->health = 1.0f;
        display->shown_health = 0.0f;
        display->boost = display->shown_boost = 0.0f;
        display->boost_flash = 0.0f;
        display->blink = 0.0f;
        display->flash_time = 0.0f;
        display->model_scale = 1.0f;
        display->number_time = 0.0f;
        display->number = 0;
        display->model = 0;
        display->kind = 0;
        display->last_forward.RS_set(0.0f, 0.0f, -1.0f);
        display->last_direction.RS_set(0.0f, 1.0f, 0.0f);
        display->rotation.RS_set(0.0f, 0.0f, 0.0f);
        display->glow.RS_setLight(1.7f, 0, health_model_color, 70, 140);
        display->health_palette = RS_imageCopyPalette(&health_display_data.inner);
        display->boost_palette = RS_imageCopyPalette(&health_display_data.boost);
    }
    RS_transformReset(&health_display_data.identity);
    displays->is_on = 1;
}

// Updates the health displays of all players: the bars, their colors, and how the small model of the ship turns.
void RS_healthDisplaysUpdate(HealthDisplaySwitch *health_displays, float seconds)
{
    for (int i = 0; i < game_hud.player_count; i++) {
        HealthDisplay *display = health_display_data.displays[i];

        float value;
        int count;

        RS_hudGlowUpdate(&display->glow, seconds);

        value = display->health - display->shown_health;
        if (value != 0.0f) {
            float change;

            if (value <= seconds) {
                change = value;
                if (change < -seconds)
                    change = -seconds;
            } else {
                change = seconds;
            }
            display->shown_health += change;

            Color from;
            Color to;

            RS_healthDisplayMixColor(&from, display->shown_health, health_bar_values, health_first_bar_colors, HEALTH_COLOR_COUNT);
            RS_healthDisplayMixColor(&to, display->shown_health, health_bar_values, health_last_bar_colors, HEALTH_COLOR_COUNT);

            count = (int)(display->shown_health * HEALTH_BAR_COUNT);

            if (count > HEALTH_BAR_COUNT)
                count = HEALTH_BAR_COUNT;
            // The first color of the palette is not that of a bar.
            RS_healthDisplayColorBars(&display->health_palette->colors[1], &from, &to, count, HEALTH_BAR_COUNT - count, 1);
        }

        if (display->shown_boost - display->boost > 0.5f && display->boost_flash <= 0.0f)
            display->boost_flash = 1.0f;
        if (display->boost > display->shown_boost)
            display->shown_boost = RS_min(display->shown_boost + seconds, display->boost);
        else if (display->boost < display->shown_boost)
            display->shown_boost = RS_clamp(display->shown_boost - seconds * 2.0f, display->boost, 1.0f);

        if (display->boost_flash > 0.0f) {
            display->boost_flash -= seconds * 4.0f;
            if (display->boost_flash < 0.0f)
                display->boost_flash = 0.0f;
        }

        display->model_scale = 1.0f;
        if (display->model && display->health < 0.2f && display->health > 0.0f) {
            display->blink = RS_remainder(display->blink + seconds * 2.0f, 1.0f);
            value = (sinf(display->blink * 3.1415927f * 2.0f) + 1.0f) * 0.5f;
            display->model_color.a = health_model_color.a;
            display->model_color.r = health_model_color.r + (int)((health_blink_color.r - health_model_color.r) * value);
            display->model_color.g = health_model_color.g + (int)((health_blink_color.g - health_model_color.g) * value);
            display->model_color.b = health_model_color.b + (int)((health_blink_color.b - health_model_color.b) * value);
        } else if (display->flash_time > 0.0f) {
            // It takes one and a half seconds, and the color changes three times.
            display->flash_time = RS_max(display->flash_time - seconds * 0.66f, 0.0f);
            value = RS_clamp((RS_cos(display->flash_time * 18.849556f) + 1.0f) * 0.5f, 0.0f, 1.0f);
            RS_colorLerp(&display->model_color, &health_model_color, &health_flash_color, value);
            display->model_scale = (1.0f - value) * 0.05f + 1.0f;
        } else {
            display->model_color = health_model_color;
        }

        count = 0;
        for (int j = 0; j < HEALTH_HIT_COUNT; j++) {
            if (display->hit_times[j] != 0.0f) {
                display->hit_times[j] -= seconds * 2.0f;
                if (display->hit_times[j] <= 0.0f)
                    display->hit_times[j] = 0.0f;
                else
                    count++;
            }
        }
        if (count > 0)
            RS_healthDisplayColorHits(health_display_data.cycle.RS_getColors(), display->hit_times, display->hit_places);

        if (display->number_time > 0.0f)
            display->number_time -= seconds;

        if (display->model && display->kind >= 0) {
            Transform *transform = player_manager->RS_getPlayer(i)->RS_getTransform();
            Vec3 forward;
            Vec3 cross;

            // To the side: the small model turns and leans
            RS_vec3RemoveAxis(&forward, &transform->rotation[2], &health_display_data.identity.rotation[1]);
            RS_vec3Normalize(&forward);

            float turn = (1.0f - forward.RS_dot(display->last_forward)) * 1000.0f;

            if (turn > 0.0f) {
                if (turn > 0.2f)
                    turn = 0.2f;
                RS_vec3Cross(&cross, &forward, &display->last_forward);
                if (cross.RS_dot(health_display_data.identity.rotation[1]) < 0.0f)
                    turn = -turn;
            } else {
                turn = 0.0f;
            }
            display->rotation.u.values[1] += (turn * health_models[display->kind].tilt.u.values[1] - display->rotation.u.values[1]) * 0.025f;
            display->rotation.u.values[2] += (turn * health_models[display->kind].tilt.u.values[2] - display->rotation.u.values[2]) * 0.025f;
            display->last_forward = forward;

            // Up and down
            RS_vec3RemoveAxis(&forward, &display->last_direction, &transform->rotation[0]);
            RS_vec3Normalize(&forward);

            float climb = (1.0f - forward.RS_dot(transform->rotation[2])) * 1000.0f;

            if (climb > 0.0f) {
                if (climb > 0.2f)
                    climb = 0.2f;
                RS_vec3Cross(&cross, &forward, &display->last_forward);
                if (!(cross.RS_dot(health_display_data.identity.rotation[1]) < 0.0f))
                    climb = -climb;
            } else {
                climb = 0.0f;
            }

            if (climb < 0.0f) {
                climb -= turn;
                if (climb > 0.0f)
                    climb = 0.0f;
            } else {
                climb -= turn;
                if (climb < 0.0f)
                    climb = 0.0f;
            }
            display->rotation.u.values[0] += (climb * health_models[display->kind].tilt.u.values[0] - display->rotation.u.values[0]) * 0.025f;
            display->last_direction = transform->rotation[2];
        }
    }
}

// Draws the health displays of all players that are not drawn in their cockpit.
void RS_healthDisplaysDraw(HealthDisplaySwitch *displays)
{
    int first = game_hud.RS_getFirstPlace();

    if (!displays->is_on)
        return;
    for (int i = 0; i < game_hud.player_count; i++) {
        float opacity = game_hud.RS_getOpacity(i);
        HealthDisplay *display = health_display_data.displays[i];

        if (opacity > 0.0f && !game_hud.RS_isOnPanels(i)) {
            RS_hudSetPlace(&health_display_places[first + i]);
            if (RS_hudGlowIsEmpty(&display->glow)) {
                RS_hudGlowBegin(&display->glow, 1);
                health_display_data.outer.RS_setBrightness(IMAGE_FOUR_TIMES_AS_BRIGHT);
                RS_hudElementDraw(&health_display_data.outer, &health_image_offsets[HEALTH_PLACE_OUTER], 0, 1.0f, 0);
                health_display_data.inner.RS_setPalette(display->health_palette);
                RS_hudElementDraw(&health_display_data.inner, &health_image_offsets[HEALTH_PLACE_INNER], 0, 1.0f, 0);
                RS_hudGlowEnd(&display->glow, 1);
            }
            RS_hudGlowDraw(&display->glow);
            RS_healthDisplaysDrawPlayer(displays, i, opacity);
        }
    }
}

// Draws a player's health display: the bars of the speedup, those of the health and the ring around them, a small model of the ship that turns
// as the ship does, the hits, and for some time a number.
void RS_healthDisplaysDrawPlayer(HealthDisplaySwitch *displays, int player, float opacity)
{
    int first = game_hud.RS_getFirstPlace();
    HealthDisplay *display = health_display_data.displays[player];
    float projection[4][4];
    Matrix34 matrix;
    float number_opacity;

    // The number fades in and out within half a second
    if (display->number_time <= 0.0f)
        number_opacity = 0.0f;
    else if (display->number_time > 9.5f)
        number_opacity = (10.0f - display->number_time) * 2.0f;
    else if (display->number_time < 0.5f)
        number_opacity = display->number_time * 2.0f;
    else
        number_opacity = 1.0f;

    RS_hudSetPlace(&health_display_places[first + player]);
    if (display->shown_boost > 0.0f) {
        HudPlace place;

        place.x = health_display_places[first + player].x + health_image_offsets[HEALTH_PLACE_BOOST_PLACE].x * health_display_places[first
            + player].scale_x;
        place.y = health_display_places[first + player].y + health_image_offsets[HEALTH_PLACE_BOOST_PLACE].y * health_display_places[first
            + player].scale_y;
        place.scale_x = place.scale_y = display->shown_boost;
        RS_hudSetPlace(&place);

        float boost_opacity;

        health_display_data.boost.RS_setPalette(display->boost_palette);
        boost_opacity = display->shown_boost * 192.0f / 255.0f;
        RS_hudElementDraw(&health_display_data.boost, &health_image_offsets[HEALTH_PLACE_BOOST], &health_boost_color,
            opacity * boost_opacity, 0);
        if (display->boost_flash > 0.0f) {
            float flash;

            health_display_data.boost.RS_addFlag(IMAGE_ADDITIVE | IMAGE_ONLY_SHAPE);
            flash = (1.0f - RS_cos(display->boost_flash * 3.1415927f)) * 0.125f;
            RS_hudElementDraw(&health_display_data.boost, &health_image_offsets[HEALTH_PLACE_BOOST], 0, opacity * flash, 0);
            health_display_data.boost.RS_clearFlag(IMAGE_ADDITIVE | IMAGE_ONLY_SHAPE);
        }
        RS_hudSetPlace(&health_display_places[first + player]);
    }

    health_display_data.outer.RS_setBrightness(0);
    health_display_data.inner.RS_setPalette(display->health_palette);
    RS_hudElementDraw(&health_display_data.inner, &health_image_offsets[HEALTH_PLACE_INNER], 0, opacity * 192.0f / 255.0f, 0);
    RS_hudElementDraw(&health_display_data.outer, &health_image_offsets[HEALTH_PLACE_OUTER], 0, opacity, 0);

    if (display->model && display->kind >= 0) {
        RS_shadingResetMaterial(shading_state);
        RS_modelInstanceSetColor(display->model, display->model_color.r, display->model_color.g, display->model_color.b,
            (unsigned char)(opacity * 255.0f));
        if (RS_hudGetPanel()) { // in the middle of the panel, whose y axis goes down
            float size = display->model_scale * 0.3f;
            float scale = health_models[display->kind].scale * size;

            RS_mtxFromScaleFactors(matrix, scale, -scale, scale);
            RS_mtxRotY(matrix, -display->rotation.u.values[1]);
            RS_mtxRotX(matrix, display->rotation.u.values[0]);
            RS_mtxRotZ(matrix, display->rotation.u.values[2]);
            fn_8003ED90(matrix, 0.5f, 0.5f, 0.0f);
            PSMTXConcat(matrix, *RS_hudGetPanel(), matrix);
            RS_depthStateSetCompare(LINES_ALWAYS);
            RS_modelInstanceDrawWireframe(display->model, matrix, 6, 1, 0);
            RS_depthStateSetCompare(LINES_IN_FRONT);
        } else { // the projection moves it to its place on the screen
            Viewport *viewport = RS_screenGet()->viewport;

            RS_makePerspective(projection, 100.0f, 1.3333334f, 1.0f, 100000.0f);
            projection[0][2] -= health_models[display->kind].x - health_model_places[first + player].x;
            projection[1][2] -= health_models[display->kind].y - health_model_places[first + player].y;
            RS_viewportPushProjection(viewport, projection, 0, 1);
            RS_mtxFromScale(matrix, health_models[display->kind].scale * health_model_places[first + player].scale_x * display->model_scale);
            RS_mtxRotY(matrix, display->rotation.u.values[1]);
            RS_mtxRotX(matrix, display->rotation.u.values[0]);
            RS_mtxRotZ(matrix, display->rotation.u.values[2]);
            fn_8003ED90(matrix, 0.0f, 0.0f, health_models[display->kind].z);
            RS_depthStateSetCompare(LINES_ALWAYS);
            RS_modelInstanceDrawWireframe(display->model, matrix, 6, 1, 0);
            RS_depthStateSetCompare(LINES_IN_FRONT);
            RS_viewportPopProjection(viewport, 1);
        }
    }

    for (int i = 0; i < HEALTH_HIT_COUNT; i++) {
        if (display->hit_times[i] > 0.0f) {
            RS_hudElementDraw(&health_display_data.cycle, &health_image_offsets[HEALTH_PLACE_INNER], 0, opacity, 0);
            break;
        }
    }

    if (display->number_time > 0.0f) {
        int number = display->number + 1;

        if (number < 100) {
            if (number >= 10) {
                health_display_data.numbers.RS_setScale(0.65f);
                health_display_data.numbers.RS_setPart(RS_getDigitX(number / 10), 0, DIGIT_WIDTH, 0);
                RS_hudElementDraw(&health_display_data.numbers, &health_image_offsets[HEALTH_PLACE_FIRST_DIGIT], &health_number_color,
                    number_opacity * opacity, 0);
                health_display_data.numbers.RS_setScale(0.65f);
                health_display_data.numbers.RS_setPart(RS_getDigitX(number), 0, DIGIT_WIDTH, 0);
                RS_hudElementDraw(&health_display_data.numbers, &health_image_offsets[HEALTH_PLACE_SECOND_DIGIT], &health_number_color,
                    number_opacity * opacity, 0);
            } else {
                health_display_data.numbers.RS_setScale(0.65f);
                health_display_data.numbers.RS_setPart(RS_getDigitX(number), 0, DIGIT_WIDTH, 0);
                RS_hudElementDraw(&health_display_data.numbers, &health_image_offsets[HEALTH_PLACE_ONE_DIGIT], &health_number_color,
                    number_opacity * opacity, 0);
            }
        }
    }
}

// Shows a hit on a health display: a light on the side that it came from, and the model turns around once.
void RS_healthDisplayShowHit(HealthDisplaySwitch *displays, int player, const Transform *transform, const Message *message)
{
    HealthDisplay *display = health_display_data.displays[player];

    if (displays->is_on && message->hit) {
        Vec3 direction;
        const Vec3 *place;
        R3Object *sender;

        if (message->sender_handle != NO_HANDLE && (sender = RS_handleToObject(message->sender_handle)))
            place = &sender->transform.position;
        else
            place = &message->hit->position;
        direction.RS_setDifference(transform->position, *place);
        RS_vec3RemoveAxis(&direction, &direction, &transform->rotation[1]);

        float value = RS_vec3Length(&direction); // first the length, then the place on the ring: 0 to 2 on the one side of the ship, 2 to 4 on the other one

        if (value <= 0.0f)
            direction = transform->rotation[2];
        else
            direction.RS_scale(1.0f / value);

        value = direction.RS_dot(transform->rotation[2]) + 1.0f;

        if (direction.RS_dot(transform->rotation[0]) < 0.0f)
            value += 2.0f;
        if (value >= 0.0f) {
            if (value > 4.0f)
                value = 4.0f;
        } else {
            value = 0.0f;
        }

        for (int i = 0; i < HEALTH_HIT_COUNT; i++) {
            if (display->hit_times[i] == 0.0f) {
                display->hit_times[i] = 1.0f;
                display->hit_places[i] = value * (255.0f / 4.0f);
                break;
            }
        }
        if (value - 1.0f < 2.0f) {
            display->rotation.u.values[2] += 360.0f;
            display->rotation.u.values[1] += 360.0f;
        } else {
            display->rotation.u.values[2] -= 360.0f;
            display->rotation.u.values[1] -= 360.0f;
        }
    }
}

static inline void RS_mixColors(Color *result, const Color *from, const Color *to, float part)
{
    result->r = from->r + (unsigned char)((to->r - from->r) * part + 0.5f);
    result->g = from->g + (unsigned char)((to->g - from->g) * part + 0.5f);
    result->b = from->b + (unsigned char)((to->b - from->b) * part + 0.5f);
    result->a = from->a + (unsigned char)((to->a - from->a) * part + 0.5f);
}

// Mixes the color for a value from a list of values, the highest first, and a color for each of them. The value may not be lower than the last one of
// the list.
void RS_healthDisplayMixColor(Color *result, float value, const float *values, const Color *colors, int count)
{
    int i = 0;

    while (i < count - 1 && values[i + 1] > value)
        i++;

    float part = value - values[i + 1];

    if (part > values[i])
        part = 0.0f;
    else if (part < 0.0f)
        part = 1.0f;
    else
        part = 1.0f - part / (values[i] - values[i + 1]);

    RS_mixColors(result, &colors[i], &colors[i + 1], part);
}

// Colors the palette of a health display's ring for its hits: around the place of each hit there is a light, which gets
// weaker to both sides. The first color of the palette is not part of the ring and stays transparent.
void RS_healthDisplayColorHits(unsigned short *colors, const float *hit_times, const float *hit_places)
{
    unsigned char lights[(HIT_LIGHT_COUNT + 1) * 3]; // red, green and blue of each color of the ring
    int i;

    RS_memSet(lights, 0, sizeof(lights));
    for (i = 0; i < HEALTH_HIT_COUNT; i++, hit_times++, hit_places++) {
        if (*hit_times != 0.0f) {
            Color color;

            RS_healthDisplayMixColor(&color, *hit_times, hit_light_times, hit_light_colors, 3);

            // How far it reaches to both sides: first more and more, then it shrinks to nothing.
            int width = (int)(sinf((1.0f - *hit_times) * 2.3561945f + 0.7853982f) * 32.0f);
            // BUG: the ring has HIT_LIGHT_COUNT colors, as the loops below use it, but the last of them is taken for the first one here.
            int place = (int)*hit_places % (HIT_LIGHT_COUNT - 1);
            int strength;

            // To the one side from the place of the hit, then to the other one:
            for (strength = width; strength > 0; strength--) {
                int value;

                value = lights[place * 3] + color.r * strength / width;
                if (value > 255)
                    value = 255;
                lights[place * 3] = value;
                value = lights[place * 3 + 1] + color.g * strength / width;
                if (value > 255)
                    value = 255;
                lights[place * 3 + 1] = value;
                value = lights[place * 3 + 2] + color.b * strength / width;
                if (value > 255)
                    value = 255;
                lights[place * 3 + 2] = value;
                place = (place + HIT_LIGHT_COUNT - 1) % HIT_LIGHT_COUNT;
            }
            place = ((int)*hit_places + 1) % (HIT_LIGHT_COUNT - 1);
            for (strength = width - 1; strength > 0; strength--) {
                int value;

                value = lights[place * 3] + color.r * strength / width;
                if (value > 255)
                    value = 255;
                lights[place * 3] = value;
                value = lights[place * 3 + 1] + color.g * strength / width;
                if (value > 255)
                    value = 255;
                lights[place * 3 + 1] = value;
                value = lights[place * 3 + 2] + color.b * strength / width;
                if (value > 255)
                    value = 255;
                lights[place * 3 + 2] = value;
                place = (place + 1) % HIT_LIGHT_COUNT;
            }
        }
    }

    *colors++ = 0;
    // 5 bits each for red, green and blue, and the highest bit: the color is opaque.
    for (i = 0; i < HIT_LIGHT_COUNT; i++)
        colors[i] = 0x8000 | lights[i * 3] >> 3 << 10 | lights[i * 3 + 1] >> 3 << 5 | lights[i * 3 + 2] >> 3;
}

// Colors the bars of the health: the first count ones from one color to another, and clears the others. is_backwards: the first one is the last color
// of all.
void RS_healthDisplayColorBars(unsigned short *colors, const Color *from, const Color *to, int count, int empty_count, int is_backwards)
{
    int place = is_backwards ? count + empty_count - 1 : 0;

    if (count > 0) {
        float step = 1.0f / count;
        float r = to->r - from->r;
        float g = to->g - from->g;
        float b = to->b - from->b;
        float part = 0.0f;

        for (int i = 0; i < count; i++) {
            colors[place] = 0x8000 | (from->r + (int)(r * part)) >> 3 << 10 | (from->g + (int)(g * part)) >> 3 << 5 | from->b + (int)(b * part) >> 3;
            if (is_backwards)
                place--;
            else
                place++;
            part += step;
        }
    }
    for (int i = 0; i < empty_count; i++) {
        colors[place] = 0;
        if (is_backwards)
            place--;
        else
            place++;
    }
}

// Constructor of the pictures of the health displays.
HealthDisplayData::HealthDisplayData()
{
}

// Removes the health displays of all players and their pictures.
void RS_healthDisplaysFree(HealthDisplaySwitch *displays)
{
    for (unsigned int i = 0; i < game_hud.player_count; i++) {
        delete health_display_data.displays[i]->health_palette;
        delete health_display_data.displays[i]->boost_palette;
        delete health_display_data.displays[i];
    }
    RS_imageFree(&health_display_data.outer);
    RS_imageFree(&health_display_data.inner);
    RS_imageFree(&health_display_data.cycle);
    RS_imageFree(&health_display_data.numbers);
    RS_imageFree(&health_display_data.boost);
    displays->is_on = 0;
}

// Draws a player's health on its panel in the cockpit.
void RS_healthDisplaysDrawOnPanel(HealthDisplaySwitch *displays, int player, Matrix34 panel)
{
    HealthDisplay *display = health_display_data.displays[player];
    int first = game_hud.RS_getFirstPlace();

    RS_shadingResetMaterial(shading_state);
    RS_hudSetPanel(panel, &health_display_places[first + player], 0.015625f, &health_models[display->kind].panel_scale,
                   &health_models[display->kind].panel_offset);
    RS_healthDisplaysDrawPlayer(displays, player, 1.0f);
    RS_hudSetPanel(0, 0, 1.0f, 0, 0);
}

// Shows a player's lives at his health display for ten seconds, and lets him give the order "weapon" again.
void RS_healthDisplayShowLives(HealthDisplaySwitch *displays, int player, int number)
{
    if (displays->is_on) {
        health_display_data.displays[player]->number_time = 10.0f;
        health_display_data.displays[player]->number = number;
        RS_commandCrossesRefillWeapon(&command_cross_switch, player);
    }
}

// Makes the model of a player's health display flash for one and a half seconds.
void RS_healthDisplayFlash(HealthDisplaySwitch *health_displays, int player)
{
    if (health_displays->is_on)
        health_display_data.displays[player]->flash_time = 1.0f;
}

// Sets the health that a player's health display shows, and how far the speedup of his craft is charged. health: 1 is all of it; anything above that
// is shown as 1.5.
void RS_healthDisplaySetHealth(HealthDisplaySwitch *displays, int player, float health, const Transform *)
{
    if (displays->is_on) {
        HealthDisplay *display = health_display_data.displays[player];

        if (health <= 1.0f) {
            if (health < 0.0f)
                health = 0.0f;
            display->health = health;
        } else {
            display->health = 1.5f;
        }

        PLAYERcraft *craft = player_manager->RS_getCraft(player);

        if (craft)
            health_display_data.displays[player]->boost = craft->RS_getSpeedupCharge();
    }
}

// Removes the small model of a player's health display, when he leaves his craft.
void RS_healthDisplayRemoveModel(HealthDisplaySwitch *displays, int player)
{
    HealthDisplay *display = health_display_data.displays[player];

    if (displays->is_on && display->model) {
        RS_frameQueueWaitForLastPicture();
        RS_modelInstanceRemove(display->model);
        display->model = 0;
    }
}

// Gives a player's health display the small model of his craft, and finds how it is drawn. The last one of health_models is for all craft that are not
// in the list.
void RS_healthDisplaySetModel(HealthDisplaySwitch *displays, int player)
{
    if (displays->is_on) {
        HealthDisplay *display = health_display_data.displays[player];
        int type = player_manager->RS_getPlayer(player)->type;

        display->model = player_manager->tables.RS_makeWireModel(player);

        int i = 0;

        while (health_models[i].player_type != PLAYER::PLAYER_TYPE_COUNT && health_models[i].player_type != type)
            i++;
        display->kind = i;
    }
}
