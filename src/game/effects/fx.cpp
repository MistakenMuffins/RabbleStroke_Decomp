#include "data/registry.h"
#include "effects/blast_waves.h"
#include "effects/blinking_lights.h"
#include "effects/con_trail.h"
#include "effects/effect.h"
#include "effects/engine_glow.h"
#include "effects/fx.h"
#include "effects/fx_events.h"
#include "effects/fx_systems.h"
#include "effects/impact.h"
#include "effects/ion_sparks.h"
#include "effects/laser_blast.h"
#include "effects/light_glow.h"
#include "effects/marks.h"
#include "effects/rain.h"
#include "effects/shockwaves.h"
#include "effects/sun_glare.h"
#include "effects/vfx_color.h"
#include "globals.h"
#include "graphics/rendering.h"
#include "levels/level.h"
#include "main/main_loop.h"
#include "math_asm.h"
#include "objects/object_table.h"
#include "particles/pdl_manager.h"
#include "physics/physics.h"
#include "player/player.h"
#include "stdlib.h"
#include "weapons/laser.h"

// Reads the colors of a level's effects from its registry, from vfxColors/<time of day>/<effect> where the level has times of the day and that is there,
// else from vfxColors/<effect>.
void RS_vfxColorLoadParams()
{
    char path[256];

    if (!level_registry)
        return;
    RS_memClear(vfx_colors, sizeof(vfx_colors));

    // Without colors of their own, the dust and the dust below craft look like the dirt of the level.
    if (current_game->has_dirt_color) {
        vfx_colors[VFX_COLOR_SURFACEDUST].enable = 1;
        vfx_colors[VFX_COLOR_SURFACEDUST].color = current_game->dirt_color;
    }
    vfx_colors[VFX_COLOR_CRAFTDUST_LAND] = vfx_colors[VFX_COLOR_SURFACEDUST];

    for (int i = 0; i < VFX_COLOR_COUNT; i++) {
        int is_general = 0;
        RegistryKey *key;

        if (vfx_level.time_count > 1)
            sprintf(path, "vfxColors/%s/%s", vfx_time_names[vfx_level.time], vfx_color_names[i]);
        else
            sprintf(path, "vfxColors/%s", vfx_color_names[i]);
    retry:
        key = RS_regFind(level_registry, path);
        if (!key) {
            if (is_general)
                continue;
            is_general = 1;
            sprintf(path, "vfxColors/%s", vfx_color_names[i]);
            goto retry;
        }
        RS_regGetColor(key, "color", &vfx_colors[i].color);
        RS_regGetBool(key, "enable", &vfx_colors[i].enable);
        RS_regGetBool(key, "passthrough", &vfx_colors[i].passthrough);
        RS_regGetBool(key, "ignores scattering", &vfx_colors[i].ignores_scattering);
        RS_regGetBool(key, "use hmap if available", &vfx_colors[i].use_hmap_if_available);
        RS_regGetBool(key, "random alpha", &vfx_colors[i].random_alpha);
        RS_regGetU8(key, "alpha min", &vfx_colors[i].alpha_min);
        RS_regGetU8(key, "alpha max", &vfx_colors[i].alpha_max);
        RS_regGetBool(key, "random hmap color", &vfx_colors[i].random_hmap_color);
        RS_regGetBool(key, "randomize color if no hmap", &vfx_colors[i].randomize_color_if_no_hmap);
        RS_regGetFloat(key, "rnd hue scale", &vfx_colors[i].rnd_hue_scale);
        RS_regGetFloat(key, "min sat scale", &vfx_colors[i].min_sat_scale);
        RS_regGetFloat(key, "max sat scale", &vfx_colors[i].max_sat_scale);
        RS_regGetFloat(key, "min bri scale", &vfx_colors[i].min_bri_scale);
        RS_regGetFloat(key, "max bri scale", &vfx_colors[i].max_bri_scale);
        RS_regGetFloat(key, "hmap min scale", &vfx_colors[i].hmap_min_scale);
        RS_regGetFloat(key, "hmap max scale", &vfx_colors[i].hmap_max_scale);
    }

    if (!vfx_colors[VFX_COLOR_WATER].enable) {
        vfx_colors[VFX_COLOR_WATER].enable = 1;
        vfx_colors[VFX_COLOR_WATER].color.r = 240;
        vfx_colors[VFX_COLOR_WATER].color.g = 240;
        vfx_colors[VFX_COLOR_WATER].color.b = 255;
        vfx_colors[VFX_COLOR_WATER].color.a = 255;
    }
    if (!vfx_colors[VFX_COLOR_CRAFTDUST_WATER].enable) {
        vfx_colors[VFX_COLOR_CRAFTDUST_WATER].enable = 1;
        vfx_colors[VFX_COLOR_CRAFTDUST_WATER].color.r = 240;
        vfx_colors[VFX_COLOR_CRAFTDUST_WATER].color.g = 240;
        vfx_colors[VFX_COLOR_CRAFTDUST_WATER].color.b = 255;
        vfx_colors[VFX_COLOR_CRAFTDUST_WATER].color.a = 255;
    }
}

// Sets the color of one of the level's effects, for example the dust at a position. Returns whether it ignores scattering.
int RS_vfxColorGet(Color *color, int effect, const Vec3 *position)
{
    const VfxColor *settings = &vfx_colors[effect];

    if (settings->enable) {
        if (settings->use_hmap_if_available && position) {
            Color ground;

            if (!RS_landscapeSampleColor(&ground, position))
                return settings->ignores_scattering;

            float scale = RS_randRange(settings->hmap_min_scale, settings->hmap_max_scale);

            color->r = (unsigned char)RS_min(ground.r * scale, 255.0f);
            color->g = (unsigned char)RS_min(ground.g * scale, 255.0f);
            color->b = (unsigned char)RS_min(ground.b * scale, 255.0f);
            if (settings->random_hmap_color)
                RS_fxColorRandomizeRange(color, settings->rnd_hue_scale, settings->min_sat_scale, settings->max_sat_scale,
                    settings->min_bri_scale, settings->max_bri_scale);
            if (settings->random_alpha)
                color->a = RS_randIntRange(settings->alpha_min, settings->alpha_max);
        } else {
            if (!settings->passthrough) {
                color->r = settings->color.r;
                color->g = settings->color.g;
                color->b = settings->color.b;
            }
            if (settings->randomize_color_if_no_hmap)
                RS_fxColorRandomizeRange(color, settings->rnd_hue_scale, settings->min_sat_scale, settings->max_sat_scale,
                    settings->min_bri_scale, settings->max_bri_scale);
            if (settings->random_alpha)
                color->a = RS_randIntRange(settings->alpha_min, settings->alpha_max);
        }
    }
    return settings->ignores_scattering;
}

// Reads the fogs for the effects of a level from its registry, from vfxFog/<time of day>/<effect> where the level has times of the day and that is there,
// else from vfxFog/<effect>.
void RS_vfxFogLoadParams()
{
    char path[256];

    if (!level_registry)
        return;
    RS_memClear(vfx_fogs, sizeof(vfx_fogs));
    for (int i = 0; i < VFX_FOG_COUNT; i++) {
        int is_general = 0;
        RegistryKey *key;

        vfx_fogs[i].type = 5;
        vfx_fogs[i].start = 400.0f;
        vfx_fogs[i].end = 1000.0f;
        if (vfx_level.time_count > 1)
            sprintf(path, "vfxFog/%s/%s", vfx_time_names[vfx_level.time], vfx_fog_names[i]);
        else
            sprintf(path, "vfxFog/%s", vfx_fog_names[i]);
    retry:
        key = RS_regFind(level_registry, path);
        if (!key) {
            if (is_general)
                continue;
            is_general = 1;
            sprintf(path, "vfxFog/%s", vfx_fog_names[i]);
            goto retry;
        }
        RS_regGetBool(key, "enable", &vfx_fogs[i].enable);
        RS_regGetFloat(key, "fog start", &vfx_fogs[i].start);
        RS_regGetFloat(key, "fog end", &vfx_fogs[i].end);
        RS_regGetColor(key, "color", &vfx_fogs[i].color);
        RS_regGetU8(key, "fog type", &vfx_fogs[i].type);
    }
}

// Gets all kinds of effects ready when a level starts, each with the number of them that the level allows.
void RS_fxInit(const EffectSettings *settings)
{
    fx_event_manager = new FxEventManager;
    RS_vfxColorLoadParams();
    RS_vfxFogLoadParams();
    fx_event_manager->RS_registerLevelEvents();

    PDLManagerParams params;

    params.RS_setInstances(settings->particle_system_count);
    params.RS_setKilobytes(settings->particle_kilobytes);
    params.RS_setMilliseconds(settings->particle_milliseconds);
    RS_pdlSetUnusedLimit(&params, settings->unused_particle_limit);
    PDLManager::RS_init(&params);

    PDLSmokeManager::RS_init(&settings->smoke_count);
    RS_fxTexturesLoad(&settings->unk_10);
    RS_fxExploStreaksInit();
    RS_fxMissileSmokeInit();
    RS_fxDirtInit();
    RS_fxSparksInit(&settings->unk_14);
    RS_fxElectricInit(&settings->unk_74);
    RS_fxShockwavesInit(&settings->shockwave_count);
    RS_fxShockspheresInit(&settings->shocksphere_count);
    RS_fxBreakingGlassInit();
    RS_fxDebrisInit(&settings->debris);
    RS_fxLaserBlastsInit();
    RS_fxSpaceStuffInit();
    RS_fxWaterRipplesInit(&settings->water_ripple_count);
    RS_fxWaterSplashesInit(&settings->water_splash_count);
    RS_fxWaterInit();
    RS_fxWaterfallSprayInit();
    RS_fxWaterWakeInit();
    RS_fxTrailsInit(&settings->contrails.con_trail_count, &settings->torpedo_trail_count, &settings->has_missile_trails);
    RS_fxCraftDustInit();
    RS_fxTwistersInit();
    RS_fxEngineGlowsInit();
    RS_fxLightGlowsInit();
    RS_fxFlatShockwavesInit();
    RS_fxSunGlareInit();
    RS_fxLeavesInit(&settings->leaf_count);
    RS_fxGroundCoverInit();
    RS_fxBlastWavesInit(settings->blast_wave_count);
    RS_ionSparksLoadTextures();
    RS_fxLightEffectsInit(settings->light_effect_count);
    RS_fxMarksInit(settings->mark_count);
    RS_fxScreenFlashInit();

    RS_memClear(&fx_state, sizeof(fx_state));
    fx_state.volumes = (PlacedVolume *)RS_memAlloc(MAX_MODEL_VOLUMES * sizeof(PlacedVolume), 0);
    RS_transformReset(&fx_state.place);
    fx_state.model_instance = 0;
    fx_state.time = 0.0f;
    fx_state.unk_60 = 1;
    RS_worldHitsInit();
    RS_pickupLoadSettings();
}

// Works out where to put something flat on what was hit, such as a mark, or something that flies away from there.
Transform *RS_fxGetHitTransform(Transform *result, const Message *message, float impact_dir_vs_normal, int is_turned)
{
    result->position = message->hit->position;
    if (message->direction) {
        Vec3 up;

        if (impact_dir_vs_normal < 0.0f) {
            // Below 0: between the ground's direction and the way back to where the shot came from.
            up.RS_setScaled(message->hit->normal_2, impact_dir_vs_normal + 1.0f);
            up.RS_setBehind(up, *message->direction, -impact_dir_vs_normal);
        } else {
            RS_vec3Reflect(&up, &message->hit->normal_2, message->direction);
            up.RS_scaleBy(impact_dir_vs_normal);
            up.RS_addScaledBy(message->hit->normal_2, 1.0f - impact_dir_vs_normal);
        }
        VecNormalize(&result->rotation[1], &up);
    } else {
        result->rotation[1] = message->hit->normal_2;
    }

    result->scale = 1.0f;
    if (is_turned) {
        result->rotation[2].RS_setPerpendicular(result->rotation[1]);
        RS_vec3Cross(&result->rotation[0], &result->rotation[1], &result->rotation[2]);
        RS_mtxRotateLocalAxisDeg(result, 1, RS_randFloatMax(360.0f));
    } else if (message->direction && RS_abs(message->direction->RS_dot(result->rotation[1])) < 0.999999f) {
        RS_vec3RemoveAxis(&result->rotation[2], message->direction, &result->rotation[1]);
        RS_vec3Normalize(&result->rotation[2]);
        RS_vec3Cross(&result->rotation[0], &result->rotation[1], &result->rotation[2]);
    } else {
        result->rotation[2].RS_setPerpendicular(result->rotation[1]);
        RS_vec3Cross(&result->rotation[0], &result->rotation[1], &result->rotation[2]);
    }

    // A little in front of what was hit.
    result->position.RS_addScaledBy(result->rotation[1], current_game->has_no_landscape ? 0.01f : 0.005f);
    return result;
}

// Gives a color between two neighbors in a row of colors.
Color *RS_fxColorRowBlend(Color *result, const Color *colors, int count, int is_ring, int index, float t)
{
    int next = index + 1;

    if (is_ring) {
        if (next >= count)
            next -= count;
    } else {
        if (index >= count)
            index = count - 1;
        if (next >= count)
            next = count - 1;
    }
    return RS_blendColors(result, &colors[index], &colors[next], t);
}

// Gives the bounding volumes of a model's parts, and their sum. Keeps them, in case the same ones are asked for again.
PlacedVolume *RS_fxModelVolumes(int *box_count, int *sphere_count, float *total_volume, const Transform *place, int model_instance,
    float min_volume)
{
    int is_same = model_instance == fx_state.model_instance;

    if (!fn_8003E6EC(min_volume, fx_state.min_volume, 0.000001f))
        is_same = 0;
    if (!RS_vec3IsNear(&place->position, &fx_state.place.position))
        is_same = 0;
    if (!RS_vec3IsNear(&place->rotation[0], &fx_state.place.rotation[0]))
        is_same = 0;
    if (!RS_vec3IsNear(&place->rotation[1], &fx_state.place.rotation[1]))
        is_same = 0;
    if (!is_same) {
        fx_state.min_volume = min_volume;
        fx_state.model_instance = model_instance;
        fx_state.place = *place;

        int count = RS_volumesListModel(&fx_state.sphere_count, &fx_state.box_count, place, model_instance, fx_state.volumes,
            MAX_MODEL_VOLUMES, fx_state.min_volume);

        fx_state.total_volume = 0.0f;
        for (int i = 0; i < count; i++)
            fx_state.total_volume += fx_state.volumes[i].volume;
    }
    *total_volume = fx_state.total_volume;
    *box_count = fx_state.box_count;
    *sphere_count = fx_state.sphere_count;
    return fx_state.volumes;
}

// Like RS_fxModelVolumes, but only for one part of the model and what hangs on it. BUG: it does not compare the part with the last one, so another
// part of the same model gives the old list.
PlacedVolume *RS_fxModelPartVolumes(int *box_count, int *sphere_count, float *total_volume, const Transform *place, int model_instance, int part,
    float min_volume)
{
    int is_same = model_instance == fx_state.model_instance;

    if (!fn_8003E6EC(min_volume, fx_state.min_volume, 0.000001f))
        is_same = 0;
    if (!RS_vec3IsNear(&place->position, &fx_state.place.position))
        is_same = 0;
    if (!RS_vec3IsNear(&place->rotation[0], &fx_state.place.rotation[0]))
        is_same = 0;
    if (!RS_vec3IsNear(&place->rotation[1], &fx_state.place.rotation[1]))
        is_same = 0;
    if (!is_same) {
        fx_state.min_volume = min_volume;
        fx_state.model_instance = model_instance;
        fx_state.place = *place;

        int count = RS_volumesListModelPart(&fx_state.sphere_count, &fx_state.box_count, place, model_instance, part, fx_state.volumes,
            MAX_MODEL_VOLUMES, fx_state.min_volume);

        fx_state.total_volume = 0.0f;
        for (int i = 0; i < count; i++)
            fx_state.total_volume += fx_state.volumes[i].volume;
    }
    *total_volume = fx_state.total_volume;
    *box_count = fx_state.box_count;
    *sphere_count = fx_state.sphere_count;
    return fx_state.volumes;
}

// The hue is in degrees, saturation and brightness go from 0 to 1.

// Changes a color at random: its hue by at most hue (1 is once around the color wheel), and its saturation and brightness by amounts
// between two limits. The color is turned into hue, saturation and brightness for that, and back.
void RS_fxColorRandomizeRange(Color *color, float hue, float min_saturation, float max_saturation, float min_brightness, float max_brightness)
{
    float new_hue;
    float saturation;
    float brightness;
    int low = MIN(color->g, color->r);
    low = MIN(color->b, low);
    int high = MAX(color->g, color->r);
    high = MAX(color->b, high);
    int range = high - low;

    brightness = high * (1.0f / 255.0f);
    if (high == 0 || range == 0) {
        new_hue = 0.0f;
        saturation = 0.0f;
    } else {
        saturation = (float)range / (float)high;
        if (color->r == high)
            new_hue = (float)(color->g - color->b) / (float)range;
        else if (color->g == high)
            new_hue = (float)(color->b - color->r) / (float)range + 2.0f;
        else
            new_hue = (float)(color->r - color->g) / (float)range + 4.0f;
        new_hue *= 60.0f;
        if (new_hue < 0.0f)
            new_hue += 360.0f;
    }
    new_hue += RS_randRange(-hue, hue) * 360.0f;
    while (new_hue < 0.0f)
        new_hue += 360.0f;
    new_hue = RS_remainder(new_hue, 360.0f);
    saturation = RS_clamp(saturation + RS_randRange(min_saturation, max_saturation), 0.0f, 1.0f);
    brightness = RS_clamp(brightness + RS_randRange(min_brightness, max_brightness), 0.0f, 1.0f);
    if (saturation == 0.0f) {
        color->r = color->g = color->b = (u8)(brightness * 255.0f);
    } else {
        new_hue *= 1.0f / 60.0f;

        int sector = (int)new_hue;
        float part = new_hue - sector;
        float p = brightness * (1.0f - saturation);
        float q = brightness * (1.0f - saturation * part);
        float t = brightness * (1.0f - saturation * (1.0f - part));
        float r;
        float g;
        float b;

        switch (sector) {
        case 0:
            r = brightness;
            g = t;
            b = p;
            break;
        case 1:
            r = q;
            g = brightness;
            b = p;
            break;
        case 2:
            r = p;
            g = brightness;
            b = t;
            break;
        case 3:
            r = p;
            g = q;
            b = brightness;
            break;
        case 4:
            r = t;
            g = p;
            b = brightness;
            break;
        default:
            r = brightness;
            g = p;
            b = q;
            break;
        }
        color->r = (u8)RS_clamp(r * 255.0f, 0.0f, 255.0f);
        color->g = (u8)RS_clamp(g * 255.0f, 0.0f, 255.0f);
        color->b = (u8)RS_clamp(b * 255.0f, 0.0f, 255.0f);
    }
}

// Changes the color of a new particle as the level says. If the message is a hit on the ground, it can become the color of the ground there.
int RS_vfxColorGetAtHit(Color *color, int kind, const Message *message)
{
    return RS_vfxColorGet(color, kind, message && message->hit && message->hit->kind == HIT_KIND_LANDSCAPE ? &message->hit->position : 0);
}

// Gives an effect the color that the level has for it.
int RS_vfxColorGetAtPlace(Color *color, int effect, const Vec3 *position)
{
    return RS_vfxColorGet(color, effect, position);
}

// Returns whether the level has a color for an effect.
int RS_vfxColorIsEnabled(int effect)
{
    const VfxColor *settings = &vfx_colors[effect];

    return settings->enable;
}

// Returns one of the fogs for effects, or 0 if that one is off.
const PDLFog *RS_vfxFogGet(int kind)
{
    const PDLFog *fog = &vfx_fogs[kind];

    return fog->enable ? fog : 0;
}

// Gives the time of the effects, in seconds.
float RS_fxGetTime()
{
    return fx_state.time;
}

// Frees what all kinds of effects keep, when a level ends.
void RS_fxFree()
{
    RS_memFree(fx_state.volumes);
    RS_fxMarksFree();
    RS_fxLightEffectsFree();
    RS_ionSparksFreeTextures();
    RS_fxBlastWavesFree();
    RS_fxGroundCoverFree();
    RS_fxLeavesFree();
    fn_7F58BD4C();
    RS_fxFlatShockwavesFree();
    RS_fxLightGlowsFree();
    RS_fxEngineGlowsFree();
    RS_fxTwistersFree();
    RS_fxCraftDustFree();
    RS_fxTrailsFree();
    RS_fxWaterWakeFree();
    RS_fxWaterfallSprayFree();
    RS_fxWaterFree();
    RS_fxWaterSplashesFree();
    RS_fxWaterRipplesFree();
    RS_fxSpaceStuffFree();
    RS_fxLaserBlastsFree();
    RS_fxDebrisFree();
    RS_fxBreakingGlassFree();
    RS_fxShockspheresFree();
    RS_fxShockwavesFree();
    RS_fxElectricFree();
    RS_fxSparksFree();
    RS_fxDirtFree();
    RS_fxMissileSmokeFree();
    RS_fxExploStreaksFree();
    RS_fxTexturesFree();
    RS_fxSmokeFree();
    PDLManager::RS_free();
    delete fx_event_manager;
}

// Tells the effects which level and part they are for. Only the training level has effects for several times of the day; the clock of the console says which.
void RS_fxSetLevel(int number, int part)
{
    vfx_level.number = number;
    vfx_level.part = part;
    vfx_level.time_count = 1;
    vfx_level.time = 0;
    if (number == LEVEL_NUMBER_TRAINING) {
        vfx_level.time_count = 4;

        // UNUSED: the result
        LEVEL_Training *training = dynamic_cast<LEVEL_Training *>(current_level);
        if (training) {
        }

        switch (time_of_day) {
        case TIME_MORNING:
            vfx_level.time = 0;
            break;
        case TIME_DAY:
            vfx_level.time = 1;
            break;
        case TIME_EVENING:
            vfx_level.time = 2;
            break;
        case TIME_NIGHT:
            vfx_level.time = 3;
            break;
        default:
            break;
        }
    }
}

// Returns the number of the level that the effects were set up for, and which part of it.
int RS_fxGetLevel(int *part)
{
    *part = vfx_level.part;
    return vfx_level.number;
}

// Draws the effects of the level in the current view.
void RS_fxDraw()
{
    RS_marksDraw();
    RS_objectDrawAllOfType(GRP_LASER_IONFX, 5);
    RS_ionBeamsDraw();
    PDLManager::RS_draw(0, 0);
    RS_trailsDraw();
    RS_flatShockwavesDraw();
    RS_rainDraw();
    RS_laserBlastsDraw();
    RS_blinkingLightsDraw();
    RS_blastWavesDraw();
}

// Draws the effects that lie over the picture of a view: glows, what is in front of it, and the flash that fills it.
void RS_fxDrawOverlays(int view)
{
    RS_lightGlowsDraw(view);
    RS_sunGlareDraw(view);
    RS_screenFlashDraw();
}

// Forgets the flashes of lasers, the glows of lamps and the beams of lightning that were collected for a frame. The main loop calls
// it after RS_renderFrame, so that the next frame begins with none.
void RS_fxClearFrameLists()
{
    RS_laserBlastsClear();
    RS_lightGlowsClear();
    RS_ionBeamsClear();
}

// Updates all kinds of effects, once in each frame.
void RS_fxUpdate(float seconds)
{
    fx_event_manager->RS_update(seconds);
    PDLManager::RS_update(seconds);
    RS_engineGlowUpdateFlicker(seconds);
    RS_engineFlameUpdateFlicker(seconds);
    RS_blinkingLightsUpdate(seconds);
    RS_flatShockwavesUpdate(seconds);
    RS_sunGlareUpdate(seconds);
    RS_groundCoverUpdate(seconds);
    RS_fxSpaceStuffUpdate(seconds);
    RS_blastWavesUpdate(seconds);
    RS_lightEffectsUpdate(seconds);
    RS_trailsUpdate(seconds);
    RS_rainUpdate(seconds);
    RS_placedEffectsUpdate(seconds);
    RS_marksUpdate(seconds);
    RS_worldHitsUpdate(seconds);
    fx_state.time += seconds;
}
