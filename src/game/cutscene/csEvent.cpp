// The class CSRTEventHandler.

class type_info;
#pragma implementation "CSRTEventHandler"

#include "cutscene/cutscene.h"
#include "levels/level.h"
#include "models/model.h"
#include "objects/object.h"
#include "shading/light_set.h"

// Prepares an event of a cutscene to be played: finds its values and its object.
void RS_csrtChannelInit(CSRTChannel *channel, const CSEvent *event, float time, CSPlayer *cutscene, const CSRTObjReference *actors,
                        unsigned int actor_count, const char *name)
{
    AnimState *model = RS_modelInstanceGetAnimation(cutscene->model);

    channel->cutscene = cutscene;
    channel->event = event;
    channel->time = time;
    channel->was_on = 0;
    channel->is_on = 0;
    channel->state = CS_EVENT_ON;
    channel->values = &RS_animGetTrackValues(model, 0)[channel->event->values_offset];
    channel->actor_handle = -1;
    channel->actor_node = 0xffff;

    unsigned int i;

    for (i = 0; i < actor_count; i++) {
        if (actors[i].info->node + 1 == channel->event->node) {
            channel->actor_handle = actors[i].handle;
            channel->actor_node = actors[i].info->node + 1;
            break;
        }
    }

    // No object is at the place of the event: takes the one that is at a place that it belongs to.
    if (channel->actor_handle == -1) {
        unsigned short nodes[64];
        int count = 64;

        RS_csPlayerGetParentNodes(channel->cutscene, nodes, &count, channel->event->node);
        for (unsigned int j = 0; j < count; j++) {
            for (i = 0; i < actor_count; i++) {
                if (actors[i].info->node + 1 == nodes[j])
                    break;
            }
            if (i != actor_count) {
                channel->actor_handle = actors[i].handle;
                channel->actor_node = actors[i].info->node + 1;
                break;
            }
        }
    }
    channel->first_handler = 0;
    if (*name)
        channel->name = name;
    else
        channel->name = 0;
}

// Looks whether an event of a cutscene starts or ends in this frame, sends it to its object or to the cutscene, and goes on with everything that an
// earlier one has started.
void RS_csrtChannelUpdate(CSRTChannel *channel, float time, float seconds)
{
    channel->is_on = channel->RS_happens(time);
    if (channel->is_on != channel->was_on) {
        if (channel->is_on)
            RS_csrtEventDispatch(channel, CS_EVENT_STARTS);
        else
            RS_csrtEventDispatch(channel, CS_EVENT_ENDS);
    } else if (channel->is_on) {
        RS_csrtEventDispatch(channel, CS_EVENT_GOES_ON);
    }
    channel->was_on = channel->is_on;
    channel->time = time;

    CSRTEventHandler *handler = channel->first_handler;

    while (handler) {
        CSRTEventHandler *next = handler->next;

        if (!handler->RS_update(seconds))
            delete handler;
        handler = next;
    }
}

// Hands an event of a cutscene on when it starts, ends or goes on: first to its object, and if that has no use for it to the function for this kind
// of event.
void RS_csrtEventDispatch(CSRTChannel *channel, int what)
{
    if (channel->event->type == CUTEVENT_TYPE_None)
        return;
    switch (what) {
    case CS_EVENT_STARTS:
        if (channel->state > CS_EVENT_ON)
            return;
        break;
    case CS_EVENT_ENDS:
        if (channel->state != CS_EVENT_OFF && channel->state != CS_EVENT_CHANGES)
            return;
        break;
    case CS_EVENT_GOES_ON:
        if (channel->state != CS_EVENT_OFF)
            return;
        break;
    }

    CSEventMessage event;

    event.type = channel->event->type;
    event.values = channel->values;
    event.is_on = channel->is_on;
    event.unk_2 = channel->actor_node;
    event.node = channel->event->node;
    if (channel->actor_handle != -1) {
        R3Object *object = RS_handleToObject(channel->actor_handle);

        if (!object)
            return;

        int is_done = 0;
        int state = object->RS_csSendEvent(&event, &is_done);

        if (state != CS_EVENT_KEEP_STATE)
            channel->state = state;
        if (is_done)
            return;
        switch (channel->event->type) {
        case CUTEVENT_TYPE_lodBias:
        case CUTEVENT_TYPE_shadowLODHighest:
        case CUTEVENT_TYPE_setLODBias:
        case CUTEVENT_TYPE_useHighestShadowLOD:
            break;
        case CUTEVENT_TYPE_fxExplosion:
            RS_csrtSpawnExplo(&event, channel->cutscene->model);
            break;
        case CUTSCENE_SOUND:
            RS_csrtAudioEventStart(channel, &event);
            channel->state = CS_EVENT_ON;
            break;
        case CUTEVENT_TYPE_destroyObject:
            RS_csrtDestroyActor(channel, &event);
            channel->state = CS_EVENT_ON;
            break;
        case CUTEVENT_TYPE_fxSmokeEmitter:
            RS_csrtSmokeEmitter(object, &object->transform, event.values, object->model_handle, event.unk_2);
            break;
        case CUTEVENT_TYPE_videoPrepare:
        case CUTEVENT_TYPE_videoBegin:
            channel->cutscene->flags |= CUTSCENE_ENDS_WITH_MOVIE;
            break;
        case CUTEVENT_TYPE_atmosphereCrashSmokeExtended:
            RS_csrtAtmosphereCrashSmokeExtendedNew(channel, &event);
            channel->state = CS_EVENT_ON;
            break;
        case CUTEVENT_TYPE_atmosphereCrashSmoke:
            RS_csrtSmokeTrailEventHandlerNew(channel, &event);
            channel->state = CS_EVENT_ON;
            break;
        case CUTEVENT_TYPE_deactivateCutsceneObject:
            RS_csrtDestroyActor(channel, &event);
            channel->state = CS_EVENT_ON;
            break;
        case CUTEVENT_TYPE_fireCraftWeapon:
            RS_csrtFireCraftWeaponEventHandlerNew(channel, &event);
            channel->state = CS_EVENT_ON;
            break;
        }
    } else {
        switch (channel->event->type) {
        case CUTSCENE_LASER:
            RS_csrtLaserFireEventHandlerNew(channel, &event);
            break;
        case CUTSCENE_SOUND:
            RS_csrtAudioEventStart(channel, &event);
            break;
        default:
            switch (channel->event->type) {
            case CUTEVENT_TYPE_layeredFog: {
                const CSLayeredFogValues *values = (const CSLayeredFogValues *)event.values;
                CSGroundFogValues new_values;

                new_values.far_distance = values->far_distance;
                new_values.near_distance = values->near_distance;
                new_values.top_level = values->top_level;
                new_values.bottom_level = values->bottom_level;
                new_values.max_intensity = 255;
                new_values.r = values->r;
                new_values.g = values->g;
                new_values.b = values->b;
                event.type = CUTEVENT_TYPE_layeredGroundFog;
                event.values = &new_values;
                RS_csrtLayeredGroundFogEventHandlerNew(channel, &event);
                channel->state = CS_EVENT_ON;
                break;
            }
            case CUTEVENT_TYPE_fxExplosion:
                RS_csrtSpawnExplo(&event, channel->cutscene->model);
                break;
            case CUTEVENT_TYPE_fadeScreen: {
                float brightness = *(const float *)event.values;

                event.type = CUTEVENT_TYPE_screenBrightness;
                event.values = &brightness;
                RS_csrtScreenBrightnessEventHandlerNew(channel, &event);
                channel->state = CS_EVENT_ON;
                break;
            }
            case CUTEVENT_TYPE_useLevelLights:
                RS_csrtSetLevelLights(channel->cutscene, ((const CSNumberValues *)channel->values)->number != 0);
                channel->state = CS_EVENT_ON;
                break;
            case CUTEVENT_TYPE_useCutsceneLights:
                RS_csrtSetCutsceneLights(channel->cutscene, ((const CSNumberValues *)channel->values)->number != 0);
                channel->state = CS_EVENT_ON;
                break;
            case CUTEVENT_TYPE_lightSabre:
                RS_csrtLightSaberEventHandlerNew(channel, &event);
                break;
            case CUTEVENT_TYPE_sparkExplo:
                RS_csrtSparkExplosionEventHandlerNew(channel, &event);
                channel->state = CS_EVENT_ON;
                break;
            case CUTEVENT_TYPE_plumeExplo:
                RS_csrtPlumeExplosionEventHandlerNew(channel, &event);
                channel->state = CS_EVENT_ON;
                break;
            case CUTEVENT_TYPE_atmosphereBurnSmoke:
                RS_csrtBurnSmokeEventHandlerNew(channel, &event);
                channel->state = CS_EVENT_ON;
                break;
            case CUTEVENT_TYPE_enableDepthOfField:
                // The level Dantooine is without it.
                if (!dynamic_cast<LEVEL_L_02_Dantooine *>(current_level))
                    RS_csrtDepthOfFieldEventHandlerNew(channel, &event);
                channel->state = channel->is_on ? CS_EVENT_CHANGES : CS_EVENT_ON;
                break;
            case CUTEVENT_TYPE_enableMotionBlur:
                RS_csrtMotionBlurEventHandlerNew(channel, &event);
                channel->state = CS_EVENT_ON;
                break;
            case CUTEVENT_TYPE_layeredGroundFog:
                RS_csrtLayeredGroundFogEventHandlerNew(channel, &event);
                channel->state = CS_EVENT_ON;
                break;
            case CUTEVENT_TYPE_harveyExplosion:
                RS_csrtExplosionBurst(channel, &event);
                channel->state = CS_EVENT_ON;
                break;
            case CUTEVENT_TYPE_dust:
                RS_csrtRandomDebrisFX(channel, &event);
                channel->state = CS_EVENT_ON;
                break;
            case CUTEVENT_TYPE_screenFlash:
                RS_csrtScreenFlashStart(channel, &event);
                channel->state = CS_EVENT_ON;
                break;
            case CUTEVENT_TYPE_flashScreen:
                RS_csrtScreenFlashStart(channel, &event);
                channel->state = CS_EVENT_ON;
                break;
            case CUTEVENT_TYPE_overExposure:
                RS_csrtOverExposureEventHandlerNew(channel, &event);
                channel->state = CS_EVENT_ON;
                break;
            case CUTEVENT_TYPE_colorCorrection:
                RS_csrtColorCorrectionEventHandlerNew(channel, &event);
                channel->state = CS_EVENT_ON;
                break;
            case CUTEVENT_TYPE_screenBrightness:
                RS_csrtScreenBrightnessEventHandlerNew(channel, &event);
                channel->state = CS_EVENT_ON;
                break;
            case CUTEVENT_TYPE_videoOverlayFX:
                RS_csrtVideoOverlayEventHandlerNew(channel, &event);
                channel->state = CS_EVENT_ON;
                break;
            case CUTEVENT_TYPE_treeDensityOverwrite:
                RS_csrtSetTreeDensity(channel, &event);
                channel->state = channel->is_on ? CS_EVENT_CHANGES : CS_EVENT_ON;
                break;
            case CUTEVENT_TYPE_setWorldDrawEnable:
                RS_csrtSetWorldDraw(channel, &event);
                channel->state = CS_EVENT_ON;
                break;
            case CUTEVENT_TYPE_setSkyDrawMode:
                RS_csrtSetSkyDrawMode(channel, &event);
                channel->state = CS_EVENT_ON;
                break;
            case CUTEVENT_TYPE_setSpaceDebrisMode:
                RS_csrtSetSpaceDebrisMode(channel, &event);
                channel->state = CS_EVENT_ON;
                break;
            case CUTEVENT_TYPE_introStarwarsScroller:
            case CUTEVENT_TYPE_starwarsScroller:
                RS_csrtStarwarsScrollerEventHandlerNew(channel, &event);
                channel->state = CS_EVENT_ON;
                break;
            case CUTEVENT_TYPE_extroStarwarsScroller:
                RS_csrtCreditsScrollerEventHandlerNew(channel, &event);
                channel->state = CS_EVENT_ON;
                break;
            case CUTEVENT_TYPE_lightScattering:
            case CUTEVENT_TYPE_lightScatteringEx:
                RS_csrtLightScatteringOff(channel, &event);
                channel->state = CS_EVENT_ON;
                break;
            case CUTEVENT_TYPE_levelSmokeEffects:
                channel->state = CS_EVENT_ON;
                break;
            case CUTEVENT_TYPE_videoMode:
                RS_csrtSetVideoMode(channel, &event);
                channel->state = CS_EVENT_ON;
                break;
            case CUTEVENT_TYPE_setSpace: {
                const CSSpaceValues *values = (const CSSpaceValues *)event.values;

                if (values) {
                    RS_csrtSetHasGravity(channel->cutscene, values->has_gravity != 0);
                    RS_csrtSetInSpace(channel->cutscene, values->is_in_space != 0);
                }
                channel->state = CS_EVENT_ON;
                break;
            }
            case CUTEVENT_TYPE_setFog: {
                const CSFogValues *values = (const CSFogValues *)event.values;

                if (values) {
                    if (!values->is_new) {
                        RS_csrtSetFog(channel->cutscene, 0);
                    } else {
                        Color color = { 0, 0, 0, 0 };

                        color.r = (u8)(values->r * 255.0f);
                        color.g = (u8)(values->g * 255.0f);
                        color.b = (u8)(values->b * 255.0f);
                        color.a = (u8)(values->a * 255.0f);
                        RS_csPlayerReplaceFog(channel->cutscene, values->type, values->start, values->end, &color);
                    }
                }
                channel->state = CS_EVENT_ON;
                break;
            }
            case CUTEVENT_TYPE_vfxWater:
                RS_csrtWaterSplash(channel, &event);
                channel->state = CS_EVENT_ON;
                break;
            case CUTEVENT_TYPE_atmosphereCrashSmokeExtended:
                RS_csrtAtmosphereCrashSmokeExtendedNew(channel, &event);
                channel->state = CS_EVENT_ON;
                break;
            case CUTEVENT_TYPE_fadeProjectors:
                RS_csrtProjectorFade(channel, &event);
                channel->state = CS_EVENT_ON;
                break;
            case CUTEVENT_TYPE_waterPlane:
                RS_csrtWaterPlaneNew(channel, &event);
                channel->state = channel->is_on == 1 ? CS_EVENT_CHANGES : CS_EVENT_ON;
                break;
            case CUTEVENT_TYPE_forceTwoXLighting: {
                LightSet *light_set = RS_lightSetGet(1);

                if (light_set) {
                    switch (channel->is_on) {
                    case 1:
                        light_set->flags |= LIGHT_SET_SCALE_2;
                        light_set->flags &= ~LIGHT_SET_OVERBRIGHT;
                        channel->state = CS_EVENT_CHANGES;
                        break;
                    case 2:
                        light_set->flags |= LIGHT_SET_OVERBRIGHT;
                        light_set->flags &= ~LIGHT_SET_SCALE_2;
                        channel->state = CS_EVENT_ON;
                        break;
                    }
                } else {
                    channel->state = CS_EVENT_UNUSED;
                }
                break;
            }
            }
            break;
        }
    }
}

// Where a part of a cutscene's model is, standing still. The numbers of its nodes start at 1; 0 stands for the middle of the level.
void RS_csrtGetNodeTransform(Transform *result, int model, int node)
{
    if (!node) {
        RS_transformReset(result);
    } else {
        RS_transformFromMtx(result, *RS_modelInstanceGetNodeMatrix(model, node - 1, 0));
        result->velocity.RS_clear();
        result->speed = 0.0f;
    }
}

// Constructor of something that goes on for a while in a cutscene: it becomes the first one of its channel's list.
CSRTEventHandler::CSRTEventHandler(CSRTChannel *channel)
{
    this->channel = channel;
    next = channel->first_handler;
    if (next)
        next->previous = this;
    previous = 0;
    this->channel->first_handler = this;
}

// Destructor of what an event of a cutscene has started: takes it out of its channel's list.
CSRTEventHandler::~CSRTEventHandler()
{
    if (previous)
        previous->next = next;
    else
        channel->first_handler = next;
    if (next)
        next->previous = previous;
}

// Destructor of an event of a cutscene that is played: ends everything that still goes on after it.
CSRTChannel::~CSRTChannel()
{
    while (first_handler)
        delete first_handler;
}
