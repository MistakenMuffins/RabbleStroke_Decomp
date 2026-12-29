#include "effects/effect.h"
#include "effects/effect_params.h"
#include "effects/fx.h"
#include "effects/impact.h"
#include "globals.h"
#include "hud/target_computer.h"
#include "models/model.h"
#include "objects/object_table.h"

// A small number stands for one of the LIGHT_PALETTE_... lists.
#define IS_ADDRESS(palette) ((palette)&0xf0000000)

extern "C" {

// Moves the lights that go out after a while with what they are attached to, works out their colors, and lights up what is near them.
void RS_lightEffectsUpdate(float seconds)
{
    if (!light_effects.places)
        return;

    int next;
    for (int place = RS_placeListFirst(light_effects.places); place != NO_INDEX; place = next) {
        RunningLightEffect *effect = &light_effects.lights[place];

        next = RS_placeListNext(light_effects.places, place);

        switch (effect->attachment) {
        case 1: {
            R3Object *object = RS_handleToObject(effect->attached_to);
            if (object) {
                if (effect->is_offset) {
                    Matrix34 matrix;
                    PSMTXMultVec(&effect->position, *Mtx43ToMtxScaled(&object->transform, matrix), &effect->offset);
                } else {
                    effect->position = object->transform.position;
                }
            } else {
                effect->attachment = 0;
                if (effect->is_timed)
                    effect->is_running_out = 1;
            }
            break;
        }
        case 2: {
            PDLSystem *system = PDLManager::RS_getPtrById(effect->attached_to);
            if (system) {
                if (effect->is_offset) {
                    Matrix34 matrix;
                    PSMTXMultVec(&effect->position, *Mtx43ToMtxScaled(&system->transform, matrix), &effect->offset);
                } else {
                    effect->position = system->transform.position;
                }
            } else {
                effect->attachment = 0;
                if (effect->is_timed)
                    effect->is_running_out = 1;
            }
            break;
        }
        }

        if (effect->is_running_out)
            effect->time_left -= seconds;
        if (effect->is_ring)
            effect->color_place += effect->colors_per_second * seconds;
        else
            effect->color_place = 1.0f - effect->time_left / effect->total_time;

        if (effect->time_left < effect->fade_before_end) {
            RS_curveStart(&effect->brightness, RS_curveGetValue(&effect->brightness), 0.0f, effect->total_time - effect->fade_before_end,
                          CURVE_SINE_OUT, 0);
            effect->fade_before_end = 0.0f;
        }
        RS_curveStep(&effect->brightness, seconds);

        if (effect->time_left >= 0.0f) {
            // BUG: it does this a second time, so that the light goes out twice as fast.
            RS_curveStep(&effect->brightness, seconds);
            if (effect->time_left < effect->fade_before_end) {
                RS_curveStart(&effect->brightness, RS_curveGetValue(&effect->brightness), 0.0f, effect->total_time - effect->fade_before_end,
                              CURVE_SINE_OUT, 0);
                effect->fade_before_end = 0.0f;
            }

            if (!effect->colors) {
                if (!effect->num_colors) {
                    effect->color = effect->first_color;
                } else {
                    effect->color_place = RS_remainder(effect->color_place, 1.0f);
                    RS_colourLerp(&effect->color, &effect->first_color, &effect->second_color, effect->color_place);
                }
            } else if (effect->is_ring) {
                effect->color_place = RS_remainder(effect->color_place, effect->num_colors);
                RS_fxColorRowGet(&effect->color, effect->colors, effect->num_colors, 1, effect->color_place);
            } else {
                RS_fxColorRowGet(&effect->color, effect->colors, effect->num_colors, 0, effect->color_place * (effect->num_colors - 1));
            }

            if (effect->mod_colors) {
                Color factor;

                effect->modulation_place = RS_remainder(effect->modulation_speed * seconds + effect->modulation_place, effect->num_mod_colors);
                RS_fxColorRowGet(&factor, effect->mod_colors, effect->num_mod_colors, 1, effect->modulation_place);
                effect->color.r = (unsigned char)((float)effect->color.r * (float)factor.r * (1.0f / 255.0f));
                effect->color.g = (unsigned char)((float)effect->color.g * (float)factor.g * (1.0f / 255.0f));
                effect->color.b = (unsigned char)((float)effect->color.b * (float)factor.b * (1.0f / 255.0f));
            }

            float brightness = RS_curveGetValue(&effect->brightness);
            effect->color.r = (unsigned char)((float)effect->color.r * brightness);
            effect->color.g = (unsigned char)((float)effect->color.g * brightness);
            effect->color.b = (unsigned char)((float)effect->color.b * brightness);
            RS_lightAddPoint(effect->light_set, 0, &effect->color, &effect->position, effect->radius, 255);
        } else {
            RS_placeListGiveBack(light_effects.places, place);
        }
    }
}

// Starts a light that goes out after a while.
void RS_lightEffectStart(const LightEffect *light)
{
    if (!light_effects.places)
        return;

    int place = RS_placeListTake(light_effects.places);
    if (place == NO_INDEX)
        return;

    RunningLightEffect *effect = &light_effects.lights[place];

    effect->light_set = level_light_sets;
    effect->position = *light->position;
    effect->radius = light->radius;
    effect->time_left = effect->total_time = light->total_time;
    effect->fade_before_end = light->fade_before_end;
    RS_curveStart(&effect->brightness, 1.0f, 1.0f, 0.0f, CURVE_LINEAR, 0);

    effect->color_place = 0.0f;
    effect->colors_per_second = light->colors_per_second;
    if (effect->colors_per_second >= 0.0f) {
        effect->is_ring = 1;
        effect->is_timed = light->is_timed;
        effect->is_running_out = !effect->is_timed;
    } else {
        effect->is_ring = 0;
        effect->is_timed = 0;
        effect->is_running_out = 1;
    }

    if (!IS_ADDRESS(light->palette)) {
        switch (light->palette - 1) {
        case 0:
            effect->colors = red_yellow_light_palette;
            effect->num_colors = LIGHT_PALETTE_COLOR_COUNT;
            break;
        case 1:
            effect->colors = white_to_black_light_palette;
            effect->num_colors = LIGHT_PALETTE_COLOR_COUNT;
            break;
        case 2:
            effect->colors = fire_light_palette;
            effect->num_colors = LIGHT_PALETTE_COLOR_COUNT;
            break;
        }
    } else if (light->num_colors) {
        effect->colors = (const Color *)light->palette;
        effect->num_colors = light->num_colors;
    } else {
        effect->colors = 0;
        effect->first_color = *(const Color *)light->palette;
        effect->num_colors = light->second_color ? 1 : 0;
        if (effect->num_colors)
            effect->second_color = *light->second_color;
    }

    effect->mod_colors = (const Color *)light->mod_palette;
    if (effect->mod_colors) {
        if (!IS_ADDRESS(light->mod_palette)) {
            switch (light->mod_palette - 1) {
            case 0:
                effect->mod_colors = strong_flicker_palette;
                effect->num_mod_colors = LIGHT_PALETTE_COLOR_COUNT;
                break;
            case 1:
                effect->mod_colors = weak_flicker_palette;
                effect->num_mod_colors = LIGHT_PALETTE_COLOR_COUNT;
                break;
            }
        } else {
            effect->num_mod_colors = light->num_mod_colors;
        }
        effect->modulation_speed = light->modulation_speed;
        effect->modulation_place = light->modulation_start;
    }

    effect->attached_to = light->attached_to;
    effect->is_offset = light->is_offset;
    effect->attachment = light->attachment;
    if (effect->attachment && effect->is_offset) {
        switch (effect->attachment) {
        case 1: {
            R3Object *object = RS_handleToObject(effect->attached_to);
            if (object) {
                Matrix34 inverse;
                Matrix34 matrix;
                Mtx43ToMtxScaled(&object->transform, matrix);
                RS_mtxInverse(inverse, matrix);
                PSMTXMultVec(&effect->offset, inverse, &effect->position);
            } else {
                effect->attachment = 0;
                if (effect->is_timed)
                    effect->is_running_out = 1;
            }
            break;
        }
        case 2: {
            PDLSystem *system = PDLManager::RS_getPtrById(effect->attached_to);
            if (system) {
                Matrix34 inverse;
                Matrix34 matrix;
                Mtx43ToMtxScaled(&system->transform, matrix);
                RS_mtxInverse(inverse, matrix);
                PSMTXMultVec(&effect->offset, inverse, &effect->position);
            } else {
                effect->attachment = 0;
                if (effect->is_timed)
                    effect->is_running_out = 1;
            }
            break;
        }
        }
    }
}

// Makes the light of an explosion at an object, at a place, or where something was hit.
void RS_fxSpawnExploLight(R3Object *object, const EffectPlace *place, const FXPARAM_ExploLight *params)
{
    LightEffect light;
    Vec3 position;

    if (object)
        position = object->transform.position;
    else if (place->transform)
        position = place->transform->position;
    else if (place->message && place->message->hit)
        position = place->message->hit->position;

    light.RS_setPlace(&position, params->radius);
    light.RS_setTime(RS_randRange(params->totalTimeMin, params->totalTimeMax), RS_randRange(params->fadeBeforeEndMin, params->fadeBeforeEndMax));

    switch (params->defaultPalette) {
    default:
        if (params->numColors == 2)
            light.RS_setTwoColors(&params->colors[0], &params->colors[1]);
        else if (params->numColors >= 3 && params->numColors <= 16)
            light.RS_setColorList(params->colors, params->numColors);
        else
            light.RS_setTwoColors(&params->colors[0], 0);
        break;
    case 1:
        light.RS_setPalette(1);
        break;
    case 2:
        light.RS_setPalette(2);
        break;
    case 3:
        light.RS_setPalette(3);
        break;
    }

    switch (params->defaultModPalette) {
    case 1:
        light.RS_setModulation(1, params->modulationSpeed, 0.0f);
        break;
    case 2:
        light.RS_setModulation(2, params->modulationSpeed, 0.0f);
        break;
    }
    RS_lightEffectStart(&light);
}

// Makes room for so many light effects at the start of a level.
void RS_fxLightEffectsInit(int count)
{
    RS_memClear(&light_effects, sizeof(light_effects));

    if (count) {
        light_effects.places = RS_placeListCreate(count);
        light_effects.lights = (RunningLightEffect *)RS_memAlloc(count * sizeof(RunningLightEffect), 0);
    }
}

// Frees the room for light effects at the end of a level.
void RS_fxLightEffectsFree()
{
    RS_memFree(light_effects.lights);
    RS_placeListDestroy(light_effects.places);
    RS_memClear(&light_effects, sizeof(light_effects));
}

}
