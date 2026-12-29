// The classes CSRTLaserFireEventHandler, CSRTFireCraftWeaponEventHandler, CSRTLightSaberEventHandler, CSRTSmokeTrailEventHandler,
// CSRTSparkExplosionEventHandler and more.

class type_info;
#pragma implementation "CSRTLaserFireEventHandler"
#pragma implementation "CSRTFireCraftWeaponEventHandler"
#pragma implementation "CSRTLightSaberEventHandler"
#pragma implementation "CSRTSmokeTrailEventHandler"
#pragma implementation "CSRTSparkExplosionEventHandler"
#pragma implementation "CSRTPlumeExplosionEventHandler"
#pragma implementation "CSRTBurnSmokeEventHandler"
#pragma implementation "CSRTDepthOfFieldEventHandler"
#pragma implementation "CSRTMotionBlurEventHandler"
#pragma implementation "CSRTLayeredGroundFogEventHandler"
#pragma implementation "CSRTOverExposureEventHandler"
#pragma implementation "CSRTColorCorrectionEventHandler"
#pragma implementation "CSRTScreenBrightnessEventHandler"
#pragma implementation "CSRTVideoOverlayEventHandler"
#pragma implementation "CSRTStarwarsScrollerEventHandler"
#pragma implementation "CSRTCreditsScrollerEventHandler"
#pragma implementation "CSRTAtmosphereCrashSmokeExtended"
#pragma implementation "CSRTWaterPlane"

#include "audio/audio.h"
#include "audio/events.h"
#include "audio/narrator.h"
#include "cutscene/cutscene.h"
#include "effects/effect.h"
#include "effects/fx_settings.h"
#include "effects/laser_blast.h"
#include "globals.h"
#include "graphics/view.h"
#include "hud/pause.h"
#include "landscape/landscape.h"
#include "levels/level.h"
#include "main/saved_game.h"
#include "math_asm.h"
#include "models/model.h"
#include "objects/object.h"
#include "objects/object_table.h"
#include "objects/scroller.h"
#include "portals/portals.h"
#include "shading/projected_light.h"
#include "shading/scattering.h"
#include "sky/sky.h"
#include "tiles/tile_map.h"
#include "vegetation/vegetation.h"
#include "weapons/weapon.h"

// The first letters of the names, as numbers.
enum {
    EVENT_SONG = 0x736e6700, // "sng"
    EVENT_SOUND = 0x73667800, // "sfx"
    EVENT_EFFECT_1 = 0x65666665, // "effe"
    EVENT_EFFECT_2 = 0x63745f00 // "ct_"
};

// Fires a laser where an event of a cutscene says, in the color of the game's lasers that comes closest, and makes its flash.
//
// Returns 0 if there is no flash.
CSRTLaserFireEventHandler *RS_csrtLaserFireEventHandlerNew(CSRTChannel *channel, const CSEventMessage *event)
{
    const CSLaserFireValues *values = (const CSLaserFireValues *)channel->values;
    CSRTLaserFireEventHandler *handler = 0;
    LaserShot shot;
    Transform place;

    RS_csrtGetNodeTransform(&place, channel->cutscene->model, event->unk_2 == 0xffff ? event->node : event->unk_2);

    // Which laser: 0 is green, 2 is blue, 3 has the least green of all, 1 and 4 are red.
    if (values->r > values->g && values->r > values->b) {
        if (values->r > 0.5f)
            shot.color = 1;
        else
            shot.color = 4;
    } else if (values->g > values->r && values->g > values->b) {
        shot.color = 0;
    } else if (values->b > values->r && values->b > values->g) {
        shot.color = 2;
    } else if (values->g < values->r && values->g < values->b) {
        shot.color = 3;
    } else {
        shot.color = 1;
    }
    shot.width = values->unk_14;
    shot.length = values->unk_10;
    shot.speed = values->speed * values->speed_factor;
    shot.damage = 1;
    shot.acceleration = 0.0f;
    shot.acceleration_start = 0.0f;
    RS_laserShotCreate(&shot, &place, channel->actor_handle, 0.0f, 0.0f, 0, -1, 0);

    if (values->unk_2c != 0.0f && values->unk_28 != 0.0f) {
        WPNLaserNozzle *flash = RS_laserFlashCreate(-1, 0, laser_flash_kinds[shot.color], values->unk_2c, values->unk_28, values->unk_30);

        if (flash) {
            Transform flash_place;

            RS_csrtGetNodeTransform(&flash_place, channel->cutscene->model, channel->event->node);
            RS_laserFlashSetPlace(flash, &flash_place);
            handler = new CSRTLaserFireEventHandler(channel);
            if (handler)
                handler->shot_handle = flash->R3Object::handle;
        }
    }
    return handler;
}

// Starts the sound, the music or the effect that an event of a cutscene names; a name of another kind is speech.
//
// Nothing goes on after it, so there is no handler.
CSRTEventHandler *RS_csrtAudioEventStart(CSRTChannel *channel, const CSEventMessage *event)
{
    const CSSoundValues *values = (const CSSoundValues *)channel->values;

    if ((values->name_words[0] & 0xffffff00) == EVENT_SONG) {
        RS_eventPlay(values->name);
        RS_csPlayerSetMusic(channel->cutscene, values->name);
    } else if ((values->name_words[0] & 0xffffff00) == EVENT_SOUND) {
        RS_eventPlay(values->name);
    } else if (values->name_words[0] == EVENT_EFFECT_1 && (values->name_words[1] & 0xffffff00) == EVENT_EFFECT_2) {
        int is_started = 0;

        if (RS_gsysStrlen(values->name) == 18 && values->name[16] == '2' && (values->name[17] == '0' || values->name[17] == '1')) {
            RS_eventTurnOn(values->name);
            is_started = 1;
        }
        if (!is_started)
            RS_eventPlay(values->name);
    } else {
        RS_speechQueueAdd(values->name, SND_PAN_CENTER, 3, 255, 0.0f);
    }
    return 0;
}

// Makes what goes on for a cutscene's smoke of something that crashes: remembers how it looks. The smoke itself starts with the first update.
CSRTSmokeTrailEventHandler *RS_csrtSmokeTrailEventHandlerNew(CSRTChannel *channel, const CSEventMessage *event)
{
    CSRTSmokeTrailEventHandler *handler = new CSRTSmokeTrailEventHandler(channel);

    if (handler) {
        const CSCrashSmokeValues *values = (const CSCrashSmokeValues *)channel->values;

        handler->life_time = values->life_time;
        handler->size = values->size;
        handler->size_random = values->size_random;
        handler->growth = values->growth;
        handler->frame_speed = values->frame_speed;
        handler->frame_speed_random = values->frame_speed_random;
        handler->unk_28 = values->unk_18;
        handler->colors[0].r = (u8)(values->colors[0].r * 255.0f);
        handler->colors[0].g = (u8)(values->colors[0].g * 255.0f);
        handler->colors[0].b = (u8)(values->colors[0].b * 255.0f);
        handler->colors[0].a = (u8)(values->colors[0].a * 255.0f);
        handler->colors[1].r = (u8)(values->colors[1].r * 255.0f);
        handler->colors[1].g = (u8)(values->colors[1].g * 255.0f);
        handler->colors[1].b = (u8)(values->colors[1].b * 255.0f);
        handler->colors[1].a = (u8)(values->colors[1].a * 255.0f);
        handler->colors[2].r = (u8)(values->colors[2].r * 255.0f);
        handler->colors[2].g = (u8)(values->colors[2].g * 255.0f);
        handler->colors[2].b = (u8)(values->colors[2].b * 255.0f);
        handler->colors[2].a = (u8)(values->colors[2].a * 255.0f);
        handler->colors[3].r = (u8)(values->colors[3].r * 255.0f);
        handler->colors[3].g = (u8)(values->colors[3].g * 255.0f);
        handler->colors[3].b = (u8)(values->colors[3].b * 255.0f);
        handler->colors[3].a = (u8)(values->colors[3].a * 255.0f);
        handler->colors[4].r = (u8)(values->colors[4].r * 255.0f);
        handler->colors[4].g = (u8)(values->colors[4].g * 255.0f);
        handler->colors[4].b = (u8)(values->colors[4].b * 255.0f);
        handler->colors[4].a = (u8)(values->colors[4].a * 255.0f);
        handler->smoke_handle = -1;
    }
    return handler;
}

// Makes the sparks and ten puffs of smoke where an event of a cutscene says (sparkExplo).
CSRTSparkExplosionEventHandler *RS_csrtSparkExplosionEventHandlerNew(CSRTChannel *channel, const CSEventMessage *event)
{
    static Color color = {255, 255, 255, 255};
    CSRTSparkExplosionEventHandler *handler = new CSRTSparkExplosionEventHandler(channel);

    if (handler) {
        const CSSparkValues *values = (const CSSparkValues *)channel->values;
        Transform place;
        Vec3 position;

        RS_csrtGetNodeTransform(&place, channel->cutscene->model, channel->event->node);
        handler->effect_handle = -1;
        RS_eventPlayAtPlace(&place, "VFX_CSRTSparkExplosionEventHandler");
        for (unsigned int i = 0; i < 10; i++) {
            float side = (RS_randByte() - 128.0f) * (1.7f / 255.0f);
            position.RS_setAlong(place.position, place.rotation[0], values->size * side);
            float up = (RS_randByte() - 128.0f) * (1.7f / 255.0f);
            position.RS_addScaled(place.rotation[1], values->size * up);
            float back = RS_randByte() * (0.7f / 255.0f);
            position.RS_setBehind(position, place.rotation[2], values->size * back);
            RS_fxSpawnSmokePuff(&position, values->size * 1.5f, values->size * 2.0f, 0.0f, 40.0f, RS_randByte() * (10.0f / 255.0f), 0.0f,
                RS_randByte() * (0.1f / 255.0f), 0.0f, 1, &color, 0, 0);
        }
    }
    return handler;
}

// Makes the smoke of something that burns in a cutscene: a black puff every 0.03 seconds, somewhere near the place of the event.
int CSRTBurnSmokeEventHandler::RS_update(float seconds)
{
    static const Color colors[3] = {{0, 0, 0, 255}, {100, 100, 100, 255}, {255, 255, 255, 255}}; // only the first is used

    if (!channel->is_on)
        return 0;
    smoke_wait -= seconds;
    if (smoke_wait <= 0.0f) {
        Transform place;
        Vec3 position;
        Vec3 velocity;

        smoke_wait = 0.03f;
        RS_csrtGetNodeTransform(&place, channel->cutscene->model, channel->event->node);
        position.RS_setAlong(place.position, place.rotation[0], (RS_randByte() - 128.0f) * (2.0f / 255.0f));
        position.RS_addScaled(place.rotation[1], (RS_randByte() - 128.0f) * (2.0f / 255.0f));
        position.RS_setBehind(position, place.rotation[2], (RS_randByte() - 128.0f) * (2.0f / 255.0f));

        static Vec3 up = VEC3(0.0f, 1.0f, 0.0f);

        velocity.RS_setScaled(up, RS_randByte() * (0.35f / 255.0f) + 0.5f);
        velocity.RS_addScaled(place.rotation[2], RS_randByte() * (1.0f / 255.0f) + 2.0f);
        RS_fxSpawnSmokePuff(&position, 2.5f, 1.0f, 0.0f, 5.0f, 2.0f, 0.0f, 0.02f, 0.0f, 3, &colors[0], &velocity, 0);
    }
    return 1;
}

// Makes an explosion, a puff of smoke or a flash where an event of a cutscene says (harveyExplosion). Nothing goes on after it, so there is no handler.
CSRTEventHandler *RS_csrtExplosionBurst(CSRTChannel *channel, const CSEventMessage *event)
{
    static Color white = {255, 255, 255, 160};
    const CSExplosionValues *values = (const CSExplosionValues *)channel->values;
    Transform place;

    RS_csrtGetNodeTransform(&place, channel->cutscene->model, channel->event->node);
    switch (values->kind) {
    case CS_EXPLOSION:
        RS_fxSpawnExplo(-1, &place.position, values->size * 0.75f, values->size * 0.25f, values->speed * 0.75f, values->speed * 0.25f, 0.0f, false,
            true);
        break;
    case CS_EXPLOSION_WHITE_SMOKE: {
        float size = values->size * 1.3f;
        float time = values->speed * 15.0f;

        RS_fxSpawnSmokePuff(&place.position, size * 0.75f, size * 0.25f, 0.0f, time * 0.75f, time * 0.25f, 0.0f, 0.0f, 0.0f, 1, &white, 0, 0);
        break;
    }
    case CS_EXPLOSION_SMOKE: {
        float size = values->size * 1.3f;
        float time = values->speed * 15.0f;

        RS_fxSpawnSmokePuff(&place.position, size * 0.75f, size * 0.25f, 0.0f, time * 0.75f, time * 0.25f, 0.0f, 0.0f, 0.0f, 0, 0, 0, 0);
        break;
    }
    case CS_EXPLOSION_FLASH:
        RS_laserBlastAdd(2, &place.position, 200, values->size, 1000.0f);
        break;
    }
    return 0;
}

// Lets dust rise in a box around the place of a cutscene's event.
//
// Nothing goes on after it, so there is no handler.
CSRTEventHandler *RS_csrtRandomDebrisFX(CSRTChannel *channel, const CSEventMessage *event)
{
    const CSDustValues *values = (const CSDustValues *)channel->values;
    Transform place;

    RS_csrtGetNodeTransform(&place, channel->cutscene->model, channel->event->node);

    unsigned int count = (unsigned int)(values->density * values->width * values->length * 16.0f);

    for (unsigned int i = 0; i < count; i++) {
        Vec3 position;
        Vec3 velocity;
        Color color;

        position.RS_setAlong(place.position, place.rotation[0], values->width * ((RS_randInt() & 0x3ff) * (1.0f / 1024.0f) - 0.5f));
        position.RS_addScaled(place.rotation[2], values->length * ((RS_randInt() & 0x3ff) * (1.0f / 1024.0f) - 0.5f));

        float up = (RS_randInt() & 0x3ff) * (1.0f / 1024.0f);

        position.RS_addScaled(place.rotation[1], values->height * up);
        velocity.RS_setScaled(place.rotation[1], values->speed);
        color.r = values->r;
        color.g = values->g;
        color.b = values->b;
        color.a = values->a;
        RS_fxSpawnSmokePuff(&position, values->size * 3.75f, values->size * 0.25f, 0.0f, values->life_time * 0.15f, values->life_time * 0.25f, 0.0f,
                            0.0f, 0.0f, 1,
            &color, 0, 0); // the velocity is not used
    }
    return 0;
}

// Shows or hides the level during a cutscene, with everything that belongs to it: the landscape, the fog, the light scattering and the sounds.
//
// Nothing goes on after it, so there is no handler.
CSRTEventHandler *RS_csrtSetWorldDraw(CSRTChannel *channel, const CSEventMessage *event)
{
    const CSNumberValues *values = (const CSNumberValues *)channel->values;

    if (values->number != channel->cutscene->uses_clip) {
        channel->cutscene->uses_clip = (unsigned char)values->number;
        if ((unsigned char)values->number & 1) {
            RS_tilesSetViewportVisible(0, 1);
            RS_landscapeSetViewportVisible(0, 1);
            RS_vegetationSetViewportVisible(0, 1);
            RS_vegTypesSetHidden(0);
            RS_portalsSetEnabled(1);
            RS_rainTurnOn();
            fn_7F5C76A4(fn_7F3804A0(channel->cutscene));
            RS_csrtSetFog(channel->cutscene, 1);
            RS_csPlayerSetLightScatteringOn(channel->cutscene, 1);

            LightList *lights = RS_worldLightsGetList();

            if (lights)
                lights->is_off = 0;

            HARVEYS *harveys = dynamic_cast<HARVEYS *>(current_level);

            if (harveys)
                harveys->RS_setBattleOn(1);
            RS_lightningSetOn(1);
            RS_csPlayerSetAmbience(channel->cutscene, 1);
        } else {
            RS_tilesSetViewportVisible(0, 0);
            RS_landscapeSetViewportVisible(0, 0);
            RS_vegetationSetViewportVisible(0, 0);
            RS_vegTypesSetHidden(1);
            RS_portalsSetEnabled(0);
            RS_rainTurnOff();
            fn_7F5C76A4(0);
            RS_csrtSetFog(channel->cutscene, 0);
            RS_csPlayerSetLightScatteringOn(channel->cutscene, 0);

            LightList *lights = RS_worldLightsGetList();

            if (lights)
                lights->is_off = 1;

            HARVEYS *harveys = dynamic_cast<HARVEYS *>(current_level);

            if (harveys)
                harveys->RS_setBattleOn(0);
            RS_lightningSetOn(0);
            RS_csPlayerSetAmbience(channel->cutscene, 0);
        }
    }
    return 0;
}

// Changes how the light scatters in the air during a cutscene: on or off, or with other settings.
//
// Nothing goes on after it, so there is no handler.
CSRTEventHandler *RS_csrtLightScatteringOff(CSRTChannel *channel, const CSEventMessage *event)
{
    if (event->type == CUTEVENT_TYPE_lightScattering) {
        RS_scatteringSetOn(((const CSNumberValues *)channel->values)->number != 0);
    } else if (event->type == CUTEVENT_TYPE_lightScatteringEx) {
        const CSLightScatteringValues *values = (const CSLightScatteringValues *)channel->values;

        if (values->is_old) {
            RS_csPlayerRestoreLightScattering(channel->cutscene);
            RS_csPlayerSetLightScatteringOn(channel->cutscene, values->is_on != 0);
        } else {
            LightScattering light_scattering;

            RS_memClear(&light_scattering, sizeof(light_scattering));
            // BUG, probably: unk_78 has 16 numbers for the four colors, but numbers 3 and 6 are left out and number 7 is used twice.
            light_scattering.atmo_density = values->unk_c[0];
            light_scattering.haze_particles = values->unk_c[1];
            light_scattering.sun_size = values->unk_c[3];
            light_scattering.atmo_haze_contribution = values->unk_c[2];
            light_scattering.terrain_ref_r = values->unk_c[4];
            light_scattering.terrain_ref_g = values->unk_c[5];
            light_scattering.terrain_ref_b = values->unk_c[6];
            light_scattering.terrain_ref_intensity = values->unk_c[7];
            light_scattering.sun_intensity = values->unk_c[8];
            light_scattering.distance_offset = values->unk_c[9];
            light_scattering.distance_scale = values->unk_c[10];
            light_scattering.sun_size_tweak = values->unk_c[11];
            light_scattering.sky_darkzone_pushout = values->unk_c[12];
            light_scattering.color_tweak_r = values->unk_c[13];
            light_scattering.color_tweak_g = values->unk_c[14];
            light_scattering.color_tweak_b = values->unk_c[15];
            light_scattering.sun_color_tweak_r = values->unk_c[16];
            light_scattering.sun_color_tweak_g = values->unk_c[17];
            light_scattering.sun_color_tweak_b = values->unk_c[18];
            light_scattering.haze_tweak_r = values->unk_c[19];
            light_scattering.haze_tweak_g = values->unk_c[20];
            light_scattering.haze_tweak_b = values->unk_c[21];
            light_scattering.direction_intensity = values->unk_64;
            light_scattering.skyblending_mode = values->unk_68;
            light_scattering.skyblending_bias = values->unk_6c[0];
            light_scattering.skyblending_scale = values->unk_6c[1];
            light_scattering.skyblending_clamp = values->unk_6c[2];
            light_scattering.base_color.r = values->unk_78[0];
            light_scattering.base_color.g = values->unk_78[1];
            light_scattering.base_color.b = values->unk_78[2];
            light_scattering.base_color.a = values->unk_78[4];
            light_scattering.outline_color.r = values->unk_78[5];
            light_scattering.outline_color.g = values->unk_78[7];
            light_scattering.outline_color.b = values->unk_78[7];
            light_scattering.outline_color.a = values->unk_78[8];
            light_scattering.before_sun_color.r = values->unk_78[9];
            light_scattering.before_sun_color.g = values->unk_78[10];
            light_scattering.before_sun_color.b = values->unk_78[11];
            light_scattering.before_sun_color.a = values->unk_78[12];
            light_scattering.shine_color.r = values->unk_78[13];
            light_scattering.shine_color.g = values->unk_78[14];
            light_scattering.shine_color.b = values->unk_78[15];
            light_scattering.shine_color.a = values->unk_78[16];
            light_scattering.edge_thickness = values->unk_78[17];
            light_scattering.before_sun_radius = values->unk_c0;
            RS_csPlayerSetLightScattering(channel->cutscene, &light_scattering);
            RS_csPlayerSetLightScatteringOn(channel->cutscene, values->is_on != 0);
        }
    }
    return 0;
}

// Ends the scrolling text of a cutscene: it fades out when the cutscene is skipped, and its music goes on with the second part.
int CSRTStarwarsScrollerEventHandler::RS_update(float seconds)
{
    OBJscroller *scroller = (OBJscroller *)RS_handleToObject(scroller_handle);

    if (scroller) {
        if (scroller->is_finished) {
            RS_objectRemove(scroller);
        } else {
            if (channel->cutscene->flags & CUTSCENE_SKIPPED) {
                opacity = RS_max(opacity - seconds * 0.5f, 0.0f);
                scroller->alpha = (unsigned char)(opacity * 255.0f);
                if (opacity <= 0.0f || RS_scrollerGetTimeLeft(scroller) <= 0.0f) {
                    RS_objectRemove(scroller);

                    static unsigned char suffix_length = RS_gsysStrlen(second_part_suffix);
                    const char *music = RS_csPlayerGetMusic(channel->cutscene);
                    int length = RS_gsysStrlen(music);
                    char *event_name = (char *)RS_memAlloc(length + suffix_length + 1, 0);

                    RS_gsysStrcpy(event_name, music);
                    RS_gsysStrcpy(event_name + length, second_part_suffix);
                    RS_eventPlay(event_name);
                    RS_memFree(event_name);
                } else {
                    return 1;
                }
            } else {
                return 1;
            }
        }
    }
    scroller_handle = -1;
    RS_csPlayerSetQuiet(channel->cutscene, 0);
    channel->cutscene->flags &= ~CUTSCENE_HAS_SCROLLER;
    return 0;
}

// Starts the credits in a cutscene, with their music.
CSRTCreditsScrollerEventHandler *RS_csrtCreditsScrollerEventHandlerNew(CSRTChannel *channel, const CSEventMessage *event)
{
    CSRTCreditsScrollerEventHandler *handler = new CSRTCreditsScrollerEventHandler(channel);

    if (handler) {
        int is_single_player = 1;
        OBJcredits *credits = new OBJcredits(GRP_AI);

        if (current_saved_game.upgrade_set == 1)
            is_single_player = 0;
        RS_creditsSetSinglePlayer(is_single_player);
        RS_pausableSoundsSetVoicesQuiet(1);
        if (is_single_player == 1)
            RS_eventTurnOn("mus_credits");
        else
            RS_eventTurnOn("mus_credits_coop");
        if (credits && credits->RS_init(is_single_player)) {
            handler->credits_handle = credits->handle;
            RS_csPlayerSetQuiet(channel->cutscene, 1);
        }
        channel->cutscene->flags |= CUTSCENE_HAS_SCROLLER;
    }
    return handler;
}

// Makes a splash of water in a cutscene, one of three kinds (vfxWater).
void RS_csrtWaterSplash(CSRTChannel *channel, const CSEventMessage *event)
{
    const CSNumberValues *values = (const CSNumberValues *)channel->values;
    Transform node_place;
    Transform splash_place;
    EffectPlace place;

    RS_csrtGetNodeTransform(&node_place, channel->cutscene->model, event->unk_2 == 0xffff ? event->node : event->unk_2);
    RS_transformReset(&splash_place);
    splash_place.position = node_place.position;
    place.RS_clear();
    place.owner = -1;
    place.transform = &splash_place;
    place.message = 0;
    switch (values->number) {
    case 0:
    default:
        RS_fxSpawnWaterParticles(0, &place, &fxparam_water_particles_cutscene1_flt);
        RS_fxSpawnWaterSplash(0, &place, &fxparam_water_splash_cutscene1_flt);
        break;
    case 1:
        RS_fxSpawnWaterParticles(0, &place, &fxparam_water_particles_cutscene2_flt);
        RS_fxSpawnWaterSplash(0, &place, &fxparam_water_splash_cutscene2_flt);
        break;
    case 2:
        RS_fxSpawnWaterParticles(0, &place, &fxparam_water_particles_cutscene3_flt);
        RS_fxSpawnWaterSplash(0, &place, &fxparam_water_splash_cutscene3_flt);
        break;
    }
}

// Makes what goes on for a cutscene's smoke of something that crashes: remembers how it looks and where it is. The smoke itself
// starts with the first update.
CSRTAtmosphereCrashSmokeExtended *RS_csrtAtmosphereCrashSmokeExtendedNew(CSRTChannel *channel, const CSEventMessage *event)
{
    CSRTAtmosphereCrashSmokeExtended *handler = new CSRTAtmosphereCrashSmokeExtended(channel);

    if (handler) {
        const CSCrashSmokeExtendedValues *values = (const CSCrashSmokeExtendedValues *)channel->values;

        handler->life_time = values->life_time;
        handler->size = values->size;
        handler->size_random = values->size_random;
        handler->growth = values->growth;
        handler->frame_speed = values->frame_speed;
        handler->frame_speed_random = values->frame_speed_random;
        handler->unk_30 = values->unk_20;
        handler->rise_min = values->rise_min;
        handler->rise_max = values->rise_max;
        handler->colors[0].r = (u8)(values->colors[0].r * 255.0f);
        handler->colors[0].g = (u8)(values->colors[0].g * 255.0f);
        handler->colors[0].b = (u8)(values->colors[0].b * 255.0f);
        handler->colors[0].a = (u8)(values->colors[0].a * 255.0f);
        handler->colors[1].r = (u8)(values->colors[1].r * 255.0f);
        handler->colors[1].g = (u8)(values->colors[1].g * 255.0f);
        handler->colors[1].b = (u8)(values->colors[1].b * 255.0f);
        handler->colors[1].a = (u8)(values->colors[1].a * 255.0f);
        handler->colors[2].r = (u8)(values->colors[2].r * 255.0f);
        handler->colors[2].g = (u8)(values->colors[2].g * 255.0f);
        handler->colors[2].b = (u8)(values->colors[2].b * 255.0f);
        handler->colors[2].a = (u8)(values->colors[2].a * 255.0f);
        handler->colors[3].r = (u8)(values->colors[3].r * 255.0f);
        handler->colors[3].g = (u8)(values->colors[3].g * 255.0f);
        handler->colors[3].b = (u8)(values->colors[3].b * 255.0f);
        handler->colors[3].a = (u8)(values->colors[3].a * 255.0f);
        handler->colors[4].r = (u8)(values->colors[4].r * 255.0f);
        handler->colors[4].g = (u8)(values->colors[4].g * 255.0f);
        handler->colors[4].b = (u8)(values->colors[4].b * 255.0f);
        handler->colors[4].a = (u8)(values->colors[4].a * 255.0f);
        handler->smoke_handle = -1;
        handler->node = event->node;
        return handler;
    }
    return 0;
}

// Starts the smoke of a crash in a cutscene, once the event has begun: at an object, or at a place if the event has none.
int CSRTAtmosphereCrashSmokeExtended::RS_update(float seconds)
{
    if (!channel->is_on)
        return 0;
    if (smoke_handle == -1) {
        CrashSmokeParams params;

        params.release_per_second = life_time;
        params.size = size;
        params.size_random = size_random;
        params.growth = growth;
        params.frame_speed = frame_speed;
        params.frame_speed_random = frame_speed_random;
        params.color_1 = &colors[0];
        params.color_2 = &colors[1];
        params.emit_angle_min = 0.0f;
        params.emit_angle_max = 8.0f;
        params.emit_radius_max = 0.0f;
        params.emit_radius_min = 0.0f;
        params.speed_min = 6.0f;
        params.speed_max = 10.0f;
        params.rise_min = rise_min;
        params.rise_max = rise_max;
        if (channel->actor_handle == -1) {
            Transform place;

            if (node)
                RS_transformFromMtxWithSpeed(&place, *RS_modelInstanceGetNodeMatrix(channel->cutscene->model, node - 1, 0));
            else
                RS_transformReset(&place);
            params.object_handle = -1;
            smoke_handle = RS_fxSpawnCrashSmoke(&params, &place);
        } else {
            params.object_handle = channel->actor_handle;
            smoke_handle = RS_fxSpawnCrashSmoke(&params, 0);
        }
    }
    return 1;
}

// The event is over: removes the object that it has made.
CSRTLaserFireEventHandler::~CSRTLaserFireEventHandler()
{
    if (shot_handle != -1)
        RS_objectRemoveByHandle(shot_handle);
}

// Moves the flash of a laser in a cutscene to where its event says, for one frame.
int CSRTLaserFireEventHandler::RS_update(float seconds)
{
    WPNLaserNozzle *flash = static_cast<WPNLaserNozzle *>(RS_handleToObject(shot_handle));

    if (flash) {
        Transform place;

        RS_csrtGetNodeTransform(&place, channel->cutscene->model, channel->event->node);
        RS_laserFlashSetPlace(flash, &place);
        return 1;
    }
    shot_handle = -1;
    return 0;
}

// Makes a light saber where an event of a cutscene says.
CSRTLightSaberEventHandler *RS_csrtLightSaberEventHandlerNew(CSRTChannel *channel, const CSEventMessage *event)
{
    CSRTLightSaberEventHandler *handler = new CSRTLightSaberEventHandler(channel);

    if (handler) {
        const CSLightSaberValues *values = (const CSLightSaberValues *)channel->values;
        WPNLightSaber *saber = WPNLightSaber::RS_create(GRP_HANGAR);

        if (saber) {
            LightSaberParams params;
            Transform place;

            RS_csrtGetNodeTransform(&place, channel->cutscene->model, channel->event->node);
            params.width = values->width;
            params.length = values->length;
            params.light_strength = values->unk_c;
            params.light_size = 1.0f;
            params.color = values->unk_8;
            params.place = &place;
            saber->RS_init(&params);
            handler->saber_handle = saber->handle;
        } else {
            handler->saber_handle = -1;
        }
    }
    return handler;
}

// The event is over: removes the object that it has made.
CSRTLightSaberEventHandler::~CSRTLightSaberEventHandler()
{
    if (saber_handle != -1)
        RS_objectRemoveByHandle(saber_handle);
}

// Moves the light saber of a cutscene to where its event says, for one frame.
int CSRTLightSaberEventHandler::RS_update(float seconds)
{
    if (saber_handle == -1)
        return 0;
    if (!channel->is_on)
        return 0;

    WPNLightSaber *saber = (WPNLightSaber *)RS_handleToObject(saber_handle);

    if (!saber)
        return 0;
    RS_csrtGetNodeTransform(&saber->RS_changeTransform(), channel->cutscene->model, channel->event->node);
    saber->RS_applyTransform();
    saber->length = ((const CSLightSaberValues *)channel->values)->length;
    saber->light_strength = ((const CSLightSaberValues *)channel->values)->unk_c;
    return 1;
}

// The event is over: ends its smoke.
CSRTSmokeTrailEventHandler::~CSRTSmokeTrailEventHandler()
{
    PDLManager::RS_remove(smoke_handle);
}

// Starts the smoke of an object that crashes in a cutscene, once the event has begun.
int CSRTSmokeTrailEventHandler::RS_update(float seconds)
{
    if (!channel->is_on)
        return 0;
    if (smoke_handle == -1) {
        CrashSmokeParams params;

        params.object_handle = channel->actor_handle;
        params.release_per_second = life_time;
        params.size = size;
        params.size_random = size_random;
        params.growth = growth;
        params.frame_speed = frame_speed;
        params.frame_speed_random = frame_speed_random;
        params.color_1 = &colors[0];
        params.color_2 = &colors[1];
        params.emit_angle_min = 0.0f;
        params.emit_angle_max = 8.0f;
        params.emit_radius_max = 0.0f;
        params.emit_radius_min = 0.0f;
        params.speed_min = 6.0f;
        params.speed_max = 10.0f;
        params.rise_min = 0.0f;
        params.rise_max = 0.0f;
        smoke_handle = RS_fxSpawnCrashSmoke(&params, 0);
    }
    return 1;
}

// The event is over: ends its smoke.
CSRTSparkExplosionEventHandler::~CSRTSparkExplosionEventHandler()
{
    PDLManager::RS_remove(effect_handle);
}

// Moves the sparks of a cutscene to where their event says, for one frame.
int CSRTSparkExplosionEventHandler::RS_update(float seconds)
{
    PDLSystem *effect = PDLManager::RS_getPtrById(effect_handle);

    if (!effect) {
        effect_handle = -1;
        return 0;
    }

    Transform place;

    RS_csrtGetNodeTransform(&place, channel->cutscene->model, channel->event->node);
    effect->RS_setTransform(&place);
    return 1;
}

// Makes an explosion with pieces of fire that fly away, where an event of a cutscene says.
CSRTPlumeExplosionEventHandler *RS_csrtPlumeExplosionEventHandlerNew(CSRTChannel *channel, const CSEventMessage *event)
{
    CSRTPlumeExplosionEventHandler *handler = new CSRTPlumeExplosionEventHandler(channel);

    if (handler) {
        Transform place;

        RS_csrtGetNodeTransform(&place, channel->cutscene->model, channel->event->node);
        handler->explosion_handle = RS_fxSpawnPlumeExplo(&place, 0.0f);
    }
    return handler;
}

// The event is over: removes the object that it has made.
CSRTPlumeExplosionEventHandler::~CSRTPlumeExplosionEventHandler()
{
    if (explosion_handle != -1)
        RS_objectRemoveByHandle(explosion_handle);
}

// Waits until the explosion that an event of a cutscene has made is over.
int CSRTPlumeExplosionEventHandler::RS_update(float seconds)
{
    if (explosion_handle == -1)
        return 0;
    if (!RS_handleToObject(explosion_handle)) {
        explosion_handle = -1;
        return 0;
    }
    return 1;
}

// Makes the smoke of something that burns in a cutscene, for as long as the event lasts.
CSRTBurnSmokeEventHandler *RS_csrtBurnSmokeEventHandlerNew(CSRTChannel *channel, const CSEventMessage *event)
{
    CSRTBurnSmokeEventHandler *handler = new CSRTBurnSmokeEventHandler(channel);

    if (handler)
        handler->smoke_wait = 0.0f;
    return handler;
}

CSRTBurnSmokeEventHandler::~CSRTBurnSmokeEventHandler()
{
}

// Each of these makes what goes on for as long as an event of a cutscene: RS_csrtEventDispatch calls it when the event starts.
CSRTDepthOfFieldEventHandler *RS_csrtDepthOfFieldEventHandlerNew(CSRTChannel *channel, const CSEventMessage *event)
{
    return new CSRTDepthOfFieldEventHandler(channel);
}

CSRTDepthOfFieldEventHandler::~CSRTDepthOfFieldEventHandler()
{
}

// Updates the depth of field of a cutscene for one frame.
int CSRTDepthOfFieldEventHandler::RS_update(float seconds)
{
    const CSBlurValues *values = (const CSBlurValues *)channel->values;

    RS_csPlayerSetDepthOfField(channel->cutscene, channel->event->node, channel->is_on != 0, values->unk_0, values->unk_4);
    return channel->is_on != 0;
}

CSRTMotionBlurEventHandler *RS_csrtMotionBlurEventHandlerNew(CSRTChannel *channel, const CSEventMessage *event)
{
    return new CSRTMotionBlurEventHandler(channel);
}

CSRTMotionBlurEventHandler::~CSRTMotionBlurEventHandler()
{
}

// Updates the motion blur of a cutscene for one frame.
int CSRTMotionBlurEventHandler::RS_update(float seconds)
{
    const CSBlurValues *values = (const CSBlurValues *)channel->values;

    RS_csPlayerSetMotionBlur(channel->cutscene, channel->event->node, channel->is_on != 0, values->unk_0, values->unk_4);
    return channel->is_on != 0;
}

CSRTLayeredGroundFogEventHandler *RS_csrtLayeredGroundFogEventHandlerNew(CSRTChannel *channel, const CSEventMessage *event)
{
    return new CSRTLayeredGroundFogEventHandler(channel);
}

CSRTLayeredGroundFogEventHandler::~CSRTLayeredGroundFogEventHandler()
{
}

// Updates the fog on the ground in a cutscene for one frame.
int CSRTLayeredGroundFogEventHandler::RS_update(float seconds)
{
    const CSGroundFogValues *values = (const CSGroundFogValues *)channel->values;
    CSGroundFog fog;

    fog.max_intensity = values->max_intensity;
    fog.near_distance = values->near_distance;
    fog.far_distance = values->far_distance;
    fog.top_level = values->top_level;
    fog.bottom_level = values->bottom_level;
    fog.color.r = values->r;
    fog.color.g = values->g;
    fog.color.b = values->b;
    fog.color.a = 255;
    RS_csPlayerSetGroundFog(channel->cutscene, channel->event->node, channel->is_on != 0, &fog);
    return channel->is_on != 0;
}

// Lets the screen flash in a cutscene.
//
// Nothing goes on after it, so there is no handler.
CSRTEventHandler *RS_csrtScreenFlashStart(CSRTChannel *channel, const CSEventMessage *event)
{
    const CSColorValues *values = (const CSColorValues *)channel->values;
    Color color;

    color.r = values->r;
    color.g = values->g;
    color.b = values->b;
    color.a = values->a;
    RS_screenTintFlash(0, &color, values->seconds);
    return 0;
}

CSRTOverExposureEventHandler *RS_csrtOverExposureEventHandlerNew(CSRTChannel *channel, const CSEventMessage *event)
{
    return new CSRTOverExposureEventHandler(channel);
}

CSRTOverExposureEventHandler::~CSRTOverExposureEventHandler()
{
}

// Updates the overexposure of a cutscene's camera for one frame.
int CSRTOverExposureEventHandler::RS_update(float seconds)
{
    const CSColorValues *values = (const CSColorValues *)channel->values;
    Color color;

    color.r = values->r;
    color.g = values->g;
    color.b = values->b;
    color.a = values->a;
    RS_csPlayerSetOverExposure(channel->cutscene, channel->event->node, channel->is_on != 0, color);
    return channel->is_on != 0;
}

CSRTColorCorrectionEventHandler *RS_csrtColorCorrectionEventHandlerNew(CSRTChannel *channel, const CSEventMessage *event)
{
    return new CSRTColorCorrectionEventHandler(channel);
}

CSRTColorCorrectionEventHandler::~CSRTColorCorrectionEventHandler()
{
}

// Updates the color correction of a cutscene's camera for one frame.
int CSRTColorCorrectionEventHandler::RS_update(float seconds)
{
    const CSColorValues *values = (const CSColorValues *)channel->values;
    Color color;

    color.r = values->r;
    color.g = values->g;
    color.b = values->b;
    color.a = 128;
    RS_csPlayerSetColorCorrection(channel->cutscene, channel->event->node, channel->is_on != 0, color);
    return channel->is_on != 0;
}

CSRTScreenBrightnessEventHandler *RS_csrtScreenBrightnessEventHandlerNew(CSRTChannel *channel, const CSEventMessage *event)
{
    return new CSRTScreenBrightnessEventHandler(channel);
}

// Ends the change of the screen's brightness in a cutscene.
CSRTScreenBrightnessEventHandler::~CSRTScreenBrightnessEventHandler()
{
    channel->cutscene->brightness = channel->cutscene->usual_brightness;
}

// Sets the brightness of the screen in a cutscene, from black to the usual brightness.
int CSRTScreenBrightnessEventHandler::RS_update(float seconds)
{
    if (!channel->is_on)
        return 0;
    channel->cutscene->brightness = RS_clamp(*(const float *)channel->values, 0.0f, channel->cutscene->usual_brightness);
    return 1;
}

// Puts a picture over what a camera of a cutscene shows. Returns 0 if the event's camera does not exist.
CSRTVideoOverlayEventHandler *RS_csrtVideoOverlayEventHandlerNew(CSRTChannel *channel, const CSEventMessage *event)
{
    CSRTVideoOverlayEventHandler *handler = new CSRTVideoOverlayEventHandler(channel);

    if (handler) {
        handler->projection = RS_csProjectionCreate();
        if (!RS_csPlayerSetProjection(channel->cutscene, channel->event->node, handler->projection)) {
            delete handler;
            handler = 0;
        } else {
            handler->frames_left = 0;
            handler->is_shown = 1;
        }
    }
    return handler;
}

// Ends the video over a cutscene: its cameras don't show it any more.
CSRTVideoOverlayEventHandler::~CSRTVideoOverlayEventHandler()
{
    if (is_shown)
        RS_csPlayerSetProjection(channel->cutscene, channel->event->node, 0);
    delete projection;
}

// Updates the video over a cutscene for one frame. When the event ends the cameras stop to show it, and three frames later it is over.
int CSRTVideoOverlayEventHandler::RS_update(float seconds)
{
    if (!channel->is_on) {
        if (is_shown) {
            RS_csPlayerSetProjection(channel->cutscene, channel->event->node, 0);
            is_shown = 0;
            frames_left = 3;
        } else {
            return --frames_left != 0;
        }
    } else {
        const CSVideoOverlayValues *values = (const CSVideoOverlayValues *)channel->values;
        Color bright_color;
        Color tint;

        bright_color.r = values->bright_r;
        bright_color.g = values->bright_g;
        bright_color.b = values->bright_b;
        bright_color.a = values->bright_a;
        tint.r = values->tint_r;
        tint.g = values->tint_g;
        tint.b = values->tint_b;
        tint.a = 255;
        RS_csProjectionSetColors(projection, bright_color, tint);
    }
    return 1;
}

// Sets how dense the trees are while an event of a cutscene lasts (treeDensityOverwrite). Nothing goes on after it, so there is no handler.
CSRTEventHandler *RS_csrtSetTreeDensity(CSRTChannel *channel, const CSEventMessage *event)
{
    if (channel->is_on)
        RS_vegetationSetTreeDensity(((const CSNumberValues *)channel->values)->number);
    else
        RS_vegetationRestoreTreeDensity();
    return 0;
}

// Sets how the sky is drawn in a cutscene.
//
// Nothing goes on after it, so there is no handler.
CSRTEventHandler *RS_csrtSetSkyDrawMode(CSRTChannel *channel, const CSEventMessage *event)
{
    switch (((const CSNumberValues *)channel->values)->number) {
    case 0:
        current_game->sky_draw_mode = 0;
        break;
    case 1:
        current_game->sky_draw_mode = 1;
        break;
    default:
        current_game->sky_draw_mode = 0;
        break;
    }
    return 0;
}

// Removes the object that an event of a cutscene is for.
//
// Nothing goes on after it, so there is no handler.
CSRTEventHandler *RS_csrtDestroyActor(CSRTChannel *channel, const CSEventMessage *event)
{
    for (unsigned int i = 0; i < channel->cutscene->scene->actor_count; i++) {
        if (RS_csPlayerGetActorHandle(channel->cutscene, i) == channel->actor_handle) {
            RS_csPlayerDeactivateActor(channel->cutscene, i);
            break;
        }
    }
    return 0;
}

// Turns the debris that floats in space on or off in a cutscene (setSpaceDebrisMode). Nothing happens: the function that it calls is empty.
CSRTEventHandler *RS_csrtSetSpaceDebrisMode(CSRTChannel *channel, const CSEventMessage *event)
{
    fn_7F588A28(((const CSNumberValues *)channel->values)->number != 0);
    return 0;
}

CSRTFireCraftWeaponEventHandler *RS_csrtFireCraftWeaponEventHandlerNew(CSRTChannel *channel, const CSEventMessage *event)
{
    return new CSRTFireCraftWeaponEventHandler(channel);
}

// The event that lets a craft fire is over at once: the function that makes the handler has done all of it.
int CSRTFireCraftWeaponEventHandler::RS_update(float)
{
    return 0;
}

CSRTFireCraftWeaponEventHandler::~CSRTFireCraftWeaponEventHandler()
{
}

// Starts the text that scrolls into the distance in a cutscene.
CSRTStarwarsScrollerEventHandler *RS_csrtStarwarsScrollerEventHandlerNew(CSRTChannel *channel, const CSEventMessage *event)
{
    CSRTStarwarsScrollerEventHandler *handler = new CSRTStarwarsScrollerEventHandler(channel);

    if (handler) {
        int is_rebel_strike = 0;

        if (event->type == CUTEVENT_TYPE_starwarsScroller && ((const CSScrollerValues *)channel->values)->is_rebel_strike)
            is_rebel_strike = 1;

        OBJscroller *scroller = new OBJscroller(GRP_AI);

        if (scroller && scroller->RS_init(is_rebel_strike)) {
            handler->scroller_handle = scroller->handle;
            RS_csPlayerSetQuiet(channel->cutscene, 1);
        }
        channel->cutscene->flags |= CUTSCENE_HAS_SCROLLER;
    }
    return handler;
}

// Ends the scrolling text of a cutscene.
CSRTStarwarsScrollerEventHandler::~CSRTStarwarsScrollerEventHandler()
{
    channel->cutscene->flags &= ~CUTSCENE_HAS_SCROLLER;
    if (scroller_handle != -1)
        RS_objectRemoveByHandle(scroller_handle);
}

// Ends the credits of a cutscene, with their music.
CSRTCreditsScrollerEventHandler::~CSRTCreditsScrollerEventHandler()
{
    if (RS_creditsIsSinglePlayer() == 1)
        RS_eventTurnOff("mus_credits");
    else
        RS_eventTurnOff("mus_credits_coop");
    channel->cutscene->flags &= ~CUTSCENE_HAS_SCROLLER;
    if (credits_handle != -1)
        RS_objectRemoveByHandle(credits_handle);
}

// Waits for the end of the credits in a cutscene, or ends them when the cutscene is skipped.
int CSRTCreditsScrollerEventHandler::RS_update(float seconds)
{
    OBJcredits *credits = (OBJcredits *)RS_handleToObject(credits_handle);

    if (credits) {
        if (credits->is_finished || (channel->cutscene->flags & CUTSCENE_SKIPPED))
            RS_objectRemove(credits);
        else
            return 1;
    }
    credits_handle = -1;
    RS_csPlayerSetQuiet(channel->cutscene, 0);
    channel->cutscene->flags &= ~CUTSCENE_HAS_SCROLLER;
    return 0;
}

// The event that sets the video mode has no effect.
CSRTEventHandler *RS_csrtSetVideoMode(CSRTChannel *, const CSEventMessage *)
{
    return 0;
}

// The event is over: ends its smoke.
CSRTAtmosphereCrashSmokeExtended::~CSRTAtmosphereCrashSmokeExtended()
{
    PDLManager::RS_remove(smoke_handle);
}

// Makes the projectors of a level brighter or darker in a cutscene.
void RS_csrtProjectorFade(CSRTChannel *channel, const CSEventMessage *event)
{
    const CSProjectorValues *values = (const CSProjectorValues *)event->values;

    if (current_portals && current_portals->data->projectors)
        current_portals->data->projectors->RS_fadeAll(values->target, values->seconds);
}

// Gives the landscape back the number that a cutscene has set to 0.
CSRTWaterPlane::~CSRTWaterPlane()
{
    current_landscape->data->water_count = old_unk_188;
}

// Remembers a number of the landscape that is 0 while the event of a cutscene lasts.
CSRTWaterPlane *RS_csrtWaterPlaneNew(CSRTChannel *channel, const CSEventMessage *event)
{
    CSRTWaterPlane *handler = new CSRTWaterPlane(channel);

    if (!current_landscape || !current_landscape->data)
        handler->old_unk_188 = 0;
    else
        handler->old_unk_188 = current_landscape->data->water_count;
    return handler;
}

// Sets a number of the landscape to 0 when an event of a cutscene starts and back when it ends. The number is probably that of
// its water.
int CSRTWaterPlane::RS_update(float seconds)
{
    switch (channel->is_on) {
    case 2:
        current_landscape->data->water_count = old_unk_188;
        break;
    case 1:
        current_landscape->data->water_count = 0;
        break;
    }
    return 1;
}
