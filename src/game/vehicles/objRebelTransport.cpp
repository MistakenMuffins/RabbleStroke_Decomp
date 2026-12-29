// The classes OBJrebelTransport and OBJrebelTransportAI.

class type_info;
#pragma implementation "OBJrebelTransport"
#pragma implementation "OBJrebelTransportAI"

#include "audio/events.h"
#include "characters/character.h"
#include "effects/effect.h"
#include "effects/engine_glow.h"
#include "effects/impact.h"
#include "globals.h"
#include "objects/object.h"
#include "scripts/script.h"
#include "stdlib.h"
#include "vehicles/rebel_transport_effects.h"

extern const EngineGlows rebel_transport_engine_glows;

// The effects on the engines of a rebel transport.
FXPARAM_FIRE_SMOKE fxparam_rebel_transport_trail_small_flt = {
    pPrio: 0, pProtected: true, pAttached: true, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: "eng_small_01",
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 1.0f, 1.0f}, sizeOfPool: 96, numParticlesMin: -1, numParticlesMax: -1, releasePerSecMin: 60.0f,
    releasePerSecMax: 60.0f, lightRadius: 0.0f, lightSetting: 0, emitRadiusMin: 0.0f, emitRadiusMax: 0.0f, emitAngleMin: 0.0f,
    emitAngleMax: 0.0f, emitOutwardOnly: 0, emitSpeedMin: 0.0f, emitSpeedMax: 0.0f, emitSizeMin: 3.0f, emitSizeMax: 5.0f, sizeSquishMin: 0.8f,
    sizeSquishMax: 1.2f, rotMinDPS: 12, rotMaxDPS: 20, fireAnimTimeScaleMin: 2.0f, fireAnimTimeScaleMax: 3.0f, fireSizeGrowMin: 0.0f,
    fireSizeGrowMax: 0.0f, fireTint: {{255, 230, 230, 255}, {230, 230, 230, 255}}, smokeAnimTimeScaleMin: 0.8f, smokeAnimTimeScaleMax: 0.8f,
    smokeSizeGrowMin: 3.0f, smokeSizeGrowMax: 10.0f, smokeSizeAscendMin: 1.0f, smokeSizeAscendMax: 2.0f,
    smokeTintS: {{86, 86, 86, 0}, {29, 4, 2, 0}}, smokeTintE: {{79, 79, 79, 0}, {97, 97, 97, 0}}, smokeTintSpeedMin: 6.0f,
    smokeTintSpeedMax: 6.0f, smokeAlphaMin: 64, smokeAlphaMax: 160, smokeAlphaFadeSpeedMin: 0.0f, smokeAlphaFadeSpeedMax: 0.0f,
    renderExploFirstFrame: 4.0f, renderExploTransitionFrame: 14.0f, renderExploLastFrame: 32.0f, renderSmokeTransitionScale: 0.7f,
};

FXPARAM_FIRE_SMOKE fxparam_rebel_transport_trail_big_flt = {
    pPrio: 0, pProtected: true, pAttached: true, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: "eng_big_01",
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 1.0f, 1.0f}, sizeOfPool: 96, numParticlesMin: -1, numParticlesMax: -1, releasePerSecMin: 60.0f,
    releasePerSecMax: 60.0f, lightRadius: 0.0f, lightSetting: 0, emitRadiusMin: 0.0f, emitRadiusMax: 0.0f, emitAngleMin: 0.0f,
    emitAngleMax: 0.0f, emitOutwardOnly: 0, emitSpeedMin: 0.0f, emitSpeedMax: 0.0f, emitSizeMin: 8.0f, emitSizeMax: 12.0f, sizeSquishMin: 0.8f,
    sizeSquishMax: 1.2f, rotMinDPS: 12, rotMaxDPS: 20, fireAnimTimeScaleMin: 2.0f, fireAnimTimeScaleMax: 3.0f, fireSizeGrowMin: 0.0f,
    fireSizeGrowMax: 0.0f, fireTint: {{255, 230, 230, 255}, {230, 230, 230, 255}}, smokeAnimTimeScaleMin: 0.8f, smokeAnimTimeScaleMax: 0.8f,
    smokeSizeGrowMin: 3.0f, smokeSizeGrowMax: 10.0f, smokeSizeAscendMin: 0.0f, smokeSizeAscendMax: 0.0f,
    smokeTintS: {{86, 86, 86, 0}, {29, 4, 2, 0}}, smokeTintE: {{8, 8, 8, 0}, {43, 43, 43, 0}}, smokeTintSpeedMin: 6.0f, smokeTintSpeedMax: 6.0f,
    smokeAlphaMin: 64, smokeAlphaMax: 160, smokeAlphaFadeSpeedMin: 150.0f, smokeAlphaFadeSpeedMax: 300.0f, renderExploFirstFrame: 4.0f,
    renderExploTransitionFrame: 14.0f, renderExploLastFrame: 32.0f, renderSmokeTransitionScale: 0.7f,
};

FXPARAM_EXPLO_AT_OBJ_CENTER fxparam_rebel_transport_trail_big_xplo = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: "eng_big_03", atBSphereCenter: false, minCount: 2,
    maxCount: 4, minScatterRadiusScale: 0.0f, maxScatterRadiusScale: 0.0f, minDiameterScale: 0.8f, diameterRndAddScale: 0.0f, speedScale: 0.6f,
    speedScaleRndAdd: 0.5f, rotMinDPS: 12, rotMaxDPS: 20, startDelay: -0.1f, createLight: true, createDetail: false, createGlowSingle: true,
    createGlowEvery: false,
};

FXPARAM_EXPLO_AT_OBJ_CENTER fxparam_rebel_transport_trail_small_xplo = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: "eng_small_03", atBSphereCenter: false,
    minCount: 2, maxCount: 4, minScatterRadiusScale: 0.0f, maxScatterRadiusScale: 0.02f, minDiameterScale: 0.4f, diameterRndAddScale: 0.0f,
    speedScale: 1.0f, speedScaleRndAdd: 0.5f, rotMinDPS: 12, rotMaxDPS: 20, startDelay: -0.1f, createLight: true, createDetail: false,
    createGlowSingle: true, createGlowEvery: false,
};

FXPARAM_FIRE_SMOKE fxparam_rebel_transport_fire_small_flt = {
    pPrio: 0, pProtected: true, pAttached: true, pOffset: VEC3(0.0f, 0.0f, 1.0f), pLocName: "eng_small_02",
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 4.0f, 1.0f}, sizeOfPool: 96, numParticlesMin: -1, numParticlesMax: -1, releasePerSecMin: 60.0f,
    releasePerSecMax: 60.0f, lightRadius: 8.0f, lightSetting: 0, emitRadiusMin: 0.0f, emitRadiusMax: 0.0f, emitAngleMin: 0.0f,
    emitAngleMax: 0.0f, emitOutwardOnly: 0, emitSpeedMin: 0.0f, emitSpeedMax: 0.0f, emitSizeMin: 3.0f, emitSizeMax: 5.0f, sizeSquishMin: 0.8f,
    sizeSquishMax: 1.2f, rotMinDPS: 12, rotMaxDPS: 20, fireAnimTimeScaleMin: 1.0f, fireAnimTimeScaleMax: 1.0f, fireSizeGrowMin: 0.0f,
    fireSizeGrowMax: 0.0f, fireTint: {{255, 230, 230, 255}, {230, 230, 230, 255}}, smokeAnimTimeScaleMin: 0.8f, smokeAnimTimeScaleMax: 0.8f,
    smokeSizeGrowMin: 0.0f, smokeSizeGrowMax: 0.0f, smokeSizeAscendMin: 1.0f, smokeSizeAscendMax: 2.0f,
    smokeTintS: {{86, 86, 86, 0}, {29, 4, 2, 0}}, smokeTintE: {{79, 79, 79, 0}, {97, 97, 97, 0}}, smokeTintSpeedMin: 6.0f,
    smokeTintSpeedMax: 6.0f, smokeAlphaMin: 64, smokeAlphaMax: 160, smokeAlphaFadeSpeedMin: 0.0f, smokeAlphaFadeSpeedMax: 0.0f,
    renderExploFirstFrame: 4.0f, renderExploTransitionFrame: 14.0f, renderExploLastFrame: 32.0f, renderSmokeTransitionScale: 0.0f,
};

FXPARAM_Smoke fxparam_rebel_transport_smoke_small_flt = {
    pPrio: 0, pProtected: true, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0, bsphere: {VEC3(0.0f, 32.0f, 0.0f), 30.0f, 1.0f},
    lod: {{4200.0f, 6300.0f, 8250.0f}}, startsAtHit: false, isUpright: 0, blend: true, additiveBlend: 0, sizeOfPool: 128, numParticles: -1,
    preRollSec: 0.0f, emitRadiusMin: 0.0f, emitRadiusMax: 0.1f, emitAngleMin: 0.8f, emitAngleMax: 7.0f, releasePerSec: 5.0f,
    releasePerSecVariation: 0.5f, releaseDecrease: 0.0f, releaseDecreaseVariation: 0.0f, lifeTime: 3.0f, lifeTimeVariation: 1.0f, size: 3.0f,
    sizeVariation: 0.9f, sizeScale: 1.0f, sizeScaleGrow: 0.0f, endSize: 4.0f, endSizeVariation: 0.0f, sizeSquish: 0.8f, unk_9c: 1.2f,
    speed: 5.0f, speedVariation: 0.1f, riseMin: 0.0f, riseMax: 0.0f, frameSpeed: 1.0f, frameSpeedVariation: 0.4f, rotMinDPS: 12, rotMaxDPS: 40,
    alphaDecrease: 3.0f, stopsLoopingEarly: 0, colors: {{16, 15, 15, 41}, {0, 0, 0, 68}}, withHeat: 0, useOffset: true,
    attachOffset: VEC3(0.0f, 0.0f, 0.0f), attachPartName: "eng_small_02", attachToObject: true, stopsWithoutOwner: 1,
};

FXPARAM_FIRE_SMOKE fxparam_rebel_transport_trail_small_space = {
    pPrio: 0, pProtected: true, pAttached: true, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: "eng_small_02",
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 2.0f, 1.0f}, sizeOfPool: 96, numParticlesMin: -1, numParticlesMax: -1, releasePerSecMin: 60.0f,
    releasePerSecMax: 60.0f, lightRadius: 0.0f, lightSetting: 0, emitRadiusMin: 0.0f, emitRadiusMax: 0.0f, emitAngleMin: 0.0f,
    emitAngleMax: 0.0f, emitOutwardOnly: 0, emitSpeedMin: 15.0f, emitSpeedMax: 18.0f, emitSizeMin: 3.0f, emitSizeMax: 5.0f, sizeSquishMin: 0.8f,
    sizeSquishMax: 1.2f, rotMinDPS: 12, rotMaxDPS: 20, fireAnimTimeScaleMin: 0.9f, fireAnimTimeScaleMax: 1.1f, fireSizeGrowMin: 0.0f,
    fireSizeGrowMax: 0.0f, fireTint: {{255, 230, 230, 255}, {230, 230, 230, 255}}, smokeAnimTimeScaleMin: 0.8f, smokeAnimTimeScaleMax: 0.8f,
    smokeSizeGrowMin: 0.0f, smokeSizeGrowMax: 0.0f, smokeSizeAscendMin: 1.0f, smokeSizeAscendMax: 2.0f,
    smokeTintS: {{86, 86, 86, 0}, {29, 4, 2, 0}}, smokeTintE: {{79, 79, 79, 0}, {97, 97, 97, 0}}, smokeTintSpeedMin: 6.0f,
    smokeTintSpeedMax: 6.0f, smokeAlphaMin: 64, smokeAlphaMax: 160, smokeAlphaFadeSpeedMin: 0.0f, smokeAlphaFadeSpeedMax: 0.0f,
    renderExploFirstFrame: 0.0f, renderExploTransitionFrame: 14.0f, renderExploLastFrame: 37.0f, renderSmokeTransitionScale: 0.0f,
};

FXPARAM_FIRE_SMOKE fxparam_rebel_transport_trail_big_space = {
    pPrio: 0, pProtected: true, pAttached: true, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: "eng_big_04",
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 2.0f, 1.0f}, sizeOfPool: 96, numParticlesMin: -1, numParticlesMax: -1, releasePerSecMin: 30.0f,
    releasePerSecMax: 36.0f, lightRadius: 0.0f, lightSetting: 0, emitRadiusMin: 0.0f, emitRadiusMax: 0.0f, emitAngleMin: 0.0f,
    emitAngleMax: 0.0f, emitOutwardOnly: 0, emitSpeedMin: 20.0f, emitSpeedMax: 25.0f, emitSizeMin: 8.0f, emitSizeMax: 12.0f, sizeSquishMin: 0.8f,
    sizeSquishMax: 1.2f, rotMinDPS: 12, rotMaxDPS: 20, fireAnimTimeScaleMin: 0.9f, fireAnimTimeScaleMax: 1.1f, fireSizeGrowMin: 0.0f,
    fireSizeGrowMax: 0.0f, fireTint: {{255, 230, 230, 255}, {230, 230, 230, 255}}, smokeAnimTimeScaleMin: 0.8f, smokeAnimTimeScaleMax: 0.8f,
    smokeSizeGrowMin: 0.0f, smokeSizeGrowMax: 0.0f, smokeSizeAscendMin: 0.0f, smokeSizeAscendMax: 0.0f,
    smokeTintS: {{86, 86, 86, 0}, {29, 4, 2, 0}}, smokeTintE: {{8, 8, 8, 0}, {43, 43, 43, 0}}, smokeTintSpeedMin: 6.0f, smokeTintSpeedMax: 6.0f,
    smokeAlphaMin: 64, smokeAlphaMax: 160, smokeAlphaFadeSpeedMin: 150.0f, smokeAlphaFadeSpeedMax: 300.0f, renderExploFirstFrame: 0.0f,
    renderExploTransitionFrame: 14.0f, renderExploLastFrame: 37.0f, renderSmokeTransitionScale: 0.0f,
};

// How much of its health an object still has, as a part of all.
inline float RS_getHealthShare(const R3Object *object)
{
    return object->max_health > 0 ? (float)object->health / (float)object->max_health : 1.0f;
}

// Lets the engines of a rebel transport burn, one after the other, when it has lost enough of its health.
void RS_rebelTransportUpdateFires(OBJrebelTransport *transport)
{
    switch (transport->damage) {
    case TRANSPORT_WHOLE:
        if (RS_getHealthShare(transport) < 0.5f) {
            transport->damage = TRANSPORT_DAMAGE_1;
            RS_rebelTransportBurnEngine(transport, 0);
        }
        break;
    case TRANSPORT_DAMAGE_1:
        if (RS_getHealthShare(transport) < 0.3f) {
            transport->damage = TRANSPORT_DAMAGE_2;
            RS_rebelTransportBurnEngine(transport, 0);
        }
        break;
    case TRANSPORT_DAMAGE_2:
        if (RS_getHealthShare(transport) < 0.25f) {
            transport->damage = TRANSPORT_DAMAGE_3;
            RS_rebelTransportBurnEngine(transport, 1);
            if (RS_randIntMax(100) < 50)
                RS_rebelTransportBurnEngine(transport, RS_randIntMax(100) < 50);
        }
        break;
    case TRANSPORT_DAMAGE_3:
        if (RS_getHealthShare(transport) < 0.1f) {
            transport->damage = TRANSPORT_DAMAGE_4;
            RS_rebelTransportBurnEngine(transport, 1);
        }
        break;
    }
}

// Lets one more engine of a rebel transport burn, picked at random among the four big ones or the six small ones. A ship that stands only gets fire
// and smoke at a small one.
void RS_rebelTransportBurnEngine(OBJrebelTransport *transport, int is_big)
{
    int engine;
    int effect;

    if (transport->fire_count >= MAX_TRANSPORT_FIRES)
        return;
    if (!(transport->RS_seeTransform().speed > 0.0f))
        is_big = 0;

    if (is_big) {
        do {
            engine = RS_randIntMax(3);
        } while (transport->burning_big_engines >> engine & 1);
        sprintf(transport->fires[transport->fire_count].node_name, "eng_big_0%ld", engine + 1);
        transport->fires[transport->fire_count].is_big = 1;
        if (current_game->in_space) {
            fxparam_rebel_transport_trail_big_space.pLocName = transport->fires[transport->fire_count].node_name;
            effect = RS_fxSpawnFireSmoke(transport, EffectPlace(transport), &fxparam_rebel_transport_trail_big_space, 0, 1);
        } else {
            fxparam_rebel_transport_trail_big_flt.pLocName = transport->fires[transport->fire_count].node_name;
            effect = RS_fxSpawnFireSmoke(transport, EffectPlace(transport), &fxparam_rebel_transport_trail_big_flt, 0, 0);
        }
        if (effect != -1) {
            fxparam_rebel_transport_trail_big_xplo.pLocName = transport->fires[transport->fire_count].node_name;
            RS_fxSpawnExplosions(transport, EffectPlace(transport), &fxparam_rebel_transport_trail_big_xplo, 0);
            transport->burning_big_engines |= 1 << engine;
            transport->fires[transport->fire_count].effect = effect;
            transport->fire_count++;
        }
    } else {
        do {
            engine = RS_randIntMax(5);
        } while (transport->burning_small_engines >> engine & 1);
        sprintf(transport->fires[transport->fire_count].node_name, "eng_small_0%ld", engine + 1);
        transport->fires[transport->fire_count].is_big = 0;
        if (transport->RS_seeTransform().speed > 0.0f) {
            if (current_game->in_space) {
                fxparam_rebel_transport_trail_small_space.pLocName = transport->fires[transport->fire_count].node_name;
                effect = RS_fxSpawnFireSmoke(transport, EffectPlace(transport), &fxparam_rebel_transport_trail_small_space, 0, 1);
            } else {
                fxparam_rebel_transport_trail_small_flt.pLocName = transport->fires[transport->fire_count].node_name;
                effect = RS_fxSpawnFireSmoke(transport, EffectPlace(transport), &fxparam_rebel_transport_trail_small_flt, 0, 0);
            }
        } else {
            fxparam_rebel_transport_fire_small_flt.pLocName = transport->fires[transport->fire_count].node_name;
            transport->fires[transport->fire_count].smoke = RS_fxSpawnFireSmoke(transport, EffectPlace(transport),
                &fxparam_rebel_transport_fire_small_flt, 0, 0);
            fxparam_rebel_transport_smoke_small_flt.attachPartName = transport->fires[transport->fire_count].node_name;
            effect = RS_fxSpawnSmoke(transport, EffectPlace(transport), &fxparam_rebel_transport_smoke_small_flt, 0);
        }
        if (effect != -1) {
            fxparam_rebel_transport_trail_small_xplo.pLocName = transport->fires[transport->fire_count].node_name;
            RS_fxSpawnExplosions(transport, EffectPlace(transport), &fxparam_rebel_transport_trail_small_xplo, 0);
            transport->burning_small_engines |= 1 << engine;
            transport->fires[transport->fire_count].effect = effect;
            transport->fire_count++;
        }
    }
}

// Sets up a rebel transport that the computer controls. With a braking time below 0 it stands on the ground at first.
void OBJrebelTransportAI::RS_initFromLevel(L3DrebelTransport *l3d_obj)
{
    RS_setUpTransport(this);
    RS_aiInit(l3d_obj, AI_SETS_ALL, 0);
    RS_modelInstanceUpdatePose(model_handle);
    RS_objectAddType(this, GRP_AI_AVOID);
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
    leave_flag = RS_getFlagNumber(l3d_obj->leave_flag);
    braking_time = l3d_obj->braking_time;
    acceleration_time = l3d_obj->acceleration_time;
    landed_time = l3d_obj->landed_time;
    if (path)
        landing_place = RS_pathDistanceOfLink(path, l3d_obj->landing_event);
    else
        landing_place = 0.0f;
    if (braking_time >= 0.0f)
        landing_state = TRANSPORT_ON_ITS_WAY;
    else {
        landing_state = TRANSPORT_LANDED;
        height = RS_getLandedHeight(RS_seeTransform(), RS_changeTransform());
        RS_applyTransform();
        way_speed = path->speed;
        RS_pathSetSpeedTarget(path, 0.0f, 0.0f, 0);
    }
    has_left = 0;
}

// Faster and faster, up to 18.
static inline void RS_speedUp(OBJrebelTransportAI *transport)
{
    if (transport->height_speed != 18.0f) {
        transport->height_speed += frame_seconds * 5.0f;
        if (transport->height_speed > 18.0f)
            transport->height_speed = 18.0f;
    }
}

// Updates a rebel transport that the computer controls for one frame. It can land at a place of its line, wait there and take off again.
void OBJrebelTransportAI::RS_update()
{
    RS_updateEngine(frame_seconds);
    RS_rebelTransportUpdateFires(this);
    RS_aiUpdate(frame_seconds);
    AIMOVE &move = *this;
    if (move.control != 0)
        return;
    const Transform &place = RS_seeTransform();
    if (place.speed > 500.0f && !has_left) {
        RS_eventPlayAtObject(*this, "ship_goto_hyperspace");
        has_left = 1;
    }

    switch (landing_state) {
    case TRANSPORT_ON_ITS_WAY:
        if (landing_place == -1.0f)
            break;
        if (path->distance > landing_place - braking_time * path->speed) {
            landing_state = TRANSPORT_LANDS;
            way_speed = path->speed;
            RS_pathSetSpeedTarget(path, 0.0f, landing_place, 1);
            height_speed = 0.0f;
            height = -10000.0f;
        }
        break;
    case TRANSPORT_LANDS:
        if (place.speed <= 12.0f) {
            if (height == -10000.0f)
                height = place.position.u.values[1];
            Transform &moved = RS_changeTransform();
            float landed_height = RS_getLandedHeight(place, moved);
            float distance = height - landed_height;
            if (distance < 50.0f) {
                height_speed = distance / 50.0f * 18.0f;
                if (height_speed < 1.0f)
                    height_speed = 1.0f;
            } else
                RS_speedUp(this);
            height -= height_speed * frame_seconds;
            if (height <= landed_height) {
                height = landed_height;
                landing_state = TRANSPORT_LANDED;
            }
            moved.position.u.values[1] = height;
        }
        break;
    case TRANSPORT_LANDED:
        RS_changeTransform().position.u.values[1] = height;
        // Either its time is over, or its flag is set.
        if (leave_flag == 0 ? (landed_time -= frame_seconds) <= 0.0f
            : leave_flag & 0x80 ? RS_isHighFlagSet(leave_flag)
            : RS_isFlagSet(leave_flag))
            landing_state = TRANSPORT_TAKES_OFF;
        break;
    case TRANSPORT_TAKES_OFF:
        RS_changeTransform().position.u.values[1] = height;
        landing_state = TRANSPORT_RISES;
        height_speed = 0.0f;
        break;
    case TRANSPORT_RISES:
        RS_speedUp(this);
        height += height_speed * frame_seconds;
        if (way_speed != -1.0f && height > place.position.u.values[1] - 10.0f) {
            RS_pathSetSpeedTarget(path, way_speed, acceleration_time, 0);
            way_speed = -1.0f;
        }
        if (way_speed == -1.0f)
            landing_state = TRANSPORT_LEAVES;
        if (height < place.position.u.values[1])
            RS_changeTransform().position.u.values[1] = height;
        else
            landing_state = TRANSPORT_LEAVES;
        break;
    case TRANSPORT_LEAVES:
        break;
    }
}

const EngineGlows *OBJrebelTransport::RS_getEngineGlows()
{
    return &rebel_transport_engine_glows;
}

OBJrebelTransport *OBJrebelTransport::RS_create(int type)
{
    return new OBJrebelTransport(type);
}

void OBJrebelTransport::RS_delete()
{
    RS_free();
    delete this;
}

// Sets up a rebel transport, without its AI: none of its engines burns.
void OBJrebelTransport::RS_init()
{
    RS_setUpTransport(this);
}

void OBJrebelTransport::RS_free()
{
    RS_setSoundOn(0);
    if (model_handle) {
        RS_modelInstanceRemove(model_handle);
        model_handle = 0;
    }
}

// Updates a rebel transport for one frame: its engine, and the fires on it.
void OBJrebelTransport::RS_update()
{
    RS_updateEngine(frame_seconds);
    RS_rebelTransportUpdateFires(this);
}

extern "C" {

int RS_rebeltransportDestroyed(OBJrebelTransport *object, Message *message)
{
    RS_eventPlayFromHitAtObject(object, message, "VFX_rebeltransportXplo");
    RS_eventPlayFromHitAtObject(object, message, "rebel_transport_xplo");
    return 1;
}

void RS_rebelTransportSetEngineEffect(OBJrebelTransport *object, int is_on)
{
    if (is_on)
        RS_eventTurnOnAtObject(*object, "rebel_transport_engine");
    else
        RS_eventTurnOffAtObject(*object, "rebel_transport_engine");
}

}

OBJrebelTransportAI *OBJrebelTransportAI::RS_create(int type)
{
    return new OBJrebelTransportAI(type);
}

void OBJrebelTransportAI::RS_delete()
{
    RS_setSoundOn(0);
    if (model_handle) {
        RS_modelInstanceRemove(model_handle);
        model_handle = 0;
    }
    delete this;
}

int OBJrebelTransportAI::RS_handleMessage(Message *message)
{
    RS_takeHit(message, 0);
}

float OBJrebelTransportAI::RS_getHitSpin()
{
    return 0.0f;
}

int OBJrebelTransportAI::RS_getRoamingFlags()
{
    return ROAMING_NO_SWAY+ROAMING_NO_TUMBLE;
}

// How fast it can lean to the side when it roams, in radians per frame.
float OBJrebelTransportAI::RS_getLeanSpeed()
{
    return 0.002f;
}
