#include "effects/fx_event_calls.h"
#include "effects/fx_events.h"
#include "effects/fx_settings.h"

// Used further up than they are.
extern const FXPARAM_FIRE_SMOKE fxparam_debris_fire_smoke;

// The settings of all effects and the events that use them. FLT is for flying, GND and GRND for on foot, BIKE for speeder bikes.
const FXPARAM_GenericSparks fxparam_generic_sparks_flt = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 6.0f, 0.0f), 6.0f, 1.0f}, lod: {{1000.0f, 1000.0f, 1000.0f}},
    sizeOfPool: 192, spreadAngle: 5.0f, duration: 0.1f, density: 20.0f, openAngle: 25.0f, lifeTime: 0.3f, speed: 40.0f, gravity: -30.0f,
    colorSpeedMin: 0.8f, colorSpeedMax: 4.0f, alphaSpeedMin: 0.0f, alphaSpeedMax: 0.0f, lengthMin: 7.0f, lengthMax: 13.0f, glowSize: 8.0f,
    glowTime: 0.3f, glowSizeSpeed: 80.0f, glowAlphaSpeed: 0.0f, colorPaletteIndex: -1, lineWidthMin: 0.0f, lineWidthMax: 42.5f,
    relativePointSize: 2.0f,
};

const FXPARAM_GenericSparks fxparam_generic_sparks_gnd = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 6.0f, 0.0f), 6.0f, 1.0f}, lod: {{1000.0f, 1000.0f, 1000.0f}},
    sizeOfPool: 192, spreadAngle: 5.0f, duration: 0.1f, density: 20.0f, openAngle: 25.0f, lifeTime: 0.3f, speed: 40.0f, gravity: -30.0f,
    colorSpeedMin: 0.8f, colorSpeedMax: 4.0f, alphaSpeedMin: 0.0f, alphaSpeedMax: 0.0f, lengthMin: 7.0f, lengthMax: 13.0f, glowSize: 8.0f,
    glowTime: 0.3f, glowSizeSpeed: 80.0f, glowAlphaSpeed: 0.0f, colorPaletteIndex: -1, lineWidthMin: 0.0f, lineWidthMax: 42.5f,
    relativePointSize: 2.0f,
};

const FXPARAM_RalltiirBombSparks fxparam_ralltiir_bomb_sparks = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f}, lod: {{800.0f, 1400.0f, 3000.0f}},
    sizeOfPool: 64, releasePerSecMin: 10.0f, releasePerSecMax: 20.0f, lifeTimeMin: 1.6f, lifeTimeMax: 2.8f, orbitRadiusMin: 4.0f,
    orbitRadiusMax: 8.0f, orbitSpeedMin: 180, orbitSpeedMax: 480, orbitShape: VEC3(2.0f, 1.0f, 2.0f),
    orbitWobbleOffset: VEC3(0.3f, 0.0f, 0.3f), orbitWobbleSpeedMin: VEC3(90.0f, 0.0f, 100.0f),
    orbitWobbleSpeedMax: VEC3(120.0f, 0.0f, 180.0f), emitRadiusMin: 1.0f, emitRadiusMax: 2.0f, emitCylinderLength: 1.0f,
    emitSpeedMin: 6.0f, emitSpeedMax: 16.0f, emitAngleMin: 0.0f, emitAngleMax: 10.0f, gravity: 20.0f, lengthMin: 1, lengthMax: 2,
    cscale_ScaleP: 500.0f, pointSizeMin: 2, pointSizeMax: 6, cscale_ScaleL: 1000.0f, lineWidthMin: 10, lineWidthMax: 64, pixelID: 4,
};

const FXPARAM_FireBurst fxparam_debris_fire_trail01 = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f}, lod: {{1000.0f, 3000.0f, 5000.0f}},
    sizeOfPool: 32, numParticlesMin: -1, numParticlesMax: 0, releasePerSecMin: 80.0f, releasePerSecMax: 80.0f, emitSpeedMin: 0.0f,
    emitSpeedMax: 0.0f, animTimeScaleMin: 3.0f, animTimeScaleMax: 4.0f, emitSizeMin: 5.0f, emitSizeMax: 8.0f, sizeGrowMin: 0.0f,
    sizeGrowMax: 0.0f, sizeSquishMin: 1.0f, sizeSquishMax: 1.0f, rotMinDPS: 12, rotMaxDPS: 20, emitRadiusMin: 0.0f, emitRadiusMax: 0.0f,
    emitAngleMin: 1.0f, emitAngleMax: 2.0f, emitOutwardOnly: 0, attached: 0, lightRadius: 0.0f, lightSetting: 0,
    emitterMoveDir: VEC3(0.0f, 0.0f, 0.0f), offsetVector: VEC3(0.0f, 0.0f, 0.0f), enableTint: 0, tint: {{0, 0, 0, 0}, {0, 0, 0, 0}},
};

const FXPARAM_Debris fxusrprm_generic_debris = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f},
    sizeOfPool: 10, numParticlesMin: 10, numParticlesMax: 10, releasePerSecMin: 0.0f, releasePerSecMax: 0.0f, sizeMin: 1.0f, sizeMax: 5.0f,
    emitAngleMax: 180.0f, speedMin: 10.0f, speedMax: 50.0f, lifeTimeMin: 1.0f, lifeTimeMax: 5.0f, gravity: 0.0f, spinDegPerSecMin: 0.0f,
    spinDegPerSecMax: 90.0f, preRollSec: 0.0f, fireSmokeTrailPercentage: 20, fireSmokeParam: &fxparam_debris_fire_smoke,
    fireTrailPercentage: 0, fireTrailParam: 0, smokeTrailPercentage: 0, smokeTrailParam: 0, useEmitShape: false, emitRadiusMin: 0.0f,
    emitRadiusMax: 0.0f, emitHeightMin: 0.0f, emitHeightMax: 1.0f, emitOutwardOnly: 1, usesHitSettings: false, endHeight: -10000.0f, hitHeight: 0.0f, hitsWhenFalling: 1,
    hitEventName: 0, staysAfterHit: 0, fadeOutWhenLifeBelow: 0.5f, lightEmitterCollectRadius: 200.0f, speedDecayAfterTime: 0.1f,
    speedDecayUpToTime: 1.5f, speedDecayMinSpeedThreshold: 100.0f, speedDecayPerSecond: 400.0f, speedDecayGravAfterTime: 0.1f,
    speedDecayGravUpToTime: 1.5f, speedDecayGravMinSpeedThreshold: 100.0f, speedDecayGravPerSecond: 400.0f,
};

const FXPARAM_ShapeDebris fxparam_shape_debris = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f},
    sizeOfPool: 500, usesSmallModels: 0, particleVolumeInM3: 68.0f, sizeUpscaleMax: 1.0f, minOf1perVolume: 1, size: 1.0f, sizeMinMul: 1, sizeMaxMul: 20, verticalBoostMin: 40.0f,
    verticalBoostMax: 80.0f, gravity: 200.0f, parentObjSpeedScale: 0.8f, speedMin: 400.0f, speedMax: 750.0f, lifeTimeMin: 1.0f, lifeTimeRndAdd: 5.0f,
    spinBySpeed: 1, spinDegPerSecMin: 300.0f, spinDegPerSecMax: 700.0f, unk_7c: 0, fireSmokeTrailPercentage: 0, fireSmokeParam: 0,
    fireTrailPercentage: 0, fireTrailParam: 0, smokeTrailPercentage: 0, smokeTrailParam: 0, fadeOutWhenLifeBelow: 0.5f,
    lightEmitterCollectRadius: 200.0f, speedDecayAfterTime: 0.1f, speedDecayUpToTime: 1.5f, speedDecayMinSpeedThreshold: 100.0f,
    speedDecayPerSecond: 400.0f, speedDecayGravAfterTime: 0.1f, speedDecayGravUpToTime: 1.5f, speedDecayGravMinSpeedThreshold: 100.0f,
    speedDecayGravPerSecond: 400.0f, collWith3do: true, bounceEvery: 5, minBounces: 1, maxBounces: 1, bounceFrictionScale: 0.4f,
    bounceSpinDecay: 0.9f, createMarks: false, markType: false, markScale: 0.5f, markColors: {{160, 0, 0, 200}, {200, 0, 0, 200}}, markDuration: 2.0f,
};

const FXPARAM_EXPLO_AT_CLSN_P fxusrprm_fx_debris_hit_ground = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f},
    diameter: 40.0f, diameterRndAdd: 50.0f, speedScale: 2.0f, speedScaleRndAdd: 0.5f, rotMinDPS: 12, rotMaxDPS: 20, startDelay: 0.0f,
    createLight: true, createDetail: true, createGlowSingle: true,
};

const FXPARAM_EXPLO_AT_CLSN_P fxusrprm_fx_debris_hit_ground_small = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f},
    diameter: 10.0f, diameterRndAdd: 5.0f, speedScale: 2.0f, speedScaleRndAdd: 0.5f, rotMinDPS: 12, rotMaxDPS: 20, startDelay: 0.0f,
    createLight: true, createDetail: true, createGlowSingle: true,
};

FxPart vfx_debris_hit_ground_light_small_parts[] = {
    {FX_EXPLO_AT_CLSN_P, &fxusrprm_fx_debris_hit_ground_small},
    {FX_LIST_END},
};

FxBranch vfx_debris_hit_ground_light_small_branches[] = {{0, FX_ALWAYS, vfx_debris_hit_ground_light_small_parts}};
FxGroup vfx_debris_hit_ground_light_small_group = {0, 1, vfx_debris_hit_ground_light_small_branches};
FxEvent vfx_debris_hit_ground_light_small[] = {{"all", 0, false, {group: &vfx_debris_hit_ground_light_small_group}}};

const FXPARAM_ASTEROID_DEBRIS fxparam_asteroid_break_small = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 300.0f, 1.0f},
    sizeOfPool: 32, numDebrisMin: 20, numDebrisMax: 32, bitsPerSecondMin: 0.0f, bitsPerSecondMax: 0.0f, sizeMin: 30.0f, sizeMax: 55.0f,
    maxModelIndex: 2, emitAngle: 180.0f, speedMin: 120.0f, speedMax: 260.0f, lifeTimeMin: 1.0f, lifeTimeMax: 5.0f,
    spinDegPerSecMin: 110.0f, spinDegPerSecMax: 350.0f, preRollSec: 0.0f, cylindrical: false, emitRadiusMin: 10.0f, emitRadiusMax: 22.0f,
    emitHeightMin: 0.0f, emitHeightMax: 1.0f, emitOutwardOnly: true, fadeOutWhenLifeBelow: 0.5f, lightEmitterCollectRadius: 100.0f,
    speedDecayAfterTime: 0.1f, speedDecayUpToTime: 1.5f, speedDecayMinSpeedThreshold: 100.0f, speedDecayPerSecond: 400.0f,
    speedDecayGravAfterTime: 0.1f, speedDecayGravUpToTime: 1.5f, speedDecayGravMinSpeedThreshold: 100.0f, speedDecayGravPerSecond: 400.0f,
    color: {247, 211, 146, 254},
};

const FXPARAM_EXPLO_AT_OBJ_CENTER fxparam_asteroid_explo_small = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    atBSphereCenter: false, minCount: 4, maxCount: 7, minScatterRadiusScale: 10.0f, maxScatterRadiusScale: 18.0f, minDiameterScale: 100.0f,
    diameterRndAddScale: 30.0f, speedScale: 2.0f, speedScaleRndAdd: 0.5f, rotMinDPS: 20, rotMaxDPS: 40, startDelay: 0.0f,
    createLight: true, createDetail: false, createGlowSingle: true, createGlowEvery: false,
};

FxPart vfx_asteroid_break_small_parts[] = {
    {FX_ASTEROID_DEBRIS, &fxparam_asteroid_break_small},
    {FX_EXPLO_AT_OBJ_CENTER, &fxparam_asteroid_explo_small},
    {FX_LIST_END},
};

FxBranch vfx_asteroid_break_small_branches[] = {{0, FX_ALWAYS, vfx_asteroid_break_small_parts}};
FxGroup vfx_asteroid_break_small_group = {0, 1, vfx_asteroid_break_small_branches};
FxEvent vfx_asteroid_break_small[] = {{"all", 0, false, {group: &vfx_asteroid_break_small_group}}};

const FXPARAM_ASTEROID_DEBRIS fxparam_asteroid_break_medium = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 400.0f, 1.0f},
    sizeOfPool: 96, numDebrisMin: 70, numDebrisMax: 96, bitsPerSecondMin: 0.0f, bitsPerSecondMax: 0.0f, sizeMin: 26.0f, sizeMax: 40.0f,
    maxModelIndex: 4, emitAngle: 180.0f, speedMin: 160.0f, speedMax: 320.0f, lifeTimeMin: 1.0f, lifeTimeMax: 5.0f,
    spinDegPerSecMin: 110.0f, spinDegPerSecMax: 350.0f, preRollSec: 0.0f, cylindrical: false, emitRadiusMin: 18.0f, emitRadiusMax: 40.0f,
    emitHeightMin: 0.0f, emitHeightMax: 1.0f, emitOutwardOnly: true, fadeOutWhenLifeBelow: 0.5f, lightEmitterCollectRadius: 200.0f,
    speedDecayAfterTime: 0.1f, speedDecayUpToTime: 1.5f, speedDecayMinSpeedThreshold: 100.0f, speedDecayPerSecond: 400.0f,
    speedDecayGravAfterTime: 0.1f, speedDecayGravUpToTime: 1.5f, speedDecayGravMinSpeedThreshold: 100.0f, speedDecayGravPerSecond: 400.0f,
    color: {247, 211, 146, 254},
};

const FXPARAM_EXPLO_AT_OBJ_CENTER fxparam_asteroid_explo_medium = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    atBSphereCenter: false, minCount: 6, maxCount: 10, minScatterRadiusScale: 18.0f, maxScatterRadiusScale: 40.0f,
    minDiameterScale: 124.0f, diameterRndAddScale: 40.0f, speedScale: 2.0f, speedScaleRndAdd: 0.5f, rotMinDPS: 10, rotMaxDPS: 20,
    startDelay: 0.0f, createLight: true, createDetail: false, createGlowSingle: true, createGlowEvery: false,
};

FxPart vfx_asteroid_break_medium_parts[] = {
    {FX_ASTEROID_DEBRIS, &fxparam_asteroid_break_medium},
    {FX_EXPLO_AT_OBJ_CENTER, &fxparam_asteroid_explo_medium},
    {FX_LIST_END},
};

FxBranch vfx_asteroid_break_medium_branches[] = {{0, FX_ALWAYS, vfx_asteroid_break_medium_parts}};
FxGroup vfx_asteroid_break_medium_group = {0, 1, vfx_asteroid_break_medium_branches};
FxEvent vfx_asteroid_break_medium[] = {{"all", 0, false, {group: &vfx_asteroid_break_medium_group}}};

const FXPARAM_ASTEROID_DEBRIS fxparam_asteroid_break_large = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 500.0f, 1.0f},
    sizeOfPool: 192, numDebrisMin: 100, numDebrisMax: 192, bitsPerSecondMin: 0.0f, bitsPerSecondMax: 0.0f, sizeMin: 10.0f, sizeMax: 30.0f,
    maxModelIndex: 6, emitAngle: 180.0f, speedMin: 210.0f, speedMax: 360.0f, lifeTimeMin: 1.0f, lifeTimeMax: 5.0f,
    spinDegPerSecMin: 140.0f, spinDegPerSecMax: 450.0f, preRollSec: 0.0f, cylindrical: false, emitRadiusMin: 30.0f, emitRadiusMax: 60.0f,
    emitHeightMin: 0.0f, emitHeightMax: 1.0f, emitOutwardOnly: true, fadeOutWhenLifeBelow: 0.5f, lightEmitterCollectRadius: 300.0f,
    speedDecayAfterTime: 0.1f, speedDecayUpToTime: 1.5f, speedDecayMinSpeedThreshold: 100.0f, speedDecayPerSecond: 400.0f,
    speedDecayGravAfterTime: 0.1f, speedDecayGravUpToTime: 1.5f, speedDecayGravMinSpeedThreshold: 100.0f, speedDecayGravPerSecond: 400.0f,
    color: {247, 211, 146, 254},
};

const FXPARAM_EXPLO_AT_OBJ_CENTER fxparam_asteroid_explo_large = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    atBSphereCenter: false, minCount: 8, maxCount: 14, minScatterRadiusScale: 30.0f, maxScatterRadiusScale: 60.0f,
    minDiameterScale: 220.0f, diameterRndAddScale: 80.0f, speedScale: 2.0f, speedScaleRndAdd: 0.5f, rotMinDPS: 10, rotMaxDPS: 20,
    startDelay: 0.0f, createLight: true, createDetail: false, createGlowSingle: true, createGlowEvery: false,
};

FxPart vfx_asteroid_break_large_parts[] = {
    {FX_ASTEROID_DEBRIS, &fxparam_asteroid_break_large},
    {FX_EXPLO_AT_OBJ_CENTER, &fxparam_asteroid_explo_large},
    {FX_LIST_END},
};

FxBranch vfx_asteroid_break_large_branches[] = {{0, FX_ALWAYS, vfx_asteroid_break_large_parts}};
FxGroup vfx_asteroid_break_large_group = {0, 1, vfx_asteroid_break_large_branches};
FxEvent vfx_asteroid_break_large[] = {{"all", 0, false, {group: &vfx_asteroid_break_large_group}}};

const FXPARAM_FinalDebris fxparam_final_debris = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f},
    sizeOfPool: 512, preRollSec: 0.0f, shapeDebris: false, numToEmitMin: 10, numToEmitMax: 10, releasePerSecMin: 0.0f,
    releasePerSecMax: 0.0f, emitRadiusMin: 0.0f, emitRadiusMax: 1.0f, emitHeightMin: 0.0f, emitHeightMax: 0.0f, emitOutwardOnly: true,
    particleVolumeInM3: 1.0f, sizeUpscaleMax: 1.0f, minOf1perVolume: true, subMatrixName: 0, size: 1.0f, sizeMinMul: 1, sizeMaxMul: 4,
    emitAngleMin: 0.0f, emitAngleMax: 180.0f, parentObjSpeedScale: 0.8f, speed: 10.0f, speedMinMul: 1, speedMaxMul: 4, lifeTimeMin: 1.0f,
    lifeTimeMax: 5.0f, spinBySpeedScale: 0.0f, spinDegPerSecMin: 300.0f, spinDegPerSecMax: 700.0f, gravity: 40.0f, verticalBoost: 0.0f,
    verticalBoostMinMul: 1, verticalBoostMaxMul: 1, speedDecayAfterTime: 0.1f, speedDecayUpToTime: 1.5f,
    speedDecayMinSpeedThreshold: 100.0f, speedDecayPerSecond: 400.0f, speedDecayGravAfterTime: 0.1f, speedDecayGravUpToTime: 1.5f,
    speedDecayGravMinSpeedThreshold: 100.0f, speedDecayGravPerSecond: 400.0f, fadeOutWhenLifeBelow: 0.5f,
    lightEmitterCollectRadius: 200.0f, Odds_MtlLrgRound: 10, Odds_MtlLrgTwist: 10, Odds_MtlSmlRound: 10, Odds_MtlSmlTwist: 10,
    Odds_StnSmlRound: 0, Odds_StnMedRound: 0, Odds_StnLrgRound: 0, collWith3do: false, bounceEvery: 5, minBounces: 1, maxBounces: 1,
    dieAfterBounce: true, bounceFrictionScale: 0.4f, bounceSpinDecay: 0.9f, triggerDefaultEvent: false, hitEventName: 0,
    createMarks: false, markType: 0, markScale: 0.5f, markColorA: {160, 160, 160, 200}, markColorB: {200, 200, 200, 200},
    markDuration: 2.0f, enableTint: false, useHMapColorAtEmitPos: false, baseColor: {255, 255, 255, 255}, col_HUE_percentage: 0.01f,
    col_SAT_percentageMin: 0.1f, col_SAT_percentageMax: 0.1f, col_BRI_percentageMin: 0.05f, col_BRI_percentageMax: 0.05f,
    fireSmokeTrailPercentage: 0, fireSmokeParam: 0, fireTrailPercentage: 0, fireTrailParam: 0, smokeTrailPercentage: 0, smokeTrailParam: 0,
};

const FXPARAM_FinalDebris fxparam_final_debris_l3d_defaults = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f},
    sizeOfPool: 64, preRollSec: 0.0f, shapeDebris: true, numToEmitMin: 10, numToEmitMax: 10, releasePerSecMin: 0.0f,
    releasePerSecMax: 0.0f, emitRadiusMin: 0.0f, emitRadiusMax: 1.0f, emitHeightMin: 0.0f, emitHeightMax: 0.0f, emitOutwardOnly: true,
    particleVolumeInM3: 1.0f, sizeUpscaleMax: 1.0f, minOf1perVolume: true, subMatrixName: 0, size: 1.0f, sizeMinMul: 1, sizeMaxMul: 1,
    emitAngleMin: 0.0f, emitAngleMax: 180.0f, parentObjSpeedScale: 0.0f, speed: 1.0f, speedMinMul: 1, speedMaxMul: 1, lifeTimeMin: 5.0f,
    lifeTimeMax: 5.0f, spinBySpeedScale: 0.0f, spinDegPerSecMin: 300.0f, spinDegPerSecMax: 700.0f, gravity: 40.0f, verticalBoost: 0.0f,
    verticalBoostMinMul: 1, verticalBoostMaxMul: 1, speedDecayAfterTime: 10000.0f, speedDecayUpToTime: 1.5f,
    speedDecayMinSpeedThreshold: 100.0f, speedDecayPerSecond: 400.0f, speedDecayGravAfterTime: 10000.0f, speedDecayGravUpToTime: 1.5f,
    speedDecayGravMinSpeedThreshold: 100.0f, speedDecayGravPerSecond: 400.0f, fadeOutWhenLifeBelow: 0.5f, lightEmitterCollectRadius: 20.0f,
    Odds_MtlLrgRound: 10, Odds_MtlLrgTwist: 10, Odds_MtlSmlRound: 10, Odds_MtlSmlTwist: 10, Odds_StnSmlRound: 0, Odds_StnMedRound: 0,
    Odds_StnLrgRound: 0, collWith3do: false, bounceEvery: 5, minBounces: 1, maxBounces: 4, dieAfterBounce: false,
    bounceFrictionScale: 0.4f, bounceSpinDecay: 0.9f, triggerDefaultEvent: false, hitEventName: 0, createMarks: false, markType: 0,
    markScale: 0.5f, markColorA: {160, 160, 160, 200}, markColorB: {200, 200, 200, 200}, markDuration: 2.0f, enableTint: false,
    useHMapColorAtEmitPos: false, baseColor: {255, 255, 255, 255}, col_HUE_percentage: 0.01f, col_SAT_percentageMin: 0.1f,
    col_SAT_percentageMax: 0.1f, col_BRI_percentageMin: 0.05f, col_BRI_percentageMax: 0.05f, fireSmokeTrailPercentage: 0,
    fireSmokeParam: 0, fireTrailPercentage: 0, fireTrailParam: 0, smokeTrailPercentage: 0, smokeTrailParam: 0,
};

const FXPARAM_L3DCustomDebris fxparam_l3d_custom_debris = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f},
    sizeOfPool: 32, preRollSec: 0.0f, size: 0.2f, sizeMinMul: 5, sizeMaxMul: 6, emitAngleMin: 2.0f, emitAngleMax: 45.0f, speed: 2.2f,
    speedMinMul: 2, speedMaxMul: 3, lifeTimeMin: 5.0f, lifeTimeMax: 8.0f, spinDegPerSecMin: 400.0f, spinDegPerSecMax: 800.0f,
    gravity: 5.0f, Odds_MtlLrgRound: 0, Odds_MtlLrgTwist: 0, Odds_MtlSmlRound: 0, Odds_MtlSmlTwist: 0, Odds_StnSmlRound: 0,
    Odds_StnMedRound: 0, Odds_StnLrgRound: 10, collWith3do: false, bounceEvery: 1, minBounces: 1, maxBounces: 3, dieAfterBounce: false,
    bounceFrictionScale: 0.2f, bounceSpinDecay: 0.3f, enableTint: false, baseColor: {255, 255, 255, 255}, col_HUE_percentage: 0.0f,
    col_SAT_percentageMin: 0.0f, col_SAT_percentageMax: 0.0f, col_BRI_percentageMin: 0.0f, col_BRI_percentageMax: 0.0f,
};

const FXPARAM_EXPLO_AT_OBJ_CENTER fxparam_generic_explo_at_obj_center = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    atBSphereCenter: false, minCount: 0, maxCount: 0, minScatterRadiusScale: 0.0f, maxScatterRadiusScale: 0.0f, minDiameterScale: 3.0f,
    diameterRndAddScale: 4.0f, speedScale: 2.0f, speedScaleRndAdd: 0.5f, rotMinDPS: 12, rotMaxDPS: 20, startDelay: 0.0f,
    createLight: false, createDetail: true, createGlowSingle: true, createGlowEvery: true,
};

FxPart vfx_craft_xplo_parts[] = {
    {FX_EXPLO_AT_OBJ_CENTER, &fxparam_generic_explo_at_obj_center},
    {FX_LIST_END},
};

FxBranch vfx_craft_xplo_branches[] = {{0, FX_ALWAYS, vfx_craft_xplo_parts}};
FxGroup vfx_craft_xplo_group = {0, 1, vfx_craft_xplo_branches};

// VFX_craftXplo, VFX_spacedebrisXplo, VFX_objsimpleXplo
FxEvent vfx_craft_xplo[] = {{"all", 0, false, {group: &vfx_craft_xplo_group}}};

const FXPARAM_EXPLO_AT_OBJ_CENTER fxparam_generic_cluster_explo_at_obj_center = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    atBSphereCenter: false, minCount: 5, maxCount: 10, minScatterRadiusScale: 0.5f, maxScatterRadiusScale: 1.0f, minDiameterScale: 1.5f,
    diameterRndAddScale: 0.4f, speedScale: 1.5f, speedScaleRndAdd: 0.0f, rotMinDPS: 12, rotMaxDPS: 20, startDelay: 0.0f, createLight: true,
    createDetail: true, createGlowSingle: true, createGlowEvery: true,
};

FxPart vfx_capitalship_xplo_parts[] = {
    {FX_EXPLO_AT_OBJ_CENTER, &fxparam_generic_cluster_explo_at_obj_center},
    {FX_DEBRIS, &fxusrprm_generic_debris},
    {FX_LIST_END},
};

FxBranch vfx_capitalship_xplo_branches[] = {{0, FX_ALWAYS, vfx_capitalship_xplo_parts}};
FxGroup vfx_capitalship_xplo_group = {0, 1, vfx_capitalship_xplo_branches};

// VFX_capitalshipXplo, VFX_sdbombtargetXplo
FxEvent vfx_capitalship_xplo[] = {{"all", 0, false, {group: &vfx_capitalship_xplo_group}}};

const FXPARAM_EXPLO_AT_CLSN_P fxusrprm_generic_hit_explosion_huge = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f},
    diameter: 10.0f, diameterRndAdd: 3.0f, speedScale: 3.0f, speedScaleRndAdd: 1.0f, rotMinDPS: 12, rotMaxDPS: 20, startDelay: 0.0f,
    createLight: false, createDetail: true, createGlowSingle: true,
};

const FXPARAM_EXPLO_AT_CLSN_P fxusrprm_generic_hit_explosion_big = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f},
    diameter: 3.5f, diameterRndAdd: 1.5f, speedScale: 3.0f, speedScaleRndAdd: 1.0f, rotMinDPS: 12, rotMaxDPS: 20, startDelay: 0.0f,
    createLight: false, createDetail: true, createGlowSingle: true,
};

const FXPARAM_EXPLO_AT_CLSN_P fxusrprm_generic_hit_explosion_small = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f},
    diameter: 0.8f, diameterRndAdd: 0.1f, speedScale: 2.0f, speedScaleRndAdd: 0.5f, rotMinDPS: 12, rotMaxDPS: 20, startDelay: 0.0f,
    createLight: false, createDetail: true, createGlowSingle: true,
};

const FXPARAM_FIRE_SMOKE fxparam_debris_fire_smoke = {
    pPrio: 0, pProtected: false, pAttached: true, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f},
    sizeOfPool: 80, numParticlesMin: 400, numParticlesMax: 0, releasePerSecMin: 240.0f, releasePerSecMax: 240.0f, lightRadius: 0.0f,
    lightSetting: 0, emitRadiusMin: 0.0f, emitRadiusMax: 0.0f, emitAngleMin: 0.0f, emitAngleMax: 0.0f, emitOutwardOnly: 0,
    emitSpeedMin: 0.0f, emitSpeedMax: 0.0f, emitSizeMin: 1.5f, emitSizeMax: 2.2f, sizeSquishMin: 0.8f, sizeSquishMax: 1.2f, rotMinDPS: 12,
    rotMaxDPS: 20, fireAnimTimeScaleMin: 7.0f, fireAnimTimeScaleMax: 7.0f, fireSizeGrowMin: 0.0f, fireSizeGrowMax: 0.0f,
    fireTint: {{255, 230, 230, 255}, {230, 230, 230, 255}}, smokeAnimTimeScaleMin: 6.0f, smokeAnimTimeScaleMax: 6.0f,
    smokeSizeGrowMin: 2.0f, smokeSizeGrowMax: 4.0f, smokeSizeAscendMin: 10.0f, smokeSizeAscendMax: 16.0f,
    smokeTintS: {{120, 120, 120, 0}, {80, 80, 80, 0}}, smokeTintE: {{32, 32, 32, 0}, {0, 0, 0, 0}}, smokeTintSpeedMin: 6.0f,
    smokeTintSpeedMax: 6.0f, smokeAlphaMin: 128, smokeAlphaMax: 200, smokeAlphaFadeSpeedMin: 0.0f, smokeAlphaFadeSpeedMax: 0.0f,
    renderExploFirstFrame: 4.0f, renderExploTransitionFrame: 14.0f, renderExploLastFrame: 32.0f, renderSmokeTransitionScale: 0.7f,
};

const SpaceStuffSettings fxusrprm_space_stuff = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f},
    count: 384, speed: 30.0f, life_time: 3.5f, unk_3c: 120.0f, unk_40: 60.0f, density: 0.4f, half_width: 75.0f, size_min: 1.5f,
    size_max: 2.3f, flag_chance: 33,
};

const FXPARAM_MissileSmokeTrail fxparam_missile_smoke_trail = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 10.0f, 0.1f},
    sizeOfPool: 160, emitterOffset: VEC3(0.0f, 0.0f, 0.0f), cameraRelative: false, numParticlesMin: -1, numParticlesMax: 0,
    releasePerSecMin: 180.0f, releasePerSecMax: 180.0f, emitSpeedMin: 0.0f, emitSpeedMax: 0.0f, animTimeScaleMin: 1.0f,
    animTimeScaleMax: 1.0f, emitSizeMin: 0.2f, emitSizeMax: 0.2f, sizeGrowMin: 3.2f, sizeGrowMax: 4.0f, emitRadiusMin: 0.0f,
    emitRadiusMax: 0.0f, emitAngleMin: 0.0f, emitAngleMax: 0.0f, smokeSizeAscendMin: 0.0f, smokeSizeAscendMax: 0.0f, lerpColorPairs: true,
    numRandomColors: 2,
    smokeTints: {
        {255, 255, 255, 100}, {230, 230, 230, 60}, {255, 255, 255, 200}, {255, 255, 255, 150}, {255, 255, 255, 200}, {255, 255, 255, 150},
        {255, 255, 255, 200}, {255, 255, 255, 150},
    },
    smokeAlphaDecreasePerSec: 60.0f, rotateMinDegPerSec: 360.0f, rotateMaxDegPerSec: 360.0f, rotateDirRnd: true,
};

FxPart vfx_world_hit_flight_parts_2[] = {
    {FX_EXPLO_AT_CLSN_P, &fxusrprm_generic_hit_explosion_huge},
    {FX_LIST_END},
};

FxPart vfx_world_hit_flight_parts[] = {
    {FX_EXPLO_AT_CLSN_P, &fxusrprm_generic_hit_explosion_big},
    {FX_LIST_END},
};

FxPart vfx_world_hit_ground_parts[] = {
    {FX_EXPLO_AT_CLSN_P, &fxusrprm_generic_hit_explosion_small},
    {FX_LIST_END},
};

FxBranch vfx_world_hit_flight_branches_2[] = {{0, FX_ALWAYS, vfx_world_hit_flight_parts_2}};
FxGroup vfx_world_hit_flight_group_2 = {0, 1, vfx_world_hit_flight_branches_2};
FxBranch vfx_world_hit_ground_branches_2[] = {{0, FX_ALWAYS, vfx_world_hit_flight_parts}};
FxGroup vfx_world_hit_ground_group_2 = {0, 1, vfx_world_hit_ground_branches_2};
FxBranch vfx_world_hit_flight_branches[] = {{0, FX_ALWAYS, vfx_world_hit_flight_parts}};
FxGroup vfx_world_hit_flight_group = {0, 1, vfx_world_hit_flight_branches};
FxBranch vfx_world_hit_ground_branches[] = {{0, FX_ALWAYS, vfx_world_hit_ground_parts}};
FxGroup vfx_world_hit_ground_group = {0, 1, vfx_world_hit_ground_branches};

FxPart vfx_wpn_msl_smk_trail_parts[] = {
    {FX_MISSILE_SMOKE_TRAIL, &fxparam_missile_smoke_trail},
    {FX_LIST_END},
};

FxBranch vfx_wpn_msl_smk_trail_branches[] = {{0, FX_ALWAYS, vfx_wpn_msl_smk_trail_parts}};
FxGroup vfx_wpn_msl_smk_trail_group = {0, 1, vfx_wpn_msl_smk_trail_branches};
FxEvent vfx_wpn_msl_smk_trail[] = {{"all", 0, false, {group: &vfx_wpn_msl_smk_trail_group}}};

const FXPARAM_MissileSmokeTrail fxparam_player_missile_smoke_trail = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 10.0f, 0.1f},
    sizeOfPool: 160, emitterOffset: VEC3(0.0f, 0.0f, -2.0f), cameraRelative: true, numParticlesMin: -1, numParticlesMax: 0,
    releasePerSecMin: 200.0f, releasePerSecMax: 200.0f, emitSpeedMin: 0.0f, emitSpeedMax: 0.0f, animTimeScaleMin: 1.0f,
    animTimeScaleMax: 1.5f, emitSizeMin: 0.2f, emitSizeMax: 0.2f, sizeGrowMin: 2.2f, sizeGrowMax: 3.0f, emitRadiusMin: 0.05f,
    emitRadiusMax: 0.5f, emitAngleMin: 0.0f, emitAngleMax: 0.0f, smokeSizeAscendMin: 0.0f, smokeSizeAscendMax: 0.6f, lerpColorPairs: true,
    numRandomColors: 2,
    smokeTints: {
        {180, 180, 180, 100}, {60, 60, 60, 160}, {255, 255, 255, 200}, {255, 255, 255, 150}, {255, 255, 255, 200}, {255, 255, 255, 150},
        {255, 255, 255, 200}, {255, 255, 255, 150},
    },
    smokeAlphaDecreasePerSec: 10.0f, rotateMinDegPerSec: 360.0f, rotateMaxDegPerSec: 360.0f, rotateDirRnd: true,
};

FxPart vfx_wpn_ply_msl_smk_trail_parts[] = {
    {FX_MISSILE_SMOKE_TRAIL, &fxparam_player_missile_smoke_trail},
    {FX_LIST_END},
};

FxBranch vfx_wpn_ply_msl_smk_trail_branches[] = {{0, FX_ALWAYS, vfx_wpn_ply_msl_smk_trail_parts}};
FxGroup vfx_wpn_ply_msl_smk_trail_group = {0, 1, vfx_wpn_ply_msl_smk_trail_branches};
FxEvent vfx_wpn_ply_msl_smk_trail[] = {{"all", 0, false, {group: &vfx_wpn_ply_msl_smk_trail_group}}};

const FXPARAM_MissileSmokeTrail fxparam_player_cluster_missile_smoke_trail = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 10.0f, 0.1f},
    sizeOfPool: 80, emitterOffset: VEC3(0.0f, 0.0f, -2.0f), cameraRelative: true, numParticlesMin: -1, numParticlesMax: 0,
    releasePerSecMin: 300.0f, releasePerSecMax: 300.0f, emitSpeedMin: 0.0f, emitSpeedMax: 0.0f, animTimeScaleMin: 3.3f,
    animTimeScaleMax: 4.0f, emitSizeMin: 0.2f, emitSizeMax: 0.3f, sizeGrowMin: 6.0f, sizeGrowMax: 8.0f, emitRadiusMin: 0.05f,
    emitRadiusMax: 0.5f, emitAngleMin: 0.0f, emitAngleMax: 0.0f, smokeSizeAscendMin: 0.0f, smokeSizeAscendMax: 0.6f, lerpColorPairs: true,
    numRandomColors: 2,
    smokeTints: {
        {137, 137, 137, 100}, {57, 57, 57, 160}, {255, 255, 255, 200}, {255, 255, 255, 150}, {255, 255, 255, 200}, {255, 255, 255, 150},
        {255, 255, 255, 200}, {255, 255, 255, 150},
    },
    smokeAlphaDecreasePerSec: 10.0f, rotateMinDegPerSec: 360.0f, rotateMaxDegPerSec: 360.0f, rotateDirRnd: true,
};

FxPart vfx_wpn_ply_clus_smk_trail_parts[] = {
    {FX_MISSILE_SMOKE_TRAIL, &fxparam_player_cluster_missile_smoke_trail},
    {FX_LIST_END},
};

FxBranch vfx_wpn_ply_clus_smk_trail_branches[] = {{0, FX_ALWAYS, vfx_wpn_ply_clus_smk_trail_parts}};
FxGroup vfx_wpn_ply_clus_smk_trail_group = {0, 1, vfx_wpn_ply_clus_smk_trail_branches};
FxEvent vfx_wpn_ply_clus_smk_trail[] = {{"all", 0, false, {group: &vfx_wpn_ply_clus_smk_trail_group}}};

const FXPARAM_Shockwave3DO fxparam_shockwave3do = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 10.0f, 0.1f},
    startSizeMin: 1.0f, startSizeMax: 3.0f, endSizeMin: 4.0f, endSizeMax: 6.0f, startHeightMin: 0.0f, startHeightMax: 0.0f,
    endHeightMin: 0.0f, endHeightMax: 0.0f, timeMin: 1.0f, timeMax: 2.0f, timeIntrPol: 0, timeAlphaFadeStart: 0.8f, attach2Object: 0,
    customTint: 1, tintIsRange: 0, tintA: {255, 255, 255, 200}, tintB: {255, 255, 255, 0}, minSpinDeg: 60.0f, maxSpinDeg: 90.0f,
    dirAndSpeed: VEC3(0.0f, 0.0f, 0.0f),
};

const FXPARAM_Shocksphere fxparam_shocksphere = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f},
    useObjectShape: 1, expandRetract: 1, atBSphereCenter: 1, alwaysUpright: 0, startShape: VEC3(1.0f, 1.0f, 1.0f),
    endShape: VEC3(1.0f, 1.0f, 1.0f), startSizeMin: 0.1f, startSizeMax: 0.1f, endSizeMin: 1.0f, endSizeMax: 1.0f, timeMin: 0.24f,
    timeMax: 0.32f, timeAlphaFadeStart: 0.6f, timeIntoScale: 0.4f, attach2Object: 0, customTint: 0, tintIsRange: 0, alternateTexture: 0,
    tintA: {255, 255, 255, 200}, tintB: {255, 255, 255, 150}, spinMajorAxisOnly: 1, minSpinDeg: 500.0f, maxSpinDeg: 600.0f,
    dirAndSpeed: VEC3(0.0f, 0.0f, 0.0f),
};

const FXPARAM_WaterRipple fxparam_water_ripple = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f},
    numMin: 1, numMax: 1, delay: 0.0f, delayMinMul: 0, delayMaxMul: 0, displace: 0.0f, displaceMinMul: 0, displaceMaxMul: 0,
    startSizeMin: 0.6f, startSizeMax: 1.2f, endSizeMin: 4.0f, endSizeMax: 9.0f, startHeightMin: 0.1f, startHeightMax: 0.1f,
    endHeightMin: 0.1f, endHeightMax: 0.1f, timeMin: 0.6f, timeMax: 1.6f, timeAlphaFadeStart: 0.7f, tintIsRange: 0,
    tintA: {255, 255, 255, 200}, tintB: {255, 255, 255, 150},
};

const FXPARAM_WaterRipple fxparam_water_ripple_water_droplet = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f},
    numMin: 1, numMax: 1, delay: 0.0f, delayMinMul: 0, delayMaxMul: 0, displace: 0.0f, displaceMinMul: 0, displaceMaxMul: 0,
    startSizeMin: 0.4f, startSizeMax: 0.6f, endSizeMin: 1.4f, endSizeMax: 2.4f, startHeightMin: 0.1f, startHeightMax: 0.1f,
    endHeightMin: 0.1f, endHeightMax: 0.1f, timeMin: 1.6f, timeMax: 2.7f, timeAlphaFadeStart: 0.9f, tintIsRange: 0,
    tintA: {255, 255, 255, 200}, tintB: {255, 255, 255, 150},
};

const FXPARAM_WaterRipple fxparam_dagobah_swamp_creature_ripples = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.1f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f},
    numMin: 4, numMax: 8, delay: 0.0f, delayMinMul: 0, delayMaxMul: 0, displace: 0.01f, displaceMinMul: 20, displaceMaxMul: 80,
    startSizeMin: 0.1f, startSizeMax: 0.1f, endSizeMin: 0.4f, endSizeMax: 0.7f, startHeightMin: 0.01f, startHeightMax: 0.01f,
    endHeightMin: 0.01f, endHeightMax: 0.01f, timeMin: 2.0f, timeMax: 3.0f, timeAlphaFadeStart: 0.2f, tintIsRange: 0,
    tintA: {255, 255, 255, 77}, tintB: {255, 255, 255, 43},
};

const FXPARAM_WaterSplash fxparam_water_splash = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f},
    startSizeMin: 1.0f, startSizeMax: 2.0f, endSizeMin: 8.0f, endSizeMax: 12.0f, startHeightMin: 5.0f, startHeightMax: 5.0f,
    endHeightMin: 50.0f, endHeightMax: 50.0f, timeMin: 1.0f, timeMax: 1.4f, timeIntoScale: 0.3f, timeAlphaFadeStart: 0.9f, tintIsRange: 0,
    tintA: {255, 255, 255, 150}, tintB: {255, 255, 255, 100}, dirAndSpeed: VEC3(0.0f, 0.0f, 0.0f),
};

const FXPARAM_ConTrail fxparam_con_trail_blue = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f},
    emitterOffset: VEC3(0.0f, 0.0f, 0.0f), numPoints: 16, sampleTime: 0.0166666f, ageTimeScale: 1.0f, texShiftSpeed: 0.2f,
    flatTrail: false, flatFacesCamera: false, textured: false, flipLocHdg: false, rotLoc90: false, oddsForTear: 10, tesselLevel: 4,
    sizeAtFront: 0.2f, sizeAtEnd: 0.0f, numColors: 16, col01: {119, 231, 255, 192}, col02: {95, 199, 243, 184}, col03: {71, 163, 235, 176},
    col04: {51, 123, 227, 168}, col05: {31, 83, 219, 160}, col06: {15, 39, 211, 152}, col07: {0, 0, 203, 144}, col08: {0, 0, 179, 136},
    col09: {0, 0, 155, 128}, col10: {0, 0, 135, 120}, col11: {0, 0, 111, 112}, col12: {0, 0, 87, 104}, col13: {0, 0, 67, 96},
    col14: {0, 0, 43, 88}, col15: {0, 0, 23, 80}, col16: {0, 0, 0, 72},
};

FxPart vfx_con_trail_blue_parts[] = {
    {FX_CON_TRAIL, &fxparam_con_trail_blue},
    {FX_LIST_END},
};

FxBranch vfx_con_trail_blue_branches[] = {{0, FX_ALWAYS, vfx_con_trail_blue_parts}};
FxGroup vfx_con_trail_blue_group = {0, 1, vfx_con_trail_blue_branches};
FxEvent vfx_con_trail_blue[] = {{"all", 0, false, {group: &vfx_con_trail_blue_group}}};

const FXPARAM_ConTrail fxparam_con_trail_red = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f},
    emitterOffset: VEC3(0.0f, 0.0f, 0.0f), numPoints: 16, sampleTime: 0.0166666f, ageTimeScale: 1.0f, texShiftSpeed: 0.2f,
    flatTrail: false, flatFacesCamera: false, textured: false, flipLocHdg: false, rotLoc90: false, oddsForTear: 10, tesselLevel: 4,
    sizeAtFront: 0.2f, sizeAtEnd: 0.0f, numColors: 16, col01: {255, 119, 231, 192}, col02: {243, 95, 199, 184}, col03: {235, 71, 163, 176},
    col04: {227, 51, 123, 168}, col05: {219, 31, 83, 160}, col06: {211, 15, 39, 152}, col07: {203, 0, 0, 144}, col08: {179, 0, 0, 136},
    col09: {155, 0, 0, 128}, col10: {135, 0, 0, 120}, col11: {111, 0, 0, 112}, col12: {87, 0, 0, 104}, col13: {67, 0, 0, 96},
    col14: {43, 0, 0, 88}, col15: {23, 0, 0, 80}, col16: {0, 0, 0, 72},
};

FxPart vfx_con_trail_red_parts[] = {
    {FX_CON_TRAIL, &fxparam_con_trail_red},
    {FX_LIST_END},
};

FxBranch vfx_con_trail_red_branches[] = {{0, FX_ALWAYS, vfx_con_trail_red_parts}};
FxGroup vfx_con_trail_red_group = {0, 1, vfx_con_trail_red_branches};
FxEvent vfx_con_trail_red[] = {{"all", 0, false, {group: &vfx_con_trail_red_group}}};

const FXPARAM_ConTrail fxparam_con_trail_white = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f},
    emitterOffset: VEC3(0.0f, 0.0f, 0.0f), numPoints: 16, sampleTime: 0.0166666f, ageTimeScale: 1.0f, texShiftSpeed: 0.2f,
    flatTrail: false, flatFacesCamera: false, textured: false, flipLocHdg: false, rotLoc90: false, oddsForTear: 10, tesselLevel: 4,
    sizeAtFront: 0.2f, sizeAtEnd: 0.0f, numColors: 16, col01: {255, 255, 255, 192}, col02: {243, 243, 243, 184},
    col03: {235, 235, 235, 176}, col04: {227, 227, 227, 168}, col05: {219, 219, 219, 160}, col06: {211, 211, 211, 152},
    col07: {203, 203, 203, 144}, col08: {179, 179, 179, 136}, col09: {155, 155, 155, 128}, col10: {135, 135, 135, 120},
    col11: {111, 111, 111, 112}, col12: {87, 87, 87, 104}, col13: {67, 67, 67, 96}, col14: {43, 43, 43, 88}, col15: {23, 23, 23, 80},
    col16: {0, 0, 0, 72},
};

FxPart vfx_con_trail_white_parts[] = {
    {FX_CON_TRAIL, &fxparam_con_trail_white},
    {FX_LIST_END},
};

FxBranch vfx_con_trail_white_branches[] = {{0, FX_ALWAYS, vfx_con_trail_white_parts}};
FxGroup vfx_con_trail_white_group = {0, 1, vfx_con_trail_white_branches};
FxEvent vfx_con_trail_white[] = {{"all", 0, false, {group: &vfx_con_trail_white_group}}};

const FXPARAM_ConTrail fxparam_con_trail_green = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f},
    emitterOffset: VEC3(0.0f, 0.0f, 0.0f), numPoints: 16, sampleTime: 0.0166666f, ageTimeScale: 1.0f, texShiftSpeed: 0.2f,
    flatTrail: false, flatFacesCamera: false, textured: false, flipLocHdg: false, rotLoc90: false, oddsForTear: 10, tesselLevel: 4,
    sizeAtFront: 0.2f, sizeAtEnd: 0.0f, numColors: 16, col01: {231, 255, 119, 192}, col02: {199, 243, 95, 184}, col03: {163, 235, 71, 176},
    col04: {123, 227, 51, 168}, col05: {83, 219, 31, 160}, col06: {39, 211, 15, 152}, col07: {0, 203, 0, 144}, col08: {0, 179, 0, 136},
    col09: {0, 155, 0, 128}, col10: {0, 135, 0, 120}, col11: {0, 111, 0, 112}, col12: {0, 87, 0, 104}, col13: {0, 67, 0, 96},
    col14: {0, 43, 0, 88}, col15: {0, 23, 0, 80}, col16: {0, 0, 0, 72},
};

FxPart vfx_con_trail_green_parts[] = {
    {FX_CON_TRAIL, &fxparam_con_trail_green},
    {FX_LIST_END},
};

FxBranch vfx_con_trail_green_branches[] = {{0, FX_ALWAYS, vfx_con_trail_green_parts}};
FxGroup vfx_con_trail_green_group = {0, 1, vfx_con_trail_green_branches};
FxEvent vfx_con_trail_green[] = {{"all", 0, false, {group: &vfx_con_trail_green_group}}};

const FXPARAM_ConTrail fxparam_atmosphere_con_trail_white = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f},
    emitterOffset: VEC3(0.0f, 0.0f, 0.0f), numPoints: 16, sampleTime: 0.0166666f, ageTimeScale: 1.0f, texShiftSpeed: 0.2f, flatTrail: true,
    flatFacesCamera: false, textured: true, flipLocHdg: false, rotLoc90: true, oddsForTear: 10, tesselLevel: 4, sizeAtFront: 0.2f,
    sizeAtEnd: 0.0f, numColors: 16, col01: {127, 127, 127, 215}, col02: {119, 119, 119, 199}, col03: {107, 107, 107, 183},
    col04: {99, 99, 99, 171}, col05: {91, 91, 91, 155}, col06: {83, 83, 83, 143}, col07: {75, 75, 75, 127}, col08: {67, 67, 67, 115},
    col09: {59, 59, 59, 99}, col10: {51, 51, 51, 83}, col11: {39, 39, 39, 71}, col12: {31, 31, 31, 55}, col13: {23, 23, 23, 43},
    col14: {15, 15, 15, 27}, col15: {7, 7, 7, 11}, col16: {0, 0, 0, 0},
};

const FXPARAM_ConTrail fxparam_contrails_xwing = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f},
    emitterOffset: VEC3(0.0f, 0.0f, 0.0f), numPoints: 16, sampleTime: 0.0166666f, ageTimeScale: 1.0f, texShiftSpeed: 0.2f, flatTrail: true,
    flatFacesCamera: true, textured: true, flipLocHdg: true, rotLoc90: true, oddsForTear: 4, tesselLevel: 4, sizeAtFront: 0.2f,
    sizeAtEnd: 0.0f, numColors: 16, col01: {127, 127, 127, 215}, col02: {119, 119, 119, 199}, col03: {107, 107, 107, 183},
    col04: {99, 99, 99, 171}, col05: {91, 91, 91, 155}, col06: {83, 83, 83, 143}, col07: {75, 75, 75, 127}, col08: {67, 67, 67, 115},
    col09: {59, 59, 59, 99}, col10: {51, 51, 51, 83}, col11: {39, 39, 39, 71}, col12: {31, 31, 31, 55}, col13: {23, 23, 23, 43},
    col14: {15, 15, 15, 27}, col15: {7, 7, 7, 11}, col16: {0, 0, 0, 0},
};

const FXPARAM_ConTrail fxparam_contrails_awing = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f},
    emitterOffset: VEC3(0.0f, 0.0f, 0.0f), numPoints: 16, sampleTime: 0.0166666f, ageTimeScale: 1.0f, texShiftSpeed: 0.2f, flatTrail: true,
    flatFacesCamera: true, textured: true, flipLocHdg: true, rotLoc90: true, oddsForTear: 4, tesselLevel: 4, sizeAtFront: 0.2f,
    sizeAtEnd: 0.0f, numColors: 16, col01: {127, 127, 127, 215}, col02: {119, 119, 119, 199}, col03: {107, 107, 107, 183},
    col04: {99, 99, 99, 171}, col05: {91, 91, 91, 155}, col06: {83, 83, 83, 143}, col07: {75, 75, 75, 127}, col08: {67, 67, 67, 115},
    col09: {59, 59, 59, 99}, col10: {51, 51, 51, 83}, col11: {39, 39, 39, 71}, col12: {31, 31, 31, 55}, col13: {23, 23, 23, 43},
    col14: {15, 15, 15, 27}, col15: {7, 7, 7, 11}, col16: {0, 0, 0, 0},
};

const FXPARAM_ConTrail fxparam_contrails_speeder = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f},
    emitterOffset: VEC3(0.0f, 0.0f, 0.0f), numPoints: 16, sampleTime: 0.0166666f, ageTimeScale: 1.0f, texShiftSpeed: 0.2f, flatTrail: true,
    flatFacesCamera: true, textured: true, flipLocHdg: true, rotLoc90: true, oddsForTear: 4, tesselLevel: 4, sizeAtFront: 0.2f,
    sizeAtEnd: 0.0f, numColors: 16, col01: {127, 127, 127, 215}, col02: {119, 119, 119, 199}, col03: {107, 107, 107, 183},
    col04: {99, 99, 99, 171}, col05: {91, 91, 91, 155}, col06: {83, 83, 83, 143}, col07: {75, 75, 75, 127}, col08: {67, 67, 67, 115},
    col09: {59, 59, 59, 99}, col10: {51, 51, 51, 83}, col11: {39, 39, 39, 71}, col12: {31, 31, 31, 55}, col13: {23, 23, 23, 43},
    col14: {15, 15, 15, 27}, col15: {7, 7, 7, 11}, col16: {0, 0, 0, 0},
};

const FXPARAM_ConTrail fxparam_contrails_skyhopper = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f},
    emitterOffset: VEC3(0.0f, 0.0f, 0.0f), numPoints: 16, sampleTime: 0.0166666f, ageTimeScale: 1.0f, texShiftSpeed: 0.2f, flatTrail: true,
    flatFacesCamera: true, textured: true, flipLocHdg: true, rotLoc90: true, oddsForTear: 4, tesselLevel: 4, sizeAtFront: 0.2f,
    sizeAtEnd: 0.0f, numColors: 16, col01: {127, 127, 127, 215}, col02: {119, 119, 119, 199}, col03: {107, 107, 107, 183},
    col04: {99, 99, 99, 171}, col05: {91, 91, 91, 155}, col06: {83, 83, 83, 143}, col07: {75, 75, 75, 127}, col08: {67, 67, 67, 115},
    col09: {59, 59, 59, 99}, col10: {51, 51, 51, 83}, col11: {39, 39, 39, 71}, col12: {31, 31, 31, 55}, col13: {23, 23, 23, 43},
    col14: {15, 15, 15, 27}, col15: {7, 7, 7, 11}, col16: {0, 0, 0, 0},
};

const FXPARAM_ConTrail fxparam_contrails_shuttle = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f},
    emitterOffset: VEC3(0.0f, 0.0f, 0.0f), numPoints: 16, sampleTime: 0.0166666f, ageTimeScale: 1.0f, texShiftSpeed: 0.2f, flatTrail: true,
    flatFacesCamera: true, textured: true, flipLocHdg: true, rotLoc90: true, oddsForTear: 4, tesselLevel: 4, sizeAtFront: 0.2f,
    sizeAtEnd: 0.0f, numColors: 16, col01: {127, 127, 127, 215}, col02: {119, 119, 119, 199}, col03: {107, 107, 107, 183},
    col04: {99, 99, 99, 171}, col05: {91, 91, 91, 155}, col06: {83, 83, 83, 143}, col07: {75, 75, 75, 127}, col08: {67, 67, 67, 115},
    col09: {59, 59, 59, 99}, col10: {51, 51, 51, 83}, col11: {39, 39, 39, 71}, col12: {31, 31, 31, 55}, col13: {23, 23, 23, 43},
    col14: {15, 15, 15, 27}, col15: {7, 7, 7, 11}, col16: {0, 0, 0, 0},
};

const FXPARAM_ConTrail fxparam_contrails_nsf = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f},
    emitterOffset: VEC3(0.0f, 0.0f, 0.0f), numPoints: 16, sampleTime: 0.0166666f, ageTimeScale: 1.0f, texShiftSpeed: 0.2f, flatTrail: true,
    flatFacesCamera: true, textured: true, flipLocHdg: true, rotLoc90: true, oddsForTear: 4, tesselLevel: 4, sizeAtFront: 0.2f,
    sizeAtEnd: 0.0f, numColors: 16, col01: {127, 127, 127, 215}, col02: {119, 119, 119, 199}, col03: {107, 107, 107, 183},
    col04: {99, 99, 99, 171}, col05: {91, 91, 91, 155}, col06: {83, 83, 83, 143}, col07: {75, 75, 75, 127}, col08: {67, 67, 67, 115},
    col09: {59, 59, 59, 99}, col10: {51, 51, 51, 83}, col11: {39, 39, 39, 71}, col12: {31, 31, 31, 55}, col13: {23, 23, 23, 43},
    col14: {15, 15, 15, 27}, col15: {7, 7, 7, 11}, col16: {0, 0, 0, 0},
};

const FXPARAM_ConTrail fxparam_contrails_jsf = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f},
    emitterOffset: VEC3(0.0f, 0.0f, 0.0f), numPoints: 16, sampleTime: 0.0166666f, ageTimeScale: 1.0f, texShiftSpeed: 0.2f, flatTrail: true,
    flatFacesCamera: true, textured: true, flipLocHdg: true, rotLoc90: true, oddsForTear: 4, tesselLevel: 4, sizeAtFront: 0.2f,
    sizeAtEnd: 0.0f, numColors: 16, col01: {127, 127, 127, 215}, col02: {119, 119, 119, 199}, col03: {107, 107, 107, 183},
    col04: {99, 99, 99, 171}, col05: {91, 91, 91, 155}, col06: {83, 83, 83, 143}, col07: {75, 75, 75, 127}, col08: {67, 67, 67, 115},
    col09: {59, 59, 59, 99}, col10: {51, 51, 51, 83}, col11: {39, 39, 39, 71}, col12: {31, 31, 31, 55}, col13: {23, 23, 23, 43},
    col14: {15, 15, 15, 27}, col15: {7, 7, 7, 11}, col16: {0, 0, 0, 0},
};

const FXPARAM_ConTrail fxparam_contrails_tycho_speeder_bike = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f},
    emitterOffset: VEC3(0.0f, 0.0f, -2.0f), numPoints: 24, sampleTime: 0.0166f, ageTimeScale: 1.0f, texShiftSpeed: -2.0f, flatTrail: true,
    flatFacesCamera: true, textured: true, flipLocHdg: true, rotLoc90: true, oddsForTear: 0, tesselLevel: 4, sizeAtFront: 0.4f,
    sizeAtEnd: 0.0f, numColors: 16, col01: {84, 81, 96, 240}, col02: {90, 107, 135, 230}, col03: {107, 107, 107, 210},
    col04: {99, 99, 99, 200}, col05: {91, 91, 91, 190}, col06: {83, 83, 83, 180}, col07: {75, 75, 75, 170}, col08: {67, 67, 67, 160},
    col09: {59, 59, 59, 150}, col10: {51, 51, 51, 140}, col11: {39, 39, 39, 130}, col12: {31, 31, 31, 120}, col13: {23, 23, 23, 90},
    col14: {15, 15, 15, 40}, col15: {7, 7, 7, 10}, col16: {0, 0, 0, 0},
};

const FXPARAM_ExploStreak fxparam_explo_streak = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f},
    sizeOfPool: 64, numParticlesMin: 64, numParticlesMax: 64, releasePerSecMin: 300.0f, releasePerSecMax: 300.0f, lifeTimeMin: 1.0f,
    lifeTimeMax: 2.0f, emitSpeedMin: 2.0f, emitSpeedMax: 5.0f, gravity: 5.0f, emitSizeMin: 8.0f, emitSizeMax: 12.0f, sizeGrowMin: -2.0f,
    sizeGrowMax: -4.0f, emitRadiusMin: 0.0f, emitRadiusMax: 1.0f, emitAngleMin: 90.0f, emitAngleMax: 90.0f,
    tints: {
        {{255, 252, 210, 255}, {210, 0, 0, 255}}, {{255, 255, 255, 255}, {64, 0, 0, 255}}, {{255, 255, 0, 255}, {64, 0, 0, 255}},
        {{255, 0, 0, 255}, {64, 0, 0, 255}},
    },
    oddsForLines: 20, colorIterateMaxOffset: 0.0f, colorIterateSpeedMin: 0.4f, colorIterateSpeedMax: 0.6f, alphaDecreasePerSecMin: 500.0f,
    alphaDecreasePerSecMax: 500.0f,
};

const FXPARAM_TwisterTest fxparam_twister_test = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 20.0f, 0.0f), 30.0f, 1.0f}, lod: {{500.0f, 1000.0f, 3000.0f}},
    sizeOfPool: 1280, poolSizeMaxKB: 0, numParticlesMin: -1, numParticlesMax: 0, releasePerSecMin: 500.0f, releasePerSecMax: 500.0f,
    twistRotSpeedMin: 90.0f, twistRotSpeedMax: 360.0f, twistRotDecayMin: 60.0f, twistRotDecayMax: 80.0f, twistRotMinimum: 5.0f,
    particleYSpeedMin: 10.0f, particleYSpeedMax: 20.0f, emitSizeMin: 30.0f, emitSizeMax: 42.0f, sizeGrowMin: 1.0f, sizeGrowMax: 2.0f,
    baseRadiusMin: 1.0f, baseRadiusMax: 1.0f, emitRadiusScaleMin: 0.2f, emitRadiusScaleMax: 1.0f, topRadiusMin: 10.0f, topRadiusMax: 10.0f,
    exitLifetimeMin: 1.0f, exitLifetimeMax: 2.0f, gravity: 20.0f, numberOfRings: 10, heightPerRing: 2.0f, shape0to4: 0,
    ringTimeDisplaceMin: 0.8f, ringTimeDisplaceMax: 0.8f, ringDisplaceScaleMin: 1.0f, ringDisplaceScaleMax: 1.0f,
    ringDisplaceSpeedMin: 0.5f, ringDisplaceSpeedMax: 0.5f, ringTiltScaleMin: 1.0f, ringTiltScaleMax: 1.0f, ringTiltMinDeg: 40.0f,
    ringTiltMaxDeg: 40.0f,
    tints: {
        {{149, 112, 25, 100}, {149, 112, 25, 40}}, {{182, 136, 30, 100}, {182, 136, 30, 40}}, {{79, 59, 13, 100}, {79, 59, 13, 40}},
        {{137, 122, 81, 100}, {137, 122, 81, 40}},
    },
    oddsForLines: 60, lineFPSLengthMin: 1, lineFPSLengthMax: 4, colorIterateMaxOffset: 0.0f, colorIterateSpeedMin: 0.4f,
    colorIterateSpeedMax: 0.6f, alphaDecreasePerSecMin: 200.0f, alphaDecreasePerSecMax: 200.0f,
};

const FXPARAM_TwisterTest fxparam_smoke_detail_twister = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f}, lod: {{500.0f, 1000.0f, 3000.0f}},
    sizeOfPool: 1024, poolSizeMaxKB: 10, numParticlesMin: -1, numParticlesMax: 0, releasePerSecMin: 40.0f, releasePerSecMax: 40.0f,
    twistRotSpeedMin: 20.0f, twistRotSpeedMax: 90.0f, twistRotDecayMin: 10.0f, twistRotDecayMax: 20.0f, twistRotMinimum: 2.0f,
    particleYSpeedMin: 10.0f, particleYSpeedMax: 24.0f, emitSizeMin: 30.0f, emitSizeMax: 42.0f, sizeGrowMin: 1.0f, sizeGrowMax: 2.0f,
    baseRadiusMin: 1.0f, baseRadiusMax: 1.0f, emitRadiusScaleMin: 0.3f, emitRadiusScaleMax: 0.8f, topRadiusMin: 12.0f, topRadiusMax: 12.0f,
    exitLifetimeMin: 1.0f, exitLifetimeMax: 2.0f, gravity: 0.0f, numberOfRings: 10, heightPerRing: 8.0f, shape0to4: 1,
    ringTimeDisplaceMin: 0.8f, ringTimeDisplaceMax: 0.8f, ringDisplaceScaleMin: 0.4f, ringDisplaceScaleMax: 0.5f,
    ringDisplaceSpeedMin: 0.3f, ringDisplaceSpeedMax: 0.3f, ringTiltScaleMin: 0.4f, ringTiltScaleMax: 0.4f, ringTiltMinDeg: 20.0f,
    ringTiltMaxDeg: 20.0f,
    tints: {
        {{32, 32, 32, 60}, {0, 0, 0, 20}}, {{8, 8, 8, 60}, {96, 96, 96, 20}}, {{255, 255, 255, 40}, {128, 128, 128, 10}},
        {{128, 128, 128, 50}, {64, 64, 64, 20}},
    },
    oddsForLines: 60, lineFPSLengthMin: 2, lineFPSLengthMax: 5, colorIterateMaxOffset: 0.1f, colorIterateSpeedMin: 0.1f,
    colorIterateSpeedMax: 0.2f, alphaDecreasePerSecMin: 200.0f, alphaDecreasePerSecMax: 200.0f,
};

const FXPARAM_SurfaceDigIn fxparam_surface_dig_in = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 10.0f, 0.1f},
    sizeOfPool: 128, emitterOffset: VEC3(0.0f, 0.0f, 0.0f), cameraRelative: false, numParticlesMin: 20, numParticlesMax: 30,
    releasePerSecMin: 50.0f, releasePerSecMax: 70.0f, emitSpeedMin: 6.0f, emitSpeedMax: 9.0f, animTimeScaleMin: 3.0f,
    animTimeScaleMax: 3.8f, emitSizeMin: 1.0f, emitSizeMax: 2.0f, sizeGrowMin: 1.0f, sizeGrowMax: 1.8f, emitRadiusMin: 0.0f,
    emitRadiusMax: 0.0f, emitAngleMin: 0.0f, emitAngleMax: 0.0f, smokeSizeAscendMin: 0.0f, smokeSizeAscendMax: 0.0f, lerpColorPairs: false,
    numRandomColors: 0, smokeTint01: {255, 255, 255, 100}, smokeTint02: {230, 230, 230, 60}, smokeTint03: {255, 255, 255, 200},
    smokeTint04: {255, 255, 255, 150}, smokeTint05: {255, 255, 255, 200}, smokeTint06: {255, 255, 255, 150},
    smokeTint07: {255, 255, 255, 200}, smokeTint08: {255, 255, 255, 150}, smokeAlphaDecreasePerSec: 100.0f,
};

const FXPARAM_SurfaceDigIn fxparam_surface_dig_in_gnd = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 10.0f, 0.1f},
    sizeOfPool: 128, emitterOffset: VEC3(0.0f, 0.0f, 0.0f), cameraRelative: false, numParticlesMin: 20, numParticlesMax: 30,
    releasePerSecMin: 50.0f, releasePerSecMax: 70.0f, emitSpeedMin: 3.0f, emitSpeedMax: 5.0f, animTimeScaleMin: 3.0f,
    animTimeScaleMax: 3.8f, emitSizeMin: 0.5f, emitSizeMax: 1.0f, sizeGrowMin: 1.0f, sizeGrowMax: 1.8f, emitRadiusMin: 0.0f,
    emitRadiusMax: 0.0f, emitAngleMin: 0.0f, emitAngleMax: 0.0f, smokeSizeAscendMin: 0.0f, smokeSizeAscendMax: 0.0f, lerpColorPairs: false,
    numRandomColors: 0, smokeTint01: {255, 255, 255, 100}, smokeTint02: {230, 230, 230, 60}, smokeTint03: {255, 255, 255, 200},
    smokeTint04: {255, 255, 255, 150}, smokeTint05: {255, 255, 255, 200}, smokeTint06: {255, 255, 255, 150},
    smokeTint07: {255, 255, 255, 200}, smokeTint08: {255, 255, 255, 150}, smokeAlphaDecreasePerSec: 100.0f,
};

const FXPARAM_SurfacePointSplash fxparam_surface_point_splash_water1 = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 30.0f, 0.0f), 42.0f, 1.0f}, lod: {{800.0f, 1600.0f, 3000.0f}},
    sizeOfPool: 512, emitDuration: 0.0f, preRoll: 0.0f, impactDirVsNormal: 0.2f, lifeTimeMin: 1.5f, lifeTimeMax: 2.0f, emitRadiusMin: 1.0f,
    emitRadiusMax: 2.5f, emitHeightMin: 0.0f, emitHeightMax: 5.0f, emitSpeedMin: 20.0f, emitSpeedMax: 45.0f, emitOutscale: 0.0f,
    emitOutscaleMinMul: 1, emitOutscaleMaxMul: 1, emitDirJitter: 30.0f, emitSpeedYBoostMin: 0.0f, emitSpeedYBoostMax: 20.0f,
    gravityY: 60.0f, gravityXZ: 10.0f, additiveBlending: false, useLandscapeColor: false, causeWaterRipples: 0, alphaMin: 200,
    alphaMax: 200, pointSizeMin: 12, pointSizeMax: 24, pointSizeCounterScale: 500.0f, col_HUE_percentage: 0.01f, col_SAT_percentage: 0.1f,
    col_BRI_percentage: 0.05f, baseColor: {255, 255, 255, 255}, alphaDecPerSec: 100.0f,
};

const FXPARAM_SurfacePointSplash fxparam_surface_point_splash_water2 = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 30.0f, 0.0f), 42.0f, 1.0f}, lod: {{800.0f, 1600.0f, 3000.0f}},
    sizeOfPool: 512, emitDuration: 0.0f, preRoll: 0.0f, impactDirVsNormal: 0.2f, lifeTimeMin: 1.0f, lifeTimeMax: 1.7f, emitRadiusMin: 0.8f,
    emitRadiusMax: 2.0f, emitHeightMin: 0.0f, emitHeightMax: 4.0f, emitSpeedMin: 16.0f, emitSpeedMax: 32.0f, emitOutscale: 0.0f,
    emitOutscaleMinMul: 1, emitOutscaleMaxMul: 1, emitDirJitter: 40.0f, emitSpeedYBoostMin: 0.0f, emitSpeedYBoostMax: 14.0f,
    gravityY: 60.0f, gravityXZ: 5.0f, additiveBlending: false, useLandscapeColor: false, causeWaterRipples: 0, alphaMin: 200,
    alphaMax: 230, pointSizeMin: 12, pointSizeMax: 24, pointSizeCounterScale: 500.0f, col_HUE_percentage: 0.01f, col_SAT_percentage: 0.1f,
    col_BRI_percentage: 0.05f, baseColor: {235, 235, 255, 255}, alphaDecPerSec: 100.0f,
};

const FXPARAM_SurfacePointSplash fxparam_surface_point_splash_water3 = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 30.0f, 0.0f), 42.0f, 1.0f}, lod: {{800.0f, 1600.0f, 3000.0f}},
    sizeOfPool: 512, emitDuration: 0.0f, preRoll: 0.0f, impactDirVsNormal: 0.5f, lifeTimeMin: 1.0f, lifeTimeMax: 1.7f, emitRadiusMin: 0.8f,
    emitRadiusMax: 2.0f, emitHeightMin: 0.0f, emitHeightMax: 4.0f, emitSpeedMin: 30.0f, emitSpeedMax: 50.0f, emitOutscale: 0.0f,
    emitOutscaleMinMul: 1, emitOutscaleMaxMul: 1, emitDirJitter: 10.0f, emitSpeedYBoostMin: 10.0f, emitSpeedYBoostMax: 20.0f,
    gravityY: 60.0f, gravityXZ: 5.0f, additiveBlending: false, useLandscapeColor: false, causeWaterRipples: 0, alphaMin: 200,
    alphaMax: 230, pointSizeMin: 12, pointSizeMax: 24, pointSizeCounterScale: 500.0f, col_HUE_percentage: 0.01f, col_SAT_percentage: 0.1f,
    col_BRI_percentage: 0.05f, baseColor: {225, 225, 255, 255}, alphaDecPerSec: 100.0f,
};

const FXPARAM_FootPrint fxparam_foot_print_atst = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    type: 0,
};

FxPart vfx_footprint_atst_parts[] = {
    {FX_FOOT_PRINT, &fxparam_foot_print_atst},
    {FX_LIST_END},
};

FxBranch vfx_footprint_atst_branches[] = {{0, FX_ALWAYS, vfx_footprint_atst_parts}};
FxGroup vfx_footprint_atst_group = {0, 1, vfx_footprint_atst_branches};
FxEvent vfx_footprint_atst[] = {{"all", 0, false, {group: &vfx_footprint_atst_group}}};

const FXPARAM_FootPrint fxparam_foot_print_atat = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    type: 1,
};

FxPart vfx_footprint_atat_parts[] = {
    {FX_FOOT_PRINT, &fxparam_foot_print_atat},
    {FX_LIST_END},
};

FxBranch vfx_footprint_atat_branches[] = {{0, FX_ALWAYS, vfx_footprint_atat_parts}};
FxGroup vfx_footprint_atat_group = {0, 1, vfx_footprint_atat_branches};
FxEvent vfx_footprint_atat[] = {{"all", 0, false, {group: &vfx_footprint_atat_group}}};

const FXPARAM_FootPrint fxparam_foot_print_character = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    type: 2,
};

FxPart vfx_footprint_character_parts[] = {
    {FX_FOOT_PRINT, &fxparam_foot_print_character},
    {FX_LIST_END},
};

FxBranch vfx_footprint_character_branches[] = {{0, FX_ALWAYS, vfx_footprint_character_parts}};
FxGroup vfx_footprint_character_group = {0, 1, vfx_footprint_character_branches};
FxEvent vfx_footprint_character[] = {{"all", 0, false, {group: &vfx_footprint_character_group}}};

const FXPARAM_FootPrint fxparam_foot_print_taun_taun = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    type: 3,
};

FxPart vfx_footprint_taun_taun_parts[] = {
    {FX_FOOT_PRINT, &fxparam_foot_print_taun_taun},
    {FX_LIST_END},
};

FxBranch vfx_footprint_taun_taun_branches[] = {{0, FX_ALWAYS, vfx_footprint_taun_taun_parts}};
FxGroup vfx_footprint_taun_taun_group = {0, 1, vfx_footprint_taun_taun_branches};
FxEvent vfx_footprint_taun_taun[] = {{"all", 0, false, {group: &vfx_footprint_taun_taun_group}}};

const FXPARAM_CraftSurfaceDust fxparam_craft_surface_dust_xwing = {
    pPrio: 0, pProtected: false, pAttached: true, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 50.0f, 1.0f}, lod: {{1000.0f, 3000.0f, 5000.0f}},
    poolSize: 96, releasePerSec: 250, maxHeightAbove: 10.0f, speedScaleObj: 0.6f, gravityY: -20.0f, lifetime: 0.1f, lifetimeMinMul: 2,
    lifetimeMaxMul: 4, size: 0.5f, sizeMinMul: 4, sizeMaxMul: 8, grow: -0.5f, growMinMul: 4, growMaxMul: 6, fade: 10.0f, fadeMinMul: 40,
    fadeMaxMul: 50, edgeScale: 1.2f, edgeMinLen1: 0.1f, edgeMinLen2: 0.2f, edgeMinLen4: 0.4f, upliftRot: 1.0f, upliftMinMul: 1,
    upliftMaxMul: 7, sideRot: 1.0f, sideMinMul: 0, sideMaxMul: 2, yBias: 0.1f, yScale: 1.1f, covFadeBegin: 0.5f, covFadeEnd: 1.5f,
    colorAlphaMin: 50, colorAlphaMax: 80, waterAlphaMin: 50, waterAlphaMax: 80,
};

const FXPARAM_CraftSurfaceDust fxparam_craft_surface_dust_awing = {
    pPrio: 0, pProtected: false, pAttached: true, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 50.0f, 1.0f}, lod: {{1000.0f, 3000.0f, 5000.0f}},
    poolSize: 96, releasePerSec: 250, maxHeightAbove: 12.0f, speedScaleObj: 0.6f, gravityY: -20.0f, lifetime: 0.1f, lifetimeMinMul: 2,
    lifetimeMaxMul: 4, size: 0.4f, sizeMinMul: 3, sizeMaxMul: 6, grow: -0.5f, growMinMul: 4, growMaxMul: 6, fade: 10.0f, fadeMinMul: 40,
    fadeMaxMul: 50, edgeScale: 1.4f, edgeMinLen1: 0.1f, edgeMinLen2: 0.2f, edgeMinLen4: 0.4f, upliftRot: 1.0f, upliftMinMul: 1,
    upliftMaxMul: 7, sideRot: 1.0f, sideMinMul: 0, sideMaxMul: 2, yBias: 0.1f, yScale: 1.1f, covFadeBegin: 0.5f, covFadeEnd: 1.5f,
    colorAlphaMin: 50, colorAlphaMax: 80, waterAlphaMin: 50, waterAlphaMax: 80,
};

const FXPARAM_CraftSurfaceDust fxparam_craft_surface_dust_bwing = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 50.0f, 1.0f}, lod: {{1000.0f, 3000.0f, 5000.0f}},
    poolSize: 96, releasePerSec: 250, maxHeightAbove: 12.0f, speedScaleObj: 0.6f, gravityY: -15.0f, lifetime: 0.1f, lifetimeMinMul: 2,
    lifetimeMaxMul: 4, size: 0.6f, sizeMinMul: 4, sizeMaxMul: 8, grow: -0.5f, growMinMul: 4, growMaxMul: 6, fade: 10.0f, fadeMinMul: 40,
    fadeMaxMul: 50, edgeScale: 1.0f, edgeMinLen1: 0.1f, edgeMinLen2: 0.2f, edgeMinLen4: 0.4f, upliftRot: 1.0f, upliftMinMul: 3,
    upliftMaxMul: 10, sideRot: 1.0f, sideMinMul: 0, sideMaxMul: 5, yBias: 0.2f, yScale: 1.3f, covFadeBegin: 0.5f, covFadeEnd: 1.5f,
    colorAlphaMin: 50, colorAlphaMax: 80, waterAlphaMin: 50, waterAlphaMax: 80,
};

const FXPARAM_CraftSurfaceDust fxparam_craft_surface_dust_cloudcar = {
    pPrio: 0, pProtected: false, pAttached: true, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 50.0f, 1.0f}, lod: {{1000.0f, 3000.0f, 5000.0f}},
    poolSize: 96, releasePerSec: 250, maxHeightAbove: 12.0f, speedScaleObj: 0.6f, gravityY: -20.0f, lifetime: 0.1f, lifetimeMinMul: 2,
    lifetimeMaxMul: 4, size: 0.4f, sizeMinMul: 3, sizeMaxMul: 6, grow: -0.5f, growMinMul: 4, growMaxMul: 6, fade: 10.0f, fadeMinMul: 40,
    fadeMaxMul: 50, edgeScale: 1.6f, edgeMinLen1: 0.1f, edgeMinLen2: 0.2f, edgeMinLen4: 0.4f, upliftRot: 1.0f, upliftMinMul: 3,
    upliftMaxMul: 7, sideRot: 1.0f, sideMinMul: 0, sideMaxMul: 2, yBias: 0.2f, yScale: 1.1f, covFadeBegin: 0.5f, covFadeEnd: 1.5f,
    colorAlphaMin: 50, colorAlphaMax: 80, waterAlphaMin: 50, waterAlphaMax: 80,
};

const FXPARAM_CraftSurfaceDust fxparam_craft_surface_dust_snowspeeder = {
    pPrio: 0, pProtected: false, pAttached: true, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 50.0f, 1.0f}, lod: {{1000.0f, 3000.0f, 5000.0f}},
    poolSize: 96, releasePerSec: 250, maxHeightAbove: 4.0f, speedScaleObj: 0.6f, gravityY: -20.0f, lifetime: 0.1f, lifetimeMinMul: 2,
    lifetimeMaxMul: 4, size: 0.4f, sizeMinMul: 3, sizeMaxMul: 6, grow: -0.5f, growMinMul: 4, growMaxMul: 6, fade: 10.0f, fadeMinMul: 40,
    fadeMaxMul: 50, edgeScale: 1.6f, edgeMinLen1: 0.1f, edgeMinLen2: 0.2f, edgeMinLen4: 0.4f, upliftRot: 1.0f, upliftMinMul: 3,
    upliftMaxMul: 7, sideRot: 1.0f, sideMinMul: 0, sideMaxMul: 4, yBias: 0.2f, yScale: 1.1f, covFadeBegin: 0.5f, covFadeEnd: 1.5f,
    colorAlphaMin: 50, colorAlphaMax: 80, waterAlphaMin: 50, waterAlphaMax: 80,
};

const FXPARAM_CraftSurfaceDust fxparam_craft_surface_dust_ywing = {
    pPrio: 0, pProtected: false, pAttached: true, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 50.0f, 1.0f}, lod: {{1000.0f, 3000.0f, 5000.0f}},
    poolSize: 96, releasePerSec: 250, maxHeightAbove: 18.0f, speedScaleObj: 0.9f, gravityY: -16.0f, lifetime: 0.1f, lifetimeMinMul: 2,
    lifetimeMaxMul: 4, size: 0.4f, sizeMinMul: 3, sizeMaxMul: 6, grow: -0.5f, growMinMul: 4, growMaxMul: 6, fade: 10.0f, fadeMinMul: 40,
    fadeMaxMul: 50, edgeScale: 2.0f, edgeMinLen1: 0.1f, edgeMinLen2: 0.2f, edgeMinLen4: 0.4f, upliftRot: 1.0f, upliftMinMul: 3,
    upliftMaxMul: 7, sideRot: 1.0f, sideMinMul: 0, sideMaxMul: 4, yBias: 0.3f, yScale: 1.2f, covFadeBegin: 0.5f, covFadeEnd: 1.5f,
    colorAlphaMin: 60, colorAlphaMax: 80, waterAlphaMin: 50, waterAlphaMax: 80,
};

const FXPARAM_CraftSurfaceDust fxparam_craft_surface_dust_falcon = {
    pPrio: 0, pProtected: false, pAttached: true, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 50.0f, 1.0f}, lod: {{1000.0f, 3000.0f, 5000.0f}},
    poolSize: 96, releasePerSec: 250, maxHeightAbove: 14.0f, speedScaleObj: 0.9f, gravityY: -16.0f, lifetime: 0.1f, lifetimeMinMul: 2,
    lifetimeMaxMul: 4, size: 0.8f, sizeMinMul: 6, sizeMaxMul: 8, grow: -0.5f, growMinMul: 4, growMaxMul: 6, fade: 10.0f, fadeMinMul: 40,
    fadeMaxMul: 50, edgeScale: 1.4f, edgeMinLen1: 0.1f, edgeMinLen2: 0.2f, edgeMinLen4: 0.4f, upliftRot: 1.0f, upliftMinMul: 1,
    upliftMaxMul: 7, sideRot: 1.0f, sideMinMul: 0, sideMaxMul: 2, yBias: 0.1f, yScale: 1.1f, covFadeBegin: 0.5f, covFadeEnd: 1.5f,
    colorAlphaMin: 50, colorAlphaMax: 80, waterAlphaMin: 50, waterAlphaMax: 80,
};

const FXPARAM_CraftSurfaceDust fxparam_craft_surface_dust_tie_advanced = {
    pPrio: 0, pProtected: false, pAttached: true, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 50.0f, 1.0f}, lod: {{1000.0f, 3000.0f, 5000.0f}},
    poolSize: 96, releasePerSec: 250, maxHeightAbove: 10.0f, speedScaleObj: 0.9f, gravityY: -22.0f, lifetime: 0.1f, lifetimeMinMul: 2,
    lifetimeMaxMul: 4, size: 0.6f, sizeMinMul: 3, sizeMaxMul: 5, grow: -0.5f, growMinMul: 4, growMaxMul: 6, fade: 14.0f, fadeMinMul: 40,
    fadeMaxMul: 50, edgeScale: 1.4f, edgeMinLen1: 0.1f, edgeMinLen2: 0.2f, edgeMinLen4: 0.4f, upliftRot: 1.0f, upliftMinMul: 1,
    upliftMaxMul: 7, sideRot: 1.0f, sideMinMul: 0, sideMaxMul: 2, yBias: 0.1f, yScale: 1.1f, covFadeBegin: 0.5f, covFadeEnd: 1.5f,
    colorAlphaMin: 40, colorAlphaMax: 70, waterAlphaMin: 30, waterAlphaMax: 50,
};

const FXPARAM_CraftSurfaceDust fxparam_craft_surface_dust_tie_fighter = {
    pPrio: 0, pProtected: false, pAttached: true, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 50.0f, 1.0f}, lod: {{1000.0f, 3000.0f, 5000.0f}},
    poolSize: 96, releasePerSec: 250, maxHeightAbove: 10.0f, speedScaleObj: 0.9f, gravityY: -22.0f, lifetime: 0.1f, lifetimeMinMul: 2,
    lifetimeMaxMul: 4, size: 0.6f, sizeMinMul: 3, sizeMaxMul: 5, grow: -0.5f, growMinMul: 4, growMaxMul: 6, fade: 14.0f, fadeMinMul: 40,
    fadeMaxMul: 50, edgeScale: 1.4f, edgeMinLen1: 0.1f, edgeMinLen2: 0.2f, edgeMinLen4: 0.4f, upliftRot: 1.0f, upliftMinMul: 1,
    upliftMaxMul: 7, sideRot: 1.0f, sideMinMul: 0, sideMaxMul: 2, yBias: 0.1f, yScale: 1.1f, covFadeBegin: 0.5f, covFadeEnd: 1.5f,
    colorAlphaMin: 40, colorAlphaMax: 70, waterAlphaMin: 30, waterAlphaMax: 50,
};

const FXPARAM_CraftSurfaceDust fxparam_craft_surface_dust_tie_interceptor = {
    pPrio: 0, pProtected: false, pAttached: true, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 50.0f, 1.0f}, lod: {{1000.0f, 3000.0f, 5000.0f}},
    poolSize: 96, releasePerSec: 250, maxHeightAbove: 10.0f, speedScaleObj: 0.9f, gravityY: -22.0f, lifetime: 0.1f, lifetimeMinMul: 2,
    lifetimeMaxMul: 4, size: 0.6f, sizeMinMul: 3, sizeMaxMul: 5, grow: -0.5f, growMinMul: 4, growMaxMul: 6, fade: 14.0f, fadeMinMul: 40,
    fadeMaxMul: 50, edgeScale: 1.4f, edgeMinLen1: 0.1f, edgeMinLen2: 0.1f, edgeMinLen4: 0.1f, upliftRot: 1.0f, upliftMinMul: 1,
    upliftMaxMul: 7, sideRot: 1.0f, sideMinMul: 0, sideMaxMul: 2, yBias: 0.0f, yScale: 0.8f, covFadeBegin: 0.5f, covFadeEnd: 1.5f,
    colorAlphaMin: 40, colorAlphaMax: 70, waterAlphaMin: 30, waterAlphaMax: 50,
};

const FXPARAM_CraftSurfaceDust fxparam_craft_surface_dust_tie_bomber = {
    pPrio: 0, pProtected: false, pAttached: true, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 50.0f, 1.0f}, lod: {{1000.0f, 3000.0f, 5000.0f}},
    poolSize: 96, releasePerSec: 250, maxHeightAbove: 10.0f, speedScaleObj: 0.9f, gravityY: -22.0f, lifetime: 0.1f, lifetimeMinMul: 2,
    lifetimeMaxMul: 4, size: 0.6f, sizeMinMul: 3, sizeMaxMul: 5, grow: -0.5f, growMinMul: 4, growMaxMul: 6, fade: 14.0f, fadeMinMul: 40,
    fadeMaxMul: 50, edgeScale: 1.4f, edgeMinLen1: 0.1f, edgeMinLen2: 0.1f, edgeMinLen4: 0.1f, upliftRot: 1.0f, upliftMinMul: 1,
    upliftMaxMul: 7, sideRot: 1.0f, sideMinMul: 0, sideMaxMul: 2, yBias: 0.1f, yScale: 1.0f, covFadeBegin: 0.5f, covFadeEnd: 1.5f,
    colorAlphaMin: 40, colorAlphaMax: 70, waterAlphaMin: 30, waterAlphaMax: 50,
};

const FXPARAM_CraftSurfaceDust fxparam_craft_surface_dust_tie_hunter = {
    pPrio: 0, pProtected: false, pAttached: true, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 50.0f, 1.0f}, lod: {{1000.0f, 3000.0f, 5000.0f}},
    poolSize: 96, releasePerSec: 250, maxHeightAbove: 10.0f, speedScaleObj: 0.9f, gravityY: -22.0f, lifetime: 0.1f, lifetimeMinMul: 2,
    lifetimeMaxMul: 4, size: 0.6f, sizeMinMul: 3, sizeMaxMul: 5, grow: -0.5f, growMinMul: 4, growMaxMul: 6, fade: 14.0f, fadeMinMul: 40,
    fadeMaxMul: 50, edgeScale: 1.4f, edgeMinLen1: 0.1f, edgeMinLen2: 0.1f, edgeMinLen4: 0.1f, upliftRot: 1.0f, upliftMinMul: 1,
    upliftMaxMul: 7, sideRot: 1.0f, sideMinMul: 0, sideMaxMul: 2, yBias: 0.1f, yScale: 1.1f, covFadeBegin: 0.5f, covFadeEnd: 1.5f,
    colorAlphaMin: 40, colorAlphaMax: 70, waterAlphaMin: 30, waterAlphaMax: 50,
};

const FXPARAM_CraftSurfaceDust fxparam_craft_surface_dust_t16 = {
    pPrio: 0, pProtected: false, pAttached: true, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 50.0f, 1.0f}, lod: {{1000.0f, 3000.0f, 5000.0f}},
    poolSize: 96, releasePerSec: 250, maxHeightAbove: 14.0f, speedScaleObj: 0.9f, gravityY: -18.0f, lifetime: 0.1f, lifetimeMinMul: 2,
    lifetimeMaxMul: 4, size: 0.8f, sizeMinMul: 3, sizeMaxMul: 5, grow: -0.5f, growMinMul: 4, growMaxMul: 6, fade: 14.0f, fadeMinMul: 40,
    fadeMaxMul: 50, edgeScale: 1.6f, edgeMinLen1: 0.1f, edgeMinLen2: 0.2f, edgeMinLen4: 0.4f, upliftRot: 1.0f, upliftMinMul: 3,
    upliftMaxMul: 7, sideRot: 1.0f, sideMinMul: 0, sideMaxMul: 2, yBias: 0.1f, yScale: 1.1f, covFadeBegin: 1.0f, covFadeEnd: 2.0f,
    colorAlphaMin: 40, colorAlphaMax: 70, waterAlphaMin: 30, waterAlphaMax: 50,
};

const FXPARAM_CraftSurfaceDust fxparam_craft_surface_dust_shuttle = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 50.0f, 1.0f}, lod: {{1000.0f, 3000.0f, 5000.0f}},
    poolSize: 96, releasePerSec: 250, maxHeightAbove: 12.0f, speedScaleObj: 0.9f, gravityY: -20.0f, lifetime: 0.1f, lifetimeMinMul: 2,
    lifetimeMaxMul: 4, size: 0.8f, sizeMinMul: 8, sizeMaxMul: 10, grow: -0.5f, growMinMul: 4, growMaxMul: 6, fade: 10.0f, fadeMinMul: 40,
    fadeMaxMul: 50, edgeScale: 1.6f, edgeMinLen1: 0.1f, edgeMinLen2: 0.2f, edgeMinLen4: 0.4f, upliftRot: 1.0f, upliftMinMul: 3,
    upliftMaxMul: 7, sideRot: 1.0f, sideMinMul: 0, sideMaxMul: 2, yBias: 0.1f, yScale: 1.1f, covFadeBegin: 0.5f, covFadeEnd: 1.5f,
    colorAlphaMin: 50, colorAlphaMax: 70, waterAlphaMin: 30, waterAlphaMax: 50,
};

const FXPARAM_CraftSurfaceDust fxparam_craft_surface_dust_slave1 = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 50.0f, 1.0f}, lod: {{1000.0f, 3000.0f, 5000.0f}},
    poolSize: 96, releasePerSec: 250, maxHeightAbove: 14.0f, speedScaleObj: 0.9f, gravityY: -18.0f, lifetime: 0.1f, lifetimeMinMul: 2,
    lifetimeMaxMul: 4, size: 0.8f, sizeMinMul: 3, sizeMaxMul: 5, grow: -0.5f, growMinMul: 4, growMaxMul: 6, fade: 14.0f, fadeMinMul: 40,
    fadeMaxMul: 50, edgeScale: 1.6f, edgeMinLen1: 0.1f, edgeMinLen2: 0.2f, edgeMinLen4: 0.4f, upliftRot: 1.0f, upliftMinMul: 3,
    upliftMaxMul: 7, sideRot: 1.0f, sideMinMul: 0, sideMaxMul: 2, yBias: 0.1f, yScale: 1.1f, covFadeBegin: 0.5f, covFadeEnd: 1.5f,
    colorAlphaMin: 40, colorAlphaMax: 70, waterAlphaMin: 30, waterAlphaMax: 50,
};

const FXPARAM_CraftSurfaceDust fxparam_craft_surface_dust_nsf = {
    pPrio: 0, pProtected: false, pAttached: true, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 50.0f, 1.0f}, lod: {{1000.0f, 3000.0f, 5000.0f}},
    poolSize: 96, releasePerSec: 250, maxHeightAbove: 10.0f, speedScaleObj: 0.9f, gravityY: -17.0f, lifetime: 0.1f, lifetimeMinMul: 2,
    lifetimeMaxMul: 4, size: 0.4f, sizeMinMul: 4, sizeMaxMul: 8, grow: -0.5f, growMinMul: 4, growMaxMul: 6, fade: 10.0f, fadeMinMul: 40,
    fadeMaxMul: 50, edgeScale: 1.2f, edgeMinLen1: 0.1f, edgeMinLen2: 0.2f, edgeMinLen4: 0.4f, upliftRot: 1.0f, upliftMinMul: 1,
    upliftMaxMul: 7, sideRot: 1.0f, sideMinMul: 0, sideMaxMul: 2, yBias: 0.1f, yScale: 1.1f, covFadeBegin: 1.0f, covFadeEnd: 2.5f,
    colorAlphaMin: 40, colorAlphaMax: 64, waterAlphaMin: 50, waterAlphaMax: 80,
};

const FXPARAM_CraftSurfaceDust fxparam_craft_surface_dust_jsf = {
    pPrio: 0, pProtected: false, pAttached: true, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 50.0f, 1.0f}, lod: {{1000.0f, 3000.0f, 5000.0f}},
    poolSize: 96, releasePerSec: 250, maxHeightAbove: 12.0f, speedScaleObj: 0.9f, gravityY: -17.0f, lifetime: 0.1f, lifetimeMinMul: 2,
    lifetimeMaxMul: 4, size: 0.4f, sizeMinMul: 3, sizeMaxMul: 6, grow: -0.5f, growMinMul: 4, growMaxMul: 6, fade: 10.0f, fadeMinMul: 40,
    fadeMaxMul: 50, edgeScale: 1.1f, edgeMinLen1: 0.1f, edgeMinLen2: 0.2f, edgeMinLen4: 0.4f, upliftRot: 1.0f, upliftMinMul: 1,
    upliftMaxMul: 7, sideRot: 1.0f, sideMinMul: 0, sideMaxMul: 2, yBias: 0.2f, yScale: 1.1f, covFadeBegin: 1.0f, covFadeEnd: 2.5f,
    colorAlphaMin: 40, colorAlphaMax: 62, waterAlphaMin: 50, waterAlphaMax: 80,
};

const FXPARAM_CraftSurfaceDust fxparam_craft_surface_dust_landspeeder = {
    pPrio: 0, pProtected: false, pAttached: true, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 50.0f, 1.0f}, lod: {{1000.0f, 3000.0f, 5000.0f}},
    poolSize: 96, releasePerSec: 250, maxHeightAbove: 4.0f, speedScaleObj: 0.8f, gravityY: -15.0f, lifetime: 0.1f, lifetimeMinMul: 2,
    lifetimeMaxMul: 4, size: 0.3f, sizeMinMul: 3, sizeMaxMul: 5, grow: -0.5f, growMinMul: 4, growMaxMul: 6, fade: 10.0f, fadeMinMul: 40,
    fadeMaxMul: 50, edgeScale: 1.1f, edgeMinLen1: 0.1f, edgeMinLen2: 0.2f, edgeMinLen4: 0.4f, upliftRot: 1.0f, upliftMinMul: 3,
    upliftMaxMul: 7, sideRot: 1.0f, sideMinMul: 4, sideMaxMul: 9, yBias: 0.5f, yScale: 0.8f, covFadeBegin: 1.5f, covFadeEnd: 3.0f,
    colorAlphaMin: 50, colorAlphaMax: 80, waterAlphaMin: 50, waterAlphaMax: 80,
};

const FXPARAM_CraftSurfaceDust fxparam_craft_surface_dust_speederbike = {
    pPrio: 0, pProtected: false, pAttached: true, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 50.0f, 1.0f}, lod: {{1000.0f, 3000.0f, 5000.0f}},
    poolSize: 96, releasePerSec: 250, maxHeightAbove: 8.0f, speedScaleObj: 0.9f, gravityY: -10.0f, lifetime: 0.1f, lifetimeMinMul: 2,
    lifetimeMaxMul: 4, size: 0.3f, sizeMinMul: 5, sizeMaxMul: 9, grow: -0.8f, growMinMul: 4, growMaxMul: 6, fade: 12.0f, fadeMinMul: 40,
    fadeMaxMul: 50, edgeScale: 1.2f, edgeMinLen1: 0.1f, edgeMinLen2: 0.1f, edgeMinLen4: 0.1f, upliftRot: 0.4f, upliftMinMul: 3,
    upliftMaxMul: 5, sideRot: 0.2f, sideMinMul: 4, sideMaxMul: 9, yBias: 0.1f, yScale: 1.0f, covFadeBegin: 1.2f, covFadeEnd: 2.4f,
    colorAlphaMin: 50, colorAlphaMax: 80, waterAlphaMin: 50, waterAlphaMax: 80,
};

const FXPARAM_CraftSurfaceDust fxparam_craft_surface_dust_swoopbike = {
    pPrio: 0, pProtected: false, pAttached: true, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 50.0f, 1.0f}, lod: {{1000.0f, 3000.0f, 5000.0f}},
    poolSize: 96, releasePerSec: 250, maxHeightAbove: 8.0f, speedScaleObj: 0.9f, gravityY: -10.0f, lifetime: 0.1f, lifetimeMinMul: 2,
    lifetimeMaxMul: 4, size: 0.3f, sizeMinMul: 5, sizeMaxMul: 9, grow: -0.8f, growMinMul: 4, growMaxMul: 6, fade: 12.0f, fadeMinMul: 40,
    fadeMaxMul: 50, edgeScale: 1.2f, edgeMinLen1: 0.1f, edgeMinLen2: 0.1f, edgeMinLen4: 0.1f, upliftRot: 0.4f, upliftMinMul: 3,
    upliftMaxMul: 5, sideRot: 0.2f, sideMinMul: 4, sideMaxMul: 9, yBias: 0.1f, yScale: 1.0f, covFadeBegin: 1.2f, covFadeEnd: 2.4f,
    colorAlphaMin: 50, colorAlphaMax: 80, waterAlphaMin: 50, waterAlphaMax: 80,
};

const FXPARAM_EXPLO_CLUSTER fxparam_craft_damaga_xplo_glow_flt = {
    pPrio: 0, pProtected: false, pAttached: true, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    useObjPos: false, useClsnP: true, useObjBSphere: false, usePropertyName: 0, minCount: 1, maxCount: 2, radius: 5.0f, radiusMinMul: 2,
    radiusMaxMul: 4, scatterShape: VEC3(1.0f, 1.0f, 1.0f), useUpperSphereHalfOnly: false, sizeRadRelative: false, size: 5.0f,
    sizeMinMul: 3, sizeMaxMul: 5, animSpeed: 8.75f, animSpeedMinMul: 4, animSpeedMaxMul: 6, rotate: 3.0f, rotateMinMul: 1, rotateMaxMul: 3,
    rndDelay: -3.0f, rndDelayMinMul: 1, rndDelayMaxMul: 1, firstAtCenter: true, firstExtraScale: 1.0f, firstFrameOffset: 3.0f,
    firstDisplace: VEC3(0.0f, 0.0f, 0.0f), createLight: true, createLightEvery: false, createDetail: false, createDetailEvery: false,
    createGlow: true, createGlowEvery: false, glowScale: 2.0f,
};

const FXPARAM_EXPLO_CLUSTER fxparam_craft_damaga_xplo_flt = {
    pPrio: 0, pProtected: false, pAttached: true, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    useObjPos: false, useClsnP: true, useObjBSphere: false, usePropertyName: 0, minCount: 1, maxCount: 2, radius: 5.0f, radiusMinMul: 2,
    radiusMaxMul: 4, scatterShape: VEC3(1.0f, 1.0f, 1.0f), useUpperSphereHalfOnly: false, sizeRadRelative: false, size: 5.0f,
    sizeMinMul: 3, sizeMaxMul: 5, animSpeed: 8.75f, animSpeedMinMul: 4, animSpeedMaxMul: 6, rotate: 3.0f, rotateMinMul: 1, rotateMaxMul: 3,
    rndDelay: -3.0f, rndDelayMinMul: 1, rndDelayMaxMul: 1, firstAtCenter: true, firstExtraScale: 1.0f, firstFrameOffset: 3.0f,
    firstDisplace: VEC3(0.0f, 0.0f, 0.0f), createLight: true, createLightEvery: false, createDetail: false, createDetailEvery: false,
    createGlow: false, createGlowEvery: false, glowScale: 10.0f,
};

const FXPARAM_FinalDebris fxparam_craft_damaga_debris_flt = {
    pPrio: 10, pProtected: false, pAttached: true, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f},
    sizeOfPool: 16, preRollSec: 0.0f, shapeDebris: false, numToEmitMin: 8, numToEmitMax: 8, releasePerSecMin: 0.0f, releasePerSecMax: 0.0f,
    emitRadiusMin: 5.0f, emitRadiusMax: 10.0f, emitHeightMin: 0.0f, emitHeightMax: 0.0f, emitOutwardOnly: true, particleVolumeInM3: 68.0f,
    sizeUpscaleMax: 1.0f, minOf1perVolume: true, subMatrixName: 0, size: 0.9f, sizeMinMul: 2, sizeMaxMul: 4, emitAngleMin: 5.0f,
    emitAngleMax: 45.0f, parentObjSpeedScale: 1.0f, speed: 5.0f, speedMinMul: 2, speedMaxMul: 4, lifeTimeMin: 2.0f, lifeTimeMax: 4.0f,
    spinBySpeedScale: 0.0f, spinDegPerSecMin: 300.0f, spinDegPerSecMax: 400.0f, gravity: 0.0f, verticalBoost: 0.0f,
    verticalBoostMinMul: 40, verticalBoostMaxMul: 80, speedDecayAfterTime: 100.0f, speedDecayUpToTime: 1.5f,
    speedDecayMinSpeedThreshold: 100.0f, speedDecayPerSecond: 400.0f, speedDecayGravAfterTime: 100.0f, speedDecayGravUpToTime: 1.5f,
    speedDecayGravMinSpeedThreshold: 100.0f, speedDecayGravPerSecond: 400.0f, fadeOutWhenLifeBelow: 0.5f,
    lightEmitterCollectRadius: 200.0f, Odds_MtlLrgRound: 7, Odds_MtlLrgTwist: 10, Odds_MtlSmlRound: 0, Odds_MtlSmlTwist: 0,
    Odds_StnSmlRound: 0, Odds_StnMedRound: 0, Odds_StnLrgRound: 0, collWith3do: false, bounceEvery: 0, minBounces: 1, maxBounces: 1,
    dieAfterBounce: true, bounceFrictionScale: 0.1f, bounceSpinDecay: 0.9f, triggerDefaultEvent: false, hitEventName: 0,
    createMarks: false, markType: 1, markScale: 1.0f, markColorA: {2, 1, 1, 251}, markColorB: {24, 34, 35, 255}, markDuration: 17.0f,
    enableTint: false, useHMapColorAtEmitPos: false, baseColor: {255, 255, 255, 255}, col_HUE_percentage: 0.01f,
    col_SAT_percentageMin: 0.1f, col_SAT_percentageMax: 0.1f, col_BRI_percentageMin: 0.05f, col_BRI_percentageMax: 0.05f,
    fireSmokeTrailPercentage: 0, fireSmokeParam: 0, fireTrailPercentage: 0, fireTrailParam: 0, smokeTrailPercentage: 0, smokeTrailParam: 0,
};

const FXPARAM_ElectricDischargeIon fxparam_electric_discharge_ion_flt = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 2.0f, 0.1f},
    emitterOffset: VEC3(0.0f, 2.0f, 0.0f), sizeOfPool: 32, numParticlesMin: 14, numParticlesMax: 20, releasePerSecMin: 60.0f,
    releasePerSecMax: 60.0f, fpsMin: 12.0f, fpsMax: 20.0f, sizeMin: 2.0f, sizeMax: 4.0f, sizeGrowMin: -1.5f, sizeGrowMax: -3.0f,
    emitRadiusMin: 2.0f, emitRadiusMax: 10.0f, rotSpeedMin: 40, rotSpeedMax: 180, alphaDecPerSecMin: 318, alphaDecPerSecMax: 318,
};

const FXPARAM_ElectricDischargeIon fxparam_electric_discharge_ion_gnd = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 2.0f, 0.1f},
    emitterOffset: VEC3(0.0f, 2.0f, 0.0f), sizeOfPool: 32, numParticlesMin: 14, numParticlesMax: 20, releasePerSecMin: 60.0f,
    releasePerSecMax: 60.0f, fpsMin: 12.0f, fpsMax: 20.0f, sizeMin: 2.0f, sizeMax: 4.0f, sizeGrowMin: -1.5f, sizeGrowMax: -3.0f,
    emitRadiusMin: 2.0f, emitRadiusMax: 10.0f, rotSpeedMin: 40, rotSpeedMax: 180, alphaDecPerSecMin: 318, alphaDecPerSecMax: 318,
};

FxPart vfx_electric_discharge_ion_flight_parts[] = {
    {FX_ELECTRIC_DISCHARGE_ION, &fxparam_electric_discharge_ion_flt},
    {FX_LIST_END},
};

FxBranch vfx_electric_discharge_ion_flight_branches[] = {{0, FX_ALWAYS, vfx_electric_discharge_ion_flight_parts}};
FxGroup vfx_electric_discharge_ion_flight_group = {0, 1, vfx_electric_discharge_ion_flight_branches};

FxPart vfx_electric_discharge_ion_ground_parts[] = {
    {FX_ELECTRIC_DISCHARGE_ION, &fxparam_electric_discharge_ion_gnd},
    {FX_LIST_END},
};

FxBranch vfx_electric_discharge_ion_ground_branches[] = {{0, FX_ALWAYS, vfx_electric_discharge_ion_ground_parts}};
FxGroup vfx_electric_discharge_ion_ground_group = {0, 1, vfx_electric_discharge_ion_ground_branches};

FxStep vfx_electric_discharge_ion_steps[] = {
    FX_START_IF(FX_IN_FLIGHT, vfx_electric_discharge_ion_flight_group, vfx_electric_discharge_ion_ground_group),
    FX_STOP,
    FX_END,
};

FxEvent vfx_electric_discharge_ion[] = {{"all", 0, true, {steps: vfx_electric_discharge_ion_steps}}};

const FXPARAM_ElectricDischargeIon fxparam_electric_discharge_ion_player_flt = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 2.0f, 0.1f},
    emitterOffset: VEC3(0.0f, -0.2f, 0.0f), sizeOfPool: 32, numParticlesMin: 10, numParticlesMax: 16, releasePerSecMin: 60.0f,
    releasePerSecMax: 60.0f, fpsMin: 12.0f, fpsMax: 20.0f, sizeMin: 0.4f, sizeMax: 0.9f, sizeGrowMin: -1.0f, sizeGrowMax: -2.0f,
    emitRadiusMin: 0.0f, emitRadiusMax: 0.5f, rotSpeedMin: 100, rotSpeedMax: 180, alphaDecPerSecMin: 318, alphaDecPerSecMax: 318,
};

const FXPARAM_ElectricDischargeIon fxparam_electric_discharge_ion_player_gnd = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 2.0f, 0.1f},
    emitterOffset: VEC3(0.0f, -0.2f, 0.0f), sizeOfPool: 32, numParticlesMin: 10, numParticlesMax: 16, releasePerSecMin: 60.0f,
    releasePerSecMax: 60.0f, fpsMin: 12.0f, fpsMax: 20.0f, sizeMin: 0.4f, sizeMax: 0.9f, sizeGrowMin: -1.0f, sizeGrowMax: -2.0f,
    emitRadiusMin: 0.0f, emitRadiusMax: 0.5f, rotSpeedMin: 100, rotSpeedMax: 180, alphaDecPerSecMin: 318, alphaDecPerSecMax: 318,
};

FxPart vfx_electric_discharge_ion_player_flight_parts[] = {
    {FX_ELECTRIC_DISCHARGE_ION, &fxparam_electric_discharge_ion_player_flt},
    {FX_LIST_END},
};

FxBranch vfx_electric_discharge_ion_player_flight_branches[] = {{0, FX_ALWAYS, vfx_electric_discharge_ion_player_flight_parts}};
FxGroup vfx_electric_discharge_ion_player_flight_group = {0, 1, vfx_electric_discharge_ion_player_flight_branches};

FxPart vfx_electric_discharge_ion_player_ground_parts[] = {
    {FX_ELECTRIC_DISCHARGE_ION, &fxparam_electric_discharge_ion_player_gnd},
    {FX_LIST_END},
};

FxBranch vfx_electric_discharge_ion_player_ground_branches[] = {{0, FX_ALWAYS, vfx_electric_discharge_ion_player_ground_parts}};
FxGroup vfx_electric_discharge_ion_player_ground_group = {0, 1, vfx_electric_discharge_ion_player_ground_branches};

FxStep vfx_electric_discharge_ion_player_steps[] = {
    FX_START_IF(FX_IN_FLIGHT, vfx_electric_discharge_ion_player_flight_group, vfx_electric_discharge_ion_player_ground_group),
    FX_STOP,
    FX_END,
};

FxEvent vfx_electric_discharge_ion_player[] = {{"all", 0, true, {steps: vfx_electric_discharge_ion_player_steps}}};

const FXPARAM_ConcussionHit fxparam_concussion_hit_flt = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 2.0f, 0.1f},
    emitterOffset: VEC3(0.0f, 2.0f, 0.0f), sizeOfPool: 64, numParticlesMin: 64, numParticlesMax: 64, releasePerSecMin: 150.0f,
    releasePerSecMax: 150.0f, fpsMin: 20.0f, fpsMax: 30.0f, sizeMin: 2.0f, sizeMax: 4.0f, sizeGrowMin: 0.0f, sizeGrowMax: 0.0f,
    emitRadiusMin: 2.0f, emitRadiusMax: 8.0f, emitCylinderHeight: 0.0f, rotSpeedMin: 180, rotSpeedMax: 360, initialAlphaMin: 160,
    initialAlphaMax: 200, alphaDecPerSecMin: 350, alphaDecPerSecMax: 400,
};

const FXPARAM_ConcussionHit fxparam_concussion_hit_gnd = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 2.0f, 0.1f},
    emitterOffset: VEC3(0.0f, 0.8f, 0.0f), sizeOfPool: 32, numParticlesMin: 24, numParticlesMax: 24, releasePerSecMin: 150.0f,
    releasePerSecMax: 150.0f, fpsMin: 20.0f, fpsMax: 30.0f, sizeMin: 0.5f, sizeMax: 1.0f, sizeGrowMin: 0.0f, sizeGrowMax: 0.0f,
    emitRadiusMin: 0.5f, emitRadiusMax: 2.0f, emitCylinderHeight: 0.0f, rotSpeedMin: 180, rotSpeedMax: 360, initialAlphaMin: 160,
    initialAlphaMax: 200, alphaDecPerSecMin: 350, alphaDecPerSecMax: 400,
};

FxPart vfx_concussion_hit_flight_parts[] = {
    {FX_CONCUSSION_HIT, &fxparam_concussion_hit_flt},
    {FX_LIST_END},
};

FxBranch vfx_concussion_hit_flight_branches[] = {{0, FX_ALWAYS, vfx_concussion_hit_flight_parts}};
FxGroup vfx_concussion_hit_flight_group = {0, 1, vfx_concussion_hit_flight_branches};

FxPart vfx_concussion_hit_ground_parts[] = {
    {FX_CONCUSSION_HIT, &fxparam_concussion_hit_gnd},
    {FX_LIST_END},
};

FxBranch vfx_concussion_hit_ground_branches[] = {{0, FX_ALWAYS, vfx_concussion_hit_ground_parts}};
FxGroup vfx_concussion_hit_ground_group = {0, 1, vfx_concussion_hit_ground_branches};

FxStep vfx_concussion_hit_steps[] = {
    FX_START_IF(FX_IN_FLIGHT, vfx_concussion_hit_flight_group, vfx_concussion_hit_ground_group),
    FX_STOP,
    FX_END,
};

FxEvent vfx_concussion_hit[] = {{"all", 0, true, {steps: vfx_concussion_hit_steps}}};

const FXPARAM_ConcussionHit fxparam_concussion_hit_player_flt = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 1.5f, 0.05f},
    emitterOffset: VEC3(0.0f, -0.2f, 0.0f), sizeOfPool: 32, numParticlesMin: 32, numParticlesMax: 32, releasePerSecMin: 200.0f,
    releasePerSecMax: 200.0f, fpsMin: 20.0f, fpsMax: 30.0f, sizeMin: 0.4f, sizeMax: 0.9f, sizeGrowMin: 0.0f, sizeGrowMax: 0.0f,
    emitRadiusMin: 0.5f, emitRadiusMax: 2.0f, emitCylinderHeight: 1.0f, rotSpeedMin: 180, rotSpeedMax: 360, initialAlphaMin: 160,
    initialAlphaMax: 200, alphaDecPerSecMin: 350, alphaDecPerSecMax: 400,
};

const FXPARAM_ConcussionHit fxparam_concussion_hit_player_gnd = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 1.5f, 0.05f},
    emitterOffset: VEC3(0.0f, -0.5f, 0.0f), sizeOfPool: 16, numParticlesMin: 16, numParticlesMax: 16, releasePerSecMin: 200.0f,
    releasePerSecMax: 200.0f, fpsMin: 20.0f, fpsMax: 30.0f, sizeMin: 0.5f, sizeMax: 1.0f, sizeGrowMin: 0.0f, sizeGrowMax: 0.0f,
    emitRadiusMin: 0.4f, emitRadiusMax: 1.8f, emitCylinderHeight: 0.8f, rotSpeedMin: 180, rotSpeedMax: 360, initialAlphaMin: 160,
    initialAlphaMax: 200, alphaDecPerSecMin: 350, alphaDecPerSecMax: 400,
};

FxPart vfx_concussion_hit_player_flight_parts[] = {
    {FX_CONCUSSION_HIT, &fxparam_concussion_hit_player_flt},
    {FX_LIST_END},
};

FxBranch vfx_concussion_hit_player_flight_branches[] = {{0, FX_ALWAYS, vfx_concussion_hit_player_flight_parts}};
FxGroup vfx_concussion_hit_player_flight_group = {0, 1, vfx_concussion_hit_player_flight_branches};

FxPart vfx_concussion_hit_player_ground_parts[] = {
    {FX_CONCUSSION_HIT, &fxparam_concussion_hit_player_gnd},
    {FX_LIST_END},
};

FxBranch vfx_concussion_hit_player_ground_branches[] = {{0, FX_ALWAYS, vfx_concussion_hit_player_ground_parts}};
FxGroup vfx_concussion_hit_player_ground_group = {0, 1, vfx_concussion_hit_player_ground_branches};

FxStep vfx_concussion_hit_player_steps[] = {
    FX_START_IF(FX_IN_FLIGHT, vfx_concussion_hit_player_flight_group, vfx_concussion_hit_player_ground_group),
    FX_STOP,
    FX_END,
};

FxEvent vfx_concussion_hit_player[] = {{"all", 0, true, {steps: vfx_concussion_hit_player_steps}}};

const FXPARAM_SurfacePointSplash fxparam_debris_hits_world_snow_gnd = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 2.0f, 1.0f}, lod: {{20.0f, 40.0f, 70.0f}},
    sizeOfPool: 256, emitDuration: 0.03f, preRoll: 0.0f, impactDirVsNormal: 0.0f, lifeTimeMin: 1.0f, lifeTimeMax: 2.0f,
    emitRadiusMin: 0.5f, emitRadiusMax: 1.0f, emitHeightMin: 0.0f, emitHeightMax: 0.5f, emitSpeedMin: 1.0f, emitSpeedMax: 2.0f,
    emitOutscale: 0.0f, emitOutscaleMinMul: 1, emitOutscaleMaxMul: 1, emitDirJitter: 80.0f, emitSpeedYBoostMin: 0.0f,
    emitSpeedYBoostMax: 0.0f, gravityY: 5.0f, gravityXZ: 0.0f, additiveBlending: true, useLandscapeColor: false, causeWaterRipples: 0,
    alphaMin: 50, alphaMax: 80, pointSizeMin: 6, pointSizeMax: 12, pointSizeCounterScale: 500.0f, col_HUE_percentage: 0.01f,
    col_SAT_percentage: 0.1f, col_BRI_percentage: 0.05f, baseColor: {255, 255, 255, 255}, alphaDecPerSec: 10.0f,
};

const FXPARAM_SurfacePointSplashScale fxparam_debris_hits_world_snow_scale_gnd = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    linkedDirtStruct: &fxparam_debris_hits_world_snow_gnd, poolScale: 0.0f, poolMin: 32, poolMax: 256, durationScale: 0.0f,
    durationMin: 0.0f, durationMax: 100.0f, radiusScale: 0.0f, radiusMin: 0.0f, radiusMax: 100.0f, heightScale: 0.0f, heightMin: 0.0f,
    heightMax: 100.0f, speedScale: 0.0f, speedMin: 0.0f, speedMax: 100.0f, speedboostScale: 0.0f, speedboostMin: 0.0f,
    speedboostMax: 100.0f, gravityScale: 0.0f, gravityMin: 0.0f, gravityMax: 100.0f, gravityScaleXZ: 0.0f, gravityMinXZ: 0.0f,
    gravityMaxXZ: 100.0f,
};

FxPart vfx_debris_hits_world_hoth_parts[] = {
    {FX_SURFACE_POINT_SPLASH_SCALE, &fxparam_debris_hits_world_snow_scale_gnd},
    {FX_LIST_END},
};

FxBranch vfx_debris_hits_world_hoth_branches[] = {{0, FX_ALWAYS, vfx_debris_hits_world_hoth_parts}};
FxGroup vfx_debris_hits_world_hoth_group = {0, 1, vfx_debris_hits_world_hoth_branches};
FxEvent vfx_debris_hits_world[] = {{"lvl_L_06_Hoth:00", 0, false, {group: &vfx_debris_hits_world_hoth_group}}};

const FXPARAM_L3DCustomSparks fxparam_world_hit_tile_building_sparks_atmo = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 15.0f, 0.0f), 20.0f, 1.0f}, lod: {{240.0f, 600.0f, 1000.0f}},
    inLocalCoords: 0, sizeOfPool: 64, preRoll: 0.0f, emitterLifeTime: 1.0f, minSparksPerBurst: 30, maxSparksPerBurst: 64,
    pauseAfterBurst: 5.0f, pauseMaxMultiplier: 20, releasePerSecMin: 1500.0f, releasePerSecMax: 1500.0f, emitRadiusMin: 0.0f,
    emitRadiusMax: 1.0f, emitHeightMin: 0.0f, emitHeightMax: 0.0f, emitAngleMin: 2.0f, emitAngleMax: 10.0f, emitSpeedMin: 12.0f,
    emitSpeedMax: 22.0f, lifetime: 0.2f, lifetimeMaxMultiplier: 8, gravity: 8.0f, length: 0.25f, lengthMaxMultiplier: 5,
    colors: {
        {{255, 250, 238, 140}, {255, 226, 141, 83}}, {{255, 163, 135, 133}, {234, 164, 66, 16}},
        {{255, 234, 11, 149}, {255, 255, 255, 97}},
    },
    fadeSpeedMin: 300.0f, fadeSpeedMax: 400.0f, glowColor1: {255, 242, 194, 156}, glowColor2: {255, 92, 64, 151}, glowIntensityMin: 200,
    glowIntensityMax: 255, glowSize: 0.0f, counterscaleDistance: 1000.0f, counterScaleMinSize: 18, counterScaleMaxSize: 64,
    frontPointScale: 1.0f,
};

const FXPARAM_EXPLO_AT_OBJ_CENTER fxparam_world_hit_tile_building_explo_atmo = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    atBSphereCenter: false, minCount: 0, maxCount: 0, minScatterRadiusScale: 0.0f, maxScatterRadiusScale: 0.0f, minDiameterScale: 12.0f,
    diameterRndAddScale: 0.0f, speedScale: 4.0f, speedScaleRndAdd: 0.1f, rotMinDPS: 12, rotMaxDPS: 20, startDelay: 0.0f, createLight: true,
    createDetail: false, createGlowSingle: true, createGlowEvery: false,
};

const FXPARAM_L3DCustomSparks fxparam_world_hit_tile_building_sparks_space = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 15.0f, 0.0f), 20.0f, 1.0f}, lod: {{240.0f, 600.0f, 1000.0f}},
    inLocalCoords: 0, sizeOfPool: 128, preRoll: 0.0f, emitterLifeTime: 1.0f, minSparksPerBurst: 64, maxSparksPerBurst: 128,
    pauseAfterBurst: 5.0f, pauseMaxMultiplier: 20, releasePerSecMin: 1500.0f, releasePerSecMax: 1500.0f, emitRadiusMin: 0.0f,
    emitRadiusMax: 1.0f, emitHeightMin: 0.0f, emitHeightMax: 0.0f, emitAngleMin: 2.0f, emitAngleMax: 10.0f, emitSpeedMin: 24.0f,
    emitSpeedMax: 40.0f, lifetime: 0.2f, lifetimeMaxMultiplier: 8, gravity: 0.0f, length: 0.4f, lengthMaxMultiplier: 5,
    colors: {
        {{255, 250, 238, 180}, {255, 226, 141, 100}}, {{255, 163, 135, 180}, {234, 164, 66, 100}},
        {{255, 234, 11, 180}, {255, 255, 255, 97}},
    },
    fadeSpeedMin: 420.0f, fadeSpeedMax: 500.0f, glowColor1: {255, 242, 194, 156}, glowColor2: {255, 92, 64, 151}, glowIntensityMin: 200,
    glowIntensityMax: 255, glowSize: 10.0f, counterscaleDistance: 1000.0f, counterScaleMinSize: 18, counterScaleMaxSize: 64,
    frontPointScale: 1.0f,
};

const FXPARAM_EXPLO_AT_OBJ_CENTER fxparam_world_hit_tile_building_explo_space = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    atBSphereCenter: false, minCount: 0, maxCount: 0, minScatterRadiusScale: 0.0f, maxScatterRadiusScale: 0.0f, minDiameterScale: 6.0f,
    diameterRndAddScale: 0.0f, speedScale: 4.0f, speedScaleRndAdd: 0.1f, rotMinDPS: 12, rotMaxDPS: 20, startDelay: 0.0f, createLight: true,
    createDetail: false, createGlowSingle: true, createGlowEvery: false,
};

const FXPARAM_WaterSplash fxparam_world_hit_laser_water_splash_flt = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f},
    startSizeMin: 5.0f, startSizeMax: 5.0f, endSizeMin: 8.0f, endSizeMax: 8.0f, startHeightMin: 10.0f, startHeightMax: 10.0f,
    endHeightMin: 20.0f, endHeightMax: 20.0f, timeMin: 0.6f, timeMax: 1.0f, timeIntoScale: 0.4f, timeAlphaFadeStart: 0.5f, tintIsRange: 0,
    tintA: {255, 255, 255, 70}, tintB: {255, 255, 255, 50}, dirAndSpeed: VEC3(0.0f, 0.0f, 0.0f),
};

const FXPARAM_WaterSmoke fxparam_world_hit_laser_water_smoke_flt = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 2.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 2.0f, 0.0f), 15.0f, 1.0f}, lod: {{500.0f, 800.0f, 1000.0f}},
    sizeOfPool: 8, numParticlesMin: 64, numParticlesMax: 64, releaseRate: 128.0f, preRoll: 0.08f, scatterRadiusMin: 2.0f,
    scatterRadiusMax: 6.0f, emitAngleMin: 0.0f, emitAngleMax: 40.0f, outwardOnly: 0, emitSpeedMin: 1.0f, emitSpeedMax: 1.0f, gravity: 0.0f,
    startSizeMin: 4.0f, startSizeMax: 4.0f, sizeGrowMin: 3.0f, sizeGrowMax: 3.0f, startFrameRnd: 4.0f, animSpeedMin: 0.75f,
    animSpeedMax: 0.75f, tintA: {255, 255, 255, 20}, tintB: {255, 255, 255, 10}, alphaFadeSpeedMin: 20.0f, alphaFadeSpeedMax: 60.0f,
    lightScatter: 1, additiveBlend: 0, covFadeBegin: 0.4f, covFadeEnd: 1.0f,
};

const FXPARAM_WaterParticles fxparam_world_hit_laser_water_particles_flt = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 15.0f, 0.0f), 20.0f, 1.0f}, lod: {{500.0f, 800.0f, 1000.0f}},
    sizeOfPool: 32, numParticlesMin: 8, numParticlesMax: 8, releaseRate: 32.0f, preRoll: 0.4f, scatterRadiusMin: 0.5f,
    scatterRadiusMax: 4.0f, emitAngleMin: 4.0f, emitAngleMax: 20.0f, outwardOnly: 1, speed: 0.5f, speedMinMul: 18, speedMaxMul: 26,
    verticalBoost: 2.0f, verticalBoostMinMul: 3, verticalBoostMaxMul: 9, gravity: 30.0f, size: 0.5f, sizeMinMul: 4, sizeMaxMul: 6,
    spinDegPerSecMin: 0.0f, spinDegPerSecMax: 20.0f, sizeGrow: 2.0f, sizeGrowMinMul: 2, sizeGrowMaxMul: 4, tintA: {240, 245, 255, 95},
    tintB: {255, 255, 255, 34}, alphaFadeSpeedMin: 100.0f, alphaFadeSpeedMax: 200.0f, covFadeBegin: 0.4f, covFadeEnd: 1.0f,
    lightScatter: 1, additiveBlend: 0, linkedSmokeParam: &fxparam_world_hit_laser_water_smoke_flt,
};

const FXPARAM_WaterSplash fxparam_world_hit_laser_water_splash_bike = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, -0.2f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f},
    startSizeMin: 1.0f, startSizeMax: 1.0f, endSizeMin: 3.0f, endSizeMax: 3.0f, startHeightMin: 2.0f, startHeightMax: 2.0f,
    endHeightMin: 10.0f, endHeightMax: 10.0f, timeMin: 0.6f, timeMax: 1.0f, timeIntoScale: 0.4f, timeAlphaFadeStart: 0.5f, tintIsRange: 0,
    tintA: {255, 255, 255, 70}, tintB: {255, 255, 255, 50}, dirAndSpeed: VEC3(0.0f, 0.0f, 0.0f),
};

const FXPARAM_WaterSmoke fxparam_world_hit_laser_water_smoke_bike = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.5f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 3.5f, 1.0f}, lod: {{80.0f, 110.0f, 150.0f}},
    sizeOfPool: 8, numParticlesMin: 64, numParticlesMax: 64, releaseRate: 128.0f, preRoll: 0.08f, scatterRadiusMin: 0.5f,
    scatterRadiusMax: 2.0f, emitAngleMin: 0.0f, emitAngleMax: 40.0f, outwardOnly: 0, emitSpeedMin: 0.0f, emitSpeedMax: 0.0f, gravity: 0.0f,
    startSizeMin: 1.0f, startSizeMax: 1.0f, sizeGrowMin: 0.5f, sizeGrowMax: 1.0f, startFrameRnd: 4.0f, animSpeedMin: 0.75f,
    animSpeedMax: 0.75f, tintA: {255, 255, 255, 36}, tintB: {255, 255, 255, 20}, alphaFadeSpeedMin: 20.0f, alphaFadeSpeedMax: 60.0f,
    lightScatter: 1, additiveBlend: 0, covFadeBegin: 0.4f, covFadeEnd: 1.0f,
};

const FXPARAM_WaterParticles fxparam_world_hit_laser_water_particles_bike = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 1.5f, 0.0f), 4.0f, 1.0f}, lod: {{80.0f, 110.0f, 150.0f}},
    sizeOfPool: 32, numParticlesMin: 8, numParticlesMax: 8, releaseRate: 32.0f, preRoll: 0.5f, scatterRadiusMin: 0.2f,
    scatterRadiusMax: 1.5f, emitAngleMin: 4.0f, emitAngleMax: 20.0f, outwardOnly: 1, speed: 0.2f, speedMinMul: 18, speedMaxMul: 26,
    verticalBoost: 0.4f, verticalBoostMinMul: 3, verticalBoostMaxMul: 9, gravity: 14.0f, size: 0.2f, sizeMinMul: 4, sizeMaxMul: 6,
    spinDegPerSecMin: 0.0f, spinDegPerSecMax: 30.0f, sizeGrow: 0.3f, sizeGrowMinMul: 2, sizeGrowMaxMul: 4, tintA: {240, 245, 255, 151},
    tintB: {255, 255, 255, 232}, alphaFadeSpeedMin: 100.0f, alphaFadeSpeedMax: 200.0f, covFadeBegin: 0.4f, covFadeEnd: 1.0f,
    lightScatter: 1, additiveBlend: 0, linkedSmokeParam: &fxparam_world_hit_laser_water_smoke_bike,
};

const FXPARAM_WaterSplash fxparam_world_hit_laser_water_splash_gnd = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f},
    startSizeMin: 0.7f, startSizeMax: 0.7f, endSizeMin: 1.8f, endSizeMax: 1.8f, startHeightMin: 1.0f, startHeightMax: 1.0f,
    endHeightMin: 6.0f, endHeightMax: 6.0f, timeMin: 0.6f, timeMax: 1.0f, timeIntoScale: 0.4f, timeAlphaFadeStart: 0.5f, tintIsRange: 0,
    tintA: {255, 255, 255, 70}, tintB: {255, 255, 255, 50}, dirAndSpeed: VEC3(0.0f, 0.0f, 0.0f),
};

const FXPARAM_WaterSmoke fxparam_world_hit_laser_water_smoke_gnd = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.5f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.2f, 0.0f), 1.7f, 1.0f}, lod: {{80.0f, 110.0f, 150.0f}},
    sizeOfPool: 6, numParticlesMin: 64, numParticlesMax: 64, releaseRate: 128.0f, preRoll: 0.08f, scatterRadiusMin: 0.1f,
    scatterRadiusMax: 0.8f, emitAngleMin: 0.0f, emitAngleMax: 40.0f, outwardOnly: 0, emitSpeedMin: 0.0f, emitSpeedMax: 0.0f, gravity: 0.0f,
    startSizeMin: 0.6f, startSizeMax: 0.6f, sizeGrowMin: 0.4f, sizeGrowMax: 0.8f, startFrameRnd: 4.0f, animSpeedMin: 0.75f,
    animSpeedMax: 0.75f, tintA: {255, 255, 255, 22}, tintB: {255, 255, 255, 10}, alphaFadeSpeedMin: 20.0f, alphaFadeSpeedMax: 60.0f,
    lightScatter: 1, additiveBlend: 0, covFadeBegin: 0.4f, covFadeEnd: 1.0f,
};

const FXPARAM_WaterParticles fxparam_world_hit_laser_water_particles_gnd = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 1.0f, 0.0f), 2.6f, 1.0f}, lod: {{80.0f, 110.0f, 150.0f}},
    sizeOfPool: 32, numParticlesMin: 6, numParticlesMax: 6, releaseRate: 32.0f, preRoll: 0.3f, scatterRadiusMin: 0.1f,
    scatterRadiusMax: 0.8f, emitAngleMin: 4.0f, emitAngleMax: 20.0f, outwardOnly: 1, speed: 0.12f, speedMinMul: 18, speedMaxMul: 26,
    verticalBoost: 0.3f, verticalBoostMinMul: 3, verticalBoostMaxMul: 9, gravity: 10.0f, size: 0.1f, sizeMinMul: 4, sizeMaxMul: 6,
    spinDegPerSecMin: 0.0f, spinDegPerSecMax: 30.0f, sizeGrow: 0.2f, sizeGrowMinMul: 2, sizeGrowMaxMul: 4, tintA: {240, 245, 255, 110},
    tintB: {255, 255, 255, 158}, alphaFadeSpeedMin: 80.0f, alphaFadeSpeedMax: 150.0f, covFadeBegin: 0.4f, covFadeEnd: 1.0f,
    lightScatter: 1, additiveBlend: 0, linkedSmokeParam: &fxparam_world_hit_laser_water_smoke_gnd,
};

const FXPARAM_SurfacePointSplash fxparam_world_hit_bomb_dirt_splash_ralltiir = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 20.0f, 0.0f), 85.0f, 1.0f}, lod: {{800.0f, 1600.0f, 3000.0f}},
    sizeOfPool: 2048, emitDuration: 0.0f, preRoll: 0.0f, impactDirVsNormal: 0.5f, lifeTimeMin: 4.0f, lifeTimeMax: 4.0f,
    emitRadiusMin: 3.0f, emitRadiusMax: 8.0f, emitHeightMin: 0.0f, emitHeightMax: 30.0f, emitSpeedMin: 30.0f, emitSpeedMax: 60.0f,
    emitOutscale: 0.0f, emitOutscaleMinMul: 1, emitOutscaleMaxMul: 1, emitDirJitter: 30.0f, emitSpeedYBoostMin: 10.0f,
    emitSpeedYBoostMax: 30.0f, gravityY: 60.0f, gravityXZ: 15.0f, additiveBlending: false, useLandscapeColor: true, causeWaterRipples: 0,
    alphaMin: 200, alphaMax: 200, pointSizeMin: 24, pointSizeMax: 36, pointSizeCounterScale: 500.0f, col_HUE_percentage: 0.01f,
    col_SAT_percentage: 0.1f, col_BRI_percentage: 0.05f, baseColor: {60, 60, 60, 20}, alphaDecPerSec: 40.0f,
};

const FXPARAM_SurfacePointSplash fxparam_world_hit_bomb_dirt_splash_flt = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 20.0f, 0.0f), 85.0f, 1.0f}, lod: {{800.0f, 1600.0f, 3000.0f}},
    sizeOfPool: 1024, emitDuration: 0.0f, preRoll: 0.0f, impactDirVsNormal: 0.5f, lifeTimeMin: 4.0f, lifeTimeMax: 4.0f,
    emitRadiusMin: 3.0f, emitRadiusMax: 8.0f, emitHeightMin: 0.0f, emitHeightMax: 30.0f, emitSpeedMin: 30.0f, emitSpeedMax: 60.0f,
    emitOutscale: 0.0f, emitOutscaleMinMul: 1, emitOutscaleMaxMul: 1, emitDirJitter: 60.0f, emitSpeedYBoostMin: 10.0f,
    emitSpeedYBoostMax: 30.0f, gravityY: 60.0f, gravityXZ: 15.0f, additiveBlending: false, useLandscapeColor: false, causeWaterRipples: 0,
    alphaMin: 100, alphaMax: 160, pointSizeMin: 20, pointSizeMax: 30, pointSizeCounterScale: 500.0f, col_HUE_percentage: 0.01f,
    col_SAT_percentage: 0.1f, col_BRI_percentage: 0.05f, baseColor: {60, 60, 60, 20}, alphaDecPerSec: 40.0f,
};

const FXPARAM_SurfacePointSplash fxparam_world_hit_bomb_dirt_splash_bike = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 20.0f, 0.0f), 85.0f, 1.0f}, lod: {{800.0f, 1600.0f, 3000.0f}},
    sizeOfPool: 768, emitDuration: 0.0f, preRoll: 0.0f, impactDirVsNormal: 0.5f, lifeTimeMin: 4.0f, lifeTimeMax: 4.0f, emitRadiusMin: 0.0f,
    emitRadiusMax: 5.0f, emitHeightMin: 0.0f, emitHeightMax: 18.0f, emitSpeedMin: 18.0f, emitSpeedMax: 45.0f, emitOutscale: 0.0f,
    emitOutscaleMinMul: 1, emitOutscaleMaxMul: 1, emitDirJitter: 60.0f, emitSpeedYBoostMin: 6.0f, emitSpeedYBoostMax: 20.0f,
    gravityY: 60.0f, gravityXZ: 15.0f, additiveBlending: false, useLandscapeColor: false, causeWaterRipples: 0, alphaMin: 100,
    alphaMax: 160, pointSizeMin: 20, pointSizeMax: 30, pointSizeCounterScale: 500.0f, col_HUE_percentage: 0.01f, col_SAT_percentage: 0.1f,
    col_BRI_percentage: 0.05f, baseColor: {60, 60, 60, 20}, alphaDecPerSec: 40.0f,
};

const FXPARAM_WaterSmoke fxparam_world_hit_bomb_water_smoke_flt = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 2.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 2.0f, 0.0f), 15.0f, 1.0f}, lod: {{500.0f, 800.0f, 1000.0f}},
    sizeOfPool: 8, numParticlesMin: 64, numParticlesMax: 64, releaseRate: 128.0f, preRoll: 0.08f, scatterRadiusMin: 2.0f,
    scatterRadiusMax: 6.0f, emitAngleMin: 0.0f, emitAngleMax: 40.0f, outwardOnly: 0, emitSpeedMin: 1.0f, emitSpeedMax: 1.0f, gravity: 0.0f,
    startSizeMin: 4.0f, startSizeMax: 4.0f, sizeGrowMin: 3.0f, sizeGrowMax: 3.0f, startFrameRnd: 4.0f, animSpeedMin: 0.75f,
    animSpeedMax: 0.75f, tintA: {255, 255, 255, 20}, tintB: {255, 255, 255, 10}, alphaFadeSpeedMin: 20.0f, alphaFadeSpeedMax: 60.0f,
    lightScatter: 1, additiveBlend: 0, covFadeBegin: 0.4f, covFadeEnd: 1.0f,
};

const FXPARAM_WaterParticles fxparam_world_hit_bomb_water_particles_flt = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 30.0f, 0.0f), 80.0f, 1.0f}, lod: {{1500.0f, 2000.0f, 5000.0f}},
    sizeOfPool: 48, numParticlesMin: 48, numParticlesMax: 48, releaseRate: 120.0f, preRoll: 0.6f, scatterRadiusMin: 1.0f,
    scatterRadiusMax: 12.0f, emitAngleMin: 1.0f, emitAngleMax: 6.0f, outwardOnly: 1, speed: 3.0f, speedMinMul: 22, speedMaxMul: 30,
    verticalBoost: 3.0f, verticalBoostMinMul: 6, verticalBoostMaxMul: 14, gravity: 70.0f, size: 2.0f, sizeMinMul: 4, sizeMaxMul: 8,
    spinDegPerSecMin: 2.0f, spinDegPerSecMax: 20.0f, sizeGrow: 4.0f, sizeGrowMinMul: 2, sizeGrowMaxMul: 4, tintA: {240, 245, 255, 223},
    tintB: {255, 255, 255, 146}, alphaFadeSpeedMin: 20.0f, alphaFadeSpeedMax: 40.0f, covFadeBegin: 0.8f, covFadeEnd: 1.1f, lightScatter: 1,
    additiveBlend: 1, linkedSmokeParam: 0,
};

const FXPARAM_WaterRipple fxparam_world_hit_bomb_water_ripples_flt = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.5f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f},
    numMin: 4, numMax: 7, delay: 0.01f, delayMinMul: 0, delayMaxMul: 20, displace: 1.0f, displaceMinMul: 2, displaceMaxMul: 12,
    startSizeMin: 2.0f, startSizeMax: 5.0f, endSizeMin: 8.0f, endSizeMax: 40.0f, startHeightMin: 0.1f, startHeightMax: 0.1f,
    endHeightMin: 0.1f, endHeightMax: 0.1f, timeMin: 2.0f, timeMax: 5.0f, timeAlphaFadeStart: 0.2f, tintIsRange: 1,
    tintA: {255, 255, 255, 106}, tintB: {235, 250, 255, 50},
};

const FXPARAM_WaterSplash fxparam_world_hit_bomb_water_splash_flt = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, -10.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f},
    startSizeMin: 10.0f, startSizeMax: 10.0f, endSizeMin: 40.0f, endSizeMax: 40.0f, startHeightMin: 80.0f, startHeightMax: 80.0f,
    endHeightMin: 250.0f, endHeightMax: 250.0f, timeMin: 3.0f, timeMax: 3.0f, timeIntoScale: 0.4f, timeAlphaFadeStart: 0.2f,
    tintIsRange: 0, tintA: {255, 255, 255, 150}, tintB: {255, 255, 255, 100}, dirAndSpeed: VEC3(0.0f, 0.0f, 0.0f),
};

const FXPARAM_SurfacePointSplash fxparam_world_hit_bomb_water_point_flt = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 40.0f, 0.0f), 100.0f, 1.0f}, lod: {{800.0f, 1600.0f, 3200.0f}},
    sizeOfPool: 1500, emitDuration: 0.01f, preRoll: 0.0f, impactDirVsNormal: 0.0f, lifeTimeMin: 4.0f, lifeTimeMax: 8.0f,
    emitRadiusMin: 4.0f, emitRadiusMax: 12.0f, emitHeightMin: 0.0f, emitHeightMax: 10.0f, emitSpeedMin: 20.0f, emitSpeedMax: 40.0f,
    emitOutscale: 0.1f, emitOutscaleMinMul: 0, emitOutscaleMaxMul: 20, emitDirJitter: 25.0f, emitSpeedYBoostMin: 0.0f,
    emitSpeedYBoostMax: 0.0f, gravityY: 60.0f, gravityXZ: 5.0f, additiveBlending: false, useLandscapeColor: false, causeWaterRipples: 0,
    alphaMin: 180, alphaMax: 230, pointSizeMin: 20, pointSizeMax: 30, pointSizeCounterScale: 1000.0f, col_HUE_percentage: 0.01f,
    col_SAT_percentage: 0.1f, col_BRI_percentage: 0.05f, baseColor: {244, 244, 255, 255}, alphaDecPerSec: 60.0f,
};

const FXPARAM_WaterSmoke fxparam_world_hit_bomb_water_smoke_bike = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 2.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 2.0f, 0.0f), 15.0f, 1.0f}, lod: {{500.0f, 800.0f, 1000.0f}},
    sizeOfPool: 8, numParticlesMin: 64, numParticlesMax: 64, releaseRate: 128.0f, preRoll: 0.08f, scatterRadiusMin: 2.0f,
    scatterRadiusMax: 6.0f, emitAngleMin: 0.0f, emitAngleMax: 40.0f, outwardOnly: 0, emitSpeedMin: 1.0f, emitSpeedMax: 1.0f, gravity: 0.0f,
    startSizeMin: 4.0f, startSizeMax: 4.0f, sizeGrowMin: 3.0f, sizeGrowMax: 3.0f, startFrameRnd: 4.0f, animSpeedMin: 0.75f,
    animSpeedMax: 0.75f, tintA: {255, 255, 255, 20}, tintB: {255, 255, 255, 10}, alphaFadeSpeedMin: 20.0f, alphaFadeSpeedMax: 60.0f,
    lightScatter: 1, additiveBlend: 0, covFadeBegin: 0.4f, covFadeEnd: 1.0f,
};

const FXPARAM_WaterParticles fxparam_world_hit_bomb_water_particles_bike = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 10.0f, 0.0f), 20.0f, 1.0f}, lod: {{300.0f, 460.0f, 700.0f}},
    sizeOfPool: 12, numParticlesMin: 12, numParticlesMax: 12, releaseRate: 60.0f, preRoll: 0.1f, scatterRadiusMin: 1.0f,
    scatterRadiusMax: 8.0f, emitAngleMin: 1.0f, emitAngleMax: 4.0f, outwardOnly: 0, speed: 1.95f, speedMinMul: 7, speedMaxMul: 16,
    verticalBoost: 2.0f, verticalBoostMinMul: 3, verticalBoostMaxMul: 8, gravity: 60.0f, size: 1.1f, sizeMinMul: 4, sizeMaxMul: 8,
    spinDegPerSecMin: 2.0f, spinDegPerSecMax: 20.0f, sizeGrow: 2.6f, sizeGrowMinMul: 2, sizeGrowMaxMul: 4, tintA: {240, 245, 255, 122},
    tintB: {255, 255, 255, 70}, alphaFadeSpeedMin: 20.0f, alphaFadeSpeedMax: 40.0f, covFadeBegin: 1.1f, covFadeEnd: 1.4f, lightScatter: 1,
    additiveBlend: 1, linkedSmokeParam: 0,
};

const FXPARAM_WaterRipple fxparam_world_hit_bomb_water_ripples_bike = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.5f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f},
    numMin: 3, numMax: 4, delay: 0.01f, delayMinMul: 0, delayMaxMul: 20, displace: 0.65f, displaceMinMul: 2, displaceMaxMul: 12,
    startSizeMin: 1.0f, startSizeMax: 2.4f, endSizeMin: 8.0f, endSizeMax: 26.0f, startHeightMin: 0.1f, startHeightMax: 0.1f,
    endHeightMin: 0.1f, endHeightMax: 0.1f, timeMin: 2.0f, timeMax: 5.0f, timeAlphaFadeStart: 0.2f, tintIsRange: 1,
    tintA: {255, 255, 255, 65}, tintB: {235, 250, 255, 34},
};

const FXPARAM_WaterSplash fxparam_world_hit_bomb_water_splash_bike = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, -10.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f},
    startSizeMin: 8.0f, startSizeMax: 10.0f, endSizeMin: 14.0f, endSizeMax: 16.0f, startHeightMin: 40.0f, startHeightMax: 40.0f,
    endHeightMin: 120.0f, endHeightMax: 120.0f, timeMin: 2.2f, timeMax: 2.4f, timeIntoScale: 0.4f, timeAlphaFadeStart: 0.2f,
    tintIsRange: 0, tintA: {255, 255, 255, 150}, tintB: {255, 255, 255, 100}, dirAndSpeed: VEC3(0.0f, 0.0f, 0.0f),
};

const FXPARAM_SurfacePointSplash fxparam_world_hit_bomb_water_point_bike = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 18.0f, 0.0f), 32.0f, 1.0f}, lod: {{300.0f, 460.0f, 700.0f}},
    sizeOfPool: 800, emitDuration: 0.01f, preRoll: 0.0f, impactDirVsNormal: 0.0f, lifeTimeMin: 4.0f, lifeTimeMax: 8.0f,
    emitRadiusMin: 2.0f, emitRadiusMax: 8.0f, emitHeightMin: 0.0f, emitHeightMax: 6.0f, emitSpeedMin: 13.0f, emitSpeedMax: 26.0f,
    emitOutscale: 0.065f, emitOutscaleMinMul: 0, emitOutscaleMaxMul: 20, emitDirJitter: 17.0f, emitSpeedYBoostMin: 0.0f,
    emitSpeedYBoostMax: 0.0f, gravityY: 60.0f, gravityXZ: 5.0f, additiveBlending: false, useLandscapeColor: false, causeWaterRipples: 0,
    alphaMin: 120, alphaMax: 170, pointSizeMin: 20, pointSizeMax: 30, pointSizeCounterScale: 1000.0f, col_HUE_percentage: 0.01f,
    col_SAT_percentage: 0.1f, col_BRI_percentage: 0.05f, baseColor: {244, 244, 255, 255}, alphaDecPerSec: 60.0f,
};

const FXPARAM_WaterSplash fxparam_player_char_water_splash = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f},
    startSizeMin: 0.1f, startSizeMax: 0.2f, endSizeMin: 0.7f, endSizeMax: 0.9f, startHeightMin: 0.5f, startHeightMax: 0.5f,
    endHeightMin: 3.0f, endHeightMax: 3.0f, timeMin: 0.75f, timeMax: 1.0f, timeIntoScale: 0.4f, timeAlphaFadeStart: 0.5f, tintIsRange: 0,
    tintA: {255, 255, 255, 70}, tintB: {255, 255, 255, 50}, dirAndSpeed: VEC3(0.0f, 0.0f, 0.0f),
};

const FXPARAM_WaterSmoke fxparam_player_char_water_psmoke = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 2.0f, 0.0f), 10.0f, 1.0f}, lod: {{800.0f, 1500.0f, 2200.0f}},
    sizeOfPool: 24, numParticlesMin: 64, numParticlesMax: 64, releaseRate: 128.0f, preRoll: 0.08f, scatterRadiusMin: 0.0f,
    scatterRadiusMax: 0.4f, emitAngleMin: 0.0f, emitAngleMax: 20.0f, outwardOnly: 0, emitSpeedMin: 0.1f, emitSpeedMax: 0.3f, gravity: 0.0f,
    startSizeMin: 0.2f, startSizeMax: 0.3f, sizeGrowMin: 0.2f, sizeGrowMax: 0.3f, startFrameRnd: 2.0f, animSpeedMin: 1.2f,
    animSpeedMax: 1.4f, tintA: {255, 255, 255, 20}, tintB: {255, 255, 255, 10}, alphaFadeSpeedMin: 16.0f, alphaFadeSpeedMax: 30.0f,
    lightScatter: 1, additiveBlend: 0, covFadeBegin: 0.4f, covFadeEnd: 1.0f,
};

const FXPARAM_WaterParticles fxparam_player_char_water_particles = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.2f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 10.0f, 0.0f), 24.0f, 1.0f}, lod: {{800.0f, 1500.0f, 2200.0f}},
    sizeOfPool: 32, numParticlesMin: 16, numParticlesMax: 16, releaseRate: 64.0f, preRoll: 0.2f, scatterRadiusMin: 0.0f,
    scatterRadiusMax: 0.5f, emitAngleMin: 2.0f, emitAngleMax: 12.0f, outwardOnly: 1, speed: 0.1f, speedMinMul: 8, speedMaxMul: 12,
    verticalBoost: 0.1f, verticalBoostMinMul: 3, verticalBoostMaxMul: 9, gravity: 6.0f, size: 0.07f, sizeMinMul: 2, sizeMaxMul: 5,
    spinDegPerSecMin: 30.0f, spinDegPerSecMax: 90.0f, sizeGrow: 0.05f, sizeGrowMinMul: 4, sizeGrowMaxMul: 8, tintA: {240, 245, 255, 40},
    tintB: {255, 255, 255, 20}, alphaFadeSpeedMin: 90.0f, alphaFadeSpeedMax: 120.0f, covFadeBegin: 0.4f, covFadeEnd: 1.0f, lightScatter: 1,
    additiveBlend: 0, linkedSmokeParam: &fxparam_player_char_water_psmoke,
};

const FXPARAM_WaterRipple fxparam_player_char_water_ripples = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.1f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f},
    numMin: 2, numMax: 5, delay: 0.02f, delayMinMul: 0, delayMaxMul: 3, displace: 0.1f, displaceMinMul: 3, displaceMaxMul: 6,
    startSizeMin: 0.05f, startSizeMax: 0.1f, endSizeMin: 0.3f, endSizeMax: 0.6f, startHeightMin: 0.01f, startHeightMax: 0.01f,
    endHeightMin: 0.01f, endHeightMax: 0.01f, timeMin: 1.6f, timeMax: 2.7f, timeAlphaFadeStart: 0.5f, tintIsRange: 0,
    tintA: {255, 255, 255, 30}, tintB: {255, 255, 255, 50},
};

FxPart vfx_player_fell_in_water_parts[] = {
    {FX_WATER_SPLASH, &fxparam_player_char_water_splash},
    {FX_WATER_PARTICLES, &fxparam_player_char_water_particles},
    {FX_WATER_RIPPLE, &fxparam_player_char_water_ripples},
    {FX_LIST_END},
};

FxBranch vfx_player_fell_in_water_branches[] = {{0, FX_ALWAYS, vfx_player_fell_in_water_parts}};
FxGroup vfx_player_fell_in_water_group = {0, 1, vfx_player_fell_in_water_branches};
FxEvent vfx_player_fell_in_water[] = {{"all", 0, false, {group: &vfx_player_fell_in_water_group}}};

const FXPARAM_SmokeMaverick fxparam_ralltiir_bomb_drag_dust = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    startsAtHit: false, diameter: 4.0f, diameterAdd: 2.0f, growth: 2.0f, aniSpd: 14.0f, aniSpdAdd: 4.0f, startFrm: 0.0f, delay: 0.0f,
    fadeOut: 50.0f, colors: {{32, 32, 32, 80}, {82, 82, 82, 120}}, parentObjSpeedScale: 1.0f, velocity: VEC3(0.0f, 2.0f, 0.0f),
    unk_58: VEC3(0.0f, 0.0f, 0.0f),
};

const FXPARAM_SmokeMaverick fxparam_ralltiir_bomb_drag_dust_white = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    startsAtHit: false, diameter: 4.0f, diameterAdd: 2.0f, growth: 2.0f, aniSpd: 14.0f, aniSpdAdd: 4.0f, startFrm: 0.0f, delay: 0.0f,
    fadeOut: 50.0f, colors: {{220, 220, 220, 180}, {255, 255, 255, 240}}, parentObjSpeedScale: 1.0f, velocity: VEC3(0.0f, 2.0f, 0.0f),
    unk_58: VEC3(0.0f, 0.0f, 0.0f),
};

FxPart vfx_ralltiir_bomb_drag_parts[] = {
    {FX_SMOKE_MAVERICK, &fxparam_ralltiir_bomb_drag_dust},
    {FX_LIST_END},
};

FxBranch vfx_ralltiir_bomb_drag_branches[] = {{0, FX_ALWAYS, vfx_ralltiir_bomb_drag_parts}};
FxGroup vfx_ralltiir_bomb_drag_group = {0, 1, vfx_ralltiir_bomb_drag_branches};

FxPart vfx_ralltiir_bomb_drag_hoth_parts[] = {
    {FX_SMOKE_MAVERICK, &fxparam_ralltiir_bomb_drag_dust_white},
    {FX_LIST_END},
};

FxBranch vfx_ralltiir_bomb_drag_hoth_branches[] = {{0, FX_ALWAYS, vfx_ralltiir_bomb_drag_hoth_parts}};
FxGroup vfx_ralltiir_bomb_drag_hoth_group = {0, 1, vfx_ralltiir_bomb_drag_hoth_branches};

FxEvent vfx_ralltiir_bomb_drag[] = {
    {"lvl_TAG_S_Hoth", 0, false, {group: &vfx_ralltiir_bomb_drag_hoth_group}},
    {"all", 0, false, {group: &vfx_ralltiir_bomb_drag_group}},
};

const FXPARAM_L3DCustomSparks fxparam_sparks_indoor_portal_hit = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 2.0f, 1.0f}, lod: {{50.0f, 100.0f, 200.0f}},
    inLocalCoords: 0, sizeOfPool: 16, preRoll: 0.1f, emitterLifeTime: 0.1f, minSparksPerBurst: 16, maxSparksPerBurst: 16,
    pauseAfterBurst: 10.0f, pauseMaxMultiplier: 20, releasePerSecMin: 60.0f, releasePerSecMax: 80.0f, emitRadiusMin: 0.1f,
    emitRadiusMax: 0.1f, emitHeightMin: 0.0f, emitHeightMax: 0.0f, emitAngleMin: 4.0f, emitAngleMax: 20.0f, emitSpeedMin: 0.5f,
    emitSpeedMax: 1.4f, lifetime: 0.1f, lifetimeMaxMultiplier: 8, gravity: 4.0f, length: 0.04f, lengthMaxMultiplier: 3,
    colors: {
        {{255, 244, 238, 200}, {222, 143, 18, 200}}, {{255, 183, 120, 200}, {255, 248, 118, 200}},
        {{255, 157, 128, 200}, {212, 237, 255, 200}},
    },
    fadeSpeedMin: 80.0f, fadeSpeedMax: 140.0f, glowColor1: {255, 142, 82, 200}, glowColor2: {255, 255, 255, 200}, glowIntensityMin: 200,
    glowIntensityMax: 200, glowSize: 1.0f, counterscaleDistance: 50.0f, counterScaleMinSize: 16, counterScaleMaxSize: 64,
    frontPointScale: 1.5f,
};

const FXPARAM_SmokeMaverick fxparam_smoke_indoor_portal_hit = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    startsAtHit: true, diameter: 0.1f, diameterAdd: 0.0f, growth: 0.2f, aniSpd: 20.0f, aniSpdAdd: 0.0f, startFrm: 0.0f, delay: 0.0f,
    fadeOut: 100.0f, colors: {{251, 251, 251, 194}, {243, 243, 243, 150}}, parentObjSpeedScale: 1.0f, velocity: VEC3(0.0f, 0.0f, 0.0f),
    unk_58: VEC3(0.0f, 0.0f, 0.0f),
};

FxPart vfx_indoor_portal_hit_parts[] = {
    {FX_L3D_CUSTOM_SPARKS, &fxparam_sparks_indoor_portal_hit},
    {FX_SMOKE_MAVERICK, &fxparam_smoke_indoor_portal_hit},
    {FX_LIST_END},
};

FxBranch vfx_indoor_portal_hit_branches[] = {{0, FX_ALWAYS, vfx_indoor_portal_hit_parts}};
FxGroup vfx_indoor_portal_hit_group = {0, 1, vfx_indoor_portal_hit_branches};
FxEvent vfx_indoor_portal_hit[] = {{"all", 0, false, {group: &vfx_indoor_portal_hit_group}}};

const FXPARAM_WaterfallSpray fxparam_waterfall_spray_flt = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f}, lod: {{8000.0f, 12000.0f, 15000.0f}},
    sizeOfPool: 384, preRollSec: 0.0f, minZ_extrude: 10.0f, maxZ_extrude: 20.0f, releasePerSecMin: 400.0f, releasePerSecMax: 400.0f,
    emitAngleMin: 0, emitAngleMax: 60, emitYOffset: 2.0f, emitYOffsetMinMul: 2, emitYOffsetMaxMul: 6, lifetime: 1.0f, lifetimeMinMul: 1,
    lifetimeMaxMul: 4, size: 15.0f, sizeMinMul: 4, sizeMaxMul: 8, grow: 0.5f, growMinMul: 1, growMaxMul: 4, speed: 10.0f, speedMinMul: 1,
    speedMaxMul: 4, verticalBoost: 10.0f, verticalBoostMinMul: 8, verticalBoostMaxMul: 12, gravity: 400.0f, gravityMinMul: 4,
    gravityMaxMul: 8, spinDegPerSecMin: 10.0f, spinDegPerSecMax: 30.0f, animSpeed: 5.0f, animSpeedMinMul: 3, animSpeedMaxMul: 5,
    startframe: 0.1f, startframeMinMul: 0, startframeMaxMul: 30, alphaFade: 5.0f, alphaFadeMinMul: 1, alphaFadeMaxMul: 4,
    fadeOutWhenLifeBelow: 0.0f, scattering: 1, baseColor: {230, 239, 255, 68}, col_HUE_percentage: 0.1f, col_SAT_percentageMin: 0.0f,
    col_SAT_percentageMax: 0.1f, col_BRI_percentageMin: 0.0f, col_BRI_percentageMax: 0.1f, coverageBegin: 2.0f, coverageEnd: 3.0f,
};

const FXPARAM_WaterfallSpray fxparam_waterfall_spray_gnd = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f}, lod: {{8000.0f, 12000.0f, 15000.0f}},
    sizeOfPool: 192, preRollSec: 0.0f, minZ_extrude: 10.0f, maxZ_extrude: 20.0f, releasePerSecMin: 200.0f, releasePerSecMax: 200.0f,
    emitAngleMin: 0, emitAngleMax: 60, emitYOffset: 2.0f, emitYOffsetMinMul: 2, emitYOffsetMaxMul: 6, lifetime: 1.0f, lifetimeMinMul: 1,
    lifetimeMaxMul: 4, size: 8.0f, sizeMinMul: 5, sizeMaxMul: 8, grow: 0.7f, growMinMul: 1, growMaxMul: 4, speed: 6.0f, speedMinMul: 1,
    speedMaxMul: 4, verticalBoost: 6.0f, verticalBoostMinMul: 8, verticalBoostMaxMul: 12, gravity: 300.0f, gravityMinMul: 4,
    gravityMaxMul: 8, spinDegPerSecMin: 10.0f, spinDegPerSecMax: 30.0f, animSpeed: 5.0f, animSpeedMinMul: 3, animSpeedMaxMul: 5,
    startframe: 0.1f, startframeMinMul: 0, startframeMaxMul: 30, alphaFade: 5.0f, alphaFadeMinMul: 1, alphaFadeMaxMul: 4,
    fadeOutWhenLifeBelow: 0.0f, scattering: 1, baseColor: {230, 239, 255, 68}, col_HUE_percentage: 0.1f, col_SAT_percentageMin: 0.0f,
    col_SAT_percentageMax: 0.1f, col_BRI_percentageMin: 0.0f, col_BRI_percentageMax: 0.1f, coverageBegin: 2.0f, coverageEnd: 3.0f,
};

const FXPARAM_WaterWake fxparam_water_wake = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f}, lod: {{1000.0f, 3000.0f, 5000.0f}},
    sizeOfPool: 96, useLocalOffset: 0, localOffset: VEC3(0.0f, 0.0f, 0.0f), alwaysUpright: 1, alwaysOnSurface: 1, surfaceOffset: 1.0f,
    maxUnderWaterDepth: 2.0f, maxAboveWater: 3.0f, loseIfAbove: 0, emitTime: 0.0f, emitTimeMinMul: 0, emitTimeMaxMul: 0,
    emitParticleMin: 0, emitParticleMax: 0, releasePerSecMin: 1.0f, releasePerSecMax: 1.0f, useSpeedRelease: 1, releaseSpeedMul: 0.75f,
    releaseClampMin: 5.0f, releaseClampMax: 30.0f, lifetime: 10.0f, lifetimeMinMul: 1, lifetimeMaxMul: 1, height: 0.5f, heightMinMul: 7,
    heightMaxMul: 12, useSpeedYScale: 0, yScaleSpeedMul: 0.0f, yScaleClampMin: 0.0f, yScaleClampMax: 0.0f, length: 1.0f, lengthMinMul: 10,
    lengthMaxMul: 10, useSpeedZScale: 0, zScaleSpeedMul: 0.0f, zScaleClampMin: 0.0f, zScaleClampMax: 0.0f, heightGrow: 0.2f,
    heightGrowMinMul: 50, heightGrowMaxMul: 80, lengthGrow: 0.0f, lengthGrowMinMul: 1, lengthGrowMaxMul: 1, frontLead: 0.3f,
    frontLeadMinMul: 1, frontLeadMaxMul: 1, xDisplace: 0.0f, xDisplaceMinMul: 1, xDisplaceMaxMul: 1, skew: 1.0f, skewMinMul: 5,
    skewMaxMul: 10, tiltStart: 0.0f, tiltStartMinMul: 0, tiltStartMaxMul: 0, tiltEnd: 90.0f, tiltEndMinMul: 1, tiltEndMaxMul: 1,
    tiltSpeed: 15.0f, tiltSpeedMinMul: 9, tiltSpeedMaxMul: 12, animSpeed: 20.0f, animSpeedMinMul: 1, animSpeedMaxMul: 1, alphaMin: 50,
    alphaMax: 80, alphaFade: 10.0f, alphaFadeMinMul: 8, alphaFadeMaxMul: 12, fadeOutWhenLifeBelow: 0.0f, additive: 0, scattering: 1,
    baseColor: {255, 255, 255, 255}, col_HUE_percentage: 0.0f, col_SAT_percentageMin: 0.0f, col_SAT_percentageMax: 0.0f,
    col_BRI_percentageMin: 0.0f, col_BRI_percentageMax: 0.0f,
};

const FXPARAM_WaterWake fxparam_craft_hit_water_wake = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f}, lod: {{1000.0f, 3000.0f, 5000.0f}},
    sizeOfPool: 128, useLocalOffset: 0, localOffset: VEC3(0.0f, 0.0f, 0.0f), alwaysUpright: 1, alwaysOnSurface: 1, surfaceOffset: 1.0f,
    maxUnderWaterDepth: 10.0f, maxAboveWater: 1.0f, loseIfAbove: 1, emitTime: 0.5f, emitTimeMinMul: 1, emitTimeMaxMul: 1,
    emitParticleMin: 0, emitParticleMax: 0, releasePerSecMin: 1.0f, releasePerSecMax: 1.0f, useSpeedRelease: 1, releaseSpeedMul: 2.0f,
    releaseClampMin: 10.0f, releaseClampMax: 30.0f, lifetime: 0.1f, lifetimeMinMul: 8, lifetimeMaxMul: 12, height: 0.5f, heightMinMul: 7,
    heightMaxMul: 12, useSpeedYScale: 0, yScaleSpeedMul: 0.0f, yScaleClampMin: 0.0f, yScaleClampMax: 0.0f, length: 1.0f, lengthMinMul: 40,
    lengthMaxMul: 40, useSpeedZScale: 0, zScaleSpeedMul: 0.0f, zScaleClampMin: 0.0f, zScaleClampMax: 0.0f, heightGrow: 0.2f,
    heightGrowMinMul: 50, heightGrowMaxMul: 80, lengthGrow: 0.0f, lengthGrowMinMul: 1, lengthGrowMaxMul: 1, frontLead: 0.0f,
    frontLeadMinMul: 1, frontLeadMaxMul: 1, xDisplace: 0.0f, xDisplaceMinMul: 1, xDisplaceMaxMul: 1, skew: 1.0f, skewMinMul: 0,
    skewMaxMul: 2, tiltStart: 1.0f, tiltStartMinMul: 80, tiltStartMaxMul: 90, tiltEnd: 90.0f, tiltEndMinMul: 1, tiltEndMaxMul: 1,
    tiltSpeed: 5.0f, tiltSpeedMinMul: 20, tiltSpeedMaxMul: 40, animSpeed: 20.0f, animSpeedMinMul: 1, animSpeedMaxMul: 1, alphaMin: 40,
    alphaMax: 60, alphaFade: 20.0f, alphaFadeMinMul: 8, alphaFadeMaxMul: 12, fadeOutWhenLifeBelow: 0.0f, additive: 0, scattering: 1,
    baseColor: {185, 185, 185, 255}, col_HUE_percentage: 0.0f, col_SAT_percentageMin: 0.0f, col_SAT_percentageMax: 0.0f,
    col_BRI_percentageMin: 0.0f, col_BRI_percentageMax: 0.0f,
};

const FXPARAM_WaterWake fxparam_dagobah_swamp_creature_tail_wake = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f}, lod: {{100.0f, 200.0f, 300.0f}},
    sizeOfPool: 32, useLocalOffset: 0, localOffset: VEC3(0.0f, 0.0f, 0.0f), alwaysUpright: 1, alwaysOnSurface: 1, surfaceOffset: 0.05f,
    maxUnderWaterDepth: 1.0f, maxAboveWater: 1.0f, loseIfAbove: 0, emitTime: 0.0f, emitTimeMinMul: 0, emitTimeMaxMul: 0,
    emitParticleMin: 0, emitParticleMax: 0, releasePerSecMin: 1.0f, releasePerSecMax: 1.0f, useSpeedRelease: 1, releaseSpeedMul: 0.5f,
    releaseClampMin: 5.0f, releaseClampMax: 10.0f, lifetime: 10.0f, lifetimeMinMul: 1, lifetimeMaxMul: 1, height: 0.1f, heightMinMul: 2,
    heightMaxMul: 5, useSpeedYScale: 0, yScaleSpeedMul: 0.0f, yScaleClampMin: 0.0f, yScaleClampMax: 0.0f, length: 0.5f, lengthMinMul: 4,
    lengthMaxMul: 10, useSpeedZScale: 0, zScaleSpeedMul: 0.0f, zScaleClampMin: 0.0f, zScaleClampMax: 0.0f, heightGrow: 0.12f,
    heightGrowMinMul: 5, heightGrowMaxMul: 9, lengthGrow: 0.05f, lengthGrowMinMul: 0, lengthGrowMaxMul: 10, frontLead: 0.0f,
    frontLeadMinMul: 1, frontLeadMaxMul: 1, xDisplace: 0.0f, xDisplaceMinMul: 1, xDisplaceMaxMul: 1, skew: 0.2f, skewMinMul: 6,
    skewMaxMul: 18, tiltStart: 1.0f, tiltStartMinMul: 70, tiltStartMaxMul: 85, tiltEnd: 90.0f, tiltEndMinMul: 1, tiltEndMaxMul: 1,
    tiltSpeed: 1.0f, tiltSpeedMinMul: 9, tiltSpeedMaxMul: 12, animSpeed: 20.0f, animSpeedMinMul: 1, animSpeedMaxMul: 1, alphaMin: 20,
    alphaMax: 40, alphaFade: 5.0f, alphaFadeMinMul: 8, alphaFadeMaxMul: 12, fadeOutWhenLifeBelow: 0.0f, additive: 0, scattering: 1,
    baseColor: {147, 152, 164, 255}, col_HUE_percentage: 0.1f, col_SAT_percentageMin: 0.0f, col_SAT_percentageMax: 0.1f,
    col_BRI_percentageMin: 0.0f, col_BRI_percentageMax: 0.1f,
};

const FXPARAM_TreeLeaf fxparam_tree_leaf = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    size: 0.1f, sizeMinMul: 2, sizeMaxMul: 6, sizeDistort: 0.05f, sizeDistortMinMul: 0, sizeDistortMaxMul: 4, lifeTime: 0.5f,
    lifeTimeMinMul: 4, lifeTimeMaxMul: 7, spinSpeed: 10.0f, spinSpeedMinMul: 60, spinSpeedMaxMul: 100, spinBySpeed: 1,
    spinBySpeedScale: 26.0f, spinDirByParent: 1, spinParentAngle: 5.0f, spinParentAngleMinMul: 0, spinParentAngleMaxMul: 12,
    scaleParentSpeed: 1, speed: 0.9f, speedMinMul: 1, speedMaxMul: 1, slide: 10.0f, slideMinMul: 1, slideMaxMul: 1, speedDecay: 6.0f,
    speedDecayMinMul: 1, speedDecayMaxMul: 1, speedMin: 2.0f, speedMinMinMul: 1, speedMinMaxMul: 1, speedDecayDot: 1,
    speedDecayDotScale: 1.0f, speedDecayDotScaleMinMul: 1, speedDecayDotScaleMaxMul: 1, dir: VEC3(0.0f, 0.0f, 1.0f), dirJitter: 1.0f,
    dirJitterMinMul: 0, dirJitterMaxMul: 10, dirXformByParent: 1, gravity: 20.0f, verticalBoost: 1.0f, verticalBoostMinMul: 10,
    verticalBoostMaxMul: 20, fadeOutWhenLifeBelow: 1.0f, baseColor: {255, 255, 255, 255}, alphaMin: 255, alphaMax: 255,
    col_HUE_percentage: 0.0f, col_SAT_percentageMin: 0.0f, col_SAT_percentageMax: 0.0f, col_BRI_percentageMin: 0.0f,
    col_BRI_percentageMax: 0.0f, alphaDecPerSecMin: 0, alphaDecPerSecMax: 0,
};

const FXPARAM_BreakingGlass fxparam_brk_glass_yavin_radar_screen = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 1.3f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f},
    sizeOfPool: 320, preRollSec: 0.0f, sizeOfEmitBox: VEC3(4.5f, 2.0f, 0.1f), xSteps: 16, ySteps: 16, size: 0.01f, sizeMinMul: 10,
    sizeMaxMul: 15, emitAngleMin: 5.0f, emitAngleMax: 100.0f, speed: 0.5f, speedMinMul: 2, speedMaxMul: 4, lifeTimeMin: 35.0f,
    lifeTimeMax: 60.0f, spinDegPerSecMin: 700.0f, spinDegPerSecMax: 900.0f, minBounces: 2, maxBounces: 7, bounceFrictionScaleMin: 0.2f,
    bounceFrictionScaleMax: 0.6f, bounceSpinDecay: 0.6f, gravity: 8.0f, impDirScale: 1.9f,
};

const FXPARAM_L3DCustomSparks fxparam_sparks_batte_droid = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 2.0f, 1.0f}, lod: {{50.0f, 100.0f, 200.0f}},
    inLocalCoords: 0, sizeOfPool: 32, preRoll: 0.1f, emitterLifeTime: 2.0f, minSparksPerBurst: 32, maxSparksPerBurst: 32,
    pauseAfterBurst: 10.0f, pauseMaxMultiplier: 1, releasePerSecMin: 140.0f, releasePerSecMax: 140.0f, emitRadiusMin: 0.1f,
    emitRadiusMax: 0.1f, emitHeightMin: 0.0f, emitHeightMax: 0.0f, emitAngleMin: 4.0f, emitAngleMax: 20.0f, emitSpeedMin: 0.5f,
    emitSpeedMax: 1.4f, lifetime: 0.1f, lifetimeMaxMultiplier: 12, gravity: 4.0f, length: 0.04f, lengthMaxMultiplier: 4,
    colors: {
        {{255, 244, 238, 200}, {222, 143, 18, 200}}, {{255, 183, 120, 200}, {255, 248, 118, 200}},
        {{255, 157, 128, 200}, {212, 237, 255, 200}},
    },
    fadeSpeedMin: 80.0f, fadeSpeedMax: 140.0f, glowColor1: {255, 142, 82, 200}, glowColor2: {255, 255, 255, 200}, glowIntensityMin: 100,
    glowIntensityMax: 130, glowSize: 0.3f, counterscaleDistance: 50.0f, counterScaleMinSize: 16, counterScaleMaxSize: 64,
    frontPointScale: 1.5f,
};

const FXPARAM_BattleDroid fxparam_battle_droid = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, -0.5f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f},
    sizeOfPool: 16, preRollSec: 0.0f, emitRadiusMin: 0.0f, emitRadiusMax: 0.5f, emitHeightMin: 0.0f, emitHeightMax: 1.0f,
    emitOutwardOnly: true, size: 1.0f, sizeMinMul: 1, sizeMaxMul: 1, emitAngleMin: 0.0f, emitAngleMax: 60.0f, parentObjSpeedScale: 0.8f,
    speed: 2.5f, speedMinMul: 1, speedMaxMul: 2, lifeTimeMin: 5.0f, lifeTimeMax: 10.0f, spinBySpeedScale: 0.0f, spinDegPerSecMin: 300.0f,
    spinDegPerSecMax: 700.0f, gravity: 10.0f, verticalBoost: 1.0f, verticalBoostMinMul: 1, verticalBoostMaxMul: 2,
    speedDecayAfterTime: 0.1f, speedDecayUpToTime: 1.5f, speedDecayMinSpeedThreshold: 100.0f, speedDecayPerSecond: 400.0f,
    speedDecayGravAfterTime: 0.2f, speedDecayGravUpToTime: 10.0f, speedDecayGravMinSpeedThreshold: 6.0f, speedDecayGravPerSecond: 900.0f,
    fadeOutWhenLifeBelow: 0.5f, lightEmitterCollectRadius: 200.0f, collWith3do: true, bounceEvery: 1, minBounces: 1, maxBounces: 10,
    dieAfterBounce: false, bounceFrictionScale: 0.4f, bounceSpinDecay: 0.9f, fireSmokeTrailPercentage: 0, fireSmokeParam: 0,
    fireTrailPercentage: 0, fireTrailParam: 0, smokeTrailPercentage: 0, smokeTrailParam: 0,
};

const FXPARAM_EXPLO_CLUSTER fxparam_battle_droid_xplo = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    useObjPos: false, useClsnP: false, useObjBSphere: true, usePropertyName: 0, minCount: 4, maxCount: 4, radius: 1.0f, radiusMinMul: 1,
    radiusMaxMul: 1, scatterShape: VEC3(0.1f, 1.0f, 0.1f), useUpperSphereHalfOnly: false, sizeRadRelative: false, size: 0.5f,
    sizeMinMul: 2, sizeMaxMul: 3, animSpeed: 8.75f, animSpeedMinMul: 5, animSpeedMaxMul: 6, rotate: 3.0f, rotateMinMul: 1, rotateMaxMul: 3,
    rndDelay: -3.0f, rndDelayMinMul: 1, rndDelayMaxMul: 1, firstAtCenter: true, firstExtraScale: 1.0f, firstFrameOffset: 3.0f,
    firstDisplace: VEC3(0.0f, 0.0f, 0.0f), createLight: true, createLightEvery: false, createDetail: false, createDetailEvery: false,
    createGlow: true, createGlowEvery: false, glowScale: 4.0f,
};

const FXPARAM_SmokeMaverick fxparam_battle_droid_smoke = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 1.0f, 0.0f), pLocName: 0,
    startsAtHit: false, diameter: 1.1f, diameterAdd: 0.0f, growth: 1.0f, aniSpd: 4.0f, aniSpdAdd: 0.0f, startFrm: 0.0f, delay: 0.0f,
    fadeOut: 80.0f, colors: {{22, 22, 22, 194}, {38, 38, 38, 165}}, parentObjSpeedScale: 0.0f, velocity: VEC3(0.0f, 0.5f, 0.0f),
    unk_58: VEC3(0.0f, 0.0f, 0.0f),
};

const FXPARAM_ScorchMark fxparam_battle_droid_mark = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    type: 0, stMode: false, gndScaleXmin: 1.0f, gndScaleXmax: 1.0f, gndScaleZmin: 1.0f, gndScaleZmax: 1.0f, gndRaiseY: 0.01f,
    gndMinAlpha: 80, gndMaxAlpha: 100, gndColor: {0, 0, 0, 255}, gndLifeTime: 5.0f, fltScaleXmin: 6.0f, fltScaleXmax: 6.0f,
    fltScaleZmin: 7.4f, fltScaleZmax: 7.4f, fltRaiseY: 0.5f, fltMinAlpha: 200, fltMaxAlpha: 200, fltColor: {0, 0, 0, 255},
    fltLifeTime: 30.0f, maxRndRotate: 180.0f,
};

FxPart vfx_battle_droid_kill_parts[] = {
    {FX_BATTLE_DROID, &fxparam_battle_droid},
    {FX_EXPLO_CLUSTER, &fxparam_battle_droid_xplo},
    {FX_SMOKE_MAVERICK, &fxparam_battle_droid_smoke},
    {FX_SCORCH_MARK, &fxparam_battle_droid_mark},
    {FX_LIST_END},
};

FxBranch vfx_battle_droid_kill_branches[] = {{0, FX_ALWAYS, vfx_battle_droid_kill_parts}};
FxGroup vfx_battle_droid_kill_group = {0, 1, vfx_battle_droid_kill_branches};
FxEvent vfx_battle_droid_kill[] = {{"all", 0, false, {group: &vfx_battle_droid_kill_group}}};

const FXPARAM_EXPLO_AT_CLSN_P fxusrprm_generic_hit_explosion_gnd = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f},
    diameter: 1.0f, diameterRndAdd: 0.0f, speedScale: 8.0f, speedScaleRndAdd: 0.0f, rotMinDPS: 12, rotMaxDPS: 20, startDelay: 0.0f,
    createLight: false, createDetail: true, createGlowSingle: true,
};

const FXPARAM_EXPLO_AT_CLSN_P fxusrprm_generic_hit_explosion_flt = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f},
    diameter: 1.0f, diameterRndAdd: 0.0f, speedScale: 8.0f, speedScaleRndAdd: 0.0f, rotMinDPS: 12, rotMaxDPS: 20, startDelay: 0.0f,
    createLight: true, createDetail: true, createGlowSingle: true,
};

FxPart vfx_default_hit_ground_parts_2[] = {
    {FX_GENERIC_SPARKS, &fxparam_generic_sparks_gnd},
    {FX_EXPLO_AT_CLSN_P, &fxusrprm_generic_hit_explosion_gnd},
    {FX_LIST_END},
};

FxBranch vfx_default_hit_ground_branches_2[] = {{0, FX_ALWAYS, vfx_default_hit_ground_parts_2}};
FxGroup vfx_default_hit_ground_group_2 = {0, 1, vfx_default_hit_ground_branches_2};

FxPart vfx_default_hit_flight_parts_2[] = {
    {FX_GENERIC_SPARKS, &fxparam_generic_sparks_flt},
    {FX_EXPLO_AT_CLSN_P, &fxusrprm_generic_hit_explosion_flt},
    {FX_LIST_END},
};

FxBranch vfx_default_hit_flight_branches_2[] = {{0, FX_ALWAYS, vfx_default_hit_flight_parts_2}};
FxGroup vfx_default_hit_flight_group_2 = {0, 1, vfx_default_hit_flight_branches_2};

FxPart vfx_default_hit_ground_parts[] = {
    {FX_INDOOR_PORTAL_HIT},
    {FX_LIST_END},
};

FxBranch vfx_default_hit_ground_branches[] = {{0, FX_ALWAYS, vfx_default_hit_ground_parts}};
FxGroup vfx_default_hit_ground_group = {0, 1, vfx_default_hit_ground_branches};

FxPart vfx_default_hit_flight_parts[] = {
    {FX_INDOOR_PORTAL_HIT},
    {FX_LIST_END},
};

FxBranch vfx_default_hit_flight_branches[] = {{0, FX_ALWAYS, vfx_default_hit_flight_parts}};
FxGroup vfx_default_hit_flight_group = {0, 1, vfx_default_hit_flight_branches};

FxStep vfx_default_hit_steps[] = {
    FX_GOTO_IF(FX_IN_FLIGHT, 4), // 0
    FX_GOTO_IF(FX_AFTER_CLOSE_HIT, 3), // 1
    FX_START_IF(FX_ON_GROUND, vfx_default_hit_ground_group, vfx_default_hit_flight_group), // 2
    FX_STOP, // 3
    FX_START_IF(FX_ON_GROUND, vfx_default_hit_ground_group_2, vfx_default_hit_flight_group_2), // 4
    FX_END, // 5
};

// VFX_mawguntowerHit, VFX_hothcrateHit, VFX_hothcannonHit, VFX_hothturretHit, VFX_hothobservationHit, VFX_yavinlightHit,
// VFX_bespingascontainerHit, VFX_bespinturbolaserHit, VFX_academybuildingHit, VFX_academyaabuildingturretHit, VFX_academyRadarHit,
// VFX_ralltiirbridgeHit, VFX_defaultHit, VFX_bespinbridgeHit, VFX_academyplatformHit, VFX_academyshuttleplatformHit, VFX_ds2turretHit,
// VFX_dsturretHit, VFX_sdioncannonHit, VFX_spacedebrisHit, VFX_droidHit, VFX_doorHit, VFX_liftplatformHit, VFX_treeHit,
// VFX_academysearchlightHit, VFX_rollingLogHit, VFX_catapultHit, VFX_smashingLogHit, VFX_imperialDroneHit, VFX_imperialsubmarineHit,
// VFX_techupgradeHit, VFX_hothioncannonHit, VFX_radarscreenHit, VFX_dsdeflectorHit, VFX_dsexhaustHit, VFX_mawbaseHit, VFX_mawtrainHit,
// VFX_mawgunsphereHit, VFX_academyradiotowerHit, VFX_bespinbaloonHit, VFX_bespinballoonengineHit, VFX_bespingasplatformHit,
// VFX_bespinpowergeneratorHit, VFX_ds2coreHit
FxEvent vfx_default_hit[] = {{"all", 0, true, {steps: vfx_default_hit_steps}}};

static const float big_sender_radius = 3.0f;

FxStep vfx_world_hit_steps[] = {
    FX_GOTO_IF(FX_IN_FLIGHT, 10), // 0
    FX_GOTO_IF(FX_AFTER_CLOSE_HIT, 4), // 1
    FX_GOTO_UNLESS(FX_AFTER_ROOM_HIT, 5), // 2
    FX_START_IF(FX_ON_GROUND, vfx_default_hit_ground_group, vfx_default_hit_flight_group), // 3
    FX_STOP, // 4
    FX_GOTO_IF_BIGGER(FX_SIZE_OF_SENDER, big_sender_radius, 8), // 5
    FX_START_IF(FX_ON_GROUND, vfx_world_hit_ground_group, vfx_world_hit_flight_group), // 6
    FX_STOP, // 7
    FX_START_IF(FX_ON_GROUND, vfx_world_hit_ground_group_2, vfx_world_hit_flight_group_2), // 8
    FX_STOP, // 9
    FX_START_IF(FX_ON_GROUND, vfx_world_hit_ground_group_2, vfx_world_hit_flight_group_2), // 10
    FX_END, // 11
};

FxEvent vfx_world_hit[] = {{"all", 0, true, {steps: vfx_world_hit_steps}}};

const FXPARAM_GenericSparks fxparam_sparks_indoor_portal_smoke_explosion = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 1.5f, 0.0f), 2.0f, 1.0f}, lod: {{8.0f, 16.0f, 50.0f}},
    sizeOfPool: 64, spreadAngle: 0.0f, duration: 0.2f, density: 2.0f, openAngle: 30.0f, lifeTime: 0.5f, speed: 4.0f, gravity: -10.0f,
    colorSpeedMin: 0.8f, colorSpeedMax: 4.0f, alphaSpeedMin: 60.0f, alphaSpeedMax: 120.0f, lengthMin: 5.0f, lengthMax: 12.0f,
    glowSize: 0.5f, glowTime: 0.4f, glowSizeSpeed: 60.0f, glowAlphaSpeed: 400.0f, colorPaletteIndex: 1, lineWidthMin: 2.0f,
    lineWidthMax: 6.0f, relativePointSize: 0.8f,
};

FxPart vfx_sparks_indoor_portal_smoke_explosion_parts[] = {
    {FX_GENERIC_SPARKS, &fxparam_sparks_indoor_portal_smoke_explosion},
    {FX_LIST_END},
};

FxBranch vfx_sparks_indoor_portal_smoke_explosion_branches[] = {{0, FX_ALWAYS, vfx_sparks_indoor_portal_smoke_explosion_parts}};
FxGroup vfx_sparks_indoor_portal_smoke_explosion_group = {0, 1, vfx_sparks_indoor_portal_smoke_explosion_branches};
FxEvent vfx_sparks_indoor_portal_smoke_explosion[] = {{"all", 0, false, {group: &vfx_sparks_indoor_portal_smoke_explosion_group}}};

const FXPARAM_GenericSparks fxparam_sparks_planetary_flight_hit = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 50.0f, 1.0f}, lod: {{1000.0f, 1000.0f, 1000.0f}},
    sizeOfPool: 192, spreadAngle: 0.0f, duration: 0.1f, density: 10.0f, openAngle: 25.0f, lifeTime: 0.3f, speed: 40.0f, gravity: -20.0f,
    colorSpeedMin: 0.2f, colorSpeedMax: 0.3f, alphaSpeedMin: 400.0f, alphaSpeedMax: 500.0f, lengthMin: 3.0f, lengthMax: 5.0f,
    glowSize: 0.0f, glowTime: 0.5f, glowSizeSpeed: 40.0f, glowAlphaSpeed: 700.0f, colorPaletteIndex: -1, lineWidthMin: 0.0f,
    lineWidthMax: 42.5f, relativePointSize: 2.0f,
};

FxPart vfx_sparks_planetary_flight_hit_parts[] = {
    {FX_GENERIC_SPARKS, &fxparam_sparks_planetary_flight_hit},
    {FX_LIST_END},
};

FxBranch vfx_sparks_planetary_flight_hit_branches[] = {{0, FX_ALWAYS, vfx_sparks_planetary_flight_hit_parts}};
FxGroup vfx_sparks_planetary_flight_hit_group = {0, 1, vfx_sparks_planetary_flight_hit_branches};
FxEvent vfx_sparks_planetary_flight_hit[] = {{"all", 0, false, {group: &vfx_sparks_planetary_flight_hit_group}}};

const FXPARAM_GenericSparks fxusrprm_csrt_spark_explosion_event_handler = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 50.0f, 1.0f}, lod: {{1000.0f, 1000.0f, 1000.0f}},
    sizeOfPool: 192, spreadAngle: 0.0f, duration: 0.2f, density: 80.0f, openAngle: 220.0f, lifeTime: 0.9f, speed: 5.5f, gravity: -20.0f,
    colorSpeedMin: 0.2f, colorSpeedMax: 0.3f, alphaSpeedMin: 400.0f, alphaSpeedMax: 500.0f, lengthMin: 3.0f, lengthMax: 5.0f,
    glowSize: 0.0f, glowTime: 0.5f, glowSizeSpeed: 40.0f, glowAlphaSpeed: 700.0f, colorPaletteIndex: -1, lineWidthMin: 0.0f,
    lineWidthMax: 42.5f, relativePointSize: 2.0f,
};

FxPart vfx_csrt_spark_explosion_event_handler_parts[] = {
    {FX_GENERIC_SPARKS, &fxusrprm_csrt_spark_explosion_event_handler},
    {FX_LIST_END},
};

FxBranch vfx_csrt_spark_explosion_event_handler_branches[] = {{0, FX_ALWAYS, vfx_csrt_spark_explosion_event_handler_parts}};
FxGroup vfx_csrt_spark_explosion_event_handler_group = {0, 1, vfx_csrt_spark_explosion_event_handler_branches};
FxEvent vfx_csrt_spark_explosion_event_handler[] = {{"all", 0, false, {group: &vfx_csrt_spark_explosion_event_handler_group}}};

const FXPARAM_Smoke fxparam_ralltiir_laser_smoke = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 30.0f, 0.0f), 40.0f, 1.0f}, lod: {{1000.0f, 1600.0f, 3000.0f}},
    startsAtHit: true, isUpright: 0, blend: true, additiveBlend: 0, sizeOfPool: 32, numParticles: 30, preRollSec: 0.5f, emitRadiusMin: 2.0f,
    emitRadiusMax: 6.0f, emitAngleMin: 1.0f, emitAngleMax: 5.0f, releasePerSec: 40.0f, releasePerSecVariation: 0.1f, releaseDecrease: 0.0f,
    releaseDecreaseVariation: 0.0f, lifeTime: 0.1f, lifeTimeVariation: 0.2f, size: 16.0f, sizeVariation: 0.0f, sizeScale: 1.0f, sizeScaleGrow: 0.0f,
    endSize: 24.0f, endSizeVariation: 0.0f, sizeSquish: 0.8f, unk_9c: 1.2f, speed: 20.0f, speedVariation: 0.0f, riseMin: 40.0f, riseMax: 40.0f,
    frameSpeed: 10.0f,
    frameSpeedVariation: 0.2f, rotMinDPS: 12, rotMaxDPS: 20, alphaDecrease: 120.0f, stopsLoopingEarly: 1, colors: {{0, 0, 0, 200}, {38, 38, 38, 200}}, withHeat: 0,
    useOffset: false, attachOffset: VEC3(0.0f, 0.0f, 0.0f), attachPartName: 0, attachToObject: false, stopsWithoutOwner: 0,
};

const FXPARAM_ShapeDebris fxg_d_small_01_flt = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 600.0f, 1.0f},
    sizeOfPool: 16, usesSmallModels: 0, particleVolumeInM3: 1.0f, sizeUpscaleMax: 1.0f, minOf1perVolume: 1, size: 0.5f, sizeMinMul: 4, sizeMaxMul: 12, verticalBoostMin: 20.0f,
    verticalBoostMax: 40.0f, gravity: 140.0f, parentObjSpeedScale: 0.8f, speedMin: 150.0f, speedMax: 300.0f, lifeTimeMin: 1.0f, lifeTimeRndAdd: 5.0f,
    spinBySpeed: 1, spinDegPerSecMin: 300.0f, spinDegPerSecMax: 700.0f, unk_7c: 0, fireSmokeTrailPercentage: 0, fireSmokeParam: 0,
    fireTrailPercentage: 0, fireTrailParam: 0, smokeTrailPercentage: 0, smokeTrailParam: 0, fadeOutWhenLifeBelow: 0.5f,
    lightEmitterCollectRadius: 200.0f, speedDecayAfterTime: 0.1f, speedDecayUpToTime: 1.5f, speedDecayMinSpeedThreshold: 100.0f,
    speedDecayPerSecond: 400.0f, speedDecayGravAfterTime: 0.1f, speedDecayGravUpToTime: 1.5f, speedDecayGravMinSpeedThreshold: 100.0f,
    speedDecayGravPerSecond: 400.0f, collWith3do: true, bounceEvery: 5, minBounces: 1, maxBounces: 1, bounceFrictionScale: 0.4f,
    bounceSpinDecay: 0.9f, createMarks: false, markType: false, markScale: 0.5f, markColors: {{160, 0, 0, 200}, {200, 0, 0, 200}}, markDuration: 2.0f,
};

const FXPARAM_ShapeDebris fxg_d_small_02_flt = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 600.0f, 1.0f},
    sizeOfPool: 16, usesSmallModels: 0, particleVolumeInM3: 1.0f, sizeUpscaleMax: 1.0f, minOf1perVolume: 1, size: 0.5f, sizeMinMul: 4, sizeMaxMul: 12, verticalBoostMin: 40.0f,
    verticalBoostMax: 60.0f, gravity: 240.0f, parentObjSpeedScale: 0.8f, speedMin: 50.0f, speedMax: 50.0f, lifeTimeMin: 1.0f, lifeTimeRndAdd: 5.0f,
    spinBySpeed: 0, spinDegPerSecMin: 400.0f, spinDegPerSecMax: 500.0f, unk_7c: 0, fireSmokeTrailPercentage: 0, fireSmokeParam: 0,
    fireTrailPercentage: 0, fireTrailParam: 0, smokeTrailPercentage: 0, smokeTrailParam: 0, fadeOutWhenLifeBelow: 0.5f,
    lightEmitterCollectRadius: 200.0f, speedDecayAfterTime: 0.1f, speedDecayUpToTime: 1.5f, speedDecayMinSpeedThreshold: 150.0f,
    speedDecayPerSecond: 400.0f, speedDecayGravAfterTime: 0.1f, speedDecayGravUpToTime: 1.5f, speedDecayGravMinSpeedThreshold: 150.0f,
    speedDecayGravPerSecond: 150.0f, collWith3do: false, bounceEvery: 1, minBounces: 3, maxBounces: 7, bounceFrictionScale: 0.4f,
    bounceSpinDecay: 0.9f, createMarks: false, markType: false, markScale: 0.5f, markColors: {{160, 0, 0, 200}, {200, 0, 0, 200}}, markDuration: 2.0f,
};

const FXPARAM_FireBurst fxg_fb_small_flt_01 = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 50.0f, 1.0f}, lod: {{2000.0f, 4000.0f, 6000.0f}},
    sizeOfPool: 32, numParticlesMin: 32, numParticlesMax: 96, releasePerSecMin: 80.0f, releasePerSecMax: 80.0f, emitSpeedMin: 0.0f,
    emitSpeedMax: 0.0f, animTimeScaleMin: 3.0f, animTimeScaleMax: 4.0f, emitSizeMin: 3.0f, emitSizeMax: 3.0f, sizeGrowMin: 0.0f,
    sizeGrowMax: 0.0f, sizeSquishMin: 1.0f, sizeSquishMax: 1.0f, rotMinDPS: 12, rotMaxDPS: 20, emitRadiusMin: 0.0f, emitRadiusMax: 0.0f,
    emitAngleMin: 1.0f, emitAngleMax: 2.0f, emitOutwardOnly: 0, attached: 0, lightRadius: 0.0f, lightSetting: 0,
    emitterMoveDir: VEC3(0.0f, 0.0f, 0.0f), offsetVector: VEC3(0.0f, 0.0f, 0.0f), enableTint: 0, tint: {{0, 0, 0, 0}, {0, 0, 0, 0}},
};

const FXPARAM_FireBurst fxg_fb_small_flt_02 = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 80.0f, 1.0f}, lod: {{2000.0f, 4000.0f, 6000.0f}},
    sizeOfPool: 64, numParticlesMin: 80, numParticlesMax: 80, releasePerSecMin: 80.0f, releasePerSecMax: 80.0f, emitSpeedMin: 0.0f,
    emitSpeedMax: 0.0f, animTimeScaleMin: 3.5f, animTimeScaleMax: 3.5f, emitSizeMin: 6.0f, emitSizeMax: 6.0f, sizeGrowMin: 1.0f,
    sizeGrowMax: 1.0f, sizeSquishMin: 0.9f, sizeSquishMax: 1.1f, rotMinDPS: 12, rotMaxDPS: 20, emitRadiusMin: 0.0f, emitRadiusMax: 0.0f,
    emitAngleMin: 1.0f, emitAngleMax: 1.0f, emitOutwardOnly: 0, attached: 0, lightRadius: 0.0f, lightSetting: 0,
    emitterMoveDir: VEC3(0.0f, 0.0f, 0.0f), offsetVector: VEC3(0.0f, 0.0f, 0.0f), enableTint: 1,
    tint: {{249, 255, 194, 0}, {251, 143, 149, 0}},
};

const void *fbs_small_01_flt_choices[] = {
    &fxg_fb_small_flt_01, &fxg_fb_small_flt_02,
};

FxChoice fbs_small_01_flt_choice = {2, 1, 1, fbs_small_01_flt_choices};

const FXPARAM_FireBurstShape fxg_fbs_small_01_flt = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    numberOfBurstMin: 7, numberOfBurstMax: 14, burstParam1: 0, burstParam2: 0, burstParam3: 0,
    burstParam4: FX_ONE_OF(fbs_small_01_flt_choice), emitterSpeedMin: 100.0f, emitterSpeedMax: 200.0f, emitterGravity: 200.0f,
};

const FXPARAM_FireBurstShape fxg_fbs_small_02_flt = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    numberOfBurstMin: 3, numberOfBurstMax: 5, burstParam1: 0, burstParam2: 0, burstParam3: 0,
    burstParam4: FX_ONE_OF(fbs_small_01_flt_choice), emitterSpeedMin: 50.0f, emitterSpeedMax: 80.0f, emitterGravity: 200.0f,
};

const FXPARAM_EXPLO_AT_OBJ_CENTER fxg_single_xplo_large_flt = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    atBSphereCenter: true, minCount: 0, maxCount: 0, minScatterRadiusScale: 0.0f, maxScatterRadiusScale: 0.0f, minDiameterScale: 8.0f,
    diameterRndAddScale: 0.0f, speedScale: 1.0f, speedScaleRndAdd: 0.0f, rotMinDPS: 12, rotMaxDPS: 20, startDelay: 0.0f,
    createLight: false, createDetail: true, createGlowSingle: true, createGlowEvery: true,
};

const FXPARAM_EXPLO_AT_OBJ_CENTER fxg_single_xplo_medium_flt = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    atBSphereCenter: true, minCount: 0, maxCount: 0, minScatterRadiusScale: 0.0f, maxScatterRadiusScale: 0.0f, minDiameterScale: 4.0f,
    diameterRndAddScale: 0.0f, speedScale: 1.5f, speedScaleRndAdd: 0.0f, rotMinDPS: 12, rotMaxDPS: 20, startDelay: 0.0f,
    createLight: false, createDetail: true, createGlowSingle: true, createGlowEvery: true,
};

const FXPARAM_EXPLO_CLUSTER fxg_cluster_xplo_medium_flt = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    useObjPos: false, useClsnP: false, useObjBSphere: true, usePropertyName: 0, minCount: 8, maxCount: 10, radius: 0.33f, radiusMinMul: 1,
    radiusMaxMul: 3, scatterShape: VEC3(1.0f, 1.0f, 1.0f), useUpperSphereHalfOnly: false, sizeRadRelative: true, size: 0.15f,
    sizeMinMul: 3, sizeMaxMul: 4, animSpeed: 40.0f, animSpeedMinMul: 1, animSpeedMaxMul: 1, rotate: 5.0f, rotateMinMul: 1, rotateMaxMul: 3,
    rndDelay: 0.0f, rndDelayMinMul: 1, rndDelayMaxMul: 1, firstAtCenter: true, firstExtraScale: 7.0f, firstFrameOffset: 0.0f,
    firstDisplace: VEC3(0.0f, 0.0f, 0.0f), createLight: true, createLightEvery: false, createDetail: false, createDetailEvery: false,
    createGlow: true, createGlowEvery: false, glowScale: 2.0f,
};

const FXPARAM_ExploLight fxg_light_medium_flt = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    localOffset: VEC3(0.0f, 0.0f, 0.0f), radius: 300.0f, totalTimeMin: 0.8f, totalTimeMax: 0.8f, fadeBeforeEndMin: 0.2f,
    fadeBeforeEndMax: 0.2f, defaultPalette: 1, defaultModPalette: 0, modulationSpeed: 0.0f, numColors: 0,
    colors: {
        {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150},
        {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150},
        {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150},
    },
};

const FXPARAM_ShapeDebris fxg_debris_small_grnd = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 600.0f, 1.0f},
    sizeOfPool: 192, usesSmallModels: 0, particleVolumeInM3: 1.0f, sizeUpscaleMax: 1.0f, minOf1perVolume: 1, size: 0.1f, sizeMinMul: 3, sizeMaxMul: 10, verticalBoostMin: 10.0f,
    verticalBoostMax: 18.0f, gravity: 60.0f, parentObjSpeedScale: 0.8f, speedMin: 20.0f, speedMax: 50.0f, lifeTimeMin: 1.0f, lifeTimeRndAdd: 5.0f,
    spinBySpeed: 1, spinDegPerSecMin: 300.0f, spinDegPerSecMax: 700.0f, unk_7c: 0, fireSmokeTrailPercentage: 0, fireSmokeParam: 0,
    fireTrailPercentage: 0, fireTrailParam: 0, smokeTrailPercentage: 0, smokeTrailParam: 0, fadeOutWhenLifeBelow: 0.5f,
    lightEmitterCollectRadius: 200.0f, speedDecayAfterTime: 0.1f, speedDecayUpToTime: 1.5f, speedDecayMinSpeedThreshold: 100.0f,
    speedDecayPerSecond: 400.0f, speedDecayGravAfterTime: 0.1f, speedDecayGravUpToTime: 1.5f, speedDecayGravMinSpeedThreshold: 100.0f,
    speedDecayGravPerSecond: 400.0f, collWith3do: true, bounceEvery: 5, minBounces: 1, maxBounces: 1, bounceFrictionScale: 0.4f,
    bounceSpinDecay: 0.9f, createMarks: false, markType: false, markScale: 0.5f, markColors: {{160, 0, 0, 200}, {200, 0, 0, 200}}, markDuration: 2.0f,
};

const FXPARAM_FireBurst fxg_fire_burst_shape_small_grnd_01 = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 50.0f, 1.0f}, lod: {{2000.0f, 4000.0f, 6000.0f}},
    sizeOfPool: 32, numParticlesMin: 32, numParticlesMax: 96, releasePerSecMin: 80.0f, releasePerSecMax: 80.0f, emitSpeedMin: 0.0f,
    emitSpeedMax: 0.0f, animTimeScaleMin: 3.0f, animTimeScaleMax: 4.0f, emitSizeMin: 1.0f, emitSizeMax: 2.4f, sizeGrowMin: 0.0f,
    sizeGrowMax: 0.0f, sizeSquishMin: 1.0f, sizeSquishMax: 1.0f, rotMinDPS: 12, rotMaxDPS: 20, emitRadiusMin: 0.0f, emitRadiusMax: 0.0f,
    emitAngleMin: 1.0f, emitAngleMax: 2.0f, emitOutwardOnly: 0, attached: 0, lightRadius: 0.0f, lightSetting: 0,
    emitterMoveDir: VEC3(0.0f, 0.0f, 0.0f), offsetVector: VEC3(0.0f, 0.0f, 0.0f), enableTint: 0, tint: {{0, 0, 0, 0}, {0, 0, 0, 0}},
};

const FXPARAM_FireBurst fxg_fire_burst_shape_small_grnd_02 = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 80.0f, 1.0f}, lod: {{2000.0f, 4000.0f, 6000.0f}},
    sizeOfPool: 64, numParticlesMin: 16, numParticlesMax: 48, releasePerSecMin: 40.0f, releasePerSecMax: 40.0f, emitSpeedMin: 0.0f,
    emitSpeedMax: 0.0f, animTimeScaleMin: 2.8f, animTimeScaleMax: 2.8f, emitSizeMin: 2.0f, emitSizeMax: 4.0f, sizeGrowMin: 1.0f,
    sizeGrowMax: 1.0f, sizeSquishMin: 1.0f, sizeSquishMax: 1.4f, rotMinDPS: 12, rotMaxDPS: 20, emitRadiusMin: 0.0f, emitRadiusMax: 0.0f,
    emitAngleMin: 1.0f, emitAngleMax: 2.0f, emitOutwardOnly: 0, attached: 0, lightRadius: 0.0f, lightSetting: 0,
    emitterMoveDir: VEC3(0.0f, 0.0f, 0.0f), offsetVector: VEC3(0.0f, 0.0f, 0.0f), enableTint: 0, tint: {{0, 0, 0, 0}, {0, 0, 0, 0}},
};

const FXPARAM_FireBurstShape fxg_fire_burst_shape_small_grnd = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    numberOfBurstMin: 14, numberOfBurstMax: 26, burstParam1: &fxg_fire_burst_shape_small_grnd_01,
    burstParam2: &fxg_fire_burst_shape_small_grnd_01, burstParam3: &fxg_fire_burst_shape_small_grnd_02,
    burstParam4: &fxg_fire_burst_shape_small_grnd_02, emitterSpeedMin: 50.0f, emitterSpeedMax: 80.0f, emitterGravity: 60.0f,
};

const FXPARAM_EXPLO_AT_OBJ_CENTER fxg_single_xplo_small_grnd = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    atBSphereCenter: true, minCount: 0, maxCount: 0, minScatterRadiusScale: 0.0f, maxScatterRadiusScale: 0.0f, minDiameterScale: 4.0f,
    diameterRndAddScale: 0.0f, speedScale: 1.5f, speedScaleRndAdd: 0.0f, rotMinDPS: 12, rotMaxDPS: 20, startDelay: 0.0f,
    createLight: false, createDetail: true, createGlowSingle: true, createGlowEvery: true,
};

const FXPARAM_ExploLight fxg_light_small_grnd = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    localOffset: VEC3(0.0f, 0.0f, 0.0f), radius: 40.0f, totalTimeMin: 0.8f, totalTimeMax: 0.8f, fadeBeforeEndMin: 0.2f,
    fadeBeforeEndMax: 0.2f, defaultPalette: 1, defaultModPalette: 0, modulationSpeed: 0.0f, numColors: 0,
    colors: {
        {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150},
        {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150},
        {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150},
    },
};

const FXPARAM_Shocksphere fxg_shocksphere = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f},
    useObjectShape: 1, expandRetract: 1, atBSphereCenter: 1, alwaysUpright: 0, startShape: VEC3(1.0f, 1.0f, 1.0f),
    endShape: VEC3(1.0f, 1.0f, 1.0f), startSizeMin: 0.1f, startSizeMax: 0.1f, endSizeMin: 1.0f, endSizeMax: 1.0f, timeMin: 0.24f,
    timeMax: 0.32f, timeAlphaFadeStart: 0.6f, timeIntoScale: 0.4f, attach2Object: 0, customTint: 0, tintIsRange: 0, alternateTexture: 0,
    tintA: {255, 255, 255, 200}, tintB: {255, 255, 255, 150}, spinMajorAxisOnly: 1, minSpinDeg: 500.0f, maxSpinDeg: 600.0f,
    // dirAndSpeed was not given: it is 0
};

const FXPARAM_EXPLO_CLUSTER fxparam_tie_explo_at_obj_center = {
    pPrio: 0, pProtected: false, pAttached: true, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    useObjPos: true, useClsnP: false, useObjBSphere: false, usePropertyName: 0, minCount: 1, maxCount: 1, radius: 1.0f, radiusMinMul: 1,
    radiusMaxMul: 1, scatterShape: VEC3(1.0f, 0.1f, 1.0f), useUpperSphereHalfOnly: false, sizeRadRelative: true, size: 2.0f, sizeMinMul: 8,
    sizeMaxMul: 14, animSpeed: 3.9f, animSpeedMinMul: 20, animSpeedMaxMul: 25, rotate: 1.0f, rotateMinMul: 12, rotateMaxMul: 20,
    rndDelay: 0.0f, rndDelayMinMul: 0, rndDelayMaxMul: 0, firstAtCenter: true, firstExtraScale: 1.0f, firstFrameOffset: 2.0f,
    firstDisplace: VEC3(0.0f, 0.0f, 0.0f), createLight: true, createLightEvery: false, createDetail: true, createDetailEvery: false,
    createGlow: true, createGlowEvery: false, glowScale: 3.0f,
};

const FXPARAM_EXPLO_CLUSTER fxparam_tie_explo_crashed = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    useObjPos: true, useClsnP: false, useObjBSphere: false, usePropertyName: 0, minCount: 1, maxCount: 1, radius: 1.0f, radiusMinMul: 1,
    radiusMaxMul: 1, scatterShape: VEC3(1.0f, 0.1f, 1.0f), useUpperSphereHalfOnly: false, sizeRadRelative: true, size: 2.0f, sizeMinMul: 8,
    sizeMaxMul: 14, animSpeed: 3.9f, animSpeedMinMul: 20, animSpeedMaxMul: 25, rotate: 1.0f, rotateMinMul: 12, rotateMaxMul: 20,
    rndDelay: 0.0f, rndDelayMinMul: 0, rndDelayMaxMul: 0, firstAtCenter: true, firstExtraScale: 1.2f, firstFrameOffset: 2.0f,
    firstDisplace: VEC3(0.0f, 0.0f, 0.0f), createLight: true, createLightEvery: false, createDetail: true, createDetailEvery: false,
    createGlow: true, createGlowEvery: false, glowScale: 3.0f,
};

const FXPARAM_FIRE_SMOKE fxparam_tie_fire_smoke_trail = {
    pPrio: 0, pProtected: false, pAttached: true, pOffset: VEC3(0.0f, 10.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f},
    sizeOfPool: 100, numParticlesMin: -1, numParticlesMax: 0, releasePerSecMin: 80.0f, releasePerSecMax: 90.0f, lightRadius: 0.0f,
    lightSetting: 0, emitRadiusMin: 1.0f, emitRadiusMax: 2.0f, emitAngleMin: 2.0f, emitAngleMax: 14.0f, emitOutwardOnly: 0,
    emitSpeedMin: 0.0f, emitSpeedMax: 0.0f, emitSizeMin: 7.0f, emitSizeMax: 8.0f, sizeSquishMin: 0.8f, sizeSquishMax: 1.2f, rotMinDPS: 12,
    rotMaxDPS: 20, fireAnimTimeScaleMin: 2.0f, fireAnimTimeScaleMax: 3.0f, fireSizeGrowMin: 70.0f, fireSizeGrowMax: 80.0f,
    fireTint: {{255, 255, 255, 0}, {255, 255, 255, 0}}, smokeAnimTimeScaleMin: 1.0f, smokeAnimTimeScaleMax: 1.0f, smokeSizeGrowMin: 20.0f,
    smokeSizeGrowMax: 40.0f, smokeSizeAscendMin: 1.0f, smokeSizeAscendMax: 2.0f, smokeTintS: {{160, 160, 160, 0}, {120, 120, 120, 0}},
    smokeTintE: {{32, 32, 32, 0}, {0, 0, 0, 0}}, smokeTintSpeedMin: 6.0f, smokeTintSpeedMax: 6.0f, smokeAlphaMin: 200, smokeAlphaMax: 230,
    smokeAlphaFadeSpeedMin: 460.0f, smokeAlphaFadeSpeedMax: 500.0f, renderExploFirstFrame: 4.0f, renderExploTransitionFrame: 4.0f,
    renderExploLastFrame: 32.0f, renderSmokeTransitionScale: 0.7f,
};

const FXPARAM_FireBurst fxparam_tie_fire_trail = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 9.0f, 0.1f}, lod: {{1000.0f, 2000.0f, 4000.0f}},
    sizeOfPool: 100, numParticlesMin: -1, numParticlesMax: 0, releasePerSecMin: 60.0f, releasePerSecMax: 60.0f, emitSpeedMin: 0.0f,
    emitSpeedMax: 0.0f, animTimeScaleMin: 0.8f, animTimeScaleMax: 0.8f, emitSizeMin: 15.0f, emitSizeMax: 20.0f, sizeGrowMin: 0.0f,
    sizeGrowMax: 0.0f, sizeSquishMin: 1.0f, sizeSquishMax: 1.0f, rotMinDPS: 80, rotMaxDPS: 190, emitRadiusMin: 1.0f, emitRadiusMax: 3.0f,
    emitAngleMin: 2.0f, emitAngleMax: 8.0f, emitOutwardOnly: 0, attached: 1, lightRadius: 0.0f, lightSetting: 0,
    emitterMoveDir: VEC3(0.0f, 0.0f, 0.0f), offsetVector: VEC3(0.0f, 0.0f, 0.0f), enableTint: 0, tint: {{0, 0, 0, 0}, {0, 0, 0, 0}},
};

FxPart vfx_tie_fire_trail_atmosphere_parts_2[] = {
    {FX_FIRE_SMOKE, &fxparam_tie_fire_smoke_trail},
    {FX_LIST_END},
};

FxPart vfx_tie_fire_trail_space_parts[] = {
    {FX_FIRE_BURST, &fxparam_tie_fire_trail},
    {FX_LIST_END},
};

FxBranch vfx_tie_fire_trail_space_branches[] = {{0, FX_ALWAYS, vfx_tie_fire_trail_space_parts}};
FxGroup vfx_tie_fire_trail_space_group = {0, 1, vfx_tie_fire_trail_space_branches};

FxBranch vfx_tie_fire_trail_atmosphere_branches[] = {
    {0, 50, vfx_tie_fire_trail_space_parts},
    {0, 50, vfx_tie_fire_trail_atmosphere_parts_2},
};

FxGroup vfx_tie_fire_trail_atmosphere_group = {0, 2, vfx_tie_fire_trail_atmosphere_branches};

FxStep vfx_tie_fire_trail_steps[] = {
    FX_START_IF(FX_IN_SPACE, vfx_tie_fire_trail_space_group, vfx_tie_fire_trail_atmosphere_group),
    FX_STOP,
    FX_END,
};

FxEvent vfx_tie_fire_trail[] = {{"all", 0, true, {steps: vfx_tie_fire_trail_steps}}};

const FXPARAM_Smoke fxparam_tie_smoke_trail = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f}, lod: {{1000.0f, 1000.0f, 1000.0f}},
    startsAtHit: false, isUpright: 0, blend: false, additiveBlend: 0, sizeOfPool: 64, numParticles: -1, preRollSec: 0.0f, emitRadiusMin: 0.5f,
    emitRadiusMax: 1.0f, emitAngleMin: 0.0f, emitAngleMax: 30.0f, releasePerSec: 55.0f, releasePerSecVariation: 0.0f,
    releaseDecrease: 0.0f, releaseDecreaseVariation: 0.0f, lifeTime: 0.0f, lifeTimeVariation: 0.0f, size: 10.0f, sizeVariation: 0.0f,
    sizeScale: 1.0f, sizeScaleGrow: 0.0f, endSize: 15.0f, endSizeVariation: 0.0f, sizeSquish: 0.8f, unk_9c: 1.2f, speed: 1.0f, speedVariation: 0.0f,
    riseMin: 0.0f, riseMax: 0.0f, frameSpeed: 50.0f, frameSpeedVariation: 0.1f, rotMinDPS: 12, rotMaxDPS: 20, alphaDecrease: 320.0f, stopsLoopingEarly: 0,
    colors: {{40, 40, 40, 160}, {32, 32, 32, 190}}, withHeat: 0, useOffset: false, attachOffset: VEC3(0.0f, 0.0f, 0.0f), attachPartName: 0,
    attachToObject: true, stopsWithoutOwner: 1,
};

FxPart vfx_tie_smoke_trail_atmosphere_parts_1[] = {
    {FX_EXPLO_CLUSTER, &fxparam_tie_explo_at_obj_center},
    {FX_SMOKE, &fxparam_tie_smoke_trail},
    {FX_LIST_END},
};

FxBranch vfx_tie_smoke_trail_atmosphere_branches[] = {
    {0, 40, vfx_tie_smoke_trail_atmosphere_parts_1},
    {0, 60, vfx_tie_fire_trail_atmosphere_parts_2},
};

FxGroup vfx_tie_smoke_trail_atmosphere_group = {0, 2, vfx_tie_smoke_trail_atmosphere_branches};

FxStep vfx_tie_smoke_trail_steps[] = {
    FX_START_IF(FX_IN_SPACE, vfx_tie_fire_trail_space_group, vfx_tie_smoke_trail_atmosphere_group),
    FX_STOP,
    FX_END,
};

FxEvent vfx_tie_smoke_trail[] = {{"all", 0, true, {steps: vfx_tie_smoke_trail_steps}}};

const FXPARAM_FIRE_SMOKE fxparam_tie_debris_fire_smoke = {
    pPrio: 0, pProtected: false, pAttached: true, pOffset: VEC3(0.0f, 10.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f},
    sizeOfPool: 80, numParticlesMin: 400, numParticlesMax: 0, releasePerSecMin: 240.0f, releasePerSecMax: 240.0f, lightRadius: 0.0f,
    lightSetting: 0, emitRadiusMin: 0.0f, emitRadiusMax: 0.0f, emitAngleMin: 0.0f, emitAngleMax: 0.0f, emitOutwardOnly: 0,
    emitSpeedMin: 0.0f, emitSpeedMax: 0.0f, emitSizeMin: 1.5f, emitSizeMax: 2.2f, sizeSquishMin: 0.8f, sizeSquishMax: 1.2f, rotMinDPS: 12,
    rotMaxDPS: 20, fireAnimTimeScaleMin: 7.0f, fireAnimTimeScaleMax: 7.0f, fireSizeGrowMin: 0.0f, fireSizeGrowMax: 0.0f,
    fireTint: {{255, 230, 230, 255}, {230, 230, 230, 255}}, smokeAnimTimeScaleMin: 6.0f, smokeAnimTimeScaleMax: 6.0f,
    smokeSizeGrowMin: 2.0f, smokeSizeGrowMax: 4.0f, smokeSizeAscendMin: 10.0f, smokeSizeAscendMax: 16.0f,
    smokeTintS: {{120, 120, 120, 0}, {80, 80, 80, 0}}, smokeTintE: {{32, 32, 32, 0}, {0, 0, 0, 0}}, smokeTintSpeedMin: 6.0f,
    smokeTintSpeedMax: 6.0f, smokeAlphaMin: 128, smokeAlphaMax: 200, smokeAlphaFadeSpeedMin: 0.0f, smokeAlphaFadeSpeedMax: 0.0f,
    renderExploFirstFrame: 4.0f, renderExploTransitionFrame: 14.0f, renderExploLastFrame: 32.0f, renderSmokeTransitionScale: 0.7f,
};

const FXPARAM_Debris fxusrprm_tie_explo_debris_fire_smoke = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, -80.0f, 0.0f), 300.0f, 1.0f},
    sizeOfPool: 32, numParticlesMin: 18, numParticlesMax: 30, releasePerSecMin: 0.0f, releasePerSecMax: 0.0f, sizeMin: 2.0f, sizeMax: 4.0f,
    emitAngleMax: 180.0f, speedMin: 60.0f, speedMax: 80.0f, lifeTimeMin: 0.8f, lifeTimeMax: 2.0f, gravity: 85.5f, spinDegPerSecMin: 900.0f,
    spinDegPerSecMax: 1000.0f, preRollSec: 0.0f, fireSmokeTrailPercentage: 20, fireSmokeParam: &fxparam_tie_debris_fire_smoke,
    fireTrailPercentage: 0, fireTrailParam: 0, smokeTrailPercentage: 0, smokeTrailParam: 0, useEmitShape: false, emitRadiusMin: 0.0f,
    emitRadiusMax: 0.0f, emitHeightMin: 0.0f, emitHeightMax: 1.0f, emitOutwardOnly: 1, usesHitSettings: false, endHeight: 0.0f, hitHeight: 0.0f, hitsWhenFalling: 0,
    hitEventName: 0, staysAfterHit: 0, fadeOutWhenLifeBelow: 0.5f, lightEmitterCollectRadius: 50.0f, speedDecayAfterTime: 100.0f,
    speedDecayUpToTime: 100.0f, speedDecayMinSpeedThreshold: 100.0f, speedDecayPerSecond: 400.0f, speedDecayGravAfterTime: 100.0f,
    speedDecayGravUpToTime: 100.0f, speedDecayGravMinSpeedThreshold: 100.0f, speedDecayGravPerSecond: 400.0f,
};

const FXPARAM_Debris fxusrprm_tie_explo_debris = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, -80.0f, 0.0f), 300.0f, 1.0f},
    sizeOfPool: 80, numParticlesMin: 40, numParticlesMax: 80, releasePerSecMin: 0.0f, releasePerSecMax: 0.0f, sizeMin: 1.0f, sizeMax: 2.5f,
    emitAngleMax: 180.0f, speedMin: 100.0f, speedMax: 250.0f, lifeTimeMin: 0.8f, lifeTimeMax: 2.0f, gravity: 250.0f,
    spinDegPerSecMin: 150.0f, spinDegPerSecMax: 280.0f, preRollSec: 0.0f, fireSmokeTrailPercentage: 0, fireSmokeParam: 0,
    fireTrailPercentage: 0, fireTrailParam: 0, smokeTrailPercentage: 0, smokeTrailParam: 0, useEmitShape: false, emitRadiusMin: 0.0f,
    emitRadiusMax: 0.0f, emitHeightMin: 0.0f, emitHeightMax: 1.0f, emitOutwardOnly: 1, usesHitSettings: false, endHeight: 0.0f, hitHeight: 0.0f, hitsWhenFalling: 0,
    hitEventName: 0, staysAfterHit: 0, fadeOutWhenLifeBelow: 0.5f, lightEmitterCollectRadius: 50.0f, speedDecayAfterTime: 100.0f,
    speedDecayUpToTime: 100.0f, speedDecayMinSpeedThreshold: 100.0f, speedDecayPerSecond: 400.0f, speedDecayGravAfterTime: 100.0f,
    speedDecayGravUpToTime: 100.0f, speedDecayGravMinSpeedThreshold: 100.0f, speedDecayGravPerSecond: 400.0f,
};

FxPart vfx_tie_kill_space_parts_4[] = {
    {FX_EXPLO_CLUSTER, &fxparam_tie_explo_at_obj_center},
    {FX_SOUND, "tie_explo"},
    {FX_LIST_END},
};

FxPart vfx_tie_destroy_crashed_parts[] = {
    {FX_EXPLO_CLUSTER, &fxparam_tie_explo_crashed},
    {FX_SOUND, "tie_explo_crashed"},
    {FX_LIST_END},
};

FxPart vfx_tie_kill_atmosphere_parts_1[] = {
    {FX_EXPLO_CLUSTER, &fxparam_tie_explo_at_obj_center},
    {FX_DEBRIS, &fxusrprm_tie_explo_debris_fire_smoke},
    {FX_SOUND, "tie_explo"},
    {FX_LIST_END},
};

FxPart vfx_tie_kill_space_parts_1[] = {
    {FX_EXPLO_CLUSTER, &fxparam_tie_explo_at_obj_center},
    {FX_DEBRIS, &fxusrprm_tie_explo_debris},
    {FX_SOUND, "tie_explo"},
    {FX_LIST_END},
};

FxPart vfx_tie_kill_space_parts_3[] = {
    {FX_EXPLO_CLUSTER, &fxparam_tie_explo_at_obj_center},
    {FX_CALL, (const void *)RS_tieEventBreakWings},
    {FX_SOUND, "tie_explo"},
    {FX_LIST_END},
};

FxPart vfx_tie_kill_space_parts_2[] = {
    {FX_CALL, (const void *)OBJtieCraft__RS_startFallTurning},
    {FX_SOUND, "tie_crash_straight"},
    {FX_LIST_END},
};

FxPart vfx_tie_kill_atmosphere_parts_4[] = {
    {FX_CALL, (const void *)OBJtieCraft__RS_startFallWithDebris},
    {FX_SOUND, "tie_crash_spiral"},
    {FX_LIST_END},
};

FxBranch vfx_tie_kill_space_branches[] = {
    {0, 32, vfx_tie_kill_space_parts_1},
    {0, 34, vfx_tie_kill_space_parts_2},
    {0, 22, vfx_tie_kill_space_parts_3},
    {0, 12, vfx_tie_kill_space_parts_4},
};

FxGroup vfx_tie_kill_space_group = {0, 4, vfx_tie_kill_space_branches};

FxBranch vfx_tie_kill_atmosphere_branches[] = {
    {0, 26, vfx_tie_kill_atmosphere_parts_1},
    {0, 8, vfx_tie_kill_space_parts_4},
    {0, 23, vfx_tie_kill_space_parts_3},
    {0, 20, vfx_tie_kill_atmosphere_parts_4},
    {0, 23, vfx_tie_kill_space_parts_2},
};

FxGroup vfx_tie_kill_atmosphere_group = {0, 5, vfx_tie_kill_atmosphere_branches};

FxStep vfx_tie_kill_steps[] = {
    FX_START_IF(FX_IN_SPACE, vfx_tie_kill_space_group, vfx_tie_kill_atmosphere_group),
    FX_STOP,
    FX_END,
};

FxEvent vfx_tie_kill[] = {{"all", 0, true, {steps: vfx_tie_kill_steps}}};

const FXPARAM_WaterSplash fxparam_tie_water_splash_flt = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f},
    startSizeMin: 10.0f, startSizeMax: 10.0f, endSizeMin: 18.0f, endSizeMax: 18.0f, startHeightMin: 20.0f, startHeightMax: 20.0f,
    endHeightMin: 36.0f, endHeightMax: 36.0f, timeMin: 0.8f, timeMax: 1.1f, timeIntoScale: 0.4f, timeAlphaFadeStart: 0.5f, tintIsRange: 0,
    tintA: {255, 255, 255, 70}, tintB: {255, 255, 255, 50}, dirAndSpeed: VEC3(0.0f, 0.0f, 0.0f),
};

const FXPARAM_WaterSmoke fxparam_tie_water_psmoke_flt = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 1.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 2.0f, 0.0f), 20.0f, 1.0f}, lod: {{800.0f, 1500.0f, 2200.0f}},
    sizeOfPool: 8, numParticlesMin: 64, numParticlesMax: 64, releaseRate: 128.0f, preRoll: 0.08f, scatterRadiusMin: 3.0f,
    scatterRadiusMax: 10.0f, emitAngleMin: 0.0f, emitAngleMax: 40.0f, outwardOnly: 0, emitSpeedMin: 2.0f, emitSpeedMax: 2.0f,
    gravity: 0.0f, startSizeMin: 8.0f, startSizeMax: 8.0f, sizeGrowMin: 6.0f, sizeGrowMax: 6.0f, startFrameRnd: 2.0f, animSpeedMin: 0.7f,
    animSpeedMax: 0.7f, tintA: {255, 255, 255, 50}, tintB: {255, 255, 255, 32}, alphaFadeSpeedMin: 20.0f, alphaFadeSpeedMax: 40.0f,
    lightScatter: 1, additiveBlend: 0, covFadeBegin: 0.4f, covFadeEnd: 1.0f,
};

const FXPARAM_WaterParticles fxparam_tie_water_particles_flt = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 20.0f, 0.0f), 30.0f, 1.0f}, lod: {{800.0f, 1500.0f, 2200.0f}},
    sizeOfPool: 32, numParticlesMin: 10, numParticlesMax: 10, releaseRate: 32.0f, preRoll: 0.2f, scatterRadiusMin: 2.0f,
    scatterRadiusMax: 9.0f, emitAngleMin: 2.0f, emitAngleMax: 12.0f, outwardOnly: 1, speed: 1.0f, speedMinMul: 18, speedMaxMul: 26,
    verticalBoost: 4.0f, verticalBoostMinMul: 3, verticalBoostMaxMul: 9, gravity: 30.0f, size: 1.8f, sizeMinMul: 4, sizeMaxMul: 6,
    spinDegPerSecMin: 0.0f, spinDegPerSecMax: 10.0f, sizeGrow: 3.8f, sizeGrowMinMul: 2, sizeGrowMaxMul: 4, tintA: {240, 245, 255, 110},
    tintB: {255, 255, 255, 70}, alphaFadeSpeedMin: 42.0f, alphaFadeSpeedMax: 80.0f, covFadeBegin: 0.4f, covFadeEnd: 1.0f, lightScatter: 1,
    additiveBlend: 0, linkedSmokeParam: &fxparam_tie_water_psmoke_flt,
};

const FXPARAM_WaterSplash fxparam_tie_water_splash_gnd = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f},
    startSizeMin: 9.0f, startSizeMax: 9.0f, endSizeMin: 14.0f, endSizeMax: 14.0f, startHeightMin: 14.0f, startHeightMax: 14.0f,
    endHeightMin: 28.0f, endHeightMax: 28.0f, timeMin: 0.75f, timeMax: 1.0f, timeIntoScale: 0.4f, timeAlphaFadeStart: 0.5f, tintIsRange: 0,
    tintA: {255, 255, 255, 70}, tintB: {255, 255, 255, 50}, dirAndSpeed: VEC3(0.0f, 0.0f, 0.0f),
};

const FXPARAM_WaterSmoke fxparam_tie_water_psmoke_gnd = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.6f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 2.0f, 0.0f), 10.0f, 1.0f}, lod: {{800.0f, 1500.0f, 2200.0f}},
    sizeOfPool: 8, numParticlesMin: 64, numParticlesMax: 64, releaseRate: 128.0f, preRoll: 0.08f, scatterRadiusMin: 2.0f,
    scatterRadiusMax: 7.0f, emitAngleMin: 0.0f, emitAngleMax: 40.0f, outwardOnly: 0, emitSpeedMin: 1.0f, emitSpeedMax: 1.0f, gravity: 0.0f,
    startSizeMin: 6.0f, startSizeMax: 6.0f, sizeGrowMin: 4.0f, sizeGrowMax: 4.0f, startFrameRnd: 2.0f, animSpeedMin: 0.8f,
    animSpeedMax: 0.8f, tintA: {255, 255, 255, 50}, tintB: {255, 255, 255, 32}, alphaFadeSpeedMin: 20.0f, alphaFadeSpeedMax: 40.0f,
    lightScatter: 1, additiveBlend: 0, covFadeBegin: 0.4f, covFadeEnd: 1.0f,
};

const FXPARAM_WaterParticles fxparam_tie_water_particles_gnd = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 10.0f, 0.0f), 24.0f, 1.0f}, lod: {{800.0f, 1500.0f, 2200.0f}},
    sizeOfPool: 32, numParticlesMin: 8, numParticlesMax: 8, releaseRate: 32.0f, preRoll: 0.2f, scatterRadiusMin: 2.0f,
    scatterRadiusMax: 8.0f, emitAngleMin: 2.0f, emitAngleMax: 12.0f, outwardOnly: 1, speed: 1.0f, speedMinMul: 18, speedMaxMul: 26,
    verticalBoost: 3.0f, verticalBoostMinMul: 3, verticalBoostMaxMul: 9, gravity: 30.0f, size: 1.2f, sizeMinMul: 4, sizeMaxMul: 6,
    spinDegPerSecMin: 0.0f, spinDegPerSecMax: 15.0f, sizeGrow: 3.0f, sizeGrowMinMul: 2, sizeGrowMaxMul: 4, tintA: {240, 245, 255, 110},
    tintB: {255, 255, 255, 70}, alphaFadeSpeedMin: 42.0f, alphaFadeSpeedMax: 80.0f, covFadeBegin: 0.4f, covFadeEnd: 1.0f, lightScatter: 1,
    additiveBlend: 0, linkedSmokeParam: &fxparam_tie_water_psmoke_gnd,
};

FxBranch vfx_tie_destroy_branches[] = {{0, FX_ALWAYS, vfx_tie_kill_space_parts_4}};
FxGroup vfx_tie_destroy_group = {0, 1, vfx_tie_destroy_branches};
FxEvent vfx_tie_destroy[] = {{"all", 0, false, {group: &vfx_tie_destroy_group}}};
FxBranch vfx_tie_destroy_crashed_branches[] = {{0, FX_ALWAYS, vfx_tie_destroy_crashed_parts}};
FxGroup vfx_tie_destroy_crashed_group = {0, 1, vfx_tie_destroy_crashed_branches};
FxEvent vfx_tie_destroy_crashed[] = {{"all", 0, false, {group: &vfx_tie_destroy_crashed_group}}};

FxPart vfx_tie_water_splash_flight_parts[] = {
    {FX_WATER_SPLASH, &fxparam_tie_water_splash_flt},
    {FX_WATER_PARTICLES, &fxparam_tie_water_particles_flt},
    {FX_LIST_END},
};

FxBranch vfx_tie_water_splash_flight_branches[] = {{0, FX_ALWAYS, vfx_tie_water_splash_flight_parts}};
FxGroup vfx_tie_water_splash_flight_group = {0, 1, vfx_tie_water_splash_flight_branches};

FxPart vfx_tie_water_splash_ground_parts[] = {
    {FX_WATER_SPLASH, &fxparam_tie_water_splash_gnd},
    {FX_WATER_PARTICLES, &fxparam_tie_water_particles_gnd},
    {FX_LIST_END},
};

FxBranch vfx_tie_water_splash_ground_branches[] = {{0, FX_ALWAYS, vfx_tie_water_splash_ground_parts}};
FxGroup vfx_tie_water_splash_ground_group = {0, 1, vfx_tie_water_splash_ground_branches};

FxStep vfx_tie_water_splash_steps[] = {
    FX_START_IF(FX_IN_FLIGHT, vfx_tie_water_splash_flight_group, vfx_tie_water_splash_ground_group),
    FX_STOP,
    FX_END,
};

FxEvent vfx_tie_water_splash[] = {{"all", 0, true, {steps: vfx_tie_water_splash_steps}}};

const FXPARAM_FinalDebris fxparam_fx_turret_debris_grnd = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 4.0f, 1.0f},
    sizeOfPool: 32, preRollSec: 0.0f, shapeDebris: true, numToEmitMin: 10, numToEmitMax: 10, releasePerSecMin: 0.0f,
    releasePerSecMax: 0.0f, emitRadiusMin: 0.0f, emitRadiusMax: 0.22f, emitHeightMin: 0.0f, emitHeightMax: 0.2f, emitOutwardOnly: true,
    particleVolumeInM3: 0.01f, sizeUpscaleMax: 1.0f, minOf1perVolume: true, subMatrixName: 0, size: 0.1f, sizeMinMul: 1, sizeMaxMul: 5,
    emitAngleMin: 0.0f, emitAngleMax: 180.0f, parentObjSpeedScale: 1.0f, speed: 2.0f, speedMinMul: 1, speedMaxMul: 8, lifeTimeMin: 8.0f,
    lifeTimeMax: 18.0f, spinBySpeedScale: 0.0f, spinDegPerSecMin: 300.0f, spinDegPerSecMax: 700.0f, gravity: 60.0f, verticalBoost: 4.0f,
    verticalBoostMinMul: 3, verticalBoostMaxMul: 6, speedDecayAfterTime: 0.1f, speedDecayUpToTime: 1.5f,
    speedDecayMinSpeedThreshold: 100.0f, speedDecayPerSecond: 400.0f, speedDecayGravAfterTime: 0.1f, speedDecayGravUpToTime: 1.5f,
    speedDecayGravMinSpeedThreshold: 30.0f, speedDecayGravPerSecond: 550.0f, fadeOutWhenLifeBelow: 0.5f, lightEmitterCollectRadius: 200.0f,
    Odds_MtlLrgRound: 2, Odds_MtlLrgTwist: 3, Odds_MtlSmlRound: 10, Odds_MtlSmlTwist: 0, Odds_StnSmlRound: 0, Odds_StnMedRound: 0,
    Odds_StnLrgRound: 0, collWith3do: false, bounceEvery: 1, minBounces: 2, maxBounces: 4, dieAfterBounce: false,
    bounceFrictionScale: 0.25f, bounceSpinDecay: 0.9f, triggerDefaultEvent: false, hitEventName: 0, createMarks: true, markType: 0,
    markScale: 0.5f, markColorA: {160, 160, 160, 200}, markColorB: {200, 200, 200, 200}, markDuration: 20.0f, enableTint: false,
    useHMapColorAtEmitPos: false, baseColor: {255, 255, 255, 255}, col_HUE_percentage: 0.01f, col_SAT_percentageMin: 0.1f,
    col_SAT_percentageMax: 0.1f, col_BRI_percentageMin: 0.05f, col_BRI_percentageMax: 0.05f, fireSmokeTrailPercentage: 0,
    fireSmokeParam: 0, fireTrailPercentage: 0, fireTrailParam: 0, smokeTrailPercentage: 0, smokeTrailParam: 0,
};

const FXPARAM_EXPLO_AT_OBJ_CENTER fxparam_fx_turret_explo_grnd = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    atBSphereCenter: true, minCount: 2, maxCount: 3, minScatterRadiusScale: 0.1f, maxScatterRadiusScale: 0.3f, minDiameterScale: 6.0f,
    diameterRndAddScale: 4.0f, speedScale: 1.0f, speedScaleRndAdd: 0.5f, rotMinDPS: 12, rotMaxDPS: 20, startDelay: -0.1f,
    createLight: true, createDetail: false, createGlowSingle: true, createGlowEvery: false,
};

const FXPARAM_FIRE_SMOKE fxparam_fx_turret_debris_fire_flt_big_vol = {
    pPrio: 0, pProtected: false, pAttached: true, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 22.0f, 1.0f},
    sizeOfPool: 64, numParticlesMin: 100, numParticlesMax: 100, releasePerSecMin: 70.0f, releasePerSecMax: 70.0f, lightRadius: 25.0f,
    lightSetting: 0, emitRadiusMin: 0.0f, emitRadiusMax: 0.0f, emitAngleMin: 0.0f, emitAngleMax: 0.0f, emitOutwardOnly: 0,
    emitSpeedMin: 0.5f, emitSpeedMax: 0.5f, emitSizeMin: 5.0f, emitSizeMax: 5.0f, sizeSquishMin: 0.8f, sizeSquishMax: 1.2f, rotMinDPS: 12,
    rotMaxDPS: 20, fireAnimTimeScaleMin: 2.0f, fireAnimTimeScaleMax: 2.0f, fireSizeGrowMin: 0.0f, fireSizeGrowMax: 0.0f,
    fireTint: {{255, 230, 230, 255}, {230, 230, 230, 255}}, smokeAnimTimeScaleMin: 2.0f, smokeAnimTimeScaleMax: 2.0f,
    smokeSizeGrowMin: 0.4f, smokeSizeGrowMax: 0.8f, smokeSizeAscendMin: 0.0f, smokeSizeAscendMax: 0.0f,
    smokeTintS: {{120, 120, 120, 0}, {80, 80, 80, 0}}, smokeTintE: {{32, 32, 32, 0}, {0, 0, 0, 0}}, smokeTintSpeedMin: 6.0f,
    smokeTintSpeedMax: 6.0f, smokeAlphaMin: 128, smokeAlphaMax: 200, smokeAlphaFadeSpeedMin: 200.0f, smokeAlphaFadeSpeedMax: 200.0f,
    renderExploFirstFrame: 4.0f, renderExploTransitionFrame: 14.0f, renderExploLastFrame: 32.0f, renderSmokeTransitionScale: 0.7f,
};

const FXPARAM_FinalDebris fxparam_fx_turret_debris_flt_big_vol = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f},
    sizeOfPool: 16, preRollSec: 0.0f, shapeDebris: true, numToEmitMin: 10, numToEmitMax: 10, releasePerSecMin: 0.0f,
    releasePerSecMax: 0.0f, emitRadiusMin: 0.0f, emitRadiusMax: 0.22f, emitHeightMin: 0.0f, emitHeightMax: 0.2f, emitOutwardOnly: true,
    particleVolumeInM3: 0.01f, sizeUpscaleMax: 1.0f, minOf1perVolume: true, subMatrixName: 0, size: 1.0f, sizeMinMul: 2, sizeMaxMul: 5,
    emitAngleMin: 0.0f, emitAngleMax: 180.0f, parentObjSpeedScale: 1.0f, speed: 40.0f, speedMinMul: 2, speedMaxMul: 3, lifeTimeMin: 8.0f,
    lifeTimeMax: 15.0f, spinBySpeedScale: 0.0f, spinDegPerSecMin: 300.0f, spinDegPerSecMax: 700.0f, gravity: 60.0f, verticalBoost: 4.0f,
    verticalBoostMinMul: 3, verticalBoostMaxMul: 6, speedDecayAfterTime: 0.1f, speedDecayUpToTime: 1.5f,
    speedDecayMinSpeedThreshold: 50.0f, speedDecayPerSecond: 550.0f, speedDecayGravAfterTime: 0.1f, speedDecayGravUpToTime: 1.5f,
    speedDecayGravMinSpeedThreshold: 30.0f, speedDecayGravPerSecond: 450.0f, fadeOutWhenLifeBelow: 0.5f, lightEmitterCollectRadius: 200.0f,
    Odds_MtlLrgRound: 8, Odds_MtlLrgTwist: 10, Odds_MtlSmlRound: 2, Odds_MtlSmlTwist: 6, Odds_StnSmlRound: 0, Odds_StnMedRound: 0,
    Odds_StnLrgRound: 0, collWith3do: false, bounceEvery: 1, minBounces: 2, maxBounces: 4, dieAfterBounce: false,
    bounceFrictionScale: 0.25f, bounceSpinDecay: 0.9f, triggerDefaultEvent: false, hitEventName: 0, createMarks: true, markType: 0,
    markScale: 0.5f, markColorA: {160, 160, 160, 200}, markColorB: {200, 200, 200, 200}, markDuration: 20.0f, enableTint: false,
    useHMapColorAtEmitPos: false, baseColor: {255, 255, 255, 255}, col_HUE_percentage: 0.01f, col_SAT_percentageMin: 0.1f,
    col_SAT_percentageMax: 0.1f, col_BRI_percentageMin: 0.05f, col_BRI_percentageMax: 0.05f, fireSmokeTrailPercentage: 75,
    fireSmokeParam: &fxparam_fx_turret_debris_fire_flt_big_vol, fireTrailPercentage: 0, fireTrailParam: 0, smokeTrailPercentage: 0,
    smokeTrailParam: 0,
};

const FXPARAM_FIRE_SMOKE fxparam_fx_turret_debris_fire_flt_sml_vol = {
    pPrio: 0, pProtected: false, pAttached: true, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 10.0f, 1.0f},
    sizeOfPool: 80, numParticlesMin: 40, numParticlesMax: 60, releasePerSecMin: 70.0f, releasePerSecMax: 70.0f, lightRadius: 4.0f,
    lightSetting: 0, emitRadiusMin: 0.0f, emitRadiusMax: 0.0f, emitAngleMin: 0.0f, emitAngleMax: 0.0f, emitOutwardOnly: 0,
    emitSpeedMin: 1.0f, emitSpeedMax: 1.0f, emitSizeMin: 1.0f, emitSizeMax: 1.0f, sizeSquishMin: 0.8f, sizeSquishMax: 1.2f, rotMinDPS: 12,
    rotMaxDPS: 20, fireAnimTimeScaleMin: 3.0f, fireAnimTimeScaleMax: 3.0f, fireSizeGrowMin: 0.0f, fireSizeGrowMax: 0.0f,
    fireTint: {{255, 230, 230, 255}, {230, 230, 230, 255}}, smokeAnimTimeScaleMin: 2.0f, smokeAnimTimeScaleMax: 2.0f,
    smokeSizeGrowMin: 0.4f, smokeSizeGrowMax: 0.8f, smokeSizeAscendMin: 0.0f, smokeSizeAscendMax: 0.0f,
    smokeTintS: {{120, 120, 120, 0}, {80, 80, 80, 0}}, smokeTintE: {{32, 32, 32, 0}, {0, 0, 0, 0}}, smokeTintSpeedMin: 6.0f,
    smokeTintSpeedMax: 6.0f, smokeAlphaMin: 128, smokeAlphaMax: 200, smokeAlphaFadeSpeedMin: 200.0f, smokeAlphaFadeSpeedMax: 200.0f,
    renderExploFirstFrame: 4.0f, renderExploTransitionFrame: 14.0f, renderExploLastFrame: 32.0f, renderSmokeTransitionScale: 0.7f,
};

const FXPARAM_FinalDebris fxparam_fx_turret_debris_flt_sml_vol = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f},
    sizeOfPool: 32, preRollSec: 0.0f, shapeDebris: true, numToEmitMin: 10, numToEmitMax: 10, releasePerSecMin: 0.0f,
    releasePerSecMax: 0.0f, emitRadiusMin: 0.0f, emitRadiusMax: 0.22f, emitHeightMin: 0.0f, emitHeightMax: 0.2f, emitOutwardOnly: true,
    particleVolumeInM3: 0.01f, sizeUpscaleMax: 1.0f, minOf1perVolume: true, subMatrixName: 0, size: 0.3f, sizeMinMul: 2, sizeMaxMul: 3,
    emitAngleMin: 0.0f, emitAngleMax: 180.0f, parentObjSpeedScale: 1.0f, speed: 20.0f, speedMinMul: 1, speedMaxMul: 3, lifeTimeMin: 3.0f,
    lifeTimeMax: 6.0f, spinBySpeedScale: 0.0f, spinDegPerSecMin: 300.0f, spinDegPerSecMax: 700.0f, gravity: 60.0f, verticalBoost: 4.0f,
    verticalBoostMinMul: 3, verticalBoostMaxMul: 6, speedDecayAfterTime: 0.1f, speedDecayUpToTime: 1.5f,
    speedDecayMinSpeedThreshold: 20.0f, speedDecayPerSecond: 500.0f, speedDecayGravAfterTime: 0.1f, speedDecayGravUpToTime: 1.5f,
    speedDecayGravMinSpeedThreshold: 30.0f, speedDecayGravPerSecond: 550.0f, fadeOutWhenLifeBelow: 0.5f, lightEmitterCollectRadius: 200.0f,
    Odds_MtlLrgRound: 8, Odds_MtlLrgTwist: 10, Odds_MtlSmlRound: 2, Odds_MtlSmlTwist: 6, Odds_StnSmlRound: 0, Odds_StnMedRound: 0,
    Odds_StnLrgRound: 0, collWith3do: false, bounceEvery: 0, minBounces: 2, maxBounces: 4, dieAfterBounce: true,
    bounceFrictionScale: 0.25f, bounceSpinDecay: 0.9f, triggerDefaultEvent: false, hitEventName: 0, createMarks: false, markType: 0,
    markScale: 0.5f, markColorA: {160, 160, 160, 200}, markColorB: {200, 200, 200, 200}, markDuration: 20.0f, enableTint: false,
    useHMapColorAtEmitPos: false, baseColor: {255, 255, 255, 255}, col_HUE_percentage: 0.01f, col_SAT_percentageMin: 0.1f,
    col_SAT_percentageMax: 0.1f, col_BRI_percentageMin: 0.05f, col_BRI_percentageMax: 0.05f, fireSmokeTrailPercentage: 75,
    fireSmokeParam: &fxparam_fx_turret_debris_fire_flt_sml_vol, fireTrailPercentage: 0, fireTrailParam: 0, smokeTrailPercentage: 0,
    smokeTrailParam: 0,
};

const FXPARAM_EXPLO_AT_OBJ_CENTER fxparam_fx_turret_explo_flt = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    atBSphereCenter: true, minCount: 2, maxCount: 3, minScatterRadiusScale: 0.1f, maxScatterRadiusScale: 0.3f, minDiameterScale: 6.0f,
    diameterRndAddScale: 4.0f, speedScale: 1.0f, speedScaleRndAdd: 0.5f, rotMinDPS: 12, rotMaxDPS: 20, startDelay: -0.1f,
    createLight: true, createDetail: false, createGlowSingle: true, createGlowEvery: false,
};

FxPart vfx_turret_xplo_parts[] = {
    {FX_FINAL_DEBRIS, &fxparam_fx_turret_debris_grnd},
    {FX_EXPLO_AT_OBJ_CENTER, &fxparam_fx_turret_explo_grnd},
    {FX_LIST_END},
};

FxPart vfx_turret_xplo_parts_3[] = {
    {FX_FINAL_DEBRIS, &fxparam_fx_turret_debris_flt_big_vol},
    {FX_EXPLO_AT_OBJ_CENTER, &fxparam_fx_turret_explo_flt},
    {FX_LIST_END},
};

FxPart vfx_turret_xplo_parts_2[] = {
    {FX_FINAL_DEBRIS, &fxparam_fx_turret_debris_flt_sml_vol},
    {FX_EXPLO_AT_OBJ_CENTER, &fxparam_fx_turret_explo_flt},
    {FX_LIST_END},
};

static const float big_turret_radius = 5.0f;

FxStep vfx_turret_xplo_steps[] = {
    FX_GOTO_IF(FX_IN_FLIGHT, 3), // 0
    FX_START_PARTS(vfx_turret_xplo_parts), // 1
    FX_STOP, // 2
    FX_GOTO_IF_BIGGER(FX_SIZE_OF_OBJECT, big_turret_radius, 6), // 3
    FX_START_PARTS(vfx_turret_xplo_parts_2), // 4
    FX_STOP, // 5
    FX_START_PARTS(vfx_turret_xplo_parts_3), // 6
    FX_STOP, // 7
    FX_END, // 8
};

// VFX_sdcommanddeckXplo, VFX_apcGunTurretXplo, VFX_turretXplo
FxEvent vfx_turret_xplo[] = {{"all", 0, true, {steps: vfx_turret_xplo_steps}}};

const FXPARAM_EXPLO_AT_CLSN_P fxusrprm_ds_deflector_tower_debris_explo = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f},
    diameter: 20.0f, diameterRndAdd: 10.0f, speedScale: 2.0f, speedScaleRndAdd: 0.5f, rotMinDPS: 12, rotMaxDPS: 20, startDelay: 0.0f,
    createLight: true, createDetail: true, createGlowSingle: true,
};

FxPart vfx_dsdeflector_debris_xplo_parts[] = {
    {FX_EXPLO_AT_CLSN_P, &fxusrprm_ds_deflector_tower_debris_explo},
    {FX_LIST_END},
};

FxBranch vfx_dsdeflector_debris_xplo_branches[] = {{0, FX_ALWAYS, vfx_dsdeflector_debris_xplo_parts}};
FxGroup vfx_dsdeflector_debris_xplo_group = {0, 1, vfx_dsdeflector_debris_xplo_branches};
FxEvent vfx_dsdeflector_debris_xplo[] = {{"all", 0, false, {group: &vfx_dsdeflector_debris_xplo_group}}};

const FXPARAM_Debris fxusrprm_ds_deflector_tower_debris = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 60.0f, 0.0f), 300.0f, 1.0f},
    sizeOfPool: 600, numParticlesMin: 550, numParticlesMax: 600, releasePerSecMin: 0.0f, releasePerSecMax: 0.0f, sizeMin: 3.0f,
    sizeMax: 7.0f, emitAngleMax: 60.0f, speedMin: 150.0f, speedMax: 250.0f, lifeTimeMin: 1.0f, lifeTimeMax: 5.0f, gravity: 300.0f,
    spinDegPerSecMin: 0.0f, spinDegPerSecMax: 90.0f, preRollSec: 0.015f, fireSmokeTrailPercentage: 0, fireSmokeParam: 0,
    fireTrailPercentage: 0, fireTrailParam: 0, smokeTrailPercentage: 0, smokeTrailParam: 0, useEmitShape: true, emitRadiusMin: 18.0f,
    emitRadiusMax: 19.0f, emitHeightMin: 60.0f, emitHeightMax: 120.0f, emitOutwardOnly: 1, usesHitSettings: true, endHeight: 0.0f, hitHeight: 20.0f, hitsWhenFalling: 1,
    hitEventName: "VFX_dsdeflectorDebrisXplo", staysAfterHit: 0, fadeOutWhenLifeBelow: 0.5f, lightEmitterCollectRadius: 50.0f,
    speedDecayAfterTime: 100.0f, speedDecayUpToTime: 100.0f, speedDecayMinSpeedThreshold: 100.0f, speedDecayPerSecond: 400.0f,
    speedDecayGravAfterTime: 100.0f, speedDecayGravUpToTime: 100.0f, speedDecayGravMinSpeedThreshold: 100.0f,
    speedDecayGravPerSecond: 400.0f,
};

const FXPARAM_FireBurst fxparam_ds_deflector_tower_burst = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 100.0f, 1.0f}, lod: {{1000.0f, 3000.0f, 5000.0f}},
    sizeOfPool: 96, numParticlesMin: 80, numParticlesMax: 96, releasePerSecMin: 80.0f, releasePerSecMax: 104.0f, emitSpeedMin: 96.0f,
    emitSpeedMax: 144.0f, animTimeScaleMin: 0.35f, animTimeScaleMax: 0.62f, emitSizeMin: 64.0f, emitSizeMax: 96.0f, sizeGrowMin: 0.0f,
    sizeGrowMax: 0.0f, sizeSquishMin: 1.0f, sizeSquishMax: 1.0f, rotMinDPS: 12, rotMaxDPS: 24, emitRadiusMin: 5.0f, emitRadiusMax: 20.0f,
    emitAngleMin: 0.0f, emitAngleMax: 10.0f, emitOutwardOnly: 0, attached: 0, lightRadius: 0.0f, lightSetting: 0,
    emitterMoveDir: VEC3(0.0f, 0.0f, 0.0f), offsetVector: VEC3(0.0f, 60.0f, 0.0f), enableTint: 0, tint: {{0, 0, 0, 0}, {0, 0, 0, 0}},
};

const FXPARAM_EXPLO_AT_OBJ_CENTER fxparam_ds_deflector_tower_explo = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    atBSphereCenter: true, minCount: 1, maxCount: 1, minScatterRadiusScale: 0.0f, maxScatterRadiusScale: 0.0f, minDiameterScale: 4.0f,
    diameterRndAddScale: 0.2f, speedScale: 2.0f, speedScaleRndAdd: 0.5f, rotMinDPS: 0, rotMaxDPS: 0, startDelay: 0.0f, createLight: false,
    createDetail: true, createGlowSingle: true, createGlowEvery: true,
};

FxPart vfx_dsdeflector_xplo_parts[] = {
    {FX_EXPLO_AT_OBJ_CENTER, &fxparam_ds_deflector_tower_explo},
    {FX_FIRE_BURST, &fxparam_ds_deflector_tower_burst},
    {FX_DEBRIS, &fxusrprm_ds_deflector_tower_debris},
    {FX_LIST_END},
};

FxBranch vfx_dsdeflector_xplo_branches[] = {{0, FX_ALWAYS, vfx_dsdeflector_xplo_parts}};
FxGroup vfx_dsdeflector_xplo_group = {0, 1, vfx_dsdeflector_xplo_branches};
FxEvent vfx_dsdeflector_xplo[] = {{"all", 0, false, {group: &vfx_dsdeflector_xplo_group}}};

const FXPARAM_FIRE_SMOKE fxparam_fs_default = {
    pPrio: 0, pProtected: false, pAttached: true, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 50.0f, 1.0f},
    sizeOfPool: 80, numParticlesMin: 100, numParticlesMax: 300, releasePerSecMin: 100.0f, releasePerSecMax: 100.0f, lightRadius: 15.0f,
    lightSetting: 0, emitRadiusMin: 0.0f, emitRadiusMax: 0.0f, emitAngleMin: 0.0f, emitAngleMax: 0.0f, emitOutwardOnly: 0,
    emitSpeedMin: 1.0f, emitSpeedMax: 1.0f, emitSizeMin: 6.0f, emitSizeMax: 6.0f, sizeSquishMin: 0.8f, sizeSquishMax: 1.2f, rotMinDPS: 12,
    rotMaxDPS: 20, fireAnimTimeScaleMin: 3.0f, fireAnimTimeScaleMax: 3.0f, fireSizeGrowMin: 0.0f, fireSizeGrowMax: 0.0f,
    fireTint: {{255, 230, 230, 255}, {230, 230, 230, 255}}, smokeAnimTimeScaleMin: 2.0f, smokeAnimTimeScaleMax: 2.0f,
    smokeSizeGrowMin: 0.4f, smokeSizeGrowMax: 0.8f, smokeSizeAscendMin: 0.0f, smokeSizeAscendMax: 0.0f,
    smokeTintS: {{120, 120, 120, 0}, {80, 80, 80, 0}}, smokeTintE: {{32, 32, 32, 0}, {0, 0, 0, 0}}, smokeTintSpeedMin: 6.0f,
    smokeTintSpeedMax: 6.0f, smokeAlphaMin: 128, smokeAlphaMax: 200, smokeAlphaFadeSpeedMin: 200.0f, smokeAlphaFadeSpeedMax: 200.0f,
    renderExploFirstFrame: 4.0f, renderExploTransitionFrame: 14.0f, renderExploLastFrame: 32.0f, renderSmokeTransitionScale: 0.7f,
};

const FXPARAM_FIRE_SMOKE fxparam_fs_thin = {
    pPrio: 0, pProtected: false, pAttached: true, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 22.0f, 1.0f},
    sizeOfPool: 64, numParticlesMin: 100, numParticlesMax: 200, releasePerSecMin: 70.0f, releasePerSecMax: 70.0f, lightRadius: 25.0f,
    lightSetting: 0, emitRadiusMin: 0.0f, emitRadiusMax: 0.0f, emitAngleMin: 0.0f, emitAngleMax: 0.0f, emitOutwardOnly: 0,
    emitSpeedMin: 0.0f, emitSpeedMax: 0.0f, emitSizeMin: 2.0f, emitSizeMax: 2.0f, sizeSquishMin: 0.8f, sizeSquishMax: 1.2f, rotMinDPS: 12,
    rotMaxDPS: 20, fireAnimTimeScaleMin: 2.0f, fireAnimTimeScaleMax: 2.0f, fireSizeGrowMin: 0.0f, fireSizeGrowMax: 0.0f,
    fireTint: {{255, 230, 230, 255}, {230, 230, 230, 255}}, smokeAnimTimeScaleMin: 2.0f, smokeAnimTimeScaleMax: 2.0f,
    smokeSizeGrowMin: 0.4f, smokeSizeGrowMax: 0.8f, smokeSizeAscendMin: 0.0f, smokeSizeAscendMax: 0.0f,
    smokeTintS: {{120, 120, 120, 0}, {80, 80, 80, 0}}, smokeTintE: {{32, 32, 32, 0}, {0, 0, 0, 0}}, smokeTintSpeedMin: 6.0f,
    smokeTintSpeedMax: 6.0f, smokeAlphaMin: 128, smokeAlphaMax: 200, smokeAlphaFadeSpeedMin: 200.0f, smokeAlphaFadeSpeedMax: 200.0f,
    renderExploFirstFrame: 4.0f, renderExploTransitionFrame: 14.0f, renderExploLastFrame: 32.0f, renderSmokeTransitionScale: 0.7f,
};

const FXPARAM_FIRE_SMOKE fxparam_fs_red = {
    pPrio: 0, pProtected: false, pAttached: true, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 22.0f, 1.0f},
    sizeOfPool: 64, numParticlesMin: 30, numParticlesMax: 30, releasePerSecMin: 70.0f, releasePerSecMax: 70.0f, lightRadius: 25.0f,
    lightSetting: 0, emitRadiusMin: 0.0f, emitRadiusMax: 0.0f, emitAngleMin: 0.0f, emitAngleMax: 0.0f, emitOutwardOnly: 0,
    emitSpeedMin: 0.0f, emitSpeedMax: 0.0f, emitSizeMin: 5.0f, emitSizeMax: 5.0f, sizeSquishMin: 0.8f, sizeSquishMax: 1.2f, rotMinDPS: 12,
    rotMaxDPS: 20, fireAnimTimeScaleMin: 3.0f, fireAnimTimeScaleMax: 3.0f, fireSizeGrowMin: 40.0f, fireSizeGrowMax: 40.0f,
    fireTint: {{251, 238, 0, 255}, {230, 230, 230, 255}}, smokeAnimTimeScaleMin: 2.0f, smokeAnimTimeScaleMax: 2.0f, smokeSizeGrowMin: 0.4f,
    smokeSizeGrowMax: 0.8f, smokeSizeAscendMin: 0.0f, smokeSizeAscendMax: 0.0f, smokeTintS: {{120, 120, 120, 0}, {80, 80, 80, 0}},
    smokeTintE: {{32, 32, 32, 0}, {0, 0, 0, 0}}, smokeTintSpeedMin: 6.0f, smokeTintSpeedMax: 6.0f, smokeAlphaMin: 128, smokeAlphaMax: 200,
    smokeAlphaFadeSpeedMin: 200.0f, smokeAlphaFadeSpeedMax: 200.0f, renderExploFirstFrame: 4.0f, renderExploTransitionFrame: 14.0f,
    renderExploLastFrame: 32.0f, renderSmokeTransitionScale: 0.7f,
};

const void *bak_mis_t_deb01_choices[] = {
    &fxparam_fs_default, &fxparam_fs_thin, &fxparam_fs_red,
};

FxChoice bak_mis_t_deb01_choice = {3, 1, 3, bak_mis_t_deb01_choices};

const FXPARAM_FinalDebris fxparam_bak_mis_t_deb01 = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f},
    sizeOfPool: 20, preRollSec: 0.0f, shapeDebris: true, numToEmitMin: 10, numToEmitMax: 10, releasePerSecMin: 0.0f,
    releasePerSecMax: 0.0f, emitRadiusMin: 0.0f, emitRadiusMax: 0.22f, emitHeightMin: 0.0f, emitHeightMax: 0.2f, emitOutwardOnly: true,
    particleVolumeInM3: 0.01f, sizeUpscaleMax: 1.0f, minOf1perVolume: true, subMatrixName: 0, size: 1.2f, sizeMinMul: 2, sizeMaxMul: 3,
    emitAngleMin: 0.0f, emitAngleMax: 180.0f, parentObjSpeedScale: 1.0f, speed: 30.0f, speedMinMul: 4, speedMaxMul: 6, lifeTimeMin: 5.0f,
    lifeTimeMax: 10.0f, spinBySpeedScale: 0.0f, spinDegPerSecMin: 400.0f, spinDegPerSecMax: 600.0f, gravity: 180.0f, verticalBoost: 8.0f,
    verticalBoostMinMul: 2, verticalBoostMaxMul: 4, speedDecayAfterTime: 0.1f, speedDecayUpToTime: 1.5f,
    speedDecayMinSpeedThreshold: 20.0f, speedDecayPerSecond: 500.0f, speedDecayGravAfterTime: 0.1f, speedDecayGravUpToTime: 4.0f,
    speedDecayGravMinSpeedThreshold: 100.0f, speedDecayGravPerSecond: 450.0f, fadeOutWhenLifeBelow: 0.5f,
    lightEmitterCollectRadius: 200.0f, Odds_MtlLrgRound: 10, Odds_MtlLrgTwist: 10, Odds_MtlSmlRound: 0, Odds_MtlSmlTwist: 0,
    Odds_StnSmlRound: 0, Odds_StnMedRound: 0, Odds_StnLrgRound: 0, collWith3do: true, bounceEvery: 1, minBounces: 1, maxBounces: 3,
    dieAfterBounce: false, bounceFrictionScale: 0.25f, bounceSpinDecay: 0.3f, triggerDefaultEvent: false, hitEventName: 0,
    createMarks: false, markType: 0, markScale: 0.5f, markColorA: {160, 160, 160, 200}, markColorB: {200, 200, 200, 200},
    markDuration: 20.0f, enableTint: false, useHMapColorAtEmitPos: false, baseColor: {255, 255, 255, 255}, col_HUE_percentage: 0.01f,
    col_SAT_percentageMin: 0.1f, col_SAT_percentageMax: 0.1f, col_BRI_percentageMin: 0.05f, col_BRI_percentageMax: 0.05f,
    fireSmokeTrailPercentage: 30, fireSmokeParam: FX_ONE_OF(bak_mis_t_deb01_choice), fireTrailPercentage: 0, fireTrailParam: 0,
    smokeTrailPercentage: 0, smokeTrailParam: 0,
};

const FXPARAM_FinalDebris fxparam_bak_mis_t_deb02 = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f},
    sizeOfPool: 16, preRollSec: 0.0f, shapeDebris: true, numToEmitMin: 10, numToEmitMax: 10, releasePerSecMin: 0.0f,
    releasePerSecMax: 0.0f, emitRadiusMin: 0.0f, emitRadiusMax: 0.22f, emitHeightMin: 0.0f, emitHeightMax: 0.2f, emitOutwardOnly: true,
    particleVolumeInM3: 0.01f, sizeUpscaleMax: 1.0f, minOf1perVolume: true, subMatrixName: 0, size: 1.0f, sizeMinMul: 2, sizeMaxMul: 5,
    emitAngleMin: 0.0f, emitAngleMax: 180.0f, parentObjSpeedScale: 1.0f, speed: 40.0f, speedMinMul: 2, speedMaxMul: 3, lifeTimeMin: 8.0f,
    lifeTimeMax: 15.0f, spinBySpeedScale: 0.0f, spinDegPerSecMin: 300.0f, spinDegPerSecMax: 700.0f, gravity: 100.0f, verticalBoost: 4.0f,
    verticalBoostMinMul: 3, verticalBoostMaxMul: 6, speedDecayAfterTime: 0.1f, speedDecayUpToTime: 1.5f,
    speedDecayMinSpeedThreshold: 50.0f, speedDecayPerSecond: 550.0f, speedDecayGravAfterTime: 0.1f, speedDecayGravUpToTime: 1.5f,
    speedDecayGravMinSpeedThreshold: 80.0f, speedDecayGravPerSecond: 250.0f, fadeOutWhenLifeBelow: 0.5f, lightEmitterCollectRadius: 200.0f,
    Odds_MtlLrgRound: 8, Odds_MtlLrgTwist: 10, Odds_MtlSmlRound: 2, Odds_MtlSmlTwist: 6, Odds_StnSmlRound: 0, Odds_StnMedRound: 0,
    Odds_StnLrgRound: 0, collWith3do: true, bounceEvery: 1, minBounces: 2, maxBounces: 4, dieAfterBounce: false,
    bounceFrictionScale: 0.25f, bounceSpinDecay: 0.9f, triggerDefaultEvent: false, hitEventName: 0, createMarks: true, markType: 0,
    markScale: 0.5f, markColorA: {160, 160, 160, 200}, markColorB: {200, 200, 200, 200}, markDuration: 20.0f, enableTint: false,
    useHMapColorAtEmitPos: false, baseColor: {255, 255, 255, 255}, col_HUE_percentage: 0.01f, col_SAT_percentageMin: 0.1f,
    col_SAT_percentageMax: 0.1f, col_BRI_percentageMin: 0.05f, col_BRI_percentageMax: 0.05f, fireSmokeTrailPercentage: 35,
    fireSmokeParam: FX_ONE_OF(bak_mis_t_deb01_choice), fireTrailPercentage: 0, fireTrailParam: 0, smokeTrailPercentage: 0,
    smokeTrailParam: 0,
};

const FXPARAM_EXPLO_AT_OBJ_CENTER fxparam_bak_misl_tow_explo = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    atBSphereCenter: true, minCount: 2, maxCount: 4, minScatterRadiusScale: 0.1f, maxScatterRadiusScale: 0.3f, minDiameterScale: 6.5f,
    diameterRndAddScale: 4.0f, speedScale: 1.0f, speedScaleRndAdd: 0.5f, rotMinDPS: 12, rotMaxDPS: 20, startDelay: -0.1f,
    createLight: true, createDetail: false, createGlowSingle: true, createGlowEvery: false,
};

FxPart vfx_bakuramistow_xplo_parts_1[] = {
    {FX_FINAL_DEBRIS, &fxparam_bak_mis_t_deb01},
    {FX_EXPLO_AT_OBJ_CENTER, &fxparam_bak_misl_tow_explo},
    {FX_EXPLO_LIGHT, &fxg_light_medium_flt},
    {FX_LIST_END},
};

FxPart vfx_bakuramistow_xplo_parts_2[] = {
    {FX_FINAL_DEBRIS, &fxparam_bak_mis_t_deb02},
    {FX_EXPLO_AT_OBJ_CENTER, &fxparam_bak_misl_tow_explo},
    {FX_EXPLO_LIGHT, &fxg_light_medium_flt},
    {FX_LIST_END},
};

FxBranch vfx_bakuramistow_xplo_branches[] = {
    {0, 50, vfx_bakuramistow_xplo_parts_1},
    {0, 50, vfx_bakuramistow_xplo_parts_2},
};

FxGroup vfx_bakuramistow_xplo_group = {0, 2, vfx_bakuramistow_xplo_branches};

// VFX_academyaabuildingturretXplo, VFX_bakuramistowXplo
FxEvent vfx_bakuramistow_xplo[] = {{"all", 0, false, {group: &vfx_bakuramistow_xplo_group}}};

const FXPARAM_ScorchMark fxparam_tripod_xplo_scorch_mark = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    type: 0, stMode: false, gndScaleXmin: 3.0f, gndScaleXmax: 4.0f, gndScaleZmin: 3.0f, gndScaleZmax: 4.0f, gndRaiseY: 0.1f,
    gndMinAlpha: 180, gndMaxAlpha: 200, gndColor: {54, 53, 53, 2}, gndLifeTime: 15.0f, fltScaleXmin: 4.0f, fltScaleXmax: 5.0f,
    fltScaleZmin: 4.0f, fltScaleZmax: 5.0f, fltRaiseY: 0.5f, fltMinAlpha: 180, fltMaxAlpha: 200, fltColor: {54, 53, 53, 2},
    fltLifeTime: 6.0f, maxRndRotate: 180.0f,
};

const FXPARAM_EXPLO_AT_OBJ_CENTER fxparam_tripod_xplo_grnd = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    atBSphereCenter: true, minCount: 1, maxCount: 2, minScatterRadiusScale: 0.0f, maxScatterRadiusScale: 0.0f, minDiameterScale: 10.0f,
    diameterRndAddScale: 1.0f, speedScale: 1.0f, speedScaleRndAdd: 0.0f, rotMinDPS: 12, rotMaxDPS: 20, startDelay: -0.1f,
    createLight: true, createDetail: false, createGlowSingle: true, createGlowEvery: false,
};

const FXPARAM_EXPLO_AT_OBJ_CENTER fxparam_tripod_xplo_flt = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    atBSphereCenter: true, minCount: 1, maxCount: 2, minScatterRadiusScale: 0.0f, maxScatterRadiusScale: 0.0f, minDiameterScale: 10.0f,
    diameterRndAddScale: 1.0f, speedScale: 1.0f, speedScaleRndAdd: 0.0f, rotMinDPS: 12, rotMaxDPS: 20, startDelay: -0.1f,
    createLight: true, createDetail: false, createGlowSingle: true, createGlowEvery: false,
};

FxPart vfx_imptripod_xplo_flight_parts[] = {
    {FX_EXPLO_AT_OBJ_CENTER, &fxparam_tripod_xplo_flt},
    {FX_SCORCH_MARK, &fxparam_tripod_xplo_scorch_mark},
    {FX_LIST_END},
};

FxBranch vfx_imptripod_xplo_flight_branches[] = {{0, FX_ALWAYS, vfx_imptripod_xplo_flight_parts}};
FxGroup vfx_imptripod_xplo_flight_group = {0, 1, vfx_imptripod_xplo_flight_branches};

FxPart vfx_imptripod_xplo_ground_parts[] = {
    {FX_EXPLO_AT_OBJ_CENTER, &fxparam_tripod_xplo_grnd},
    {FX_SCORCH_MARK, &fxparam_tripod_xplo_scorch_mark},
    {FX_LIST_END},
};

FxBranch vfx_imptripod_xplo_ground_branches[] = {{0, FX_ALWAYS, vfx_imptripod_xplo_ground_parts}};
FxGroup vfx_imptripod_xplo_ground_group = {0, 1, vfx_imptripod_xplo_ground_branches};

FxStep vfx_imptripod_xplo_steps[] = {
    FX_START_IF(FX_IN_FLIGHT, vfx_imptripod_xplo_flight_group, vfx_imptripod_xplo_ground_group),
    FX_STOP,
    FX_END,
};

// VFX_tripodcarryXplo, VFX_imptripodXplo, VFX_rebeltripodXplo
FxEvent vfx_imptripod_xplo[] = {{"all", 0, true, {steps: vfx_imptripod_xplo_steps}}};

const FXPARAM_FinalDebris fxp_ndeb1_ds2_turret_explo_flt = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f},
    sizeOfPool: 32, preRollSec: 0.0f, shapeDebris: true, numToEmitMin: 16, numToEmitMax: 32, releasePerSecMin: 0.0f,
    releasePerSecMax: 0.0f, emitRadiusMin: 0.0f, emitRadiusMax: 0.0f, emitHeightMin: 0.0f, emitHeightMax: 0.2f, emitOutwardOnly: true,
    particleVolumeInM3: 0.01f, sizeUpscaleMax: 1.0f, minOf1perVolume: true, subMatrixName: 0, size: 1.0f, sizeMinMul: 2, sizeMaxMul: 5,
    emitAngleMin: 0.0f, emitAngleMax: 90.0f, parentObjSpeedScale: 1.0f, speed: 80.0f, speedMinMul: 2, speedMaxMul: 3, lifeTimeMin: 1.0f,
    lifeTimeMax: 3.0f, spinBySpeedScale: 0.0f, spinDegPerSecMin: 500.0f, spinDegPerSecMax: 700.0f, gravity: 200.0f, verticalBoost: 4.0f,
    verticalBoostMinMul: 3, verticalBoostMaxMul: 6, speedDecayAfterTime: 0.1f, speedDecayUpToTime: 1.5f,
    speedDecayMinSpeedThreshold: 50.0f, speedDecayPerSecond: 550.0f, speedDecayGravAfterTime: 0.1f, speedDecayGravUpToTime: 10.0f,
    speedDecayGravMinSpeedThreshold: 160.0f, speedDecayGravPerSecond: 1000.0f, fadeOutWhenLifeBelow: 0.5f,
    lightEmitterCollectRadius: 200.0f, Odds_MtlLrgRound: 8, Odds_MtlLrgTwist: 10, Odds_MtlSmlRound: 0, Odds_MtlSmlTwist: 0,
    Odds_StnSmlRound: 0, Odds_StnMedRound: 0, Odds_StnLrgRound: 0, collWith3do: false, bounceEvery: 1, minBounces: 2, maxBounces: 4,
    dieAfterBounce: true, bounceFrictionScale: 0.25f, bounceSpinDecay: 0.9f, triggerDefaultEvent: false, hitEventName: 0,
    createMarks: false, markType: 0, markScale: 0.5f, markColorA: {160, 160, 160, 200}, markColorB: {200, 200, 200, 200},
    markDuration: 20.0f, enableTint: false, useHMapColorAtEmitPos: false, baseColor: {255, 255, 255, 255}, col_HUE_percentage: 0.01f,
    col_SAT_percentageMin: 0.1f, col_SAT_percentageMax: 0.1f, col_BRI_percentageMin: 0.05f, col_BRI_percentageMax: 0.05f,
    fireSmokeTrailPercentage: 0, fireSmokeParam: 0, fireTrailPercentage: 0, fireTrailParam: 0, smokeTrailPercentage: 0, smokeTrailParam: 0,
};

const FXPARAM_FinalDebris fxp_ndeb2_ds2_turret_explo_flt = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f},
    sizeOfPool: 32, preRollSec: 0.0f, shapeDebris: true, numToEmitMin: 16, numToEmitMax: 32, releasePerSecMin: 0.0f,
    releasePerSecMax: 0.0f, emitRadiusMin: 0.0f, emitRadiusMax: 0.0f, emitHeightMin: 0.0f, emitHeightMax: 0.2f, emitOutwardOnly: true,
    particleVolumeInM3: 0.01f, sizeUpscaleMax: 1.0f, minOf1perVolume: true, subMatrixName: 0, size: 1.0f, sizeMinMul: 4, sizeMaxMul: 8,
    emitAngleMin: 5.0f, emitAngleMax: 80.0f, parentObjSpeedScale: 1.0f, speed: 25.0f, speedMinMul: 2, speedMaxMul: 4, lifeTimeMin: 1.0f,
    lifeTimeMax: 3.0f, spinBySpeedScale: 0.0f, spinDegPerSecMin: 400.0f, spinDegPerSecMax: 500.0f, gravity: 150.0f, verticalBoost: 4.0f,
    verticalBoostMinMul: 3, verticalBoostMaxMul: 6, speedDecayAfterTime: 0.1f, speedDecayUpToTime: 1.5f,
    speedDecayMinSpeedThreshold: 50.0f, speedDecayPerSecond: 550.0f, speedDecayGravAfterTime: 0.1f, speedDecayGravUpToTime: 10.0f,
    speedDecayGravMinSpeedThreshold: 250.0f, speedDecayGravPerSecond: 250.0f, fadeOutWhenLifeBelow: 0.5f,
    lightEmitterCollectRadius: 200.0f, Odds_MtlLrgRound: 0, Odds_MtlLrgTwist: 0, Odds_MtlSmlRound: 4, Odds_MtlSmlTwist: 10,
    Odds_StnSmlRound: 0, Odds_StnMedRound: 0, Odds_StnLrgRound: 0, collWith3do: false, bounceEvery: 1, minBounces: 1, maxBounces: 2,
    dieAfterBounce: true, bounceFrictionScale: 0.3f, bounceSpinDecay: 0.9f, triggerDefaultEvent: false, hitEventName: 0,
    createMarks: false, markType: 0, markScale: 0.5f, markColorA: {160, 160, 160, 200}, markColorB: {200, 200, 200, 200},
    markDuration: 20.0f, enableTint: false, useHMapColorAtEmitPos: false, baseColor: {255, 255, 255, 255}, col_HUE_percentage: 0.01f,
    col_SAT_percentageMin: 0.1f, col_SAT_percentageMax: 0.1f, col_BRI_percentageMin: 0.05f, col_BRI_percentageMax: 0.05f,
    fireSmokeTrailPercentage: 0, fireSmokeParam: 0, fireTrailPercentage: 0, fireTrailParam: 0, smokeTrailPercentage: 0, smokeTrailParam: 0,
};

const FXPARAM_EXPLO_CLUSTER fxp_x_ds2_turret_explo_flt = {
    pPrio: 0, pProtected: false, pAttached: true, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    useObjPos: false, useClsnP: false, useObjBSphere: true, usePropertyName: 0, minCount: 4, maxCount: 4, radius: 0.1f, radiusMinMul: 7,
    radiusMaxMul: 9, scatterShape: VEC3(0.5f, 1.0f, 0.5f), useUpperSphereHalfOnly: false, sizeRadRelative: true, size: 0.5f, sizeMinMul: 2,
    sizeMaxMul: 4, animSpeed: 8.0f, animSpeedMinMul: 4, animSpeedMaxMul: 5, rotate: 3.0f, rotateMinMul: 1, rotateMaxMul: 3,
    rndDelay: -3.0f, rndDelayMinMul: 1, rndDelayMaxMul: 1, firstAtCenter: true, firstExtraScale: 2.0f, firstFrameOffset: 3.0f,
    firstDisplace: VEC3(0.0f, 0.0f, 0.0f), createLight: true, createLightEvery: false, createDetail: false, createDetailEvery: false,
    createGlow: true, createGlowEvery: false, glowScale: 5.0f,
};

const FXPARAM_ExploLight fxp_l_ds2_turret_explo_flt = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    localOffset: VEC3(0.0f, 0.0f, 0.0f), radius: 300.0f, totalTimeMin: 0.8f, totalTimeMax: 0.8f, fadeBeforeEndMin: 0.2f,
    fadeBeforeEndMax: 0.2f, defaultPalette: 1, defaultModPalette: 0, modulationSpeed: 0.0f, numColors: 0,
    colors: {
        {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150},
        {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150},
        {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150},
    },
};

FxPart vfx_dsturret_xplo_parts_1[] = {
    {FX_FINAL_DEBRIS, &fxp_ndeb1_ds2_turret_explo_flt},
    {FX_FIRE_BURST_SHAPE, &fxg_fbs_small_01_flt},
    {FX_EXPLO_CLUSTER, &fxp_x_ds2_turret_explo_flt},
    {FX_EXPLO_LIGHT, &fxp_l_ds2_turret_explo_flt},
    {FX_LIST_END},
};

FxPart vfx_dsturret_xplo_parts_2[] = {
    {FX_FINAL_DEBRIS, &fxp_ndeb2_ds2_turret_explo_flt},
    {FX_FIRE_BURST_SHAPE, &fxg_fbs_small_02_flt},
    {FX_EXPLO_CLUSTER, &fxp_x_ds2_turret_explo_flt},
    {FX_EXPLO_LIGHT, &fxp_l_ds2_turret_explo_flt},
    {FX_LIST_END},
};

FxBranch vfx_dsturret_xplo_branches[] = {
    {0, 50, vfx_dsturret_xplo_parts_1},
    {0, 50, vfx_dsturret_xplo_parts_2},
};

FxGroup vfx_dsturret_xplo_group = {0, 2, vfx_dsturret_xplo_branches};

// VFX_ds2turretXplo, VFX_dsturretXplo
FxEvent vfx_dsturret_xplo[] = {{"all", 0, false, {group: &vfx_dsturret_xplo_group}}};

const FXPARAM_FinalDebris fxp_sd_ion_explo_debris = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f},
    sizeOfPool: 32, preRollSec: 0.0f, shapeDebris: true, numToEmitMin: 16, numToEmitMax: 32, releasePerSecMin: 0.0f,
    releasePerSecMax: 0.0f, emitRadiusMin: 0.0f, emitRadiusMax: 0.0f, emitHeightMin: 0.0f, emitHeightMax: 0.2f, emitOutwardOnly: true,
    particleVolumeInM3: 0.01f, sizeUpscaleMax: 1.0f, minOf1perVolume: true, subMatrixName: 0, size: 1.0f, sizeMinMul: 4, sizeMaxMul: 8,
    emitAngleMin: 5.0f, emitAngleMax: 80.0f, parentObjSpeedScale: 1.0f, speed: 25.0f, speedMinMul: 2, speedMaxMul: 4, lifeTimeMin: 5.0f,
    lifeTimeMax: 8.0f, spinBySpeedScale: 0.0f, spinDegPerSecMin: 400.0f, spinDegPerSecMax: 500.0f, gravity: 150.0f, verticalBoost: 4.0f,
    verticalBoostMinMul: 3, verticalBoostMaxMul: 6, speedDecayAfterTime: 0.1f, speedDecayUpToTime: 1.5f,
    speedDecayMinSpeedThreshold: 50.0f, speedDecayPerSecond: 550.0f, speedDecayGravAfterTime: 0.1f, speedDecayGravUpToTime: 10.0f,
    speedDecayGravMinSpeedThreshold: 250.0f, speedDecayGravPerSecond: 250.0f, fadeOutWhenLifeBelow: 0.5f,
    lightEmitterCollectRadius: 200.0f, Odds_MtlLrgRound: 0, Odds_MtlLrgTwist: 0, Odds_MtlSmlRound: 4, Odds_MtlSmlTwist: 10,
    Odds_StnSmlRound: 0, Odds_StnMedRound: 0, Odds_StnLrgRound: 0, collWith3do: false, bounceEvery: 1, minBounces: 1, maxBounces: 2,
    dieAfterBounce: true, bounceFrictionScale: 0.3f, bounceSpinDecay: 0.9f, triggerDefaultEvent: false, hitEventName: 0,
    createMarks: false, markType: 0, markScale: 0.5f, markColorA: {160, 160, 160, 200}, markColorB: {200, 200, 200, 200},
    markDuration: 20.0f, enableTint: false, useHMapColorAtEmitPos: false, baseColor: {255, 255, 255, 255}, col_HUE_percentage: 0.01f,
    col_SAT_percentageMin: 0.1f, col_SAT_percentageMax: 0.1f, col_BRI_percentageMin: 0.05f, col_BRI_percentageMax: 0.05f,
    fireSmokeTrailPercentage: 0, fireSmokeParam: 0, fireTrailPercentage: 0, fireTrailParam: 0, smokeTrailPercentage: 0, smokeTrailParam: 0,
};

const FXPARAM_EXPLO_CLUSTER fxp_sd_ion_explo_explo = {
    pPrio: 0, pProtected: false, pAttached: true, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    useObjPos: false, useClsnP: false, useObjBSphere: true, usePropertyName: 0, minCount: 4, maxCount: 4, radius: 0.1f, radiusMinMul: 7,
    radiusMaxMul: 9, scatterShape: VEC3(0.5f, 1.0f, 0.5f), useUpperSphereHalfOnly: false, sizeRadRelative: true, size: 0.5f, sizeMinMul: 2,
    sizeMaxMul: 4, animSpeed: 8.0f, animSpeedMinMul: 4, animSpeedMaxMul: 5, rotate: 3.0f, rotateMinMul: 1, rotateMaxMul: 3,
    rndDelay: -3.0f, rndDelayMinMul: 1, rndDelayMaxMul: 1, firstAtCenter: true, firstExtraScale: 2.0f, firstFrameOffset: 3.0f,
    firstDisplace: VEC3(0.0f, 0.0f, 0.0f), createLight: true, createLightEvery: false, createDetail: false, createDetailEvery: false,
    createGlow: true, createGlowEvery: false, glowScale: 5.0f,
};

const FXPARAM_ExploLight fxp_sd_ion_explo_light = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    localOffset: VEC3(0.0f, 0.0f, 0.0f), radius: 300.0f, totalTimeMin: 0.8f, totalTimeMax: 0.8f, fadeBeforeEndMin: 0.2f,
    fadeBeforeEndMax: 0.2f, defaultPalette: 1, defaultModPalette: 0, modulationSpeed: 0.0f, numColors: 0,
    colors: {
        {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150},
        {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150},
        {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150},
    },
};

const FXPARAM_FireBurst fxp_sd_ion_explo_fire = {
    pPrio: 0, pProtected: true, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f}, lod: {{2500.0f, 4000.0f, 9000.0f}},
    sizeOfPool: 64, numParticlesMin: -1, numParticlesMax: 0, releasePerSecMin: 40.0f, releasePerSecMax: 52.0f, emitSpeedMin: 8.0f,
    emitSpeedMax: 12.0f, animTimeScaleMin: 0.6f, animTimeScaleMax: 1.0f, emitSizeMin: 16.0f, emitSizeMax: 22.0f, sizeGrowMin: 0.0f,
    sizeGrowMax: 0.0f, sizeSquishMin: 0.8f, sizeSquishMax: 1.2f, rotMinDPS: 12, rotMaxDPS: 40, emitRadiusMin: 0.0f, emitRadiusMax: 14.0f,
    emitAngleMin: 0.0f, emitAngleMax: 10.0f, emitOutwardOnly: 0, attached: 0, lightRadius: 30.0f, lightSetting: 0,
    emitterMoveDir: VEC3(0.0f, 0.0f, 0.0f), offsetVector: VEC3(0.0f, 0.0f, 0.0f), enableTint: 0, tint: {{0, 0, 0, 0}, {0, 0, 0, 0}},
};

const FXPARAM_FireBurst fxp_sd_ion_explo_fire_gnd = {
    pPrio: 0, pProtected: true, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f}, lod: {{2500.0f, 4000.0f, 9000.0f}},
    sizeOfPool: 64, numParticlesMin: -1, numParticlesMax: 0, releasePerSecMin: 40.0f, releasePerSecMax: 52.0f, emitSpeedMin: 8.0f,
    emitSpeedMax: 12.0f, animTimeScaleMin: 0.6f, animTimeScaleMax: 1.0f, emitSizeMin: 16.0f, emitSizeMax: 22.0f, sizeGrowMin: 0.0f,
    sizeGrowMax: 0.0f, sizeSquishMin: 0.8f, sizeSquishMax: 1.2f, rotMinDPS: 12, rotMaxDPS: 40, emitRadiusMin: 0.0f, emitRadiusMax: 22.0f,
    emitAngleMin: 0.0f, emitAngleMax: 10.0f, emitOutwardOnly: 0, attached: 0, lightRadius: 30.0f, lightSetting: 0,
    emitterMoveDir: VEC3(0.0f, 0.0f, 0.0f), offsetVector: VEC3(0.0f, 0.0f, 0.0f), enableTint: 0, tint: {{0, 0, 0, 0}, {0, 0, 0, 0}},
};

FxPart vfx_sd_ioncannon_xplo_parts[] = {
    {FX_IGNORE_LIMITS},
    {FX_FINAL_DEBRIS, &fxp_sd_ion_explo_debris},
    {FX_EXPLO_CLUSTER, &fxp_sd_ion_explo_explo},
    {FX_EXPLO_LIGHT, &fxp_sd_ion_explo_light},
    {FX_FIRE_BURST, &fxp_sd_ion_explo_fire},
    {FX_KEEP_LIMITS},
    {FX_LIST_END},
};

FxBranch vfx_sd_ioncannon_xplo_branches[] = {{0, FX_ALWAYS, vfx_sd_ioncannon_xplo_parts}};
FxGroup vfx_sd_ioncannon_xplo_group = {0, 1, vfx_sd_ioncannon_xplo_branches};

FxPart vfx_sd_ioncannon_xplo_kothlis_parts[] = {
    {FX_IGNORE_LIMITS},
    {FX_FINAL_DEBRIS, &fxp_sd_ion_explo_debris},
    {FX_EXPLO_CLUSTER, &fxp_sd_ion_explo_explo},
    {FX_FIRE_BURST, &fxp_sd_ion_explo_fire_gnd},
    {FX_KEEP_LIMITS},
    {FX_LIST_END},
};

FxBranch vfx_sd_ioncannon_xplo_kothlis_branches[] = {{0, FX_ALWAYS, vfx_sd_ioncannon_xplo_kothlis_parts}};
FxGroup vfx_sd_ioncannon_xplo_kothlis_group = {0, 1, vfx_sd_ioncannon_xplo_kothlis_branches};

FxEvent vfx_sd_ioncannon_xplo[] = {
    {"lvl_coop_06_Kothlis", 0, false, {group: &vfx_sd_ioncannon_xplo_kothlis_group}},
    {"all", 0, false, {group: &vfx_sd_ioncannon_xplo_group}},
};

const FXPARAM_Smoke fxparam_probe_droid_smoke_trail_flt = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f}, lod: {{1000.0f, 1000.0f, 1000.0f}},
    startsAtHit: false, isUpright: 1, blend: true, additiveBlend: 0, sizeOfPool: 96, numParticles: 200, preRollSec: 0.0f, emitRadiusMin: 0.1f,
    emitRadiusMax: 0.3f, emitAngleMin: 0.0f, emitAngleMax: 30.0f, releasePerSec: 200.0f, releasePerSecVariation: 0.0f,
    releaseDecrease: 0.0f, releaseDecreaseVariation: 0.0f, lifeTime: 0.0f, lifeTimeVariation: 0.0f, size: 0.5f, sizeVariation: 0.0f,
    sizeScale: 1.0f, sizeScaleGrow: 0.0f, endSize: 1.0f, endSizeVariation: 0.0f, sizeSquish: 0.8f, unk_9c: 1.2f, speed: 2.0f, speedVariation: 0.0f,
    riseMin: 0.0f, riseMax: 0.0f, frameSpeed: 0.0f, frameSpeedVariation: 0.0f, rotMinDPS: 12, rotMaxDPS: 20, alphaDecrease: 300.0f, stopsLoopingEarly: 0,
    colors: {{32, 32, 32, 160}, {64, 64, 64, 210}}, withHeat: 0, useOffset: false, attachOffset: VEC3(0.0f, 0.0f, 0.0f), attachPartName: 0,
    attachToObject: true, stopsWithoutOwner: 1,
};

const FXPARAM_ShapeDebris fxusrprm_probe_droid_debris_knockout_flt = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 6.0f, 1.0f},
    sizeOfPool: 8, usesSmallModels: 1, particleVolumeInM3: 0.005f, sizeUpscaleMax: 1.0f, minOf1perVolume: 0, size: 0.1f, sizeMinMul: 3, sizeMaxMul: 4, verticalBoostMin: 6.0f,
    verticalBoostMax: 1.0f, gravity: 40.0f, parentObjSpeedScale: 0.8f, speedMin: 2.0f, speedMax: 10.0f, lifeTimeMin: 5.0f, lifeTimeRndAdd: 8.0f,
    spinBySpeed: 0, spinDegPerSecMin: 100.0f, spinDegPerSecMax: 200.0f, unk_7c: 0, fireSmokeTrailPercentage: 0, fireSmokeParam: 0,
    fireTrailPercentage: 0, fireTrailParam: 0, smokeTrailPercentage: 0, smokeTrailParam: 0, fadeOutWhenLifeBelow: 0.5f,
    lightEmitterCollectRadius: 200.0f, speedDecayAfterTime: 100.0f, speedDecayUpToTime: 100.0f, speedDecayMinSpeedThreshold: 100.0f,
    speedDecayPerSecond: 0.1f, speedDecayGravAfterTime: 100.0f, speedDecayGravUpToTime: 100.0f, speedDecayGravMinSpeedThreshold: 100.0f,
    speedDecayGravPerSecond: 0.1f, collWith3do: false, bounceEvery: 1, minBounces: 1, maxBounces: 1, bounceFrictionScale: 0.1f,
    bounceSpinDecay: 0.9f, createMarks: true, markType: true, markScale: 1.0f, markColors: {{0, 0, 0, 200}, {0, 0, 0, 200}}, markDuration: 10.0f,
};

const FXPARAM_EXPLO_AT_OBJ_CENTER fxusrprm_probe_droid_hit_xplo_flt = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    atBSphereCenter: false, minCount: 1, maxCount: 2, minScatterRadiusScale: 0.0f, maxScatterRadiusScale: 0.5f, minDiameterScale: 5.0f,
    diameterRndAddScale: 2.0f, speedScale: 2.0f, speedScaleRndAdd: 0.8f, rotMinDPS: 12, rotMaxDPS: 20, startDelay: -0.1f,
    createLight: true, createDetail: false, createGlowSingle: true, createGlowEvery: false,
};

const FXPARAM_FireBurst fxparam_fire_burst_probe_droid_flt = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 5.0f, 1.0f}, lod: {{2000.0f, 4000.0f, 6000.0f}},
    sizeOfPool: 32, numParticlesMin: 100, numParticlesMax: 164, releasePerSecMin: 80.0f, releasePerSecMax: 120.0f, emitSpeedMin: 0.0f,
    emitSpeedMax: 0.0f, animTimeScaleMin: 3.0f, animTimeScaleMax: 4.0f, emitSizeMin: 0.5f, emitSizeMax: 0.5f, sizeGrowMin: 0.0f,
    sizeGrowMax: 0.0f, sizeSquishMin: 1.0f, sizeSquishMax: 1.0f, rotMinDPS: 12, rotMaxDPS: 20, emitRadiusMin: 0.0f, emitRadiusMax: 0.0f,
    emitAngleMin: 1.0f, emitAngleMax: 2.0f, emitOutwardOnly: 0, attached: 0, lightRadius: 0.0f, lightSetting: 0,
    emitterMoveDir: VEC3(0.0f, 0.0f, 0.0f), offsetVector: VEC3(0.0f, 0.0f, 0.0f), enableTint: 0, tint: {{0, 0, 0, 0}, {0, 0, 0, 0}},
};

const FXPARAM_FireBurstShape fxparam_probe_droid_fire_burst_shape_flt = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    numberOfBurstMin: 3, numberOfBurstMax: 4, burstParam1: &fxparam_fire_burst_probe_droid_flt,
    burstParam2: &fxparam_fire_burst_probe_droid_flt, burstParam3: &fxparam_fire_burst_probe_droid_flt,
    burstParam4: &fxparam_fire_burst_probe_droid_flt, emitterSpeedMin: 10.0f, emitterSpeedMax: 20.0f, emitterGravity: 60.0f,
};

const FXPARAM_Smoke fxparam_probe_droid_smoke_trail_grnd = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f}, lod: {{1000.0f, 1000.0f, 1000.0f}},
    startsAtHit: false, isUpright: 1, blend: true, additiveBlend: 0, sizeOfPool: 96, numParticles: 200, preRollSec: 0.0f, emitRadiusMin: 0.1f,
    emitRadiusMax: 0.3f, emitAngleMin: 0.0f, emitAngleMax: 30.0f, releasePerSec: 200.0f, releasePerSecVariation: 0.0f,
    releaseDecrease: 0.0f, releaseDecreaseVariation: 0.0f, lifeTime: 0.0f, lifeTimeVariation: 0.0f, size: 0.5f, sizeVariation: 0.0f,
    sizeScale: 1.0f, sizeScaleGrow: 0.0f, endSize: 1.0f, endSizeVariation: 0.0f, sizeSquish: 0.8f, unk_9c: 1.2f, speed: 2.0f, speedVariation: 0.0f,
    riseMin: 0.0f, riseMax: 0.0f, frameSpeed: 0.0f, frameSpeedVariation: 0.0f, rotMinDPS: 12, rotMaxDPS: 20, alphaDecrease: 300.0f, stopsLoopingEarly: 0,
    colors: {{32, 32, 32, 160}, {64, 64, 64, 210}}, withHeat: 0, useOffset: false, attachOffset: VEC3(0.0f, 0.0f, 0.0f), attachPartName: 0,
    attachToObject: true, stopsWithoutOwner: 1,
};

const FXPARAM_ShapeDebris fxusrprm_probe_droid_debris_knockout_grnd = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 6.0f, 1.0f},
    sizeOfPool: 8, usesSmallModels: 1, particleVolumeInM3: 0.005f, sizeUpscaleMax: 1.0f, minOf1perVolume: 0, size: 0.1f, sizeMinMul: 3, sizeMaxMul: 4, verticalBoostMin: 6.0f,
    verticalBoostMax: 1.0f, gravity: 40.0f, parentObjSpeedScale: 0.8f, speedMin: 2.0f, speedMax: 10.0f, lifeTimeMin: 5.0f, lifeTimeRndAdd: 8.0f,
    spinBySpeed: 0, spinDegPerSecMin: 100.0f, spinDegPerSecMax: 200.0f, unk_7c: 0, fireSmokeTrailPercentage: 0, fireSmokeParam: 0,
    fireTrailPercentage: 0, fireTrailParam: 0, smokeTrailPercentage: 0, smokeTrailParam: 0, fadeOutWhenLifeBelow: 0.5f,
    lightEmitterCollectRadius: 200.0f, speedDecayAfterTime: 100.0f, speedDecayUpToTime: 100.0f, speedDecayMinSpeedThreshold: 100.0f,
    speedDecayPerSecond: 0.1f, speedDecayGravAfterTime: 100.0f, speedDecayGravUpToTime: 100.0f, speedDecayGravMinSpeedThreshold: 100.0f,
    speedDecayGravPerSecond: 0.1f, collWith3do: false, bounceEvery: 1, minBounces: 1, maxBounces: 1, bounceFrictionScale: 0.1f,
    bounceSpinDecay: 0.9f, createMarks: true, markType: true, markScale: 1.0f, markColors: {{0, 0, 0, 200}, {0, 0, 0, 200}}, markDuration: 10.0f,
};

const FXPARAM_EXPLO_AT_OBJ_CENTER fxusrprm_probe_droid_hit_xplo_grnd = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    atBSphereCenter: false, minCount: 1, maxCount: 2, minScatterRadiusScale: 0.0f, maxScatterRadiusScale: 0.5f, minDiameterScale: 5.0f,
    diameterRndAddScale: 2.0f, speedScale: 2.0f, speedScaleRndAdd: 0.8f, rotMinDPS: 12, rotMaxDPS: 20, startDelay: -0.1f,
    createLight: true, createDetail: false, createGlowSingle: true, createGlowEvery: false,
};

const FXPARAM_ScorchMark fxparam_probe_droid_scorch_mark = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    type: 0, stMode: false, gndScaleXmin: 3.0f, gndScaleXmax: 4.0f, gndScaleZmin: 3.0f, gndScaleZmax: 4.0f, gndRaiseY: 0.1f,
    gndMinAlpha: 180, gndMaxAlpha: 200, gndColor: {54, 53, 53, 2}, gndLifeTime: 5.0f, fltScaleXmin: 6.0f, fltScaleXmax: 8.0f,
    fltScaleZmin: 6.0f, fltScaleZmax: 8.0f, fltRaiseY: 0.5f, fltMinAlpha: 180, fltMaxAlpha: 200, fltColor: {54, 53, 53, 2},
    fltLifeTime: 15.0f, maxRndRotate: 180.0f,
};

const FXPARAM_FireBurst fxparam_fire_burst_probe_droid_grnd = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 5.0f, 1.0f}, lod: {{2000.0f, 4000.0f, 6000.0f}},
    sizeOfPool: 32, numParticlesMin: 100, numParticlesMax: 164, releasePerSecMin: 80.0f, releasePerSecMax: 120.0f, emitSpeedMin: 0.0f,
    emitSpeedMax: 0.0f, animTimeScaleMin: 3.0f, animTimeScaleMax: 4.0f, emitSizeMin: 0.5f, emitSizeMax: 0.5f, sizeGrowMin: 0.0f,
    sizeGrowMax: 0.0f, sizeSquishMin: 1.0f, sizeSquishMax: 1.0f, rotMinDPS: 12, rotMaxDPS: 20, emitRadiusMin: 0.0f, emitRadiusMax: 0.0f,
    emitAngleMin: 1.0f, emitAngleMax: 2.0f, emitOutwardOnly: 0, attached: 0, lightRadius: 0.0f, lightSetting: 0,
    emitterMoveDir: VEC3(0.0f, 0.0f, 0.0f), offsetVector: VEC3(0.0f, 0.0f, 0.0f), enableTint: 0, tint: {{0, 0, 0, 0}, {0, 0, 0, 0}},
};

const FXPARAM_FireBurstShape fxparam_probe_droid_fire_burst_shape_grnd = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    numberOfBurstMin: 3, numberOfBurstMax: 4, burstParam1: &fxparam_fire_burst_probe_droid_grnd,
    burstParam2: &fxparam_fire_burst_probe_droid_grnd, burstParam3: &fxparam_fire_burst_probe_droid_grnd,
    burstParam4: &fxparam_fire_burst_probe_droid_grnd, emitterSpeedMin: 10.0f, emitterSpeedMax: 20.0f, emitterGravity: 60.0f,
};

const FXPARAM_Smoke fxparam_probe_droid_smoke_trail_bike = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f}, lod: {{1000.0f, 1000.0f, 1000.0f}},
    startsAtHit: false, isUpright: 0, blend: true, additiveBlend: 0, sizeOfPool: 32, numParticles: -1, preRollSec: 0.0f, emitRadiusMin: 0.5f,
    emitRadiusMax: 1.0f, emitAngleMin: 0.0f, emitAngleMax: 30.0f, releasePerSec: 40.0f, releasePerSecVariation: 0.0f,
    releaseDecrease: 0.0f, releaseDecreaseVariation: 0.0f, lifeTime: 0.0f, lifeTimeVariation: 0.0f, size: 2.0f, sizeVariation: 0.0f,
    sizeScale: 1.0f, sizeScaleGrow: 0.0f, endSize: 3.5f, endSizeVariation: 0.0f, sizeSquish: 0.8f, unk_9c: 1.2f, speed: 4.0f, speedVariation: 0.0f,
    riseMin: 0.0f, riseMax: 0.0f, frameSpeed: 60.0f, frameSpeedVariation: 0.0f, rotMinDPS: 12, rotMaxDPS: 20, alphaDecrease: 600.0f, stopsLoopingEarly: 0,
    colors: {{32, 32, 32, 160}, {64, 64, 64, 210}}, withHeat: 0, useOffset: false, attachOffset: VEC3(0.0f, 0.0f, 0.0f), attachPartName: 0,
    attachToObject: true, stopsWithoutOwner: 1,
};

const FXPARAM_Debris fxusrprm_probe_droid_debris_knockout_bike = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 20.0f, 1.0f},
    sizeOfPool: 32, numParticlesMin: 3, numParticlesMax: 6, releasePerSecMin: 0.0f, releasePerSecMax: 0.0f, sizeMin: 0.4f, sizeMax: 1.0f,
    emitAngleMax: 120.0f, speedMin: 10.0f, speedMax: 40.0f, lifeTimeMin: 0.8f, lifeTimeMax: 1.2f, gravity: 120.0f,
    spinDegPerSecMin: 150.0f, spinDegPerSecMax: 300.0f, preRollSec: 0.0f, fireSmokeTrailPercentage: 0, fireSmokeParam: 0,
    fireTrailPercentage: 0, fireTrailParam: 0, smokeTrailPercentage: 0, smokeTrailParam: 0, useEmitShape: true, emitRadiusMin: 1.0f,
    emitRadiusMax: 3.0f, emitHeightMin: 0.0f, emitHeightMax: 2.0f, emitOutwardOnly: 1, usesHitSettings: false, endHeight: 0.0f, hitHeight: -1.0f, hitsWhenFalling: 0,
    hitEventName: 0, staysAfterHit: 0, fadeOutWhenLifeBelow: 0.5f, lightEmitterCollectRadius: 50.0f, speedDecayAfterTime: 100.0f,
    speedDecayUpToTime: 100.0f, speedDecayMinSpeedThreshold: 100.0f, speedDecayPerSecond: 400.0f, speedDecayGravAfterTime: 100.0f,
    speedDecayGravUpToTime: 100.0f, speedDecayGravMinSpeedThreshold: 100.0f, speedDecayGravPerSecond: 400.0f,
};

const FXPARAM_FireBurst fxparam_probe_droid_fire_burst_bike = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 8.0f, 1.0f}, lod: {{300.0f, 500.0f, 700.0f}},
    sizeOfPool: 64, numParticlesMin: 16, numParticlesMax: 48, releasePerSecMin: 120.0f, releasePerSecMax: 120.0f, emitSpeedMin: 0.0f,
    emitSpeedMax: 0.0f, animTimeScaleMin: 3.8f, animTimeScaleMax: 3.8f, emitSizeMin: 0.6f, emitSizeMax: 0.8f, sizeGrowMin: 0.0f,
    sizeGrowMax: 0.0f, sizeSquishMin: 1.0f, sizeSquishMax: 1.4f, rotMinDPS: 120, rotMaxDPS: 200, emitRadiusMin: 0.0f, emitRadiusMax: 0.0f,
    emitAngleMin: 1.0f, emitAngleMax: 2.0f, emitOutwardOnly: 0, attached: 0, lightRadius: 0.0f, lightSetting: 0,
    emitterMoveDir: VEC3(0.0f, 0.0f, 0.0f), offsetVector: VEC3(0.0f, 0.0f, 0.0f), enableTint: 0, tint: {{0, 0, 0, 0}, {0, 0, 0, 0}},
};

const FXPARAM_EXPLO_AT_OBJ_CENTER fxusrprm_probe_droid_hit_xplo_bike = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    atBSphereCenter: false, minCount: 0, maxCount: 0, minScatterRadiusScale: 0.0f, maxScatterRadiusScale: 0.0f, minDiameterScale: 8.0f,
    diameterRndAddScale: 2.0f, speedScale: 2.5f, speedScaleRndAdd: 0.8f, rotMinDPS: 12, rotMaxDPS: 20, startDelay: 0.0f, createLight: true,
    createDetail: false, createGlowSingle: true, createGlowEvery: false,
};

const FXPARAM_EXPLO_AT_OBJ_CENTER fxparam_probe_droid_kill_explo_flt = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    atBSphereCenter: false, minCount: 2, maxCount: 4, minScatterRadiusScale: 0.0f, maxScatterRadiusScale: 0.0f, minDiameterScale: 5.0f,
    diameterRndAddScale: 2.0f, speedScale: 1.5f, speedScaleRndAdd: 10.0f, rotMinDPS: 5, rotMaxDPS: 40, startDelay: -0.1f,
    createLight: true, createDetail: false, createGlowSingle: true, createGlowEvery: false,
};

const FXPARAM_FIRE_SMOKE fxparam_probe_droid_debris_trail_flt = {
    pPrio: 0, pProtected: false, pAttached: true, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 8.0f, 1.0f},
    sizeOfPool: 96, numParticlesMin: 60, numParticlesMax: 100, releasePerSecMin: 95.0f, releasePerSecMax: 95.0f, lightRadius: 15.0f,
    lightSetting: 0, emitRadiusMin: 0.0f, emitRadiusMax: 0.0f, emitAngleMin: 0.0f, emitAngleMax: 0.0f, emitOutwardOnly: 0,
    emitSpeedMin: 1.0f, emitSpeedMax: 1.0f, emitSizeMin: 1.0f, emitSizeMax: 1.0f, sizeSquishMin: 0.8f, sizeSquishMax: 1.0f, rotMinDPS: 12,
    rotMaxDPS: 20, fireAnimTimeScaleMin: 4.0f, fireAnimTimeScaleMax: 4.0f, fireSizeGrowMin: 0.0f, fireSizeGrowMax: 0.0f,
    fireTint: {{255, 230, 230, 255}, {230, 230, 230, 255}}, smokeAnimTimeScaleMin: 2.0f, smokeAnimTimeScaleMax: 2.0f,
    smokeSizeGrowMin: 0.0f, smokeSizeGrowMax: 4.0f, smokeSizeAscendMin: 0.0f, smokeSizeAscendMax: 0.0f,
    smokeTintS: {{120, 120, 120, 0}, {80, 80, 80, 0}}, smokeTintE: {{32, 32, 32, 0}, {0, 0, 0, 0}}, smokeTintSpeedMin: 6.0f,
    smokeTintSpeedMax: 6.0f, smokeAlphaMin: 64, smokeAlphaMax: 128, smokeAlphaFadeSpeedMin: 200.0f, smokeAlphaFadeSpeedMax: 400.0f,
    renderExploFirstFrame: 4.0f, renderExploTransitionFrame: 14.0f, renderExploLastFrame: 20.0f, renderSmokeTransitionScale: 0.7f,
};

const FXPARAM_ShapeDebris fxusrprm_probe_droid_kill_debris_flt = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 25.0f, 1.0f},
    sizeOfPool: 16, usesSmallModels: 1, particleVolumeInM3: 0.005f, sizeUpscaleMax: 1.0f, minOf1perVolume: 0, size: 0.25f, sizeMinMul: 4, sizeMaxMul: 6, verticalBoostMin: 20.0f,
    verticalBoostMax: 30.0f, gravity: 100.0f, parentObjSpeedScale: 0.8f, speedMin: 30.0f, speedMax: 50.0f, lifeTimeMin: 4.0f, lifeTimeRndAdd: 8.0f,
    spinBySpeed: 0, spinDegPerSecMin: 300.0f, spinDegPerSecMax: 400.0f, unk_7c: 0, fireSmokeTrailPercentage: 70,
    fireSmokeParam: &fxparam_probe_droid_debris_trail_flt, fireTrailPercentage: 0, fireTrailParam: 0, smokeTrailPercentage: 0,
    smokeTrailParam: 0, fadeOutWhenLifeBelow: 0.5f, lightEmitterCollectRadius: 0.0f, speedDecayAfterTime: 0.2f, speedDecayUpToTime: 100.0f,
    speedDecayMinSpeedThreshold: 30.0f, speedDecayPerSecond: 300.0f, speedDecayGravAfterTime: 0.2f, speedDecayGravUpToTime: 100.0f,
    speedDecayGravMinSpeedThreshold: 30.0f, speedDecayGravPerSecond: 800.0f, collWith3do: false, bounceEvery: 1, minBounces: 1,
    maxBounces: 1, bounceFrictionScale: 0.1f, bounceSpinDecay: 0.9f, createMarks: true, markType: false, markScale: 0.5f,
    markColors: {{0, 0, 0, 120}, {0, 0, 0, 187}}, markDuration: 5.0f,
};

const FXPARAM_EXPLO_AT_OBJ_CENTER fxparam_probe_droid_kill_explo_grnd = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    atBSphereCenter: false, minCount: 2, maxCount: 4, minScatterRadiusScale: 0.0f, maxScatterRadiusScale: 0.0f, minDiameterScale: 5.0f,
    diameterRndAddScale: 2.0f, speedScale: 1.5f, speedScaleRndAdd: 10.0f, rotMinDPS: 5, rotMaxDPS: 40, startDelay: -0.1f,
    createLight: true, createDetail: false, createGlowSingle: true, createGlowEvery: false,
};

const FXPARAM_FIRE_SMOKE fxparam_probe_droid_debris_trail_grnd = {
    pPrio: 0, pProtected: false, pAttached: true, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 5.0f, 1.0f},
    sizeOfPool: 96, numParticlesMin: 60, numParticlesMax: 100, releasePerSecMin: 95.0f, releasePerSecMax: 95.0f, lightRadius: 15.0f,
    lightSetting: 0, emitRadiusMin: 0.0f, emitRadiusMax: 0.0f, emitAngleMin: 0.0f, emitAngleMax: 0.0f, emitOutwardOnly: 0,
    emitSpeedMin: 1.0f, emitSpeedMax: 1.0f, emitSizeMin: 0.4f, emitSizeMax: 0.4f, sizeSquishMin: 0.8f, sizeSquishMax: 1.0f, rotMinDPS: 12,
    rotMaxDPS: 20, fireAnimTimeScaleMin: 4.0f, fireAnimTimeScaleMax: 4.0f, fireSizeGrowMin: 0.0f, fireSizeGrowMax: 0.0f,
    fireTint: {{255, 230, 230, 255}, {230, 230, 230, 255}}, smokeAnimTimeScaleMin: 2.0f, smokeAnimTimeScaleMax: 2.0f,
    smokeSizeGrowMin: 0.0f, smokeSizeGrowMax: 4.0f, smokeSizeAscendMin: 0.0f, smokeSizeAscendMax: 0.0f,
    smokeTintS: {{120, 120, 120, 0}, {80, 80, 80, 0}}, smokeTintE: {{32, 32, 32, 0}, {0, 0, 0, 0}}, smokeTintSpeedMin: 6.0f,
    smokeTintSpeedMax: 6.0f, smokeAlphaMin: 64, smokeAlphaMax: 128, smokeAlphaFadeSpeedMin: 200.0f, smokeAlphaFadeSpeedMax: 400.0f,
    renderExploFirstFrame: 4.0f, renderExploTransitionFrame: 14.0f, renderExploLastFrame: 20.0f, renderSmokeTransitionScale: 0.7f,
};

const FXPARAM_ShapeDebris fxusrprm_probe_droid_kill_debris_grnd = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 20.0f, 1.0f},
    sizeOfPool: 16, usesSmallModels: 1, particleVolumeInM3: 0.005f, sizeUpscaleMax: 1.0f, minOf1perVolume: 0, size: 0.1f, sizeMinMul: 3, sizeMaxMul: 7, verticalBoostMin: 1.0f,
    verticalBoostMax: 17.0f, gravity: 22.0f, parentObjSpeedScale: 0.8f, speedMin: 2.0f, speedMax: 14.0f, lifeTimeMin: 8.0f, lifeTimeRndAdd: 16.0f,
    spinBySpeed: 0, spinDegPerSecMin: 300.0f, spinDegPerSecMax: 400.0f, unk_7c: 0, fireSmokeTrailPercentage: 50,
    fireSmokeParam: &fxparam_probe_droid_debris_trail_grnd, fireTrailPercentage: 0, fireTrailParam: 0, smokeTrailPercentage: 0,
    smokeTrailParam: 0, fadeOutWhenLifeBelow: 0.5f, lightEmitterCollectRadius: 0.0f, speedDecayAfterTime: 100.0f,
    speedDecayUpToTime: 100.0f, speedDecayMinSpeedThreshold: 100.0f, speedDecayPerSecond: 0.1f, speedDecayGravAfterTime: 0.2f,
    speedDecayGravUpToTime: 100.0f, speedDecayGravMinSpeedThreshold: 18.0f, speedDecayGravPerSecond: 800.0f, collWith3do: false,
    bounceEvery: 1, minBounces: 1, maxBounces: 1, bounceFrictionScale: 0.1f, bounceSpinDecay: 0.9f, createMarks: true, markType: true, markScale: 0.5f,
    markColors: {{0, 0, 0, 120}, {0, 0, 0, 187}}, markDuration: 20.0f,
};

const FXPARAM_EXPLO_AT_OBJ_CENTER fxparam_probe_droid_kill_explo_bike = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    atBSphereCenter: false, minCount: 4, maxCount: 6, minScatterRadiusScale: 0.6f, maxScatterRadiusScale: 1.0f, minDiameterScale: 5.0f,
    diameterRndAddScale: 2.0f, speedScale: 2.0f, speedScaleRndAdd: 0.5f, rotMinDPS: 50, rotMaxDPS: 100, startDelay: 0.0f,
    createLight: true, createDetail: true, createGlowSingle: true, createGlowEvery: false,
};

const FXPARAM_Debris fxusrprm_probe_droid_kill_debris_bike = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 20.0f, 1.0f},
    sizeOfPool: 32, numParticlesMin: 10, numParticlesMax: 16, releasePerSecMin: 0.0f, releasePerSecMax: 0.0f, sizeMin: 0.0f, sizeMax: 1.5f,
    emitAngleMax: 110.0f, speedMin: 15.0f, speedMax: 27.0f, lifeTimeMin: 1.2f, lifeTimeMax: 2.0f, gravity: 60.0f, spinDegPerSecMin: 150.0f,
    spinDegPerSecMax: 300.0f, preRollSec: 0.0f, fireSmokeTrailPercentage: 0, fireSmokeParam: 0, fireTrailPercentage: 0, fireTrailParam: 0,
    smokeTrailPercentage: 0, smokeTrailParam: 0, useEmitShape: true, emitRadiusMin: 1.0f, emitRadiusMax: 3.0f, emitHeightMin: 0.0f,
    emitHeightMax: 2.0f, emitOutwardOnly: 1, usesHitSettings: false, endHeight: 0.0f, hitHeight: -1.0f, hitsWhenFalling: 0, hitEventName: 0, staysAfterHit: 0,
    fadeOutWhenLifeBelow: 0.5f, lightEmitterCollectRadius: 50.0f, speedDecayAfterTime: 100.0f, speedDecayUpToTime: 100.0f,
    speedDecayMinSpeedThreshold: 100.0f, speedDecayPerSecond: 400.0f, speedDecayGravAfterTime: 100.0f, speedDecayGravUpToTime: 100.0f,
    speedDecayGravMinSpeedThreshold: 100.0f, speedDecayGravPerSecond: 400.0f,
};

FxPart vfx_probedroid_kill_flight_parts[] = {
    {FX_EXPLO_AT_OBJ_CENTER, &fxparam_probe_droid_kill_explo_flt},
    {FX_SHAPE_DEBRIS, &fxusrprm_probe_droid_kill_debris_flt},
    {FX_LIST_END},
};

FxPart vfx_probedroid_kill_ground_parts[] = {
    {FX_EXPLO_AT_OBJ_CENTER, &fxparam_probe_droid_kill_explo_grnd},
    {FX_SHAPE_DEBRIS, &fxusrprm_probe_droid_kill_debris_grnd},
    {FX_LIST_END},
};

FxPart vfx_probedroid_kill_bike_parts[] = {
    {FX_EXPLO_AT_OBJ_CENTER, &fxparam_probe_droid_kill_explo_bike},
    {FX_DEBRIS, &fxusrprm_probe_droid_kill_debris_bike},
    {FX_LIST_END},
};

FxStep vfx_probedroid_kill_steps[] = {
    FX_GOTO_IF(FX_ON_BIKE, 3), // 0
    FX_START_PARTS_IF(FX_IN_FLIGHT, vfx_probedroid_kill_flight_parts, vfx_probedroid_kill_ground_parts), // 1
    FX_STOP, // 2
    FX_START_PARTS(vfx_probedroid_kill_bike_parts), // 3
    FX_STOP, // 4
    FX_END, // 5
};

FxEvent vfx_probedroid_kill[] = {{"all", 0, true, {steps: vfx_probedroid_kill_steps}}};

const FXPARAM_WaterSplash fxparam_probe_droid_water_splash_flt = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f},
    startSizeMin: 9.0f, startSizeMax: 9.0f, endSizeMin: 14.0f, endSizeMax: 14.0f, startHeightMin: 14.0f, startHeightMax: 14.0f,
    endHeightMin: 28.0f, endHeightMax: 28.0f, timeMin: 0.75f, timeMax: 1.0f, timeIntoScale: 0.4f, timeAlphaFadeStart: 0.5f, tintIsRange: 0,
    tintA: {255, 255, 255, 70}, tintB: {255, 255, 255, 50}, dirAndSpeed: VEC3(0.0f, 0.0f, 0.0f),
};

const FXPARAM_WaterSmoke fxparam_probe_droid_water_psmoke_flt = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 1.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 2.0f, 0.0f), 10.0f, 1.0f}, lod: {{800.0f, 1500.0f, 2200.0f}},
    sizeOfPool: 8, numParticlesMin: 64, numParticlesMax: 64, releaseRate: 128.0f, preRoll: 0.08f, scatterRadiusMin: 2.0f,
    scatterRadiusMax: 7.0f, emitAngleMin: 0.0f, emitAngleMax: 40.0f, outwardOnly: 0, emitSpeedMin: 1.0f, emitSpeedMax: 1.0f, gravity: 0.0f,
    startSizeMin: 6.0f, startSizeMax: 6.0f, sizeGrowMin: 4.0f, sizeGrowMax: 4.0f, startFrameRnd: 2.0f, animSpeedMin: 0.8f,
    animSpeedMax: 0.8f, tintA: {255, 255, 255, 50}, tintB: {255, 255, 255, 32}, alphaFadeSpeedMin: 20.0f, alphaFadeSpeedMax: 40.0f,
    lightScatter: 1, additiveBlend: 0, covFadeBegin: 0.4f, covFadeEnd: 1.0f,
};

const FXPARAM_WaterParticles fxparam_probe_droid_water_particles_flt = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 10.0f, 0.0f), 24.0f, 1.0f}, lod: {{800.0f, 1500.0f, 2200.0f}},
    sizeOfPool: 32, numParticlesMin: 8, numParticlesMax: 8, releaseRate: 32.0f, preRoll: 0.2f, scatterRadiusMin: 2.0f,
    scatterRadiusMax: 8.0f, emitAngleMin: 2.0f, emitAngleMax: 12.0f, outwardOnly: 1, speed: 1.0f, speedMinMul: 18, speedMaxMul: 26,
    verticalBoost: 3.0f, verticalBoostMinMul: 3, verticalBoostMaxMul: 9, gravity: 30.0f, size: 1.2f, sizeMinMul: 4, sizeMaxMul: 6,
    spinDegPerSecMin: 0.0f, spinDegPerSecMax: 15.0f, sizeGrow: 3.0f, sizeGrowMinMul: 2, sizeGrowMaxMul: 4, tintA: {240, 245, 255, 110},
    tintB: {255, 255, 255, 70}, alphaFadeSpeedMin: 42.0f, alphaFadeSpeedMax: 80.0f, covFadeBegin: 0.4f, covFadeEnd: 1.0f, lightScatter: 1,
    additiveBlend: 0, linkedSmokeParam: &fxparam_probe_droid_water_psmoke_flt,
};

const FXPARAM_WaterSplash fxparam_probe_droid_water_splash_gnd = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, -1.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f},
    startSizeMin: 5.0f, startSizeMax: 5.0f, endSizeMin: 8.0f, endSizeMax: 8.0f, startHeightMin: 12.0f, startHeightMax: 12.0f,
    endHeightMin: 22.0f, endHeightMax: 22.0f, timeMin: 0.75f, timeMax: 1.0f, timeIntoScale: 0.3f, timeAlphaFadeStart: 0.5f, tintIsRange: 0,
    tintA: {255, 255, 255, 70}, tintB: {255, 255, 255, 50}, dirAndSpeed: VEC3(0.0f, 0.0f, 0.0f),
};

const FXPARAM_WaterSmoke fxparam_probe_droid_water_psmoke_gnd = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 2.0f, 0.0f), 10.0f, 1.0f}, lod: {{800.0f, 1500.0f, 2200.0f}},
    sizeOfPool: 8, numParticlesMin: 64, numParticlesMax: 64, releaseRate: 128.0f, preRoll: 0.08f, scatterRadiusMin: 0.5f,
    scatterRadiusMax: 4.0f, emitAngleMin: 0.0f, emitAngleMax: 20.0f, outwardOnly: 0, emitSpeedMin: 1.0f, emitSpeedMax: 1.0f, gravity: 0.0f,
    startSizeMin: 3.0f, startSizeMax: 3.0f, sizeGrowMin: 1.5f, sizeGrowMax: 1.5f, startFrameRnd: 2.0f, animSpeedMin: 0.8f,
    animSpeedMax: 0.8f, tintA: {255, 255, 255, 50}, tintB: {255, 255, 255, 32}, alphaFadeSpeedMin: 20.0f, alphaFadeSpeedMax: 40.0f,
    lightScatter: 1, additiveBlend: 0, covFadeBegin: 0.8f, covFadeEnd: 1.2f,
};

const FXPARAM_WaterParticles fxparam_probe_droid_water_particles_gnd = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 10.0f, 0.0f), 24.0f, 1.0f}, lod: {{800.0f, 1500.0f, 2200.0f}},
    sizeOfPool: 8, numParticlesMin: 8, numParticlesMax: 8, releaseRate: 32.0f, preRoll: 0.4f, scatterRadiusMin: 0.6f,
    scatterRadiusMax: 4.0f, emitAngleMin: 2.0f, emitAngleMax: 10.0f, outwardOnly: 1, speed: 0.7f, speedMinMul: 14, speedMaxMul: 20,
    verticalBoost: 1.0f, verticalBoostMinMul: 2, verticalBoostMaxMul: 6, gravity: 30.0f, size: 0.7f, sizeMinMul: 4, sizeMaxMul: 6,
    spinDegPerSecMin: 0.0f, spinDegPerSecMax: 10.0f, sizeGrow: 0.7f, sizeGrowMinMul: 1, sizeGrowMaxMul: 3, tintA: {240, 245, 255, 110},
    tintB: {255, 255, 255, 70}, alphaFadeSpeedMin: 42.0f, alphaFadeSpeedMax: 80.0f, covFadeBegin: 1.0f, covFadeEnd: 1.5f, lightScatter: 1,
    additiveBlend: 0, linkedSmokeParam: &fxparam_probe_droid_water_psmoke_gnd,
};

FxPart vfx_probedroid_water_splash_flight_parts[] = {
    {FX_WATER_SPLASH, &fxparam_probe_droid_water_splash_flt},
    {FX_WATER_PARTICLES, &fxparam_probe_droid_water_particles_flt},
    {FX_LIST_END},
};

FxBranch vfx_probedroid_water_splash_flight_branches[] = {{0, FX_ALWAYS, vfx_probedroid_water_splash_flight_parts}};
FxGroup vfx_probedroid_water_splash_flight_group = {0, 1, vfx_probedroid_water_splash_flight_branches};

FxPart vfx_probedroid_water_splash_ground_parts[] = {
    {FX_WATER_SPLASH, &fxparam_probe_droid_water_splash_gnd},
    {FX_WATER_PARTICLES, &fxparam_probe_droid_water_particles_gnd},
    {FX_LIST_END},
};

FxBranch vfx_probedroid_water_splash_ground_branches[] = {{0, FX_ALWAYS, vfx_probedroid_water_splash_ground_parts}};
FxGroup vfx_probedroid_water_splash_ground_group = {0, 1, vfx_probedroid_water_splash_ground_branches};

FxStep vfx_probedroid_water_splash_steps[] = {
    FX_GOTO_IF(FX_ON_BIKE, 3), // 0
    FX_START_IF(FX_IN_FLIGHT, vfx_probedroid_water_splash_flight_group, vfx_probedroid_water_splash_ground_group), // 1
    FX_STOP, // 2
    FX_START_PARTS(vfx_probedroid_water_splash_ground_parts), // 3
    FX_STOP, // 4
    FX_END, // 5
};

FxEvent vfx_probedroid_water_splash[] = {{"all", 0, true, {steps: vfx_probedroid_water_splash_steps}}};

const FXPARAM_EXPLO_AT_OBJ_CENTER fxparam_fx_atst_explo_grnd = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    atBSphereCenter: true, minCount: 10, maxCount: 18, minScatterRadiusScale: 0.5f, maxScatterRadiusScale: 0.6f, minDiameterScale: 2.7f,
    diameterRndAddScale: 1.0f, speedScale: 1.0f, speedScaleRndAdd: 20.0f, rotMinDPS: 12, rotMaxDPS: 20, startDelay: -0.1f,
    createLight: true, createDetail: true, createGlowSingle: true, createGlowEvery: false,
};

const FXPARAM_FIRE_SMOKE fxparam_atst_debris_fire_grnd = {
    pPrio: 0, pProtected: false, pAttached: true, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f},
    sizeOfPool: 80, numParticlesMin: 50, numParticlesMax: 0, releasePerSecMin: 50.0f, releasePerSecMax: 60.0f, lightRadius: 0.0f,
    lightSetting: 0, emitRadiusMin: 0.0f, emitRadiusMax: 0.0f, emitAngleMin: 0.0f, emitAngleMax: 0.0f, emitOutwardOnly: 0,
    emitSpeedMin: 0.0f, emitSpeedMax: 0.0f, emitSizeMin: 0.5f, emitSizeMax: 1.0f, sizeSquishMin: 0.8f, sizeSquishMax: 1.2f, rotMinDPS: 12,
    rotMaxDPS: 20, fireAnimTimeScaleMin: 4.0f, fireAnimTimeScaleMax: 5.0f, fireSizeGrowMin: 0.0f, fireSizeGrowMax: 0.0f,
    fireTint: {{255, 230, 230, 255}, {230, 230, 230, 255}}, smokeAnimTimeScaleMin: 8.0f, smokeAnimTimeScaleMax: 9.0f,
    smokeSizeGrowMin: 2.0f, smokeSizeGrowMax: 4.0f, smokeSizeAscendMin: 10.0f, smokeSizeAscendMax: 12.0f,
    smokeTintS: {{120, 120, 120, 0}, {80, 80, 80, 0}}, smokeTintE: {{32, 32, 32, 0}, {0, 0, 0, 0}}, smokeTintSpeedMin: 6.0f,
    smokeTintSpeedMax: 6.0f, smokeAlphaMin: 128, smokeAlphaMax: 200, smokeAlphaFadeSpeedMin: 2.0f, smokeAlphaFadeSpeedMax: 3.0f,
    renderExploFirstFrame: 4.0f, renderExploTransitionFrame: 14.0f, renderExploLastFrame: 32.0f, renderSmokeTransitionScale: 0.7f,
};

const FXPARAM_Debris fxparam_fx_atst_debris_head_blow_grnd = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f},
    sizeOfPool: 64, numParticlesMin: 60, numParticlesMax: 64, releasePerSecMin: 0.0f, releasePerSecMax: 0.0f, sizeMin: 0.2f, sizeMax: 0.8f,
    emitAngleMax: 90.0f, speedMin: 10.0f, speedMax: 20.0f, lifeTimeMin: 1.0f, lifeTimeMax: 3.5f, gravity: 30.0f, spinDegPerSecMin: 10.0f,
    spinDegPerSecMax: 10.0f, preRollSec: 0.0f, fireSmokeTrailPercentage: 10, fireSmokeParam: &fxparam_atst_debris_fire_grnd,
    fireTrailPercentage: 0, fireTrailParam: 0, smokeTrailPercentage: 0, smokeTrailParam: 0, useEmitShape: true, emitRadiusMin: 1.0f,
    emitRadiusMax: 1.0f, emitHeightMin: 4.0f, emitHeightMax: 6.0f, emitOutwardOnly: 1, usesHitSettings: false, endHeight: -300.0f, hitHeight: -60.0f, hitsWhenFalling: 0,
    hitEventName: 0, staysAfterHit: 1, fadeOutWhenLifeBelow: 0.5f, lightEmitterCollectRadius: 50.0f, speedDecayAfterTime: 100.0f,
    speedDecayUpToTime: 100.0f, speedDecayMinSpeedThreshold: 100.0f, speedDecayPerSecond: 400.0f, speedDecayGravAfterTime: 100.0f,
    speedDecayGravUpToTime: 100.0f, speedDecayGravMinSpeedThreshold: 100.0f, speedDecayGravPerSecond: 400.0f,
};

const FXPARAM_ScorchMark fxparam_atst_scorch_mark = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    type: 1, stMode: false, gndScaleXmin: 2.0f, gndScaleXmax: 2.0f, gndScaleZmin: 2.8f, gndScaleZmax: 2.8f, gndRaiseY: 0.1f,
    gndMinAlpha: 200, gndMaxAlpha: 200, gndColor: {0, 0, 0, 255}, gndLifeTime: 30.0f, fltScaleXmin: 6.0f, fltScaleXmax: 6.0f,
    fltScaleZmin: 7.4f, fltScaleZmax: 7.4f, fltRaiseY: 0.5f, fltMinAlpha: 200, fltMaxAlpha: 200, fltColor: {0, 0, 0, 255},
    fltLifeTime: 30.0f, maxRndRotate: 180.0f,
};

const FXPARAM_FIRE_SMOKE fxparam_fire_smoke_shape_debris_grnd = {
    pPrio: 0, pProtected: false, pAttached: true, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 10.0f, 1.0f},
    sizeOfPool: 80, numParticlesMin: 50, numParticlesMax: 350, releasePerSecMin: 100.0f, releasePerSecMax: 100.0f, lightRadius: 4.0f,
    lightSetting: 0, emitRadiusMin: 0.0f, emitRadiusMax: 0.0f, emitAngleMin: 0.0f, emitAngleMax: 0.0f, emitOutwardOnly: 0,
    emitSpeedMin: 3.0f, emitSpeedMax: 3.0f, emitSizeMin: 0.5f, emitSizeMax: 0.5f, sizeSquishMin: 0.8f, sizeSquishMax: 1.2f, rotMinDPS: 12,
    rotMaxDPS: 20, fireAnimTimeScaleMin: 3.0f, fireAnimTimeScaleMax: 3.0f, fireSizeGrowMin: 0.0f, fireSizeGrowMax: 0.0f,
    fireTint: {{255, 230, 230, 255}, {230, 230, 230, 255}}, smokeAnimTimeScaleMin: 2.0f, smokeAnimTimeScaleMax: 2.0f,
    smokeSizeGrowMin: 0.4f, smokeSizeGrowMax: 0.8f, smokeSizeAscendMin: 0.0f, smokeSizeAscendMax: 0.0f,
    smokeTintS: {{120, 120, 120, 0}, {80, 80, 80, 0}}, smokeTintE: {{32, 32, 32, 0}, {0, 0, 0, 0}}, smokeTintSpeedMin: 6.0f,
    smokeTintSpeedMax: 6.0f, smokeAlphaMin: 128, smokeAlphaMax: 200, smokeAlphaFadeSpeedMin: 200.0f, smokeAlphaFadeSpeedMax: 200.0f,
    renderExploFirstFrame: 4.0f, renderExploTransitionFrame: 14.0f, renderExploLastFrame: 32.0f, renderSmokeTransitionScale: 0.7f,
};

const FXPARAM_FIRE_SMOKE fxparam_fs_shape_thin_grnd = {
    pPrio: 0, pProtected: false, pAttached: true, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 10.0f, 1.0f},
    sizeOfPool: 80, numParticlesMin: 100, numParticlesMax: 200, releasePerSecMin: 200.0f, releasePerSecMax: 200.0f, lightRadius: 4.0f,
    lightSetting: 0, emitRadiusMin: 0.0f, emitRadiusMax: 0.0f, emitAngleMin: 0.0f, emitAngleMax: 0.0f, emitOutwardOnly: 0,
    emitSpeedMin: 0.0f, emitSpeedMax: 0.0f, emitSizeMin: 0.2f, emitSizeMax: 0.2f, sizeSquishMin: 0.8f, sizeSquishMax: 1.2f, rotMinDPS: 12,
    rotMaxDPS: 20, fireAnimTimeScaleMin: 5.0f, fireAnimTimeScaleMax: 5.0f, fireSizeGrowMin: 0.0f, fireSizeGrowMax: 0.0f,
    fireTint: {{255, 230, 230, 255}, {230, 230, 230, 255}}, smokeAnimTimeScaleMin: 4.0f, smokeAnimTimeScaleMax: 4.0f,
    smokeSizeGrowMin: 0.4f, smokeSizeGrowMax: 0.8f, smokeSizeAscendMin: 0.0f, smokeSizeAscendMax: 0.0f,
    smokeTintS: {{120, 120, 120, 64}, {80, 80, 80, 64}}, smokeTintE: {{32, 32, 32, 64}, {0, 0, 0, 64}}, smokeTintSpeedMin: 6.0f,
    smokeTintSpeedMax: 6.0f, smokeAlphaMin: 128, smokeAlphaMax: 128, smokeAlphaFadeSpeedMin: 400.0f, smokeAlphaFadeSpeedMax: 400.0f,
    renderExploFirstFrame: 4.0f, renderExploTransitionFrame: 14.0f, renderExploLastFrame: 32.0f, renderSmokeTransitionScale: 0.7f,
};

const FXPARAM_FIRE_SMOKE fxparam_fs_shape_red_grnd = {
    pPrio: 0, pProtected: false, pAttached: true, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 6.0f, 1.0f},
    sizeOfPool: 64, numParticlesMin: 150, numParticlesMax: 250, releasePerSecMin: 150.0f, releasePerSecMax: 150.0f, lightRadius: 4.0f,
    lightSetting: 0, emitRadiusMin: 0.0f, emitRadiusMax: 0.0f, emitAngleMin: 0.0f, emitAngleMax: 0.0f, emitOutwardOnly: 0,
    emitSpeedMin: 0.0f, emitSpeedMax: 0.0f, emitSizeMin: 1.0f, emitSizeMax: 1.0f, sizeSquishMin: 0.8f, sizeSquishMax: 1.2f, rotMinDPS: 12,
    rotMaxDPS: 20, fireAnimTimeScaleMin: 6.0f, fireAnimTimeScaleMax: 6.0f, fireSizeGrowMin: 0.0f, fireSizeGrowMax: 0.0f,
    fireTint: {{255, 178, 0, 255}, {220, 0, 22, 255}}, smokeAnimTimeScaleMin: 0.0f, smokeAnimTimeScaleMax: 0.0f, smokeSizeGrowMin: 0.0f,
    smokeSizeGrowMax: 0.0f, smokeSizeAscendMin: 0.0f, smokeSizeAscendMax: 0.0f, smokeTintS: {{120, 120, 120, 64}, {80, 80, 80, 64}},
    smokeTintE: {{32, 32, 32, 64}, {0, 0, 0, 64}}, smokeTintSpeedMin: 6.0f, smokeTintSpeedMax: 6.0f, smokeAlphaMin: 128,
    smokeAlphaMax: 128, smokeAlphaFadeSpeedMin: 400.0f, smokeAlphaFadeSpeedMax: 400.0f, renderExploFirstFrame: 4.0f,
    renderExploTransitionFrame: 14.0f, renderExploLastFrame: 32.0f, renderSmokeTransitionScale: 0.0f,
};

const FXPARAM_FIRE_SMOKE fxparam_fs_shape_smk_light_grnd = {
    pPrio: 0, pProtected: false, pAttached: true, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 10.0f, 1.0f},
    sizeOfPool: 64, numParticlesMin: 80, numParticlesMax: 120, releasePerSecMin: 100.0f, releasePerSecMax: 100.0f, lightRadius: 4.0f,
    lightSetting: 0, emitRadiusMin: 0.0f, emitRadiusMax: 0.0f, emitAngleMin: 0.0f, emitAngleMax: 0.0f, emitOutwardOnly: 0,
    emitSpeedMin: 0.0f, emitSpeedMax: 0.0f, emitSizeMin: 1.0f, emitSizeMax: 1.0f, sizeSquishMin: 0.9f, sizeSquishMax: 1.1f, rotMinDPS: 12,
    rotMaxDPS: 20, fireAnimTimeScaleMin: 10.0f, fireAnimTimeScaleMax: 10.0f, fireSizeGrowMin: 0.0f, fireSizeGrowMax: 0.0f,
    fireTint: {{255, 230, 230, 255}, {230, 230, 230, 255}}, smokeAnimTimeScaleMin: 3.0f, smokeAnimTimeScaleMax: 3.0f,
    smokeSizeGrowMin: 0.0f, smokeSizeGrowMax: 0.0f, smokeSizeAscendMin: 0.0f, smokeSizeAscendMax: 0.0f,
    smokeTintS: {{238, 224, 232, 0}, {243, 243, 243, 0}}, smokeTintE: {{11, 12, 12, 0}, {29, 29, 30, 0}}, smokeTintSpeedMin: 4.0f,
    smokeTintSpeedMax: 4.0f, smokeAlphaMin: 100, smokeAlphaMax: 100, smokeAlphaFadeSpeedMin: 200.0f, smokeAlphaFadeSpeedMax: 200.0f,
    renderExploFirstFrame: 4.0f, renderExploTransitionFrame: 14.0f, renderExploLastFrame: 32.0f, renderSmokeTransitionScale: 0.7f,
};

const void *fx_atst_shape_debris_grnd_choices[] = {
    &fxparam_fire_smoke_shape_debris_grnd, &fxparam_fire_smoke_shape_debris_grnd, &fxparam_fs_shape_thin_grnd, &fxparam_fs_shape_thin_grnd,
    &fxparam_fs_shape_red_grnd, &fxparam_fs_shape_smk_light_grnd, &fxparam_fire_smoke_shape_debris_grnd, &fxparam_fs_shape_smk_light_grnd,
};

FxChoice fx_atst_shape_debris_grnd_choice = {8, 2, 4, fx_atst_shape_debris_grnd_choices};

const FXPARAM_ShapeDebris fxparam_fx_atst_shape_debris_grnd = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 25.0f, 1.0f},
    sizeOfPool: 8, usesSmallModels: 0, particleVolumeInM3: 0.005f, sizeUpscaleMax: 1.0f, minOf1perVolume: 0, size: 0.1f, sizeMinMul: 2, sizeMaxMul: 5, verticalBoostMin: 6.0f,
    verticalBoostMax: 20.0f, gravity: 40.0f, parentObjSpeedScale: 0.8f, speedMin: 2.0f, speedMax: 50.0f, lifeTimeMin: 8.0f, lifeTimeRndAdd: 12.0f,
    spinBySpeed: 0, spinDegPerSecMin: 400.0f, spinDegPerSecMax: 1000.0f, unk_7c: 0, fireSmokeTrailPercentage: 40,
    fireSmokeParam: FX_ONE_OF(fx_atst_shape_debris_grnd_choice), fireTrailPercentage: 0, fireTrailParam: 0, smokeTrailPercentage: 0,
    smokeTrailParam: 0, fadeOutWhenLifeBelow: 0.5f, lightEmitterCollectRadius: 200.0f, speedDecayAfterTime: 100.0f,
    speedDecayUpToTime: 100.0f, speedDecayMinSpeedThreshold: 100.0f, speedDecayPerSecond: 0.1f, speedDecayGravAfterTime: 100.0f,
    speedDecayGravUpToTime: 100.0f, speedDecayGravMinSpeedThreshold: 100.0f, speedDecayGravPerSecond: 0.1f, collWith3do: false,
    bounceEvery: 1, minBounces: 1, maxBounces: 1, bounceFrictionScale: 0.1f, bounceSpinDecay: 0.9f, createMarks: true, markType: true, markScale: 1.0f,
    markColors: {{0, 0, 0, 200}, {0, 0, 0, 200}}, markDuration: 5.0f,
};

const FXPARAM_Debris fxparam_fx_atst_debris_grnd = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 20.0f, 1.0f},
    sizeOfPool: 192, numParticlesMin: 15, numParticlesMax: 20, releasePerSecMin: 0.0f, releasePerSecMax: 0.0f, sizeMin: 0.5f,
    sizeMax: 0.8f, emitAngleMax: 120.0f, speedMin: 1.0f, speedMax: 40.0f, lifeTimeMin: 1.0f, lifeTimeMax: 3.0f, gravity: 40.0f,
    spinDegPerSecMin: 0.0f, spinDegPerSecMax: 90.0f, preRollSec: 0.0f, fireSmokeTrailPercentage: 0, fireSmokeParam: 0,
    fireTrailPercentage: 0, fireTrailParam: 0, smokeTrailPercentage: 0, smokeTrailParam: 0, useEmitShape: true, emitRadiusMin: 0.1f,
    emitRadiusMax: 1.0f, emitHeightMin: 3.0f, emitHeightMax: 5.0f, emitOutwardOnly: 1, usesHitSettings: false, endHeight: -10000.0f, hitHeight: 0.0f, hitsWhenFalling: 1,
    hitEventName: 0, staysAfterHit: 0, fadeOutWhenLifeBelow: 0.5f, lightEmitterCollectRadius: 200.0f, speedDecayAfterTime: 0.1f,
    speedDecayUpToTime: 1.5f, speedDecayMinSpeedThreshold: 100.0f, speedDecayPerSecond: 400.0f, speedDecayGravAfterTime: 100.0f,
    speedDecayGravUpToTime: 100.0f, speedDecayGravMinSpeedThreshold: 100.0f, speedDecayGravPerSecond: 400.0f,
};

const FXPARAM_FireBurst fxparam_fb_atst_large_gnd = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 4.0f, 1.0f}, lod: {{2000.0f, 4000.0f, 6000.0f}},
    sizeOfPool: 32, numParticlesMin: 100, numParticlesMax: 164, releasePerSecMin: 80.0f, releasePerSecMax: 120.0f, emitSpeedMin: 0.0f,
    emitSpeedMax: 0.0f, animTimeScaleMin: 3.0f, animTimeScaleMax: 4.0f, emitSizeMin: 0.9f, emitSizeMax: 1.0f, sizeGrowMin: 0.0f,
    sizeGrowMax: 0.0f, sizeSquishMin: 1.0f, sizeSquishMax: 1.0f, rotMinDPS: 12, rotMaxDPS: 20, emitRadiusMin: 0.0f, emitRadiusMax: 0.0f,
    emitAngleMin: 1.0f, emitAngleMax: 2.0f, emitOutwardOnly: 0, attached: 0, lightRadius: 0.0f, lightSetting: 0,
    emitterMoveDir: VEC3(0.0f, 0.0f, 0.0f), offsetVector: VEC3(0.0f, 0.0f, 0.0f), enableTint: 0, tint: {{0, 0, 0, 0}, {0, 0, 0, 0}},
};

const FXPARAM_FireBurst fxparam_fb_atst_small_gnd = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 4.0f, 1.0f}, lod: {{2000.0f, 4000.0f, 6000.0f}},
    sizeOfPool: 64, numParticlesMin: 100, numParticlesMax: 160, releasePerSecMin: 40.0f, releasePerSecMax: 70.0f, emitSpeedMin: 0.0f,
    emitSpeedMax: 0.0f, animTimeScaleMin: 2.8f, animTimeScaleMax: 2.8f, emitSizeMin: 0.2f, emitSizeMax: 0.4f, sizeGrowMin: 1.0f,
    sizeGrowMax: 1.0f, sizeSquishMin: 1.0f, sizeSquishMax: 1.4f, rotMinDPS: 12, rotMaxDPS: 20, emitRadiusMin: 0.0f, emitRadiusMax: 0.0f,
    emitAngleMin: 1.0f, emitAngleMax: 2.0f, emitOutwardOnly: 0, attached: 0, lightRadius: 0.0f, lightSetting: 0,
    emitterMoveDir: VEC3(0.0f, 0.0f, 0.0f), offsetVector: VEC3(0.0f, 0.0f, 0.0f), enableTint: 0, tint: {{0, 0, 0, 0}, {0, 0, 0, 0}},
};

const FXPARAM_FireBurst fxparam_fb_atst_red_gnd = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 4.0f, 1.0f}, lod: {{2000.0f, 4000.0f, 6000.0f}},
    sizeOfPool: 32, numParticlesMin: 100, numParticlesMax: 164, releasePerSecMin: 80.0f, releasePerSecMax: 120.0f, emitSpeedMin: 0.0f,
    emitSpeedMax: 0.0f, animTimeScaleMin: 4.0f, animTimeScaleMax: 6.0f, emitSizeMin: 0.9f, emitSizeMax: 1.0f, sizeGrowMin: 0.0f,
    sizeGrowMax: 0.0f, sizeSquishMin: 1.0f, sizeSquishMax: 1.0f, rotMinDPS: 12, rotMaxDPS: 20, emitRadiusMin: 0.0f, emitRadiusMax: 0.0f,
    emitAngleMin: 1.0f, emitAngleMax: 2.0f, emitOutwardOnly: 0, attached: 0, lightRadius: 4.0f, lightSetting: 0,
    emitterMoveDir: VEC3(0.0f, 0.0f, 0.0f), offsetVector: VEC3(0.0f, 0.0f, 0.0f), enableTint: 1,
    tint: {{255, 0, 0, 0}, {235, 224, 104, 0}},
};

const void *fx_atst_fire_burst_shape_grnd_choices[] = {
    &fxparam_fb_atst_red_gnd, &fxparam_fb_atst_large_gnd, &fxparam_fb_atst_small_gnd, &fxparam_fb_atst_large_gnd,
};

FxChoice fx_atst_fire_burst_shape_grnd_choice = {4, 2, 2, fx_atst_fire_burst_shape_grnd_choices};

const FXPARAM_FireBurstShape fxparam_fx_atst_fire_burst_shape_grnd = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    numberOfBurstMin: 20, numberOfBurstMax: 40, burstParam1: 0, burstParam2: 0, burstParam3: 0,
    burstParam4: FX_ONE_OF(fx_atst_fire_burst_shape_grnd_choice), emitterSpeedMin: 3.0f, emitterSpeedMax: 32.0f, emitterGravity: 20.0f,
};

const FXPARAM_Smoke fxparam_atst_head_smoke_grnd = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 8.0f, 1.0f}, lod: {{200.0f, 350.0f, 450.0f}},
    startsAtHit: false, isUpright: 0, blend: true, additiveBlend: 0, sizeOfPool: 40, numParticles: 100, preRollSec: 0.0f, emitRadiusMin: 0.5f,
    emitRadiusMax: 0.5f, emitAngleMin: 0.0f, emitAngleMax: 13.0f, releasePerSec: 13.0f, releasePerSecVariation: 0.0f,
    releaseDecrease: 0.0f, releaseDecreaseVariation: 0.0f, lifeTime: 1.2f, lifeTimeVariation: 0.1f, size: 1.0f, sizeVariation: 1.5f,
    sizeScale: 0.0f, sizeScaleGrow: 3.0f, endSize: 1.8f, endSizeVariation: 0.4f, sizeSquish: 0.8f, unk_9c: 1.2f, speed: 1.0f, speedVariation: 1.1f,
    riseMin: 1.0f, riseMax: 1.0f, frameSpeed: 3.0f, frameSpeedVariation: 0.0f, rotMinDPS: 12, rotMaxDPS: 20, alphaDecrease: 40.0f, stopsLoopingEarly: 0,
    colors: {{32, 32, 32, 70}, {31, 31, 31, 138}}, withHeat: 0, useOffset: true, attachOffset: VEC3(0.0f, -0.8f, 0.0f),
    attachPartName: "tar", attachToObject: true, stopsWithoutOwner: 1,
};

const FXPARAM_EXPLO_AT_CLSN_P fxusrprm_fx_atst_head_explo_grnd = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f},
    diameter: 15.0f, diameterRndAdd: 3.0f, speedScale: 1.0f, speedScaleRndAdd: 0.4f, rotMinDPS: 12, rotMaxDPS: 20, startDelay: -0.25f,
    createLight: true, createDetail: true, createGlowSingle: true,
};

const FXPARAM_Shocksphere fxparam_atst_shock_sphere = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f},
    useObjectShape: 0, expandRetract: 0, atBSphereCenter: 1, alwaysUpright: 0, startShape: VEC3(1.0f, 1.0f, 1.0f),
    endShape: VEC3(1.0f, 1.0f, 1.0f), startSizeMin: 0.2f, startSizeMax: 0.4f, endSizeMin: 10.0f, endSizeMax: 15.0f, timeMin: 0.1f,
    timeMax: 0.2f, timeAlphaFadeStart: 0.6f, timeIntoScale: 0.4f, attach2Object: 0, customTint: 0, tintIsRange: 0, alternateTexture: 0,
    tintA: {255, 255, 255, 200}, tintB: {255, 255, 255, 150}, spinMajorAxisOnly: 0, minSpinDeg: 500.0f, maxSpinDeg: 600.0f,
    dirAndSpeed: VEC3(0.0f, 0.0f, 0.0f),
};

const FXPARAM_L3DCustomSparks fxparam_atst_spraks = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: "tar",
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 2.0f, 1.0f}, lod: {{50.0f, 100.0f, 200.0f}},
    inLocalCoords: 0, sizeOfPool: 128, preRoll: 0.0f, emitterLifeTime: 6.0f, minSparksPerBurst: 40, maxSparksPerBurst: 80,
    pauseAfterBurst: 0.2f, pauseMaxMultiplier: 2, releasePerSecMin: 80.0f, releasePerSecMax: 120.0f, emitRadiusMin: 0.1f,
    emitRadiusMax: 0.1f, emitHeightMin: 0.0f, emitHeightMax: 1.0f, emitAngleMin: 4.0f, emitAngleMax: 60.0f, emitSpeedMin: 1.0f,
    emitSpeedMax: 1.0f, lifetime: 0.5f, lifetimeMaxMultiplier: 8, gravity: 5.0f, length: 0.04f, lengthMaxMultiplier: 8,
    colors: {
        {{255, 244, 238, 200}, {222, 143, 18, 200}}, {{255, 183, 120, 200}, {255, 248, 118, 200}},
        {{255, 157, 128, 200}, {212, 237, 255, 200}},
    },
    fadeSpeedMin: 50.0f, fadeSpeedMax: 120.0f, glowColor1: {255, 142, 82, 200}, glowColor2: {255, 255, 255, 200}, glowIntensityMin: 60,
    glowIntensityMax: 200, glowSize: 3.0f, counterscaleDistance: 50.0f, counterScaleMinSize: 16, counterScaleMaxSize: 64,
    frontPointScale: 1.5f,
};

const FXPARAM_SmokeMaverick fxparam_atst_smoke_maverick = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    startsAtHit: false, diameter: 2.0f, diameterAdd: 0.0f, growth: 1.0f, aniSpd: 4.0f, aniSpdAdd: 0.0f, startFrm: 0.0f, delay: 0.0f,
    fadeOut: 30.0f, colors: {{0, 0, 0, 43}, {0, 0, 0, 150}}, parentObjSpeedScale: 1.0f, velocity: VEC3(0.0f, 0.2f, 0.0f),
    unk_58: VEC3(0.0f, 0.0f, 0.0f),
};

const FXPARAM_EXPLO_AT_OBJ_CENTER fxparam_fx_atst_explo_flt = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 10.0f, 0.0f), pLocName: 0,
    atBSphereCenter: false, minCount: 8, maxCount: 10, minScatterRadiusScale: 0.2f, maxScatterRadiusScale: 0.6f, minDiameterScale: 3.0f,
    diameterRndAddScale: 1.0f, speedScale: 1.3f, speedScaleRndAdd: 0.0f, rotMinDPS: 12, rotMaxDPS: 20, startDelay: -0.1f,
    createLight: true, createDetail: false, createGlowSingle: true, createGlowEvery: false,
};

const FXPARAM_FIRE_SMOKE fxparam_fire_smoke_debris_flt = {
    pPrio: 0, pProtected: false, pAttached: true, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 10.0f, 1.0f},
    sizeOfPool: 80, numParticlesMin: 50, numParticlesMax: 350, releasePerSecMin: 150.0f, releasePerSecMax: 150.0f, lightRadius: 4.0f,
    lightSetting: 0, emitRadiusMin: 0.0f, emitRadiusMax: 0.0f, emitAngleMin: 0.0f, emitAngleMax: 0.0f, emitOutwardOnly: 0,
    emitSpeedMin: 3.0f, emitSpeedMax: 3.0f, emitSizeMin: 2.0f, emitSizeMax: 2.0f, sizeSquishMin: 0.8f, sizeSquishMax: 1.2f, rotMinDPS: 12,
    rotMaxDPS: 20, fireAnimTimeScaleMin: 3.0f, fireAnimTimeScaleMax: 3.0f, fireSizeGrowMin: 0.0f, fireSizeGrowMax: 0.0f,
    fireTint: {{255, 230, 230, 255}, {230, 230, 230, 255}}, smokeAnimTimeScaleMin: 2.0f, smokeAnimTimeScaleMax: 2.0f,
    smokeSizeGrowMin: 0.4f, smokeSizeGrowMax: 0.8f, smokeSizeAscendMin: 0.0f, smokeSizeAscendMax: 0.0f,
    smokeTintS: {{120, 120, 120, 0}, {80, 80, 80, 0}}, smokeTintE: {{32, 32, 32, 0}, {0, 0, 0, 0}}, smokeTintSpeedMin: 6.0f,
    smokeTintSpeedMax: 6.0f, smokeAlphaMin: 128, smokeAlphaMax: 200, smokeAlphaFadeSpeedMin: 200.0f, smokeAlphaFadeSpeedMax: 200.0f,
    renderExploFirstFrame: 4.0f, renderExploTransitionFrame: 14.0f, renderExploLastFrame: 32.0f, renderSmokeTransitionScale: 0.7f,
};

const FXPARAM_FinalDebris fxparam_fx_atst_debris_flt = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 70.0f, 1.0f},
    sizeOfPool: 32, preRollSec: 0.0f, shapeDebris: true, numToEmitMin: 10, numToEmitMax: 10, releasePerSecMin: 0.0f,
    releasePerSecMax: 0.0f, emitRadiusMin: 0.0f, emitRadiusMax: 1.0f, emitHeightMin: 0.0f, emitHeightMax: 0.0f, emitOutwardOnly: true,
    particleVolumeInM3: 1.0f, sizeUpscaleMax: 1.0f, minOf1perVolume: true, subMatrixName: 0, size: 1.0f, sizeMinMul: 1, sizeMaxMul: 3,
    emitAngleMin: 0.0f, emitAngleMax: 180.0f, parentObjSpeedScale: 0.8f, speed: 30.0f, speedMinMul: 1, speedMaxMul: 4, lifeTimeMin: 5.0f,
    lifeTimeMax: 15.0f, spinBySpeedScale: 0.0f, spinDegPerSecMin: 200.0f, spinDegPerSecMax: 600.0f, gravity: 80.0f, verticalBoost: 5.0f,
    verticalBoostMinMul: 1, verticalBoostMaxMul: 4, speedDecayAfterTime: 0.1f, speedDecayUpToTime: 1.5f,
    speedDecayMinSpeedThreshold: 100.0f, speedDecayPerSecond: 400.0f, speedDecayGravAfterTime: 0.1f, speedDecayGravUpToTime: 3.0f,
    speedDecayGravMinSpeedThreshold: 100.0f, speedDecayGravPerSecond: 400.0f, fadeOutWhenLifeBelow: 0.5f,
    lightEmitterCollectRadius: 200.0f, Odds_MtlLrgRound: 15, Odds_MtlLrgTwist: 5, Odds_MtlSmlRound: 10, Odds_MtlSmlTwist: 5,
    Odds_StnSmlRound: 0, Odds_StnMedRound: 0, Odds_StnLrgRound: 0, collWith3do: false, bounceEvery: 2, minBounces: 1, maxBounces: 1,
    dieAfterBounce: false, bounceFrictionScale: 0.2f, bounceSpinDecay: 0.9f, triggerDefaultEvent: false, hitEventName: 0,
    createMarks: true, markType: 0, markScale: 1.0f, markColorA: {49, 49, 49, 47}, markColorB: {40, 40, 40, 83}, markDuration: 20.0f,
    enableTint: false, useHMapColorAtEmitPos: false, baseColor: {255, 255, 255, 255}, col_HUE_percentage: 0.01f,
    col_SAT_percentageMin: 0.1f, col_SAT_percentageMax: 0.1f, col_BRI_percentageMin: 0.05f, col_BRI_percentageMax: 0.05f,
    fireSmokeTrailPercentage: 20, fireSmokeParam: &fxparam_fire_smoke_debris_flt, fireTrailPercentage: 0, fireTrailParam: 0,
    smokeTrailPercentage: 0, smokeTrailParam: 0,
};

const FXPARAM_Smoke fxparam_atst_head_smoke_flt = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f}, lod: {{1000.0f, 1000.0f, 1000.0f}},
    startsAtHit: false, isUpright: 0, blend: true, additiveBlend: 0, sizeOfPool: 96, numParticles: 250, preRollSec: 0.0f, emitRadiusMin: 0.5f,
    emitRadiusMax: 2.0f, emitAngleMin: 0.0f, emitAngleMax: 13.0f, releasePerSec: 40.0f, releasePerSecVariation: 0.0f,
    releaseDecrease: 1.0f, releaseDecreaseVariation: 0.0f, lifeTime: 1.2f, lifeTimeVariation: 0.1f, size: 3.5f, sizeVariation: 0.5f,
    sizeScale: 0.0f, sizeScaleGrow: 3.0f, endSize: 5.0f, endSizeVariation: 0.4f, sizeSquish: 0.8f, unk_9c: 1.2f, speed: 2.4f, speedVariation: 2.6f,
    riseMin: 0.0f, riseMax: 0.0f, frameSpeed: 6.0f, frameSpeedVariation: 0.0f, rotMinDPS: 12, rotMaxDPS: 20, alphaDecrease: 100.0f, stopsLoopingEarly: 0,
    colors: {{32, 32, 32, 113}, {64, 64, 64, 144}}, withHeat: 0, useOffset: true, attachOffset: VEC3(0.0f, -2.0f, 0.0f),
    attachPartName: "tar", attachToObject: true, stopsWithoutOwner: 1,
};

const FXPARAM_EXPLO_AT_CLSN_P fxusrprm_fx_atst_head_explo_flt = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f},
    diameter: 50.0f, diameterRndAdd: 5.0f, speedScale: 2.0f, speedScaleRndAdd: 1.0f, rotMinDPS: 12, rotMaxDPS: 20, startDelay: 0.0f,
    createLight: true, createDetail: true, createGlowSingle: true,
};

const FXPARAM_FireBurst fxparam_fire_burst_shape_atst_small01_flt = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 4.0f, 1.0f}, lod: {{2000.0f, 4000.0f, 6000.0f}},
    sizeOfPool: 64, numParticlesMin: 100, numParticlesMax: 160, releasePerSecMin: 40.0f, releasePerSecMax: 70.0f, emitSpeedMin: 0.0f,
    emitSpeedMax: 0.0f, animTimeScaleMin: 2.8f, animTimeScaleMax: 2.8f, emitSizeMin: 0.2f, emitSizeMax: 0.4f, sizeGrowMin: 1.0f,
    sizeGrowMax: 1.0f, sizeSquishMin: 1.0f, sizeSquishMax: 1.4f, rotMinDPS: 12, rotMaxDPS: 20, emitRadiusMin: 0.0f, emitRadiusMax: 0.0f,
    emitAngleMin: 1.0f, emitAngleMax: 2.0f, emitOutwardOnly: 0, attached: 0, lightRadius: 0.0f, lightSetting: 0,
    emitterMoveDir: VEC3(0.0f, 0.0f, 0.0f), offsetVector: VEC3(0.0f, 0.0f, 0.0f), enableTint: 0, tint: {{0, 0, 0, 0}, {0, 0, 0, 0}},
};

const FXPARAM_FireBurstShape fxparam_fx_atst_fire_burst_shape_flt = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    numberOfBurstMin: 20, numberOfBurstMax: 40, burstParam1: &fxparam_fire_burst_shape_atst_small01_flt,
    burstParam2: &fxparam_fire_burst_shape_atst_small01_flt, burstParam3: &fxparam_fire_burst_shape_atst_small01_flt,
    burstParam4: &fxparam_fire_burst_shape_atst_small01_flt, emitterSpeedMin: 3.0f, emitterSpeedMax: 32.0f, emitterGravity: 20.0f,
};

FxPart vfx_atst_kill_ground_parts_1[] = {
    {FX_SHAPE_DEBRIS, &fxparam_fx_atst_shape_debris_grnd},
    {FX_DEBRIS, &fxparam_fx_atst_debris_grnd},
    {FX_FIRE_BURST_SHAPE, &fxparam_fx_atst_fire_burst_shape_grnd},
    {FX_EXPLO_AT_OBJ_CENTER, &fxparam_fx_atst_explo_grnd},
    {FX_SCORCH_MARK, &fxparam_atst_scorch_mark},
    {FX_SMOKE_MAVERICK, &fxparam_atst_smoke_maverick},
    {FX_SOUND, "atst_explo"},
    {FX_LIST_END},
};

FxPart vfx_atst_kill_flight_parts_1[] = {
    {FX_FINAL_DEBRIS, &fxparam_fx_atst_debris_flt},
    {FX_EXPLO_AT_OBJ_CENTER, &fxparam_fx_atst_explo_flt},
    {FX_SCORCH_MARK, &fxparam_atst_scorch_mark},
    {FX_SOUND, "atst_explo"},
    {FX_LIST_END},
};

FxPart vfx_atst_kill_flight_parts_2[] = {
    {FX_CALL, (const void *)RS_atstDestroyedHeadBlowsUp},
    {FX_FINAL_DEBRIS, &fxparam_fx_atst_debris_flt},
    {FX_FIRE_BURST_SHAPE, &fxparam_fx_atst_fire_burst_shape_flt},
    {FX_LIST_END},
};

FxPart vfx_atst_kill_ground_parts_2[] = {
    {FX_CALL, (const void *)RS_atstDestroyedHeadBlowsUp},
    {FX_SHAPE_DEBRIS, &fxparam_fx_atst_shape_debris_grnd},
    {FX_FIRE_BURST_SHAPE, &fxparam_fx_atst_fire_burst_shape_grnd},
    {FX_LIST_END},
};

FxPart vfx_atst_kill_ground_parts_3[] = {
    {FX_CALL, (const void *)RS_atstDestroyedWithSmoke},
    {FX_LIST_END},
};

FxBranch vfx_atst_kill_ground_branches[] = {
    {0, 45, vfx_atst_kill_ground_parts_1},
    {0, 50, vfx_atst_kill_ground_parts_2},
    {0, 5, vfx_atst_kill_ground_parts_3},
};

FxGroup vfx_atst_kill_ground_group = {0, 3, vfx_atst_kill_ground_branches};

FxBranch vfx_atst_kill_flight_branches[] = {
    {0, 50, vfx_atst_kill_flight_parts_1},
    {0, 50, vfx_atst_kill_flight_parts_2},
};

FxGroup vfx_atst_kill_flight_group = {0, 2, vfx_atst_kill_flight_branches};

FxStep vfx_atst_kill_steps[] = {
    FX_START_IF(FX_IN_FLIGHT, vfx_atst_kill_flight_group, vfx_atst_kill_ground_group),
    FX_STOP,
    FX_END,
};

FxEvent vfx_atst_kill[] = {{"all", 0, true, {steps: vfx_atst_kill_steps}}};
FxBranch vfx_atst_destroy_ground_branches[] = {{0, FX_ALWAYS, vfx_atst_kill_ground_parts_1}};
FxGroup vfx_atst_destroy_ground_group = {0, 1, vfx_atst_destroy_ground_branches};
FxBranch vfx_atst_destroy_flight_branches[] = {{0, FX_ALWAYS, vfx_atst_kill_flight_parts_1}};
FxGroup vfx_atst_destroy_flight_group = {0, 1, vfx_atst_destroy_flight_branches};

FxStep vfx_atst_destroy_steps[] = {
    FX_START_IF(FX_IN_FLIGHT, vfx_atst_destroy_flight_group, vfx_atst_destroy_ground_group),
    FX_STOP,
    FX_END,
};

FxEvent vfx_atst_destroy[] = {{"all", 0, true, {steps: vfx_atst_destroy_steps}}};

FxPart vfx_atsthead_blow_up_flight_parts[] = {
    {FX_SMOKE, &fxparam_atst_head_smoke_flt},
    {FX_EXPLO_AT_CLSN_P, &fxusrprm_fx_atst_head_explo_flt},
    {FX_LIST_END},
};

FxPart vfx_atsthead_blow_up_ground_parts[] = {
    {FX_SMOKE, &fxparam_atst_head_smoke_grnd},
    {FX_EXPLO_AT_CLSN_P, &fxusrprm_fx_atst_head_explo_grnd},
    {FX_LIST_END},
};

FxBranch vfx_atsthead_blow_up_ground_branches[] = {{0, 100, vfx_atsthead_blow_up_ground_parts}};
FxGroup vfx_atsthead_blow_up_ground_group = {0, 1, vfx_atsthead_blow_up_ground_branches};
FxBranch vfx_atsthead_blow_up_flight_branches[] = {{0, FX_ALWAYS, vfx_atsthead_blow_up_flight_parts}};
FxGroup vfx_atsthead_blow_up_flight_group = {0, 1, vfx_atsthead_blow_up_flight_branches};

FxStep vfx_atsthead_blow_up_steps[] = {
    FX_START_IF(FX_IN_FLIGHT, vfx_atsthead_blow_up_flight_group, vfx_atsthead_blow_up_ground_group),
    FX_STOP,
    FX_END,
};

FxEvent vfx_atsthead_blow_up[] = {{"all", 0, true, {steps: vfx_atsthead_blow_up_steps}}};

const FXPARAM_EXPLO_AT_OBJ_CENTER fxparam_fx_atpt_explo_flt = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 10.0f, 0.0f), pLocName: 0,
    atBSphereCenter: false, minCount: 8, maxCount: 10, minScatterRadiusScale: 0.2f, maxScatterRadiusScale: 0.6f, minDiameterScale: 3.0f,
    diameterRndAddScale: 1.0f, speedScale: 1.3f, speedScaleRndAdd: 0.0f, rotMinDPS: 12, rotMaxDPS: 20, startDelay: -0.1f,
    createLight: true, createDetail: false, createGlowSingle: true, createGlowEvery: false,
};

const FXPARAM_FinalDebris fxparam_fx_atpt_debris_flt = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 70.0f, 1.0f},
    sizeOfPool: 32, preRollSec: 0.0f, shapeDebris: true, numToEmitMin: 10, numToEmitMax: 10, releasePerSecMin: 0.0f,
    releasePerSecMax: 0.0f, emitRadiusMin: 0.0f, emitRadiusMax: 1.0f, emitHeightMin: 0.0f, emitHeightMax: 0.0f, emitOutwardOnly: true,
    particleVolumeInM3: 1.0f, sizeUpscaleMax: 1.0f, minOf1perVolume: true, subMatrixName: 0, size: 1.0f, sizeMinMul: 1, sizeMaxMul: 3,
    emitAngleMin: 0.0f, emitAngleMax: 180.0f, parentObjSpeedScale: 0.8f, speed: 30.0f, speedMinMul: 1, speedMaxMul: 4, lifeTimeMin: 5.0f,
    lifeTimeMax: 15.0f, spinBySpeedScale: 0.0f, spinDegPerSecMin: 200.0f, spinDegPerSecMax: 600.0f, gravity: 80.0f, verticalBoost: 5.0f,
    verticalBoostMinMul: 1, verticalBoostMaxMul: 4, speedDecayAfterTime: 0.1f, speedDecayUpToTime: 1.5f,
    speedDecayMinSpeedThreshold: 100.0f, speedDecayPerSecond: 400.0f, speedDecayGravAfterTime: 0.1f, speedDecayGravUpToTime: 3.0f,
    speedDecayGravMinSpeedThreshold: 100.0f, speedDecayGravPerSecond: 400.0f, fadeOutWhenLifeBelow: 0.5f,
    lightEmitterCollectRadius: 200.0f, Odds_MtlLrgRound: 15, Odds_MtlLrgTwist: 5, Odds_MtlSmlRound: 10, Odds_MtlSmlTwist: 5,
    Odds_StnSmlRound: 0, Odds_StnMedRound: 0, Odds_StnLrgRound: 0, collWith3do: false, bounceEvery: 2, minBounces: 1, maxBounces: 1,
    dieAfterBounce: false, bounceFrictionScale: 0.2f, bounceSpinDecay: 0.9f, triggerDefaultEvent: false,
    hitEventName: "VFX_atptDebrisColl", createMarks: true, markType: 0, markScale: 1.0f, markColorA: {49, 49, 49, 47},
    markColorB: {40, 40, 40, 83}, markDuration: 20.0f, enableTint: false, useHMapColorAtEmitPos: false, baseColor: {255, 255, 255, 255},
    col_HUE_percentage: 0.01f, col_SAT_percentageMin: 0.1f, col_SAT_percentageMax: 0.1f, col_BRI_percentageMin: 0.05f,
    col_BRI_percentageMax: 0.05f, fireSmokeTrailPercentage: 20, fireSmokeParam: &fxparam_fire_smoke_debris_flt, fireTrailPercentage: 0,
    fireTrailParam: 0, smokeTrailPercentage: 0, smokeTrailParam: 0,
};

const FXPARAM_ExploLight fxparam_atpt_explo_light_flt = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    localOffset: VEC3(0.0f, 0.0f, 0.0f), radius: 100.0f, totalTimeMin: 1.0f, totalTimeMax: 1.0f, fadeBeforeEndMin: 0.2f,
    fadeBeforeEndMax: 0.2f, defaultPalette: 1, defaultModPalette: 0, modulationSpeed: 0.0f, numColors: 0,
    colors: {
        {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150},
        {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150},
        {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150},
    },
};

const FXPARAM_EXPLO_AT_OBJ_CENTER fxparam_fx_atpt_explo_grnd = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    atBSphereCenter: true, minCount: 8, maxCount: 10, minScatterRadiusScale: 0.5f, maxScatterRadiusScale: 0.8f, minDiameterScale: 2.7f,
    diameterRndAddScale: 1.0f, speedScale: 1.0f, speedScaleRndAdd: 20.0f, rotMinDPS: 12, rotMaxDPS: 20, startDelay: -0.1f,
    createLight: true, createDetail: false, createGlowSingle: true, createGlowEvery: false,
};

const FXPARAM_FIRE_SMOKE fxparam_fx_atpt_debris_fire_grnd = {
    pPrio: 0, pProtected: false, pAttached: true, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 7.0f, 1.0f},
    sizeOfPool: 64, numParticlesMin: 100, numParticlesMax: 200, releasePerSecMin: 90.0f, releasePerSecMax: 90.0f, lightRadius: 10.0f,
    lightSetting: 0, emitRadiusMin: 0.0f, emitRadiusMax: 0.0f, emitAngleMin: 0.0f, emitAngleMax: 0.0f, emitOutwardOnly: 0,
    emitSpeedMin: 0.0f, emitSpeedMax: 0.0f, emitSizeMin: 0.6f, emitSizeMax: 0.6f, sizeSquishMin: 0.8f, sizeSquishMax: 1.2f, rotMinDPS: 12,
    rotMaxDPS: 20, fireAnimTimeScaleMin: 2.0f, fireAnimTimeScaleMax: 2.0f, fireSizeGrowMin: 0.0f, fireSizeGrowMax: 0.0f,
    fireTint: {{255, 230, 230, 255}, {230, 230, 230, 255}}, smokeAnimTimeScaleMin: 3.0f, smokeAnimTimeScaleMax: 3.0f,
    smokeSizeGrowMin: 1.0f, smokeSizeGrowMax: 1.0f, smokeSizeAscendMin: 0.0f, smokeSizeAscendMax: 0.0f,
    smokeTintS: {{120, 120, 120, 0}, {80, 80, 80, 0}}, smokeTintE: {{32, 32, 32, 0}, {0, 0, 0, 0}}, smokeTintSpeedMin: 6.0f,
    smokeTintSpeedMax: 6.0f, smokeAlphaMin: 128, smokeAlphaMax: 200, smokeAlphaFadeSpeedMin: 2.0f, smokeAlphaFadeSpeedMax: 3.0f,
    renderExploFirstFrame: 4.0f, renderExploTransitionFrame: 14.0f, renderExploLastFrame: 32.0f, renderSmokeTransitionScale: 0.7f,
};

const FXPARAM_FinalDebris fxparam_fx_atpt_debris_grnd = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 70.0f, 1.0f},
    sizeOfPool: 32, preRollSec: 0.0f, shapeDebris: true, numToEmitMin: 10, numToEmitMax: 10, releasePerSecMin: 0.0f,
    releasePerSecMax: 0.0f, emitRadiusMin: 0.0f, emitRadiusMax: 1.0f, emitHeightMin: 0.0f, emitHeightMax: 0.0f, emitOutwardOnly: true,
    particleVolumeInM3: 0.01f, sizeUpscaleMax: 1.0f, minOf1perVolume: true, subMatrixName: 0, size: 0.1f, sizeMinMul: 4, sizeMaxMul: 5,
    emitAngleMin: 0.0f, emitAngleMax: 180.0f, parentObjSpeedScale: 0.8f, speed: 5.0f, speedMinMul: 2, speedMaxMul: 3, lifeTimeMin: 5.0f,
    lifeTimeMax: 15.0f, spinBySpeedScale: 0.0f, spinDegPerSecMin: 500.0f, spinDegPerSecMax: 600.0f, gravity: 25.0f, verticalBoost: 4.0f,
    verticalBoostMinMul: 1, verticalBoostMaxMul: 2, speedDecayAfterTime: 0.1f, speedDecayUpToTime: 1.5f,
    speedDecayMinSpeedThreshold: 100.0f, speedDecayPerSecond: 400.0f, speedDecayGravAfterTime: 0.1f, speedDecayGravUpToTime: 10.0f,
    speedDecayGravMinSpeedThreshold: 15.0f, speedDecayGravPerSecond: 400.0f, fadeOutWhenLifeBelow: 0.5f, lightEmitterCollectRadius: 20.0f,
    Odds_MtlLrgRound: 15, Odds_MtlLrgTwist: 8, Odds_MtlSmlRound: 0, Odds_MtlSmlTwist: 0, Odds_StnSmlRound: 0, Odds_StnMedRound: 0,
    Odds_StnLrgRound: 0, collWith3do: false, bounceEvery: 1, minBounces: 1, maxBounces: 4, dieAfterBounce: false,
    bounceFrictionScale: 0.3f, bounceSpinDecay: 0.9f, triggerDefaultEvent: false, hitEventName: 0, createMarks: true, markType: 0,
    markScale: 1.0f, markColorA: {49, 49, 49, 47}, markColorB: {40, 40, 40, 83}, markDuration: 10.0f, enableTint: false,
    useHMapColorAtEmitPos: false, baseColor: {255, 255, 255, 255}, col_HUE_percentage: 0.01f, col_SAT_percentageMin: 0.1f,
    col_SAT_percentageMax: 0.1f, col_BRI_percentageMin: 0.05f, col_BRI_percentageMax: 0.05f, fireSmokeTrailPercentage: 15,
    fireSmokeParam: &fxparam_fx_atpt_debris_fire_grnd, fireTrailPercentage: 0, fireTrailParam: 0, smokeTrailPercentage: 0,
    smokeTrailParam: 0,
};

const FXPARAM_ScorchMark fxparam_fx_atpt_scorch_mark = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    type: 0, stMode: false, gndScaleXmin: 4.0f, gndScaleXmax: 4.0f, gndScaleZmin: 4.0f, gndScaleZmax: 4.0f, gndRaiseY: 0.1f,
    gndMinAlpha: 130, gndMaxAlpha: 130, gndColor: {0, 0, 0, 255}, gndLifeTime: 20.0f, fltScaleXmin: 6.0f, fltScaleXmax: 6.0f,
    fltScaleZmin: 7.4f, fltScaleZmax: 7.4f, fltRaiseY: 0.5f, fltMinAlpha: 200, fltMaxAlpha: 200, fltColor: {0, 0, 0, 255},
    fltLifeTime: 30.0f, maxRndRotate: 180.0f,
};

const FXPARAM_SmokeMaverick fxparam_fx_atpt_smoke_maverick_grnd = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    startsAtHit: false, diameter: 2.0f, diameterAdd: 0.0f, growth: 1.0f, aniSpd: 4.0f, aniSpdAdd: 0.0f, startFrm: 0.0f, delay: 0.0f,
    fadeOut: 30.0f, colors: {{0, 0, 0, 43}, {0, 0, 0, 147}}, parentObjSpeedScale: 0.2f, velocity: VEC3(0.0f, 0.8f, 0.0f),
    unk_58: VEC3(0.0f, 0.0f, 0.0f),
};

FxPart vfx_atst_rolling_log_parts[] = {
    {FX_CALL, (const void *)RS_atstDestroyedWithSparks},
    {FX_LIST_END},
};

FxBranch vfx_atst_rolling_log_branches[] = {{0, FX_ALWAYS, vfx_atst_rolling_log_parts}};
FxGroup vfx_atst_rolling_log_group = {0, 1, vfx_atst_rolling_log_branches};
FxEvent vfx_atst_rolling_log[] = {{"all", 0, false, {group: &vfx_atst_rolling_log_group}}};
FxBranch vfx_atst_swinging_log_branches[] = {{0, FX_ALWAYS, vfx_atst_kill_ground_parts_2}};
FxGroup vfx_atst_swinging_log_group = {0, 1, vfx_atst_swinging_log_branches};
FxEvent vfx_atst_swinging_log[] = {{"all", 0, false, {group: &vfx_atst_swinging_log_group}}};

FxPart vfx_atpt_kill_flight_parts[] = {
    {FX_EXPLO_AT_OBJ_CENTER, &fxparam_fx_atpt_explo_flt},
    {FX_FINAL_DEBRIS, &fxparam_fx_atpt_debris_flt},
    {FX_EXPLO_LIGHT, &fxparam_atpt_explo_light_flt},
    {FX_LIST_END},
};

FxPart vfx_atpt_kill_ground_parts[] = {
    {FX_EXPLO_AT_OBJ_CENTER, &fxparam_fx_atpt_explo_grnd},
    {FX_SCORCH_MARK, &fxparam_fx_atpt_scorch_mark},
    {FX_SMOKE_MAVERICK, &fxparam_fx_atpt_smoke_maverick_grnd},
    {FX_FINAL_DEBRIS, &fxparam_fx_atpt_debris_grnd},
    {FX_LIST_END},
};

FxStep vfx_atpt_kill_steps[] = {
    FX_START_PARTS_IF(FX_IN_FLIGHT, vfx_atpt_kill_flight_parts, vfx_atpt_kill_ground_parts),
    FX_STOP,
    FX_END,
};

FxEvent vfx_atpt_kill[] = {{"all", 0, true, {steps: vfx_atpt_kill_steps}}};

const FXPARAM_EXPLO_AT_CLSN_P fxparam_atpt_debris_coll = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f},
    diameter: 10.0f, diameterRndAdd: 3.0f, speedScale: 3.0f, speedScaleRndAdd: 1.0f, rotMinDPS: 12, rotMaxDPS: 20, startDelay: -0.1f,
    createLight: true, createDetail: false, createGlowSingle: false,
};

FxPart vfx_atpt_debris_coll_parts[] = {
    {FX_EXPLO_AT_CLSN_P, &fxparam_atpt_debris_coll},
    {FX_LIST_END},
};

FxBranch vfx_atpt_debris_coll_branches[] = {{0, FX_ALWAYS, vfx_atpt_debris_coll_parts}};
FxGroup vfx_atpt_debris_coll_group = {0, 1, vfx_atpt_debris_coll_branches};
FxEvent vfx_atpt_debris_coll[] = {{"all", 0, false, {group: &vfx_atpt_debris_coll_group}}};

const FXPARAM_FIRE_SMOKE fxparam_atat_destroy_debris_fire_smoke_gnd = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 16.0f, 1.0f},
    sizeOfPool: 40, numParticlesMin: 300, numParticlesMax: 400, releasePerSecMin: 80.0f, releasePerSecMax: 80.0f, lightRadius: 0.0f,
    lightSetting: 0, emitRadiusMin: 0.0f, emitRadiusMax: 0.0f, emitAngleMin: 0.0f, emitAngleMax: 0.0f, emitOutwardOnly: 0,
    emitSpeedMin: 0.0f, emitSpeedMax: 0.0f, emitSizeMin: 1.0f, emitSizeMax: 1.2f, sizeSquishMin: 0.8f, sizeSquishMax: 1.2f, rotMinDPS: 12,
    rotMaxDPS: 20, fireAnimTimeScaleMin: 2.2f, fireAnimTimeScaleMax: 3.0f, fireSizeGrowMin: 0.0f, fireSizeGrowMax: 0.0f,
    fireTint: {{255, 255, 255, 255}, {255, 255, 255, 255}}, smokeAnimTimeScaleMin: 2.0f, smokeAnimTimeScaleMax: 2.9f,
    smokeSizeGrowMin: 0.5f, smokeSizeGrowMax: 2.0f, smokeSizeAscendMin: 0.0f, smokeSizeAscendMax: 1.0f,
    smokeTintS: {{120, 120, 120, 0}, {80, 80, 80, 0}}, smokeTintE: {{32, 32, 32, 0}, {0, 0, 0, 0}}, smokeTintSpeedMin: 6.0f,
    smokeTintSpeedMax: 6.0f, smokeAlphaMin: 128, smokeAlphaMax: 200, smokeAlphaFadeSpeedMin: 2.0f, smokeAlphaFadeSpeedMax: 3.0f,
    renderExploFirstFrame: 4.0f, renderExploTransitionFrame: 14.0f, renderExploLastFrame: 32.0f, renderSmokeTransitionScale: 0.7f,
};

const FXPARAM_FinalDebris fxparam_atat_destroy_debris_gnd = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f},
    sizeOfPool: 256, preRollSec: 0.1f, shapeDebris: true, numToEmitMin: 10, numToEmitMax: 10, releasePerSecMin: 0.0f,
    releasePerSecMax: 0.0f, emitRadiusMin: 0.0f, emitRadiusMax: 1.0f, emitHeightMin: 0.0f, emitHeightMax: 0.0f, emitOutwardOnly: true,
    particleVolumeInM3: 1.0f, sizeUpscaleMax: 1.0f, minOf1perVolume: true, subMatrixName: 0, size: 0.15f, sizeMinMul: 5, sizeMaxMul: 10,
    emitAngleMin: 0.0f, emitAngleMax: 180.0f, parentObjSpeedScale: 0.0f, speed: 2.0f, speedMinMul: 5, speedMaxMul: 20, lifeTimeMin: 30.0f,
    lifeTimeMax: 60.0f, spinBySpeedScale: 0.0f, spinDegPerSecMin: 300.0f, spinDegPerSecMax: 700.0f, gravity: 40.0f, verticalBoost: 3.0f,
    verticalBoostMinMul: 4, verticalBoostMaxMul: 10, speedDecayAfterTime: 1000.0f, speedDecayUpToTime: 1000.0f,
    speedDecayMinSpeedThreshold: 100.0f, speedDecayPerSecond: 0.0f, speedDecayGravAfterTime: 0.2f, speedDecayGravUpToTime: 1.0f,
    speedDecayGravMinSpeedThreshold: 100.0f, speedDecayGravPerSecond: 500.0f, fadeOutWhenLifeBelow: 0.5f, lightEmitterCollectRadius: 20.0f,
    Odds_MtlLrgRound: 8, Odds_MtlLrgTwist: 10, Odds_MtlSmlRound: 7, Odds_MtlSmlTwist: 10, Odds_StnSmlRound: 0, Odds_StnMedRound: 0,
    Odds_StnLrgRound: 5, collWith3do: false, bounceEvery: 2, minBounces: 1, maxBounces: 1, dieAfterBounce: false,
    bounceFrictionScale: 0.1f, bounceSpinDecay: 0.9f, triggerDefaultEvent: true, hitEventName: 0, createMarks: true, markType: 0,
    markScale: 0.25f, markColorA: {160, 160, 160, 200}, markColorB: {200, 200, 200, 200}, markDuration: 10.0f, enableTint: false,
    useHMapColorAtEmitPos: false, baseColor: {255, 255, 255, 255}, col_HUE_percentage: 0.01f, col_SAT_percentageMin: 0.1f,
    col_SAT_percentageMax: 0.1f, col_BRI_percentageMin: 0.05f, col_BRI_percentageMax: 0.05f, fireSmokeTrailPercentage: 20,
    fireSmokeParam: &fxparam_atat_destroy_debris_fire_smoke_gnd, fireTrailPercentage: 0, fireTrailParam: 0, smokeTrailPercentage: 0,
    smokeTrailParam: 0,
};

const FXPARAM_EXPLO_CLUSTER fxparam_atat_destroy_explo_gnd = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(3.0f, 0.0f, 0.0f), pLocName: 0,
    useObjPos: true, useClsnP: false, useObjBSphere: false, usePropertyName: "atat_root", minCount: 10, maxCount: 10, radius: 1.0f,
    radiusMinMul: 2, radiusMaxMul: 10, scatterShape: VEC3(1.0f, 1.0f, 15.0f), useUpperSphereHalfOnly: false, sizeRadRelative: false,
    size: 1.0f, sizeMinMul: 8, sizeMaxMul: 12, animSpeed: 1.0f, animSpeedMinMul: 50, animSpeedMaxMul: 70, rotate: 1.0f, rotateMinMul: 10,
    rotateMaxMul: 16, rndDelay: 0.01f, rndDelayMinMul: 1, rndDelayMaxMul: 20, firstAtCenter: true, firstExtraScale: 1.0f,
    firstFrameOffset: 0.0f, firstDisplace: VEC3(0.0f, 0.0f, 0.0f), createLight: true, createLightEvery: false, createDetail: false,
    createDetailEvery: false, createGlow: true, createGlowEvery: false, glowScale: 1.5f,
};

const FXPARAM_FIRE_SMOKE fxparam_atat_destroy_debris_fire_smoke_flt = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 60.0f, 1.0f},
    sizeOfPool: 60, numParticlesMin: 300, numParticlesMax: 400, releasePerSecMin: 100.0f, releasePerSecMax: 120.0f, lightRadius: 0.0f,
    lightSetting: 0, emitRadiusMin: 0.0f, emitRadiusMax: 0.0f, emitAngleMin: 0.0f, emitAngleMax: 0.0f, emitOutwardOnly: 0,
    emitSpeedMin: 0.0f, emitSpeedMax: 0.0f, emitSizeMin: 3.0f, emitSizeMax: 4.0f, sizeSquishMin: 0.8f, sizeSquishMax: 1.2f, rotMinDPS: 12,
    rotMaxDPS: 20, fireAnimTimeScaleMin: 2.2f, fireAnimTimeScaleMax: 3.0f, fireSizeGrowMin: 0.0f, fireSizeGrowMax: 0.0f,
    fireTint: {{255, 255, 255, 255}, {255, 255, 255, 255}}, smokeAnimTimeScaleMin: 2.0f, smokeAnimTimeScaleMax: 2.9f,
    smokeSizeGrowMin: 0.5f, smokeSizeGrowMax: 2.0f, smokeSizeAscendMin: 0.0f, smokeSizeAscendMax: 1.0f,
    smokeTintS: {{120, 120, 120, 0}, {80, 80, 80, 0}}, smokeTintE: {{32, 32, 32, 0}, {0, 0, 0, 0}}, smokeTintSpeedMin: 6.0f,
    smokeTintSpeedMax: 6.0f, smokeAlphaMin: 128, smokeAlphaMax: 200, smokeAlphaFadeSpeedMin: 2.0f, smokeAlphaFadeSpeedMax: 3.0f,
    renderExploFirstFrame: 4.0f, renderExploTransitionFrame: 14.0f, renderExploLastFrame: 32.0f, renderSmokeTransitionScale: 0.7f,
};

const FXPARAM_FinalDebris fxparam_atat_destroy_debris_flt = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f},
    sizeOfPool: 256, preRollSec: 0.1f, shapeDebris: true, numToEmitMin: 10, numToEmitMax: 10, releasePerSecMin: 0.0f,
    releasePerSecMax: 0.0f, emitRadiusMin: 0.0f, emitRadiusMax: 1.0f, emitHeightMin: 0.0f, emitHeightMax: 0.0f, emitOutwardOnly: true,
    particleVolumeInM3: 1.0f, sizeUpscaleMax: 1.0f, minOf1perVolume: true, subMatrixName: 0, size: 0.3f, sizeMinMul: 5, sizeMaxMul: 10,
    emitAngleMin: 0.0f, emitAngleMax: 180.0f, parentObjSpeedScale: 0.0f, speed: 5.0f, speedMinMul: 5, speedMaxMul: 20, lifeTimeMin: 30.0f,
    lifeTimeMax: 60.0f, spinBySpeedScale: 0.0f, spinDegPerSecMin: 300.0f, spinDegPerSecMax: 700.0f, gravity: 80.0f, verticalBoost: 6.5f,
    verticalBoostMinMul: 4, verticalBoostMaxMul: 10, speedDecayAfterTime: 1000.0f, speedDecayUpToTime: 1000.0f,
    speedDecayMinSpeedThreshold: 100.0f, speedDecayPerSecond: 0.0f, speedDecayGravAfterTime: 0.2f, speedDecayGravUpToTime: 1.0f,
    speedDecayGravMinSpeedThreshold: 100.0f, speedDecayGravPerSecond: 600.0f, fadeOutWhenLifeBelow: 0.5f, lightEmitterCollectRadius: 20.0f,
    Odds_MtlLrgRound: 8, Odds_MtlLrgTwist: 10, Odds_MtlSmlRound: 7, Odds_MtlSmlTwist: 10, Odds_StnSmlRound: 0, Odds_StnMedRound: 0,
    Odds_StnLrgRound: 5, collWith3do: false, bounceEvery: 2, minBounces: 1, maxBounces: 1, dieAfterBounce: false,
    bounceFrictionScale: 0.1f, bounceSpinDecay: 0.9f, triggerDefaultEvent: true, hitEventName: 0, createMarks: true, markType: 0,
    markScale: 0.25f, markColorA: {160, 160, 160, 200}, markColorB: {200, 200, 200, 200}, markDuration: 10.0f, enableTint: false,
    useHMapColorAtEmitPos: false, baseColor: {255, 255, 255, 255}, col_HUE_percentage: 0.01f, col_SAT_percentageMin: 0.1f,
    col_SAT_percentageMax: 0.1f, col_BRI_percentageMin: 0.05f, col_BRI_percentageMax: 0.05f, fireSmokeTrailPercentage: 20,
    fireSmokeParam: &fxparam_atat_destroy_debris_fire_smoke_flt, fireTrailPercentage: 0, fireTrailParam: 0, smokeTrailPercentage: 0,
    smokeTrailParam: 0,
};

const FXPARAM_EXPLO_CLUSTER fxparam_atat_destroy_explo_flt = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(5.0f, 0.0f, 0.0f), pLocName: 0,
    useObjPos: true, useClsnP: false, useObjBSphere: false, usePropertyName: "atat_root", minCount: 10, maxCount: 10, radius: 1.0f,
    radiusMinMul: 6, radiusMaxMul: 30, scatterShape: VEC3(1.0f, 1.0f, 15.0f), useUpperSphereHalfOnly: false, sizeRadRelative: false,
    size: 2.5f, sizeMinMul: 8, sizeMaxMul: 12, animSpeed: 1.0f, animSpeedMinMul: 50, animSpeedMaxMul: 70, rotate: 1.0f, rotateMinMul: 10,
    rotateMaxMul: 16, rndDelay: 0.01f, rndDelayMinMul: 1, rndDelayMaxMul: 20, firstAtCenter: true, firstExtraScale: 1.0f,
    firstFrameOffset: 0.0f, firstDisplace: VEC3(0.0f, 0.0f, 0.0f), createLight: true, createLightEvery: false, createDetail: false,
    createDetailEvery: false, createGlow: true, createGlowEvery: false, glowScale: 1.5f,
};

FxPart vfx_atat_destroy_ground_parts[] = {
    {FX_FINAL_DEBRIS, &fxparam_atat_destroy_debris_gnd},
    {FX_EXPLO_CLUSTER, &fxparam_atat_destroy_explo_gnd},
    {FX_LIST_END},
};

FxBranch vfx_atat_destroy_ground_branches[] = {{0, FX_ALWAYS, vfx_atat_destroy_ground_parts}};
FxGroup vfx_atat_destroy_ground_group = {0, 1, vfx_atat_destroy_ground_branches};

FxPart vfx_atat_destroy_flight_parts[] = {
    {FX_FINAL_DEBRIS, &fxparam_atat_destroy_debris_flt},
    {FX_EXPLO_CLUSTER, &fxparam_atat_destroy_explo_flt},
    {FX_LIST_END},
};

FxBranch vfx_atat_destroy_flight_branches[] = {{0, FX_ALWAYS, vfx_atat_destroy_flight_parts}};
FxGroup vfx_atat_destroy_flight_group = {0, 1, vfx_atat_destroy_flight_branches};

FxStep vfx_atat_destroy_steps[] = {
    FX_START_IF(FX_IN_FLIGHT, vfx_atat_destroy_flight_group, vfx_atat_destroy_ground_group),
    FX_STOP,
    FX_END,
};

FxEvent vfx_atat_destroy[] = {{"all", 0, true, {steps: vfx_atat_destroy_steps}}};

const FXPARAM_ScorchMark fxparam_atat_destroy_scorch_mark = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    type: 1, stMode: false, gndScaleXmin: 10.0f, gndScaleXmax: 10.0f, gndScaleZmin: 20.0f, gndScaleZmax: 20.0f, gndRaiseY: 0.1f,
    gndMinAlpha: 200, gndMaxAlpha: 200, gndColor: {0, 0, 0, 255}, gndLifeTime: 30.0f, fltScaleXmin: 30.0f, fltScaleXmax: 30.0f,
    fltScaleZmin: 46.0f, fltScaleZmax: 46.0f, fltRaiseY: 0.5f, fltMinAlpha: 200, fltMaxAlpha: 200, fltColor: {0, 0, 0, 255},
    fltLifeTime: 5.0f, maxRndRotate: 0.0f,
};

FxPart vfx_atat_destroy_scorch_parts[] = {
    {FX_SCORCH_MARK, &fxparam_atat_destroy_scorch_mark},
    {FX_LIST_END},
};

FxBranch vfx_atat_destroy_scorch_branches[] = {{0, FX_ALWAYS, vfx_atat_destroy_scorch_parts}};
FxGroup vfx_atat_destroy_scorch_group = {0, 1, vfx_atat_destroy_scorch_branches};
FxEvent vfx_atat_destroy_scorch[] = {{"all", 0, false, {group: &vfx_atat_destroy_scorch_group}}};

const FXPARAM_FinalDebris fxparam_atat_head_blowup_debris = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f},
    sizeOfPool: 64, preRollSec: 0.0f, shapeDebris: true, numToEmitMin: 10, numToEmitMax: 10, releasePerSecMin: 0.0f,
    releasePerSecMax: 0.0f, emitRadiusMin: 0.0f, emitRadiusMax: 1.0f, emitHeightMin: 0.0f, emitHeightMax: 0.0f, emitOutwardOnly: true,
    particleVolumeInM3: 0.1f, sizeUpscaleMax: 1.0f, minOf1perVolume: true, subMatrixName: "atat_neck_02", size: 0.05f, sizeMinMul: 9,
    sizeMaxMul: 15, emitAngleMin: 0.0f, emitAngleMax: 180.0f, parentObjSpeedScale: 0.0f, speed: 0.5f, speedMinMul: 4, speedMaxMul: 10,
    lifeTimeMin: 20.0f, lifeTimeMax: 30.0f, spinBySpeedScale: 20.0f, spinDegPerSecMin: 300.0f, spinDegPerSecMax: 700.0f, gravity: 10.0f,
    verticalBoost: 1.0f, verticalBoostMinMul: 2, verticalBoostMaxMul: 6, speedDecayAfterTime: 1000.0f, speedDecayUpToTime: 1000.0f,
    speedDecayMinSpeedThreshold: 100.0f, speedDecayPerSecond: 0.0f, speedDecayGravAfterTime: 100.0f, speedDecayGravUpToTime: 100.0f,
    speedDecayGravMinSpeedThreshold: 100.0f, speedDecayGravPerSecond: 500.0f, fadeOutWhenLifeBelow: 0.5f, lightEmitterCollectRadius: 20.0f,
    Odds_MtlLrgRound: 7, Odds_MtlLrgTwist: 4, Odds_MtlSmlRound: 6, Odds_MtlSmlTwist: 10, Odds_StnSmlRound: 0, Odds_StnMedRound: 0,
    Odds_StnLrgRound: 0, collWith3do: false, bounceEvery: 2, minBounces: 1, maxBounces: 1, dieAfterBounce: false,
    bounceFrictionScale: 0.1f, bounceSpinDecay: 0.9f, triggerDefaultEvent: true, hitEventName: 0, createMarks: true, markType: 0,
    markScale: 0.25f, markColorA: {160, 160, 160, 200}, markColorB: {200, 200, 200, 200}, markDuration: 10.0f, enableTint: false,
    useHMapColorAtEmitPos: false, baseColor: {255, 255, 255, 255}, col_HUE_percentage: 0.01f, col_SAT_percentageMin: 0.1f,
    col_SAT_percentageMax: 0.1f, col_BRI_percentageMin: 0.05f, col_BRI_percentageMax: 0.05f, fireSmokeTrailPercentage: 20,
    fireSmokeParam: &fxparam_atat_destroy_debris_fire_smoke_gnd, fireTrailPercentage: 0, fireTrailParam: 0, smokeTrailPercentage: 0,
    smokeTrailParam: 0,
};

const FXPARAM_Smoke fxparam_atat_head_blowup_smoke = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f}, lod: {{50.0f, 160.0f, 400.0f}},
    startsAtHit: false, isUpright: 1, blend: true, additiveBlend: 0, sizeOfPool: 64, numParticles: 50, preRollSec: 1.0f, emitRadiusMin: 0.5f,
    emitRadiusMax: 0.5f, emitAngleMin: 0.0f, emitAngleMax: 13.0f, releasePerSec: 8.0f, releasePerSecVariation: 0.0f, releaseDecrease: 0.0f,
    releaseDecreaseVariation: 0.0f, lifeTime: 2.0f, lifeTimeVariation: 0.1f, size: 2.0f, sizeVariation: 0.2f, sizeScale: 0.0f, sizeScaleGrow: 3.0f,
    endSize: 3.0f, endSizeVariation: 0.2f, sizeSquish: 0.8f, unk_9c: 1.2f, speed: 1.1f, speedVariation: 1.1f, riseMin: 1.0f, riseMax: 4.0f, frameSpeed: 2.8f,
    frameSpeedVariation: 0.1f, rotMinDPS: 12, rotMaxDPS: 20, alphaDecrease: 30.0f, stopsLoopingEarly: 0, colors: {{32, 32, 32, 200}, {64, 64, 64, 240}}, withHeat: 0,
    useOffset: true, attachOffset: VEC3(0.0f, 2.5f, -1.0f), attachPartName: "tar_body_01", attachToObject: true, stopsWithoutOwner: 1,
};

FxPart vfx_atat_head_blow_up_debris_parts[] = {
    {FX_FINAL_DEBRIS, &fxparam_atat_head_blowup_debris},
    {FX_SMOKE, &fxparam_atat_head_blowup_smoke},
    {FX_LIST_END},
};

FxBranch vfx_atat_head_blow_up_debris_branches[] = {{0, FX_ALWAYS, vfx_atat_head_blow_up_debris_parts}};
FxGroup vfx_atat_head_blow_up_debris_group = {0, 1, vfx_atat_head_blow_up_debris_branches};
FxEvent vfx_atat_head_blow_up_debris[] = {{"all", 0, false, {group: &vfx_atat_head_blow_up_debris_group}}};

const FXPARAM_EXPLO_CLUSTER fxparam_atat_head_blowup_explo = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, -2.0f), pLocName: 0,
    useObjPos: false, useClsnP: false, useObjBSphere: false, usePropertyName: 0, minCount: 5, maxCount: 5, radius: 0.5f, radiusMinMul: 0,
    radiusMaxMul: 5, scatterShape: VEC3(1.0f, 1.0f, 1.0f), useUpperSphereHalfOnly: false, sizeRadRelative: false, size: 0.8f,
    sizeMinMul: 8, sizeMaxMul: 12, animSpeed: 1.0f, animSpeedMinMul: 40, animSpeedMaxMul: 58, rotate: 1.0f, rotateMinMul: 6,
    rotateMaxMul: 12, rndDelay: 0.01f, rndDelayMinMul: 0, rndDelayMaxMul: 6, firstAtCenter: true, firstExtraScale: 1.5f,
    firstFrameOffset: 0.0f, firstDisplace: VEC3(0.0f, 0.0f, 0.0f), createLight: true, createLightEvery: false, createDetail: false,
    createDetailEvery: false, createGlow: true, createGlowEvery: false, glowScale: 2.0f,
};

FxPart vfx_atat_head_blow_up_parts[] = {
    {FX_EXPLO_CLUSTER, &fxparam_atat_head_blowup_explo},
    {FX_SMOKE_MAVERICK, &fxparam_atat_head_blowup_smoke},
    {FX_LIST_END},
};

FxBranch vfx_atat_head_blow_up_branches[] = {{0, FX_ALWAYS, vfx_atat_head_blow_up_parts}};
FxGroup vfx_atat_head_blow_up_group = {0, 1, vfx_atat_head_blow_up_branches};
FxEvent vfx_atat_head_blow_up[] = {{"all", 0, false, {group: &vfx_atat_head_blow_up_group}}};

const FXPARAM_SmokeMaverick fxparam_atat_head_blowup_smoke_x = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    startsAtHit: false, diameter: 12.0f, diameterAdd: 0.0f, growth: 1.0f, aniSpd: 12.0f, aniSpdAdd: 2.0f, startFrm: 0.0f, delay: 0.0f,
    fadeOut: 0.0f, colors: {{0, 0, 0, 200}, {0, 0, 0, 200}}, parentObjSpeedScale: 0.0f, velocity: VEC3(0.0f, 0.0f, 0.0f),
    unk_58: VEC3(0.0f, 0.0f, 0.0f),
};

const FXPARAM_EXPLO_AT_CLSN_P fxusrprm_fx_bloke_hit = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f},
    diameter: 6.0f, diameterRndAdd: 1.5f, speedScale: 3.0f, speedScaleRndAdd: 1.0f, rotMinDPS: 12, rotMaxDPS: 20, startDelay: -0.1f,
    createLight: false, createDetail: true, createGlowSingle: true,
};

FxPart vfx_bloke_hit_parts[] = {
    {FX_EXPLO_AT_CLSN_P, &fxusrprm_fx_bloke_hit},
    {FX_LIST_END},
};

FxBranch vfx_bloke_hit_branches[] = {{0, FX_ALWAYS, vfx_bloke_hit_parts}};
FxGroup vfx_bloke_hit_group = {0, 1, vfx_bloke_hit_branches};
FxEvent vfx_bloke_hit[] = {{"all", 0, false, {group: &vfx_bloke_hit_group}}};

const FXPARAM_L3DCustomSparks fxparam_gen_stat_hit_sparks = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 2.0f, 1.0f}, lod: {{50.0f, 100.0f, 200.0f}},
    inLocalCoords: 0, sizeOfPool: 16, preRoll: 0.1f, emitterLifeTime: 0.1f, minSparksPerBurst: 16, maxSparksPerBurst: 16,
    pauseAfterBurst: 10.0f, pauseMaxMultiplier: 20, releasePerSecMin: 60.0f, releasePerSecMax: 80.0f, emitRadiusMin: 0.1f,
    emitRadiusMax: 0.1f, emitHeightMin: 0.0f, emitHeightMax: 0.0f, emitAngleMin: 4.0f, emitAngleMax: 20.0f, emitSpeedMin: 0.5f,
    emitSpeedMax: 1.4f, lifetime: 0.1f, lifetimeMaxMultiplier: 8, gravity: 4.0f, length: 0.04f, lengthMaxMultiplier: 3,
    colors: {
        {{255, 244, 238, 200}, {222, 143, 18, 200}}, {{255, 183, 120, 200}, {255, 248, 118, 200}},
        {{255, 157, 128, 200}, {212, 237, 255, 200}},
    },
    fadeSpeedMin: 80.0f, fadeSpeedMax: 140.0f, glowColor1: {255, 142, 82, 200}, glowColor2: {255, 255, 255, 200}, glowIntensityMin: 200,
    glowIntensityMax: 200, glowSize: 1.0f, counterscaleDistance: 50.0f, counterScaleMinSize: 16, counterScaleMaxSize: 64,
    frontPointScale: 1.5f,
};

const FXPARAM_SmokeMaverick fxparam_gen_stat_hit_smoke = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    startsAtHit: true, diameter: 0.1f, diameterAdd: 0.0f, growth: 0.2f, aniSpd: 20.0f, aniSpdAdd: 0.0f, startFrm: 0.0f, delay: 0.0f,
    fadeOut: 100.0f, colors: {{251, 251, 251, 194}, {243, 243, 243, 150}}, parentObjSpeedScale: 1.0f, velocity: VEC3(0.0f, 0.0f, 0.0f),
    unk_58: VEC3(0.0f, 0.0f, 0.0f),
};

FxPart vfx_generic_static_hit_ground_parts[] = {
    {FX_L3D_CUSTOM_SPARKS, &fxparam_gen_stat_hit_sparks},
    {FX_SMOKE_MAVERICK, &fxparam_gen_stat_hit_smoke},
    {FX_LIST_END},
};

FxPart vfx_generic_static_hit_space_parts[] = {
    {FX_L3D_CUSTOM_SPARKS, &fxparam_world_hit_tile_building_sparks_space},
    {FX_LIST_END},
};

FxPart vfx_generic_static_hit_atmosphere_parts[] = {
    {FX_L3D_CUSTOM_SPARKS, &fxparam_world_hit_tile_building_sparks_atmo},
    {FX_LIST_END},
};

FxStep vfx_generic_static_hit_steps[] = {
    FX_GOTO_IF(FX_ON_GROUND, 3), // 0
    FX_START_PARTS_IF(FX_IN_SPACE, vfx_generic_static_hit_space_parts, vfx_generic_static_hit_atmosphere_parts), // 1
    FX_STOP, // 2
    FX_START_PARTS(vfx_generic_static_hit_ground_parts), // 3
    FX_END, // 4
};

FxEvent vfx_generic_static_hit[] = {{"all", 0, true, {steps: vfx_generic_static_hit_steps}}};

const FXPARAM_Smoke fxparam_craft_debris_smoke = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f}, lod: {{1000.0f, 1000.0f, 1000.0f}},
    startsAtHit: false, isUpright: 0, blend: false, additiveBlend: 0, sizeOfPool: 96, numParticles: 64, preRollSec: 0.0f, emitRadiusMin: 0.5f,
    emitRadiusMax: 1.0f, emitAngleMin: 0.0f, emitAngleMax: 30.0f, releasePerSec: 60.0f, releasePerSecVariation: 0.2f,
    releaseDecrease: 0.0f, releaseDecreaseVariation: 0.0f, lifeTime: 0.0f, lifeTimeVariation: 0.0f, size: 6.0f, sizeVariation: 0.1f,
    sizeScale: 1.0f, sizeScaleGrow: 0.0f, endSize: 9.0f, endSizeVariation: 0.1f, sizeSquish: 0.8f, unk_9c: 1.2f, speed: 4.0f, speedVariation: 0.0f,
    riseMin: 0.0f, riseMax: 0.0f, frameSpeed: 200.0f, frameSpeedVariation: 0.2f, rotMinDPS: 12, rotMaxDPS: 20, alphaDecrease: 800.0f, stopsLoopingEarly: 0,
    colors: {{32, 32, 32, 160}, {64, 64, 64, 210}}, withHeat: 0, useOffset: false, attachOffset: VEC3(0.0f, 0.0f, 0.0f), attachPartName: 0,
    attachToObject: true, stopsWithoutOwner: 1,
};

const FXPARAM_FireBurst fxparam_fx_craft_debris_fire = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f}, lod: {{1000.0f, 3000.0f, 5000.0f}},
    sizeOfPool: 32, numParticlesMin: 4, numParticlesMax: 6, releasePerSecMin: 40.0f, releasePerSecMax: 55.0f, emitSpeedMin: 0.0f,
    emitSpeedMax: 0.0f, animTimeScaleMin: 2.0f, animTimeScaleMax: 2.0f, emitSizeMin: 15.0f, emitSizeMax: 20.0f, sizeGrowMin: 0.0f,
    sizeGrowMax: 0.0f, sizeSquishMin: 1.0f, sizeSquishMax: 1.0f, rotMinDPS: 12, rotMaxDPS: 20, emitRadiusMin: 1.0f, emitRadiusMax: 3.0f,
    emitAngleMin: 2.0f, emitAngleMax: 8.0f, emitOutwardOnly: 0, attached: 1, lightRadius: 0.0f, lightSetting: 0,
    emitterMoveDir: VEC3(0.0f, 0.0f, 0.0f), offsetVector: VEC3(0.0f, 0.0f, 0.0f), enableTint: 0, tint: {{0, 0, 0, 0}, {0, 0, 0, 0}},
};

FxPart vfx_craftdebris_fire_parts[] = {
    {FX_FIRE_BURST, &fxparam_fx_craft_debris_fire},
    {FX_LIST_END},
};

FxBranch vfx_craftdebris_fire_branches[] = {{0, FX_ALWAYS, vfx_craftdebris_fire_parts}};
FxGroup vfx_craftdebris_fire_group = {0, 1, vfx_craftdebris_fire_branches};
FxEvent vfx_craftdebris_fire[] = {{"all", 0, false, {group: &vfx_craftdebris_fire_group}}};

const FXPARAM_ShapeDebris fxparam_shape_debris_craft_explo = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 600.0f, 1.0f},
    sizeOfPool: 500, usesSmallModels: 0, particleVolumeInM3: 68.0f, sizeUpscaleMax: 1.0f, minOf1perVolume: 1, size: 1.0f, sizeMinMul: 1, sizeMaxMul: 20, verticalBoostMin: 40.0f,
    verticalBoostMax: 80.0f, gravity: 200.0f, parentObjSpeedScale: 0.8f, speedMin: 400.0f, speedMax: 750.0f, lifeTimeMin: 1.0f,
    lifeTimeRndAdd: 15.0f, spinBySpeed: 1, spinDegPerSecMin: 300.0f, spinDegPerSecMax: 700.0f, unk_7c: 0, fireSmokeTrailPercentage: 0,
    fireSmokeParam: 0, fireTrailPercentage: 0, fireTrailParam: 0, smokeTrailPercentage: 0, smokeTrailParam: 0, fadeOutWhenLifeBelow: 0.5f,
    lightEmitterCollectRadius: 200.0f, speedDecayAfterTime: 0.1f, speedDecayUpToTime: 1.5f, speedDecayMinSpeedThreshold: 100.0f,
    speedDecayPerSecond: 400.0f, speedDecayGravAfterTime: 0.1f, speedDecayGravUpToTime: 1.5f, speedDecayGravMinSpeedThreshold: 100.0f,
    speedDecayGravPerSecond: 400.0f, collWith3do: false, bounceEvery: 1, minBounces: 1, maxBounces: 2, bounceFrictionScale: 0.1f,
    bounceSpinDecay: 0.9f, createMarks: true, markType: true, markScale: 1.0f, markColors: {{2, 1, 1, 251}, {34, 34, 35, 255}}, markDuration: 30.0f,
};

const FXPARAM_Shocksphere fxparam_shocksphere_craft_explo = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f},
    useObjectShape: 1, expandRetract: 1, atBSphereCenter: 1, alwaysUpright: 0, startShape: VEC3(1.0f, 1.0f, 1.0f),
    endShape: VEC3(1.0f, 1.0f, 1.0f), startSizeMin: 0.1f, startSizeMax: 0.1f, endSizeMin: 1.0f, endSizeMax: 1.0f, timeMin: 0.24f,
    timeMax: 0.32f, timeAlphaFadeStart: 0.6f, timeIntoScale: 0.4f, attach2Object: 0, customTint: 0, tintIsRange: 0, alternateTexture: 0,
    tintA: {255, 255, 255, 200}, tintB: {255, 255, 255, 150}, spinMajorAxisOnly: 1, minSpinDeg: 500.0f, maxSpinDeg: 600.0f,
    dirAndSpeed: VEC3(0.0f, 0.0f, 0.0f),
};

const FXPARAM_FireBurst fxparam_fire_burst_shape_craft_explo01 = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 100.0f, 1.0f}, lod: {{2000.0f, 4000.0f, 6000.0f}},
    sizeOfPool: 100, numParticlesMin: 80, numParticlesMax: 120, releasePerSecMin: 60.0f, releasePerSecMax: 60.0f, emitSpeedMin: 0.0f,
    emitSpeedMax: 0.0f, animTimeScaleMin: 2.0f, animTimeScaleMax: 2.0f, emitSizeMin: 5.0f, emitSizeMax: 20.0f, sizeGrowMin: 0.0f,
    sizeGrowMax: 0.0f, sizeSquishMin: 0.8f, sizeSquishMax: 1.2f, rotMinDPS: 12, rotMaxDPS: 20, emitRadiusMin: 1.0f, emitRadiusMax: 3.0f,
    emitAngleMin: 1.0f, emitAngleMax: 2.0f, emitOutwardOnly: 0, attached: 0, lightRadius: 0.0f, lightSetting: 0,
    emitterMoveDir: VEC3(0.0f, 0.0f, 0.0f), offsetVector: VEC3(0.0f, 0.0f, 0.0f), enableTint: 1,
    tint: {{255, 120, 120, 255}, {255, 120, 120, 255}},
};

const FXPARAM_FireBurst fxparam_fire_burst_shape_craft_explo02 = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 50.0f, 1.0f}, lod: {{2000.0f, 4000.0f, 6000.0f}},
    sizeOfPool: 32, numParticlesMin: 32, numParticlesMax: 96, releasePerSecMin: 80.0f, releasePerSecMax: 80.0f, emitSpeedMin: 0.0f,
    emitSpeedMax: 0.0f, animTimeScaleMin: 3.0f, animTimeScaleMax: 4.0f, emitSizeMin: 2.0f, emitSizeMax: 8.0f, sizeGrowMin: 0.0f,
    sizeGrowMax: 0.0f, sizeSquishMin: 0.8f, sizeSquishMax: 1.2f, rotMinDPS: 120, rotMaxDPS: 200, emitRadiusMin: 0.0f, emitRadiusMax: 0.0f,
    emitAngleMin: 1.0f, emitAngleMax: 2.0f, emitOutwardOnly: 0, attached: 0, lightRadius: 0.0f, lightSetting: 0,
    emitterMoveDir: VEC3(0.0f, 0.0f, 0.0f), offsetVector: VEC3(0.0f, 0.0f, 0.0f), enableTint: 1,
    tint: {{255, 255, 255, 255}, {255, 230, 230, 255}},
};

const FXPARAM_FireBurst fxparam_fire_burst_shape_craft_explo03 = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 80.0f, 1.0f}, lod: {{2000.0f, 4000.0f, 6000.0f}},
    sizeOfPool: 64, numParticlesMin: 16, numParticlesMax: 48, releasePerSecMin: 40.0f, releasePerSecMax: 40.0f, emitSpeedMin: 0.0f,
    emitSpeedMax: 0.0f, animTimeScaleMin: 2.2f, animTimeScaleMax: 3.2f, emitSizeMin: 10.0f, emitSizeMax: 15.0f, sizeGrowMin: 1.0f,
    sizeGrowMax: 1.0f, sizeSquishMin: 1.0f, sizeSquishMax: 1.4f, rotMinDPS: 12, rotMaxDPS: 20, emitRadiusMin: 0.0f, emitRadiusMax: 0.0f,
    emitAngleMin: 1.0f, emitAngleMax: 2.0f, emitOutwardOnly: 0, attached: 0, lightRadius: 0.0f, lightSetting: 0,
    emitterMoveDir: VEC3(0.0f, 0.0f, 0.0f), offsetVector: VEC3(0.0f, 0.0f, 0.0f), enableTint: 0,
    tint: {{255, 255, 255, 255}, {255, 255, 255, 255}},
};

const FXPARAM_FireBurstShape fxparam_fire_burst_shape_craft_explo = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    numberOfBurstMin: 40, numberOfBurstMax: 50, burstParam1: &fxparam_fire_burst_shape_craft_explo01,
    burstParam2: &fxparam_fire_burst_shape_craft_explo02, burstParam3: &fxparam_fire_burst_shape_craft_explo02,
    burstParam4: &fxparam_fire_burst_shape_craft_explo03, emitterSpeedMin: 100.0f, emitterSpeedMax: 320.0f, emitterGravity: 100.0f,
};

const FXPARAM_EXPLO_AT_OBJ_CENTER fxparam_single_xplo_craft_explo = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    atBSphereCenter: true, minCount: 0, maxCount: 0, minScatterRadiusScale: 0.0f, maxScatterRadiusScale: 0.0f, minDiameterScale: 5.0f,
    diameterRndAddScale: 0.0f, speedScale: 1.0f, speedScaleRndAdd: 0.0f, rotMinDPS: 12, rotMaxDPS: 20, startDelay: 0.0f,
    createLight: false, createDetail: true, createGlowSingle: true, createGlowEvery: true,
};

const FXPARAM_ExploLight fxparam_light_craft_explo = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    localOffset: VEC3(0.0f, 0.0f, 0.0f), radius: 400.0f, totalTimeMin: 0.8f, totalTimeMax: 0.8f, fadeBeforeEndMin: 0.2f,
    fadeBeforeEndMax: 0.2f, defaultPalette: 1, defaultModPalette: 0, modulationSpeed: 0.0f, numColors: 0,
    colors: {
        {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150},
        {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150},
        {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150},
    },
};

const FXPARAM_ShapeDebris fxparam_shape_debris_craft_explo_medium = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 600.0f, 1.0f},
    sizeOfPool: 300, usesSmallModels: 0, particleVolumeInM3: 50.0f, sizeUpscaleMax: 1.0f, minOf1perVolume: 1, size: 1.0f, sizeMinMul: 1, sizeMaxMul: 12, verticalBoostMin: 40.0f,
    verticalBoostMax: 80.0f, gravity: 200.0f, parentObjSpeedScale: 0.8f, speedMin: 400.0f, speedMax: 750.0f, lifeTimeMin: 1.0f, lifeTimeRndAdd: 5.0f,
    spinBySpeed: 1, spinDegPerSecMin: 300.0f, spinDegPerSecMax: 700.0f, unk_7c: 0, fireSmokeTrailPercentage: 0, fireSmokeParam: 0,
    fireTrailPercentage: 0, fireTrailParam: 0, smokeTrailPercentage: 0, smokeTrailParam: 0, fadeOutWhenLifeBelow: 0.5f,
    lightEmitterCollectRadius: 200.0f, speedDecayAfterTime: 0.1f, speedDecayUpToTime: 1.5f, speedDecayMinSpeedThreshold: 100.0f,
    speedDecayPerSecond: 400.0f, speedDecayGravAfterTime: 0.1f, speedDecayGravUpToTime: 1.5f, speedDecayGravMinSpeedThreshold: 100.0f,
    speedDecayGravPerSecond: 400.0f, collWith3do: true, bounceEvery: 5, minBounces: 1, maxBounces: 1, bounceFrictionScale: 0.4f,
    bounceSpinDecay: 0.9f, createMarks: false, markType: true, markScale: 0.5f, markColors: {{160, 0, 0, 200}, {200, 0, 0, 200}}, markDuration: 2.0f,
};

const FXPARAM_FireBurst fxparam_fire_burst_shape_craft_explo_medium01 = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 100.0f, 1.0f}, lod: {{2000.0f, 4000.0f, 6000.0f}},
    sizeOfPool: 100, numParticlesMin: 80, numParticlesMax: 120, releasePerSecMin: 60.0f, releasePerSecMax: 60.0f, emitSpeedMin: 0.0f,
    emitSpeedMax: 0.0f, animTimeScaleMin: 2.0f, animTimeScaleMax: 2.0f, emitSizeMin: 5.0f, emitSizeMax: 20.0f, sizeGrowMin: 0.0f,
    sizeGrowMax: 0.0f, sizeSquishMin: 1.0f, sizeSquishMax: 1.0f, rotMinDPS: 12, rotMaxDPS: 20, emitRadiusMin: 1.0f, emitRadiusMax: 3.0f,
    emitAngleMin: 1.0f, emitAngleMax: 2.0f, emitOutwardOnly: 0, attached: 0, lightRadius: 0.0f, lightSetting: 0,
    emitterMoveDir: VEC3(0.0f, 0.0f, 0.0f), offsetVector: VEC3(0.0f, 0.0f, 0.0f), enableTint: 1,
    tint: {{255, 120, 120, 255}, {255, 120, 120, 255}},
};

const FXPARAM_FireBurst fxparam_fire_burst_shape_craft_explo_medium02 = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 50.0f, 1.0f}, lod: {{2000.0f, 4000.0f, 6000.0f}},
    sizeOfPool: 32, numParticlesMin: 32, numParticlesMax: 96, releasePerSecMin: 80.0f, releasePerSecMax: 80.0f, emitSpeedMin: 0.0f,
    emitSpeedMax: 0.0f, animTimeScaleMin: 3.0f, animTimeScaleMax: 4.0f, emitSizeMin: 2.0f, emitSizeMax: 8.0f, sizeGrowMin: 0.0f,
    sizeGrowMax: 0.0f, sizeSquishMin: 0.8f, sizeSquishMax: 1.2f, rotMinDPS: 120, rotMaxDPS: 200, emitRadiusMin: 0.0f, emitRadiusMax: 0.0f,
    emitAngleMin: 1.0f, emitAngleMax: 2.0f, emitOutwardOnly: 0, attached: 0, lightRadius: 0.0f, lightSetting: 0,
    emitterMoveDir: VEC3(0.0f, 0.0f, 0.0f), offsetVector: VEC3(0.0f, 0.0f, 0.0f), enableTint: 1,
    tint: {{255, 255, 255, 255}, {255, 230, 230, 255}},
};

const FXPARAM_FireBurst fxparam_fire_burst_shape_craft_explo_medium03 = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 80.0f, 1.0f}, lod: {{2000.0f, 4000.0f, 6000.0f}},
    sizeOfPool: 64, numParticlesMin: 16, numParticlesMax: 48, releasePerSecMin: 40.0f, releasePerSecMax: 40.0f, emitSpeedMin: 0.0f,
    emitSpeedMax: 0.0f, animTimeScaleMin: 2.8f, animTimeScaleMax: 2.8f, emitSizeMin: 10.0f, emitSizeMax: 15.0f, sizeGrowMin: 1.0f,
    sizeGrowMax: 1.0f, sizeSquishMin: 1.0f, sizeSquishMax: 1.4f, rotMinDPS: 12, rotMaxDPS: 20, emitRadiusMin: 0.0f, emitRadiusMax: 0.0f,
    emitAngleMin: 1.0f, emitAngleMax: 2.0f, emitOutwardOnly: 0, attached: 0, lightRadius: 0.0f, lightSetting: 0,
    emitterMoveDir: VEC3(0.0f, 0.0f, 0.0f), offsetVector: VEC3(0.0f, 0.0f, 0.0f), enableTint: 0,
    tint: {{255, 255, 255, 255}, {255, 255, 255, 255}},
};

const FXPARAM_FireBurstShape fxparam_fire_burst_shape_craft_explo_medium = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    numberOfBurstMin: 20, numberOfBurstMax: 30, burstParam1: &fxparam_fire_burst_shape_craft_explo_medium01,
    burstParam2: &fxparam_fire_burst_shape_craft_explo_medium02, burstParam3: &fxparam_fire_burst_shape_craft_explo_medium02,
    burstParam4: &fxparam_fire_burst_shape_craft_explo_medium03, emitterSpeedMin: 100.0f, emitterSpeedMax: 320.0f, emitterGravity: 100.0f,
};

const FXPARAM_EXPLO_AT_OBJ_CENTER fxparam_single_xplo_craft_explo_medium = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    atBSphereCenter: true, minCount: 0, maxCount: 0, minScatterRadiusScale: 0.0f, maxScatterRadiusScale: 0.0f, minDiameterScale: 4.0f,
    diameterRndAddScale: 0.0f, speedScale: 1.5f, speedScaleRndAdd: 0.0f, rotMinDPS: 12, rotMaxDPS: 20, startDelay: 0.0f,
    createLight: false, createDetail: true, createGlowSingle: true, createGlowEvery: true,
};

const FXPARAM_ExploLight fxparam_light_craft_explo_medium = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    localOffset: VEC3(0.0f, 0.0f, 0.0f), radius: 300.0f, totalTimeMin: 0.8f, totalTimeMax: 0.8f, fadeBeforeEndMin: 0.2f,
    fadeBeforeEndMax: 0.2f, defaultPalette: 1, defaultModPalette: 0, modulationSpeed: 0.0f, numColors: 0,
    colors: {
        {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150},
        {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150},
        {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150},
    },
};

const FXPARAM_ShapeDebris fxparam_shape_debris_craft_explo_small = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 600.0f, 1.0f},
    sizeOfPool: 300, usesSmallModels: 0, particleVolumeInM3: 5.0f, sizeUpscaleMax: 1.0f, minOf1perVolume: 1, size: 0.5f, sizeMinMul: 4, sizeMaxMul: 10, verticalBoostMin: 20.0f,
    verticalBoostMax: 40.0f, gravity: 140.0f, parentObjSpeedScale: 0.8f, speedMin: 150.0f, speedMax: 300.0f, lifeTimeMin: 1.0f, lifeTimeRndAdd: 5.0f,
    spinBySpeed: 1, spinDegPerSecMin: 300.0f, spinDegPerSecMax: 700.0f, unk_7c: 0, fireSmokeTrailPercentage: 0, fireSmokeParam: 0,
    fireTrailPercentage: 0, fireTrailParam: 0, smokeTrailPercentage: 0, smokeTrailParam: 0, fadeOutWhenLifeBelow: 0.5f,
    lightEmitterCollectRadius: 200.0f, speedDecayAfterTime: 0.1f, speedDecayUpToTime: 1.5f, speedDecayMinSpeedThreshold: 100.0f,
    speedDecayPerSecond: 400.0f, speedDecayGravAfterTime: 0.1f, speedDecayGravUpToTime: 1.5f, speedDecayGravMinSpeedThreshold: 100.0f,
    speedDecayGravPerSecond: 400.0f, collWith3do: true, bounceEvery: 5, minBounces: 1, maxBounces: 1, bounceFrictionScale: 0.4f,
    bounceSpinDecay: 0.9f, createMarks: false, markType: true, markScale: 0.5f, markColors: {{160, 0, 0, 200}, {200, 0, 0, 200}}, markDuration: 2.0f,
};

const FXPARAM_ShapeDebris fxparam_shape_debris_craft_explo_small_2 = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 600.0f, 1.0f},
    sizeOfPool: 384, usesSmallModels: 0, particleVolumeInM3: 1.0f, sizeUpscaleMax: 1.0f, minOf1perVolume: 1, size: 0.5f, sizeMinMul: 4, sizeMaxMul: 8, verticalBoostMin: 20.0f,
    verticalBoostMax: 40.0f, gravity: 140.0f, parentObjSpeedScale: 0.8f, speedMin: 150.0f, speedMax: 300.0f, lifeTimeMin: 1.0f, lifeTimeRndAdd: 5.0f,
    spinBySpeed: 1, spinDegPerSecMin: 300.0f, spinDegPerSecMax: 700.0f, unk_7c: 0, fireSmokeTrailPercentage: 0, fireSmokeParam: 0,
    fireTrailPercentage: 0, fireTrailParam: 0, smokeTrailPercentage: 0, smokeTrailParam: 0, fadeOutWhenLifeBelow: 0.5f,
    lightEmitterCollectRadius: 200.0f, speedDecayAfterTime: 0.1f, speedDecayUpToTime: 1.5f, speedDecayMinSpeedThreshold: 100.0f,
    speedDecayPerSecond: 400.0f, speedDecayGravAfterTime: 0.1f, speedDecayGravUpToTime: 1.5f, speedDecayGravMinSpeedThreshold: 100.0f,
    speedDecayGravPerSecond: 400.0f, collWith3do: true, bounceEvery: 5, minBounces: 1, maxBounces: 1, bounceFrictionScale: 0.4f,
    bounceSpinDecay: 0.9f, createMarks: false, markType: true, markScale: 0.5f, markColors: {{160, 0, 0, 200}, {200, 0, 0, 200}}, markDuration: 2.0f,
};

const FXPARAM_ShapeDebris fxparam_shape_debris_craft_explo_small_gnd = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 600.0f, 1.0f},
    sizeOfPool: 192, usesSmallModels: 0, particleVolumeInM3: 1.0f, sizeUpscaleMax: 1.0f, minOf1perVolume: 1, size: 0.1f, sizeMinMul: 3, sizeMaxMul: 10, verticalBoostMin: 10.0f,
    verticalBoostMax: 18.0f, gravity: 60.0f, parentObjSpeedScale: 0.8f, speedMin: 20.0f, speedMax: 50.0f, lifeTimeMin: 1.0f, lifeTimeRndAdd: 5.0f,
    spinBySpeed: 1, spinDegPerSecMin: 300.0f, spinDegPerSecMax: 700.0f, unk_7c: 0, fireSmokeTrailPercentage: 0, fireSmokeParam: 0,
    fireTrailPercentage: 0, fireTrailParam: 0, smokeTrailPercentage: 0, smokeTrailParam: 0, fadeOutWhenLifeBelow: 0.5f,
    lightEmitterCollectRadius: 200.0f, speedDecayAfterTime: 0.1f, speedDecayUpToTime: 1.5f, speedDecayMinSpeedThreshold: 100.0f,
    speedDecayPerSecond: 400.0f, speedDecayGravAfterTime: 0.1f, speedDecayGravUpToTime: 1.5f, speedDecayGravMinSpeedThreshold: 100.0f,
    speedDecayGravPerSecond: 400.0f, collWith3do: true, bounceEvery: 5, minBounces: 1, maxBounces: 1, bounceFrictionScale: 0.4f,
    bounceSpinDecay: 0.9f, createMarks: false, markType: true, markScale: 0.5f, markColors: {{160, 0, 0, 200}, {200, 0, 0, 200}}, markDuration: 2.0f,
};

const FXPARAM_FireBurst fxparam_fire_burst_shape_craft_explo_small01 = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 50.0f, 1.0f}, lod: {{2000.0f, 4000.0f, 6000.0f}},
    sizeOfPool: 32, numParticlesMin: 32, numParticlesMax: 96, releasePerSecMin: 80.0f, releasePerSecMax: 80.0f, emitSpeedMin: 0.0f,
    emitSpeedMax: 0.0f, animTimeScaleMin: 3.0f, animTimeScaleMax: 4.0f, emitSizeMin: 5.0f, emitSizeMax: 8.0f, sizeGrowMin: 0.0f,
    sizeGrowMax: 0.0f, sizeSquishMin: 0.8f, sizeSquishMax: 1.4f, rotMinDPS: 12, rotMaxDPS: 20, emitRadiusMin: 0.0f, emitRadiusMax: 0.0f,
    emitAngleMin: 1.0f, emitAngleMax: 2.0f, emitOutwardOnly: 0, attached: 0, lightRadius: 0.0f, lightSetting: 0,
    emitterMoveDir: VEC3(0.0f, 0.0f, 0.0f), offsetVector: VEC3(0.0f, 0.0f, 0.0f), enableTint: 1,
    tint: {{255, 255, 255, 255}, {255, 200, 200, 255}},
};

const FXPARAM_FireBurst fxparam_fire_burst_shape_craft_explo_small02 = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 80.0f, 1.0f}, lod: {{2000.0f, 4000.0f, 6000.0f}},
    sizeOfPool: 64, numParticlesMin: 16, numParticlesMax: 48, releasePerSecMin: 40.0f, releasePerSecMax: 40.0f, emitSpeedMin: 0.0f,
    emitSpeedMax: 0.0f, animTimeScaleMin: 2.8f, animTimeScaleMax: 2.8f, emitSizeMin: 7.0f, emitSizeMax: 11.0f, sizeGrowMin: 1.0f,
    sizeGrowMax: 1.0f, sizeSquishMin: 1.0f, sizeSquishMax: 1.4f, rotMinDPS: 12, rotMaxDPS: 30, emitRadiusMin: 0.0f, emitRadiusMax: 0.0f,
    emitAngleMin: 1.0f, emitAngleMax: 2.0f, emitOutwardOnly: 0, attached: 0, lightRadius: 0.0f, lightSetting: 0,
    emitterMoveDir: VEC3(0.0f, 0.0f, 0.0f), offsetVector: VEC3(0.0f, 0.0f, 0.0f), enableTint: 1,
    tint: {{255, 220, 220, 255}, {255, 200, 200, 255}},
};

const FXPARAM_FireBurstShape fxparam_fire_burst_shape_craft_explo_small = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    numberOfBurstMin: 7, numberOfBurstMax: 14, burstParam1: &fxparam_fire_burst_shape_craft_explo_small01,
    burstParam2: &fxparam_fire_burst_shape_craft_explo_small01, burstParam3: &fxparam_fire_burst_shape_craft_explo_small02,
    burstParam4: &fxparam_fire_burst_shape_craft_explo_small02, emitterSpeedMin: 100.0f, emitterSpeedMax: 200.0f, emitterGravity: 120.0f,
};

const FXPARAM_FireBurst fxparam_fire_burst_shape_craft_explo_small01_gnd = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 50.0f, 1.0f}, lod: {{2000.0f, 4000.0f, 6000.0f}},
    sizeOfPool: 32, numParticlesMin: 32, numParticlesMax: 96, releasePerSecMin: 80.0f, releasePerSecMax: 80.0f, emitSpeedMin: 0.0f,
    emitSpeedMax: 0.0f, animTimeScaleMin: 3.0f, animTimeScaleMax: 4.0f, emitSizeMin: 1.0f, emitSizeMax: 2.4f, sizeGrowMin: 0.0f,
    sizeGrowMax: 0.0f, sizeSquishMin: 1.0f, sizeSquishMax: 1.0f, rotMinDPS: 12, rotMaxDPS: 20, emitRadiusMin: 0.0f, emitRadiusMax: 0.0f,
    emitAngleMin: 1.0f, emitAngleMax: 2.0f, emitOutwardOnly: 0, attached: 0, lightRadius: 0.0f, lightSetting: 0,
    emitterMoveDir: VEC3(0.0f, 0.0f, 0.0f), offsetVector: VEC3(0.0f, 0.0f, 0.0f), enableTint: 1,
    tint: {{255, 255, 255, 255}, {255, 220, 220, 255}},
};

const FXPARAM_FireBurst fxparam_fire_burst_shape_craft_explo_small02_gnd = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 80.0f, 1.0f}, lod: {{2000.0f, 4000.0f, 6000.0f}},
    sizeOfPool: 64, numParticlesMin: 16, numParticlesMax: 48, releasePerSecMin: 40.0f, releasePerSecMax: 40.0f, emitSpeedMin: 0.0f,
    emitSpeedMax: 0.0f, animTimeScaleMin: 2.8f, animTimeScaleMax: 2.8f, emitSizeMin: 2.0f, emitSizeMax: 4.0f, sizeGrowMin: 1.0f,
    sizeGrowMax: 1.0f, sizeSquishMin: 1.0f, sizeSquishMax: 1.4f, rotMinDPS: 12, rotMaxDPS: 20, emitRadiusMin: 0.0f, emitRadiusMax: 0.0f,
    emitAngleMin: 1.0f, emitAngleMax: 2.0f, emitOutwardOnly: 0, attached: 0, lightRadius: 0.0f, lightSetting: 0,
    emitterMoveDir: VEC3(0.0f, 0.0f, 0.0f), offsetVector: VEC3(0.0f, 0.0f, 0.0f), enableTint: 1,
    tint: {{255, 220, 220, 255}, {255, 180, 180, 255}},
};

const FXPARAM_FireBurstShape fxparam_fire_burst_shape_craft_explo_small_gnd = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    numberOfBurstMin: 14, numberOfBurstMax: 26, burstParam1: &fxparam_fire_burst_shape_craft_explo_small01_gnd,
    burstParam2: &fxparam_fire_burst_shape_craft_explo_small01_gnd, burstParam3: &fxparam_fire_burst_shape_craft_explo_small02_gnd,
    burstParam4: &fxparam_fire_burst_shape_craft_explo_small02_gnd, emitterSpeedMin: 50.0f, emitterSpeedMax: 80.0f, emitterGravity: 60.0f,
};

const FXPARAM_EXPLO_AT_OBJ_CENTER fxparam_single_xplo_craft_explo_small = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    atBSphereCenter: true, minCount: 0, maxCount: 0, minScatterRadiusScale: 0.0f, maxScatterRadiusScale: 0.0f, minDiameterScale: 4.0f,
    diameterRndAddScale: 0.0f, speedScale: 1.5f, speedScaleRndAdd: 0.0f, rotMinDPS: 12, rotMaxDPS: 20, startDelay: 0.0f,
    createLight: false, createDetail: true, createGlowSingle: true, createGlowEvery: true,
};

const FXPARAM_EXPLO_AT_OBJ_CENTER fxparam_single_xplo_craft_explo_small_gnd = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    atBSphereCenter: true, minCount: 0, maxCount: 0, minScatterRadiusScale: 0.0f, maxScatterRadiusScale: 0.0f, minDiameterScale: 4.0f,
    diameterRndAddScale: 0.0f, speedScale: 1.5f, speedScaleRndAdd: 0.0f, rotMinDPS: 12, rotMaxDPS: 20, startDelay: 0.0f,
    createLight: false, createDetail: true, createGlowSingle: true, createGlowEvery: true,
};

const FXPARAM_ExploLight fxparam_light_craft_explo_small = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    localOffset: VEC3(0.0f, 0.0f, 0.0f), radius: 100.0f, totalTimeMin: 0.8f, totalTimeMax: 0.8f, fadeBeforeEndMin: 0.2f,
    fadeBeforeEndMax: 0.2f, defaultPalette: 1, defaultModPalette: 0, modulationSpeed: 0.0f, numColors: 0,
    colors: {
        {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150},
        {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150},
        {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150},
    },
};

const FXPARAM_ExploLight fxparam_light_craft_explo_small_gnd = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    localOffset: VEC3(0.0f, 0.0f, 0.0f), radius: 40.0f, totalTimeMin: 0.8f, totalTimeMax: 0.8f, fadeBeforeEndMin: 0.2f,
    fadeBeforeEndMax: 0.2f, defaultPalette: 1, defaultModPalette: 0, modulationSpeed: 0.0f, numColors: 0,
    colors: {
        {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150},
        {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150},
        {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150},
    },
};

const FXPARAM_ScorchMark fxparam_scorch_mark_apc = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    type: 0, stMode: false, gndScaleXmin: 6.0f, gndScaleXmax: 6.0f, gndScaleZmin: 10.0f, gndScaleZmax: 10.0f, gndRaiseY: 0.1f,
    gndMinAlpha: 200, gndMaxAlpha: 200, gndColor: {0, 0, 0, 255}, gndLifeTime: 40.0f, fltScaleXmin: 20.0f, fltScaleXmax: 20.0f,
    fltScaleZmin: 20.0f, fltScaleZmax: 20.0f, fltRaiseY: 0.2f, fltMinAlpha: 200, fltMaxAlpha: 200, fltColor: {0, 0, 0, 255},
    fltLifeTime: 22.0f, maxRndRotate: 0.0f,
};

const FXPARAM_FIRE_SMOKE fxparam_debris_craft_xplo_trail = {
    pPrio: 0, pProtected: false, pAttached: true, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 80.0f, 1.0f},
    sizeOfPool: 80, numParticlesMin: 50, numParticlesMax: 450, releasePerSecMin: 90.0f, releasePerSecMax: 90.0f, lightRadius: 4.0f,
    lightSetting: 0, emitRadiusMin: 0.0f, emitRadiusMax: 0.0f, emitAngleMin: 0.0f, emitAngleMax: 0.0f, emitOutwardOnly: 0,
    emitSpeedMin: 3.0f, emitSpeedMax: 3.0f, emitSizeMin: 12.0f, emitSizeMax: 15.0f, sizeSquishMin: 0.8f, sizeSquishMax: 1.2f,
    rotMinDPS: 12, rotMaxDPS: 20, fireAnimTimeScaleMin: 3.0f, fireAnimTimeScaleMax: 3.0f, fireSizeGrowMin: 0.0f, fireSizeGrowMax: 0.0f,
    fireTint: {{255, 230, 230, 255}, {230, 200, 200, 255}}, smokeAnimTimeScaleMin: 2.0f, smokeAnimTimeScaleMax: 2.0f,
    smokeSizeGrowMin: 0.4f, smokeSizeGrowMax: 0.8f, smokeSizeAscendMin: 0.0f, smokeSizeAscendMax: 0.0f,
    smokeTintS: {{120, 120, 120, 0}, {80, 80, 80, 0}}, smokeTintE: {{32, 32, 32, 0}, {0, 0, 0, 0}}, smokeTintSpeedMin: 6.0f,
    smokeTintSpeedMax: 6.0f, smokeAlphaMin: 128, smokeAlphaMax: 200, smokeAlphaFadeSpeedMin: 400.0f, smokeAlphaFadeSpeedMax: 400.0f,
    renderExploFirstFrame: 4.0f, renderExploTransitionFrame: 14.0f, renderExploLastFrame: 32.0f, renderSmokeTransitionScale: 0.7f,
};

const FXPARAM_FIRE_SMOKE fxparam_debris_trail_small_red_flt = {
    pPrio: 0, pProtected: false, pAttached: true, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 70.0f, 1.0f},
    sizeOfPool: 96, numParticlesMin: 50, numParticlesMax: 450, releasePerSecMin: 300.0f, releasePerSecMax: 300.0f, lightRadius: 4.0f,
    lightSetting: 0, emitRadiusMin: 0.0f, emitRadiusMax: 0.0f, emitAngleMin: 0.0f, emitAngleMax: 0.0f, emitOutwardOnly: 0,
    emitSpeedMin: 0.0f, emitSpeedMax: 0.0f, emitSizeMin: 3.0f, emitSizeMax: 3.0f, sizeSquishMin: 0.8f, sizeSquishMax: 1.2f, rotMinDPS: 12,
    rotMaxDPS: 20, fireAnimTimeScaleMin: 6.0f, fireAnimTimeScaleMax: 6.0f, fireSizeGrowMin: 0.0f, fireSizeGrowMax: 0.0f,
    fireTint: {{239, 19, 0, 255}, {246, 237, 0, 255}}, smokeAnimTimeScaleMin: 6.0f, smokeAnimTimeScaleMax: 6.0f, smokeSizeGrowMin: 0.0f,
    smokeSizeGrowMax: 0.0f, smokeSizeAscendMin: 0.0f, smokeSizeAscendMax: 0.0f, smokeTintS: {{209, 209, 209, 0}, {157, 157, 157, 0}},
    smokeTintE: {{32, 32, 32, 0}, {0, 0, 0, 0}}, smokeTintSpeedMin: 8.0f, smokeTintSpeedMax: 8.0f, smokeAlphaMin: 128, smokeAlphaMax: 200,
    smokeAlphaFadeSpeedMin: 200.0f, smokeAlphaFadeSpeedMax: 200.0f, renderExploFirstFrame: 4.0f, renderExploTransitionFrame: 14.0f,
    renderExploLastFrame: 32.0f, renderSmokeTransitionScale: 0.7f,
};

const FXPARAM_FIRE_SMOKE fxparam_debris_trail_fire_only_burst_flt = {
    pPrio: 0, pProtected: false, pAttached: true, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 80.0f, 1.0f},
    sizeOfPool: 80, numParticlesMin: 20, numParticlesMax: 80, releasePerSecMin: 180.0f, releasePerSecMax: 180.0f, lightRadius: 4.0f,
    lightSetting: 0, emitRadiusMin: 0.0f, emitRadiusMax: 0.0f, emitAngleMin: 0.0f, emitAngleMax: 0.0f, emitOutwardOnly: 0,
    emitSpeedMin: 3.0f, emitSpeedMax: 3.0f, emitSizeMin: 11.0f, emitSizeMax: 11.0f, sizeSquishMin: 0.8f, sizeSquishMax: 1.2f,
    rotMinDPS: 12, rotMaxDPS: 20, fireAnimTimeScaleMin: 3.0f, fireAnimTimeScaleMax: 3.0f, fireSizeGrowMin: 60.0f, fireSizeGrowMax: 60.0f,
    fireTint: {{255, 230, 230, 255}, {230, 230, 230, 255}}, smokeAnimTimeScaleMin: 0.0f, smokeAnimTimeScaleMax: 0.0f,
    smokeSizeGrowMin: 0.4f, smokeSizeGrowMax: 0.8f, smokeSizeAscendMin: 0.0f, smokeSizeAscendMax: 0.0f,
    smokeTintS: {{120, 120, 120, 0}, {80, 80, 80, 0}}, smokeTintE: {{32, 32, 32, 0}, {0, 0, 0, 0}}, smokeTintSpeedMin: 6.0f,
    smokeTintSpeedMax: 6.0f, smokeAlphaMin: 128, smokeAlphaMax: 200, smokeAlphaFadeSpeedMin: 400.0f, smokeAlphaFadeSpeedMax: 400.0f,
    renderExploFirstFrame: 4.0f, renderExploTransitionFrame: 14.0f, renderExploLastFrame: 32.0f, renderSmokeTransitionScale: 0.0f,
};

const FXPARAM_FIRE_SMOKE fxparam_debris_trail_shorter_flt = {
    pPrio: 0, pProtected: false, pAttached: true, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 70.0f, 1.0f},
    sizeOfPool: 80, numParticlesMin: 50, numParticlesMax: 450, releasePerSecMin: 90.0f, releasePerSecMax: 90.0f, lightRadius: 4.0f,
    lightSetting: 0, emitRadiusMin: 0.0f, emitRadiusMax: 0.0f, emitAngleMin: 0.0f, emitAngleMax: 0.0f, emitOutwardOnly: 0,
    emitSpeedMin: 3.0f, emitSpeedMax: 3.0f, emitSizeMin: 12.0f, emitSizeMax: 15.0f, sizeSquishMin: 0.8f, sizeSquishMax: 1.2f,
    rotMinDPS: 12, rotMaxDPS: 20, fireAnimTimeScaleMin: 4.0f, fireAnimTimeScaleMax: 4.5f, fireSizeGrowMin: 0.0f, fireSizeGrowMax: 0.0f,
    fireTint: {{255, 230, 230, 255}, {230, 230, 230, 255}}, smokeAnimTimeScaleMin: 4.0f, smokeAnimTimeScaleMax: 5.0f,
    smokeSizeGrowMin: 0.4f, smokeSizeGrowMax: 0.8f, smokeSizeAscendMin: 0.0f, smokeSizeAscendMax: 0.0f,
    smokeTintS: {{120, 120, 120, 0}, {80, 80, 80, 0}}, smokeTintE: {{32, 32, 32, 0}, {0, 0, 0, 0}}, smokeTintSpeedMin: 6.0f,
    smokeTintSpeedMax: 6.0f, smokeAlphaMin: 128, smokeAlphaMax: 200, smokeAlphaFadeSpeedMin: 400.0f, smokeAlphaFadeSpeedMax: 400.0f,
    renderExploFirstFrame: 4.0f, renderExploTransitionFrame: 14.0f, renderExploLastFrame: 32.0f, renderSmokeTransitionScale: 0.7f,
};

const FXPARAM_FIRE_SMOKE fxparam_debris_trail_smoke_only_flt = {
    pPrio: 0, pProtected: false, pAttached: true, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 80.0f, 1.0f},
    sizeOfPool: 80, numParticlesMin: 50, numParticlesMax: 450, releasePerSecMin: 90.0f, releasePerSecMax: 90.0f, lightRadius: 4.0f,
    lightSetting: 0, emitRadiusMin: 0.0f, emitRadiusMax: 0.0f, emitAngleMin: 0.0f, emitAngleMax: 0.0f, emitOutwardOnly: 0,
    emitSpeedMin: 0.0f, emitSpeedMax: 0.0f, emitSizeMin: 8.0f, emitSizeMax: 8.0f, sizeSquishMin: 0.8f, sizeSquishMax: 1.2f, rotMinDPS: 12,
    rotMaxDPS: 20, fireAnimTimeScaleMin: 20.0f, fireAnimTimeScaleMax: 20.0f, fireSizeGrowMin: 0.0f, fireSizeGrowMax: 0.0f,
    fireTint: {{255, 230, 230, 255}, {230, 230, 230, 255}}, smokeAnimTimeScaleMin: 2.0f, smokeAnimTimeScaleMax: 2.0f,
    smokeSizeGrowMin: 0.4f, smokeSizeGrowMax: 0.8f, smokeSizeAscendMin: 0.0f, smokeSizeAscendMax: 0.0f,
    smokeTintS: {{58, 58, 58, 0}, {31, 31, 31, 0}}, smokeTintE: {{32, 32, 32, 0}, {0, 0, 0, 0}}, smokeTintSpeedMin: 6.0f,
    smokeTintSpeedMax: 6.0f, smokeAlphaMin: 64, smokeAlphaMax: 70, smokeAlphaFadeSpeedMin: 200.0f, smokeAlphaFadeSpeedMax: 200.0f,
    renderExploFirstFrame: 4.0f, renderExploTransitionFrame: 14.0f, renderExploLastFrame: 32.0f, renderSmokeTransitionScale: 0.7f,
};

const void *debris1_craft_xplo_choices[] = {
    &fxparam_debris_craft_xplo_trail, &fxparam_debris_trail_small_red_flt, &fxparam_debris_trail_fire_only_burst_flt,
    &fxparam_debris_trail_shorter_flt, &fxparam_debris_trail_smoke_only_flt,
};

FxChoice debris1_craft_xplo_choice = {5, 1, 5, debris1_craft_xplo_choices};

const FXPARAM_FinalDebris fxparam_debris1_craft_xplo = {
    pPrio: 0, pProtected: false, pAttached: true, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 500.0f, 1.0f},
    sizeOfPool: 256, preRollSec: 0.0f, shapeDebris: true, numToEmitMin: 10, numToEmitMax: 10, releasePerSecMin: 0.0f,
    releasePerSecMax: 0.0f, emitRadiusMin: 0.0f, emitRadiusMax: 1.0f, emitHeightMin: 0.0f, emitHeightMax: 0.0f, emitOutwardOnly: true,
    particleVolumeInM3: 68.0f, sizeUpscaleMax: 1.0f, minOf1perVolume: true, subMatrixName: 0, size: 0.5f, sizeMinMul: 4, sizeMaxMul: 16,
    emitAngleMin: 0.0f, emitAngleMax: 180.0f, parentObjSpeedScale: 0.8f, speed: 100.0f, speedMinMul: 3, speedMaxMul: 7, lifeTimeMin: 5.0f,
    lifeTimeMax: 15.0f, spinBySpeedScale: 0.0f, spinDegPerSecMin: 300.0f, spinDegPerSecMax: 700.0f, gravity: 200.0f, verticalBoost: 1.0f,
    verticalBoostMinMul: 40, verticalBoostMaxMul: 80, speedDecayAfterTime: 0.1f, speedDecayUpToTime: 1.5f,
    speedDecayMinSpeedThreshold: 100.0f, speedDecayPerSecond: 400.0f, speedDecayGravAfterTime: 0.1f, speedDecayGravUpToTime: 1.5f,
    speedDecayGravMinSpeedThreshold: 100.0f, speedDecayGravPerSecond: 400.0f, fadeOutWhenLifeBelow: 0.5f,
    lightEmitterCollectRadius: 200.0f, Odds_MtlLrgRound: 20, Odds_MtlLrgTwist: 10, Odds_MtlSmlRound: 4, Odds_MtlSmlTwist: 7,
    Odds_StnSmlRound: 0, Odds_StnMedRound: 0, Odds_StnLrgRound: 0, collWith3do: false, bounceEvery: 1, minBounces: 1, maxBounces: 3,
    dieAfterBounce: false, bounceFrictionScale: 0.1f, bounceSpinDecay: 0.9f, triggerDefaultEvent: false, hitEventName: 0,
    createMarks: true, markType: 1, markScale: 1.0f, markColorA: {2, 1, 1, 251}, markColorB: {24, 34, 35, 255}, markDuration: 17.0f,
    enableTint: false, useHMapColorAtEmitPos: false, baseColor: {255, 255, 255, 255}, col_HUE_percentage: 0.01f,
    col_SAT_percentageMin: 0.1f, col_SAT_percentageMax: 0.1f, col_BRI_percentageMin: 0.05f, col_BRI_percentageMax: 0.05f,
    fireSmokeTrailPercentage: 20, fireSmokeParam: FX_ONE_OF(debris1_craft_xplo_choice), fireTrailPercentage: 0, fireTrailParam: 0,
    smokeTrailPercentage: 0, smokeTrailParam: 0,
};

const FXPARAM_FinalDebris fxparam_debris2_craft_xplo = {
    pPrio: 0, pProtected: false, pAttached: true, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 500.0f, 1.0f},
    sizeOfPool: 96, preRollSec: 0.0f, shapeDebris: true, numToEmitMin: 10, numToEmitMax: 10, releasePerSecMin: 0.0f,
    releasePerSecMax: 0.0f, emitRadiusMin: 0.0f, emitRadiusMax: 1.0f, emitHeightMin: 0.0f, emitHeightMax: 0.0f, emitOutwardOnly: true,
    particleVolumeInM3: 68.0f, sizeUpscaleMax: 1.0f, minOf1perVolume: true, subMatrixName: 0, size: 0.5f, sizeMinMul: 4, sizeMaxMul: 32,
    emitAngleMin: 0.0f, emitAngleMax: 180.0f, parentObjSpeedScale: 0.8f, speed: 100.0f, speedMinMul: 3, speedMaxMul: 7, lifeTimeMin: 5.0f,
    lifeTimeMax: 15.0f, spinBySpeedScale: 0.0f, spinDegPerSecMin: 300.0f, spinDegPerSecMax: 400.0f, gravity: 200.0f, verticalBoost: 2.0f,
    verticalBoostMinMul: 40, verticalBoostMaxMul: 80, speedDecayAfterTime: 0.1f, speedDecayUpToTime: 1.5f,
    speedDecayMinSpeedThreshold: 100.0f, speedDecayPerSecond: 400.0f, speedDecayGravAfterTime: 0.1f, speedDecayGravUpToTime: 1.5f,
    speedDecayGravMinSpeedThreshold: 130.0f, speedDecayGravPerSecond: 400.0f, fadeOutWhenLifeBelow: 0.5f,
    lightEmitterCollectRadius: 200.0f, Odds_MtlLrgRound: 5, Odds_MtlLrgTwist: 20, Odds_MtlSmlRound: 0, Odds_MtlSmlTwist: 0,
    Odds_StnSmlRound: 0, Odds_StnMedRound: 0, Odds_StnLrgRound: 0, collWith3do: false, bounceEvery: 1, minBounces: 1, maxBounces: 3,
    dieAfterBounce: false, bounceFrictionScale: 0.1f, bounceSpinDecay: 0.9f, triggerDefaultEvent: false, hitEventName: 0,
    createMarks: true, markType: 1, markScale: 1.0f, markColorA: {2, 1, 1, 251}, markColorB: {24, 34, 35, 255}, markDuration: 17.0f,
    enableTint: false, useHMapColorAtEmitPos: false, baseColor: {255, 255, 255, 255}, col_HUE_percentage: 0.01f,
    col_SAT_percentageMin: 0.1f, col_SAT_percentageMax: 0.1f, col_BRI_percentageMin: 0.05f, col_BRI_percentageMax: 0.05f,
    fireSmokeTrailPercentage: 75, fireSmokeParam: FX_ONE_OF(debris1_craft_xplo_choice), fireTrailPercentage: 0, fireTrailParam: 0,
    smokeTrailPercentage: 0, smokeTrailParam: 0,
};

const FXPARAM_EXPLO_AT_OBJ_CENTER fxparam_imperial_landing_ship_explo = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    atBSphereCenter: true, minCount: 6, maxCount: 6, minScatterRadiusScale: 0.2f, maxScatterRadiusScale: 0.4f, minDiameterScale: 2.0f,
    diameterRndAddScale: 0.2f, speedScale: 1.0f, speedScaleRndAdd: 0.4f, rotMinDPS: 6, rotMaxDPS: 10, startDelay: 0.0f, createLight: false,
    createDetail: false, createGlowSingle: false, createGlowEvery: false,
};

FxPart vfx_implandingship_xplo_parts_1[] = {
    {FX_FINAL_DEBRIS, &fxparam_debris1_craft_xplo},
    {FX_FIRE_BURST_SHAPE, &fxparam_fire_burst_shape_craft_explo},
    {FX_SHOCKSPHERE, &fxparam_shocksphere_craft_explo},
    {FX_EXPLO_AT_OBJ_CENTER, &fxparam_imperial_landing_ship_explo},
    {FX_EXPLO_LIGHT, &fxparam_light_craft_explo},
    {FX_LIST_END},
};

FxPart vfx_implandingship_xplo_parts_2[] = {
    {FX_FINAL_DEBRIS, &fxparam_debris2_craft_xplo},
    {FX_FIRE_BURST_SHAPE, &fxparam_fire_burst_shape_craft_explo},
    {FX_SHOCKSPHERE, &fxparam_shocksphere_craft_explo},
    {FX_EXPLO_AT_OBJ_CENTER, &fxparam_imperial_landing_ship_explo},
    {FX_EXPLO_LIGHT, &fxparam_light_craft_explo},
    {FX_LIST_END},
};

FxBranch vfx_implandingship_xplo_branches[] = {
    {0, 50, vfx_implandingship_xplo_parts_1},
    {0, 50, vfx_implandingship_xplo_parts_2},
};

FxGroup vfx_implandingship_xplo_group = {0, 2, vfx_implandingship_xplo_branches};
FxEvent vfx_implandingship_xplo[] = {{"all", 0, false, {group: &vfx_implandingship_xplo_group}}};

FxPart vfx_rebelcruiser_xplo_parts[] = {
    {FX_SHAPE_DEBRIS, &fxparam_shape_debris_craft_explo},
    {FX_FIRE_BURST_SHAPE, &fxparam_fire_burst_shape_craft_explo},
    {FX_SHOCKSPHERE, &fxparam_shocksphere_craft_explo},
    {FX_EXPLO_AT_OBJ_CENTER, &fxparam_single_xplo_craft_explo},
    {FX_EXPLO_LIGHT, &fxparam_light_craft_explo},
    {FX_LIST_END},
};

FxBranch vfx_rebelcruiser_xplo_branches[] = {{0, FX_ALWAYS, vfx_rebelcruiser_xplo_parts}};
FxGroup vfx_rebelcruiser_xplo_group = {0, 1, vfx_rebelcruiser_xplo_branches};
FxEvent vfx_rebelcruiser_xplo[] = {{"all", 0, false, {group: &vfx_rebelcruiser_xplo_group}}};

const FXPARAM_ExploLight fxparam_imperial_lander_explo_light_gnd = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    localOffset: VEC3(0.0f, 0.0f, 0.0f), radius: 100.0f, totalTimeMin: 0.8f, totalTimeMax: 0.8f, fadeBeforeEndMin: 0.2f,
    fadeBeforeEndMax: 0.2f, defaultPalette: 1, defaultModPalette: 0, modulationSpeed: 0.0f, numColors: 0,
    colors: {
        {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150},
        {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150},
        {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150},
    },
};

FxPart vfx_implander_xplo_flight_parts[] = {
    {FX_SHAPE_DEBRIS, &fxparam_shape_debris_craft_explo},
    {FX_FIRE_BURST_SHAPE, &fxparam_fire_burst_shape_craft_explo},
    {FX_SHOCKSPHERE, &fxparam_shocksphere_craft_explo},
    {FX_EXPLO_AT_OBJ_CENTER, &fxparam_single_xplo_craft_explo},
    {FX_EXPLO_LIGHT, &fxparam_light_craft_explo},
    {FX_LIST_END},
};

FxBranch vfx_implander_xplo_flight_branches[] = {{0, FX_ALWAYS, vfx_implander_xplo_flight_parts}};
FxGroup vfx_implander_xplo_flight_group = {0, 1, vfx_implander_xplo_flight_branches};

FxPart vfx_implander_xplo_ground_parts[] = {
    {FX_SHAPE_DEBRIS, &fxparam_shape_debris_craft_explo_small_gnd},
    {FX_FIRE_BURST_SHAPE, &fxparam_fire_burst_shape_craft_explo_small_gnd},
    {FX_SHOCKSPHERE, &fxparam_shocksphere_craft_explo},
    {FX_EXPLO_AT_OBJ_CENTER, &fxparam_single_xplo_craft_explo_small_gnd},
    {FX_EXPLO_LIGHT, &fxparam_imperial_lander_explo_light_gnd},
    {FX_LIST_END},
};

FxBranch vfx_implander_xplo_ground_branches[] = {{0, FX_ALWAYS, vfx_implander_xplo_ground_parts}};
FxGroup vfx_implander_xplo_ground_group = {0, 1, vfx_implander_xplo_ground_branches};

FxStep vfx_implander_xplo_steps[] = {
    FX_START_IF(FX_IN_FLIGHT, vfx_implander_xplo_flight_group, vfx_implander_xplo_ground_group),
    FX_STOP,
    FX_END,
};

FxEvent vfx_implander_xplo[] = {{"all", 0, true, {steps: vfx_implander_xplo_steps}}};

FxPart vfx_implanderatst_xplo_flight_parts[] = {
    {FX_SHAPE_DEBRIS, &fxparam_shape_debris_craft_explo},
    {FX_FIRE_BURST_SHAPE, &fxparam_fire_burst_shape_craft_explo},
    {FX_SHOCKSPHERE, &fxparam_shocksphere_craft_explo},
    {FX_EXPLO_AT_OBJ_CENTER, &fxparam_single_xplo_craft_explo},
    {FX_EXPLO_LIGHT, &fxparam_light_craft_explo},
    {FX_LIST_END},
};

FxBranch vfx_implanderatst_xplo_flight_branches[] = {{0, FX_ALWAYS, vfx_implanderatst_xplo_flight_parts}};
FxGroup vfx_implanderatst_xplo_flight_group = {0, 1, vfx_implanderatst_xplo_flight_branches};

FxStep vfx_implanderatst_xplo_steps[] = {
    FX_START_IF(FX_IN_FLIGHT, vfx_implanderatst_xplo_flight_group, vfx_implander_xplo_ground_group),
    FX_STOP,
    FX_END,
};

FxEvent vfx_implanderatst_xplo[] = {{"all", 0, true, {steps: vfx_implanderatst_xplo_steps}}};

const FXPARAM_FIRE_SMOKE fxparam_tuna_boat_shape_debris_fire = {
    pPrio: 0, pProtected: false, pAttached: true, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 110.0f, 1.0f},
    sizeOfPool: 80, numParticlesMin: 140, numParticlesMax: 350, releasePerSecMin: 120.0f, releasePerSecMax: 120.0f, lightRadius: 4.0f,
    lightSetting: 0, emitRadiusMin: 0.0f, emitRadiusMax: 0.0f, emitAngleMin: 0.0f, emitAngleMax: 0.0f, emitOutwardOnly: 0,
    emitSpeedMin: 3.0f, emitSpeedMax: 3.0f, emitSizeMin: 10.0f, emitSizeMax: 10.0f, sizeSquishMin: 0.8f, sizeSquishMax: 1.2f,
    rotMinDPS: 12, rotMaxDPS: 20, fireAnimTimeScaleMin: 2.6f, fireAnimTimeScaleMax: 2.6f, fireSizeGrowMin: 0.0f, fireSizeGrowMax: 0.0f,
    fireTint: {{255, 230, 230, 255}, {230, 230, 230, 255}}, smokeAnimTimeScaleMin: 2.5f, smokeAnimTimeScaleMax: 2.5f,
    smokeSizeGrowMin: 0.4f, smokeSizeGrowMax: 0.8f, smokeSizeAscendMin: 0.0f, smokeSizeAscendMax: 0.0f,
    smokeTintS: {{120, 120, 120, 0}, {80, 80, 80, 0}}, smokeTintE: {{32, 32, 32, 0}, {0, 0, 0, 0}}, smokeTintSpeedMin: 6.0f,
    smokeTintSpeedMax: 6.0f, smokeAlphaMin: 128, smokeAlphaMax: 200, smokeAlphaFadeSpeedMin: 200.0f, smokeAlphaFadeSpeedMax: 200.0f,
    renderExploFirstFrame: 4.0f, renderExploTransitionFrame: 14.0f, renderExploLastFrame: 32.0f, renderSmokeTransitionScale: 0.7f,
};

const void *tuna_boat_shape_debris_choices[] = {
    &fxparam_tuna_boat_shape_debris_fire, &fxparam_debris_trail_small_red_flt, &fxparam_debris_trail_fire_only_burst_flt,
    &fxparam_debris_trail_shorter_flt, &fxparam_debris_trail_smoke_only_flt,
};

FxChoice tuna_boat_shape_debris_choice = {5, 0, 0, tuna_boat_shape_debris_choices};

const FXPARAM_FinalDebris fxparam_tuna_boat_shape_debris = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 70.0f, 1.0f},
    sizeOfPool: 128, preRollSec: 0.0f, shapeDebris: true, numToEmitMin: 10, numToEmitMax: 10, releasePerSecMin: 0.0f,
    releasePerSecMax: 0.0f, emitRadiusMin: 0.0f, emitRadiusMax: 1.0f, emitHeightMin: 0.0f, emitHeightMax: 0.0f, emitOutwardOnly: true,
    particleVolumeInM3: 0.01f, sizeUpscaleMax: 1.0f, minOf1perVolume: true, subMatrixName: 0, size: 1.5f, sizeMinMul: 3, sizeMaxMul: 8,
    emitAngleMin: 0.0f, emitAngleMax: 180.0f, parentObjSpeedScale: 1.0f, speed: 80.0f, speedMinMul: 4, speedMaxMul: 11, lifeTimeMin: 2.0f,
    lifeTimeMax: 5.0f, spinBySpeedScale: 0.0f, spinDegPerSecMin: 200.0f, spinDegPerSecMax: 600.0f, gravity: 170.0f, verticalBoost: 8.0f,
    verticalBoostMinMul: 4, verticalBoostMaxMul: 6, speedDecayAfterTime: 0.1f, speedDecayUpToTime: 1.5f,
    speedDecayMinSpeedThreshold: 100.0f, speedDecayPerSecond: 400.0f, speedDecayGravAfterTime: 0.1f, speedDecayGravUpToTime: 4.0f,
    speedDecayGravMinSpeedThreshold: 250.0f, speedDecayGravPerSecond: 600.0f, fadeOutWhenLifeBelow: 0.5f,
    lightEmitterCollectRadius: 200.0f, Odds_MtlLrgRound: 15, Odds_MtlLrgTwist: 8, Odds_MtlSmlRound: 10, Odds_MtlSmlTwist: 5,
    Odds_StnSmlRound: 0, Odds_StnMedRound: 0, Odds_StnLrgRound: 0, collWith3do: false, bounceEvery: 1, minBounces: 0, maxBounces: 0,
    dieAfterBounce: true, bounceFrictionScale: 0.2f, bounceSpinDecay: 0.9f, triggerDefaultEvent: false, hitEventName: 0, createMarks: true,
    markType: 0, markScale: 1.0f, markColorA: {49, 49, 49, 47}, markColorB: {40, 40, 40, 83}, markDuration: 20.0f, enableTint: false,
    useHMapColorAtEmitPos: false, baseColor: {255, 255, 255, 255}, col_HUE_percentage: 0.01f, col_SAT_percentageMin: 0.1f,
    col_SAT_percentageMax: 0.1f, col_BRI_percentageMin: 0.05f, col_BRI_percentageMax: 0.05f, fireSmokeTrailPercentage: 10,
    fireSmokeParam: FX_ONE_OF(tuna_boat_shape_debris_choice), fireTrailPercentage: 0, fireTrailParam: 0, smokeTrailPercentage: 0,
    smokeTrailParam: 0,
};

const FXPARAM_EXPLO_CLUSTER fxparam_tuna_boat_cluster_xplo = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    useObjPos: false, useClsnP: false, useObjBSphere: true, usePropertyName: 0, minCount: 10, maxCount: 15, radius: 1.0f, radiusMinMul: 1,
    radiusMaxMul: 1, scatterShape: VEC3(4.0f, 1.0f, 10.0f), useUpperSphereHalfOnly: false, sizeRadRelative: true, size: 0.4f,
    sizeMinMul: 1, sizeMaxMul: 3, animSpeed: 8.75f, animSpeedMinMul: 4, animSpeedMaxMul: 6, rotate: 3.0f, rotateMinMul: 1, rotateMaxMul: 3,
    rndDelay: -3.0f, rndDelayMinMul: 1, rndDelayMaxMul: 1, firstAtCenter: false, firstExtraScale: 1.0f, firstFrameOffset: 3.0f,
    firstDisplace: VEC3(0.0f, 0.0f, 0.0f), createLight: true, createLightEvery: false, createDetail: false, createDetailEvery: false,
    createGlow: true, createGlowEvery: false, glowScale: 12.0f,
};

const FXPARAM_SmokeMaverick fxparam_tuna_boat_smoke_maverick = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    startsAtHit: false, diameter: 100.0f, diameterAdd: 0.0f, growth: 35.0f, aniSpd: 2.0f, aniSpdAdd: 0.0f, startFrm: 0.0f, delay: 0.0f,
    fadeOut: 60.0f, colors: {{0, 0, 0, 70}, {0, 0, 0, 151}}, parentObjSpeedScale: 1.0f, velocity: VEC3(0.0f, 0.2f, 0.0f),
    unk_58: VEC3(0.0f, 0.0f, 0.0f),
};

FxPart vfx_rebeltransport_xplo_parts[] = {
    {FX_FINAL_DEBRIS, &fxparam_tuna_boat_shape_debris},
    {FX_FIRE_BURST_SHAPE, &fxparam_fire_burst_shape_craft_explo},
    {FX_EXPLO_CLUSTER, &fxparam_tuna_boat_cluster_xplo},
    {FX_EXPLO_LIGHT, &fxparam_light_craft_explo},
    {FX_SMOKE_MAVERICK, &fxparam_tuna_boat_smoke_maverick},
    {FX_LIST_END},
};

FxBranch vfx_rebeltransport_xplo_branches[] = {{0, FX_ALWAYS, vfx_rebeltransport_xplo_parts}};
FxGroup vfx_rebeltransport_xplo_group = {0, 1, vfx_rebeltransport_xplo_branches};
FxEvent vfx_rebeltransport_xplo[] = {{"all", 0, false, {group: &vfx_rebeltransport_xplo_group}}};

FxPart vfx_blockaderunner_xplo_parts[] = {
    {FX_SHAPE_DEBRIS, &fxparam_shape_debris_craft_explo},
    {FX_FIRE_BURST_SHAPE, &fxparam_fire_burst_shape_craft_explo},
    {FX_SHOCKSPHERE, &fxparam_shocksphere_craft_explo},
    {FX_EXPLO_AT_OBJ_CENTER, &fxparam_single_xplo_craft_explo},
    {FX_EXPLO_LIGHT, &fxparam_light_craft_explo},
    {FX_LIST_END},
};

FxBranch vfx_blockaderunner_xplo_branches[] = {{0, FX_ALWAYS, vfx_blockaderunner_xplo_parts}};
FxGroup vfx_blockaderunner_xplo_group = {0, 1, vfx_blockaderunner_xplo_branches};
FxEvent vfx_blockaderunner_xplo[] = {{"all", 0, false, {group: &vfx_blockaderunner_xplo_group}}};

const FXPARAM_ShapeDebris fxparam_shape_deb_imp_escort = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 800.0f, 1.0f},
    sizeOfPool: 256, usesSmallModels: 0, particleVolumeInM3: 68.0f, sizeUpscaleMax: 1.0f, minOf1perVolume: 1, size: 1.0f, sizeMinMul: 1, sizeMaxMul: 20, verticalBoostMin: 40.0f,
    verticalBoostMax: 80.0f, gravity: 200.0f, parentObjSpeedScale: 0.8f, speedMin: 400.0f, speedMax: 750.0f, lifeTimeMin: 1.0f, lifeTimeRndAdd: 5.0f,
    spinBySpeed: 1, spinDegPerSecMin: 300.0f, spinDegPerSecMax: 700.0f, unk_7c: 0, fireSmokeTrailPercentage: 0, fireSmokeParam: 0,
    fireTrailPercentage: 0, fireTrailParam: 0, smokeTrailPercentage: 0, smokeTrailParam: 0, fadeOutWhenLifeBelow: 0.5f,
    lightEmitterCollectRadius: 200.0f, speedDecayAfterTime: 0.1f, speedDecayUpToTime: 1.5f, speedDecayMinSpeedThreshold: 100.0f,
    speedDecayPerSecond: 400.0f, speedDecayGravAfterTime: 0.1f, speedDecayGravUpToTime: 1.5f, speedDecayGravMinSpeedThreshold: 100.0f,
    speedDecayGravPerSecond: 400.0f, collWith3do: true, bounceEvery: 0, minBounces: 1, maxBounces: 2, bounceFrictionScale: 0.1f,
    bounceSpinDecay: 0.9f, createMarks: false, markType: true, markScale: 1.0f, markColors: {{2, 1, 1, 251}, {34, 34, 35, 255}}, markDuration: 30.0f,
};

FxPart vfx_imperialescortcarrier_xplo_parts[] = {
    {FX_SHAPE_DEBRIS, &fxparam_shape_deb_imp_escort},
    {FX_FIRE_BURST_SHAPE, &fxparam_fire_burst_shape_craft_explo},
    {FX_SHOCKSPHERE, &fxparam_shocksphere_craft_explo},
    {FX_EXPLO_AT_OBJ_CENTER, &fxparam_single_xplo_craft_explo},
    {FX_EXPLO_LIGHT, &fxparam_light_craft_explo},
    {FX_LIST_END},
};

FxBranch vfx_imperialescortcarrier_xplo_branches[] = {{0, FX_ALWAYS, vfx_imperialescortcarrier_xplo_parts}};
FxGroup vfx_imperialescortcarrier_xplo_group = {0, 1, vfx_imperialescortcarrier_xplo_branches};
FxEvent vfx_imperialescortcarrier_xplo[] = {{"all", 0, false, {group: &vfx_imperialescortcarrier_xplo_group}}};

FxPart vfx_imperialtanker_xplo_parts[] = {
    {FX_SHAPE_DEBRIS, &fxparam_shape_debris_craft_explo_medium},
    {FX_FIRE_BURST_SHAPE, &fxparam_fire_burst_shape_craft_explo_medium},
    {FX_SHOCKSPHERE, &fxparam_shocksphere_craft_explo},
    {FX_EXPLO_AT_OBJ_CENTER, &fxparam_single_xplo_craft_explo_medium},
    {FX_EXPLO_LIGHT, &fxparam_light_craft_explo_medium},
    {FX_LIST_END},
};

FxBranch vfx_imperialtanker_xplo_branches[] = {{0, FX_ALWAYS, vfx_imperialtanker_xplo_parts}};
FxGroup vfx_imperialtanker_xplo_group = {0, 1, vfx_imperialtanker_xplo_branches};
FxEvent vfx_imperialtanker_xplo[] = {{"all", 0, false, {group: &vfx_imperialtanker_xplo_group}}};

const FXPARAM_FIRE_SMOKE fxparam_debris_apc_xplo_trail_flt = {
    pPrio: 0, pProtected: false, pAttached: true, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 28.0f, 1.0f},
    sizeOfPool: 80, numParticlesMin: 220, numParticlesMax: 550, releasePerSecMin: 130.0f, releasePerSecMax: 130.0f, lightRadius: 4.0f,
    lightSetting: 0, emitRadiusMin: 0.0f, emitRadiusMax: 0.0f, emitAngleMin: 0.0f, emitAngleMax: 0.0f, emitOutwardOnly: 0,
    emitSpeedMin: 1.0f, emitSpeedMax: 1.0f, emitSizeMin: 4.0f, emitSizeMax: 4.0f, sizeSquishMin: 0.8f, sizeSquishMax: 1.2f, rotMinDPS: 12,
    rotMaxDPS: 20, fireAnimTimeScaleMin: 3.0f, fireAnimTimeScaleMax: 3.0f, fireSizeGrowMin: 0.0f, fireSizeGrowMax: 0.0f,
    fireTint: {{255, 230, 230, 255}, {230, 230, 230, 255}}, smokeAnimTimeScaleMin: 3.0f, smokeAnimTimeScaleMax: 3.0f,
    smokeSizeGrowMin: 0.4f, smokeSizeGrowMax: 0.8f, smokeSizeAscendMin: 0.0f, smokeSizeAscendMax: 0.0f,
    smokeTintS: {{120, 120, 120, 0}, {80, 80, 80, 0}}, smokeTintE: {{32, 32, 32, 0}, {0, 0, 0, 0}}, smokeTintSpeedMin: 6.0f,
    smokeTintSpeedMax: 6.0f, smokeAlphaMin: 128, smokeAlphaMax: 200, smokeAlphaFadeSpeedMin: 400.0f, smokeAlphaFadeSpeedMax: 400.0f,
    renderExploFirstFrame: 4.0f, renderExploTransitionFrame: 14.0f, renderExploLastFrame: 32.0f, renderSmokeTransitionScale: 0.7f,
};

const FXPARAM_FinalDebris fxparam_debris_apc_flt = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 4.0f, 1.0f},
    sizeOfPool: 64, preRollSec: 0.0f, shapeDebris: true, numToEmitMin: 10, numToEmitMax: 10, releasePerSecMin: 0.0f,
    releasePerSecMax: 0.0f, emitRadiusMin: 0.0f, emitRadiusMax: 0.22f, emitHeightMin: 0.0f, emitHeightMax: 0.2f, emitOutwardOnly: true,
    particleVolumeInM3: 0.01f, sizeUpscaleMax: 1.0f, minOf1perVolume: true, subMatrixName: 0, size: 0.7f, sizeMinMul: 3, sizeMaxMul: 5,
    emitAngleMin: 0.0f, emitAngleMax: 180.0f, parentObjSpeedScale: 1.0f, speed: 35.0f, speedMinMul: 3, speedMaxMul: 6, lifeTimeMin: 18.0f,
    lifeTimeMax: 20.0f, spinBySpeedScale: 0.0f, spinDegPerSecMin: 300.0f, spinDegPerSecMax: 700.0f, gravity: 280.0f, verticalBoost: 10.0f,
    verticalBoostMinMul: 5, verticalBoostMaxMul: 6, speedDecayAfterTime: 0.1f, speedDecayUpToTime: 1.5f,
    speedDecayMinSpeedThreshold: 100.0f, speedDecayPerSecond: 400.0f, speedDecayGravAfterTime: 0.1f, speedDecayGravUpToTime: 4.0f,
    speedDecayGravMinSpeedThreshold: 90.0f, speedDecayGravPerSecond: 700.0f, fadeOutWhenLifeBelow: 0.5f, lightEmitterCollectRadius: 200.0f,
    Odds_MtlLrgRound: 10, Odds_MtlLrgTwist: 10, Odds_MtlSmlRound: 2, Odds_MtlSmlTwist: 7, Odds_StnSmlRound: 0, Odds_StnMedRound: 0,
    Odds_StnLrgRound: 0, collWith3do: false, bounceEvery: 1, minBounces: 2, maxBounces: 4, dieAfterBounce: false,
    bounceFrictionScale: 0.25f, bounceSpinDecay: 0.9f, triggerDefaultEvent: false, hitEventName: 0, createMarks: true, markType: 0,
    markScale: 0.4f, markColorA: {160, 160, 160, 200}, markColorB: {200, 200, 200, 200}, markDuration: 25.0f, enableTint: false,
    useHMapColorAtEmitPos: false, baseColor: {255, 255, 255, 255}, col_HUE_percentage: 0.01f, col_SAT_percentageMin: 0.1f,
    col_SAT_percentageMax: 0.1f, col_BRI_percentageMin: 0.05f, col_BRI_percentageMax: 0.05f, fireSmokeTrailPercentage: 25,
    fireSmokeParam: &fxparam_debris_apc_xplo_trail_flt, fireTrailPercentage: 0, fireTrailParam: 0, smokeTrailPercentage: 0,
    smokeTrailParam: 0,
};

const FXPARAM_EXPLO_CLUSTER fxparam_apc_xplo_flt = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, -2.0f), pLocName: 0,
    useObjPos: false, useClsnP: false, useObjBSphere: true, usePropertyName: 0, minCount: 8, maxCount: 10, radius: 0.1f, radiusMinMul: 9,
    radiusMaxMul: 11, scatterShape: VEC3(1.6f, 1.0f, 3.8f), useUpperSphereHalfOnly: true, sizeRadRelative: false, size: 5.0f,
    sizeMinMul: 3, sizeMaxMul: 5, animSpeed: 4.7f, animSpeedMinMul: 5, animSpeedMaxMul: 10, rotate: 3.0f, rotateMinMul: 1, rotateMaxMul: 3,
    rndDelay: -3.0f, rndDelayMinMul: 1, rndDelayMaxMul: 1, firstAtCenter: true, firstExtraScale: 2.0f, firstFrameOffset: 3.0f,
    firstDisplace: VEC3(0.0f, 0.0f, -4.0f), createLight: true, createLightEvery: false, createDetail: false, createDetailEvery: false,
    createGlow: true, createGlowEvery: false, glowScale: 4.0f,
};

const FXPARAM_FIRE_SMOKE fxparam_debris_apc_xplo_trail_grnd = {
    pPrio: 0, pProtected: false, pAttached: true, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 6.0f, 1.0f},
    sizeOfPool: 80, numParticlesMin: 80, numParticlesMax: 450, releasePerSecMin: 100.0f, releasePerSecMax: 100.0f, lightRadius: 4.0f,
    lightSetting: 0, emitRadiusMin: 0.0f, emitRadiusMax: 0.0f, emitAngleMin: 0.0f, emitAngleMax: 0.0f, emitOutwardOnly: 0,
    emitSpeedMin: 1.0f, emitSpeedMax: 1.0f, emitSizeMin: 1.0f, emitSizeMax: 1.0f, sizeSquishMin: 0.8f, sizeSquishMax: 1.2f, rotMinDPS: 12,
    rotMaxDPS: 20, fireAnimTimeScaleMin: 2.0f, fireAnimTimeScaleMax: 2.0f, fireSizeGrowMin: 0.0f, fireSizeGrowMax: 0.0f,
    fireTint: {{255, 230, 230, 255}, {230, 230, 230, 255}}, smokeAnimTimeScaleMin: 3.0f, smokeAnimTimeScaleMax: 3.0f,
    smokeSizeGrowMin: 0.4f, smokeSizeGrowMax: 0.8f, smokeSizeAscendMin: 0.0f, smokeSizeAscendMax: 0.0f,
    smokeTintS: {{120, 120, 120, 0}, {80, 80, 80, 0}}, smokeTintE: {{32, 32, 32, 0}, {0, 0, 0, 0}}, smokeTintSpeedMin: 6.0f,
    smokeTintSpeedMax: 6.0f, smokeAlphaMin: 128, smokeAlphaMax: 200, smokeAlphaFadeSpeedMin: 400.0f, smokeAlphaFadeSpeedMax: 400.0f,
    renderExploFirstFrame: 4.0f, renderExploTransitionFrame: 14.0f, renderExploLastFrame: 32.0f, renderSmokeTransitionScale: 0.7f,
};

const FXPARAM_FinalDebris fxparam_debris_apc_grnd = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 4.0f, 1.0f},
    sizeOfPool: 128, preRollSec: 0.0f, shapeDebris: true, numToEmitMin: 10, numToEmitMax: 10, releasePerSecMin: 0.0f,
    releasePerSecMax: 0.0f, emitRadiusMin: 0.0f, emitRadiusMax: 0.22f, emitHeightMin: 0.0f, emitHeightMax: 0.2f, emitOutwardOnly: true,
    particleVolumeInM3: 0.01f, sizeUpscaleMax: 1.0f, minOf1perVolume: true, subMatrixName: 0, size: 0.1666f, sizeMinMul: 3, sizeMaxMul: 5,
    emitAngleMin: 0.0f, emitAngleMax: 180.0f, parentObjSpeedScale: 1.0f, speed: 10.0f, speedMinMul: 1, speedMaxMul: 4, lifeTimeMin: 20.0f,
    lifeTimeMax: 30.0f, spinBySpeedScale: 0.0f, spinDegPerSecMin: 300.0f, spinDegPerSecMax: 700.0f, gravity: 25.0f, verticalBoost: 4.0f,
    verticalBoostMinMul: 1, verticalBoostMaxMul: 2, speedDecayAfterTime: 0.1f, speedDecayUpToTime: 1.5f,
    speedDecayMinSpeedThreshold: 100.0f, speedDecayPerSecond: 400.0f, speedDecayGravAfterTime: 0.1f, speedDecayGravUpToTime: 4.0f,
    speedDecayGravMinSpeedThreshold: 50.0f, speedDecayGravPerSecond: 450.0f, fadeOutWhenLifeBelow: 0.5f, lightEmitterCollectRadius: 200.0f,
    Odds_MtlLrgRound: 10, Odds_MtlLrgTwist: 10, Odds_MtlSmlRound: 2, Odds_MtlSmlTwist: 7, Odds_StnSmlRound: 0, Odds_StnMedRound: 0,
    Odds_StnLrgRound: 0, collWith3do: false, bounceEvery: 1, minBounces: 2, maxBounces: 4, dieAfterBounce: false,
    bounceFrictionScale: 0.25f, bounceSpinDecay: 0.9f, triggerDefaultEvent: false, hitEventName: 0, createMarks: true, markType: 0,
    markScale: 0.4f, markColorA: {160, 160, 160, 200}, markColorB: {200, 200, 200, 200}, markDuration: 35.0f, enableTint: false,
    useHMapColorAtEmitPos: false, baseColor: {255, 255, 255, 255}, col_HUE_percentage: 0.01f, col_SAT_percentageMin: 0.1f,
    col_SAT_percentageMax: 0.1f, col_BRI_percentageMin: 0.05f, col_BRI_percentageMax: 0.05f, fireSmokeTrailPercentage: 30,
    fireSmokeParam: &fxparam_debris_apc_xplo_trail_grnd, fireTrailPercentage: 0, fireTrailParam: 0, smokeTrailPercentage: 0,
    smokeTrailParam: 0,
};

const FXPARAM_EXPLO_CLUSTER fxparam_apc_xplo_grnd = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    useObjPos: false, useClsnP: false, useObjBSphere: true, usePropertyName: 0, minCount: 8, maxCount: 10, radius: 1.0f, radiusMinMul: 1,
    radiusMaxMul: 1, scatterShape: VEC3(1.0f, 1.0f, 7.0f), useUpperSphereHalfOnly: true, sizeRadRelative: false, size: 2.0f, sizeMinMul: 3,
    sizeMaxMul: 4, animSpeed: 4.7f, animSpeedMinMul: 5, animSpeedMaxMul: 10, rotate: 3.0f, rotateMinMul: 1, rotateMaxMul: 3,
    rndDelay: -3.0f, rndDelayMinMul: 1, rndDelayMaxMul: 1, firstAtCenter: true, firstExtraScale: 2.0f, firstFrameOffset: 3.0f,
    firstDisplace: VEC3(0.0f, 5.0f, -4.0f), createLight: true, createLightEvery: false, createDetail: false, createDetailEvery: false,
    createGlow: true, createGlowEvery: false, glowScale: 4.0f,
};

const FXPARAM_SmokeMaverick fxparam_apc_smoke = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    startsAtHit: false, diameter: 0.5f, diameterAdd: 0.0f, growth: 2.0f, aniSpd: 3.0f, aniSpdAdd: 0.0f, startFrm: 0.0f, delay: 0.0f,
    fadeOut: 20.0f, colors: {{0, 0, 0, 150}, {0, 0, 0, 150}}, parentObjSpeedScale: 1.0f, velocity: VEC3(0.0f, 0.0f, 0.0f),
    unk_58: VEC3(0.0f, 0.0f, 0.0f),
};

FxPart vfx_apc_xplo_flight_parts[] = {
    {FX_FINAL_DEBRIS, &fxparam_debris_apc_flt},
    {FX_EXPLO_CLUSTER, &fxparam_apc_xplo_flt},
    {FX_EXPLO_LIGHT, &fxparam_light_craft_explo_small},
    {FX_SCORCH_MARK, &fxparam_scorch_mark_apc},
    {FX_LIST_END},
};

FxPart vfx_apc_xplo_ground_parts[] = {
    {FX_FINAL_DEBRIS, &fxparam_debris_apc_grnd},
    {FX_EXPLO_CLUSTER, &fxparam_apc_xplo_grnd},
    {FX_EXPLO_LIGHT, &fxparam_light_craft_explo_small_gnd},
    {FX_SCORCH_MARK, &fxparam_scorch_mark_apc},
    {FX_SMOKE_MAVERICK, &fxparam_apc_smoke},
    {FX_LIST_END},
};

FxStep vfx_apc_xplo_steps[] = {
    FX_START_PARTS_IF(FX_IN_FLIGHT, vfx_apc_xplo_flight_parts, vfx_apc_xplo_ground_parts),
    FX_STOP,
    FX_END,
};

FxEvent vfx_apc_xplo[] = {{"all", 0, true, {steps: vfx_apc_xplo_steps}}};

FxPart vfx_impshuttle_xplo_flight_parts[] = {
    {FX_SHAPE_DEBRIS, &fxparam_shape_debris_craft_explo_small_2},
    {FX_FIRE_BURST_SHAPE, &fxparam_fire_burst_shape_craft_explo_small},
    {FX_SHOCKSPHERE, &fxparam_shocksphere_craft_explo},
    {FX_EXPLO_AT_OBJ_CENTER, &fxparam_single_xplo_craft_explo_medium},
    {FX_EXPLO_LIGHT, &fxparam_light_craft_explo_medium},
    {FX_LIST_END},
};

FxBranch vfx_impshuttle_xplo_flight_branches[] = {{0, FX_ALWAYS, vfx_impshuttle_xplo_flight_parts}};
FxGroup vfx_impshuttle_xplo_flight_group = {0, 1, vfx_impshuttle_xplo_flight_branches};

FxPart vfx_impshuttle_xplo_ground_parts[] = {
    {FX_SHAPE_DEBRIS, &fxparam_shape_debris_craft_explo_small_gnd},
    {FX_FIRE_BURST_SHAPE, &fxparam_fire_burst_shape_craft_explo_small_gnd},
    {FX_SHOCKSPHERE, &fxparam_shocksphere_craft_explo},
    {FX_EXPLO_AT_OBJ_CENTER, &fxparam_single_xplo_craft_explo_small_gnd},
    {FX_EXPLO_LIGHT, &fxparam_light_craft_explo_small_gnd},
    {FX_LIST_END},
};

FxBranch vfx_impshuttle_xplo_ground_branches[] = {{0, FX_ALWAYS, vfx_impshuttle_xplo_ground_parts}};
FxGroup vfx_impshuttle_xplo_ground_group = {0, 1, vfx_impshuttle_xplo_ground_branches};

FxStep vfx_impshuttle_xplo_steps[] = {
    FX_START_IF(FX_IN_FLIGHT, vfx_impshuttle_xplo_flight_group, vfx_impshuttle_xplo_ground_group),
    FX_STOP,
    FX_END,
};

FxEvent vfx_impshuttle_xplo[] = {{"all", 0, true, {steps: vfx_impshuttle_xplo_steps}}};

const FXPARAM_ShapeDebris fxparam_shape_debris_lander_box_explo_flt = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 170.0f, 1.0f},
    sizeOfPool: 96, usesSmallModels: 0, particleVolumeInM3: 1.0f, sizeUpscaleMax: 1.0f, minOf1perVolume: 1, size: 1.0f, sizeMinMul: 1, sizeMaxMul: 4, verticalBoostMin: 20.0f,
    verticalBoostMax: 40.0f, gravity: 140.0f, parentObjSpeedScale: 0.8f, speedMin: 150.0f, speedMax: 300.0f, lifeTimeMin: 3.0f,
    lifeTimeRndAdd: 15.0f, spinBySpeed: 0, spinDegPerSecMin: 300.0f, spinDegPerSecMax: 700.0f, unk_7c: 0, fireSmokeTrailPercentage: 0,
    fireSmokeParam: 0, fireTrailPercentage: 0, fireTrailParam: 0, smokeTrailPercentage: 0, smokeTrailParam: 0, fadeOutWhenLifeBelow: 0.5f,
    lightEmitterCollectRadius: 200.0f, speedDecayAfterTime: 0.1f, speedDecayUpToTime: 1.5f, speedDecayMinSpeedThreshold: 100.0f,
    speedDecayPerSecond: 400.0f, speedDecayGravAfterTime: 0.1f, speedDecayGravUpToTime: 1.5f, speedDecayGravMinSpeedThreshold: 100.0f,
    speedDecayGravPerSecond: 400.0f, collWith3do: false, bounceEvery: 5, minBounces: 1, maxBounces: 1, bounceFrictionScale: 0.2f,
    bounceSpinDecay: 0.9f, createMarks: true, markType: false, markScale: 1.0f, markColors: {{1, 0, 0, 200}, {15, 14, 14, 200}}, markDuration: 20.0f,
};

const FXPARAM_FireBurst fxparam_fire_burst_shape_lander_box_flt_01 = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 30.0f, 1.0f}, lod: {{2000.0f, 4000.0f, 6000.0f}},
    sizeOfPool: 32, numParticlesMin: 32, numParticlesMax: 96, releasePerSecMin: 80.0f, releasePerSecMax: 80.0f, emitSpeedMin: 0.0f,
    emitSpeedMax: 0.0f, animTimeScaleMin: 3.0f, animTimeScaleMax: 4.0f, emitSizeMin: 5.0f, emitSizeMax: 8.0f, sizeGrowMin: 0.0f,
    sizeGrowMax: 0.0f, sizeSquishMin: 1.0f, sizeSquishMax: 1.0f, rotMinDPS: 12, rotMaxDPS: 20, emitRadiusMin: 0.0f, emitRadiusMax: 0.0f,
    emitAngleMin: 1.0f, emitAngleMax: 2.0f, emitOutwardOnly: 0, attached: 0, lightRadius: 0.0f, lightSetting: 0,
    emitterMoveDir: VEC3(0.0f, 0.0f, 0.0f), offsetVector: VEC3(0.0f, 0.0f, 0.0f), enableTint: 0, tint: {{0, 0, 0, 0}, {0, 0, 0, 0}},
};

const FXPARAM_FireBurstShape fxparam_fire_burst_shape_lander_box_flt = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    numberOfBurstMin: 14, numberOfBurstMax: 26, burstParam1: &fxparam_fire_burst_shape_lander_box_flt_01,
    burstParam2: &fxparam_fire_burst_shape_lander_box_flt_01, burstParam3: &fxparam_fire_burst_shape_lander_box_flt_01,
    burstParam4: &fxparam_fire_burst_shape_lander_box_flt_01, emitterSpeedMin: 70.0f, emitterSpeedMax: 150.0f, emitterGravity: 120.0f,
};

const FXPARAM_EXPLO_AT_OBJ_CENTER fxparam_lander_box_xplo_flt = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    atBSphereCenter: true, minCount: 2, maxCount: 3, minScatterRadiusScale: 0.0f, maxScatterRadiusScale: 0.0f, minDiameterScale: 10.0f,
    diameterRndAddScale: 0.5f, speedScale: 1.2f, speedScaleRndAdd: 0.0f, rotMinDPS: 12, rotMaxDPS: 20, startDelay: -0.1f,
    createLight: false, createDetail: false, createGlowSingle: true, createGlowEvery: false,
};

const FXPARAM_ExploLight fxparam_lander_box_lights_flt = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    localOffset: VEC3(0.0f, 0.0f, 0.0f), radius: 300.0f, totalTimeMin: 0.8f, totalTimeMax: 0.8f, fadeBeforeEndMin: 0.2f,
    fadeBeforeEndMax: 0.2f, defaultPalette: 1, defaultModPalette: 0, modulationSpeed: 0.0f, numColors: 0,
    colors: {
        {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150},
        {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150},
        {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150},
    },
};

const FXPARAM_FIRE_SMOKE fxparam_shape_debris_lander_box_trail = {
    pPrio: 0, pProtected: false, pAttached: true, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 12.0f, 1.0f},
    sizeOfPool: 96, numParticlesMin: 80, numParticlesMax: 80, releasePerSecMin: 50.0f, releasePerSecMax: 50.0f, lightRadius: 0.0f,
    lightSetting: 0, emitRadiusMin: 0.0f, emitRadiusMax: 0.0f, emitAngleMin: 0.0f, emitAngleMax: 0.0f, emitOutwardOnly: 0,
    emitSpeedMin: 3.0f, emitSpeedMax: 3.0f, emitSizeMin: 2.0f, emitSizeMax: 2.0f, sizeSquishMin: 0.8f, sizeSquishMax: 1.2f, rotMinDPS: 12,
    rotMaxDPS: 20, fireAnimTimeScaleMin: 2.0f, fireAnimTimeScaleMax: 2.0f, fireSizeGrowMin: 0.0f, fireSizeGrowMax: 0.0f,
    fireTint: {{255, 230, 230, 255}, {230, 230, 230, 255}}, smokeAnimTimeScaleMin: 3.0f, smokeAnimTimeScaleMax: 3.0f,
    smokeSizeGrowMin: 0.4f, smokeSizeGrowMax: 0.8f, smokeSizeAscendMin: 0.0f, smokeSizeAscendMax: 0.0f,
    smokeTintS: {{120, 120, 120, 0}, {80, 80, 80, 0}}, smokeTintE: {{32, 32, 32, 0}, {0, 0, 0, 0}}, smokeTintSpeedMin: 6.0f,
    smokeTintSpeedMax: 6.0f, smokeAlphaMin: 128, smokeAlphaMax: 200, smokeAlphaFadeSpeedMin: 0.0f, smokeAlphaFadeSpeedMax: 0.0f,
    renderExploFirstFrame: 4.0f, renderExploTransitionFrame: 14.0f, renderExploLastFrame: 32.0f, renderSmokeTransitionScale: 0.7f,
};

const FXPARAM_ShapeDebris fxparam_sdeb1_lander_box_explo_gnd = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 40.0f, 1.0f},
    sizeOfPool: 192, usesSmallModels: 0, particleVolumeInM3: 1.0f, sizeUpscaleMax: 1.0f, minOf1perVolume: 1, size: 0.5f, sizeMinMul: 2, sizeMaxMul: 5, verticalBoostMin: 10.0f,
    verticalBoostMax: 28.0f, gravity: 60.0f, parentObjSpeedScale: 0.8f, speedMin: 20.0f, speedMax: 50.0f, lifeTimeMin: 8.0f, lifeTimeRndAdd: 15.0f,
    spinBySpeed: 0, spinDegPerSecMin: 300.0f, spinDegPerSecMax: 700.0f, unk_7c: 0, fireSmokeTrailPercentage: 20,
    fireSmokeParam: &fxparam_shape_debris_lander_box_trail, fireTrailPercentage: 0, fireTrailParam: 0, smokeTrailPercentage: 0,
    smokeTrailParam: 0, fadeOutWhenLifeBelow: 0.5f, lightEmitterCollectRadius: 200.0f, speedDecayAfterTime: 0.1f, speedDecayUpToTime: 1.5f,
    speedDecayMinSpeedThreshold: 100.0f, speedDecayPerSecond: 400.0f, speedDecayGravAfterTime: 0.1f, speedDecayGravUpToTime: 1.5f,
    speedDecayGravMinSpeedThreshold: 100.0f, speedDecayGravPerSecond: 400.0f, collWith3do: false, bounceEvery: 2, minBounces: 1,
    maxBounces: 1, bounceFrictionScale: 0.1f, bounceSpinDecay: 0.9f, createMarks: true, markType: true, markScale: 1.0f,
    markColors: {{19, 16, 17, 200}, {43, 41, 42, 200}}, markDuration: 45.0f,
};

const FXPARAM_ShapeDebris fxparam_sdeb2_lander_box_explo_gnd = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 40.0f, 1.0f},
    sizeOfPool: 32, usesSmallModels: 0, particleVolumeInM3: 1.0f, sizeUpscaleMax: 1.0f, minOf1perVolume: 1, size: 0.1f, sizeMinMul: 3, sizeMaxMul: 11, verticalBoostMin: 20.0f,
    verticalBoostMax: 40.0f, gravity: 45.0f, parentObjSpeedScale: 0.8f, speedMin: 10.0f, speedMax: 20.0f, lifeTimeMin: 8.0f, lifeTimeRndAdd: 15.0f,
    spinBySpeed: 0, spinDegPerSecMin: 300.0f, spinDegPerSecMax: 450.0f, unk_7c: 0, fireSmokeTrailPercentage: 20,
    fireSmokeParam: &fxparam_shape_debris_lander_box_trail, fireTrailPercentage: 0, fireTrailParam: 0, smokeTrailPercentage: 0,
    smokeTrailParam: 0, fadeOutWhenLifeBelow: 0.5f, lightEmitterCollectRadius: 200.0f, speedDecayAfterTime: 0.1f, speedDecayUpToTime: 1.5f,
    speedDecayMinSpeedThreshold: 100.0f, speedDecayPerSecond: 400.0f, speedDecayGravAfterTime: 0.1f, speedDecayGravUpToTime: 1.5f,
    speedDecayGravMinSpeedThreshold: 120.0f, speedDecayGravPerSecond: 200.0f, collWith3do: false, bounceEvery: 2, minBounces: 1,
    maxBounces: 2, bounceFrictionScale: 0.2f, bounceSpinDecay: 0.9f, createMarks: true, markType: true, markScale: 1.0f,
    markColors: {{19, 16, 17, 200}, {43, 41, 42, 200}}, markDuration: 45.0f,
};

const FXPARAM_FireBurst fxparam_fire_burst_lander_box01_gnd = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 5.0f, 1.0f}, lod: {{2000.0f, 4000.0f, 6000.0f}},
    sizeOfPool: 32, numParticlesMin: 32, numParticlesMax: 96, releasePerSecMin: 80.0f, releasePerSecMax: 80.0f, emitSpeedMin: 0.0f,
    emitSpeedMax: 0.0f, animTimeScaleMin: 3.0f, animTimeScaleMax: 4.0f, emitSizeMin: 1.0f, emitSizeMax: 1.0f, sizeGrowMin: 0.0f,
    sizeGrowMax: 0.0f, sizeSquishMin: 1.0f, sizeSquishMax: 1.0f, rotMinDPS: 12, rotMaxDPS: 20, emitRadiusMin: 0.0f, emitRadiusMax: 0.0f,
    emitAngleMin: 1.0f, emitAngleMax: 2.0f, emitOutwardOnly: 0, attached: 0, lightRadius: 0.0f, lightSetting: 0,
    emitterMoveDir: VEC3(0.0f, 0.0f, 0.0f), offsetVector: VEC3(0.0f, 0.0f, 0.0f), enableTint: 0, tint: {{0, 0, 0, 0}, {0, 0, 0, 0}},
};

const FXPARAM_FireBurst fxparam_fire_burst_lander_box02_gnd = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 6.0f, 1.0f}, lod: {{2000.0f, 4000.0f, 6000.0f}},
    sizeOfPool: 64, numParticlesMin: 16, numParticlesMax: 48, releasePerSecMin: 40.0f, releasePerSecMax: 40.0f, emitSpeedMin: 0.0f,
    emitSpeedMax: 0.0f, animTimeScaleMin: 2.8f, animTimeScaleMax: 2.8f, emitSizeMin: 2.5f, emitSizeMax: 2.5f, sizeGrowMin: 1.0f,
    sizeGrowMax: 1.0f, sizeSquishMin: 1.0f, sizeSquishMax: 1.4f, rotMinDPS: 12, rotMaxDPS: 20, emitRadiusMin: 0.0f, emitRadiusMax: 0.0f,
    emitAngleMin: 1.0f, emitAngleMax: 2.0f, emitOutwardOnly: 0, attached: 0, lightRadius: 0.0f, lightSetting: 0,
    emitterMoveDir: VEC3(0.0f, 0.0f, 0.0f), offsetVector: VEC3(0.0f, 0.0f, 0.0f), enableTint: 0, tint: {{0, 0, 0, 0}, {0, 0, 0, 0}},
};

const FXPARAM_FireBurstShape fxparam_fire_burst_shape_lander_box_gnd = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    numberOfBurstMin: 14, numberOfBurstMax: 26, burstParam1: &fxparam_fire_burst_lander_box01_gnd,
    burstParam2: &fxparam_fire_burst_lander_box02_gnd, burstParam3: &fxparam_fire_burst_lander_box01_gnd,
    burstParam4: &fxparam_fire_burst_lander_box02_gnd, emitterSpeedMin: 5.0f, emitterSpeedMax: 40.0f, emitterGravity: 80.0f,
};

const FXPARAM_Shocksphere fxparam_shocksphere_lander_box_gnd = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f},
    useObjectShape: 1, expandRetract: 1, atBSphereCenter: 1, alwaysUpright: 0, startShape: VEC3(1.0f, 1.0f, 1.0f),
    endShape: VEC3(1.0f, 1.0f, 1.0f), startSizeMin: 0.1f, startSizeMax: 0.1f, endSizeMin: 1.0f, endSizeMax: 1.0f, timeMin: 0.24f,
    timeMax: 0.32f, timeAlphaFadeStart: 0.6f, timeIntoScale: 0.4f, attach2Object: 0, customTint: 0, tintIsRange: 0, alternateTexture: 0,
    tintA: {255, 255, 255, 200}, tintB: {255, 255, 255, 150}, spinMajorAxisOnly: 1, minSpinDeg: 500.0f, maxSpinDeg: 600.0f,
    dirAndSpeed: VEC3(0.0f, 0.0f, 0.0f),
};

const FXPARAM_EXPLO_AT_OBJ_CENTER fxparam_lander_box_xplo_gnd = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    atBSphereCenter: true, minCount: 1, maxCount: 2, minScatterRadiusScale: 0.0f, maxScatterRadiusScale: 0.2f, minDiameterScale: 10.0f,
    diameterRndAddScale: 0.0f, speedScale: 1.0f, speedScaleRndAdd: 0.0f, rotMinDPS: 4, rotMaxDPS: 6, startDelay: -0.1f, createLight: false,
    createDetail: false, createGlowSingle: true, createGlowEvery: false,
};

const FXPARAM_ExploLight fxparam_lander_box_lights_gnd = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    localOffset: VEC3(0.0f, 0.0f, 0.0f), radius: 40.0f, totalTimeMin: 0.8f, totalTimeMax: 0.8f, fadeBeforeEndMin: 0.2f,
    fadeBeforeEndMax: 0.2f, defaultPalette: 1, defaultModPalette: 0, modulationSpeed: 0.0f, numColors: 0,
    colors: {
        {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150},
        {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150},
        {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150},
    },
};

const FXPARAM_ScorchMark fxparam_lander_box_scorch_mark = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    type: 0, stMode: false, gndScaleXmin: 6.0f, gndScaleXmax: 8.0f, gndScaleZmin: 6.0f, gndScaleZmax: 8.0f, gndRaiseY: 0.1f,
    gndMinAlpha: 255, gndMaxAlpha: 255, gndColor: {0, 0, 0, 2}, gndLifeTime: 30.0f, fltScaleXmin: 6.0f, fltScaleXmax: 6.0f,
    fltScaleZmin: 7.4f, fltScaleZmax: 7.4f, fltRaiseY: 0.5f, fltMinAlpha: 255, fltMaxAlpha: 255, fltColor: {0, 0, 0, 0},
    fltLifeTime: 30.0f, maxRndRotate: 180.0f,
};

const FXPARAM_EXPLO_AT_CLSN_P fxusrprm_imperial_lander_box_hit_xplo = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f},
    diameter: 4.0f, diameterRndAdd: 0.0f, speedScale: 5.0f, speedScaleRndAdd: 0.0f, rotMinDPS: 12, rotMaxDPS: 20, startDelay: 0.0f,
    createLight: true, createDetail: false, createGlowSingle: false,
};

const FXPARAM_GenericSparks fxparam_imperial_lander_box_hit_sparks = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 6.0f, 1.0f}, lod: {{1000.0f, 1000.0f, 1000.0f}},
    sizeOfPool: 192, spreadAngle: 5.0f, duration: 0.1f, density: 10.0f, openAngle: 10.0f, lifeTime: 0.2f, speed: 40.0f, gravity: -30.0f,
    colorSpeedMin: 0.8f, colorSpeedMax: 4.0f, alphaSpeedMin: 0.0f, alphaSpeedMax: 0.0f, lengthMin: 3.0f, lengthMax: 7.0f, glowSize: 0.5f,
    glowTime: 0.15f, glowSizeSpeed: 50.0f, glowAlphaSpeed: 0.0f, colorPaletteIndex: -1, lineWidthMin: 0.0f, lineWidthMax: 42.5f,
    relativePointSize: 2.0f,
};

FxPart vfx_impbox_hit_hoth_parts[] = {
    {FX_GENERIC_SPARKS, &fxparam_imperial_lander_box_hit_sparks},
    {FX_EXPLO_AT_CLSN_P, &fxusrprm_imperial_lander_box_hit_xplo},
    {FX_LIST_END},
};

FxBranch vfx_impbox_hit_hoth_branches[] = {{0, FX_ALWAYS, vfx_impbox_hit_hoth_parts}};
FxGroup vfx_impbox_hit_hoth_group = {0, 1, vfx_impbox_hit_hoth_branches};

FxEvent vfx_impbox_hit[] = {
    {"lvl_L_06_Hoth:00", 0, false, {group: &vfx_impbox_hit_hoth_group}},
    {"all", 0, true, {steps: vfx_default_hit_steps}},
};

FxPart vfx_impbox_xplo_flight_parts[] = {
    {FX_SHAPE_DEBRIS, &fxparam_shape_debris_lander_box_explo_flt},
    {FX_FIRE_BURST_SHAPE, &fxparam_fire_burst_shape_lander_box_flt},
    {FX_EXPLO_AT_OBJ_CENTER, &fxparam_lander_box_xplo_flt},
    {FX_EXPLO_LIGHT, &fxparam_lander_box_lights_flt},
    {FX_LIST_END},
};

FxBranch vfx_impbox_xplo_flight_branches[] = {{0, FX_ALWAYS, vfx_impbox_xplo_flight_parts}};
FxGroup vfx_impbox_xplo_flight_group = {0, 1, vfx_impbox_xplo_flight_branches};

FxPart vfx_impbox_xplo_ground_parts_1[] = {
    {FX_SHAPE_DEBRIS, &fxparam_sdeb1_lander_box_explo_gnd},
    {FX_FIRE_BURST_SHAPE, &fxparam_fire_burst_shape_lander_box_gnd},
    {FX_SHOCKSPHERE, &fxparam_shocksphere_lander_box_gnd},
    {FX_EXPLO_AT_OBJ_CENTER, &fxparam_lander_box_xplo_gnd},
    {FX_EXPLO_LIGHT, &fxparam_lander_box_lights_gnd},
    {FX_SCORCH_MARK, &fxparam_lander_box_scorch_mark},
    {FX_LIST_END},
};

FxPart vfx_impbox_xplo_ground_parts_2[] = {
    {FX_SHAPE_DEBRIS, &fxparam_sdeb2_lander_box_explo_gnd},
    {FX_FIRE_BURST_SHAPE, &fxparam_fire_burst_shape_lander_box_gnd},
    {FX_SHOCKSPHERE, &fxparam_shocksphere_lander_box_gnd},
    {FX_EXPLO_AT_OBJ_CENTER, &fxparam_lander_box_xplo_gnd},
    {FX_EXPLO_LIGHT, &fxparam_lander_box_lights_gnd},
    {FX_SCORCH_MARK, &fxparam_lander_box_scorch_mark},
    {FX_LIST_END},
};

FxBranch vfx_impbox_xplo_ground_branches[] = {
    {0, 50, vfx_impbox_xplo_ground_parts_1},
    {0, 50, vfx_impbox_xplo_ground_parts_2},
};

FxGroup vfx_impbox_xplo_ground_group = {0, 2, vfx_impbox_xplo_ground_branches};

FxStep vfx_impbox_xplo_steps[] = {
    FX_START_IF(FX_IN_FLIGHT, vfx_impbox_xplo_flight_group, vfx_impbox_xplo_ground_group),
    FX_STOP,
    FX_END,
};

FxEvent vfx_impbox_xplo[] = {{"all", 0, true, {steps: vfx_impbox_xplo_steps}}};

FxPart vfx_republicgunship_xplo_ground_parts[] = {
    {FX_SHAPE_DEBRIS, &fxparam_sdeb1_lander_box_explo_gnd},
    {FX_FIRE_BURST_SHAPE, &fxparam_fire_burst_shape_lander_box_gnd},
    {FX_EXPLO_AT_OBJ_CENTER, &fxparam_lander_box_xplo_gnd},
    {FX_EXPLO_LIGHT, &fxparam_lander_box_lights_gnd},
    {FX_LIST_END},
};

FxPart vfx_republicgunship_xplo_flight_parts[] = {
    {FX_SHAPE_DEBRIS, &fxparam_shape_debris_craft_explo},
    {FX_FIRE_BURST_SHAPE, &fxparam_fire_burst_shape_craft_explo},
    {FX_SHOCKSPHERE, &fxparam_shocksphere_craft_explo},
    {FX_EXPLO_AT_OBJ_CENTER, &fxparam_single_xplo_craft_explo},
    {FX_EXPLO_LIGHT, &fxparam_light_craft_explo},
    {FX_LIST_END},
};

FxStep vfx_republicgunship_xplo_steps[] = {
    FX_START_PARTS_IF(FX_IN_FLIGHT, vfx_republicgunship_xplo_flight_parts, vfx_republicgunship_xplo_ground_parts),
    FX_STOP,
    FX_END,
};

FxEvent vfx_republicgunship_xplo[] = {{"all", 0, true, {steps: vfx_republicgunship_xplo_steps}}};

const FXPARAM_FIRE_SMOKE fxparam_speederbike_debris_fire_smoke_bike = {
    pPrio: 0, pProtected: false, pAttached: true, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 10.0f, 1.0f},
    sizeOfPool: 80, numParticlesMin: 50, numParticlesMax: 350, releasePerSecMin: 150.0f, releasePerSecMax: 150.0f, lightRadius: 4.0f,
    lightSetting: 0, emitRadiusMin: 0.0f, emitRadiusMax: 0.0f, emitAngleMin: 0.0f, emitAngleMax: 0.0f, emitOutwardOnly: 0,
    emitSpeedMin: 4.0f, emitSpeedMax: 4.0f, emitSizeMin: 1.0f, emitSizeMax: 1.0f, sizeSquishMin: 0.8f, sizeSquishMax: 1.2f, rotMinDPS: 12,
    rotMaxDPS: 20, fireAnimTimeScaleMin: 3.0f, fireAnimTimeScaleMax: 3.0f, fireSizeGrowMin: 0.0f, fireSizeGrowMax: 0.0f,
    fireTint: {{255, 230, 230, 255}, {230, 230, 230, 255}}, smokeAnimTimeScaleMin: 2.0f, smokeAnimTimeScaleMax: 2.0f,
    smokeSizeGrowMin: 0.4f, smokeSizeGrowMax: 0.8f, smokeSizeAscendMin: 0.0f, smokeSizeAscendMax: 0.0f,
    smokeTintS: {{120, 120, 120, 0}, {80, 80, 80, 0}}, smokeTintE: {{32, 32, 32, 0}, {0, 0, 0, 0}}, smokeTintSpeedMin: 6.0f,
    smokeTintSpeedMax: 6.0f, smokeAlphaMin: 128, smokeAlphaMax: 200, smokeAlphaFadeSpeedMin: 200.0f, smokeAlphaFadeSpeedMax: 200.0f,
    renderExploFirstFrame: 4.0f, renderExploTransitionFrame: 14.0f, renderExploLastFrame: 32.0f, renderSmokeTransitionScale: 0.7f,
};

const FXPARAM_FinalDebris fxparam_speederbike_debris_bike = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 70.0f, 1.0f},
    sizeOfPool: 32, preRollSec: 0.0f, shapeDebris: true, numToEmitMin: 10, numToEmitMax: 10, releasePerSecMin: 0.0f,
    releasePerSecMax: 0.0f, emitRadiusMin: 0.0f, emitRadiusMax: 1.0f, emitHeightMin: 0.0f, emitHeightMax: 0.0f, emitOutwardOnly: true,
    particleVolumeInM3: 0.01f, sizeUpscaleMax: 1.0f, minOf1perVolume: true, subMatrixName: 0, size: 0.1f, sizeMinMul: 3, sizeMaxMul: 3,
    emitAngleMin: 0.0f, emitAngleMax: 180.0f, parentObjSpeedScale: 0.8f, speed: 20.0f, speedMinMul: 1, speedMaxMul: 1, lifeTimeMin: 5.0f,
    lifeTimeMax: 15.0f, spinBySpeedScale: 0.0f, spinDegPerSecMin: 200.0f, spinDegPerSecMax: 600.0f, gravity: 80.0f, verticalBoost: 5.0f,
    verticalBoostMinMul: 1, verticalBoostMaxMul: 4, speedDecayAfterTime: 0.1f, speedDecayUpToTime: 1.5f,
    speedDecayMinSpeedThreshold: 100.0f, speedDecayPerSecond: 400.0f, speedDecayGravAfterTime: 0.1f, speedDecayGravUpToTime: 3.0f,
    speedDecayGravMinSpeedThreshold: 100.0f, speedDecayGravPerSecond: 400.0f, fadeOutWhenLifeBelow: 0.5f,
    lightEmitterCollectRadius: 200.0f, Odds_MtlLrgRound: 3, Odds_MtlLrgTwist: 10, Odds_MtlSmlRound: 10, Odds_MtlSmlTwist: 10,
    Odds_StnSmlRound: 0, Odds_StnMedRound: 0, Odds_StnLrgRound: 0, collWith3do: false, bounceEvery: 1, minBounces: 1, maxBounces: 3,
    dieAfterBounce: true, bounceFrictionScale: 0.2f, bounceSpinDecay: 0.4f, triggerDefaultEvent: false, hitEventName: 0,
    createMarks: false, markType: 0, markScale: 1.0f, markColorA: {49, 49, 49, 47}, markColorB: {40, 40, 40, 83}, markDuration: 20.0f,
    enableTint: false, useHMapColorAtEmitPos: false, baseColor: {255, 255, 255, 255}, col_HUE_percentage: 0.01f,
    col_SAT_percentageMin: 0.1f, col_SAT_percentageMax: 0.1f, col_BRI_percentageMin: 0.05f, col_BRI_percentageMax: 0.05f,
    fireSmokeTrailPercentage: 50, fireSmokeParam: &fxparam_speederbike_debris_fire_smoke_bike, fireTrailPercentage: 0, fireTrailParam: 0,
    smokeTrailPercentage: 0, smokeTrailParam: 0,
};

const FXPARAM_EXPLO_AT_OBJ_CENTER fxparam_speederbike_xplo_bike = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    atBSphereCenter: true, minCount: 4, maxCount: 8, minScatterRadiusScale: 0.1f, maxScatterRadiusScale: 0.8f, minDiameterScale: 4.0f,
    diameterRndAddScale: 0.0f, speedScale: 2.0f, speedScaleRndAdd: 0.0f, rotMinDPS: 12, rotMaxDPS: 20, startDelay: -0.12f,
    createLight: false, createDetail: false, createGlowSingle: true, createGlowEvery: false,
};

FxPart vfx_speederbike_xplo_parts[] = {
    {FX_FINAL_DEBRIS, &fxparam_speederbike_debris_bike},
    {FX_EXPLO_AT_OBJ_CENTER, &fxparam_speederbike_xplo_bike},
    {FX_EXPLO_LIGHT, &fxg_light_medium_flt},
    {FX_LIST_END},
};

FxBranch vfx_speederbike_xplo_branches[] = {{0, FX_ALWAYS, vfx_speederbike_xplo_parts}};
FxGroup vfx_speederbike_xplo_group = {0, 1, vfx_speederbike_xplo_branches};
FxEvent vfx_speederbike_xplo[] = {{"all", 0, false, {group: &vfx_speederbike_xplo_group}}};

const FXPARAM_FIRE_SMOKE fxparam_player_craft_debris_fire_smoke = {
    pPrio: 0, pProtected: false, pAttached: true, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 10.0f, 1.0f},
    sizeOfPool: 80, numParticlesMin: 100, numParticlesMax: 350, releasePerSecMin: 150.0f, releasePerSecMax: 150.0f, lightRadius: 4.0f,
    lightSetting: 0, emitRadiusMin: 0.0f, emitRadiusMax: 0.0f, emitAngleMin: 0.0f, emitAngleMax: 0.0f, emitOutwardOnly: 0,
    emitSpeedMin: 4.0f, emitSpeedMax: 4.0f, emitSizeMin: 1.1f, emitSizeMax: 1.8f, sizeSquishMin: 0.8f, sizeSquishMax: 1.2f, rotMinDPS: 12,
    rotMaxDPS: 20, fireAnimTimeScaleMin: 6.0f, fireAnimTimeScaleMax: 8.0f, fireSizeGrowMin: 0.0f, fireSizeGrowMax: 0.0f,
    fireTint: {{255, 230, 230, 255}, {230, 230, 230, 255}}, smokeAnimTimeScaleMin: 1.0f, smokeAnimTimeScaleMax: 6.0f,
    smokeSizeGrowMin: 0.4f, smokeSizeGrowMax: 0.8f, smokeSizeAscendMin: 0.0f, smokeSizeAscendMax: 0.0f,
    smokeTintS: {{120, 120, 120, 0}, {80, 80, 80, 0}}, smokeTintE: {{32, 32, 32, 0}, {0, 0, 0, 0}}, smokeTintSpeedMin: 6.0f,
    smokeTintSpeedMax: 6.0f, smokeAlphaMin: 128, smokeAlphaMax: 200, smokeAlphaFadeSpeedMin: 200.0f, smokeAlphaFadeSpeedMax: 400.0f,
    renderExploFirstFrame: 4.0f, renderExploTransitionFrame: 14.0f, renderExploLastFrame: 32.0f, renderSmokeTransitionScale: 0.7f,
};

const FXPARAM_FinalDebris fxparam_player_craft_debris = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 70.0f, 1.0f},
    sizeOfPool: 128, preRollSec: 0.0f, shapeDebris: true, numToEmitMin: 10, numToEmitMax: 10, releasePerSecMin: 0.0f,
    releasePerSecMax: 0.0f, emitRadiusMin: 0.0f, emitRadiusMax: 1.0f, emitHeightMin: 0.0f, emitHeightMax: 0.0f, emitOutwardOnly: true,
    particleVolumeInM3: 0.01f, sizeUpscaleMax: 1.0f, minOf1perVolume: true, subMatrixName: 0, size: 0.22f, sizeMinMul: 1, sizeMaxMul: 6,
    emitAngleMin: 0.0f, emitAngleMax: 180.0f, parentObjSpeedScale: 0.2f, speed: 12.0f, speedMinMul: 1, speedMaxMul: 6, lifeTimeMin: 5.0f,
    lifeTimeMax: 8.0f, spinBySpeedScale: 0.0f, spinDegPerSecMin: 200.0f, spinDegPerSecMax: 600.0f, gravity: 80.0f, verticalBoost: 10.0f,
    verticalBoostMinMul: 1, verticalBoostMaxMul: 4, speedDecayAfterTime: 0.1f, speedDecayUpToTime: 3.0f,
    speedDecayMinSpeedThreshold: 100.0f, speedDecayPerSecond: 400.0f, speedDecayGravAfterTime: 0.1f, speedDecayGravUpToTime: 3.0f,
    speedDecayGravMinSpeedThreshold: 100.0f, speedDecayGravPerSecond: 400.0f, fadeOutWhenLifeBelow: 0.5f,
    lightEmitterCollectRadius: 200.0f, Odds_MtlLrgRound: 6, Odds_MtlLrgTwist: 5, Odds_MtlSmlRound: 10, Odds_MtlSmlTwist: 8,
    Odds_StnSmlRound: 0, Odds_StnMedRound: 0, Odds_StnLrgRound: 0, collWith3do: false, bounceEvery: 1, minBounces: 1, maxBounces: 3,
    dieAfterBounce: false, bounceFrictionScale: 0.2f, bounceSpinDecay: 0.4f, triggerDefaultEvent: false, hitEventName: 0,
    createMarks: false, markType: 0, markScale: 1.0f, markColorA: {49, 49, 49, 47}, markColorB: {40, 40, 40, 83}, markDuration: 20.0f,
    enableTint: false, useHMapColorAtEmitPos: false, baseColor: {255, 255, 255, 255}, col_HUE_percentage: 0.01f,
    col_SAT_percentageMin: 0.1f, col_SAT_percentageMax: 0.1f, col_BRI_percentageMin: 0.05f, col_BRI_percentageMax: 0.05f,
    fireSmokeTrailPercentage: 9, fireSmokeParam: &fxparam_player_craft_debris_fire_smoke, fireTrailPercentage: 0, fireTrailParam: 0,
    smokeTrailPercentage: 0, smokeTrailParam: 0,
};

const FXPARAM_EXPLO_AT_OBJ_CENTER fxparam_player_craft_xplo = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    atBSphereCenter: true, minCount: 8, maxCount: 8, minScatterRadiusScale: 0.1f, maxScatterRadiusScale: 1.0f, minDiameterScale: 4.0f,
    diameterRndAddScale: 0.0f, speedScale: 1.0f, speedScaleRndAdd: 0.0f, rotMinDPS: 12, rotMaxDPS: 20, startDelay: -0.1f,
    createLight: true, createDetail: false, createGlowSingle: true, createGlowEvery: false,
};

const FXPARAM_FireBurst fxparam_player_craft_fire_burst_shape01 = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f}, lod: {{2000.0f, 4000.0f, 6000.0f}},
    sizeOfPool: 32, numParticlesMin: 96, numParticlesMax: 128, releasePerSecMin: 80.0f, releasePerSecMax: 80.0f, emitSpeedMin: 0.0f,
    emitSpeedMax: 0.0f, animTimeScaleMin: 3.0f, animTimeScaleMax: 4.0f, emitSizeMin: 2.0f, emitSizeMax: 2.0f, sizeGrowMin: 0.0f,
    sizeGrowMax: 0.0f, sizeSquishMin: 1.0f, sizeSquishMax: 1.0f, rotMinDPS: 12, rotMaxDPS: 20, emitRadiusMin: 0.0f, emitRadiusMax: 0.0f,
    emitAngleMin: 1.0f, emitAngleMax: 2.0f, emitOutwardOnly: 0, attached: 0, lightRadius: 0.0f, lightSetting: 0,
    emitterMoveDir: VEC3(0.0f, 0.0f, 0.0f), offsetVector: VEC3(0.0f, 0.0f, 0.0f), enableTint: 0, tint: {{0, 0, 0, 0}, {0, 0, 0, 0}},
};

const FXPARAM_FireBurst fxparam_player_craft_fire_burst_shape02 = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f}, lod: {{2000.0f, 4000.0f, 6000.0f}},
    sizeOfPool: 64, numParticlesMin: 50, numParticlesMax: 100, releasePerSecMin: 60.0f, releasePerSecMax: 60.0f, emitSpeedMin: 0.0f,
    emitSpeedMax: 0.0f, animTimeScaleMin: 2.8f, animTimeScaleMax: 2.8f, emitSizeMin: 1.5f, emitSizeMax: 1.5f, sizeGrowMin: 0.0f,
    sizeGrowMax: 0.0f, sizeSquishMin: 1.0f, sizeSquishMax: 1.4f, rotMinDPS: 12, rotMaxDPS: 20, emitRadiusMin: 0.0f, emitRadiusMax: 0.0f,
    emitAngleMin: 1.0f, emitAngleMax: 2.0f, emitOutwardOnly: 0, attached: 0, lightRadius: 0.0f, lightSetting: 0,
    emitterMoveDir: VEC3(0.0f, 0.0f, 0.0f), offsetVector: VEC3(0.0f, 0.0f, 0.0f), enableTint: 0, tint: {{0, 0, 0, 0}, {0, 0, 0, 0}},
};

const FXPARAM_FireBurstShape fxparam_player_craft_fire_burst_shape = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    numberOfBurstMin: 12, numberOfBurstMax: 12, burstParam1: &fxparam_player_craft_fire_burst_shape01,
    burstParam2: &fxparam_player_craft_fire_burst_shape01, burstParam3: &fxparam_player_craft_fire_burst_shape02,
    burstParam4: &fxparam_player_craft_fire_burst_shape02, emitterSpeedMin: 20.0f, emitterSpeedMax: 50.0f, emitterGravity: 10.0f,
};

FxPart vfx_nsf_xplo_parts[] = {
    {FX_FIRE_BURST_SHAPE, &fxparam_player_craft_fire_burst_shape},
    {FX_FINAL_DEBRIS, &fxparam_player_craft_debris},
    {FX_EXPLO_AT_OBJ_CENTER, &fxparam_player_craft_xplo},
    {FX_EXPLO_LIGHT, &fxg_light_medium_flt},
    {FX_LIST_END},
};

FxBranch vfx_nsf_xplo_branches[] = {{0, FX_ALWAYS, vfx_nsf_xplo_parts}};
FxGroup vfx_nsf_xplo_group = {0, 1, vfx_nsf_xplo_branches};

// VFX_playerCraftXplo, VFX_awingXplo, VFX_xwingXplo, VFX_ywingXplo, VFX_bwingXplo, VFX_skyhopperXplo, VFX_slave1Xplo, VFX_nsfXplo,
// VFX_falconXplo, VFX_jsfXplo, VFX_snowspeederXplo, VFX_landspeederXplo
FxEvent vfx_nsf_xplo[] = {{"all", 0, false, {group: &vfx_nsf_xplo_group}}};

const FXPARAM_L3DCustomSparks fxparam_player_craft_hit_bike = {
    pPrio: 0, pProtected: false, pAttached: true, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 20.0f, 1.0f}, lod: {{2000.0f, 2000.0f, 2000.0f}},
    inLocalCoords: 1, sizeOfPool: 64, preRoll: 0.05f, emitterLifeTime: 0.1f, minSparksPerBurst: 64, maxSparksPerBurst: 64,
    pauseAfterBurst: 10.0f, pauseMaxMultiplier: 20, releasePerSecMin: 300.0f, releasePerSecMax: 300.0f, emitRadiusMin: 0.01f,
    emitRadiusMax: 0.01f, emitHeightMin: 0.0f, emitHeightMax: 0.0f, emitAngleMin: 4.0f, emitAngleMax: 45.0f, emitSpeedMin: 0.5f,
    emitSpeedMax: 2.0f, lifetime: 0.02f, lifetimeMaxMultiplier: 14, gravity: 0.0f, length: 0.05f, lengthMaxMultiplier: 5,
    colors: {
        {{255, 244, 238, 200}, {222, 143, 18, 200}}, {{255, 183, 120, 200}, {255, 248, 118, 200}},
        {{255, 157, 128, 200}, {212, 237, 255, 200}},
    },
    fadeSpeedMin: 600.0f, fadeSpeedMax: 800.0f, glowColor1: {255, 142, 82, 200}, glowColor2: {255, 255, 255, 200}, glowIntensityMin: 180,
    glowIntensityMax: 200, glowSize: 1.0f, counterscaleDistance: 50.0f, counterScaleMinSize: 40, counterScaleMaxSize: 128,
    frontPointScale: 1.5f,
};

const FXPARAM_L3DCustomSparks fxparam_player_craft_hit_grnd = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 2.0f, 1.0f}, lod: {{50.0f, 100.0f, 200.0f}},
    inLocalCoords: 0, sizeOfPool: 16, preRoll: 0.1f, emitterLifeTime: 0.1f, minSparksPerBurst: 16, maxSparksPerBurst: 16,
    pauseAfterBurst: 10.0f, pauseMaxMultiplier: 20, releasePerSecMin: 60.0f, releasePerSecMax: 80.0f, emitRadiusMin: 0.1f,
    emitRadiusMax: 0.1f, emitHeightMin: 0.0f, emitHeightMax: 0.0f, emitAngleMin: 4.0f, emitAngleMax: 20.0f, emitSpeedMin: 0.5f,
    emitSpeedMax: 1.4f, lifetime: 0.1f, lifetimeMaxMultiplier: 10, gravity: 4.0f, length: 0.04f, lengthMaxMultiplier: 3,
    colors: {
        {{255, 244, 238, 200}, {222, 143, 18, 200}}, {{255, 183, 120, 200}, {255, 248, 118, 200}},
        {{255, 157, 128, 200}, {212, 237, 255, 200}},
    },
    fadeSpeedMin: 80.0f, fadeSpeedMax: 140.0f, glowColor1: {255, 142, 82, 200}, glowColor2: {255, 255, 255, 200}, glowIntensityMin: 180,
    glowIntensityMax: 200, glowSize: 2.0f, counterscaleDistance: 50.0f, counterScaleMinSize: 16, counterScaleMaxSize: 64,
    frontPointScale: 2.5f,
};

const FXPARAM_L3DCustomSparks fxparam_player_craft_hit_flt = {
    pPrio: 0, pProtected: false, pAttached: true, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 20.0f, 1.0f}, lod: {{2000.0f, 2000.0f, 2000.0f}},
    inLocalCoords: 1, sizeOfPool: 64, preRoll: 0.1f, emitterLifeTime: 0.1f, minSparksPerBurst: 64, maxSparksPerBurst: 64,
    pauseAfterBurst: 10.0f, pauseMaxMultiplier: 20, releasePerSecMin: 300.0f, releasePerSecMax: 300.0f, emitRadiusMin: 0.1f,
    emitRadiusMax: 0.1f, emitHeightMin: 0.0f, emitHeightMax: 0.0f, emitAngleMin: 4.0f, emitAngleMax: 35.0f, emitSpeedMin: 3.0f,
    emitSpeedMax: 5.0f, lifetime: 0.02f, lifetimeMaxMultiplier: 30, gravity: 0.0f, length: 0.5f, lengthMaxMultiplier: 4,
    colors: {
        {{255, 244, 238, 200}, {222, 143, 18, 200}}, {{255, 183, 120, 200}, {255, 248, 118, 200}},
        {{255, 157, 128, 200}, {212, 237, 255, 200}},
    },
    fadeSpeedMin: 300.0f, fadeSpeedMax: 450.0f, glowColor1: {255, 142, 82, 200}, glowColor2: {255, 255, 255, 200}, glowIntensityMin: 180,
    glowIntensityMax: 200, glowSize: 2.0f, counterscaleDistance: 320.0f, counterScaleMinSize: 15, counterScaleMaxSize: 128,
    frontPointScale: 1.5f,
};

const FXPARAM_L3DCustomSparks fxparam_player_craft_hit_grnd_atat_cockpit = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 10.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f}, lod: {{100.0f, 100.0f, 100.0f}},
    inLocalCoords: 0, sizeOfPool: 16, preRoll: 0.1f, emitterLifeTime: 0.1f, minSparksPerBurst: 6, maxSparksPerBurst: 16,
    pauseAfterBurst: 10.0f, pauseMaxMultiplier: 20, releasePerSecMin: 60.0f, releasePerSecMax: 80.0f, emitRadiusMin: 0.0f,
    emitRadiusMax: 0.1f, emitHeightMin: 0.0f, emitHeightMax: 0.0f, emitAngleMin: 0.0f, emitAngleMax: 10.0f, emitSpeedMin: 0.5f,
    emitSpeedMax: 1.4f, lifetime: 0.1f, lifetimeMaxMultiplier: 10, gravity: 0.0f, length: 0.0f, lengthMaxMultiplier: 0,
    colors: {
        {{255, 244, 238, 200}, {222, 143, 18, 200}}, {{255, 183, 120, 200}, {255, 248, 118, 200}},
        {{255, 157, 128, 200}, {212, 237, 255, 200}},
    },
    fadeSpeedMin: 80.0f, fadeSpeedMax: 140.0f, glowColor1: {255, 142, 82, 200}, glowColor2: {255, 255, 255, 200}, glowIntensityMin: 100,
    glowIntensityMax: 160, glowSize: 2.0f, counterscaleDistance: 50.0f, counterScaleMinSize: 0, counterScaleMaxSize: 0,
    frontPointScale: 0.0f,
};

FxPart vfx_default_hit_player_bike_parts[] = {
    {FX_L3D_CUSTOM_SPARKS, &fxparam_player_craft_hit_bike},
    {FX_LIST_END},
};

FxPart vfx_default_hit_player_ground_parts[] = {
    {FX_L3D_CUSTOM_SPARKS, &fxparam_player_craft_hit_grnd},
    {FX_LIST_END},
};

FxPart vfx_default_hit_player_flight_parts[] = {
    {FX_L3D_CUSTOM_SPARKS, &fxparam_player_craft_hit_flt},
    {FX_LIST_END},
};

FxStep vfx_default_hit_player_steps[] = {
    FX_GOTO_IF(FX_ON_BIKE, 3), // 0
    FX_START_PARTS_IF(FX_ON_GROUND, vfx_default_hit_player_ground_parts, vfx_default_hit_player_flight_parts), // 1
    FX_STOP, // 2
    FX_START_PARTS(vfx_default_hit_player_bike_parts), // 3
    FX_END, // 4
};

FxPart vfx_default_hit_player_omega4_parts[] = {
    {FX_L3D_CUSTOM_SPARKS, &fxparam_player_craft_hit_grnd_atat_cockpit},
    {FX_LIST_END},
};

FxStep vfx_default_hit_player_omega4_steps[] = {
    FX_START_PARTS(vfx_default_hit_player_omega4_parts),
    FX_END,
};

FxEvent vfx_default_hit_player[] = {
    {"lvl_W_04_Omega4:02", 0, true, {steps: vfx_default_hit_player_omega4_steps}},
    {"all", 0, true, {steps: vfx_default_hit_player_steps}},
};

const FXPARAM_L3DCustomSparks fxparam_hit_player_world_bike = {
    pPrio: 0, pProtected: false, pAttached: true, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 20.0f, 1.0f}, lod: {{2000.0f, 2000.0f, 2000.0f}},
    inLocalCoords: 1, sizeOfPool: 64, preRoll: 0.1f, emitterLifeTime: 0.3f, minSparksPerBurst: 64, maxSparksPerBurst: 64,
    pauseAfterBurst: 10.0f, pauseMaxMultiplier: 20, releasePerSecMin: 300.0f, releasePerSecMax: 300.0f, emitRadiusMin: 0.1f,
    emitRadiusMax: 0.2f, emitHeightMin: 0.0f, emitHeightMax: 0.0f, emitAngleMin: 4.0f, emitAngleMax: 25.0f, emitSpeedMin: 3.0f,
    emitSpeedMax: 5.0f, lifetime: 0.02f, lifetimeMaxMultiplier: 15, gravity: 0.0f, length: 0.5f, lengthMaxMultiplier: 3,
    colors: {
        {{255, 244, 238, 200}, {222, 143, 18, 200}}, {{255, 183, 120, 200}, {255, 248, 118, 200}},
        {{255, 157, 128, 200}, {212, 237, 255, 200}},
    },
    fadeSpeedMin: 600.0f, fadeSpeedMax: 700.0f, glowColor1: {255, 142, 82, 200}, glowColor2: {255, 255, 255, 200}, glowIntensityMin: 180,
    glowIntensityMax: 200, glowSize: 1.5f, counterscaleDistance: 50.0f, counterScaleMinSize: 40, counterScaleMaxSize: 128,
    frontPointScale: 1.5f,
};

const FXPARAM_GenericSparks fxparam_hit_player_world_flt = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 6.0f, 0.0f), 10.0f, 1.0f}, lod: {{1000.0f, 1000.0f, 1000.0f}},
    sizeOfPool: 64, spreadAngle: 5.0f, duration: 0.1f, density: 100.0f, openAngle: 18.0f, lifeTime: 0.3f, speed: 35.0f, gravity: 0.0f,
    colorSpeedMin: 0.8f, colorSpeedMax: 4.0f, alphaSpeedMin: 0.0f, alphaSpeedMax: 0.0f, lengthMin: 0.5f, lengthMax: 2.0f, glowSize: 0.0f,
    glowTime: 0.5f, glowSizeSpeed: 0.0f, glowAlphaSpeed: 0.0f, colorPaletteIndex: -1, lineWidthMin: 0.0f, lineWidthMax: 42.5f,
    relativePointSize: 1.4f,
};

FxPart vfx_default_hit_player_world_ground_parts[] = {{FX_LIST_END}};

FxPart vfx_default_hit_player_world_bike_parts[] = {
    {FX_L3D_CUSTOM_SPARKS, &fxparam_hit_player_world_bike},
    {FX_LIST_END},
};

FxPart vfx_default_hit_player_world_flight_parts[] = {
    {FX_GENERIC_SPARKS, &fxparam_hit_player_world_flt},
    {FX_LIST_END},
};

FxStep vfx_default_hit_player_world_steps[] = {
    FX_GOTO_IF(FX_ON_BIKE, 3), // 0
    FX_START_PARTS_IF(FX_ON_GROUND, vfx_default_hit_player_world_ground_parts, vfx_default_hit_player_world_flight_parts), // 1
    FX_STOP, // 2
    FX_START_PARTS(vfx_default_hit_player_world_bike_parts), // 3
    FX_END, // 4
};

FxEvent vfx_default_hit_player_world[] = {{"all", 0, true, {steps: vfx_default_hit_player_world_steps}}};

const FXPARAM_FIRE_SMOKE fxparam_fs_player_death_atmos = {
    pPrio: 0, pProtected: true, pAttached: true, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 80.0f, 1.0f},
    sizeOfPool: 128, numParticlesMin: 1000, numParticlesMax: 1000, releasePerSecMin: 150.0f, releasePerSecMax: 150.0f, lightRadius: 4.0f,
    lightSetting: 0, emitRadiusMin: 0.0f, emitRadiusMax: 0.0f, emitAngleMin: 0.0f, emitAngleMax: 0.0f, emitOutwardOnly: 0,
    emitSpeedMin: 3.0f, emitSpeedMax: 3.0f, emitSizeMin: 5.0f, emitSizeMax: 5.0f, sizeSquishMin: 0.8f, sizeSquishMax: 1.2f, rotMinDPS: 12,
    rotMaxDPS: 20, fireAnimTimeScaleMin: 3.0f, fireAnimTimeScaleMax: 3.0f, fireSizeGrowMin: 0.0f, fireSizeGrowMax: 0.0f,
    fireTint: {{255, 230, 230, 255}, {230, 230, 230, 255}}, smokeAnimTimeScaleMin: 2.0f, smokeAnimTimeScaleMax: 2.0f,
    smokeSizeGrowMin: 0.4f, smokeSizeGrowMax: 0.8f, smokeSizeAscendMin: 0.0f, smokeSizeAscendMax: 0.0f,
    smokeTintS: {{120, 120, 120, 0}, {80, 80, 80, 0}}, smokeTintE: {{32, 32, 32, 0}, {0, 0, 0, 0}}, smokeTintSpeedMin: 6.0f,
    smokeTintSpeedMax: 6.0f, smokeAlphaMin: 128, smokeAlphaMax: 200, smokeAlphaFadeSpeedMin: 400.0f, smokeAlphaFadeSpeedMax: 400.0f,
    renderExploFirstFrame: 4.0f, renderExploTransitionFrame: 14.0f, renderExploLastFrame: 32.0f, renderSmokeTransitionScale: 0.7f,
};

const FXPARAM_FIRE_SMOKE fxparam_fs_player_death_space = {
    pPrio: 0, pProtected: true, pAttached: true, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 80.0f, 1.0f},
    sizeOfPool: 128, numParticlesMin: 1000, numParticlesMax: 0, releasePerSecMin: 150.0f, releasePerSecMax: 150.0f, lightRadius: 4.0f,
    lightSetting: 0, emitRadiusMin: 0.0f, emitRadiusMax: 0.0f, emitAngleMin: 0.0f, emitAngleMax: 0.0f, emitOutwardOnly: 0,
    emitSpeedMin: 3.0f, emitSpeedMax: 3.0f, emitSizeMin: 7.0f, emitSizeMax: 7.0f, sizeSquishMin: 0.8f, sizeSquishMax: 1.2f, rotMinDPS: 12,
    rotMaxDPS: 20, fireAnimTimeScaleMin: 1.5f, fireAnimTimeScaleMax: 1.5f, fireSizeGrowMin: 0.0f, fireSizeGrowMax: 0.0f,
    fireTint: {{255, 230, 230, 255}, {230, 230, 230, 255}}, smokeAnimTimeScaleMin: 0.0f, smokeAnimTimeScaleMax: 0.0f,
    smokeSizeGrowMin: 0.0f, smokeSizeGrowMax: 0.0f, smokeSizeAscendMin: 0.0f, smokeSizeAscendMax: 0.0f,
    smokeTintS: {{120, 120, 120, 0}, {80, 80, 80, 0}}, smokeTintE: {{32, 32, 32, 0}, {0, 0, 0, 0}}, smokeTintSpeedMin: 6.0f,
    smokeTintSpeedMax: 6.0f, smokeAlphaMin: 128, smokeAlphaMax: 200, smokeAlphaFadeSpeedMin: 400.0f, smokeAlphaFadeSpeedMax: 400.0f,
    renderExploFirstFrame: 4.0f, renderExploTransitionFrame: 14.0f, renderExploLastFrame: 32.0f, renderSmokeTransitionScale: 0.0f,
};

FxPart vfx_player_death_fire_smoke_atmosphere_parts[] = {
    {FX_FIRE_SMOKE, &fxparam_fs_player_death_atmos},
    {FX_LIST_END},
};

FxPart vfx_player_death_fire_smoke_space_parts[] = {
    {FX_FIRE_SMOKE, &fxparam_fs_player_death_space},
    {FX_LIST_END},
};

FxStep vfx_player_death_fire_smoke_steps[] = {
    FX_START_PARTS_IF(FX_IN_SPACE, vfx_player_death_fire_smoke_space_parts, vfx_player_death_fire_smoke_atmosphere_parts),
    FX_STOP,
    FX_END,
};

FxEvent vfx_player_death_fire_smoke[] = {{"all", 0, true, {steps: vfx_player_death_fire_smoke_steps}}};

const FXPARAM_FireBurst fxparam_star_destroyer_shield_generator_fire = {
    pPrio: 0, pProtected: true, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 25.0f, 0.0f), 30.0f, 2.0f}, lod: {{2500.0f, 4000.0f, 9000.0f}},
    sizeOfPool: 64, numParticlesMin: -1, numParticlesMax: 0, releasePerSecMin: 40.0f, releasePerSecMax: 52.0f, emitSpeedMin: 24.0f,
    emitSpeedMax: 36.0f, animTimeScaleMin: 0.6f, animTimeScaleMax: 1.0f, emitSizeMin: 12.0f, emitSizeMax: 18.0f, sizeGrowMin: 0.0f,
    sizeGrowMax: 0.0f, sizeSquishMin: 1.0f, sizeSquishMax: 1.0f, rotMinDPS: 12, rotMaxDPS: 20, emitRadiusMin: 0.0f, emitRadiusMax: 10.0f,
    emitAngleMin: 0.0f, emitAngleMax: 10.0f, emitOutwardOnly: 0, attached: 1, lightRadius: 50.0f, lightSetting: 0,
    emitterMoveDir: VEC3(0.0f, 0.0f, 0.0f), offsetVector: VEC3(0.0f, 0.0f, 0.0f), enableTint: 0, tint: {{0, 0, 0, 0}, {0, 0, 0, 0}},
};

const FXPARAM_EXPLO_AT_OBJ_CENTER fxparam_sd_array_explo_inst = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    atBSphereCenter: false, minCount: 0, maxCount: 0, minScatterRadiusScale: 0.0f, maxScatterRadiusScale: 0.0f, minDiameterScale: 200.0f,
    diameterRndAddScale: 0.0f, speedScale: 1.5f, speedScaleRndAdd: 0.0f, rotMinDPS: 2, rotMaxDPS: 10, startDelay: -0.4f,
    createLight: false, createDetail: false, createGlowSingle: false, createGlowEvery: false,
};

const FXPARAM_EXPLO_ARRAY fxparam_star_destroyer_top_shield_generator_explo = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, -10.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f},
    numExplosMin: 10, numExplosMax: 10, releasePerSecMin: 30.0f, releasePerSecMax: 30.0f, exploParam: &fxparam_sd_array_explo_inst,
    emitterMoveDir: VEC3(0.0f, 100.0f, 0.0f), emitterGravity: 0.0f, smoke: 0, smkDiameter: 5.0f, smkDiameterAdd: 2.0f, smkGrowth: 1.0f,
    smkAniSpd: 2.0f, smkAniSpdAdd: 0.0f, smkStartFrm: 2.0f, smkDelay: 0.0f, smkFadeOut: 80.0f,
    smkColors: {{27, 27, 27, 16}, {35, 35, 35, 178}},
};

FxPart vfx_sdtopshieldgen_xplo_parts[] = {
    {FX_FIRE_BURST, &fxparam_star_destroyer_shield_generator_fire},
    {FX_EXPLO_ARRAY, &fxparam_star_destroyer_top_shield_generator_explo},
    {FX_LIST_END},
};

FxBranch vfx_sdtopshieldgen_xplo_branches[] = {{0, FX_ALWAYS, vfx_sdtopshieldgen_xplo_parts}};
FxGroup vfx_sdtopshieldgen_xplo_group = {0, 1, vfx_sdtopshieldgen_xplo_branches};
FxEvent vfx_sdtopshieldgen_xplo[] = {{"all", 0, false, {group: &vfx_sdtopshieldgen_xplo_group}}};

const FXPARAM_EXPLO_CLUSTER fxparam_star_destroyer_bot_shield_generator_explo = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, -10.0f, 0.0f), pLocName: 0,
    useObjPos: false, useClsnP: false, useObjBSphere: true, usePropertyName: 0, minCount: 10, maxCount: 10, radius: 1.4f, radiusMinMul: 1,
    radiusMaxMul: 1, scatterShape: VEC3(1.0f, 1.0f, 1.0f), useUpperSphereHalfOnly: false, sizeRadRelative: true, size: 0.4f, sizeMinMul: 3,
    sizeMaxMul: 4, animSpeed: 20.0f, animSpeedMinMul: 2, animSpeedMaxMul: 5, rotate: 5.0f, rotateMinMul: 1, rotateMaxMul: 3,
    rndDelay: -3.0f, rndDelayMinMul: 1, rndDelayMaxMul: 1, firstAtCenter: true, firstExtraScale: 1.0f, firstFrameOffset: 3.0f,
    firstDisplace: VEC3(0.0f, 0.0f, 0.0f), createLight: true, createLightEvery: false, createDetail: false, createDetailEvery: false,
    createGlow: true, createGlowEvery: false, glowScale: 10.0f,
};

const FXPARAM_FIRE_SMOKE fxparam_star_destroyer_bot_shield_gen_fire = {
    pPrio: 0, pProtected: false, pAttached: true, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 25.0f, 1.0f},
    sizeOfPool: 80, numParticlesMin: 50, numParticlesMax: 350, releasePerSecMin: 150.0f, releasePerSecMax: 150.0f, lightRadius: 4.0f,
    lightSetting: 0, emitRadiusMin: 0.0f, emitRadiusMax: 0.0f, emitAngleMin: 0.0f, emitAngleMax: 0.0f, emitOutwardOnly: 0,
    emitSpeedMin: 3.0f, emitSpeedMax: 3.0f, emitSizeMin: 3.0f, emitSizeMax: 4.0f, sizeSquishMin: 0.8f, sizeSquishMax: 1.2f, rotMinDPS: 12,
    rotMaxDPS: 20, fireAnimTimeScaleMin: 3.0f, fireAnimTimeScaleMax: 3.0f, fireSizeGrowMin: 0.0f, fireSizeGrowMax: 0.0f,
    fireTint: {{255, 230, 230, 255}, {230, 230, 230, 255}}, smokeAnimTimeScaleMin: 2.0f, smokeAnimTimeScaleMax: 2.0f,
    smokeSizeGrowMin: 0.4f, smokeSizeGrowMax: 0.8f, smokeSizeAscendMin: 0.0f, smokeSizeAscendMax: 0.0f,
    smokeTintS: {{120, 120, 120, 0}, {80, 80, 80, 0}}, smokeTintE: {{32, 32, 32, 0}, {0, 0, 0, 0}}, smokeTintSpeedMin: 6.0f,
    smokeTintSpeedMax: 6.0f, smokeAlphaMin: 128, smokeAlphaMax: 200, smokeAlphaFadeSpeedMin: 200.0f, smokeAlphaFadeSpeedMax: 200.0f,
    renderExploFirstFrame: 4.0f, renderExploTransitionFrame: 14.0f, renderExploLastFrame: 32.0f, renderSmokeTransitionScale: 0.7f,
};

const FXPARAM_FinalDebris fxparam_star_destroyer_bot_shield_gen_debris = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, -10.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 70.0f, 1.0f},
    sizeOfPool: 32, preRollSec: 0.0f, shapeDebris: false, numToEmitMin: 32, numToEmitMax: 32, releasePerSecMin: 0.0f,
    releasePerSecMax: 0.0f, emitRadiusMin: 10.0f, emitRadiusMax: 40.0f, emitHeightMin: 0.0f, emitHeightMax: 10.0f, emitOutwardOnly: true,
    particleVolumeInM3: 0.01f, sizeUpscaleMax: 1.0f, minOf1perVolume: true, subMatrixName: 0, size: 1.0f, sizeMinMul: 1, sizeMaxMul: 10,
    emitAngleMin: 90.0f, emitAngleMax: 160.0f, parentObjSpeedScale: 0.8f, speed: 40.0f, speedMinMul: 3, speedMaxMul: 5, lifeTimeMin: 5.0f,
    lifeTimeMax: 5.0f, spinBySpeedScale: 0.0f, spinDegPerSecMin: 200.0f, spinDegPerSecMax: 600.0f, gravity: 140.0f, verticalBoost: 0.0f,
    verticalBoostMinMul: 1, verticalBoostMaxMul: 1, speedDecayAfterTime: 0.1f, speedDecayUpToTime: 2.0f,
    speedDecayMinSpeedThreshold: 100.0f, speedDecayPerSecond: 550.0f, speedDecayGravAfterTime: 0.1f, speedDecayGravUpToTime: 4.0f,
    speedDecayGravMinSpeedThreshold: 100.0f, speedDecayGravPerSecond: 500.0f, fadeOutWhenLifeBelow: 0.5f,
    lightEmitterCollectRadius: 200.0f, Odds_MtlLrgRound: 15, Odds_MtlLrgTwist: 10, Odds_MtlSmlRound: 0, Odds_MtlSmlTwist: 0,
    Odds_StnSmlRound: 0, Odds_StnMedRound: 0, Odds_StnLrgRound: 0, collWith3do: false, bounceEvery: 0, minBounces: 1, maxBounces: 1,
    dieAfterBounce: true, bounceFrictionScale: 0.2f, bounceSpinDecay: 0.9f, triggerDefaultEvent: false, hitEventName: 0,
    createMarks: false, markType: 0, markScale: 1.0f, markColorA: {49, 49, 49, 47}, markColorB: {40, 40, 40, 83}, markDuration: 20.0f,
    enableTint: false, useHMapColorAtEmitPos: false, baseColor: {255, 255, 255, 255}, col_HUE_percentage: 0.01f,
    col_SAT_percentageMin: 0.1f, col_SAT_percentageMax: 0.1f, col_BRI_percentageMin: 0.05f, col_BRI_percentageMax: 0.05f,
    fireSmokeTrailPercentage: 25, fireSmokeParam: &fxparam_star_destroyer_bot_shield_gen_fire, fireTrailPercentage: 0, fireTrailParam: 0,
    smokeTrailPercentage: 0, smokeTrailParam: 0,
};

FxPart vfx_sdbotshieldgen_xplo_parts[] = {
    {FX_FINAL_DEBRIS, &fxparam_star_destroyer_bot_shield_gen_debris},
    {FX_EXPLO_CLUSTER, &fxparam_star_destroyer_bot_shield_generator_explo},
    {FX_EXPLO_LIGHT, &fxg_light_medium_flt},
    {FX_LIST_END},
};

FxBranch vfx_sdbotshieldgen_xplo_branches[] = {{0, FX_ALWAYS, vfx_sdbotshieldgen_xplo_parts}};
FxGroup vfx_sdbotshieldgen_xplo_group = {0, 1, vfx_sdbotshieldgen_xplo_branches};
FxEvent vfx_sdbotshieldgen_xplo[] = {{"all", 0, false, {group: &vfx_sdbotshieldgen_xplo_group}}};

const FXPARAM_GenericSparks fxparam_character_hit_sparks_gnd = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 1.5f, 0.0f), 2.0f, 1.0f}, lod: {{8.0f, 16.0f, 50.0f}},
    sizeOfPool: 64, spreadAngle: 0.0f, duration: 0.2f, density: 1.0f, openAngle: 5.0f, lifeTime: 0.5f, speed: 1.5f, gravity: -4.0f,
    colorSpeedMin: 0.8f, colorSpeedMax: 4.0f, alphaSpeedMin: 500.0f, alphaSpeedMax: 800.0f, lengthMin: 5.0f, lengthMax: 10.0f,
    glowSize: 0.5f, glowTime: 0.4f, glowSizeSpeed: 60.0f, glowAlphaSpeed: 400.0f, colorPaletteIndex: 4, lineWidthMin: 2.0f,
    lineWidthMax: 6.0f, relativePointSize: 1.2f,
};

const FXPARAM_Smoke fxparam_character_hit_smoke_gnd = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.2f, 1.0f}, lod: {{5.0f, 10.0f, 20.0f}},
    startsAtHit: true, isUpright: 1, blend: false, additiveBlend: 0, sizeOfPool: 32, numParticles: 6, preRollSec: 0.1f, emitRadiusMin: 0.01f,
    emitRadiusMax: 0.05f, emitAngleMin: 0.8f, emitAngleMax: 4.0f, releasePerSec: 100.0f, releasePerSecVariation: 0.0f,
    releaseDecrease: 0.0f, releaseDecreaseVariation: 0.0f, lifeTime: 0.0f, lifeTimeVariation: 0.0f, size: 0.1f, sizeVariation: 0.0f,
    sizeScale: 1.0f, sizeScaleGrow: 0.0f, endSize: 0.1f, endSizeVariation: 0.0f, sizeSquish: 0.8f, unk_9c: 1.2f, speed: 0.1f, speedVariation: 0.0f,
    riseMin: 0.0f, riseMax: 0.0f, frameSpeed: 40.0f, frameSpeedVariation: 0.2f, rotMinDPS: 12, rotMaxDPS: 20, alphaDecrease: 100.0f, stopsLoopingEarly: 1,
    colors: {{255, 255, 255, 230}, {255, 255, 255, 200}}, withHeat: 0, useOffset: false, attachOffset: VEC3(0.0f, 0.0f, 0.0f),
    attachPartName: 0, attachToObject: false, stopsWithoutOwner: 0,
};

FxPart vfx_character_hit_parts[] = {
    {FX_GENERIC_SPARKS, &fxparam_character_hit_sparks_gnd},
    {FX_SMOKE, &fxparam_character_hit_smoke_gnd},
    {FX_LIST_END},
};

FxBranch vfx_character_hit_branches[] = {{0, FX_ALWAYS, vfx_character_hit_parts}};
FxGroup vfx_character_hit_group = {0, 1, vfx_character_hit_branches};
FxEvent vfx_character_hit[] = {{"all", 0, false, {group: &vfx_character_hit_group}}};

const FXPARAM_EXPLO_CLUSTER fxparam_mouse_explo = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    useObjPos: true, useClsnP: false, useObjBSphere: true, usePropertyName: 0, minCount: 3, maxCount: 3, radius: 0.7f, radiusMinMul: 1,
    radiusMaxMul: 1, scatterShape: VEC3(1.0f, 1.0f, 1.0f), useUpperSphereHalfOnly: true, sizeRadRelative: false, size: 0.4f, sizeMinMul: 2,
    sizeMaxMul: 3, animSpeed: 8.75f, animSpeedMinMul: 4, animSpeedMaxMul: 6, rotate: 3.0f, rotateMinMul: 1, rotateMaxMul: 3,
    rndDelay: -3.0f, rndDelayMinMul: 1, rndDelayMaxMul: 1, firstAtCenter: true, firstExtraScale: 1.5f, firstFrameOffset: 3.0f,
    firstDisplace: VEC3(0.0f, 0.0f, 0.0f), createLight: true, createLightEvery: false, createDetail: false, createDetailEvery: false,
    createGlow: true, createGlowEvery: false, glowScale: 5.0f,
};

const FXPARAM_SmokeMaverick fxparam_mouse_smoke = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    startsAtHit: false, diameter: 1.0f, diameterAdd: 0.0f, growth: 0.4f, aniSpd: 8.0f, aniSpdAdd: 0.0f, startFrm: 0.0f, delay: 0.0f,
    fadeOut: 80.0f, colors: {{137, 137, 137, 194}, {134, 134, 134, 165}}, parentObjSpeedScale: 0.0f, velocity: VEC3(0.0f, 0.3f, 0.0f),
    unk_58: VEC3(0.0f, 0.0f, 0.0f),
};

FxPart vfx_mouse_bot_xplo_parts[] = {
    {FX_SMOKE_MAVERICK, &fxparam_mouse_smoke},
    {FX_EXPLO_CLUSTER, &fxparam_mouse_explo},
    {FX_LIST_END},
};

FxBranch vfx_mouse_bot_xplo_branches[] = {{0, FX_ALWAYS, vfx_mouse_bot_xplo_parts}};
FxGroup vfx_mouse_bot_xplo_group = {0, 1, vfx_mouse_bot_xplo_branches};
FxEvent vfx_mouse_bot_xplo[] = {{"all", 0, false, {group: &vfx_mouse_bot_xplo_group}}};

const FXPARAM_L3DCustomSparks fxparam_dagobah_spider_hit = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 2.0f, 1.0f}, lod: {{50.0f, 100.0f, 200.0f}},
    inLocalCoords: 0, sizeOfPool: 16, preRoll: 0.1f, emitterLifeTime: 0.1f, minSparksPerBurst: 16, maxSparksPerBurst: 16,
    pauseAfterBurst: 10.0f, pauseMaxMultiplier: 20, releasePerSecMin: 60.0f, releasePerSecMax: 80.0f, emitRadiusMin: 0.1f,
    emitRadiusMax: 0.1f, emitHeightMin: 0.0f, emitHeightMax: 0.0f, emitAngleMin: 4.0f, emitAngleMax: 20.0f, emitSpeedMin: 0.5f,
    emitSpeedMax: 0.6f, lifetime: 0.5f, lifetimeMaxMultiplier: 1, gravity: 4.0f, length: 0.05f, lengthMaxMultiplier: 1,
    colors: {{{13, 53, 4, 199}, {38, 109, 30, 200}}, {{16, 135, 50, 200}, {0, 52, 6, 200}}, {{2, 87, 2, 200}, {4, 10, 6, 200}}},
    fadeSpeedMin: 80.0f, fadeSpeedMax: 140.0f, glowColor1: {255, 142, 82, 200}, glowColor2: {255, 255, 255, 200}, glowIntensityMin: 0,
    glowIntensityMax: 0, glowSize: 0.0f, counterscaleDistance: 2.0f, counterScaleMinSize: 64, counterScaleMaxSize: 128,
    frontPointScale: 1.0f,
};

FxPart vfx_dagobah_spider_hit_dagobah_parts[] = {
    {FX_L3D_CUSTOM_SPARKS, &fxparam_dagobah_spider_hit},
    {FX_LIST_END},
};

FxBranch vfx_dagobah_spider_hit_dagobah_branches[] = {{0, FX_ALWAYS, vfx_dagobah_spider_hit_dagobah_parts}};
FxGroup vfx_dagobah_spider_hit_dagobah_group = {0, 1, vfx_dagobah_spider_hit_dagobah_branches};
FxEvent vfx_dagobah_spider_hit[] = {{"lvl_B_04_Dagobah", 0, false, {group: &vfx_dagobah_spider_hit_dagobah_group}}};

const FXPARAM_Smoke fxparam_l3d_vfx_smoke_preset1_flt = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 68.0f, 0.0f), 70.0f, 1.0f}, lod: {{4200.0f, 6300.0f, 8250.0f}},
    startsAtHit: false, isUpright: 0, blend: true, additiveBlend: 0, sizeOfPool: 128, numParticles: -1, preRollSec: 0.0f, emitRadiusMin: 0.8f,
    emitRadiusMax: 0.5f, emitAngleMin: 0.8f, emitAngleMax: 7.0f, releasePerSec: 15.0f, releasePerSecVariation: 0.3f, releaseDecrease: 0.0f,
    releaseDecreaseVariation: 0.0f, lifeTime: 1.0f, lifeTimeVariation: 0.2f, size: 1.0f, sizeVariation: 0.5f, sizeScale: 1.0f, sizeScaleGrow: 0.0f,
    endSize: 3.0f, endSizeVariation: 0.3f, sizeSquish: 0.8f, unk_9c: 1.2f, speed: 11.0f, speedVariation: 0.5f, riseMin: 0.0f, riseMax: 0.0f, frameSpeed: 3.0f,
    frameSpeedVariation: 0.66f, rotMinDPS: 12, rotMaxDPS: 20, alphaDecrease: 30.0f, stopsLoopingEarly: 0, colors: {{0, 0, 0, 230}, {48, 48, 48, 200}}, withHeat: 1,
    useOffset: false, attachOffset: VEC3(0.0f, 0.0f, 0.0f), attachPartName: 0, attachToObject: false, stopsWithoutOwner: 0,
};

const FXPARAM_Smoke fxparam_l3d_vfx_smoke_preset1_gnd = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 2.8f, 0.0f), 3.0f, 1.0f}, lod: {{180.0f, 300.0f, 300.0f}},
    startsAtHit: false, isUpright: 0, blend: true, additiveBlend: 0, sizeOfPool: 64, numParticles: -1, preRollSec: 0.0f, emitRadiusMin: 0.05f,
    emitRadiusMax: 0.2f, emitAngleMin: 0.8f, emitAngleMax: 7.0f, releasePerSec: 15.0f, releasePerSecVariation: 0.3f, releaseDecrease: 0.0f,
    releaseDecreaseVariation: 0.0f, lifeTime: 0.0f, lifeTimeVariation: 0.2f, size: 0.3f, sizeVariation: 0.5f, sizeScale: 1.0f, sizeScaleGrow: 0.0f,
    endSize: 0.5f, endSizeVariation: 0.2f, sizeSquish: 0.8f, unk_9c: 1.2f, speed: 1.0f, speedVariation: 0.25f, riseMin: 0.0f, riseMax: 0.0f, frameSpeed: 6.0f,
    frameSpeedVariation: 0.33f, rotMinDPS: 12, rotMaxDPS: 20, alphaDecrease: 30.0f, stopsLoopingEarly: 1, colors: {{0, 0, 0, 230}, {48, 48, 48, 200}}, withHeat: 0,
    useOffset: false, attachOffset: VEC3(0.0f, 0.0f, 0.0f), attachPartName: 0, attachToObject: false, stopsWithoutOwner: 0,
};

const FXPARAM_Smoke fxparam_l3d_vfx_smoke_preset2_flt = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 50.0f, 0.0f), 100.0f, 1.0f}, lod: {{4200.0f, 6300.0f, 8250.0f}},
    startsAtHit: false, isUpright: 0, blend: true, additiveBlend: 0, sizeOfPool: 64, numParticles: -1, preRollSec: 0.0f, emitRadiusMin: 0.8f,
    emitRadiusMax: 0.5f, emitAngleMin: 0.8f, emitAngleMax: 4.0f, releasePerSec: 3.0f, releasePerSecVariation: 0.3f, releaseDecrease: 0.0f,
    releaseDecreaseVariation: 0.0f, lifeTime: 1.0f, lifeTimeVariation: 0.2f, size: 15.0f, sizeVariation: 0.1f, sizeScale: 0.01f, sizeScaleGrow: 8.0f,
    endSize: 20.0f, endSizeVariation: 0.3f, sizeSquish: 0.8f, unk_9c: 1.2f, speed: 11.0f, speedVariation: 0.2f, riseMin: 0.0f, riseMax: 0.0f, frameSpeed: 3.0f,
    frameSpeedVariation: 0.66f, rotMinDPS: 12, rotMaxDPS: 20, alphaDecrease: 30.0f, stopsLoopingEarly: 0, colors: {{0, 0, 0, 255}, {64, 64, 64, 255}}, withHeat: 1,
    useOffset: false, attachOffset: VEC3(0.0f, 0.0f, 0.0f), attachPartName: 0, attachToObject: false, stopsWithoutOwner: 0,
};

const FXPARAM_Smoke fxparam_l3d_vfx_smoke_preset2_gnd = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 68.0f, 0.0f), 70.0f, 1.0f}, lod: {{4200.0f, 6300.0f, 8250.0f}},
    startsAtHit: false, isUpright: 0, blend: true, additiveBlend: 0, sizeOfPool: 64, numParticles: -1, preRollSec: 0.0f, emitRadiusMin: 0.05f,
    emitRadiusMax: 0.2f, emitAngleMin: 0.8f, emitAngleMax: 7.0f, releasePerSec: 15.0f, releasePerSecVariation: 0.3f, releaseDecrease: 0.0f,
    releaseDecreaseVariation: 0.0f, lifeTime: 0.5f, lifeTimeVariation: 0.2f, size: 0.3f, sizeVariation: 0.5f, sizeScale: 1.0f, sizeScaleGrow: 0.0f,
    endSize: 0.9f, endSizeVariation: 0.2f, sizeSquish: 0.8f, unk_9c: 1.2f, speed: 1.0f, speedVariation: 0.25f, riseMin: 0.0f, riseMax: 0.0f, frameSpeed: 6.0f,
    frameSpeedVariation: 0.33f, rotMinDPS: 12, rotMaxDPS: 20, alphaDecrease: 30.0f, stopsLoopingEarly: 1, colors: {{0, 0, 0, 230}, {48, 48, 48, 200}}, withHeat: 0,
    useOffset: false, attachOffset: VEC3(0.0f, 0.0f, 0.0f), attachPartName: 0, attachToObject: false, stopsWithoutOwner: 0,
};

const FXPARAM_Smoke fxparam_l3d_vfx_steam_preset1_gnd = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 2.2f, 0.0f), 3.0f, 1.0f}, lod: {{50.0f, 140.0f, 250.0f}},
    startsAtHit: false, isUpright: 0, blend: false, additiveBlend: 1, sizeOfPool: 64, numParticles: -1, preRollSec: 0.0f, emitRadiusMin: 0.0f,
    emitRadiusMax: 0.05f, emitAngleMin: 0.8f, emitAngleMax: 5.0f, releasePerSec: 175.0f, releasePerSecVariation: 0.1f,
    releaseDecrease: 0.0f, releaseDecreaseVariation: 0.0f, lifeTime: 0.0f, lifeTimeVariation: 0.0f, size: 0.15f, sizeVariation: 0.05f,
    sizeScale: 1.0f, sizeScaleGrow: 0.0f, endSize: 2.0f, endSizeVariation: 0.4f, sizeSquish: 0.8f, unk_9c: 1.2f, speed: 9.0f, speedVariation: 0.11f,
    riseMin: 0.5f, riseMax: 1.5f, frameSpeed: 55.0f, frameSpeedVariation: 0.3f, rotMinDPS: 90, rotMaxDPS: 180, alphaDecrease: 80.0f, stopsLoopingEarly: 1,
    colors: {{230, 230, 230, 60}, {248, 248, 248, 120}}, withHeat: 0, useOffset: false, attachOffset: VEC3(0.0f, 0.0f, 0.0f),
    attachPartName: 0, attachToObject: false, stopsWithoutOwner: 0,
};

const FXPARAM_FireBurst fxparam_l3d_vfx_fire_preset1_flt = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 100.0f, 0.0f), 200.0f, 1.0f}, lod: {{4200.0f, 6300.0f, 8250.0f}},
    sizeOfPool: 256, numParticlesMin: -1, numParticlesMax: 0, releasePerSecMin: 40.0f, releasePerSecMax: 52.0f, emitSpeedMin: 24.0f,
    emitSpeedMax: 36.0f, animTimeScaleMin: 0.0974359f, animTimeScaleMax: 0.13846155f, emitSizeMin: 24.0f, emitSizeMax: 26.0f,
    sizeGrowMin: 0.0f, sizeGrowMax: 0.0f, sizeSquishMin: 1.0f, sizeSquishMax: 1.0f, rotMinDPS: 12, rotMaxDPS: 20, emitRadiusMin: 1.0f,
    emitRadiusMax: 1.0f, emitAngleMin: 0.0f, emitAngleMax: 15.0f, emitOutwardOnly: 1, attached: 0, lightRadius: 6.0f, lightSetting: 0,
    emitterMoveDir: VEC3(0.0f, 0.0f, 0.0f), offsetVector: VEC3(0.0f, 0.0f, 0.0f), enableTint: 0, tint: {{0, 0, 0, 0}, {0, 0, 0, 0}},
};

const FXPARAM_FireBurst fxparam_l3d_vfx_fire_preset1_gnd = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.65f, 0.0f), 0.85f, 1.0f}, lod: {{80.0f, 150.0f, 200.0f}},
    sizeOfPool: 32, numParticlesMin: -1, numParticlesMax: 0, releasePerSecMin: 8.0f, releasePerSecMax: 12.0f, emitSpeedMin: 0.5f,
    emitSpeedMax: 1.5f, animTimeScaleMin: 1.0f, animTimeScaleMax: 1.0769231f, emitSizeMin: 0.5f, emitSizeMax: 1.0f, sizeGrowMin: 0.0f,
    sizeGrowMax: 0.0f, sizeSquishMin: 1.0f, sizeSquishMax: 1.0f, rotMinDPS: 12, rotMaxDPS: 20, emitRadiusMin: 0.05f, emitRadiusMax: 0.1f,
    emitAngleMin: 0.0f, emitAngleMax: 5.0f, emitOutwardOnly: 1, attached: 0, lightRadius: 1.0f, lightSetting: 0,
    emitterMoveDir: VEC3(0.0f, 0.0f, 0.0f), offsetVector: VEC3(0.0f, 0.0f, 0.0f), enableTint: 0, tint: {{0, 0, 0, 0}, {0, 0, 0, 0}},
};

const FXPARAM_FireBurst fxparam_l3d_vfx_fire_preset2_gnd = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.65f, 0.0f), 0.7f, 1.0f}, lod: {{80.0f, 150.0f, 200.0f}},
    sizeOfPool: 96, numParticlesMin: -1, numParticlesMax: 0, releasePerSecMin: 32.0f, releasePerSecMax: 43.0f, emitSpeedMin: 0.2f,
    emitSpeedMax: 0.8f, animTimeScaleMin: 0.51282054f, animTimeScaleMax: 0.7692308f, emitSizeMin: 0.05f, emitSizeMax: 0.2f,
    sizeGrowMin: 0.0f, sizeGrowMax: 0.2f, sizeSquishMin: 0.8f, sizeSquishMax: 1.2f, rotMinDPS: 12, rotMaxDPS: 20, emitRadiusMin: 0.01f,
    emitRadiusMax: 0.05f, emitAngleMin: 0.0f, emitAngleMax: 3.0f, emitOutwardOnly: 1, attached: 0, lightRadius: 1.0f, lightSetting: 0,
    emitterMoveDir: VEC3(0.0f, 0.0f, 0.0f), offsetVector: VEC3(0.0f, 0.0f, 0.0f), enableTint: 0, tint: {{0, 0, 0, 0}, {0, 0, 0, 0}},
};

const FXPARAM_FIRE_SMOKE fxparam_l3d_vfx_fire_smoke_preset1 = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 13.0f, 0.0f), 15.0f, 1.0f},
    sizeOfPool: 128, numParticlesMin: -1, numParticlesMax: 0, releasePerSecMin: 80.0f, releasePerSecMax: 80.0f, lightRadius: 6.0f,
    lightSetting: 0, emitRadiusMin: 0.2f, emitRadiusMax: 1.0f, emitAngleMin: 0.0f, emitAngleMax: 10.0f, emitOutwardOnly: 0,
    emitSpeedMin: 5.0f, emitSpeedMax: 11.0f, emitSizeMin: 2.0f, emitSizeMax: 3.5f, sizeSquishMin: 0.8f, sizeSquishMax: 1.2f, rotMinDPS: 12,
    rotMaxDPS: 20, fireAnimTimeScaleMin: 0.8f, fireAnimTimeScaleMax: 0.9f, fireSizeGrowMin: 0.5f, fireSizeGrowMax: 0.8f,
    fireTint: {{255, 230, 230, 255}, {230, 230, 230, 255}}, smokeAnimTimeScaleMin: 0.6f, smokeAnimTimeScaleMax: 0.8f,
    smokeSizeGrowMin: 2.0f, smokeSizeGrowMax: 4.0f, smokeSizeAscendMin: 1.0f, smokeSizeAscendMax: 2.0f,
    smokeTintS: {{120, 120, 120, 0}, {80, 80, 80, 0}}, smokeTintE: {{32, 32, 32, 0}, {0, 0, 0, 0}}, smokeTintSpeedMin: 6.0f,
    smokeTintSpeedMax: 6.0f, smokeAlphaMin: 128, smokeAlphaMax: 200, smokeAlphaFadeSpeedMin: 40.0f, smokeAlphaFadeSpeedMax: 90.0f,
    renderExploFirstFrame: 4.0f, renderExploTransitionFrame: 22.0f, renderExploLastFrame: 32.0f, renderSmokeTransitionScale: 0.7f,
};

const FXPARAM_FIRE_SMOKE fxparam_l3d_vfx_fire_smoke_preset2 = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 6.5f, 0.0f), 7.0f, 1.0f},
    sizeOfPool: 128, numParticlesMin: -1, numParticlesMax: 0, releasePerSecMin: 80.0f, releasePerSecMax: 80.0f, lightRadius: 6.0f,
    lightSetting: 0, emitRadiusMin: 0.2f, emitRadiusMax: 0.6f, emitAngleMin: 0.0f, emitAngleMax: 7.0f, emitOutwardOnly: 0,
    emitSpeedMin: 4.0f, emitSpeedMax: 7.0f, emitSizeMin: 1.0f, emitSizeMax: 2.2f, sizeSquishMin: 0.8f, sizeSquishMax: 1.2f, rotMinDPS: 12,
    rotMaxDPS: 20, fireAnimTimeScaleMin: 0.9f, fireAnimTimeScaleMax: 1.2f, fireSizeGrowMin: 0.3f, fireSizeGrowMax: 0.5f,
    fireTint: {{255, 230, 230, 255}, {230, 230, 230, 255}}, smokeAnimTimeScaleMin: 0.8f, smokeAnimTimeScaleMax: 1.0f,
    smokeSizeGrowMin: 1.2f, smokeSizeGrowMax: 2.3f, smokeSizeAscendMin: 1.0f, smokeSizeAscendMax: 2.0f,
    smokeTintS: {{120, 120, 120, 0}, {80, 80, 80, 0}}, smokeTintE: {{32, 32, 32, 0}, {0, 0, 0, 0}}, smokeTintSpeedMin: 6.0f,
    smokeTintSpeedMax: 6.0f, smokeAlphaMin: 128, smokeAlphaMax: 200, smokeAlphaFadeSpeedMin: 40.0f, smokeAlphaFadeSpeedMax: 90.0f,
    renderExploFirstFrame: 4.0f, renderExploTransitionFrame: 14.0f, renderExploLastFrame: 32.0f, renderSmokeTransitionScale: 0.7f,
};

const FXPARAM_FIRE_SMOKE fxparam_l3d_vfx_fire_smoke_preset3 = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 5.0f, 0.0f), 5.5f, 1.0f},
    sizeOfPool: 128, numParticlesMin: -1, numParticlesMax: 0, releasePerSecMin: 80.0f, releasePerSecMax: 80.0f, lightRadius: 6.0f,
    lightSetting: 0, emitRadiusMin: 0.2f, emitRadiusMax: 0.6f, emitAngleMin: 0.0f, emitAngleMax: 4.0f, emitOutwardOnly: 0,
    emitSpeedMin: 1.0f, emitSpeedMax: 2.8f, emitSizeMin: 0.9f, emitSizeMax: 1.4f, sizeSquishMin: 0.8f, sizeSquishMax: 1.2f, rotMinDPS: 12,
    rotMaxDPS: 20, fireAnimTimeScaleMin: 0.7f, fireAnimTimeScaleMax: 0.8f, fireSizeGrowMin: 0.3f, fireSizeGrowMax: 0.4f,
    fireTint: {{255, 230, 230, 255}, {230, 230, 230, 255}}, smokeAnimTimeScaleMin: 0.6f, smokeAnimTimeScaleMax: 0.75f,
    smokeSizeGrowMin: 0.9f, smokeSizeGrowMax: 1.1f, smokeSizeAscendMin: 1.3f, smokeSizeAscendMax: 3.0f,
    smokeTintS: {{120, 120, 120, 0}, {80, 80, 80, 0}}, smokeTintE: {{32, 32, 32, 0}, {0, 0, 0, 0}}, smokeTintSpeedMin: 6.0f,
    smokeTintSpeedMax: 6.0f, smokeAlphaMin: 128, smokeAlphaMax: 200, smokeAlphaFadeSpeedMin: 30.0f, smokeAlphaFadeSpeedMax: 60.0f,
    renderExploFirstFrame: 4.0f, renderExploTransitionFrame: 22.0f, renderExploLastFrame: 32.0f, renderSmokeTransitionScale: 0.5f,
};

const FXPARAM_L3DCustomSparks fxparam_l3d_vfx_sparks_preset1_gnd = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f}, lod: {{50.0f, 100.0f, 200.0f}},
    inLocalCoords: 0, sizeOfPool: 96, preRoll: 0.1f, emitterLifeTime: -1.0f, minSparksPerBurst: 40, maxSparksPerBurst: 80,
    pauseAfterBurst: 0.1f, pauseMaxMultiplier: 20, releasePerSecMin: 60.0f, releasePerSecMax: 80.0f, emitRadiusMin: 0.0f,
    emitRadiusMax: 0.1f, emitHeightMin: 0.0f, emitHeightMax: 0.0f, emitAngleMin: 4.0f, emitAngleMax: 20.0f, emitSpeedMin: 0.5f,
    emitSpeedMax: 1.4f, lifetime: 0.1f, lifetimeMaxMultiplier: 20, gravity: 4.0f, length: 0.04f, lengthMaxMultiplier: 10,
    colors: {
        {{255, 244, 238, 200}, {222, 143, 18, 200}}, {{255, 183, 120, 200}, {255, 248, 118, 200}},
        {{255, 157, 128, 200}, {212, 237, 255, 200}},
    },
    fadeSpeedMin: 80.0f, fadeSpeedMax: 140.0f, glowColor1: {255, 142, 82, 200}, glowColor2: {255, 255, 255, 200}, glowIntensityMin: 60,
    glowIntensityMax: 200, glowSize: 0.4f, counterscaleDistance: 50.0f, counterScaleMinSize: 16, counterScaleMaxSize: 64,
    frontPointScale: 1.5f,
};

const FXPARAM_L3DCustomExplo fxparam_l3d_vfx_explo_preset1_gnd = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    size: 1.0f, sizeMinMul: 1, sizeMaxMul: 1, animSpeed: 39.0f, animSpeedMinMul: 1, animSpeedMaxMul: 1, spinSpeed: 1.0f,
    spinSpeedMinMul: 12, spinSpeedMaxMul: 20, numExplosMin: 1, numExplosMax: 1, scatterDistance: 0.0f, scatterDistMinMul: 0,
    scatterDistMaxMul: 0, scatter3d: false, glowScaleFactor: 3.0f, createLight: true, createDetail: true,
};

const FXPARAM_EXPLO_CLUSTER fxparam_grenade_explosion = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.2f, 0.0f), pLocName: 0,
    useObjPos: false, useClsnP: false, useObjBSphere: false, usePropertyName: 0, minCount: 14, maxCount: 16, radius: 0.3f, radiusMinMul: 6,
    radiusMaxMul: 12, scatterShape: VEC3(1.0f, 0.05f, 1.0f), useUpperSphereHalfOnly: true, sizeRadRelative: false, size: 0.04f,
    sizeMinMul: 40, sizeMaxMul: 50, animSpeed: 1.0f, animSpeedMinMul: 50, animSpeedMaxMul: 70, rotate: 5.0f, rotateMinMul: 1,
    rotateMaxMul: 3, rndDelay: 0.0f, rndDelayMinMul: 1, rndDelayMaxMul: 1, firstAtCenter: true, firstExtraScale: 2.5f,
    firstFrameOffset: 0.0f, firstDisplace: VEC3(0.0f, 0.0f, 0.0f), createLight: true, createLightEvery: false, createDetail: false,
    createDetailEvery: false, createGlow: true, createGlowEvery: false, glowScale: 1.5f,
};

const FXPARAM_EXPLO_AT_OBJ_CENTER fxparam_grenade_array_xplo_inst = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    atBSphereCenter: true, minCount: 0, maxCount: 0, minScatterRadiusScale: 1.0f, maxScatterRadiusScale: 1.0f, minDiameterScale: 3.0f,
    diameterRndAddScale: 2.5f, speedScale: 1.0f, speedScaleRndAdd: 0.6f, rotMinDPS: 12, rotMaxDPS: 20, startDelay: 0.0f, createLight: true,
    createDetail: false, createGlowSingle: false, createGlowEvery: false,
};

const FXPARAM_EXPLO_ARRAY fxparam_grenade_array_xplo = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 3.0f, 1.0f},
    numExplosMin: 12, numExplosMax: 12, releasePerSecMin: 30.0f, releasePerSecMax: 30.0f, exploParam: &fxparam_grenade_array_xplo_inst,
    emitterMoveDir: VEC3(0.0f, 10.0f, 0.0f), emitterGravity: 0.0f, smoke: 0, smkDiameter: 0.5f, smkDiameterAdd: 1.0f, smkGrowth: 0.6f,
    smkAniSpd: 8.0f, smkAniSpdAdd: 2.0f, smkStartFrm: 2.0f, smkDelay: 0.0f, smkFadeOut: 80.0f,
    smkColors: {{25, 25, 30, 93}, {29, 29, 29, 106}},
};

const FXPARAM_ScorchMark fxparam_grenade_scorch_mark = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    type: 0, stMode: false, gndScaleXmin: 3.0f, gndScaleXmax: 3.0f, gndScaleZmin: 3.0f, gndScaleZmax: 3.0f, gndRaiseY: 0.1f,
    gndMinAlpha: 110, gndMaxAlpha: 110, gndColor: {0, 0, 0, 255}, gndLifeTime: 30.0f, fltScaleXmin: 1.0f, fltScaleXmax: 1.0f,
    fltScaleZmin: 1.0f, fltScaleZmax: 1.0f, fltRaiseY: 0.5f, fltMinAlpha: 100, fltMaxAlpha: 100, fltColor: {0, 0, 0, 255},
    fltLifeTime: 20.0f, maxRndRotate: 180.0f,
};

const FXPARAM_SmokeMaverick fxparam_grenade_smoke_maverick = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    startsAtHit: false, diameter: 0.1f, diameterAdd: 0.0f, growth: 1.0f, aniSpd: 3.0f, aniSpdAdd: 0.0f, startFrm: 0.0f, delay: 0.0f,
    fadeOut: 50.0f, colors: {{0, 0, 0, 25}, {0, 0, 0, 150}}, parentObjSpeedScale: 1.0f, velocity: VEC3(0.0f, 0.5f, 0.0f),
    unk_58: VEC3(0.0f, 0.0f, 0.0f),
};

FxPart vfx_grenade_explo_parts[] = {
    {FX_EXPLO_CLUSTER, &fxparam_grenade_explosion},
    {FX_EXPLO_ARRAY, &fxparam_grenade_array_xplo},
    {FX_SMOKE_MAVERICK, &fxparam_grenade_smoke_maverick},
    {FX_SCORCH_MARK, &fxparam_grenade_scorch_mark},
    {FX_LIST_END},
};

FxBranch vfx_grenade_explo_branches[] = {{0, FX_ALWAYS, vfx_grenade_explo_parts}};
FxGroup vfx_grenade_explo_group = {0, 1, vfx_grenade_explo_branches};
FxEvent vfx_grenade_explo[] = {{"all", 0, false, {group: &vfx_grenade_explo_group}}};

const FXPARAM_GLOW fxparam_tie_bomb_glow_flt = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    sizeScale: 50.0f, dirAndSpeed: VEC3(0.0f, 0.0f, 0.0f), sizeSpeed: -200.0f, alphaSpeed: 600.0f, lifeTime: 0.1f, delay: 0.0f,
    customColor: true, color: {157, 167, 255, 255},
};

const FXPARAM_Shocksphere fxparam_tie_bomb_shock_sphere_flt = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f},
    useObjectShape: 0, expandRetract: 0, atBSphereCenter: 0, alwaysUpright: 1, startShape: VEC3(1.0f, 1.0f, 1.0f),
    endShape: VEC3(1.0f, 1.0f, 1.0f), startSizeMin: 1.0f, startSizeMax: 1.0f, endSizeMin: 20.0f, endSizeMax: 20.0f, timeMin: 0.3f,
    timeMax: 0.3f, timeAlphaFadeStart: 0.6f, timeIntoScale: 0.0f, attach2Object: 0, customTint: 1, tintIsRange: 0, alternateTexture: 1,
    tintA: {157, 167, 255, 45}, tintB: {138, 40, 31, 61}, spinMajorAxisOnly: 0, minSpinDeg: 500.0f, maxSpinDeg: 500.0f,
    dirAndSpeed: VEC3(0.0f, 0.0f, 0.0f),
};

const FXPARAM_GLOW fxparam_tie_bomb_glow_bike = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    sizeScale: 33.0f, dirAndSpeed: VEC3(0.0f, 0.0f, 0.0f), sizeSpeed: -200.0f, alphaSpeed: 600.0f, lifeTime: 0.1f, delay: 0.0f,
    customColor: true, color: {157, 167, 255, 255},
};

const FXPARAM_Shocksphere fxparam_tie_bomb_shock_sphere_bike = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f},
    useObjectShape: 0, expandRetract: 0, atBSphereCenter: 0, alwaysUpright: 1, startShape: VEC3(1.0f, 1.0f, 1.0f),
    endShape: VEC3(1.0f, 1.0f, 1.0f), startSizeMin: 1.0f, startSizeMax: 1.0f, endSizeMin: 13.0f, endSizeMax: 13.0f, timeMin: 0.3f,
    timeMax: 0.3f, timeAlphaFadeStart: 0.6f, timeIntoScale: 0.0f, attach2Object: 0, customTint: 1, tintIsRange: 0, alternateTexture: 1,
    tintA: {157, 167, 255, 45}, tintB: {138, 40, 31, 61}, spinMajorAxisOnly: 0, minSpinDeg: 500.0f, maxSpinDeg: 500.0f,
    dirAndSpeed: VEC3(0.0f, 0.0f, 0.0f),
};

FxPart vfx_tiebomb_explo_flight_parts[] = {
    {FX_GLOW, &fxparam_tie_bomb_glow_flt},
    {FX_SHOCKSPHERE, &fxparam_tie_bomb_shock_sphere_flt},
    {FX_LIST_END},
};

FxPart vfx_tiebomb_explo_ground_parts[] = {
    {FX_GLOW, &fxparam_tie_bomb_glow_bike},
    {FX_SHOCKSPHERE, &fxparam_tie_bomb_shock_sphere_bike},
    {FX_LIST_END},
};

FxStep vfx_tiebomb_explo_steps[] = {
    FX_GOTO_IF(FX_ON_BIKE, 3), // 0
    FX_START_PARTS_IF(FX_IN_FLIGHT, vfx_tiebomb_explo_flight_parts, vfx_tiebomb_explo_ground_parts), // 1
    FX_STOP, // 2
    FX_START_PARTS(vfx_tiebomb_explo_ground_parts), // 3
    FX_STOP, // 4
    FX_END, // 5
};

FxEvent vfx_tiebomb_explo[] = {{"all", 0, true, {steps: vfx_tiebomb_explo_steps}}};

const FXPARAM_GLOW fxparam_ywing_bomb_glow = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    sizeScale: 50.0f, dirAndSpeed: VEC3(0.0f, 0.0f, 0.0f), sizeSpeed: -200.0f, alphaSpeed: 600.0f, lifeTime: 0.1f, delay: 0.0f,
    customColor: true, color: {255, 164, 84, 255},
};

const FXPARAM_Shocksphere fxparam_ywing_bomb_shock_sphere = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f},
    useObjectShape: 0, expandRetract: 0, atBSphereCenter: 0, alwaysUpright: 1, startShape: VEC3(1.0f, 1.0f, 1.0f),
    endShape: VEC3(1.0f, 1.0f, 1.0f), startSizeMin: 1.0f, startSizeMax: 1.0f, endSizeMin: 20.0f, endSizeMax: 20.0f, timeMin: 0.3f,
    timeMax: 0.3f, timeAlphaFadeStart: 0.6f, timeIntoScale: 0.0f, attach2Object: 0, customTint: 1, tintIsRange: 0, alternateTexture: 0,
    tintA: {255, 164, 84, 45}, tintB: {138, 40, 31, 61}, spinMajorAxisOnly: 0, minSpinDeg: 500.0f, maxSpinDeg: 500.0f,
    dirAndSpeed: VEC3(0.0f, 0.0f, 0.0f),
};

FxPart vfx_ywingbomb_explo_parts[] = {
    {FX_GLOW, &fxparam_ywing_bomb_glow},
    {FX_SHOCKSPHERE, &fxparam_ywing_bomb_shock_sphere},
    {FX_LIST_END},
};

FxBranch vfx_ywingbomb_explo_branches[] = {{0, FX_ALWAYS, vfx_ywingbomb_explo_parts}};
FxGroup vfx_ywingbomb_explo_group = {0, 1, vfx_ywingbomb_explo_branches};
FxEvent vfx_ywingbomb_explo[] = {{"all", 0, false, {group: &vfx_ywingbomb_explo_group}}};

const FXPARAM_EXPLO_CLUSTER fxparam_ralltiir_bomb_xplo = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    useObjPos: true, useClsnP: false, useObjBSphere: false, usePropertyName: 0, minCount: 2, maxCount: 4, radius: 2.0f, radiusMinMul: 1,
    radiusMaxMul: 1, scatterShape: VEC3(1.0f, 1.0f, 1.0f), useUpperSphereHalfOnly: false, sizeRadRelative: false, size: 2.0f,
    sizeMinMul: 2, sizeMaxMul: 4, animSpeed: 8.75f, animSpeedMinMul: 4, animSpeedMaxMul: 6, rotate: 3.0f, rotateMinMul: 1, rotateMaxMul: 3,
    rndDelay: -3.0f, rndDelayMinMul: 1, rndDelayMaxMul: 1, firstAtCenter: true, firstExtraScale: 3.0f, firstFrameOffset: 3.0f,
    firstDisplace: VEC3(0.0f, 0.0f, 0.0f), createLight: true, createLightEvery: false, createDetail: false, createDetailEvery: false,
    createGlow: true, createGlowEvery: false, glowScale: 4.0f,
};

FxPart vfx_ralltiir_bomb_xplo_parts[] = {
    {FX_EXPLO_CLUSTER, &fxparam_ralltiir_bomb_xplo},
    {FX_LIST_END},
};

FxBranch vfx_ralltiir_bomb_xplo_branches[] = {{0, FX_ALWAYS, vfx_ralltiir_bomb_xplo_parts}};
FxGroup vfx_ralltiir_bomb_xplo_group = {0, 1, vfx_ralltiir_bomb_xplo_branches};
FxEvent vfx_ralltiir_bomb_xplo[] = {{"all", 0, false, {group: &vfx_ralltiir_bomb_xplo_group}}};

const FXPARAM_Debris fxparam_maw_gun_sphere_debris = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f},
    sizeOfPool: 64, numParticlesMin: 40, numParticlesMax: 60, releasePerSecMin: 0.0f, releasePerSecMax: 0.0f, sizeMin: 1.0f, sizeMax: 5.0f,
    emitAngleMax: 180.0f, speedMin: 200.0f, speedMax: 280.0f, lifeTimeMin: 1.0f, lifeTimeMax: 5.0f, gravity: 0.0f, spinDegPerSecMin: 0.0f,
    spinDegPerSecMax: 90.0f, preRollSec: 0.0f, fireSmokeTrailPercentage: 0, fireSmokeParam: 0, fireTrailPercentage: 0, fireTrailParam: 0,
    smokeTrailPercentage: 0, smokeTrailParam: 0, useEmitShape: true, emitRadiusMin: 3.0f, emitRadiusMax: 8.0f, emitHeightMin: 0.0f,
    emitHeightMax: 4.0f, emitOutwardOnly: 1, usesHitSettings: false, endHeight: -10000.0f, hitHeight: 0.0f, hitsWhenFalling: 1, hitEventName: 0, staysAfterHit: 0,
    fadeOutWhenLifeBelow: 0.5f, lightEmitterCollectRadius: 200.0f, speedDecayAfterTime: 0.1f, speedDecayUpToTime: 1.5f,
    speedDecayMinSpeedThreshold: 100.0f, speedDecayPerSecond: 400.0f, speedDecayGravAfterTime: 0.1f, speedDecayGravUpToTime: 1.5f,
    speedDecayGravMinSpeedThreshold: 100.0f, speedDecayGravPerSecond: 400.0f,
};

const FXPARAM_EXPLO_AT_OBJ_CENTER fxparam_maw_gun_sphere_explo = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    atBSphereCenter: true, minCount: 0, maxCount: 0, minScatterRadiusScale: 0.4f, maxScatterRadiusScale: 0.8f, minDiameterScale: 6.0f,
    diameterRndAddScale: 2.0f, speedScale: 1.5f, speedScaleRndAdd: 0.6f, rotMinDPS: 12, rotMaxDPS: 20, startDelay: 0.0f, createLight: true,
    createDetail: true, createGlowSingle: true, createGlowEvery: true,
};

FxPart vfx_mawgunsphere_xplo_parts[] = {
    {FX_EXPLO_AT_OBJ_CENTER, &fxparam_maw_gun_sphere_explo},
    {FX_DEBRIS, &fxparam_maw_gun_sphere_debris},
    {FX_LIST_END},
};

FxBranch vfx_mawgunsphere_xplo_branches[] = {{0, FX_ALWAYS, vfx_mawgunsphere_xplo_parts}};
FxGroup vfx_mawgunsphere_xplo_group = {0, 1, vfx_mawgunsphere_xplo_branches};
FxEvent vfx_mawgunsphere_xplo[] = {{"all", 0, false, {group: &vfx_mawgunsphere_xplo_group}}};

const FXPARAM_ScorchMark fx_maw_gun_tower_scorch_mark = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    type: 0, stMode: false, gndScaleXmin: 2.0f, gndScaleXmax: 2.0f, gndScaleZmin: 2.8f, gndScaleZmax: 2.8f, gndRaiseY: 0.1f,
    gndMinAlpha: 200, gndMaxAlpha: 200, gndColor: {0, 0, 0, 255}, gndLifeTime: 10.0f, fltScaleXmin: 20.0f, fltScaleXmax: 20.0f,
    fltScaleZmin: 20.0f, fltScaleZmax: 20.0f, fltRaiseY: 0.5f, fltMinAlpha: 200, fltMaxAlpha: 200, fltColor: {0, 0, 0, 255},
    fltLifeTime: 8.0f, maxRndRotate: 180.0f,
};

const FXPARAM_EXPLO_CLUSTER fxg_x_maw_gun_t = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    useObjPos: false, useClsnP: false, useObjBSphere: true, usePropertyName: 0, minCount: 6, maxCount: 6, radius: 0.1f, radiusMinMul: 9,
    radiusMaxMul: 10, scatterShape: VEC3(0.2f, 1.0f, 0.2f), useUpperSphereHalfOnly: false, sizeRadRelative: true, size: 0.5f,
    sizeMinMul: 2, sizeMaxMul: 3, animSpeed: 8.75f, animSpeedMinMul: 4, animSpeedMaxMul: 5, rotate: 3.0f, rotateMinMul: 1, rotateMaxMul: 3,
    rndDelay: -3.0f, rndDelayMinMul: 1, rndDelayMaxMul: 1, firstAtCenter: true, firstExtraScale: 1.5f, firstFrameOffset: 3.0f,
    firstDisplace: VEC3(0.0f, 16.0f, 0.0f), createLight: true, createLightEvery: false, createDetail: false, createDetailEvery: false,
    createGlow: true, createGlowEvery: false, glowScale: 4.0f,
};

FxPart vfx_mawguntower_xplo_flight_parts_1[] = {
    {FX_SHAPE_DEBRIS, &fxg_d_small_01_flt},
    {FX_FIRE_BURST_SHAPE, &fxg_fbs_small_01_flt},
    {FX_EXPLO_AT_OBJ_CENTER, &fxg_single_xplo_large_flt},
    {FX_EXPLO_LIGHT, &fxg_light_medium_flt},
    {FX_SCORCH_MARK, &fx_maw_gun_tower_scorch_mark},
    {FX_LIST_END},
};

FxPart vfx_mawguntower_xplo_flight_parts_2[] = {
    {FX_SHAPE_DEBRIS, &fxg_d_small_02_flt},
    {FX_FIRE_BURST_SHAPE, &fxg_fbs_small_02_flt},
    {FX_EXPLO_CLUSTER, &fxg_x_maw_gun_t},
    {FX_SCORCH_MARK, &fx_maw_gun_tower_scorch_mark},
    {FX_LIST_END},
};

FxPart vfx_mawguntower_xplo_flight_parts_3[] = {
    {FX_EXPLO_CLUSTER, &fxg_x_maw_gun_t},
    {FX_SCORCH_MARK, &fx_maw_gun_tower_scorch_mark},
    {FX_LIST_END},
};

FxBranch vfx_mawguntower_xplo_flight_branches[] = {
    {0, 34, vfx_mawguntower_xplo_flight_parts_1},
    {0, 33, vfx_mawguntower_xplo_flight_parts_2},
    {0, 33, vfx_mawguntower_xplo_flight_parts_3},
};

FxGroup vfx_mawguntower_xplo_flight_group = {0, 3, vfx_mawguntower_xplo_flight_branches};

FxPart vfx_mawguntower_xplo_ground_parts[] = {
    {FX_SHAPE_DEBRIS, &fxg_debris_small_grnd},
    {FX_FIRE_BURST_SHAPE, &fxg_fire_burst_shape_small_grnd},
    {FX_SHOCKSPHERE, &fxg_shocksphere},
    {FX_EXPLO_AT_OBJ_CENTER, &fxg_single_xplo_small_grnd},
    {FX_EXPLO_LIGHT, &fxg_light_small_grnd},
    {FX_LIST_END},
};

FxBranch vfx_mawguntower_xplo_ground_branches[] = {{0, FX_ALWAYS, vfx_mawguntower_xplo_ground_parts}};
FxGroup vfx_mawguntower_xplo_ground_group = {0, 1, vfx_mawguntower_xplo_ground_branches};

FxStep vfx_mawguntower_xplo_steps[] = {
    FX_START_IF(FX_IN_FLIGHT, vfx_mawguntower_xplo_flight_group, vfx_mawguntower_xplo_ground_group),
    FX_STOP,
    FX_END,
};

FxEvent vfx_mawguntower_xplo[] = {{"all", 0, true, {steps: vfx_mawguntower_xplo_steps}}};

const FXPARAM_FireBurst fxparam_maw_refinery_torch = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 26.0f, 0.0f), 30.0f, 1.0f}, lod: {{2200.0f, 3000.0f, 5000.0f}},
    sizeOfPool: 160, numParticlesMin: -1, numParticlesMax: 0, releasePerSecMin: 18.0f, releasePerSecMax: 26.0f, emitSpeedMin: 10.0f,
    emitSpeedMax: 14.0f, animTimeScaleMin: 0.25f, animTimeScaleMax: 0.4f, emitSizeMin: 6.0f, emitSizeMax: 8.0f, sizeGrowMin: 2.0f,
    sizeGrowMax: 5.0f, sizeSquishMin: 0.8f, sizeSquishMax: 1.2f, rotMinDPS: 12, rotMaxDPS: 20, emitRadiusMin: 0.0f, emitRadiusMax: 1.0f,
    emitAngleMin: 2.0f, emitAngleMax: 8.0f, emitOutwardOnly: 0, attached: 1, lightRadius: 0.0f, lightSetting: 0,
    emitterMoveDir: VEC3(0.0f, 0.0f, 0.0f), offsetVector: VEC3(0.0f, 0.0f, 0.0f), enableTint: 0, tint: {{0, 0, 0, 0}, {0, 0, 0, 0}},
};

FxPart vfx_mawrefinery_torch_parts[] = {
    {FX_FIRE_BURST, &fxparam_maw_refinery_torch},
    {FX_LIST_END},
};

FxBranch vfx_mawrefinery_torch_branches[] = {{0, FX_ALWAYS, vfx_mawrefinery_torch_parts}};
FxGroup vfx_mawrefinery_torch_group = {0, 1, vfx_mawrefinery_torch_branches};
FxEvent vfx_mawrefinery_torch[] = {{"all", 0, false, {group: &vfx_mawrefinery_torch_group}}};

const FXPARAM_Shocksphere fxparam_shk_sph_maw_base_explo = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f},
    useObjectShape: 1, expandRetract: 1, atBSphereCenter: 1, alwaysUpright: 0, startShape: VEC3(1.0f, 1.0f, 1.0f),
    endShape: VEC3(1.0f, 1.0f, 1.0f), startSizeMin: 0.1f, startSizeMax: 0.1f, endSizeMin: 1.0f, endSizeMax: 1.0f, timeMin: 0.24f,
    timeMax: 0.32f, timeAlphaFadeStart: 0.6f, timeIntoScale: 0.4f, attach2Object: 0, customTint: 0, tintIsRange: 0, alternateTexture: 0,
    tintA: {255, 255, 255, 200}, tintB: {255, 255, 255, 150}, spinMajorAxisOnly: 1, minSpinDeg: 500.0f, maxSpinDeg: 600.0f,
    // dirAndSpeed was not given: it is 0
};

const FXPARAM_FireBurst fxparam_debris_fire_maw_base_explo = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f}, lod: {{1000.0f, 3000.0f, 5000.0f}},
    sizeOfPool: 32, numParticlesMin: -1, numParticlesMax: 0, releasePerSecMin: 80.0f, releasePerSecMax: 80.0f, emitSpeedMin: 0.0f,
    emitSpeedMax: 0.0f, animTimeScaleMin: 3.0f, animTimeScaleMax: 3.0f, emitSizeMin: 5.0f, emitSizeMax: 10.0f, sizeGrowMin: 0.0f,
    sizeGrowMax: 0.0f, sizeSquishMin: 1.0f, sizeSquishMax: 1.0f, rotMinDPS: 12, rotMaxDPS: 20, emitRadiusMin: 0.0f, emitRadiusMax: 0.0f,
    emitAngleMin: 2.0f, emitAngleMax: 8.0f, emitOutwardOnly: 0, attached: 0, lightRadius: 0.0f, lightSetting: 0,
    emitterMoveDir: VEC3(0.0f, 0.0f, 0.0f), offsetVector: VEC3(0.0f, 0.0f, 0.0f), enableTint: 0, tint: {{0, 0, 0, 0}, {0, 0, 0, 0}},
};

const FXPARAM_FinalDebris fxparam_debris_maw_base_explo = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f},
    sizeOfPool: 384, preRollSec: 0.0f, shapeDebris: true, numToEmitMin: 10, numToEmitMax: 10, releasePerSecMin: 0.0f,
    releasePerSecMax: 0.0f, emitRadiusMin: 0.0f, emitRadiusMax: 1.0f, emitHeightMin: 0.0f, emitHeightMax: 0.0f, emitOutwardOnly: true,
    particleVolumeInM3: 0.05f, sizeUpscaleMax: 1.0f, minOf1perVolume: true, subMatrixName: 0, size: 2.0f, sizeMinMul: 1, sizeMaxMul: 3,
    emitAngleMin: 0.0f, emitAngleMax: 180.0f, parentObjSpeedScale: 0.0f, speed: 60.0f, speedMinMul: 3, speedMaxMul: 6, lifeTimeMin: 4.0f,
    lifeTimeMax: 8.0f, spinBySpeedScale: 3.0f, spinDegPerSecMin: 0.0f, spinDegPerSecMax: 0.0f, gravity: 160.0f, verticalBoost: 30.0f,
    verticalBoostMinMul: 4, verticalBoostMaxMul: 8, speedDecayAfterTime: 0.1f, speedDecayUpToTime: 1.5f,
    speedDecayMinSpeedThreshold: 100.0f, speedDecayPerSecond: 400.0f, speedDecayGravAfterTime: 0.1f, speedDecayGravUpToTime: 1.0f,
    speedDecayGravMinSpeedThreshold: 100.0f, speedDecayGravPerSecond: 400.0f, fadeOutWhenLifeBelow: 0.5f,
    lightEmitterCollectRadius: 200.0f, Odds_MtlLrgRound: 15, Odds_MtlLrgTwist: 10, Odds_MtlSmlRound: 4, Odds_MtlSmlTwist: 3,
    Odds_StnSmlRound: 0, Odds_StnMedRound: 0, Odds_StnLrgRound: 0, collWith3do: false, bounceEvery: 2, minBounces: 1, maxBounces: 1,
    dieAfterBounce: false, bounceFrictionScale: 0.2f, bounceSpinDecay: 0.9f, triggerDefaultEvent: false, hitEventName: 0,
    createMarks: false, markType: 0, markScale: 1.0f, markColorA: {49, 49, 49, 47}, markColorB: {40, 40, 40, 83}, markDuration: 20.0f,
    enableTint: false, useHMapColorAtEmitPos: false, baseColor: {255, 255, 255, 255}, col_HUE_percentage: 0.01f,
    col_SAT_percentageMin: 0.1f, col_SAT_percentageMax: 0.1f, col_BRI_percentageMin: 0.05f, col_BRI_percentageMax: 0.05f,
    fireSmokeTrailPercentage: 0, fireSmokeParam: 0, fireTrailPercentage: 15, fireTrailParam: &fxparam_debris_fire_maw_base_explo,
    smokeTrailPercentage: 0, smokeTrailParam: 0,
};

const FXPARAM_ExploLight fxparam_light_maw_base_explo = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    localOffset: VEC3(0.0f, 0.0f, 0.0f), radius: 300.0f, totalTimeMin: 0.8f, totalTimeMax: 0.8f, fadeBeforeEndMin: 0.2f,
    fadeBeforeEndMax: 0.2f, defaultPalette: 1, defaultModPalette: 0, modulationSpeed: 0.0f, numColors: 0,
    colors: {
        {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150},
        {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150},
        {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150},
    },
};

const FXPARAM_EXPLO_AT_OBJ_CENTER fxparam_explo_maw_base_explo = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    atBSphereCenter: true, minCount: 0, maxCount: 0, minScatterRadiusScale: 0.0f, maxScatterRadiusScale: 0.0f, minDiameterScale: 4.0f,
    diameterRndAddScale: 0.0f, speedScale: 1.5f, speedScaleRndAdd: 0.0f, rotMinDPS: 12, rotMaxDPS: 20, startDelay: 0.0f,
    createLight: false, createDetail: false, createGlowSingle: true, createGlowEvery: false,
};

FxPart vfx_mawbase_xplo_parts[] = {
    {FX_FINAL_DEBRIS, &fxparam_debris_maw_base_explo},
    {FX_SHOCKSPHERE, &fxparam_shk_sph_maw_base_explo},
    {FX_EXPLO_AT_OBJ_CENTER, &fxparam_explo_maw_base_explo},
    {FX_EXPLO_LIGHT, &fxparam_light_maw_base_explo},
    {FX_LIST_END},
};

FxBranch vfx_mawbase_xplo_branches[] = {{0, FX_ALWAYS, vfx_mawbase_xplo_parts}};
FxGroup vfx_mawbase_xplo_group = {0, 1, vfx_mawbase_xplo_branches};
FxEvent vfx_mawbase_xplo[] = {{"all", 0, false, {group: &vfx_mawbase_xplo_group}}};

const FXPARAM_EXPLO_AT_OBJ_CENTER fxparam_hoth_gen_explo_grnd1 = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(40.0f, 8.0f, 0.0f), pLocName: 0,
    atBSphereCenter: true, minCount: 2, maxCount: 4, minScatterRadiusScale: 0.0f, maxScatterRadiusScale: 0.0f, minDiameterScale: 2.0f,
    diameterRndAddScale: 1.0f, speedScale: 1.0f, speedScaleRndAdd: 20.0f, rotMinDPS: 12, rotMaxDPS: 20, startDelay: -0.1f,
    createLight: true, createDetail: false, createGlowSingle: true, createGlowEvery: false,
};

const FXPARAM_EXPLO_AT_OBJ_CENTER fxparam_hoth_gen_explo_grnd2 = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(11.0f, 8.0f, 0.0f), pLocName: 0,
    atBSphereCenter: true, minCount: 2, maxCount: 4, minScatterRadiusScale: 0.0f, maxScatterRadiusScale: 0.0f, minDiameterScale: 2.0f,
    diameterRndAddScale: 1.0f, speedScale: 1.0f, speedScaleRndAdd: 20.0f, rotMinDPS: 12, rotMaxDPS: 20, startDelay: 0.0f,
    createLight: true, createDetail: false, createGlowSingle: true, createGlowEvery: false,
};

const FXPARAM_EXPLO_AT_OBJ_CENTER fxparam_hoth_gen_explo_grnd3 = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(-11.0f, 8.0f, 0.0f), pLocName: 0,
    atBSphereCenter: true, minCount: 2, maxCount: 4, minScatterRadiusScale: 0.0f, maxScatterRadiusScale: 0.0f, minDiameterScale: 2.0f,
    diameterRndAddScale: 1.0f, speedScale: 1.0f, speedScaleRndAdd: 20.0f, rotMinDPS: 12, rotMaxDPS: 20, startDelay: 0.01f,
    createLight: true, createDetail: false, createGlowSingle: true, createGlowEvery: false,
};

const FXPARAM_EXPLO_AT_OBJ_CENTER fxparam_hoth_gen_explo_grnd4 = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(-40.0f, 8.0f, 0.0f), pLocName: 0,
    atBSphereCenter: true, minCount: 2, maxCount: 4, minScatterRadiusScale: 0.0f, maxScatterRadiusScale: 0.0f, minDiameterScale: 2.0f,
    diameterRndAddScale: 1.0f, speedScale: 1.0f, speedScaleRndAdd: 20.0f, rotMinDPS: 12, rotMaxDPS: 20, startDelay: 0.02f,
    createLight: true, createDetail: false, createGlowSingle: true, createGlowEvery: false,
};

const FXPARAM_FIRE_SMOKE fxparam_hoth_gen_debris_trail = {
    pPrio: 0, pProtected: false, pAttached: true, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f},
    sizeOfPool: 96, numParticlesMin: 50, numParticlesMax: 350, releasePerSecMin: 25.0f, releasePerSecMax: 25.0f, lightRadius: 0.0f,
    lightSetting: 0, emitRadiusMin: 0.0f, emitRadiusMax: 0.0f, emitAngleMin: 0.0f, emitAngleMax: 0.0f, emitOutwardOnly: 0,
    emitSpeedMin: 1.0f, emitSpeedMax: 4.0f, emitSizeMin: 3.0f, emitSizeMax: 3.0f, sizeSquishMin: 0.8f, sizeSquishMax: 1.2f, rotMinDPS: 12,
    rotMaxDPS: 20, fireAnimTimeScaleMin: 1.0f, fireAnimTimeScaleMax: 1.0f, fireSizeGrowMin: 0.0f, fireSizeGrowMax: 0.0f,
    fireTint: {{255, 230, 230, 255}, {230, 230, 230, 255}}, smokeAnimTimeScaleMin: 1.0f, smokeAnimTimeScaleMax: 1.0f,
    smokeSizeGrowMin: 0.4f, smokeSizeGrowMax: 0.8f, smokeSizeAscendMin: 0.0f, smokeSizeAscendMax: 0.0f,
    smokeTintS: {{120, 120, 120, 0}, {80, 80, 80, 0}}, smokeTintE: {{32, 32, 32, 0}, {0, 0, 0, 0}}, smokeTintSpeedMin: 6.0f,
    smokeTintSpeedMax: 6.0f, smokeAlphaMin: 128, smokeAlphaMax: 200, smokeAlphaFadeSpeedMin: 0.0f, smokeAlphaFadeSpeedMax: 0.0f,
    renderExploFirstFrame: 4.0f, renderExploTransitionFrame: 14.0f, renderExploLastFrame: 32.0f, renderSmokeTransitionScale: 0.7f,
};

const FXPARAM_ShapeDebris fxparam_hoth_gen_debris_grnd = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 600.0f, 1.0f},
    sizeOfPool: 256, usesSmallModels: 0, particleVolumeInM3: 0.005f, sizeUpscaleMax: 1.0f, minOf1perVolume: 0, size: 0.5f, sizeMinMul: 2, sizeMaxMul: 6, verticalBoostMin: 10.0f,
    verticalBoostMax: 20.0f, gravity: 40.0f, parentObjSpeedScale: 0.8f, speedMin: 20.0f, speedMax: 60.0f, lifeTimeMin: 8.0f, lifeTimeRndAdd: 16.0f,
    spinBySpeed: 0, spinDegPerSecMin: 200.0f, spinDegPerSecMax: 400.0f, unk_7c: 0, fireSmokeTrailPercentage: 20,
    fireSmokeParam: &fxparam_hoth_gen_debris_trail, fireTrailPercentage: 0, fireTrailParam: 0, smokeTrailPercentage: 0, smokeTrailParam: 0,
    fadeOutWhenLifeBelow: 0.5f, lightEmitterCollectRadius: 200.0f, speedDecayAfterTime: 100.0f, speedDecayUpToTime: 100.0f,
    speedDecayMinSpeedThreshold: 100.0f, speedDecayPerSecond: 0.1f, speedDecayGravAfterTime: 100.0f, speedDecayGravUpToTime: 100.0f,
    speedDecayGravMinSpeedThreshold: 100.0f, speedDecayGravPerSecond: 0.1f, collWith3do: false, bounceEvery: 1, minBounces: 1,
    maxBounces: 1, bounceFrictionScale: 0.1f, bounceSpinDecay: 0.9f, createMarks: true, markType: true, markScale: 1.2f,
    markColors: {{0, 0, 0, 150}, {0, 0, 0, 170}}, markDuration: 60.0f,
};

const FXPARAM_FireBurst fxparam_fire_burst_hoth_gen_grnd01 = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 14.0f, 1.0f}, lod: {{2000.0f, 4000.0f, 6000.0f}},
    sizeOfPool: 32, numParticlesMin: 100, numParticlesMax: 164, releasePerSecMin: 80.0f, releasePerSecMax: 120.0f, emitSpeedMin: 0.0f,
    emitSpeedMax: 0.0f, animTimeScaleMin: 3.0f, animTimeScaleMax: 4.0f, emitSizeMin: 2.0f, emitSizeMax: 2.0f, sizeGrowMin: 0.0f,
    sizeGrowMax: 0.0f, sizeSquishMin: 1.0f, sizeSquishMax: 1.0f, rotMinDPS: 12, rotMaxDPS: 20, emitRadiusMin: 0.0f, emitRadiusMax: 0.0f,
    emitAngleMin: 1.0f, emitAngleMax: 2.0f, emitOutwardOnly: 0, attached: 0, lightRadius: 0.0f, lightSetting: 0,
    emitterMoveDir: VEC3(0.0f, 0.0f, 0.0f), offsetVector: VEC3(0.0f, 0.0f, 0.0f), enableTint: 0, tint: {{0, 0, 0, 0}, {0, 0, 0, 0}},
};

const FXPARAM_FireBurst fxparam_fire_burst_hoth_gen_grnd02 = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 14.0f, 1.0f}, lod: {{2000.0f, 4000.0f, 6000.0f}},
    sizeOfPool: 64, numParticlesMin: 100, numParticlesMax: 160, releasePerSecMin: 40.0f, releasePerSecMax: 70.0f, emitSpeedMin: 0.0f,
    emitSpeedMax: 0.0f, animTimeScaleMin: 2.8f, animTimeScaleMax: 2.8f, emitSizeMin: 4.0f, emitSizeMax: 4.0f, sizeGrowMin: 1.0f,
    sizeGrowMax: 1.0f, sizeSquishMin: 1.0f, sizeSquishMax: 1.4f, rotMinDPS: 12, rotMaxDPS: 20, emitRadiusMin: 0.0f, emitRadiusMax: 0.0f,
    emitAngleMin: 1.0f, emitAngleMax: 2.0f, emitOutwardOnly: 0, attached: 0, lightRadius: 0.0f, lightSetting: 0,
    emitterMoveDir: VEC3(0.0f, 0.0f, 0.0f), offsetVector: VEC3(0.0f, 0.0f, 0.0f), enableTint: 0, tint: {{0, 0, 0, 0}, {0, 0, 0, 0}},
};

const FXPARAM_FireBurstShape fxparam_hoth_gen_fire_burst_grnd = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    numberOfBurstMin: 20, numberOfBurstMax: 40, burstParam1: &fxparam_fire_burst_hoth_gen_grnd01,
    burstParam2: &fxparam_fire_burst_hoth_gen_grnd01, burstParam3: &fxparam_fire_burst_hoth_gen_grnd02,
    burstParam4: &fxparam_fire_burst_hoth_gen_grnd02, emitterSpeedMin: 40.0f, emitterSpeedMax: 80.0f, emitterGravity: 30.0f,
};

const FXPARAM_EXPLO_AT_OBJ_CENTER fxparam_hoth_gen_explo_flt1 = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(40.0f, 8.0f, 0.0f), pLocName: 0,
    atBSphereCenter: true, minCount: 2, maxCount: 4, minScatterRadiusScale: 0.0f, maxScatterRadiusScale: 0.0f, minDiameterScale: 2.0f,
    diameterRndAddScale: 1.0f, speedScale: 1.0f, speedScaleRndAdd: 20.0f, rotMinDPS: 12, rotMaxDPS: 20, startDelay: -0.1f,
    createLight: true, createDetail: false, createGlowSingle: true, createGlowEvery: false,
};

const FXPARAM_EXPLO_AT_OBJ_CENTER fxparam_hoth_gen_explo_flt2 = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(11.0f, 8.0f, 0.0f), pLocName: 0,
    atBSphereCenter: true, minCount: 2, maxCount: 4, minScatterRadiusScale: 0.0f, maxScatterRadiusScale: 0.0f, minDiameterScale: 2.0f,
    diameterRndAddScale: 1.0f, speedScale: 1.0f, speedScaleRndAdd: 20.0f, rotMinDPS: 12, rotMaxDPS: 20, startDelay: 0.0f,
    createLight: true, createDetail: false, createGlowSingle: true, createGlowEvery: false,
};

const FXPARAM_EXPLO_AT_OBJ_CENTER fxparam_hoth_gen_explo_flt3 = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(-11.0f, 8.0f, 0.0f), pLocName: 0,
    atBSphereCenter: true, minCount: 2, maxCount: 4, minScatterRadiusScale: 0.0f, maxScatterRadiusScale: 0.0f, minDiameterScale: 2.0f,
    diameterRndAddScale: 1.0f, speedScale: 1.0f, speedScaleRndAdd: 20.0f, rotMinDPS: 12, rotMaxDPS: 20, startDelay: 0.01f,
    createLight: true, createDetail: false, createGlowSingle: true, createGlowEvery: false,
};

const FXPARAM_EXPLO_AT_OBJ_CENTER fxparam_hoth_gen_explo_flt4 = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(-40.0f, 8.0f, 0.0f), pLocName: 0,
    atBSphereCenter: true, minCount: 2, maxCount: 4, minScatterRadiusScale: 0.0f, maxScatterRadiusScale: 0.0f, minDiameterScale: 2.0f,
    diameterRndAddScale: 1.0f, speedScale: 1.0f, speedScaleRndAdd: 20.0f, rotMinDPS: 12, rotMaxDPS: 20, startDelay: 0.02f,
    createLight: true, createDetail: false, createGlowSingle: true, createGlowEvery: false,
};

const FXPARAM_FIRE_SMOKE fxparam_hoth_gen_debris_trail_flt = {
    pPrio: 0, pProtected: false, pAttached: true, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f},
    sizeOfPool: 96, numParticlesMin: 50, numParticlesMax: 350, releasePerSecMin: 25.0f, releasePerSecMax: 25.0f, lightRadius: 0.0f,
    lightSetting: 0, emitRadiusMin: 0.0f, emitRadiusMax: 0.0f, emitAngleMin: 0.0f, emitAngleMax: 0.0f, emitOutwardOnly: 0,
    emitSpeedMin: 1.0f, emitSpeedMax: 4.0f, emitSizeMin: 3.0f, emitSizeMax: 3.0f, sizeSquishMin: 0.8f, sizeSquishMax: 1.2f, rotMinDPS: 12,
    rotMaxDPS: 20, fireAnimTimeScaleMin: 1.0f, fireAnimTimeScaleMax: 1.0f, fireSizeGrowMin: 0.0f, fireSizeGrowMax: 0.0f,
    fireTint: {{255, 230, 230, 255}, {230, 230, 230, 255}}, smokeAnimTimeScaleMin: 1.0f, smokeAnimTimeScaleMax: 1.0f,
    smokeSizeGrowMin: 0.4f, smokeSizeGrowMax: 0.8f, smokeSizeAscendMin: 0.0f, smokeSizeAscendMax: 0.0f,
    smokeTintS: {{120, 120, 120, 0}, {80, 80, 80, 0}}, smokeTintE: {{32, 32, 32, 0}, {0, 0, 0, 0}}, smokeTintSpeedMin: 6.0f,
    smokeTintSpeedMax: 6.0f, smokeAlphaMin: 128, smokeAlphaMax: 200, smokeAlphaFadeSpeedMin: 0.0f, smokeAlphaFadeSpeedMax: 0.0f,
    renderExploFirstFrame: 4.0f, renderExploTransitionFrame: 14.0f, renderExploLastFrame: 32.0f, renderSmokeTransitionScale: 0.7f,
};

const FXPARAM_ShapeDebris fxparam_hoth_gen_debris_flt = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 600.0f, 1.0f},
    sizeOfPool: 256, usesSmallModels: 0, particleVolumeInM3: 0.005f, sizeUpscaleMax: 1.0f, minOf1perVolume: 0, size: 0.5f, sizeMinMul: 2, sizeMaxMul: 6, verticalBoostMin: 10.0f,
    verticalBoostMax: 20.0f, gravity: 40.0f, parentObjSpeedScale: 0.8f, speedMin: 20.0f, speedMax: 60.0f, lifeTimeMin: 8.0f, lifeTimeRndAdd: 16.0f,
    spinBySpeed: 0, spinDegPerSecMin: 200.0f, spinDegPerSecMax: 400.0f, unk_7c: 0, fireSmokeTrailPercentage: 20,
    fireSmokeParam: &fxparam_hoth_gen_debris_trail_flt, fireTrailPercentage: 0, fireTrailParam: 0, smokeTrailPercentage: 0,
    smokeTrailParam: 0, fadeOutWhenLifeBelow: 0.5f, lightEmitterCollectRadius: 200.0f, speedDecayAfterTime: 100.0f,
    speedDecayUpToTime: 100.0f, speedDecayMinSpeedThreshold: 100.0f, speedDecayPerSecond: 0.1f, speedDecayGravAfterTime: 100.0f,
    speedDecayGravUpToTime: 100.0f, speedDecayGravMinSpeedThreshold: 100.0f, speedDecayGravPerSecond: 0.1f, collWith3do: false,
    bounceEvery: 1, minBounces: 1, maxBounces: 1, bounceFrictionScale: 0.1f, bounceSpinDecay: 0.9f, createMarks: true, markType: true, markScale: 1.5f,
    markColors: {{0, 0, 0, 150}, {0, 0, 0, 190}}, markDuration: 60.0f,
};

const FXPARAM_FireBurst fxparam_fire_burst_hoth_gen_flt01 = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 14.0f, 1.0f}, lod: {{2000.0f, 4000.0f, 6000.0f}},
    sizeOfPool: 32, numParticlesMin: 100, numParticlesMax: 164, releasePerSecMin: 80.0f, releasePerSecMax: 120.0f, emitSpeedMin: 0.0f,
    emitSpeedMax: 0.0f, animTimeScaleMin: 3.0f, animTimeScaleMax: 4.0f, emitSizeMin: 2.0f, emitSizeMax: 2.0f, sizeGrowMin: 0.0f,
    sizeGrowMax: 0.0f, sizeSquishMin: 1.0f, sizeSquishMax: 1.0f, rotMinDPS: 12, rotMaxDPS: 20, emitRadiusMin: 0.0f, emitRadiusMax: 0.0f,
    emitAngleMin: 1.0f, emitAngleMax: 2.0f, emitOutwardOnly: 0, attached: 0, lightRadius: 0.0f, lightSetting: 0,
    emitterMoveDir: VEC3(0.0f, 0.0f, 0.0f), offsetVector: VEC3(0.0f, 0.0f, 0.0f), enableTint: 0, tint: {{0, 0, 0, 0}, {0, 0, 0, 0}},
};

const FXPARAM_FireBurst fxparam_fire_burst_hoth_gen_flt02 = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 14.0f, 1.0f}, lod: {{2000.0f, 4000.0f, 6000.0f}},
    sizeOfPool: 64, numParticlesMin: 100, numParticlesMax: 160, releasePerSecMin: 40.0f, releasePerSecMax: 70.0f, emitSpeedMin: 0.0f,
    emitSpeedMax: 0.0f, animTimeScaleMin: 2.8f, animTimeScaleMax: 2.8f, emitSizeMin: 4.0f, emitSizeMax: 4.0f, sizeGrowMin: 1.0f,
    sizeGrowMax: 1.0f, sizeSquishMin: 1.0f, sizeSquishMax: 1.4f, rotMinDPS: 12, rotMaxDPS: 20, emitRadiusMin: 0.0f, emitRadiusMax: 0.0f,
    emitAngleMin: 1.0f, emitAngleMax: 2.0f, emitOutwardOnly: 0, attached: 0, lightRadius: 0.0f, lightSetting: 0,
    emitterMoveDir: VEC3(0.0f, 0.0f, 0.0f), offsetVector: VEC3(0.0f, 0.0f, 0.0f), enableTint: 0, tint: {{0, 0, 0, 0}, {0, 0, 0, 0}},
};

const FXPARAM_FireBurstShape fxparam_hoth_gen_fire_burst_flt = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    numberOfBurstMin: 20, numberOfBurstMax: 40, burstParam1: &fxparam_fire_burst_hoth_gen_flt01,
    burstParam2: &fxparam_fire_burst_hoth_gen_flt01, burstParam3: &fxparam_fire_burst_hoth_gen_flt02,
    burstParam4: &fxparam_fire_burst_hoth_gen_flt02, emitterSpeedMin: 40.0f, emitterSpeedMax: 80.0f, emitterGravity: 30.0f,
};

FxPart vfx_hothgenerator_xplo_flight_parts[] = {
    {FX_SHAPE_DEBRIS, &fxparam_hoth_gen_debris_flt},
    {FX_FIRE_BURST_SHAPE, &fxparam_hoth_gen_fire_burst_flt},
    {FX_EXPLO_AT_OBJ_CENTER, &fxparam_hoth_gen_explo_flt1},
    {FX_EXPLO_AT_OBJ_CENTER, &fxparam_hoth_gen_explo_flt2},
    {FX_EXPLO_AT_OBJ_CENTER, &fxparam_hoth_gen_explo_flt3},
    {FX_EXPLO_AT_OBJ_CENTER, &fxparam_hoth_gen_explo_flt4},
    {FX_LIST_END},
};

FxBranch vfx_hothgenerator_xplo_flight_branches[] = {{0, FX_ALWAYS, vfx_hothgenerator_xplo_flight_parts}};
FxGroup vfx_hothgenerator_xplo_flight_group = {0, 1, vfx_hothgenerator_xplo_flight_branches};

FxPart vfx_hothgenerator_xplo_ground_parts[] = {
    {FX_SHAPE_DEBRIS, &fxparam_hoth_gen_debris_grnd},
    {FX_FIRE_BURST_SHAPE, &fxparam_hoth_gen_fire_burst_grnd},
    {FX_EXPLO_AT_OBJ_CENTER, &fxparam_hoth_gen_explo_grnd1},
    {FX_EXPLO_AT_OBJ_CENTER, &fxparam_hoth_gen_explo_grnd2},
    {FX_EXPLO_AT_OBJ_CENTER, &fxparam_hoth_gen_explo_grnd3},
    {FX_EXPLO_AT_OBJ_CENTER, &fxparam_hoth_gen_explo_grnd4},
    {FX_LIST_END},
};

FxBranch vfx_hothgenerator_xplo_ground_branches[] = {{0, FX_ALWAYS, vfx_hothgenerator_xplo_ground_parts}};
FxGroup vfx_hothgenerator_xplo_ground_group = {0, 1, vfx_hothgenerator_xplo_ground_branches};

FxStep vfx_hothgenerator_xplo_steps[] = {
    FX_START_IF(FX_IN_FLIGHT, vfx_hothgenerator_xplo_flight_group, vfx_hothgenerator_xplo_ground_group),
    FX_STOP,
    FX_END,
};

FxEvent vfx_hothgenerator_xplo[] = {{"all", 0, true, {steps: vfx_hothgenerator_xplo_steps}}};

const FXPARAM_FIRE_SMOKE fxparam_hoth_observation_tower_debris_trail = {
    pPrio: 0, pProtected: false, pAttached: true, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 15.0f, 1.0f},
    sizeOfPool: 96, numParticlesMin: 50, numParticlesMax: 350, releasePerSecMin: 120.0f, releasePerSecMax: 150.0f, lightRadius: 0.0f,
    lightSetting: 0, emitRadiusMin: 0.0f, emitRadiusMax: 0.0f, emitAngleMin: 0.0f, emitAngleMax: 0.0f, emitOutwardOnly: 0,
    emitSpeedMin: 1.0f, emitSpeedMax: 4.0f, emitSizeMin: 1.5f, emitSizeMax: 1.5f, sizeSquishMin: 0.8f, sizeSquishMax: 1.2f, rotMinDPS: 12,
    rotMaxDPS: 20, fireAnimTimeScaleMin: 1.2f, fireAnimTimeScaleMax: 1.6f, fireSizeGrowMin: 0.0f, fireSizeGrowMax: 0.0f,
    fireTint: {{255, 230, 230, 255}, {230, 230, 230, 255}}, smokeAnimTimeScaleMin: 1.0f, smokeAnimTimeScaleMax: 2.0f,
    smokeSizeGrowMin: 0.4f, smokeSizeGrowMax: 0.8f, smokeSizeAscendMin: 0.0f, smokeSizeAscendMax: 0.0f,
    smokeTintS: {{120, 120, 120, 0}, {80, 80, 80, 0}}, smokeTintE: {{32, 32, 32, 0}, {0, 0, 0, 0}}, smokeTintSpeedMin: 6.0f,
    smokeTintSpeedMax: 6.0f, smokeAlphaMin: 128, smokeAlphaMax: 200, smokeAlphaFadeSpeedMin: 0.0f, smokeAlphaFadeSpeedMax: 0.0f,
    renderExploFirstFrame: 4.0f, renderExploTransitionFrame: 14.0f, renderExploLastFrame: 32.0f, renderSmokeTransitionScale: 0.7f,
};

const FXPARAM_ShapeDebris fxparam_hoth_observation_tower_debris_grnd = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 25.0f, 1.0f},
    sizeOfPool: 100, usesSmallModels: 0, particleVolumeInM3: 0.005f, sizeUpscaleMax: 1.0f, minOf1perVolume: 0, size: 0.1f, sizeMinMul: 2, sizeMaxMul: 6, verticalBoostMin: 20.0f,
    verticalBoostMax: 40.0f, gravity: 60.0f, parentObjSpeedScale: 0.8f, speedMin: 40.0f, speedMax: 80.0f, lifeTimeMin: 8.0f, lifeTimeRndAdd: 16.0f,
    spinBySpeed: 0, spinDegPerSecMin: 200.0f, spinDegPerSecMax: 400.0f, unk_7c: 0, fireSmokeTrailPercentage: 10,
    fireSmokeParam: &fxparam_hoth_observation_tower_debris_trail, fireTrailPercentage: 0, fireTrailParam: 0, smokeTrailPercentage: 0,
    smokeTrailParam: 0, fadeOutWhenLifeBelow: 0.5f, lightEmitterCollectRadius: 200.0f, speedDecayAfterTime: 100.0f,
    speedDecayUpToTime: 100.0f, speedDecayMinSpeedThreshold: 100.0f, speedDecayPerSecond: 0.1f, speedDecayGravAfterTime: 0.1f,
    speedDecayGravUpToTime: 30.0f, speedDecayGravMinSpeedThreshold: 20.0f, speedDecayGravPerSecond: 600.0f, collWith3do: false,
    bounceEvery: 1, minBounces: 1, maxBounces: 1, bounceFrictionScale: 0.1f, bounceSpinDecay: 0.9f, createMarks: true, markType: true, markScale: 1.0f,
    markColors: {{0, 0, 0, 150}, {0, 0, 0, 170}}, markDuration: 45.0f,
};

const FXPARAM_FireBurstShape fxparam_hoth_observation_tower_burst_grnd = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    numberOfBurstMin: 20, numberOfBurstMax: 40, burstParam1: &fxparam_fire_burst_hoth_gen_grnd01,
    burstParam2: &fxparam_fire_burst_hoth_gen_grnd01, burstParam3: &fxparam_fire_burst_hoth_gen_grnd02,
    burstParam4: &fxparam_fire_burst_hoth_gen_grnd02, emitterSpeedMin: 40.0f, emitterSpeedMax: 80.0f, emitterGravity: 80.0f,
};

const FXPARAM_EXPLO_AT_OBJ_CENTER fxparam_hoth_observation_tower_explo_grnd = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, -5.0f, 0.0f), pLocName: 0,
    atBSphereCenter: true, minCount: 10, maxCount: 12, minScatterRadiusScale: 0.2f, maxScatterRadiusScale: 0.4f, minDiameterScale: 5.0f,
    diameterRndAddScale: 1.0f, speedScale: 0.7f, speedScaleRndAdd: 20.0f, rotMinDPS: 12, rotMaxDPS: 20, startDelay: -0.1f,
    createLight: true, createDetail: false, createGlowSingle: true, createGlowEvery: false,
};

const FXPARAM_ScorchMark fxparam_hoth_observation_tower_scorch_mark = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    type: 0, stMode: false, gndScaleXmin: 6.0f, gndScaleXmax: 8.0f, gndScaleZmin: 6.0f, gndScaleZmax: 8.0f, gndRaiseY: 0.1f,
    gndMinAlpha: 255, gndMaxAlpha: 255, gndColor: {0, 0, 0, 2}, gndLifeTime: 30.0f, fltScaleXmin: 6.0f, fltScaleXmax: 6.0f,
    fltScaleZmin: 7.4f, fltScaleZmax: 7.4f, fltRaiseY: 0.5f, fltMinAlpha: 255, fltMaxAlpha: 255, fltColor: {0, 0, 0, 0},
    fltLifeTime: 30.0f, maxRndRotate: 180.0f,
};

const FXPARAM_FIRE_SMOKE fxparam_hoth_observation_tower_debris_trail_flt = {
    pPrio: 0, pProtected: false, pAttached: true, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f},
    sizeOfPool: 96, numParticlesMin: 50, numParticlesMax: 350, releasePerSecMin: 25.0f, releasePerSecMax: 25.0f, lightRadius: 0.0f,
    lightSetting: 0, emitRadiusMin: 0.0f, emitRadiusMax: 0.0f, emitAngleMin: 0.0f, emitAngleMax: 0.0f, emitOutwardOnly: 0,
    emitSpeedMin: 1.0f, emitSpeedMax: 4.0f, emitSizeMin: 3.0f, emitSizeMax: 3.0f, sizeSquishMin: 0.8f, sizeSquishMax: 1.2f, rotMinDPS: 12,
    rotMaxDPS: 20, fireAnimTimeScaleMin: 1.0f, fireAnimTimeScaleMax: 1.0f, fireSizeGrowMin: 0.0f, fireSizeGrowMax: 0.0f,
    fireTint: {{255, 230, 230, 255}, {230, 230, 230, 255}}, smokeAnimTimeScaleMin: 1.0f, smokeAnimTimeScaleMax: 1.0f,
    smokeSizeGrowMin: 0.4f, smokeSizeGrowMax: 0.8f, smokeSizeAscendMin: 0.0f, smokeSizeAscendMax: 0.0f,
    smokeTintS: {{120, 120, 120, 0}, {80, 80, 80, 0}}, smokeTintE: {{32, 32, 32, 0}, {0, 0, 0, 0}}, smokeTintSpeedMin: 6.0f,
    smokeTintSpeedMax: 6.0f, smokeAlphaMin: 128, smokeAlphaMax: 200, smokeAlphaFadeSpeedMin: 0.0f, smokeAlphaFadeSpeedMax: 0.0f,
    renderExploFirstFrame: 4.0f, renderExploTransitionFrame: 14.0f, renderExploLastFrame: 32.0f, renderSmokeTransitionScale: 0.7f,
};

const FXPARAM_ShapeDebris fxparam_hoth_observation_tower_debris_flt = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 25.0f, 1.0f},
    sizeOfPool: 100, usesSmallModels: 0, particleVolumeInM3: 0.005f, sizeUpscaleMax: 1.0f, minOf1perVolume: 0, size: 0.1f, sizeMinMul: 1, sizeMaxMul: 8, verticalBoostMin: 20.0f,
    verticalBoostMax: 40.0f, gravity: 60.0f, parentObjSpeedScale: 0.8f, speedMin: 40.0f, speedMax: 80.0f, lifeTimeMin: 8.0f, lifeTimeRndAdd: 16.0f,
    spinBySpeed: 0, spinDegPerSecMin: 200.0f, spinDegPerSecMax: 400.0f, unk_7c: 0, fireSmokeTrailPercentage: 10,
    fireSmokeParam: &fxparam_hoth_observation_tower_debris_trail_flt, fireTrailPercentage: 0, fireTrailParam: 0, smokeTrailPercentage: 0,
    smokeTrailParam: 0, fadeOutWhenLifeBelow: 0.5f, lightEmitterCollectRadius: 200.0f, speedDecayAfterTime: 100.0f,
    speedDecayUpToTime: 100.0f, speedDecayMinSpeedThreshold: 100.0f, speedDecayPerSecond: 0.1f, speedDecayGravAfterTime: 0.1f,
    speedDecayGravUpToTime: 30.0f, speedDecayGravMinSpeedThreshold: 20.0f, speedDecayGravPerSecond: 600.0f, collWith3do: false,
    bounceEvery: 1, minBounces: 1, maxBounces: 1, bounceFrictionScale: 0.1f, bounceSpinDecay: 0.9f, createMarks: true, markType: true, markScale: 1.0f,
    markColors: {{0, 0, 0, 150}, {0, 0, 0, 180}}, markDuration: 45.0f,
};

const FXPARAM_FireBurstShape fxparam_hoth_observation_tower_burst_flt = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    numberOfBurstMin: 20, numberOfBurstMax: 40, burstParam1: &fxparam_fire_burst_hoth_gen_flt01,
    burstParam2: &fxparam_fire_burst_hoth_gen_flt01, burstParam3: &fxparam_fire_burst_hoth_gen_flt02,
    burstParam4: &fxparam_fire_burst_hoth_gen_flt02, emitterSpeedMin: 40.0f, emitterSpeedMax: 80.0f, emitterGravity: 80.0f,
};

const FXPARAM_EXPLO_AT_OBJ_CENTER fxparam_hoth_observation_tower_explo_flt = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, -5.0f, 0.0f), pLocName: 0,
    atBSphereCenter: true, minCount: 10, maxCount: 12, minScatterRadiusScale: 0.2f, maxScatterRadiusScale: 0.4f, minDiameterScale: 5.0f,
    diameterRndAddScale: 1.0f, speedScale: 0.7f, speedScaleRndAdd: 20.0f, rotMinDPS: 12, rotMaxDPS: 20, startDelay: -0.1f,
    createLight: true, createDetail: false, createGlowSingle: true, createGlowEvery: false,
};

const FXPARAM_Smoke fxparam_hoth_turret_smoke_flt = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 25.0f, 1.0f}, lod: {{1000.0f, 1000.0f, 1000.0f}},
    startsAtHit: false, isUpright: 0, blend: true, additiveBlend: 0, sizeOfPool: 128, numParticles: 450, preRollSec: 1.0f, emitRadiusMin: 0.5f,
    emitRadiusMax: 0.5f, emitAngleMin: 0.0f, emitAngleMax: 13.0f, releasePerSec: 25.0f, releasePerSecVariation: 0.0f,
    releaseDecrease: 0.0f, releaseDecreaseVariation: 0.0f, lifeTime: 4.0f, lifeTimeVariation: 0.1f, size: 1.0f, sizeVariation: 0.5f,
    sizeScale: 0.0f, sizeScaleGrow: 3.0f, endSize: 1.8f, endSizeVariation: 0.1f, sizeSquish: 0.8f, unk_9c: 1.2f, speed: 2.0f, speedVariation: 0.9f,
    riseMin: 2.0f, riseMax: 5.0f, frameSpeed: 3.0f, frameSpeedVariation: 0.0f, rotMinDPS: 12, rotMaxDPS: 20, alphaDecrease: 60.0f, stopsLoopingEarly: 0,
    colors: {{32, 32, 32, 113}, {64, 64, 64, 144}}, withHeat: 0, useOffset: true, attachOffset: VEC3(0.0f, 0.0f, 0.0f), attachPartName: 0,
    attachToObject: true, stopsWithoutOwner: 1,
};

FxEvent vfx_hothgenerator_hit[] = {{"all", 0, true, {steps: vfx_default_hit_steps}}};

FxPart vfx_hothobservation_xplo_flight_parts[] = {
    {FX_SHAPE_DEBRIS, &fxparam_hoth_observation_tower_debris_flt},
    {FX_FIRE_BURST_SHAPE, &fxparam_hoth_observation_tower_burst_flt},
    {FX_EXPLO_AT_OBJ_CENTER, &fxparam_hoth_observation_tower_explo_flt},
    {FX_SCORCH_MARK, &fxparam_hoth_observation_tower_scorch_mark},
    {FX_SMOKE, &fxparam_hoth_turret_smoke_flt},
    {FX_LIST_END},
};

FxBranch vfx_hothobservation_xplo_flight_branches[] = {{0, FX_ALWAYS, vfx_hothobservation_xplo_flight_parts}};
FxGroup vfx_hothobservation_xplo_flight_group = {0, 1, vfx_hothobservation_xplo_flight_branches};

FxPart vfx_hothobservation_xplo_ground_parts[] = {
    {FX_SHAPE_DEBRIS, &fxparam_hoth_observation_tower_debris_grnd},
    {FX_FIRE_BURST_SHAPE, &fxparam_hoth_observation_tower_burst_grnd},
    {FX_EXPLO_AT_OBJ_CENTER, &fxparam_hoth_observation_tower_explo_grnd},
    {FX_SCORCH_MARK, &fxparam_hoth_observation_tower_scorch_mark},
    {FX_LIST_END},
};

FxBranch vfx_hothobservation_xplo_ground_branches[] = {{0, FX_ALWAYS, vfx_hothobservation_xplo_ground_parts}};
FxGroup vfx_hothobservation_xplo_ground_group = {0, 1, vfx_hothobservation_xplo_ground_branches};

FxStep vfx_hothobservation_xplo_steps[] = {
    FX_START_IF(FX_IN_FLIGHT, vfx_hothobservation_xplo_flight_group, vfx_hothobservation_xplo_ground_group),
    FX_STOP,
    FX_END,
};

FxEvent vfx_hothobservation_xplo[] = {{"all", 0, true, {steps: vfx_hothobservation_xplo_steps}}};

const FXPARAM_EXPLO_AT_OBJ_CENTER fxparam_hoth_crate_explo_grnd = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    atBSphereCenter: true, minCount: 2, maxCount: 3, minScatterRadiusScale: 0.0f, maxScatterRadiusScale: 0.0f, minDiameterScale: 10.0f,
    diameterRndAddScale: 1.0f, speedScale: 0.7f, speedScaleRndAdd: 140.0f, rotMinDPS: 12, rotMaxDPS: 20, startDelay: -0.1f,
    createLight: true, createDetail: false, createGlowSingle: true, createGlowEvery: false,
};

const FXPARAM_ScorchMark fxparam_crate_scorch_mark = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    type: 0, stMode: false, gndScaleXmin: 0.5f, gndScaleXmax: 0.5f, gndScaleZmin: 0.5f, gndScaleZmax: 0.5f, gndRaiseY: 0.1f,
    gndMinAlpha: 255, gndMaxAlpha: 255, gndColor: {0, 0, 0, 2}, gndLifeTime: 30.0f, fltScaleXmin: 6.0f, fltScaleXmax: 6.0f,
    fltScaleZmin: 7.4f, fltScaleZmax: 7.4f, fltRaiseY: 0.5f, fltMinAlpha: 255, fltMaxAlpha: 255, fltColor: {0, 0, 0, 0},
    fltLifeTime: 30.0f, maxRndRotate: 180.0f,
};

const FXPARAM_ShapeDebris fxparam_hoth_crate_debris_flt = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 5.0f, 1.0f},
    sizeOfPool: 16, usesSmallModels: 0, particleVolumeInM3: 0.005f, sizeUpscaleMax: 1.0f, minOf1perVolume: 0, size: 0.1f, sizeMinMul: 2, sizeMaxMul: 2, verticalBoostMin: 4.0f,
    verticalBoostMax: 6.0f, gravity: 10.0f, parentObjSpeedScale: 0.8f, speedMin: 2.0f, speedMax: 4.0f, lifeTimeMin: 8.0f, lifeTimeRndAdd: 16.0f,
    spinBySpeed: 0, spinDegPerSecMin: 200.0f, spinDegPerSecMax: 600.0f, unk_7c: 0, fireSmokeTrailPercentage: 0, fireSmokeParam: 0,
    fireTrailPercentage: 0, fireTrailParam: 0, smokeTrailPercentage: 0, smokeTrailParam: 0, fadeOutWhenLifeBelow: 0.5f,
    lightEmitterCollectRadius: 200.0f, speedDecayAfterTime: 100.0f, speedDecayUpToTime: 100.0f, speedDecayMinSpeedThreshold: 100.0f,
    speedDecayPerSecond: 0.1f, speedDecayGravAfterTime: 100.0f, speedDecayGravUpToTime: 100.0f, speedDecayGravMinSpeedThreshold: 15.0f,
    speedDecayGravPerSecond: 600.0f, collWith3do: false, bounceEvery: 1, minBounces: 1, maxBounces: 1, bounceFrictionScale: 0.1f,
    bounceSpinDecay: 0.9f, createMarks: true, markType: true, markScale: 1.0f, markColors: {{0, 0, 0, 120}, {0, 0, 0, 150}}, markDuration: 60.0f,
};

const FXPARAM_EXPLO_AT_OBJ_CENTER fxparam_hoth_crate_explo_flt = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    atBSphereCenter: true, minCount: 2, maxCount: 3, minScatterRadiusScale: 0.0f, maxScatterRadiusScale: 0.0f, minDiameterScale: 10.0f,
    diameterRndAddScale: 1.0f, speedScale: 1.6f, speedScaleRndAdd: 140.0f, rotMinDPS: 12, rotMaxDPS: 20, startDelay: -0.1f,
    createLight: true, createDetail: false, createGlowSingle: true, createGlowEvery: false,
};

FxPart vfx_hothcrate_xplo_flight_parts[] = {
    {FX_SHAPE_DEBRIS, &fxparam_hoth_crate_debris_flt},
    {FX_EXPLO_AT_OBJ_CENTER, &fxparam_hoth_crate_explo_flt},
    {FX_LIST_END},
};

FxBranch vfx_hothcrate_xplo_flight_branches[] = {{0, FX_ALWAYS, vfx_hothcrate_xplo_flight_parts}};
FxGroup vfx_hothcrate_xplo_flight_group = {0, 1, vfx_hothcrate_xplo_flight_branches};

FxPart vfx_hothcrate_xplo_ground_parts[] = {
    {FX_EXPLO_AT_OBJ_CENTER, &fxparam_hoth_crate_explo_grnd},
    {FX_SCORCH_MARK, &fxparam_crate_scorch_mark},
    {FX_LIST_END},
};

FxBranch vfx_hothcrate_xplo_ground_branches[] = {{0, FX_ALWAYS, vfx_hothcrate_xplo_ground_parts}};
FxGroup vfx_hothcrate_xplo_ground_group = {0, 1, vfx_hothcrate_xplo_ground_branches};

FxStep vfx_hothcrate_xplo_steps[] = {
    FX_START_IF(FX_IN_FLIGHT, vfx_hothcrate_xplo_flight_group, vfx_hothcrate_xplo_ground_group),
    FX_STOP,
    FX_END,
};

FxEvent vfx_hothcrate_xplo[] = {{"all", 0, true, {steps: vfx_hothcrate_xplo_steps}}};

const FXPARAM_ShapeDebris fxparam_hoth_turret_debris_grnd = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 18.0f, 1.0f},
    sizeOfPool: 32, usesSmallModels: 0, particleVolumeInM3: 0.005f, sizeUpscaleMax: 1.0f, minOf1perVolume: 1, size: 0.1f, sizeMinMul: 2, sizeMaxMul: 5, verticalBoostMin: 4.0f,
    verticalBoostMax: 60.0f, gravity: 90.0f, parentObjSpeedScale: 0.8f, speedMin: 2.0f, speedMax: 60.0f, lifeTimeMin: 8.0f, lifeTimeRndAdd: 16.0f,
    spinBySpeed: 0, spinDegPerSecMin: 200.0f, spinDegPerSecMax: 600.0f, unk_7c: 0, fireSmokeTrailPercentage: 0, fireSmokeParam: 0,
    fireTrailPercentage: 0, fireTrailParam: 0, smokeTrailPercentage: 0, smokeTrailParam: 0, fadeOutWhenLifeBelow: 0.5f,
    lightEmitterCollectRadius: 200.0f, speedDecayAfterTime: 100.0f, speedDecayUpToTime: 100.0f, speedDecayMinSpeedThreshold: 100.0f,
    speedDecayPerSecond: 0.1f, speedDecayGravAfterTime: 0.1f, speedDecayGravUpToTime: 100.0f, speedDecayGravMinSpeedThreshold: 20.0f,
    speedDecayGravPerSecond: 800.0f, collWith3do: false, bounceEvery: 1, minBounces: 1, maxBounces: 1, bounceFrictionScale: 0.1f,
    bounceSpinDecay: 0.9f, createMarks: true, markType: true, markScale: 1.0f, markColors: {{0, 0, 0, 120}, {0, 0, 0, 130}}, markDuration: 45.0f,
};

const FXPARAM_ScorchMark fxparam_hoth_turret_scorch_mark = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    type: 0, stMode: false, gndScaleXmin: 5.0f, gndScaleXmax: 7.0f, gndScaleZmin: 5.0f, gndScaleZmax: 7.0f, gndRaiseY: 0.1f,
    gndMinAlpha: 180, gndMaxAlpha: 200, gndColor: {54, 53, 53, 2}, gndLifeTime: 15.0f, fltScaleXmin: 6.0f, fltScaleXmax: 8.0f,
    fltScaleZmin: 6.0f, fltScaleZmax: 8.0f, fltRaiseY: 0.5f, fltMinAlpha: 180, fltMaxAlpha: 200, fltColor: {54, 53, 53, 2},
    fltLifeTime: 15.0f, maxRndRotate: 180.0f,
};

const FXPARAM_EXPLO_AT_OBJ_CENTER fxparam_hoth_turret_array_explo_inst = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    atBSphereCenter: false, minCount: 0, maxCount: 0, minScatterRadiusScale: 0.0f, maxScatterRadiusScale: 0.0f, minDiameterScale: 14.0f,
    diameterRndAddScale: 0.0f, speedScale: 1.5f, speedScaleRndAdd: 0.0f, rotMinDPS: 2, rotMaxDPS: 10, startDelay: -0.2f,
    createLight: false, createDetail: false, createGlowSingle: false, createGlowEvery: false,
};

const FXPARAM_EXPLO_ARRAY fxusrprm_hoth_turret_array_xplo = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 2.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f},
    numExplosMin: 5, numExplosMax: 5, releasePerSecMin: 20.0f, releasePerSecMax: 20.0f, exploParam: &fxparam_hoth_turret_array_explo_inst,
    emitterMoveDir: VEC3(0.0f, 25.0f, 0.0f), emitterGravity: 0.0f, smoke: 1, smkDiameter: 5.0f, smkDiameterAdd: 2.0f, smkGrowth: 1.0f,
    smkAniSpd: 2.0f, smkAniSpdAdd: 0.0f, smkStartFrm: 2.0f, smkDelay: 0.0f, smkFadeOut: 80.0f,
    smkColors: {{27, 27, 27, 16}, {35, 35, 35, 178}},
};

const FXPARAM_FIRE_SMOKE fxparam_hoth_turret_debris_trail_flt = {
    pPrio: 0, pProtected: false, pAttached: true, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 8.0f, 1.0f},
    sizeOfPool: 96, numParticlesMin: 50, numParticlesMax: 150, releasePerSecMin: 95.0f, releasePerSecMax: 110.0f, lightRadius: 15.0f,
    lightSetting: 0, emitRadiusMin: 0.0f, emitRadiusMax: 0.0f, emitAngleMin: 0.0f, emitAngleMax: 0.0f, emitOutwardOnly: 0,
    emitSpeedMin: 1.0f, emitSpeedMax: 1.0f, emitSizeMin: 1.0f, emitSizeMax: 1.0f, sizeSquishMin: 0.8f, sizeSquishMax: 1.0f, rotMinDPS: 12,
    rotMaxDPS: 20, fireAnimTimeScaleMin: 4.0f, fireAnimTimeScaleMax: 4.0f, fireSizeGrowMin: 0.0f, fireSizeGrowMax: 0.0f,
    fireTint: {{255, 230, 230, 255}, {230, 230, 230, 255}}, smokeAnimTimeScaleMin: 2.0f, smokeAnimTimeScaleMax: 2.0f,
    smokeSizeGrowMin: 0.0f, smokeSizeGrowMax: 4.0f, smokeSizeAscendMin: 0.0f, smokeSizeAscendMax: 0.0f,
    smokeTintS: {{120, 120, 120, 0}, {80, 80, 80, 0}}, smokeTintE: {{32, 32, 32, 0}, {0, 0, 0, 0}}, smokeTintSpeedMin: 6.0f,
    smokeTintSpeedMax: 6.0f, smokeAlphaMin: 64, smokeAlphaMax: 128, smokeAlphaFadeSpeedMin: 200.0f, smokeAlphaFadeSpeedMax: 300.0f,
    renderExploFirstFrame: 4.0f, renderExploTransitionFrame: 14.0f, renderExploLastFrame: 20.0f, renderSmokeTransitionScale: 0.7f,
};

const FXPARAM_ShapeDebris fxparam_hoth_turret_debris_flt = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 18.0f, 1.0f},
    sizeOfPool: 32, usesSmallModels: 0, particleVolumeInM3: 0.005f, sizeUpscaleMax: 1.0f, minOf1perVolume: 0, size: 0.1f, sizeMinMul: 5, sizeMaxMul: 11, verticalBoostMin: 4.0f,
    verticalBoostMax: 60.0f, gravity: 70.0f, parentObjSpeedScale: 0.8f, speedMin: 20.0f, speedMax: 150.0f, lifeTimeMin: 4.0f, lifeTimeRndAdd: 8.0f,
    spinBySpeed: 0, spinDegPerSecMin: 250.0f, spinDegPerSecMax: 450.0f, unk_7c: 0, fireSmokeTrailPercentage: 25,
    fireSmokeParam: &fxparam_hoth_turret_debris_trail_flt, fireTrailPercentage: 0, fireTrailParam: 0, smokeTrailPercentage: 0,
    smokeTrailParam: 0, fadeOutWhenLifeBelow: 0.5f, lightEmitterCollectRadius: 200.0f, speedDecayAfterTime: 100.0f,
    speedDecayUpToTime: 100.0f, speedDecayMinSpeedThreshold: 100.0f, speedDecayPerSecond: 0.1f, speedDecayGravAfterTime: 0.1f,
    speedDecayGravUpToTime: 100.0f, speedDecayGravMinSpeedThreshold: 20.0f, speedDecayGravPerSecond: 800.0f, collWith3do: false,
    bounceEvery: 1, minBounces: 1, maxBounces: 1, bounceFrictionScale: 0.1f, bounceSpinDecay: 0.9f, createMarks: true, markType: true, markScale: 1.0f,
    markColors: {{0, 0, 0, 120}, {0, 0, 0, 187}}, markDuration: 10.0f,
};

FxPart vfx_hothturret_xplo_flight_parts[] = {
    {FX_SHAPE_DEBRIS, &fxparam_hoth_turret_debris_flt},
    {FX_EXPLO_AT_OBJ_CENTER, &fxparam_hoth_crate_explo_flt},
    {FX_SCORCH_MARK, &fxparam_hoth_turret_scorch_mark},
    {FX_SMOKE, &fxparam_hoth_turret_smoke_flt},
    {FX_LIST_END},
};

FxBranch vfx_hothturret_xplo_flight_branches[] = {{0, FX_ALWAYS, vfx_hothturret_xplo_flight_parts}};
FxGroup vfx_hothturret_xplo_flight_group = {0, 1, vfx_hothturret_xplo_flight_branches};

FxPart vfx_hothturret_xplo_ground_parts[] = {
    {FX_SHAPE_DEBRIS, &fxparam_hoth_turret_debris_grnd},
    {FX_SCORCH_MARK, &fxparam_hoth_turret_scorch_mark},
    {FX_EXPLO_ARRAY, &fxusrprm_hoth_turret_array_xplo},
    {FX_LIST_END},
};

FxBranch vfx_hothturret_xplo_ground_branches[] = {{0, FX_ALWAYS, vfx_hothturret_xplo_ground_parts}};
FxGroup vfx_hothturret_xplo_ground_group = {0, 1, vfx_hothturret_xplo_ground_branches};

FxStep vfx_hothturret_xplo_steps[] = {
    FX_START_IF(FX_IN_FLIGHT, vfx_hothturret_xplo_flight_group, vfx_hothturret_xplo_ground_group),
    FX_STOP,
    FX_END,
};

FxEvent vfx_hothturret_xplo[] = {{"all", 0, true, {steps: vfx_hothturret_xplo_steps}}};

FxPart vfx_hothcannon_xplo_flight_parts[] = {
    {FX_EXPLO_AT_OBJ_CENTER, &fxparam_hoth_crate_explo_flt},
    {FX_SCORCH_MARK, &fxparam_hoth_turret_scorch_mark},
    {FX_LIST_END},
};

FxBranch vfx_hothcannon_xplo_flight_branches[] = {{0, FX_ALWAYS, vfx_hothcannon_xplo_flight_parts}};
FxGroup vfx_hothcannon_xplo_flight_group = {0, 1, vfx_hothcannon_xplo_flight_branches};

FxPart vfx_hothcannon_xplo_ground_parts[] = {
    {FX_EXPLO_AT_OBJ_CENTER, &fxparam_hoth_crate_explo_grnd},
    {FX_SCORCH_MARK, &fxparam_hoth_turret_scorch_mark},
    {FX_LIST_END},
};

FxBranch vfx_hothcannon_xplo_ground_branches[] = {{0, FX_ALWAYS, vfx_hothcannon_xplo_ground_parts}};
FxGroup vfx_hothcannon_xplo_ground_group = {0, 1, vfx_hothcannon_xplo_ground_branches};

FxStep vfx_hothcannon_xplo_steps[] = {
    FX_START_IF(FX_IN_FLIGHT, vfx_hothcannon_xplo_flight_group, vfx_hothcannon_xplo_ground_group),
    FX_STOP,
    FX_END,
};

FxEvent vfx_hothcannon_xplo[] = {{"all", 0, true, {steps: vfx_hothcannon_xplo_steps}}};

const FXPARAM_EXPLO_AT_OBJ_CENTER fxparam_yavin_light02_explo = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    atBSphereCenter: true, minCount: 6, maxCount: 6, minScatterRadiusScale: 0.2f, maxScatterRadiusScale: 0.9f, minDiameterScale: 5.0f,
    diameterRndAddScale: 1.0f, speedScale: 1.0f, speedScaleRndAdd: 1.0f, rotMinDPS: 12, rotMaxDPS: 20, startDelay: -0.1f,
    createLight: true, createDetail: false, createGlowSingle: true, createGlowEvery: false,
};

const FXPARAM_EXPLO_AT_OBJ_CENTER fxparam_yavin_light01_explo = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.7f, 0.0f), pLocName: 0,
    atBSphereCenter: true, minCount: 0, maxCount: 0, minScatterRadiusScale: 0.0f, maxScatterRadiusScale: 0.0f, minDiameterScale: 4.0f,
    diameterRndAddScale: 0.0f, speedScale: 2.0f, speedScaleRndAdd: -0.1f, rotMinDPS: 12, rotMaxDPS: 20, startDelay: 0.0f,
    createLight: true, createDetail: false, createGlowSingle: true, createGlowEvery: false,
};

const FXPARAM_FinalDebris fxparam_yavin_light01_debris = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 1.3f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 4.0f, 1.0f},
    sizeOfPool: 32, preRollSec: 0.0f, shapeDebris: false, numToEmitMin: 10, numToEmitMax: 10, releasePerSecMin: 0.0f,
    releasePerSecMax: 0.0f, emitRadiusMin: 0.0f, emitRadiusMax: 0.22f, emitHeightMin: 0.0f, emitHeightMax: 0.2f, emitOutwardOnly: true,
    particleVolumeInM3: 1.0f, sizeUpscaleMax: 1.0f, minOf1perVolume: true, subMatrixName: 0, size: 0.15f, sizeMinMul: 1, sizeMaxMul: 4,
    emitAngleMin: 45.0f, emitAngleMax: 45.0f, parentObjSpeedScale: 0.8f, speed: 2.0f, speedMinMul: 1, speedMaxMul: 4, lifeTimeMin: 10.0f,
    lifeTimeMax: 20.0f, spinBySpeedScale: 0.0f, spinDegPerSecMin: 300.0f, spinDegPerSecMax: 700.0f, gravity: 30.0f, verticalBoost: 0.0f,
    verticalBoostMinMul: 1, verticalBoostMaxMul: 1, speedDecayAfterTime: 0.1f, speedDecayUpToTime: 1.5f,
    speedDecayMinSpeedThreshold: 100.0f, speedDecayPerSecond: 400.0f, speedDecayGravAfterTime: 0.1f, speedDecayGravUpToTime: 1.5f,
    speedDecayGravMinSpeedThreshold: 10.0f, speedDecayGravPerSecond: 400.0f, fadeOutWhenLifeBelow: 0.5f, lightEmitterCollectRadius: 200.0f,
    Odds_MtlLrgRound: 0, Odds_MtlLrgTwist: 0, Odds_MtlSmlRound: 10, Odds_MtlSmlTwist: 0, Odds_StnSmlRound: 0, Odds_StnMedRound: 0,
    Odds_StnLrgRound: 0, collWith3do: false, bounceEvery: 1, minBounces: 2, maxBounces: 4, dieAfterBounce: false,
    bounceFrictionScale: 0.4f, bounceSpinDecay: 0.9f, triggerDefaultEvent: false, hitEventName: 0, createMarks: false, markType: 0,
    markScale: 0.5f, markColorA: {160, 160, 160, 200}, markColorB: {200, 200, 200, 200}, markDuration: 2.0f, enableTint: false,
    useHMapColorAtEmitPos: false, baseColor: {255, 255, 255, 255}, col_HUE_percentage: 0.01f, col_SAT_percentageMin: 0.1f,
    col_SAT_percentageMax: 0.1f, col_BRI_percentageMin: 0.05f, col_BRI_percentageMax: 0.05f, fireSmokeTrailPercentage: 0,
    fireSmokeParam: 0, fireTrailPercentage: 0, fireTrailParam: 0, smokeTrailPercentage: 0, smokeTrailParam: 0,
};

FxPart vfx_yavinlight1_xplo_parts[] = {
    {FX_EXPLO_AT_OBJ_CENTER, &fxparam_yavin_light01_explo},
    {FX_FINAL_DEBRIS, &fxparam_yavin_light01_debris},
    {FX_LIST_END},
};

FxBranch vfx_yavinlight1_xplo_branches[] = {{0, FX_ALWAYS, vfx_yavinlight1_xplo_parts}};
FxGroup vfx_yavinlight1_xplo_group = {0, 1, vfx_yavinlight1_xplo_branches};
FxEvent vfx_yavinlight1_xplo[] = {{"all", 0, false, {group: &vfx_yavinlight1_xplo_group}}};

FxPart vfx_yavinlight2_xplo_parts[] = {
    {FX_EXPLO_AT_OBJ_CENTER, &fxparam_yavin_light02_explo},
    {FX_LIST_END},
};

FxBranch vfx_yavinlight2_xplo_branches[] = {{0, FX_ALWAYS, vfx_yavinlight2_xplo_parts}};
FxGroup vfx_yavinlight2_xplo_group = {0, 1, vfx_yavinlight2_xplo_branches};
FxEvent vfx_yavinlight2_xplo[] = {{"all", 0, false, {group: &vfx_yavinlight2_xplo_group}}};

const FXPARAM_EXPLO_AT_OBJ_CENTER fxparam_omega4_xplocontainer_explo = {
    pPrio: 0, pProtected: false, pAttached: true, pOffset: VEC3(0.0f, 0.6f, 0.0f), pLocName: 0,
    atBSphereCenter: true, minCount: 4, maxCount: 4, minScatterRadiusScale: 0.5f, maxScatterRadiusScale: 0.8f, minDiameterScale: 5.0f,
    diameterRndAddScale: 3.0f, speedScale: 2.0f, speedScaleRndAdd: 0.0f, rotMinDPS: 6, rotMaxDPS: 10, startDelay: 0.0f, createLight: true,
    createDetail: true, createGlowSingle: true, createGlowEvery: false,
};

const FXPARAM_FIRE_SMOKE fxparam_omega3_xplocontainer_debris_fire_smoke = {
    pPrio: 0, pProtected: false, pAttached: true, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 10.0f, 1.0f},
    sizeOfPool: 80, numParticlesMin: 50, numParticlesMax: 350, releasePerSecMin: 150.0f, releasePerSecMax: 150.0f, lightRadius: 4.0f,
    lightSetting: 0, emitRadiusMin: 0.0f, emitRadiusMax: 0.0f, emitAngleMin: 0.0f, emitAngleMax: 0.0f, emitOutwardOnly: 0,
    emitSpeedMin: 3.0f, emitSpeedMax: 3.0f, emitSizeMin: 2.0f, emitSizeMax: 2.0f, sizeSquishMin: 0.8f, sizeSquishMax: 1.2f, rotMinDPS: 12,
    rotMaxDPS: 20, fireAnimTimeScaleMin: 3.0f, fireAnimTimeScaleMax: 3.0f, fireSizeGrowMin: 0.0f, fireSizeGrowMax: 0.0f,
    fireTint: {{255, 230, 230, 255}, {230, 230, 230, 255}}, smokeAnimTimeScaleMin: 2.0f, smokeAnimTimeScaleMax: 2.0f,
    smokeSizeGrowMin: 0.4f, smokeSizeGrowMax: 0.8f, smokeSizeAscendMin: 0.0f, smokeSizeAscendMax: 0.0f,
    smokeTintS: {{120, 120, 120, 0}, {80, 80, 80, 0}}, smokeTintE: {{32, 32, 32, 0}, {0, 0, 0, 0}}, smokeTintSpeedMin: 6.0f,
    smokeTintSpeedMax: 6.0f, smokeAlphaMin: 128, smokeAlphaMax: 200, smokeAlphaFadeSpeedMin: 200.0f, smokeAlphaFadeSpeedMax: 200.0f,
    renderExploFirstFrame: 4.0f, renderExploTransitionFrame: 14.0f, renderExploLastFrame: 32.0f, renderSmokeTransitionScale: 0.7f,
};

const FXPARAM_FinalDebris fxparam_omega4_xplocontainer_debris = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 50.0f, 1.0f},
    sizeOfPool: 48, preRollSec: 0.0f, shapeDebris: true, numToEmitMin: 32, numToEmitMax: 32, releasePerSecMin: 0.0f,
    releasePerSecMax: 0.0f, emitRadiusMin: 0.0f, emitRadiusMax: 1.0f, emitHeightMin: 0.0f, emitHeightMax: 0.0f, emitOutwardOnly: true,
    particleVolumeInM3: 0.1f, sizeUpscaleMax: 1.0f, minOf1perVolume: true, subMatrixName: 0, size: 0.4f, sizeMinMul: 2, sizeMaxMul: 6,
    emitAngleMin: 0.0f, emitAngleMax: 180.0f, parentObjSpeedScale: 0.6f, speed: 5.0f, speedMinMul: 1, speedMaxMul: 4, lifeTimeMin: 5.0f,
    lifeTimeMax: 15.0f, spinBySpeedScale: 0.0f, spinDegPerSecMin: 200.0f, spinDegPerSecMax: 600.0f, gravity: 40.0f, verticalBoost: 5.0f,
    verticalBoostMinMul: 1, verticalBoostMaxMul: 4, speedDecayAfterTime: 0.1f, speedDecayUpToTime: 1.5f,
    speedDecayMinSpeedThreshold: 100.0f, speedDecayPerSecond: 400.0f, speedDecayGravAfterTime: 0.1f, speedDecayGravUpToTime: 3.0f,
    speedDecayGravMinSpeedThreshold: 100.0f, speedDecayGravPerSecond: 400.0f, fadeOutWhenLifeBelow: 0.5f,
    lightEmitterCollectRadius: 200.0f, Odds_MtlLrgRound: 0, Odds_MtlLrgTwist: 0, Odds_MtlSmlRound: 10, Odds_MtlSmlTwist: 0,
    Odds_StnSmlRound: 0, Odds_StnMedRound: 10, Odds_StnLrgRound: 0, collWith3do: false, bounceEvery: 1, minBounces: 1, maxBounces: 3,
    dieAfterBounce: false, bounceFrictionScale: 0.6f, bounceSpinDecay: 0.9f, triggerDefaultEvent: false, hitEventName: 0,
    createMarks: true, markType: 0, markScale: 0.3f, markColorA: {49, 49, 49, 47}, markColorB: {40, 40, 40, 83}, markDuration: 20.0f,
    enableTint: false, useHMapColorAtEmitPos: false, baseColor: {255, 255, 255, 255}, col_HUE_percentage: 0.01f,
    col_SAT_percentageMin: 0.1f, col_SAT_percentageMax: 0.1f, col_BRI_percentageMin: 0.05f, col_BRI_percentageMax: 0.05f,
    fireSmokeTrailPercentage: 0, fireSmokeParam: &fxparam_omega3_xplocontainer_debris_fire_smoke, fireTrailPercentage: 0,
    fireTrailParam: 0, smokeTrailPercentage: 0, smokeTrailParam: 0,
};

FxPart vfx_omega4_xplocontainer_xplo_parts[] = {
    {FX_EXPLO_AT_OBJ_CENTER, &fxparam_omega4_xplocontainer_explo},
    {FX_FINAL_DEBRIS, &fxparam_omega4_xplocontainer_debris},
    {FX_LIST_END},
};

FxBranch vfx_omega4_xplocontainer_xplo_branches[] = {{0, FX_ALWAYS, vfx_omega4_xplocontainer_xplo_parts}};
FxGroup vfx_omega4_xplocontainer_xplo_group = {0, 1, vfx_omega4_xplocontainer_xplo_branches};
FxEvent vfx_omega4_xplocontainer_xplo[] = {{"all", 0, false, {group: &vfx_omega4_xplocontainer_xplo_group}}};

const FXPARAM_FIRE_SMOKE fxparam_o4_relay_dish_debris_fire_smoke = {
    pPrio: 0, pProtected: false, pAttached: true, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 25.0f, 1.0f},
    sizeOfPool: 80, numParticlesMin: 50, numParticlesMax: 350, releasePerSecMin: 80.0f, releasePerSecMax: 80.0f, lightRadius: 4.0f,
    lightSetting: 0, emitRadiusMin: 0.0f, emitRadiusMax: 0.0f, emitAngleMin: 0.0f, emitAngleMax: 0.0f, emitOutwardOnly: 0,
    emitSpeedMin: 3.0f, emitSpeedMax: 3.0f, emitSizeMin: 10.0f, emitSizeMax: 14.0f, sizeSquishMin: 0.8f, sizeSquishMax: 1.2f,
    rotMinDPS: 12, rotMaxDPS: 20, fireAnimTimeScaleMin: 2.0f, fireAnimTimeScaleMax: 2.0f, fireSizeGrowMin: 0.0f, fireSizeGrowMax: 0.0f,
    fireTint: {{255, 230, 230, 255}, {230, 230, 230, 255}}, smokeAnimTimeScaleMin: 2.0f, smokeAnimTimeScaleMax: 2.0f,
    smokeSizeGrowMin: 0.4f, smokeSizeGrowMax: 0.8f, smokeSizeAscendMin: 0.0f, smokeSizeAscendMax: 0.0f,
    smokeTintS: {{120, 120, 120, 0}, {80, 80, 80, 0}}, smokeTintE: {{32, 32, 32, 0}, {0, 0, 0, 0}}, smokeTintSpeedMin: 6.0f,
    smokeTintSpeedMax: 6.0f, smokeAlphaMin: 128, smokeAlphaMax: 200, smokeAlphaFadeSpeedMin: 200.0f, smokeAlphaFadeSpeedMax: 200.0f,
    renderExploFirstFrame: 4.0f, renderExploTransitionFrame: 14.0f, renderExploLastFrame: 32.0f, renderSmokeTransitionScale: 0.7f,
};

const FXPARAM_FinalDebris fxparam_o4_relay_dish_debris = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 70.0f, 1.0f},
    sizeOfPool: 96, preRollSec: 0.0f, shapeDebris: true, numToEmitMin: 10, numToEmitMax: 10, releasePerSecMin: 0.0f,
    releasePerSecMax: 0.0f, emitRadiusMin: 0.0f, emitRadiusMax: 1.0f, emitHeightMin: 0.0f, emitHeightMax: 0.0f, emitOutwardOnly: true,
    particleVolumeInM3: 0.01f, sizeUpscaleMax: 1.0f, minOf1perVolume: true, subMatrixName: 0, size: 1.4f, sizeMinMul: 3, sizeMaxMul: 6,
    emitAngleMin: 0.0f, emitAngleMax: 180.0f, parentObjSpeedScale: 0.0f, speed: 30.0f, speedMinMul: 4, speedMaxMul: 8, lifeTimeMin: 5.0f,
    lifeTimeMax: 15.0f, spinBySpeedScale: 0.0f, spinDegPerSecMin: 200.0f, spinDegPerSecMax: 600.0f, gravity: 140.0f, verticalBoost: 40.0f,
    verticalBoostMinMul: 4, verticalBoostMaxMul: 6, speedDecayAfterTime: 0.1f, speedDecayUpToTime: 1.5f,
    speedDecayMinSpeedThreshold: 100.0f, speedDecayPerSecond: 400.0f, speedDecayGravAfterTime: 0.1f, speedDecayGravUpToTime: 0.5f,
    speedDecayGravMinSpeedThreshold: 100.0f, speedDecayGravPerSecond: 500.0f, fadeOutWhenLifeBelow: 0.5f,
    lightEmitterCollectRadius: 200.0f, Odds_MtlLrgRound: 15, Odds_MtlLrgTwist: 5, Odds_MtlSmlRound: 10, Odds_MtlSmlTwist: 5,
    Odds_StnSmlRound: 0, Odds_StnMedRound: 0, Odds_StnLrgRound: 0, collWith3do: false, bounceEvery: 8, minBounces: 1, maxBounces: 1,
    dieAfterBounce: false, bounceFrictionScale: 0.2f, bounceSpinDecay: 0.9f, triggerDefaultEvent: false, hitEventName: 0,
    createMarks: true, markType: 0, markScale: 1.0f, markColorA: {49, 49, 49, 47}, markColorB: {40, 40, 40, 83}, markDuration: 20.0f,
    enableTint: false, useHMapColorAtEmitPos: false, baseColor: {255, 255, 255, 255}, col_HUE_percentage: 0.01f,
    col_SAT_percentageMin: 0.1f, col_SAT_percentageMax: 0.1f, col_BRI_percentageMin: 0.05f, col_BRI_percentageMax: 0.05f,
    fireSmokeTrailPercentage: 25, fireSmokeParam: &fxparam_o4_relay_dish_debris_fire_smoke, fireTrailPercentage: 0, fireTrailParam: 0,
    smokeTrailPercentage: 0, smokeTrailParam: 0,
};

const FXPARAM_FIRE_SMOKE fxparam_o4_relay_dish_fire_smoke = {
    pPrio: 0, pProtected: true, pAttached: false, pOffset: VEC3(0.0f, 30.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 130.0f, 0.0f), 150.0f, 1.0f},
    sizeOfPool: 48, numParticlesMin: -1, numParticlesMax: 0, releasePerSecMin: 20.0f, releasePerSecMax: 20.0f, lightRadius: 0.0f,
    lightSetting: 0, emitRadiusMin: 5.0f, emitRadiusMax: 30.0f, emitAngleMin: 2.0f, emitAngleMax: 14.0f, emitOutwardOnly: 1,
    emitSpeedMin: 90.0f, emitSpeedMax: 90.0f, emitSizeMin: 80.0f, emitSizeMax: 80.0f, sizeSquishMin: 0.8f, sizeSquishMax: 1.2f,
    rotMinDPS: 12, rotMaxDPS: 20, fireAnimTimeScaleMin: 0.4f, fireAnimTimeScaleMax: 0.4f, fireSizeGrowMin: 10.0f, fireSizeGrowMax: 10.0f,
    fireTint: {{255, 255, 255, 0}, {255, 255, 255, 0}}, smokeAnimTimeScaleMin: 0.8f, smokeAnimTimeScaleMax: 0.8f, smokeSizeGrowMin: 20.0f,
    smokeSizeGrowMax: 20.0f, smokeSizeAscendMin: 10.0f, smokeSizeAscendMax: 10.0f, smokeTintS: {{115, 23, 47, 0}, {121, 43, 5, 0}},
    smokeTintE: {{0, 0, 0, 0}, {0, 0, 0, 0}}, smokeTintSpeedMin: 2.0f, smokeTintSpeedMax: 2.0f, smokeAlphaMin: 128, smokeAlphaMax: 200,
    smokeAlphaFadeSpeedMin: 0.0f, smokeAlphaFadeSpeedMax: 0.0f, renderExploFirstFrame: 4.0f, renderExploTransitionFrame: 18.0f,
    renderExploLastFrame: 32.0f, renderSmokeTransitionScale: 0.5f,
};

FxPart vfx_omega4_relaydish_xplo_parts[] = {
    {FX_FINAL_DEBRIS, &fxparam_o4_relay_dish_debris},
    {FX_FIRE_SMOKE, &fxparam_o4_relay_dish_fire_smoke},
    {FX_LIST_END},
};

FxBranch vfx_omega4_relaydish_xplo_branches[] = {{0, FX_ALWAYS, vfx_omega4_relaydish_xplo_parts}};
FxGroup vfx_omega4_relaydish_xplo_group = {0, 1, vfx_omega4_relaydish_xplo_branches};
FxEvent vfx_omega4_relaydish_xplo[] = {{"all", 0, false, {group: &vfx_omega4_relaydish_xplo_group}}};

const FXPARAM_FIRE_SMOKE fxparam_o4_turbine_explo_debris_fire_smoke = {
    pPrio: 0, pProtected: false, pAttached: true, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 10.0f, 1.0f},
    sizeOfPool: 80, numParticlesMin: 50, numParticlesMax: 350, releasePerSecMin: 150.0f, releasePerSecMax: 150.0f, lightRadius: 4.0f,
    lightSetting: 0, emitRadiusMin: 0.0f, emitRadiusMax: 0.0f, emitAngleMin: 0.0f, emitAngleMax: 0.0f, emitOutwardOnly: 0,
    emitSpeedMin: 3.0f, emitSpeedMax: 3.0f, emitSizeMin: 2.0f, emitSizeMax: 2.0f, sizeSquishMin: 0.8f, sizeSquishMax: 1.2f, rotMinDPS: 12,
    rotMaxDPS: 20, fireAnimTimeScaleMin: 3.0f, fireAnimTimeScaleMax: 3.0f, fireSizeGrowMin: 0.0f, fireSizeGrowMax: 0.0f,
    fireTint: {{255, 230, 230, 255}, {230, 230, 230, 255}}, smokeAnimTimeScaleMin: 2.0f, smokeAnimTimeScaleMax: 2.0f,
    smokeSizeGrowMin: 0.4f, smokeSizeGrowMax: 0.8f, smokeSizeAscendMin: 0.0f, smokeSizeAscendMax: 0.0f,
    smokeTintS: {{120, 120, 120, 0}, {80, 80, 80, 0}}, smokeTintE: {{32, 32, 32, 0}, {0, 0, 0, 0}}, smokeTintSpeedMin: 6.0f,
    smokeTintSpeedMax: 6.0f, smokeAlphaMin: 128, smokeAlphaMax: 200, smokeAlphaFadeSpeedMin: 200.0f, smokeAlphaFadeSpeedMax: 200.0f,
    renderExploFirstFrame: 4.0f, renderExploTransitionFrame: 14.0f, renderExploLastFrame: 32.0f, renderSmokeTransitionScale: 0.7f,
};

const FXPARAM_FIRE_SMOKE fxparam_o4_turbine_explo_debris_fire_smoke2 = {
    pPrio: 0, pProtected: false, pAttached: true, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 10.0f, 1.0f},
    sizeOfPool: 80, numParticlesMin: 50, numParticlesMax: 350, releasePerSecMin: 150.0f, releasePerSecMax: 150.0f, lightRadius: 4.0f,
    lightSetting: 0, emitRadiusMin: 0.0f, emitRadiusMax: 0.0f, emitAngleMin: 0.0f, emitAngleMax: 0.0f, emitOutwardOnly: 0,
    emitSpeedMin: 3.0f, emitSpeedMax: 3.0f, emitSizeMin: 3.0f, emitSizeMax: 3.0f, sizeSquishMin: 0.8f, sizeSquishMax: 1.2f, rotMinDPS: 12,
    rotMaxDPS: 20, fireAnimTimeScaleMin: 3.0f, fireAnimTimeScaleMax: 3.0f, fireSizeGrowMin: 0.0f, fireSizeGrowMax: 0.0f,
    fireTint: {{255, 230, 230, 255}, {230, 230, 230, 255}}, smokeAnimTimeScaleMin: 2.0f, smokeAnimTimeScaleMax: 2.0f,
    smokeSizeGrowMin: 0.4f, smokeSizeGrowMax: 0.8f, smokeSizeAscendMin: 0.0f, smokeSizeAscendMax: 0.0f,
    smokeTintS: {{120, 120, 120, 0}, {80, 80, 80, 0}}, smokeTintE: {{32, 32, 32, 0}, {0, 0, 0, 0}}, smokeTintSpeedMin: 6.0f,
    smokeTintSpeedMax: 6.0f, smokeAlphaMin: 128, smokeAlphaMax: 200, smokeAlphaFadeSpeedMin: 200.0f, smokeAlphaFadeSpeedMax: 200.0f,
    renderExploFirstFrame: 4.0f, renderExploTransitionFrame: 14.0f, renderExploLastFrame: 32.0f, renderSmokeTransitionScale: 0.7f,
};

const FXPARAM_FIRE_SMOKE fxparam_o4_turbine_explo_debris_fire_smoke3 = {
    pPrio: 0, pProtected: false, pAttached: true, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 10.0f, 1.0f},
    sizeOfPool: 80, numParticlesMin: 50, numParticlesMax: 350, releasePerSecMin: 150.0f, releasePerSecMax: 150.0f, lightRadius: 4.0f,
    lightSetting: 0, emitRadiusMin: 0.0f, emitRadiusMax: 0.0f, emitAngleMin: 0.0f, emitAngleMax: 0.0f, emitOutwardOnly: 0,
    emitSpeedMin: 3.0f, emitSpeedMax: 3.0f, emitSizeMin: 2.0f, emitSizeMax: 4.0f, sizeSquishMin: 0.8f, sizeSquishMax: 1.2f, rotMinDPS: 12,
    rotMaxDPS: 20, fireAnimTimeScaleMin: 3.0f, fireAnimTimeScaleMax: 3.0f, fireSizeGrowMin: 0.0f, fireSizeGrowMax: 0.0f,
    fireTint: {{255, 230, 230, 255}, {230, 230, 230, 255}}, smokeAnimTimeScaleMin: 2.0f, smokeAnimTimeScaleMax: 2.0f,
    smokeSizeGrowMin: 0.4f, smokeSizeGrowMax: 0.8f, smokeSizeAscendMin: 0.0f, smokeSizeAscendMax: 0.0f,
    smokeTintS: {{120, 120, 120, 0}, {80, 80, 80, 0}}, smokeTintE: {{32, 32, 32, 0}, {0, 0, 0, 0}}, smokeTintSpeedMin: 6.0f,
    smokeTintSpeedMax: 6.0f, smokeAlphaMin: 128, smokeAlphaMax: 200, smokeAlphaFadeSpeedMin: 200.0f, smokeAlphaFadeSpeedMax: 200.0f,
    renderExploFirstFrame: 4.0f, renderExploTransitionFrame: 14.0f, renderExploLastFrame: 32.0f, renderSmokeTransitionScale: 0.7f,
};

const void *o4_turbine_s_debris_choices[] = {
    &fxparam_o4_turbine_explo_debris_fire_smoke, &fxparam_o4_turbine_explo_debris_fire_smoke2,
    &fxparam_o4_turbine_explo_debris_fire_smoke3,
};

FxChoice o4_turbine_s_debris_choice = {3, 0, 0, o4_turbine_s_debris_choices};

const FXPARAM_FireBurst fxparam_o4_turbine_explo_debris_fire = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f}, lod: {{200.0f, 400.0f, 700.0f}},
    sizeOfPool: 32, numParticlesMin: -1, numParticlesMax: 0, releasePerSecMin: 80.0f, releasePerSecMax: 80.0f, emitSpeedMin: 0.0f,
    emitSpeedMax: 0.0f, animTimeScaleMin: 3.0f, animTimeScaleMax: 4.0f, emitSizeMin: 2.0f, emitSizeMax: 3.0f, sizeGrowMin: 0.0f,
    sizeGrowMax: 0.0f, sizeSquishMin: 0.8f, sizeSquishMax: 1.2f, rotMinDPS: 12, rotMaxDPS: 20, emitRadiusMin: 0.0f, emitRadiusMax: 0.0f,
    emitAngleMin: 0.0f, emitAngleMax: 0.0f, emitOutwardOnly: 0, attached: 0, lightRadius: 20.0f, lightSetting: 0,
    emitterMoveDir: VEC3(0.0f, 0.0f, 0.0f), offsetVector: VEC3(0.0f, 0.0f, 0.0f), enableTint: 0, tint: {{0, 0, 0, 0}, {0, 0, 0, 0}},
};

const FXPARAM_EXPLO_CLUSTER fxparam_o4_turbine_s_explo = {
    pPrio: 0, pProtected: false, pAttached: true, pOffset: VEC3(0.0f, 9.0f, -20.0f), pLocName: 0,
    useObjPos: true, useClsnP: false, useObjBSphere: false, usePropertyName: 0, minCount: 8, maxCount: 10, radius: 1.0f, radiusMinMul: 5,
    radiusMaxMul: 15, scatterShape: VEC3(1.0f, 1.0f, 1.0f), useUpperSphereHalfOnly: false, sizeRadRelative: false, size: 2.0f,
    sizeMinMul: 6, sizeMaxMul: 10, animSpeed: 5.0f, animSpeedMinMul: 8, animSpeedMaxMul: 12, rotate: 5.0f, rotateMinMul: 1,
    rotateMaxMul: 3, rndDelay: 0.0f, rndDelayMinMul: 1, rndDelayMaxMul: 1, firstAtCenter: true, firstExtraScale: 3.0f,
    firstFrameOffset: 0.0f, firstDisplace: VEC3(0.0f, 0.0f, 0.0f), createLight: true, createLightEvery: true, createDetail: true,
    createDetailEvery: false, createGlow: true, createGlowEvery: false, glowScale: 4.0f,
};

const FXPARAM_Shocksphere fxparam_o4_turbine_s_shk_sphere = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 9.0f, -25.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f},
    useObjectShape: 0, expandRetract: 1, atBSphereCenter: 0, alwaysUpright: 0, startShape: VEC3(1.0f, 1.0f, 1.0f),
    endShape: VEC3(1.0f, 1.0f, 1.0f), startSizeMin: 10.0f, startSizeMax: 10.0f, endSizeMin: 30.0f, endSizeMax: 30.0f, timeMin: 0.2f,
    timeMax: 0.2f, timeAlphaFadeStart: 0.6f, timeIntoScale: 0.0f, attach2Object: 0, customTint: 0, tintIsRange: 0, alternateTexture: 0,
    tintA: {255, 255, 255, 200}, tintB: {255, 255, 255, 150}, spinMajorAxisOnly: 0, minSpinDeg: 300.0f, maxSpinDeg: 500.0f,
    dirAndSpeed: VEC3(0.0f, 0.0f, 0.0f),
};

const FXPARAM_FinalDebris fxparam_o4_turbine_s_debris = {
    pPrio: 0, pProtected: true, pAttached: false, pOffset: VEC3(0.0f, 9.0f, -25.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f},
    sizeOfPool: 96, preRollSec: 0.0f, shapeDebris: false, numToEmitMin: 96, numToEmitMax: 96, releasePerSecMin: 1000.0f,
    releasePerSecMax: 1000.0f, emitRadiusMin: 0.0f, emitRadiusMax: 10.0f, emitHeightMin: 0.0f, emitHeightMax: 10.0f, emitOutwardOnly: true,
    particleVolumeInM3: 0.01f, sizeUpscaleMax: 1.0f, minOf1perVolume: true, subMatrixName: 0, size: 0.5f, sizeMinMul: 4, sizeMaxMul: 10,
    emitAngleMin: 0.0f, emitAngleMax: 110.0f, parentObjSpeedScale: 0.0f, speed: 10.0f, speedMinMul: 4, speedMaxMul: 8, lifeTimeMin: 15.0f,
    lifeTimeMax: 15.0f, spinBySpeedScale: 10.0f, spinDegPerSecMin: 0.0f, spinDegPerSecMax: 0.0f, gravity: 50.0f, verticalBoost: 1.0f,
    verticalBoostMinMul: 0, verticalBoostMaxMul: 0, speedDecayAfterTime: 0.1f, speedDecayUpToTime: 1.5f,
    speedDecayMinSpeedThreshold: 100.0f, speedDecayPerSecond: 400.0f, speedDecayGravAfterTime: 0.1f, speedDecayGravUpToTime: 0.5f,
    speedDecayGravMinSpeedThreshold: 100.0f, speedDecayGravPerSecond: 500.0f, fadeOutWhenLifeBelow: 0.5f, lightEmitterCollectRadius: 50.0f,
    Odds_MtlLrgRound: 15, Odds_MtlLrgTwist: 5, Odds_MtlSmlRound: 10, Odds_MtlSmlTwist: 5, Odds_StnSmlRound: 0, Odds_StnMedRound: 0,
    Odds_StnLrgRound: 5, collWith3do: true, bounceEvery: 3, minBounces: 3, maxBounces: 3, dieAfterBounce: false, bounceFrictionScale: 0.2f,
    bounceSpinDecay: 0.9f, triggerDefaultEvent: false, hitEventName: 0, createMarks: false, markType: 0, markScale: 1.0f,
    markColorA: {49, 49, 49, 47}, markColorB: {40, 40, 40, 83}, markDuration: 20.0f, enableTint: false, useHMapColorAtEmitPos: false,
    baseColor: {255, 255, 255, 255}, col_HUE_percentage: 0.01f, col_SAT_percentageMin: 0.1f, col_SAT_percentageMax: 0.1f,
    col_BRI_percentageMin: 0.05f, col_BRI_percentageMax: 0.05f, fireSmokeTrailPercentage: 25,
    fireSmokeParam: FX_ONE_OF(o4_turbine_s_debris_choice), fireTrailPercentage: 50, fireTrailParam: &fxparam_o4_turbine_explo_debris_fire,
    smokeTrailPercentage: 0, smokeTrailParam: 0,
};

const FXPARAM_FinalDebris fxparam_o4_turbine_s_debris_vert = {
    pPrio: 0, pProtected: true, pAttached: false, pOffset: VEC3(0.0f, 9.0f, -25.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f},
    sizeOfPool: 256, preRollSec: 0.0f, shapeDebris: false, numToEmitMin: 256, numToEmitMax: 256, releasePerSecMin: 100000.0f,
    releasePerSecMax: 100000.0f, emitRadiusMin: 0.0f, emitRadiusMax: 4.0f, emitHeightMin: 0.0f, emitHeightMax: -250.0f,
    emitOutwardOnly: false, particleVolumeInM3: 0.01f, sizeUpscaleMax: 1.0f, minOf1perVolume: true, subMatrixName: 0, size: 0.5f,
    sizeMinMul: 4, sizeMaxMul: 15, emitAngleMin: 90.0f, emitAngleMax: 180.0f, parentObjSpeedScale: 0.0f, speed: 1.0f, speedMinMul: 1,
    speedMaxMul: 20, lifeTimeMin: 15.0f, lifeTimeMax: 15.0f, spinBySpeedScale: 10.0f, spinDegPerSecMin: 0.0f, spinDegPerSecMax: 0.0f,
    gravity: 50.0f, verticalBoost: 0.0f, verticalBoostMinMul: 0, verticalBoostMaxMul: 0, speedDecayAfterTime: 0.1f,
    speedDecayUpToTime: 1.5f, speedDecayMinSpeedThreshold: 100.0f, speedDecayPerSecond: 400.0f, speedDecayGravAfterTime: 0.1f,
    speedDecayGravUpToTime: 0.5f, speedDecayGravMinSpeedThreshold: 100.0f, speedDecayGravPerSecond: 500.0f, fadeOutWhenLifeBelow: 0.5f,
    lightEmitterCollectRadius: 50.0f, Odds_MtlLrgRound: 0, Odds_MtlLrgTwist: 0, Odds_MtlSmlRound: 0, Odds_MtlSmlTwist: 10,
    Odds_StnSmlRound: 0, Odds_StnMedRound: 0, Odds_StnLrgRound: 0, collWith3do: false, bounceEvery: 0, minBounces: 0, maxBounces: 0,
    dieAfterBounce: false, bounceFrictionScale: 0.2f, bounceSpinDecay: 0.9f, triggerDefaultEvent: false, hitEventName: 0,
    createMarks: false, markType: 0, markScale: 1.0f, markColorA: {49, 49, 49, 47}, markColorB: {40, 40, 40, 83}, markDuration: 20.0f,
    enableTint: false, useHMapColorAtEmitPos: false, baseColor: {255, 255, 255, 255}, col_HUE_percentage: 0.01f,
    col_SAT_percentageMin: 0.1f, col_SAT_percentageMax: 0.1f, col_BRI_percentageMin: 0.05f, col_BRI_percentageMax: 0.05f,
    fireSmokeTrailPercentage: 0, fireSmokeParam: 0, fireTrailPercentage: 0, fireTrailParam: 0, smokeTrailPercentage: 0, smokeTrailParam: 0,
};

const FXPARAM_FIRE_SMOKE fxparam_o4_turbine_s_fire_smoke = {
    pPrio: 0, pProtected: true, pAttached: false, pOffset: VEC3(0.0f, 9.0f, -25.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f},
    sizeOfPool: 48, numParticlesMin: -1, numParticlesMax: 0, releasePerSecMin: 16.0f, releasePerSecMax: 16.0f, lightRadius: 40.0f,
    lightSetting: 0, emitRadiusMin: 0.0f, emitRadiusMax: 2.0f, emitAngleMin: 2.0f, emitAngleMax: 8.0f, emitOutwardOnly: 0,
    emitSpeedMin: 6.0f, emitSpeedMax: 12.0f, emitSizeMin: 10.0f, emitSizeMax: 14.0f, sizeSquishMin: 0.8f, sizeSquishMax: 1.2f,
    rotMinDPS: 12, rotMaxDPS: 20, fireAnimTimeScaleMin: 0.4f, fireAnimTimeScaleMax: 0.6f, fireSizeGrowMin: 0.0f, fireSizeGrowMax: 0.0f,
    fireTint: {{255, 230, 230, 255}, {230, 230, 230, 255}}, smokeAnimTimeScaleMin: 0.4f, smokeAnimTimeScaleMax: 0.4f,
    smokeSizeGrowMin: 1.0f, smokeSizeGrowMax: 1.5f, smokeSizeAscendMin: 1.0f, smokeSizeAscendMax: 2.0f,
    smokeTintS: {{120, 120, 120, 200}, {80, 80, 80, 255}}, smokeTintE: {{32, 32, 32, 32}, {0, 0, 0, 48}}, smokeTintSpeedMin: 6.0f,
    smokeTintSpeedMax: 6.0f, smokeAlphaMin: 200, smokeAlphaMax: 255, smokeAlphaFadeSpeedMin: 30.0f, smokeAlphaFadeSpeedMax: 30.0f,
    renderExploFirstFrame: 4.0f, renderExploTransitionFrame: 14.0f, renderExploLastFrame: 32.0f, renderSmokeTransitionScale: 0.7f,
};

FxPart vfx_omega4_turbine_s_xplo_parts[] = {
    {FX_SHOCKSPHERE, &fxparam_o4_turbine_s_shk_sphere},
    {FX_FINAL_DEBRIS, &fxparam_o4_turbine_s_debris_vert},
    {FX_FINAL_DEBRIS, &fxparam_o4_turbine_s_debris},
    {FX_FIRE_SMOKE, &fxparam_o4_turbine_s_fire_smoke},
    {FX_EXPLO_CLUSTER, &fxparam_o4_turbine_s_explo},
    {FX_LIST_END},
};

FxBranch vfx_omega4_turbine_s_xplo_branches[] = {{0, FX_ALWAYS, vfx_omega4_turbine_s_xplo_parts}};
FxGroup vfx_omega4_turbine_s_xplo_group = {0, 1, vfx_omega4_turbine_s_xplo_branches};
FxEvent vfx_omega4_turbine_s_xplo[] = {{"all", 0, false, {group: &vfx_omega4_turbine_s_xplo_group}}};

const FXPARAM_EXPLO_CLUSTER fxparam_o4_turbine_m_explo = {
    pPrio: 0, pProtected: false, pAttached: true, pOffset: VEC3(0.0f, 9.0f, -40.0f), pLocName: 0,
    useObjPos: true, useClsnP: false, useObjBSphere: false, usePropertyName: 0, minCount: 8, maxCount: 10, radius: 1.0f, radiusMinMul: 5,
    radiusMaxMul: 15, scatterShape: VEC3(1.0f, 1.0f, 1.0f), useUpperSphereHalfOnly: false, sizeRadRelative: false, size: 2.0f,
    sizeMinMul: 6, sizeMaxMul: 10, animSpeed: 5.0f, animSpeedMinMul: 8, animSpeedMaxMul: 12, rotate: 5.0f, rotateMinMul: 1,
    rotateMaxMul: 3, rndDelay: 0.0f, rndDelayMinMul: 1, rndDelayMaxMul: 1, firstAtCenter: true, firstExtraScale: 3.0f,
    firstFrameOffset: 0.0f, firstDisplace: VEC3(0.0f, 0.0f, 0.0f), createLight: true, createLightEvery: true, createDetail: true,
    createDetailEvery: false, createGlow: true, createGlowEvery: false, glowScale: 4.0f,
};

const FXPARAM_Shocksphere fxparam_o4_turbine_m_shk_sphere = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 9.0f, -40.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f},
    useObjectShape: 0, expandRetract: 1, atBSphereCenter: 0, alwaysUpright: 0, startShape: VEC3(1.0f, 1.0f, 1.0f),
    endShape: VEC3(1.0f, 1.0f, 1.0f), startSizeMin: 10.0f, startSizeMax: 10.0f, endSizeMin: 30.0f, endSizeMax: 30.0f, timeMin: 0.2f,
    timeMax: 0.2f, timeAlphaFadeStart: 0.6f, timeIntoScale: 0.0f, attach2Object: 0, customTint: 0, tintIsRange: 0, alternateTexture: 0,
    tintA: {255, 255, 255, 200}, tintB: {255, 255, 255, 150}, spinMajorAxisOnly: 0, minSpinDeg: 300.0f, maxSpinDeg: 500.0f,
    dirAndSpeed: VEC3(0.0f, 0.0f, 0.0f),
};

const FXPARAM_FinalDebris fxparam_o4_turbine_m_debris = {
    pPrio: 0, pProtected: true, pAttached: false, pOffset: VEC3(0.0f, 9.0f, -40.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f},
    sizeOfPool: 96, preRollSec: 0.0f, shapeDebris: false, numToEmitMin: 96, numToEmitMax: 96, releasePerSecMin: 1000.0f,
    releasePerSecMax: 1000.0f, emitRadiusMin: 0.0f, emitRadiusMax: 10.0f, emitHeightMin: 0.0f, emitHeightMax: 10.0f, emitOutwardOnly: true,
    particleVolumeInM3: 0.01f, sizeUpscaleMax: 1.0f, minOf1perVolume: true, subMatrixName: 0, size: 0.5f, sizeMinMul: 4, sizeMaxMul: 10,
    emitAngleMin: 0.0f, emitAngleMax: 110.0f, parentObjSpeedScale: 0.0f, speed: 10.0f, speedMinMul: 4, speedMaxMul: 8, lifeTimeMin: 15.0f,
    lifeTimeMax: 15.0f, spinBySpeedScale: 10.0f, spinDegPerSecMin: 0.0f, spinDegPerSecMax: 0.0f, gravity: 50.0f, verticalBoost: 1.0f,
    verticalBoostMinMul: 0, verticalBoostMaxMul: 0, speedDecayAfterTime: 0.1f, speedDecayUpToTime: 1.5f,
    speedDecayMinSpeedThreshold: 100.0f, speedDecayPerSecond: 400.0f, speedDecayGravAfterTime: 0.1f, speedDecayGravUpToTime: 0.5f,
    speedDecayGravMinSpeedThreshold: 100.0f, speedDecayGravPerSecond: 500.0f, fadeOutWhenLifeBelow: 0.5f, lightEmitterCollectRadius: 50.0f,
    Odds_MtlLrgRound: 15, Odds_MtlLrgTwist: 5, Odds_MtlSmlRound: 10, Odds_MtlSmlTwist: 5, Odds_StnSmlRound: 0, Odds_StnMedRound: 0,
    Odds_StnLrgRound: 5, collWith3do: true, bounceEvery: 3, minBounces: 3, maxBounces: 3, dieAfterBounce: false, bounceFrictionScale: 0.2f,
    bounceSpinDecay: 0.9f, triggerDefaultEvent: false, hitEventName: 0, createMarks: false, markType: 0, markScale: 1.0f,
    markColorA: {49, 49, 49, 47}, markColorB: {40, 40, 40, 83}, markDuration: 20.0f, enableTint: false, useHMapColorAtEmitPos: false,
    baseColor: {255, 255, 255, 255}, col_HUE_percentage: 0.01f, col_SAT_percentageMin: 0.1f, col_SAT_percentageMax: 0.1f,
    col_BRI_percentageMin: 0.05f, col_BRI_percentageMax: 0.05f, fireSmokeTrailPercentage: 25,
    fireSmokeParam: FX_ONE_OF(o4_turbine_s_debris_choice), fireTrailPercentage: 50, fireTrailParam: &fxparam_o4_turbine_explo_debris_fire,
    smokeTrailPercentage: 0, smokeTrailParam: 0,
};

const FXPARAM_FinalDebris fxparam_o4_turbine_m_debris_vert = {
    pPrio: 0, pProtected: true, pAttached: false, pOffset: VEC3(0.0f, 9.0f, -40.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f},
    sizeOfPool: 256, preRollSec: 0.0f, shapeDebris: false, numToEmitMin: 256, numToEmitMax: 256, releasePerSecMin: 100000.0f,
    releasePerSecMax: 100000.0f, emitRadiusMin: 0.0f, emitRadiusMax: 4.0f, emitHeightMin: 0.0f, emitHeightMax: -250.0f,
    emitOutwardOnly: false, particleVolumeInM3: 0.01f, sizeUpscaleMax: 1.0f, minOf1perVolume: true, subMatrixName: 0, size: 0.5f,
    sizeMinMul: 4, sizeMaxMul: 15, emitAngleMin: 90.0f, emitAngleMax: 180.0f, parentObjSpeedScale: 0.0f, speed: 1.0f, speedMinMul: 1,
    speedMaxMul: 20, lifeTimeMin: 15.0f, lifeTimeMax: 15.0f, spinBySpeedScale: 10.0f, spinDegPerSecMin: 0.0f, spinDegPerSecMax: 0.0f,
    gravity: 50.0f, verticalBoost: 0.0f, verticalBoostMinMul: 0, verticalBoostMaxMul: 0, speedDecayAfterTime: 0.1f,
    speedDecayUpToTime: 1.5f, speedDecayMinSpeedThreshold: 100.0f, speedDecayPerSecond: 400.0f, speedDecayGravAfterTime: 0.1f,
    speedDecayGravUpToTime: 0.5f, speedDecayGravMinSpeedThreshold: 100.0f, speedDecayGravPerSecond: 500.0f, fadeOutWhenLifeBelow: 0.5f,
    lightEmitterCollectRadius: 50.0f, Odds_MtlLrgRound: 0, Odds_MtlLrgTwist: 0, Odds_MtlSmlRound: 0, Odds_MtlSmlTwist: 10,
    Odds_StnSmlRound: 0, Odds_StnMedRound: 0, Odds_StnLrgRound: 0, collWith3do: false, bounceEvery: 0, minBounces: 0, maxBounces: 0,
    dieAfterBounce: false, bounceFrictionScale: 0.2f, bounceSpinDecay: 0.9f, triggerDefaultEvent: false, hitEventName: 0,
    createMarks: false, markType: 0, markScale: 1.0f, markColorA: {49, 49, 49, 47}, markColorB: {40, 40, 40, 83}, markDuration: 20.0f,
    enableTint: false, useHMapColorAtEmitPos: false, baseColor: {255, 255, 255, 255}, col_HUE_percentage: 0.01f,
    col_SAT_percentageMin: 0.1f, col_SAT_percentageMax: 0.1f, col_BRI_percentageMin: 0.05f, col_BRI_percentageMax: 0.05f,
    fireSmokeTrailPercentage: 0, fireSmokeParam: 0, fireTrailPercentage: 0, fireTrailParam: 0, smokeTrailPercentage: 0, smokeTrailParam: 0,
};

const FXPARAM_FIRE_SMOKE fxparam_o4_turbine_m_fire_smoke = {
    pPrio: 0, pProtected: true, pAttached: false, pOffset: VEC3(0.0f, 9.0f, -40.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f},
    sizeOfPool: 48, numParticlesMin: -1, numParticlesMax: 0, releasePerSecMin: 16.0f, releasePerSecMax: 16.0f, lightRadius: 40.0f,
    lightSetting: 0, emitRadiusMin: 0.0f, emitRadiusMax: 2.0f, emitAngleMin: 2.0f, emitAngleMax: 8.0f, emitOutwardOnly: 0,
    emitSpeedMin: 6.0f, emitSpeedMax: 12.0f, emitSizeMin: 10.0f, emitSizeMax: 14.0f, sizeSquishMin: 0.8f, sizeSquishMax: 1.2f,
    rotMinDPS: 12, rotMaxDPS: 20, fireAnimTimeScaleMin: 0.4f, fireAnimTimeScaleMax: 0.6f, fireSizeGrowMin: 0.0f, fireSizeGrowMax: 0.0f,
    fireTint: {{255, 230, 230, 255}, {230, 230, 230, 255}}, smokeAnimTimeScaleMin: 0.4f, smokeAnimTimeScaleMax: 0.4f,
    smokeSizeGrowMin: 1.0f, smokeSizeGrowMax: 1.5f, smokeSizeAscendMin: 1.0f, smokeSizeAscendMax: 2.0f,
    smokeTintS: {{120, 120, 120, 200}, {80, 80, 80, 255}}, smokeTintE: {{32, 32, 32, 32}, {0, 0, 0, 48}}, smokeTintSpeedMin: 6.0f,
    smokeTintSpeedMax: 6.0f, smokeAlphaMin: 200, smokeAlphaMax: 255, smokeAlphaFadeSpeedMin: 30.0f, smokeAlphaFadeSpeedMax: 30.0f,
    renderExploFirstFrame: 4.0f, renderExploTransitionFrame: 14.0f, renderExploLastFrame: 32.0f, renderSmokeTransitionScale: 0.7f,
};

FxPart vfx_omega4_turbine_m_xplo_parts[] = {
    {FX_SHOCKSPHERE, &fxparam_o4_turbine_m_shk_sphere},
    {FX_FINAL_DEBRIS, &fxparam_o4_turbine_m_debris_vert},
    {FX_FINAL_DEBRIS, &fxparam_o4_turbine_m_debris},
    {FX_FIRE_SMOKE, &fxparam_o4_turbine_m_fire_smoke},
    {FX_EXPLO_CLUSTER, &fxparam_o4_turbine_m_explo},
    {FX_LIST_END},
};

FxBranch vfx_omega4_turbine_m_xplo_branches[] = {{0, FX_ALWAYS, vfx_omega4_turbine_m_xplo_parts}};
FxGroup vfx_omega4_turbine_m_xplo_group = {0, 1, vfx_omega4_turbine_m_xplo_branches};
FxEvent vfx_omega4_turbine_m_xplo[] = {{"all", 0, false, {group: &vfx_omega4_turbine_m_xplo_group}}};

const FXPARAM_EXPLO_CLUSTER fxparam_o4_turbine_l_explo = {
    pPrio: 0, pProtected: false, pAttached: true, pOffset: VEC3(0.0f, 9.0f, 64.0f), pLocName: 0,
    useObjPos: true, useClsnP: false, useObjBSphere: false, usePropertyName: 0, minCount: 8, maxCount: 10, radius: 1.0f, radiusMinMul: 5,
    radiusMaxMul: 15, scatterShape: VEC3(1.0f, 1.0f, 1.0f), useUpperSphereHalfOnly: false, sizeRadRelative: false, size: 2.0f,
    sizeMinMul: 6, sizeMaxMul: 10, animSpeed: 5.0f, animSpeedMinMul: 8, animSpeedMaxMul: 12, rotate: 5.0f, rotateMinMul: 1,
    rotateMaxMul: 3, rndDelay: 0.0f, rndDelayMinMul: 1, rndDelayMaxMul: 1, firstAtCenter: true, firstExtraScale: 3.0f,
    firstFrameOffset: 0.0f, firstDisplace: VEC3(0.0f, 0.0f, 0.0f), createLight: true, createLightEvery: true, createDetail: true,
    createDetailEvery: false, createGlow: true, createGlowEvery: false, glowScale: 4.0f,
};

const FXPARAM_Shocksphere fxparam_o4_turbine_l_shk_sphere = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 9.0f, -66.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f},
    useObjectShape: 0, expandRetract: 1, atBSphereCenter: 0, alwaysUpright: 0, startShape: VEC3(1.0f, 1.0f, 1.0f),
    endShape: VEC3(1.0f, 1.0f, 1.0f), startSizeMin: 10.0f, startSizeMax: 10.0f, endSizeMin: 30.0f, endSizeMax: 30.0f, timeMin: 0.2f,
    timeMax: 0.2f, timeAlphaFadeStart: 0.6f, timeIntoScale: 0.0f, attach2Object: 0, customTint: 0, tintIsRange: 0, alternateTexture: 0,
    tintA: {255, 255, 255, 200}, tintB: {255, 255, 255, 150}, spinMajorAxisOnly: 0, minSpinDeg: 300.0f, maxSpinDeg: 500.0f,
    dirAndSpeed: VEC3(0.0f, 0.0f, 0.0f),
};

const FXPARAM_FinalDebris fxparam_o4_turbine_l_debris = {
    pPrio: 0, pProtected: true, pAttached: false, pOffset: VEC3(0.0f, 9.0f, 66.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f},
    sizeOfPool: 96, preRollSec: 0.0f, shapeDebris: false, numToEmitMin: 96, numToEmitMax: 96, releasePerSecMin: 1000.0f,
    releasePerSecMax: 1000.0f, emitRadiusMin: 0.0f, emitRadiusMax: 10.0f, emitHeightMin: 0.0f, emitHeightMax: 10.0f, emitOutwardOnly: true,
    particleVolumeInM3: 0.01f, sizeUpscaleMax: 1.0f, minOf1perVolume: true, subMatrixName: 0, size: 0.5f, sizeMinMul: 4, sizeMaxMul: 10,
    emitAngleMin: 0.0f, emitAngleMax: 110.0f, parentObjSpeedScale: 0.0f, speed: 10.0f, speedMinMul: 4, speedMaxMul: 8, lifeTimeMin: 15.0f,
    lifeTimeMax: 15.0f, spinBySpeedScale: 10.0f, spinDegPerSecMin: 0.0f, spinDegPerSecMax: 0.0f, gravity: 50.0f, verticalBoost: 1.0f,
    verticalBoostMinMul: 0, verticalBoostMaxMul: 0, speedDecayAfterTime: 0.1f, speedDecayUpToTime: 1.5f,
    speedDecayMinSpeedThreshold: 100.0f, speedDecayPerSecond: 400.0f, speedDecayGravAfterTime: 0.1f, speedDecayGravUpToTime: 0.5f,
    speedDecayGravMinSpeedThreshold: 100.0f, speedDecayGravPerSecond: 500.0f, fadeOutWhenLifeBelow: 0.5f, lightEmitterCollectRadius: 50.0f,
    Odds_MtlLrgRound: 15, Odds_MtlLrgTwist: 5, Odds_MtlSmlRound: 10, Odds_MtlSmlTwist: 5, Odds_StnSmlRound: 0, Odds_StnMedRound: 0,
    Odds_StnLrgRound: 5, collWith3do: true, bounceEvery: 3, minBounces: 3, maxBounces: 3, dieAfterBounce: false, bounceFrictionScale: 0.2f,
    bounceSpinDecay: 0.9f, triggerDefaultEvent: false, hitEventName: 0, createMarks: false, markType: 0, markScale: 1.0f,
    markColorA: {49, 49, 49, 47}, markColorB: {40, 40, 40, 83}, markDuration: 20.0f, enableTint: false, useHMapColorAtEmitPos: false,
    baseColor: {255, 255, 255, 255}, col_HUE_percentage: 0.01f, col_SAT_percentageMin: 0.1f, col_SAT_percentageMax: 0.1f,
    col_BRI_percentageMin: 0.05f, col_BRI_percentageMax: 0.05f, fireSmokeTrailPercentage: 25,
    fireSmokeParam: FX_ONE_OF(o4_turbine_s_debris_choice), fireTrailPercentage: 50, fireTrailParam: &fxparam_o4_turbine_explo_debris_fire,
    smokeTrailPercentage: 0, smokeTrailParam: 0,
};

const FXPARAM_FinalDebris fxparam_o4_turbine_l_debris_vert = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 9.0f, 66.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f},
    sizeOfPool: 256, preRollSec: 0.0f, shapeDebris: false, numToEmitMin: 256, numToEmitMax: 256, releasePerSecMin: 100000.0f,
    releasePerSecMax: 100000.0f, emitRadiusMin: 0.0f, emitRadiusMax: 4.0f, emitHeightMin: 0.0f, emitHeightMax: -250.0f,
    emitOutwardOnly: false, particleVolumeInM3: 0.01f, sizeUpscaleMax: 1.0f, minOf1perVolume: true, subMatrixName: 0, size: 0.5f,
    sizeMinMul: 4, sizeMaxMul: 15, emitAngleMin: 90.0f, emitAngleMax: 180.0f, parentObjSpeedScale: 0.0f, speed: 1.0f, speedMinMul: 1,
    speedMaxMul: 20, lifeTimeMin: 15.0f, lifeTimeMax: 15.0f, spinBySpeedScale: 10.0f, spinDegPerSecMin: 0.0f, spinDegPerSecMax: 0.0f,
    gravity: 50.0f, verticalBoost: 0.0f, verticalBoostMinMul: 0, verticalBoostMaxMul: 0, speedDecayAfterTime: 0.1f,
    speedDecayUpToTime: 1.5f, speedDecayMinSpeedThreshold: 100.0f, speedDecayPerSecond: 400.0f, speedDecayGravAfterTime: 0.1f,
    speedDecayGravUpToTime: 0.5f, speedDecayGravMinSpeedThreshold: 100.0f, speedDecayGravPerSecond: 500.0f, fadeOutWhenLifeBelow: 0.5f,
    lightEmitterCollectRadius: 50.0f, Odds_MtlLrgRound: 0, Odds_MtlLrgTwist: 0, Odds_MtlSmlRound: 0, Odds_MtlSmlTwist: 10,
    Odds_StnSmlRound: 0, Odds_StnMedRound: 0, Odds_StnLrgRound: 0, collWith3do: false, bounceEvery: 0, minBounces: 0, maxBounces: 0,
    dieAfterBounce: false, bounceFrictionScale: 0.2f, bounceSpinDecay: 0.9f, triggerDefaultEvent: false, hitEventName: 0,
    createMarks: false, markType: 0, markScale: 1.0f, markColorA: {49, 49, 49, 47}, markColorB: {40, 40, 40, 83}, markDuration: 20.0f,
    enableTint: false, useHMapColorAtEmitPos: false, baseColor: {255, 255, 255, 255}, col_HUE_percentage: 0.01f,
    col_SAT_percentageMin: 0.1f, col_SAT_percentageMax: 0.1f, col_BRI_percentageMin: 0.05f, col_BRI_percentageMax: 0.05f,
    fireSmokeTrailPercentage: 0, fireSmokeParam: 0, fireTrailPercentage: 0, fireTrailParam: 0, smokeTrailPercentage: 0, smokeTrailParam: 0,
};

const FXPARAM_FIRE_SMOKE fxparam_o4_turbine_l_fire_smoke = {
    pPrio: 0, pProtected: true, pAttached: false, pOffset: VEC3(0.0f, 9.0f, 68.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f},
    sizeOfPool: 48, numParticlesMin: -1, numParticlesMax: 0, releasePerSecMin: 16.0f, releasePerSecMax: 16.0f, lightRadius: 40.0f,
    lightSetting: 0, emitRadiusMin: 0.0f, emitRadiusMax: 2.0f, emitAngleMin: 2.0f, emitAngleMax: 8.0f, emitOutwardOnly: 0,
    emitSpeedMin: 6.0f, emitSpeedMax: 12.0f, emitSizeMin: 10.0f, emitSizeMax: 14.0f, sizeSquishMin: 0.8f, sizeSquishMax: 1.2f,
    rotMinDPS: 12, rotMaxDPS: 20, fireAnimTimeScaleMin: 0.4f, fireAnimTimeScaleMax: 0.6f, fireSizeGrowMin: 0.0f, fireSizeGrowMax: 0.0f,
    fireTint: {{255, 230, 230, 255}, {230, 230, 230, 255}}, smokeAnimTimeScaleMin: 0.4f, smokeAnimTimeScaleMax: 0.4f,
    smokeSizeGrowMin: 1.0f, smokeSizeGrowMax: 1.5f, smokeSizeAscendMin: 1.0f, smokeSizeAscendMax: 2.0f,
    smokeTintS: {{120, 120, 120, 200}, {80, 80, 80, 255}}, smokeTintE: {{32, 32, 32, 32}, {0, 0, 0, 48}}, smokeTintSpeedMin: 6.0f,
    smokeTintSpeedMax: 6.0f, smokeAlphaMin: 200, smokeAlphaMax: 255, smokeAlphaFadeSpeedMin: 30.0f, smokeAlphaFadeSpeedMax: 30.0f,
    renderExploFirstFrame: 4.0f, renderExploTransitionFrame: 14.0f, renderExploLastFrame: 32.0f, renderSmokeTransitionScale: 0.7f,
};

FxPart vfx_omega4_turbine_l_xplo_parts[] = {
    {FX_SHOCKSPHERE, &fxparam_o4_turbine_l_shk_sphere},
    {FX_FINAL_DEBRIS, &fxparam_o4_turbine_l_debris_vert},
    {FX_FINAL_DEBRIS, &fxparam_o4_turbine_l_debris},
    {FX_FIRE_SMOKE, &fxparam_o4_turbine_l_fire_smoke},
    {FX_EXPLO_CLUSTER, &fxparam_o4_turbine_l_explo},
    {FX_LIST_END},
};

FxBranch vfx_omega4_turbine_l_xplo_branches[] = {{0, FX_ALWAYS, vfx_omega4_turbine_l_xplo_parts}};
FxGroup vfx_omega4_turbine_l_xplo_group = {0, 1, vfx_omega4_turbine_l_xplo_branches};
FxEvent vfx_omega4_turbine_l_xplo[] = {{"all", 0, false, {group: &vfx_omega4_turbine_l_xplo_group}}};

const FXPARAM_SmokeMaverick fxparam_o4_turbine_hit_smoke = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    startsAtHit: true, diameter: 6.0f, diameterAdd: 4.0f, growth: 0.0f, aniSpd: 20.0f, aniSpdAdd: 10.0f, startFrm: 0.0f, delay: 0.0f,
    fadeOut: 100.0f, colors: {{0, 0, 0, 149}, {45, 45, 45, 108}}, parentObjSpeedScale: 0.0f, velocity: VEC3(0.0f, 0.0f, 0.0f),
    unk_58: VEC3(0.0f, 0.0f, 0.0f),
};

const FXPARAM_EXPLO_CLUSTER fxparam_o4_turbine_hit_explo = {
    pPrio: 0, pProtected: false, pAttached: true, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    useObjPos: false, useClsnP: true, useObjBSphere: false, usePropertyName: 0, minCount: 1, maxCount: 1, radius: 0.0f, radiusMinMul: 0,
    radiusMaxMul: 0, scatterShape: VEC3(1.0f, 1.0f, 1.0f), useUpperSphereHalfOnly: false, sizeRadRelative: false, size: 1.2f,
    sizeMinMul: 4, sizeMaxMul: 6, animSpeed: 10.0f, animSpeedMinMul: 12, animSpeedMaxMul: 18, rotate: 5.0f, rotateMinMul: 1,
    rotateMaxMul: 6, rndDelay: 0.0f, rndDelayMinMul: 1, rndDelayMaxMul: 1, firstAtCenter: false, firstExtraScale: 1.0f,
    firstFrameOffset: 0.0f, firstDisplace: VEC3(0.0f, 0.0f, 0.0f), createLight: true, createLightEvery: false, createDetail: false,
    createDetailEvery: false, createGlow: true, createGlowEvery: false, glowScale: 4.0f,
};

FxPart vfx_omega4_turbine_hit_parts[] = {
    {FX_SMOKE_MAVERICK, &fxparam_o4_turbine_hit_smoke},
    {FX_EXPLO_CLUSTER, &fxparam_o4_turbine_hit_explo},
    {FX_LIST_END},
};

FxBranch vfx_omega4_turbine_hit_branches[] = {{0, FX_ALWAYS, vfx_omega4_turbine_hit_parts}};
FxGroup vfx_omega4_turbine_hit_group = {0, 1, vfx_omega4_turbine_hit_branches};
FxEvent vfx_omega4_turbine_hit[] = {{"all", 0, false, {group: &vfx_omega4_turbine_hit_group}}};

const FXPARAM_FIRE_SMOKE fxparam_debris_fire_bespin_gas_container = {
    pPrio: 0, pProtected: false, pAttached: true, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 25.0f, 1.0f},
    sizeOfPool: 64, numParticlesMin: 100, numParticlesMax: 400, releasePerSecMin: 80.0f, releasePerSecMax: 80.0f, lightRadius: 4.0f,
    lightSetting: 0, emitRadiusMin: 0.0f, emitRadiusMax: 0.0f, emitAngleMin: 0.0f, emitAngleMax: 0.0f, emitOutwardOnly: 0,
    emitSpeedMin: 3.0f, emitSpeedMax: 3.0f, emitSizeMin: 10.0f, emitSizeMax: 10.0f, sizeSquishMin: 0.8f, sizeSquishMax: 1.2f,
    rotMinDPS: 12, rotMaxDPS: 20, fireAnimTimeScaleMin: 3.0f, fireAnimTimeScaleMax: 3.0f, fireSizeGrowMin: 0.0f, fireSizeGrowMax: 0.0f,
    fireTint: {{255, 230, 230, 255}, {230, 230, 230, 255}}, smokeAnimTimeScaleMin: 2.0f, smokeAnimTimeScaleMax: 2.0f,
    smokeSizeGrowMin: 1.1f, smokeSizeGrowMax: 1.1f, smokeSizeAscendMin: 0.0f, smokeSizeAscendMax: 0.0f,
    smokeTintS: {{120, 120, 120, 0}, {80, 80, 80, 0}}, smokeTintE: {{32, 32, 32, 0}, {0, 0, 0, 0}}, smokeTintSpeedMin: 6.0f,
    smokeTintSpeedMax: 6.0f, smokeAlphaMin: 128, smokeAlphaMax: 200, smokeAlphaFadeSpeedMin: 200.0f, smokeAlphaFadeSpeedMax: 200.0f,
    renderExploFirstFrame: 4.0f, renderExploTransitionFrame: 14.0f, renderExploLastFrame: 32.0f, renderSmokeTransitionScale: 0.7f,
};

const FXPARAM_FinalDebris fxparam_debris_bespin_gas_container = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 70.0f, 1.0f},
    sizeOfPool: 64, preRollSec: 0.0f, shapeDebris: true, numToEmitMin: 10, numToEmitMax: 10, releasePerSecMin: 0.0f,
    releasePerSecMax: 0.0f, emitRadiusMin: 0.0f, emitRadiusMax: 1.0f, emitHeightMin: 0.0f, emitHeightMax: 0.0f, emitOutwardOnly: true,
    particleVolumeInM3: 0.01f, sizeUpscaleMax: 1.0f, minOf1perVolume: true, subMatrixName: 0, size: 1.1f, sizeMinMul: 5, sizeMaxMul: 6,
    emitAngleMin: 0.0f, emitAngleMax: 180.0f, parentObjSpeedScale: 0.8f, speed: 60.0f, speedMinMul: 4, speedMaxMul: 8, lifeTimeMin: 3.0f,
    lifeTimeMax: 3.0f, spinBySpeedScale: 0.0f, spinDegPerSecMin: 300.0f, spinDegPerSecMax: 600.0f, gravity: 120.0f, verticalBoost: 60.0f,
    verticalBoostMinMul: 4, verticalBoostMaxMul: 6, speedDecayAfterTime: 0.1f, speedDecayUpToTime: 1.5f,
    speedDecayMinSpeedThreshold: 100.0f, speedDecayPerSecond: 400.0f, speedDecayGravAfterTime: 0.1f, speedDecayGravUpToTime: 4.0f,
    speedDecayGravMinSpeedThreshold: 140.0f, speedDecayGravPerSecond: 700.0f, fadeOutWhenLifeBelow: 0.5f,
    lightEmitterCollectRadius: 200.0f, Odds_MtlLrgRound: 15, Odds_MtlLrgTwist: 10, Odds_MtlSmlRound: 0, Odds_MtlSmlTwist: 0,
    Odds_StnSmlRound: 0, Odds_StnMedRound: 0, Odds_StnLrgRound: 0, collWith3do: false, bounceEvery: 1, minBounces: 1, maxBounces: 3,
    dieAfterBounce: true, bounceFrictionScale: 0.2f, bounceSpinDecay: 0.9f, triggerDefaultEvent: false, hitEventName: 0,
    createMarks: false, markType: 0, markScale: 1.0f, markColorA: {49, 49, 49, 47}, markColorB: {40, 40, 40, 83}, markDuration: 20.0f,
    enableTint: true, useHMapColorAtEmitPos: false, baseColor: {255, 157, 0, 255}, col_HUE_percentage: 0.01f, col_SAT_percentageMin: 0.1f,
    col_SAT_percentageMax: 0.1f, col_BRI_percentageMin: 0.05f, col_BRI_percentageMax: 0.05f, fireSmokeTrailPercentage: 25,
    fireSmokeParam: &fxparam_debris_fire_bespin_gas_container, fireTrailPercentage: 0, fireTrailParam: 0, smokeTrailPercentage: 0,
    smokeTrailParam: 0,
};

const FXPARAM_EXPLO_AT_OBJ_CENTER fxparam_explo_bespin_gas_container_inst = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    atBSphereCenter: true, minCount: 0, maxCount: 0, minScatterRadiusScale: 0.0f, maxScatterRadiusScale: 0.0f, minDiameterScale: 140.0f,
    diameterRndAddScale: 180.0f, speedScale: 1.0f, speedScaleRndAdd: 0.6f, rotMinDPS: 12, rotMaxDPS: 20, startDelay: -0.25f,
    createLight: true, createDetail: false, createGlowSingle: true, createGlowEvery: false,
};

const FXPARAM_EXPLO_ARRAY fxparam_explo_bespin_gas_container = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, -38.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 100.0f, 1.0f},
    numExplosMin: 12, numExplosMax: 12, releasePerSecMin: 40.0f, releasePerSecMax: 40.0f,
    exploParam: &fxparam_explo_bespin_gas_container_inst, emitterMoveDir: VEC3(0.0f, 450.0f, 0.0f), emitterGravity: 0.0f, smoke: 0,
    smkDiameter: 0.5f, smkDiameterAdd: 1.0f, smkGrowth: 0.6f, smkAniSpd: 8.0f, smkAniSpdAdd: 2.0f, smkStartFrm: 2.0f, smkDelay: 0.0f,
    smkFadeOut: 80.0f, smkColors: {{25, 25, 30, 93}, {29, 29, 29, 106}},
};

FxPart vfx_bespingascontainer_xplo_parts[] = {
    {FX_FINAL_DEBRIS, &fxparam_debris_bespin_gas_container},
    {FX_EXPLO_ARRAY, &fxparam_explo_bespin_gas_container},
    {FX_EXPLO_LIGHT, &fxg_light_medium_flt},
    {FX_LIST_END},
};

FxBranch vfx_bespingascontainer_xplo_branches[] = {{0, FX_ALWAYS, vfx_bespingascontainer_xplo_parts}};
FxGroup vfx_bespingascontainer_xplo_group = {0, 1, vfx_bespingascontainer_xplo_branches};
FxEvent vfx_bespingascontainer_xplo[] = {{"all", 0, false, {group: &vfx_bespingascontainer_xplo_group}}};

FxPart vfx_bespinturbolaser_xplo_parts[] = {
    {FX_EXPLO_AT_OBJ_CENTER, &fxg_single_xplo_medium_flt},
    {FX_EXPLO_LIGHT, &fxg_light_medium_flt},
    {FX_LIST_END},
};

FxBranch vfx_bespinturbolaser_xplo_branches[] = {{0, FX_ALWAYS, vfx_bespinturbolaser_xplo_parts}};
FxGroup vfx_bespinturbolaser_xplo_group = {0, 1, vfx_bespinturbolaser_xplo_branches};
FxEvent vfx_bespinturbolaser_xplo[] = {{"all", 0, false, {group: &vfx_bespinturbolaser_xplo_group}}};

const FXPARAM_EXPLO_CLUSTER fxparam_explo_bespin_balloon_engine = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    useObjPos: false, useClsnP: false, useObjBSphere: true, usePropertyName: 0, minCount: 10, maxCount: 10, radius: 0.1f, radiusMinMul: 10,
    radiusMaxMul: 12, scatterShape: VEC3(1.0f, 1.0f, 1.0f), useUpperSphereHalfOnly: false, sizeRadRelative: true, size: 0.4f,
    sizeMinMul: 2, sizeMaxMul: 5, animSpeed: 5.0f, animSpeedMinMul: 5, animSpeedMaxMul: 10, rotate: 5.0f, rotateMinMul: 1, rotateMaxMul: 3,
    rndDelay: -3.0f, rndDelayMinMul: 1, rndDelayMaxMul: 1, firstAtCenter: false, firstExtraScale: 1.0f, firstFrameOffset: 3.0f,
    firstDisplace: VEC3(0.0f, 0.0f, 0.0f), createLight: true, createLightEvery: false, createDetail: false, createDetailEvery: false,
    createGlow: true, createGlowEvery: false, glowScale: 3.0f,
};

FxPart vfx_bespinballoonengine_xplo_parts[] = {
    {FX_EXPLO_CLUSTER, &fxparam_explo_bespin_balloon_engine},
    {FX_EXPLO_LIGHT, &fxg_light_medium_flt},
    {FX_LIST_END},
};

FxBranch vfx_bespinballoonengine_xplo_branches[] = {{0, FX_ALWAYS, vfx_bespinballoonengine_xplo_parts}};
FxGroup vfx_bespinballoonengine_xplo_group = {0, 1, vfx_bespinballoonengine_xplo_branches};
FxEvent vfx_bespinballoonengine_xplo[] = {{"all", 0, false, {group: &vfx_bespinballoonengine_xplo_group}}};

const FXPARAM_FIRE_SMOKE fxparam_debris_fire_bespin_bridge = {
    pPrio: 0, pProtected: false, pAttached: true, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 30.0f, 1.0f},
    sizeOfPool: 64, numParticlesMin: 100, numParticlesMax: 300, releasePerSecMin: 120.0f, releasePerSecMax: 120.0f, lightRadius: 20.0f,
    lightSetting: 0, emitRadiusMin: 0.0f, emitRadiusMax: 0.0f, emitAngleMin: 0.0f, emitAngleMax: 0.0f, emitOutwardOnly: 0,
    emitSpeedMin: 1.0f, emitSpeedMax: 1.0f, emitSizeMin: 5.0f, emitSizeMax: 5.0f, sizeSquishMin: 0.8f, sizeSquishMax: 1.2f, rotMinDPS: 12,
    rotMaxDPS: 20, fireAnimTimeScaleMin: 2.5f, fireAnimTimeScaleMax: 2.5f, fireSizeGrowMin: 0.0f, fireSizeGrowMax: 0.0f,
    fireTint: {{255, 230, 230, 172}, {230, 230, 230, 162}}, smokeAnimTimeScaleMin: 2.0f, smokeAnimTimeScaleMax: 2.0f,
    smokeSizeGrowMin: 1.1f, smokeSizeGrowMax: 1.1f, smokeSizeAscendMin: 0.0f, smokeSizeAscendMax: 0.0f,
    smokeTintS: {{120, 120, 120, 0}, {80, 80, 80, 0}}, smokeTintE: {{32, 32, 32, 0}, {0, 0, 0, 0}}, smokeTintSpeedMin: 6.0f,
    smokeTintSpeedMax: 6.0f, smokeAlphaMin: 100, smokeAlphaMax: 180, smokeAlphaFadeSpeedMin: 200.0f, smokeAlphaFadeSpeedMax: 200.0f,
    renderExploFirstFrame: 4.0f, renderExploTransitionFrame: 14.0f, renderExploLastFrame: 32.0f, renderSmokeTransitionScale: 0.7f,
};

const FXPARAM_FinalDebris fxparam_debris_bespin_bridge = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 70.0f, 1.0f},
    sizeOfPool: 32, preRollSec: 0.0f, shapeDebris: true, numToEmitMin: 10, numToEmitMax: 10, releasePerSecMin: 0.0f,
    releasePerSecMax: 0.0f, emitRadiusMin: 0.0f, emitRadiusMax: 1.0f, emitHeightMin: 0.0f, emitHeightMax: 0.0f, emitOutwardOnly: true,
    particleVolumeInM3: 0.01f, sizeUpscaleMax: 1.0f, minOf1perVolume: true, subMatrixName: 0, size: 0.7f, sizeMinMul: 5, sizeMaxMul: 6,
    emitAngleMin: 0.0f, emitAngleMax: 180.0f, parentObjSpeedScale: 0.8f, speed: 25.0f, speedMinMul: 4, speedMaxMul: 6, lifeTimeMin: 3.0f,
    lifeTimeMax: 5.0f, spinBySpeedScale: 0.0f, spinDegPerSecMin: 300.0f, spinDegPerSecMax: 600.0f, gravity: 200.0f, verticalBoost: 20.0f,
    verticalBoostMinMul: 1, verticalBoostMaxMul: 3, speedDecayAfterTime: 0.1f, speedDecayUpToTime: 1.5f,
    speedDecayMinSpeedThreshold: 100.0f, speedDecayPerSecond: 400.0f, speedDecayGravAfterTime: 0.1f, speedDecayGravUpToTime: 4.0f,
    speedDecayGravMinSpeedThreshold: 90.0f, speedDecayGravPerSecond: 700.0f, fadeOutWhenLifeBelow: 0.5f, lightEmitterCollectRadius: 200.0f,
    Odds_MtlLrgRound: 15, Odds_MtlLrgTwist: 10, Odds_MtlSmlRound: 0, Odds_MtlSmlTwist: 0, Odds_StnSmlRound: 0, Odds_StnMedRound: 0,
    Odds_StnLrgRound: 0, collWith3do: false, bounceEvery: 1, minBounces: 1, maxBounces: 3, dieAfterBounce: true, bounceFrictionScale: 0.5f,
    bounceSpinDecay: 0.9f, triggerDefaultEvent: false, hitEventName: 0, createMarks: false, markType: 0, markScale: 1.0f,
    markColorA: {49, 49, 49, 47}, markColorB: {40, 40, 40, 83}, markDuration: 20.0f, enableTint: false, useHMapColorAtEmitPos: false,
    baseColor: {255, 157, 0, 255}, col_HUE_percentage: 0.01f, col_SAT_percentageMin: 0.1f, col_SAT_percentageMax: 0.1f,
    col_BRI_percentageMin: 0.05f, col_BRI_percentageMax: 0.05f, fireSmokeTrailPercentage: 25,
    fireSmokeParam: &fxparam_debris_fire_bespin_bridge, fireTrailPercentage: 0, fireTrailParam: 0, smokeTrailPercentage: 0,
    smokeTrailParam: 0,
};

const FXPARAM_EXPLO_CLUSTER fxparam_explo_bespin_bridge = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    useObjPos: false, useClsnP: false, useObjBSphere: true, usePropertyName: 0, minCount: 6, maxCount: 8, radius: 1.1f, radiusMinMul: 1,
    radiusMaxMul: 1, scatterShape: VEC3(1.0f, 0.1f, 0.4f), useUpperSphereHalfOnly: false, sizeRadRelative: true, size: 0.5f, sizeMinMul: 2,
    sizeMaxMul: 3, animSpeed: 8.75f, animSpeedMinMul: 3, animSpeedMaxMul: 5, rotate: 3.0f, rotateMinMul: 1, rotateMaxMul: 3,
    rndDelay: -3.0f, rndDelayMinMul: 1, rndDelayMaxMul: 1, firstAtCenter: true, firstExtraScale: 1.0f, firstFrameOffset: 3.0f,
    firstDisplace: VEC3(0.0f, 0.0f, 0.0f), createLight: true, createLightEvery: false, createDetail: false, createDetailEvery: false,
    createGlow: true, createGlowEvery: false, glowScale: 4.0f,
};

FxPart vfx_bespinbridge_xplo_parts[] = {
    {FX_FINAL_DEBRIS, &fxparam_debris_bespin_bridge},
    {FX_EXPLO_CLUSTER, &fxparam_explo_bespin_bridge},
    {FX_EXPLO_LIGHT, &fxg_light_medium_flt},
    {FX_LIST_END},
};

FxBranch vfx_bespinbridge_xplo_branches[] = {{0, FX_ALWAYS, vfx_bespinbridge_xplo_parts}};
FxGroup vfx_bespinbridge_xplo_group = {0, 1, vfx_bespinbridge_xplo_branches};
FxEvent vfx_bespinbridge_xplo[] = {{"all", 0, false, {group: &vfx_bespinbridge_xplo_group}}};

const FXPARAM_EXPLO_AT_OBJ_CENTER fxparam_cell_cam_xplo = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    atBSphereCenter: true, minCount: 4, maxCount: 6, minScatterRadiusScale: 0.5f, maxScatterRadiusScale: 0.8f, minDiameterScale: 6.0f,
    diameterRndAddScale: 2.0f, speedScale: 1.5f, speedScaleRndAdd: 0.0f, rotMinDPS: 12, rotMaxDPS: 20, startDelay: -0.1f,
    createLight: true, createDetail: false, createGlowSingle: true, createGlowEvery: false,
};

const FXPARAM_L3DCustomSparks fxparam_cell_cam_sparks = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 2.0f, 1.0f}, lod: {{50.0f, 100.0f, 200.0f}},
    inLocalCoords: 0, sizeOfPool: 96, preRoll: 0.1f, emitterLifeTime: 240.0f, minSparksPerBurst: 40, maxSparksPerBurst: 80,
    pauseAfterBurst: 0.1f, pauseMaxMultiplier: 20, releasePerSecMin: 60.0f, releasePerSecMax: 80.0f, emitRadiusMin: 0.1f,
    emitRadiusMax: 0.1f, emitHeightMin: 0.0f, emitHeightMax: 0.0f, emitAngleMin: 4.0f, emitAngleMax: 20.0f, emitSpeedMin: 0.5f,
    emitSpeedMax: 1.4f, lifetime: 0.1f, lifetimeMaxMultiplier: 8, gravity: 4.0f, length: 0.04f, lengthMaxMultiplier: 3,
    colors: {
        {{255, 244, 238, 200}, {222, 143, 18, 200}}, {{255, 183, 120, 200}, {255, 248, 118, 200}},
        {{255, 157, 128, 200}, {212, 237, 255, 200}},
    },
    fadeSpeedMin: 80.0f, fadeSpeedMax: 140.0f, glowColor1: {255, 142, 82, 200}, glowColor2: {255, 255, 255, 200}, glowIntensityMin: 60,
    glowIntensityMax: 200, glowSize: 0.4f, counterscaleDistance: 50.0f, counterScaleMinSize: 16, counterScaleMaxSize: 64,
    frontPointScale: 1.5f,
};

FxPart vfx_academy_bld_cell_cam_explo_parts[] = {
    {FX_EXPLO_AT_OBJ_CENTER, &fxparam_cell_cam_xplo},
    {FX_L3D_CUSTOM_SPARKS, &fxparam_cell_cam_sparks},
    {FX_LIST_END},
};

FxBranch vfx_academy_bld_cell_cam_explo_branches[] = {{0, FX_ALWAYS, vfx_academy_bld_cell_cam_explo_parts}};
FxGroup vfx_academy_bld_cell_cam_explo_group = {0, 1, vfx_academy_bld_cell_cam_explo_branches};
FxEvent vfx_academy_bld_cell_cam_explo[] = {{"all", 0, false, {group: &vfx_academy_bld_cell_cam_explo_group}}};

const FXPARAM_EXPLO_CLUSTER fxparam_academy_bld_generic_cluster_xplo = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    useObjPos: false, useClsnP: false, useObjBSphere: true, usePropertyName: 0, minCount: 8, maxCount: 10, radius: 0.1f, radiusMinMul: 9,
    radiusMaxMul: 11, scatterShape: VEC3(1.0f, 1.0f, 1.0f), useUpperSphereHalfOnly: false, sizeRadRelative: true, size: 0.8f,
    sizeMinMul: 1, sizeMaxMul: 3, animSpeed: 8.75f, animSpeedMinMul: 4, animSpeedMaxMul: 6, rotate: 3.0f, rotateMinMul: 1, rotateMaxMul: 3,
    rndDelay: -3.0f, rndDelayMinMul: 1, rndDelayMaxMul: 1, firstAtCenter: true, firstExtraScale: 1.0f, firstFrameOffset: 3.0f,
    firstDisplace: VEC3(0.0f, 0.0f, 0.0f), createLight: true, createLightEvery: false, createDetail: false, createDetailEvery: false,
    createGlow: true, createGlowEvery: false, glowScale: 4.0f,
};

const FXPARAM_FIRE_SMOKE fxparam_academy_bld_generic_debris_fire_smoke = {
    pPrio: 0, pProtected: false, pAttached: true, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 25.0f, 1.0f},
    sizeOfPool: 80, numParticlesMin: 200, numParticlesMax: 450, releasePerSecMin: 90.0f, releasePerSecMax: 90.0f, lightRadius: 4.0f,
    lightSetting: 0, emitRadiusMin: 0.0f, emitRadiusMax: 0.0f, emitAngleMin: 0.0f, emitAngleMax: 0.0f, emitOutwardOnly: 0,
    emitSpeedMin: 2.0f, emitSpeedMax: 5.0f, emitSizeMin: 10.0f, emitSizeMax: 10.0f, sizeSquishMin: 0.8f, sizeSquishMax: 1.2f,
    rotMinDPS: 12, rotMaxDPS: 20, fireAnimTimeScaleMin: 4.0f, fireAnimTimeScaleMax: 4.0f, fireSizeGrowMin: 0.0f, fireSizeGrowMax: 0.0f,
    fireTint: {{255, 230, 230, 255}, {230, 230, 230, 255}}, smokeAnimTimeScaleMin: 3.0f, smokeAnimTimeScaleMax: 3.0f,
    smokeSizeGrowMin: 0.4f, smokeSizeGrowMax: 0.8f, smokeSizeAscendMin: 0.0f, smokeSizeAscendMax: 0.0f,
    smokeTintS: {{120, 120, 120, 0}, {80, 80, 80, 0}}, smokeTintE: {{32, 32, 32, 0}, {0, 0, 0, 0}}, smokeTintSpeedMin: 6.0f,
    smokeTintSpeedMax: 6.0f, smokeAlphaMin: 128, smokeAlphaMax: 200, smokeAlphaFadeSpeedMin: 200.0f, smokeAlphaFadeSpeedMax: 200.0f,
    renderExploFirstFrame: 4.0f, renderExploTransitionFrame: 14.0f, renderExploLastFrame: 32.0f, renderSmokeTransitionScale: 0.7f,
};

const FXPARAM_FinalDebris fxparam_academy_bld_generic_debris = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 70.0f, 1.0f},
    sizeOfPool: 96, preRollSec: 0.0f, shapeDebris: true, numToEmitMin: 10, numToEmitMax: 10, releasePerSecMin: 0.0f,
    releasePerSecMax: 0.0f, emitRadiusMin: 0.0f, emitRadiusMax: 1.0f, emitHeightMin: 0.0f, emitHeightMax: 0.0f, emitOutwardOnly: true,
    particleVolumeInM3: 0.01f, sizeUpscaleMax: 1.0f, minOf1perVolume: true, subMatrixName: 0, size: 2.2f, sizeMinMul: 3, sizeMaxMul: 4,
    emitAngleMin: 0.0f, emitAngleMax: 180.0f, parentObjSpeedScale: 0.8f, speed: 100.0f, speedMinMul: 3, speedMaxMul: 5, lifeTimeMin: 5.0f,
    lifeTimeMax: 15.0f, spinBySpeedScale: 0.0f, spinDegPerSecMin: 200.0f, spinDegPerSecMax: 600.0f, gravity: 280.0f, verticalBoost: 10.0f,
    verticalBoostMinMul: 4, verticalBoostMaxMul: 6, speedDecayAfterTime: 0.1f, speedDecayUpToTime: 1.5f,
    speedDecayMinSpeedThreshold: 100.0f, speedDecayPerSecond: 400.0f, speedDecayGravAfterTime: 0.1f, speedDecayGravUpToTime: 4.0f,
    speedDecayGravMinSpeedThreshold: 160.0f, speedDecayGravPerSecond: 500.0f, fadeOutWhenLifeBelow: 0.5f,
    lightEmitterCollectRadius: 200.0f, Odds_MtlLrgRound: 15, Odds_MtlLrgTwist: 5, Odds_MtlSmlRound: 10, Odds_MtlSmlTwist: 5,
    Odds_StnSmlRound: 0, Odds_StnMedRound: 0, Odds_StnLrgRound: 0, collWith3do: false, bounceEvery: 1, minBounces: 1, maxBounces: 3,
    dieAfterBounce: false, bounceFrictionScale: 0.2f, bounceSpinDecay: 0.9f, triggerDefaultEvent: false, hitEventName: 0,
    createMarks: true, markType: 0, markScale: 0.5f, markColorA: {49, 49, 49, 47}, markColorB: {40, 40, 40, 83}, markDuration: 20.0f,
    enableTint: false, useHMapColorAtEmitPos: false, baseColor: {255, 255, 255, 255}, col_HUE_percentage: 0.01f,
    col_SAT_percentageMin: 0.1f, col_SAT_percentageMax: 0.1f, col_BRI_percentageMin: 0.05f, col_BRI_percentageMax: 0.05f,
    fireSmokeTrailPercentage: 30, fireSmokeParam: &fxparam_academy_bld_generic_debris_fire_smoke, fireTrailPercentage: 0,
    fireTrailParam: 0, smokeTrailPercentage: 0, smokeTrailParam: 0,
};

FxPart vfx_academy_bld_generic_xplo_parts[] = {
    {FX_FINAL_DEBRIS, &fxparam_academy_bld_generic_debris},
    {FX_EXPLO_CLUSTER, &fxparam_academy_bld_generic_cluster_xplo},
    {FX_EXPLO_LIGHT, &fxg_light_medium_flt},
    {FX_LIST_END},
};

FxBranch vfx_academy_bld_generic_xplo_branches[] = {{0, FX_ALWAYS, vfx_academy_bld_generic_xplo_parts}};
FxGroup vfx_academy_bld_generic_xplo_group = {0, 1, vfx_academy_bld_generic_xplo_branches};
FxEvent vfx_academy_bld_generic_xplo[] = {{"all", 0, false, {group: &vfx_academy_bld_generic_xplo_group}}};

const FXPARAM_FIRE_SMOKE fxparam_academy_debris_fire_smoke_flt = {
    pPrio: 0, pProtected: false, pAttached: true, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 25.0f, 1.0f},
    sizeOfPool: 80, numParticlesMin: 50, numParticlesMax: 350, releasePerSecMin: 150.0f, releasePerSecMax: 150.0f, lightRadius: 4.0f,
    lightSetting: 0, emitRadiusMin: 0.0f, emitRadiusMax: 0.0f, emitAngleMin: 0.0f, emitAngleMax: 0.0f, emitOutwardOnly: 0,
    emitSpeedMin: 3.0f, emitSpeedMax: 3.0f, emitSizeMin: 3.0f, emitSizeMax: 4.0f, sizeSquishMin: 0.8f, sizeSquishMax: 1.2f, rotMinDPS: 12,
    rotMaxDPS: 20, fireAnimTimeScaleMin: 3.0f, fireAnimTimeScaleMax: 3.0f, fireSizeGrowMin: 0.0f, fireSizeGrowMax: 0.0f,
    fireTint: {{255, 230, 230, 255}, {230, 230, 230, 255}}, smokeAnimTimeScaleMin: 2.0f, smokeAnimTimeScaleMax: 2.0f,
    smokeSizeGrowMin: 0.4f, smokeSizeGrowMax: 0.8f, smokeSizeAscendMin: 0.0f, smokeSizeAscendMax: 0.0f,
    smokeTintS: {{120, 120, 120, 0}, {80, 80, 80, 0}}, smokeTintE: {{32, 32, 32, 0}, {0, 0, 0, 0}}, smokeTintSpeedMin: 6.0f,
    smokeTintSpeedMax: 6.0f, smokeAlphaMin: 128, smokeAlphaMax: 200, smokeAlphaFadeSpeedMin: 200.0f, smokeAlphaFadeSpeedMax: 200.0f,
    renderExploFirstFrame: 4.0f, renderExploTransitionFrame: 14.0f, renderExploLastFrame: 32.0f, renderSmokeTransitionScale: 0.7f,
};

const FXPARAM_FinalDebris fxparam_academy_debris_flt = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 70.0f, 1.0f},
    sizeOfPool: 96, preRollSec: 0.0f, shapeDebris: true, numToEmitMin: 10, numToEmitMax: 10, releasePerSecMin: 0.0f,
    releasePerSecMax: 0.0f, emitRadiusMin: 0.0f, emitRadiusMax: 1.0f, emitHeightMin: 0.0f, emitHeightMax: 0.0f, emitOutwardOnly: true,
    particleVolumeInM3: 0.01f, sizeUpscaleMax: 1.0f, minOf1perVolume: true, subMatrixName: 0, size: 0.8f, sizeMinMul: 3, sizeMaxMul: 6,
    emitAngleMin: 0.0f, emitAngleMax: 180.0f, parentObjSpeedScale: 0.8f, speed: 30.0f, speedMinMul: 4, speedMaxMul: 8, lifeTimeMin: 5.0f,
    lifeTimeMax: 15.0f, spinBySpeedScale: 0.0f, spinDegPerSecMin: 200.0f, spinDegPerSecMax: 600.0f, gravity: 140.0f, verticalBoost: 8.0f,
    verticalBoostMinMul: 4, verticalBoostMaxMul: 6, speedDecayAfterTime: 0.1f, speedDecayUpToTime: 1.5f,
    speedDecayMinSpeedThreshold: 100.0f, speedDecayPerSecond: 400.0f, speedDecayGravAfterTime: 0.1f, speedDecayGravUpToTime: 4.0f,
    speedDecayGravMinSpeedThreshold: 100.0f, speedDecayGravPerSecond: 500.0f, fadeOutWhenLifeBelow: 0.5f,
    lightEmitterCollectRadius: 200.0f, Odds_MtlLrgRound: 15, Odds_MtlLrgTwist: 5, Odds_MtlSmlRound: 10, Odds_MtlSmlTwist: 5,
    Odds_StnSmlRound: 0, Odds_StnMedRound: 0, Odds_StnLrgRound: 0, collWith3do: false, bounceEvery: 1, minBounces: 1, maxBounces: 1,
    dieAfterBounce: false, bounceFrictionScale: 0.2f, bounceSpinDecay: 0.9f, triggerDefaultEvent: false, hitEventName: 0,
    createMarks: true, markType: 0, markScale: 1.0f, markColorA: {49, 49, 49, 47}, markColorB: {40, 40, 40, 83}, markDuration: 20.0f,
    enableTint: false, useHMapColorAtEmitPos: false, baseColor: {255, 255, 255, 255}, col_HUE_percentage: 0.01f,
    col_SAT_percentageMin: 0.1f, col_SAT_percentageMax: 0.1f, col_BRI_percentageMin: 0.05f, col_BRI_percentageMax: 0.05f,
    fireSmokeTrailPercentage: 25, fireSmokeParam: &fxparam_academy_debris_fire_smoke_flt, fireTrailPercentage: 0, fireTrailParam: 0,
    smokeTrailPercentage: 0, smokeTrailParam: 0,
};

FxPart vfx_academy_radar_xplo_parts[] = {
    {FX_FINAL_DEBRIS, &fxparam_academy_debris_flt},
    {FX_EXPLO_CLUSTER, &fxg_cluster_xplo_medium_flt},
    {FX_EXPLO_LIGHT, &fxg_light_medium_flt},
    {FX_LIST_END},
};

FxBranch vfx_academy_radar_xplo_branches[] = {{0, FX_ALWAYS, vfx_academy_radar_xplo_parts}};
FxGroup vfx_academy_radar_xplo_group = {0, 1, vfx_academy_radar_xplo_branches};
FxEvent vfx_academy_radar_xplo[] = {{"all", 0, false, {group: &vfx_academy_radar_xplo_group}}};

const FXPARAM_ExploLight fxparam_droid_light = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    localOffset: VEC3(0.0f, 0.0f, 0.0f), radius: 15.0f, totalTimeMin: 0.8f, totalTimeMax: 0.8f, fadeBeforeEndMin: 0.2f,
    fadeBeforeEndMax: 0.2f, defaultPalette: 1, defaultModPalette: 0, modulationSpeed: 0.0f, numColors: 0,
    colors: {
        {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150},
        {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150},
        {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150},
    },
};

const FXPARAM_FinalDebris fxparam_droid_debris = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 70.0f, 1.0f},
    sizeOfPool: 16, preRollSec: 0.0f, shapeDebris: true, numToEmitMin: 10, numToEmitMax: 10, releasePerSecMin: 0.0f,
    releasePerSecMax: 0.0f, emitRadiusMin: 0.0f, emitRadiusMax: 1.0f, emitHeightMin: 0.0f, emitHeightMax: 0.0f, emitOutwardOnly: true,
    particleVolumeInM3: 0.01f, sizeUpscaleMax: 1.0f, minOf1perVolume: true, subMatrixName: 0, size: 0.06f, sizeMinMul: 1, sizeMaxMul: 3,
    emitAngleMin: 0.0f, emitAngleMax: 180.0f, parentObjSpeedScale: 0.8f, speed: 0.7f, speedMinMul: 1, speedMaxMul: 6, lifeTimeMin: 5.0f,
    lifeTimeMax: 15.0f, spinBySpeedScale: 0.0f, spinDegPerSecMin: 200.0f, spinDegPerSecMax: 600.0f, gravity: 8.0f, verticalBoost: 1.2f,
    verticalBoostMinMul: 1, verticalBoostMaxMul: 2, speedDecayAfterTime: 0.1f, speedDecayUpToTime: 1.5f,
    speedDecayMinSpeedThreshold: 100.0f, speedDecayPerSecond: 400.0f, speedDecayGravAfterTime: 0.1f, speedDecayGravUpToTime: 3.0f,
    speedDecayGravMinSpeedThreshold: 100.0f, speedDecayGravPerSecond: 400.0f, fadeOutWhenLifeBelow: 0.5f, lightEmitterCollectRadius: 20.0f,
    Odds_MtlLrgRound: 15, Odds_MtlLrgTwist: 8, Odds_MtlSmlRound: 10, Odds_MtlSmlTwist: 2, Odds_StnSmlRound: 0, Odds_StnMedRound: 0,
    Odds_StnLrgRound: 0, collWith3do: false, bounceEvery: 1, minBounces: 1, maxBounces: 3, dieAfterBounce: false,
    bounceFrictionScale: 0.2f, bounceSpinDecay: 0.9f, triggerDefaultEvent: false, hitEventName: 0, createMarks: true, markType: 0,
    markScale: 1.0f, markColorA: {49, 49, 49, 47}, markColorB: {40, 40, 40, 83}, markDuration: 20.0f, enableTint: false,
    useHMapColorAtEmitPos: false, baseColor: {255, 255, 255, 255}, col_HUE_percentage: 0.01f, col_SAT_percentageMin: 0.1f,
    col_SAT_percentageMax: 0.1f, col_BRI_percentageMin: 0.05f, col_BRI_percentageMax: 0.05f, fireSmokeTrailPercentage: 0,
    fireSmokeParam: 0, fireTrailPercentage: 0, fireTrailParam: 0, smokeTrailPercentage: 0, smokeTrailParam: 0,
};

const FXPARAM_EXPLO_AT_OBJ_CENTER fxparam_droid_explo = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.5f, 0.2f, 0.0f), pLocName: 0,
    atBSphereCenter: true, minCount: 0, maxCount: 0, minScatterRadiusScale: 0.0f, maxScatterRadiusScale: 0.0f, minDiameterScale: 2.0f,
    diameterRndAddScale: 1.5f, speedScale: 1.0f, speedScaleRndAdd: 0.6f, rotMinDPS: 12, rotMaxDPS: 20, startDelay: -0.25f,
    createLight: true, createDetail: false, createGlowSingle: true, createGlowEvery: false,
};

const FXPARAM_EXPLO_ARRAY fxparam_droid_array_xplo = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 3.0f, 1.0f},
    numExplosMin: 8, numExplosMax: 8, releasePerSecMin: 70.0f, releasePerSecMax: 75.0f, exploParam: &fxparam_droid_explo,
    emitterMoveDir: VEC3(0.0f, 16.0f, 0.0f), emitterGravity: 0.0f, smoke: 1, smkDiameter: 0.5f, smkDiameterAdd: 1.0f, smkGrowth: 0.6f,
    smkAniSpd: 8.0f, smkAniSpdAdd: 2.0f, smkStartFrm: 2.0f, smkDelay: 0.0f, smkFadeOut: 80.0f,
    smkColors: {{25, 25, 30, 93}, {29, 29, 29, 106}},
};

const FXPARAM_ScorchMark fxparam_droid_scorch_mark = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    type: 0, stMode: false, gndScaleXmin: 1.0f, gndScaleXmax: 1.0f, gndScaleZmin: 1.0f, gndScaleZmax: 1.0f, gndRaiseY: 0.1f,
    gndMinAlpha: 100, gndMaxAlpha: 100, gndColor: {0, 0, 0, 255}, gndLifeTime: 20.0f, fltScaleXmin: 1.0f, fltScaleXmax: 1.0f,
    fltScaleZmin: 1.0f, fltScaleZmax: 1.0f, fltRaiseY: 0.5f, fltMinAlpha: 100, fltMaxAlpha: 100, fltColor: {0, 0, 0, 255},
    fltLifeTime: 20.0f, maxRndRotate: 180.0f,
};

FxPart vfx_droid_xplo_parts[] = {
    {FX_EXPLO_LIGHT, &fxparam_droid_light},
    {FX_SCORCH_MARK, &fxparam_droid_scorch_mark},
    {FX_FINAL_DEBRIS, &fxparam_droid_debris},
    {FX_EXPLO_ARRAY, &fxparam_droid_array_xplo},
    {FX_LIST_END},
};

FxBranch vfx_droid_xplo_branches[] = {{0, FX_ALWAYS, vfx_droid_xplo_parts}};
FxGroup vfx_droid_xplo_group = {0, 1, vfx_droid_xplo_branches};
FxEvent vfx_droid_xplo[] = {{"all", 0, false, {group: &vfx_droid_xplo_group}}};

const FXPARAM_EXPLO_AT_OBJ_CENTER fxparam_int_droid_explo = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    atBSphereCenter: true, minCount: 0, maxCount: 0, minScatterRadiusScale: 0.0f, maxScatterRadiusScale: 0.0f, minDiameterScale: 2.0f,
    diameterRndAddScale: 1.5f, speedScale: 1.0f, speedScaleRndAdd: 0.6f, rotMinDPS: 12, rotMaxDPS: 20, startDelay: -0.25f,
    createLight: true, createDetail: false, createGlowSingle: true, createGlowEvery: false,
};

const FXPARAM_EXPLO_ARRAY fxparam_int_droid_array_xplo = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 3.0f, 1.0f},
    numExplosMin: 8, numExplosMax: 8, releasePerSecMin: 70.0f, releasePerSecMax: 75.0f, exploParam: &fxparam_int_droid_explo,
    emitterMoveDir: VEC3(0.0f, 4.0f, 0.0f), emitterGravity: 0.0f, smoke: 1, smkDiameter: 0.5f, smkDiameterAdd: 1.0f, smkGrowth: 0.6f,
    smkAniSpd: 8.0f, smkAniSpdAdd: 2.0f, smkStartFrm: 2.0f, smkDelay: 0.0f, smkFadeOut: 80.0f,
    smkColors: {{25, 25, 30, 93}, {29, 29, 29, 106}},
};

FxPart vfx_intdroid_xplo_parts[] = {
    {FX_EXPLO_LIGHT, &fxparam_droid_light},
    {FX_FINAL_DEBRIS, &fxparam_droid_debris},
    {FX_EXPLO_ARRAY, &fxparam_int_droid_array_xplo},
    {FX_LIST_END},
};

FxBranch vfx_intdroid_xplo_branches[] = {{0, FX_ALWAYS, vfx_intdroid_xplo_parts}};
FxGroup vfx_intdroid_xplo_group = {0, 1, vfx_intdroid_xplo_branches};
FxEvent vfx_intdroid_xplo[] = {{"all", 0, false, {group: &vfx_intdroid_xplo_group}}};

const FXPARAM_FIRE_SMOKE fxparam_sand_crawler_fs_01_flt = {
    pPrio: 0, pProtected: false, pAttached: true, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 25.0f, 1.0f},
    sizeOfPool: 80, numParticlesMin: 50, numParticlesMax: 350, releasePerSecMin: 150.0f, releasePerSecMax: 150.0f, lightRadius: 4.0f,
    lightSetting: 0, emitRadiusMin: 0.0f, emitRadiusMax: 0.0f, emitAngleMin: 0.0f, emitAngleMax: 0.0f, emitOutwardOnly: 0,
    emitSpeedMin: 3.0f, emitSpeedMax: 3.0f, emitSizeMin: 3.0f, emitSizeMax: 4.0f, sizeSquishMin: 0.8f, sizeSquishMax: 1.2f, rotMinDPS: 12,
    rotMaxDPS: 20, fireAnimTimeScaleMin: 3.0f, fireAnimTimeScaleMax: 3.0f, fireSizeGrowMin: 0.0f, fireSizeGrowMax: 0.0f,
    fireTint: {{255, 230, 230, 255}, {230, 230, 230, 255}}, smokeAnimTimeScaleMin: 2.0f, smokeAnimTimeScaleMax: 2.0f,
    smokeSizeGrowMin: 0.4f, smokeSizeGrowMax: 0.8f, smokeSizeAscendMin: 0.0f, smokeSizeAscendMax: 0.0f,
    smokeTintS: {{120, 120, 120, 0}, {80, 80, 80, 0}}, smokeTintE: {{32, 32, 32, 0}, {0, 0, 0, 0}}, smokeTintSpeedMin: 6.0f,
    smokeTintSpeedMax: 6.0f, smokeAlphaMin: 128, smokeAlphaMax: 200, smokeAlphaFadeSpeedMin: 200.0f, smokeAlphaFadeSpeedMax: 200.0f,
    renderExploFirstFrame: 4.0f, renderExploTransitionFrame: 14.0f, renderExploLastFrame: 32.0f, renderSmokeTransitionScale: 0.7f,
};

const void *sand_crawler_debris_flt_choices[] = {
    &fxparam_sand_crawler_fs_01_flt, &fxparam_debris_trail_fire_only_burst_flt, &fxparam_debris_trail_fire_only_burst_flt,
    &fxparam_debris_trail_smoke_only_flt,
};

FxChoice sand_crawler_debris_flt_choice = {4, 0, 0, sand_crawler_debris_flt_choices};

const FXPARAM_FinalDebris fxparam_sand_crawler_debris_flt = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 70.0f, 1.0f},
    sizeOfPool: 96, preRollSec: 0.0f, shapeDebris: true, numToEmitMin: 10, numToEmitMax: 10, releasePerSecMin: 0.0f,
    releasePerSecMax: 0.0f, emitRadiusMin: 0.0f, emitRadiusMax: 1.0f, emitHeightMin: 0.0f, emitHeightMax: 0.0f, emitOutwardOnly: true,
    particleVolumeInM3: 0.01f, sizeUpscaleMax: 1.0f, minOf1perVolume: true, subMatrixName: 0, size: 0.8f, sizeMinMul: 3, sizeMaxMul: 10,
    emitAngleMin: 0.0f, emitAngleMax: 80.0f, parentObjSpeedScale: 0.8f, speed: 30.0f, speedMinMul: 4, speedMaxMul: 8, lifeTimeMin: 5.0f,
    lifeTimeMax: 15.0f, spinBySpeedScale: 0.0f, spinDegPerSecMin: 200.0f, spinDegPerSecMax: 600.0f, gravity: 140.0f, verticalBoost: 8.0f,
    verticalBoostMinMul: 4, verticalBoostMaxMul: 6, speedDecayAfterTime: 0.1f, speedDecayUpToTime: 1.5f,
    speedDecayMinSpeedThreshold: 100.0f, speedDecayPerSecond: 400.0f, speedDecayGravAfterTime: 0.1f, speedDecayGravUpToTime: 4.0f,
    speedDecayGravMinSpeedThreshold: 100.0f, speedDecayGravPerSecond: 500.0f, fadeOutWhenLifeBelow: 0.5f,
    lightEmitterCollectRadius: 200.0f, Odds_MtlLrgRound: 15, Odds_MtlLrgTwist: 5, Odds_MtlSmlRound: 10, Odds_MtlSmlTwist: 5,
    Odds_StnSmlRound: 0, Odds_StnMedRound: 0, Odds_StnLrgRound: 0, collWith3do: false, bounceEvery: 1, minBounces: 1, maxBounces: 1,
    dieAfterBounce: false, bounceFrictionScale: 0.2f, bounceSpinDecay: 0.9f, triggerDefaultEvent: false, hitEventName: 0,
    createMarks: true, markType: 0, markScale: 1.0f, markColorA: {49, 49, 49, 47}, markColorB: {40, 40, 40, 83}, markDuration: 20.0f,
    enableTint: false, useHMapColorAtEmitPos: false, baseColor: {255, 255, 255, 255}, col_HUE_percentage: 0.01f,
    col_SAT_percentageMin: 0.1f, col_SAT_percentageMax: 0.1f, col_BRI_percentageMin: 0.05f, col_BRI_percentageMax: 0.05f,
    fireSmokeTrailPercentage: 25, fireSmokeParam: FX_ONE_OF(sand_crawler_debris_flt_choice), fireTrailPercentage: 0, fireTrailParam: 0,
    smokeTrailPercentage: 0, smokeTrailParam: 0,
};

FxPart vfx_sand_crawler_xplo_parts[] = {
    {FX_FINAL_DEBRIS, &fxparam_sand_crawler_debris_flt},
    {FX_EXPLO_CLUSTER, &fxg_cluster_xplo_medium_flt},
    {FX_EXPLO_LIGHT, &fxg_light_medium_flt},
    {FX_LIST_END},
};

FxBranch vfx_sand_crawler_xplo_branches[] = {{0, FX_ALWAYS, vfx_sand_crawler_xplo_parts}};
FxGroup vfx_sand_crawler_xplo_group = {0, 1, vfx_sand_crawler_xplo_branches};
FxEvent vfx_sand_crawler_xplo[] = {{"all", 0, false, {group: &vfx_sand_crawler_xplo_group}}};

const FXPARAM_FireBurst fxparam_debris_fire_multiplayer_base_explo = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f}, lod: {{1000.0f, 3000.0f, 5000.0f}},
    sizeOfPool: 32, numParticlesMin: -1, numParticlesMax: 0, releasePerSecMin: 80.0f, releasePerSecMax: 80.0f, emitSpeedMin: 0.0f,
    emitSpeedMax: 0.0f, animTimeScaleMin: 3.0f, animTimeScaleMax: 3.0f, emitSizeMin: 5.0f, emitSizeMax: 10.0f, sizeGrowMin: 0.0f,
    sizeGrowMax: 0.0f, sizeSquishMin: 1.0f, sizeSquishMax: 1.0f, rotMinDPS: 12, rotMaxDPS: 20, emitRadiusMin: 0.0f, emitRadiusMax: 0.0f,
    emitAngleMin: 2.0f, emitAngleMax: 8.0f, emitOutwardOnly: 0, attached: 0, lightRadius: 0.0f, lightSetting: 0,
    emitterMoveDir: VEC3(0.0f, 0.0f, 0.0f), offsetVector: VEC3(0.0f, 0.0f, 0.0f), enableTint: 0, tint: {{0, 0, 0, 0}, {0, 0, 0, 0}},
};

const FXPARAM_FinalDebris fxparam_debris_multiplayer_base_explo = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f},
    sizeOfPool: 160, preRollSec: 0.0f, shapeDebris: true, numToEmitMin: 10, numToEmitMax: 10, releasePerSecMin: 0.0f,
    releasePerSecMax: 0.0f, emitRadiusMin: 0.0f, emitRadiusMax: 1.0f, emitHeightMin: 0.0f, emitHeightMax: 0.0f, emitOutwardOnly: true,
    particleVolumeInM3: 0.05f, sizeUpscaleMax: 1.0f, minOf1perVolume: true, subMatrixName: 0, size: 2.0f, sizeMinMul: 1, sizeMaxMul: 4,
    emitAngleMin: 0.0f, emitAngleMax: 180.0f, parentObjSpeedScale: 0.0f, speed: 60.0f, speedMinMul: 3, speedMaxMul: 6, lifeTimeMin: 4.0f,
    lifeTimeMax: 15.0f, spinBySpeedScale: 3.0f, spinDegPerSecMin: 0.0f, spinDegPerSecMax: 0.0f, gravity: 160.0f, verticalBoost: 30.0f,
    verticalBoostMinMul: 4, verticalBoostMaxMul: 8, speedDecayAfterTime: 0.1f, speedDecayUpToTime: 1.5f,
    speedDecayMinSpeedThreshold: 100.0f, speedDecayPerSecond: 400.0f, speedDecayGravAfterTime: 0.1f, speedDecayGravUpToTime: 1.0f,
    speedDecayGravMinSpeedThreshold: 100.0f, speedDecayGravPerSecond: 400.0f, fadeOutWhenLifeBelow: 0.5f,
    lightEmitterCollectRadius: 200.0f, Odds_MtlLrgRound: 15, Odds_MtlLrgTwist: 10, Odds_MtlSmlRound: 4, Odds_MtlSmlTwist: 3,
    Odds_StnSmlRound: 0, Odds_StnMedRound: 0, Odds_StnLrgRound: 0, collWith3do: false, bounceEvery: 2, minBounces: 1, maxBounces: 1,
    dieAfterBounce: false, bounceFrictionScale: 0.2f, bounceSpinDecay: 0.9f, triggerDefaultEvent: false, hitEventName: 0,
    createMarks: true, markType: 0, markScale: 1.0f, markColorA: {49, 49, 49, 47}, markColorB: {40, 40, 40, 83}, markDuration: 20.0f,
    enableTint: false, useHMapColorAtEmitPos: false, baseColor: {255, 255, 255, 255}, col_HUE_percentage: 0.01f,
    col_SAT_percentageMin: 0.1f, col_SAT_percentageMax: 0.1f, col_BRI_percentageMin: 0.05f, col_BRI_percentageMax: 0.05f,
    fireSmokeTrailPercentage: 0, fireSmokeParam: 0, fireTrailPercentage: 15, fireTrailParam: &fxparam_debris_fire_multiplayer_base_explo,
    smokeTrailPercentage: 0, smokeTrailParam: 0,
};

const FXPARAM_ExploLight fxparam_light_multiplayer_base_explo = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    localOffset: VEC3(0.0f, 0.0f, 0.0f), radius: 300.0f, totalTimeMin: 0.8f, totalTimeMax: 0.8f, fadeBeforeEndMin: 0.2f,
    fadeBeforeEndMax: 0.2f, defaultPalette: 1, defaultModPalette: 0, modulationSpeed: 0.0f, numColors: 0,
    colors: {
        {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150},
        {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150},
        {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150},
    },
};

const FXPARAM_EXPLO_CLUSTER fxparam_explo_multiplayer_base_explo = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    useObjPos: false, useClsnP: false, useObjBSphere: true, usePropertyName: 0, minCount: 12, maxCount: 12, radius: 0.1f, radiusMinMul: 9,
    radiusMaxMul: 9, scatterShape: VEC3(0.5f, 1.0f, 0.5f), useUpperSphereHalfOnly: false, sizeRadRelative: true, size: 0.8f, sizeMinMul: 1,
    sizeMaxMul: 3, animSpeed: 8.75f, animSpeedMinMul: 2, animSpeedMaxMul: 5, rotate: 3.0f, rotateMinMul: 1, rotateMaxMul: 3,
    rndDelay: -3.0f, rndDelayMinMul: 1, rndDelayMaxMul: 1, firstAtCenter: true, firstExtraScale: 1.0f, firstFrameOffset: 3.0f,
    firstDisplace: VEC3(0.0f, 0.0f, 0.0f), createLight: true, createLightEvery: false, createDetail: false, createDetailEvery: false,
    createGlow: true, createGlowEvery: false, glowScale: 10.0f,
};

const FXPARAM_SmokeMaverick fxparam_smoke_multiplayer_base_explo = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 120.0f, 0.0f), pLocName: 0,
    startsAtHit: false, diameter: 100.0f, diameterAdd: 0.0f, growth: 35.0f, aniSpd: 2.0f, aniSpdAdd: 0.0f, startFrm: 0.0f, delay: 0.0f,
    fadeOut: 50.0f, colors: {{0, 0, 0, 106}, {0, 0, 0, 151}}, parentObjSpeedScale: 1.0f, velocity: VEC3(0.0f, 0.2f, 0.0f),
    unk_58: VEC3(0.0f, 0.0f, 0.0f),
};

FxPart vfx_multiplayer_base_xplo_parts[] = {
    {FX_FINAL_DEBRIS, &fxparam_debris_multiplayer_base_explo},
    {FX_EXPLO_CLUSTER, &fxparam_explo_multiplayer_base_explo},
    {FX_EXPLO_LIGHT, &fxparam_light_multiplayer_base_explo},
    {FX_SMOKE_MAVERICK, &fxparam_smoke_multiplayer_base_explo},
    {FX_LIST_END},
};

FxBranch vfx_multiplayer_base_xplo_branches[] = {{0, FX_ALWAYS, vfx_multiplayer_base_xplo_parts}};
FxGroup vfx_multiplayer_base_xplo_group = {0, 1, vfx_multiplayer_base_xplo_branches};
FxEvent vfx_multiplayer_base_xplo[] = {{"all", 0, false, {group: &vfx_multiplayer_base_xplo_group}}};

const FXPARAM_FireBurst fxparam_debris_fire_cloaking_device = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f}, lod: {{1000.0f, 3000.0f, 5000.0f}},
    sizeOfPool: 32, numParticlesMin: -1, numParticlesMax: 0, releasePerSecMin: 80.0f, releasePerSecMax: 80.0f, emitSpeedMin: 0.0f,
    emitSpeedMax: 0.0f, animTimeScaleMin: 3.0f, animTimeScaleMax: 3.0f, emitSizeMin: 5.0f, emitSizeMax: 10.0f, sizeGrowMin: 0.0f,
    sizeGrowMax: 0.0f, sizeSquishMin: 1.0f, sizeSquishMax: 1.0f, rotMinDPS: 12, rotMaxDPS: 20, emitRadiusMin: 0.0f, emitRadiusMax: 0.0f,
    emitAngleMin: 2.0f, emitAngleMax: 8.0f, emitOutwardOnly: 0, attached: 0, lightRadius: 0.0f, lightSetting: 0,
    emitterMoveDir: VEC3(0.0f, 0.0f, 0.0f), offsetVector: VEC3(0.0f, 0.0f, 0.0f), enableTint: 0, tint: {{0, 0, 0, 0}, {0, 0, 0, 0}},
};

const FXPARAM_FinalDebris fxparam_debris_cloaking_device = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 40.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f},
    sizeOfPool: 256, preRollSec: 0.0f, shapeDebris: false, numToEmitMin: 256, numToEmitMax: 256, releasePerSecMin: 800.0f,
    releasePerSecMax: 1000.0f, emitRadiusMin: 20.0f, emitRadiusMax: 80.0f, emitHeightMin: 0.0f, emitHeightMax: 200.0f,
    emitOutwardOnly: true, particleVolumeInM3: 0.05f, sizeUpscaleMax: 1.0f, minOf1perVolume: true, subMatrixName: 0, size: 3.0f,
    sizeMinMul: 2, sizeMaxMul: 8, emitAngleMin: 20.0f, emitAngleMax: 110.0f, parentObjSpeedScale: 0.0f, speed: 50.0f, speedMinMul: 5,
    speedMaxMul: 7, lifeTimeMin: 4.0f, lifeTimeMax: 8.0f, spinBySpeedScale: 5.0f, spinDegPerSecMin: 0.0f, spinDegPerSecMax: 0.0f,
    gravity: 160.0f, verticalBoost: 1.0f, verticalBoostMinMul: 1, verticalBoostMaxMul: 1, speedDecayAfterTime: 0.1f,
    speedDecayUpToTime: 1.0f, speedDecayMinSpeedThreshold: 80.0f, speedDecayPerSecond: 100.0f, speedDecayGravAfterTime: 0.1f,
    speedDecayGravUpToTime: 1.0f, speedDecayGravMinSpeedThreshold: 100.0f, speedDecayGravPerSecond: 500.0f, fadeOutWhenLifeBelow: 0.5f,
    lightEmitterCollectRadius: 200.0f, Odds_MtlLrgRound: 10, Odds_MtlLrgTwist: 10, Odds_MtlSmlRound: 5, Odds_MtlSmlTwist: 5,
    Odds_StnSmlRound: 0, Odds_StnMedRound: 0, Odds_StnLrgRound: 0, collWith3do: false, bounceEvery: 0, minBounces: 1, maxBounces: 3,
    dieAfterBounce: true, bounceFrictionScale: 0.2f, bounceSpinDecay: 0.9f, triggerDefaultEvent: false, hitEventName: 0,
    createMarks: false, markType: 0, markScale: 1.0f, markColorA: {49, 49, 49, 47}, markColorB: {40, 40, 40, 83}, markDuration: 20.0f,
    enableTint: false, useHMapColorAtEmitPos: false, baseColor: {255, 255, 255, 255}, col_HUE_percentage: 0.01f,
    col_SAT_percentageMin: 0.1f, col_SAT_percentageMax: 0.1f, col_BRI_percentageMin: 0.05f, col_BRI_percentageMax: 0.05f,
    fireSmokeTrailPercentage: 0, fireSmokeParam: 0, fireTrailPercentage: 15, fireTrailParam: &fxparam_debris_fire_cloaking_device,
    smokeTrailPercentage: 0, smokeTrailParam: 0,
};

const FXPARAM_ExploLight fxparam_light_cloaking_device = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    localOffset: VEC3(0.0f, 0.0f, 0.0f), radius: 300.0f, totalTimeMin: 1.0f, totalTimeMax: 1.0f, fadeBeforeEndMin: 0.2f,
    fadeBeforeEndMax: 0.2f, defaultPalette: 1, defaultModPalette: 0, modulationSpeed: 0.0f, numColors: 0,
    colors: {
        {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150},
        {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150},
        {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150},
    },
};

const FXPARAM_EXPLO_CLUSTER fxparam_explo_cloaking_device = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 100.0f, 0.0f), pLocName: 0,
    useObjPos: true, useClsnP: false, useObjBSphere: false, usePropertyName: 0, minCount: 10, maxCount: 10, radius: 15.0f, radiusMinMul: 9,
    radiusMaxMul: 11, scatterShape: VEC3(1.0f, 2.0f, 1.0f), useUpperSphereHalfOnly: false, sizeRadRelative: false, size: 15.0f,
    sizeMinMul: 6, sizeMaxMul: 10, animSpeed: 8.75f, animSpeedMinMul: 3, animSpeedMaxMul: 8, rotate: 3.0f, rotateMinMul: 1,
    rotateMaxMul: 3, rndDelay: -3.0f, rndDelayMinMul: 1, rndDelayMaxMul: 1, firstAtCenter: true, firstExtraScale: 2.0f,
    firstFrameOffset: 3.0f, firstDisplace: VEC3(0.0f, 0.0f, 0.0f), createLight: true, createLightEvery: false, createDetail: false,
    createDetailEvery: false, createGlow: true, createGlowEvery: false, glowScale: 4.0f,
};

const FXPARAM_Shocksphere fxparam_shk_sphere_cloaking_device = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 110.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f},
    useObjectShape: 0, expandRetract: 1, atBSphereCenter: 0, alwaysUpright: 0, startShape: VEC3(1.0f, 2.0f, 1.0f),
    endShape: VEC3(1.0f, 2.0f, 1.0f), startSizeMin: 100.0f, startSizeMax: 100.0f, endSizeMin: 180.0f, endSizeMax: 180.0f, timeMin: 0.2f,
    timeMax: 0.2f, timeAlphaFadeStart: 0.6f, timeIntoScale: 0.4f, attach2Object: 0, customTint: 1, tintIsRange: 1, alternateTexture: 0,
    tintA: {233, 237, 31, 183}, tintB: {128, 33, 23, 97}, spinMajorAxisOnly: 0, minSpinDeg: 300.0f, maxSpinDeg: 500.0f,
    dirAndSpeed: VEC3(0.0f, 0.0f, 0.0f),
};

FxPart vfx_cloaking_device_xplo_parts[] = {
    {FX_FINAL_DEBRIS, &fxparam_debris_cloaking_device},
    {FX_EXPLO_CLUSTER, &fxparam_explo_cloaking_device},
    {FX_EXPLO_LIGHT, &fxparam_light_cloaking_device},
    {FX_SHOCKSPHERE, &fxparam_shk_sphere_cloaking_device},
    {FX_LIST_END},
};

FxBranch vfx_cloaking_device_xplo_branches[] = {{0, FX_ALWAYS, vfx_cloaking_device_xplo_parts}};
FxGroup vfx_cloaking_device_xplo_group = {0, 1, vfx_cloaking_device_xplo_branches};
FxEvent vfx_cloaking_device_xplo[] = {{"all", 0, false, {group: &vfx_cloaking_device_xplo_group}}};

const FXPARAM_FIRE_SMOKE fxparam_debris_fire_tatooine_bld_xplo_flt = {
    pPrio: 0, pProtected: false, pAttached: true, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 40.0f, 1.0f},
    sizeOfPool: 80, numParticlesMin: 50, numParticlesMax: 350, releasePerSecMin: 130.0f, releasePerSecMax: 130.0f, lightRadius: 4.0f,
    lightSetting: 0, emitRadiusMin: 0.0f, emitRadiusMax: 0.0f, emitAngleMin: 0.0f, emitAngleMax: 0.0f, emitOutwardOnly: 0,
    emitSpeedMin: 2.0f, emitSpeedMax: 2.0f, emitSizeMin: 4.0f, emitSizeMax: 4.0f, sizeSquishMin: 0.8f, sizeSquishMax: 1.2f, rotMinDPS: 12,
    rotMaxDPS: 20, fireAnimTimeScaleMin: 3.0f, fireAnimTimeScaleMax: 3.0f, fireSizeGrowMin: 1.0f, fireSizeGrowMax: 1.0f,
    fireTint: {{255, 230, 230, 255}, {230, 230, 230, 255}}, smokeAnimTimeScaleMin: 3.5f, smokeAnimTimeScaleMax: 3.5f,
    smokeSizeGrowMin: 0.4f, smokeSizeGrowMax: 0.8f, smokeSizeAscendMin: 0.0f, smokeSizeAscendMax: 0.0f,
    smokeTintS: {{120, 120, 120, 0}, {80, 80, 80, 0}}, smokeTintE: {{32, 32, 32, 0}, {0, 0, 0, 0}}, smokeTintSpeedMin: 6.0f,
    smokeTintSpeedMax: 6.0f, smokeAlphaMin: 128, smokeAlphaMax: 200, smokeAlphaFadeSpeedMin: 200.0f, smokeAlphaFadeSpeedMax: 200.0f,
    renderExploFirstFrame: 4.0f, renderExploTransitionFrame: 14.0f, renderExploLastFrame: 32.0f, renderSmokeTransitionScale: 0.7f,
};

const FXPARAM_FinalDebris fxparam_debris_tatooine_bld_xplo_flt = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 70.0f, 1.0f},
    sizeOfPool: 96, preRollSec: 0.0f, shapeDebris: true, numToEmitMin: 10, numToEmitMax: 10, releasePerSecMin: 0.0f,
    releasePerSecMax: 0.0f, emitRadiusMin: 0.0f, emitRadiusMax: 1.0f, emitHeightMin: 0.0f, emitHeightMax: 0.0f, emitOutwardOnly: true,
    particleVolumeInM3: 0.01f, sizeUpscaleMax: 1.0f, minOf1perVolume: true, subMatrixName: 0, size: 0.8f, sizeMinMul: 4, sizeMaxMul: 8,
    emitAngleMin: 0.0f, emitAngleMax: 180.0f, parentObjSpeedScale: 0.8f, speed: 40.0f, speedMinMul: 4, speedMaxMul: 6, lifeTimeMin: 5.0f,
    lifeTimeMax: 15.0f, spinBySpeedScale: 0.0f, spinDegPerSecMin: 300.0f, spinDegPerSecMax: 800.0f, gravity: 180.0f, verticalBoost: 3.0f,
    verticalBoostMinMul: 1, verticalBoostMaxMul: 2, speedDecayAfterTime: 0.1f, speedDecayUpToTime: 1.5f,
    speedDecayMinSpeedThreshold: 100.0f, speedDecayPerSecond: 400.0f, speedDecayGravAfterTime: 0.1f, speedDecayGravUpToTime: 4.0f,
    speedDecayGravMinSpeedThreshold: 100.0f, speedDecayGravPerSecond: 260.0f, fadeOutWhenLifeBelow: 0.5f,
    lightEmitterCollectRadius: 200.0f, Odds_MtlLrgRound: 0, Odds_MtlLrgTwist: 0, Odds_MtlSmlRound: 0, Odds_MtlSmlTwist: 3,
    Odds_StnSmlRound: 0, Odds_StnMedRound: 0, Odds_StnLrgRound: 10, collWith3do: false, bounceEvery: 1, minBounces: 1, maxBounces: 3,
    dieAfterBounce: false, bounceFrictionScale: 0.2f, bounceSpinDecay: 0.8f, triggerDefaultEvent: false, hitEventName: 0,
    createMarks: true, markType: 0, markScale: 0.6f, markColorA: {49, 49, 49, 47}, markColorB: {40, 40, 40, 83}, markDuration: 20.0f,
    enableTint: false, useHMapColorAtEmitPos: false, baseColor: {255, 255, 255, 255}, col_HUE_percentage: 0.01f,
    col_SAT_percentageMin: 0.1f, col_SAT_percentageMax: 0.1f, col_BRI_percentageMin: 0.05f, col_BRI_percentageMax: 0.05f,
    fireSmokeTrailPercentage: 4, fireSmokeParam: &fxparam_debris_fire_tatooine_bld_xplo_flt, fireTrailPercentage: 0, fireTrailParam: 0,
    smokeTrailPercentage: 0, smokeTrailParam: 0,
};

const FXPARAM_FIRE_SMOKE fxparam_debris_fire_tatooine_bld_xplo = {
    pPrio: 0, pProtected: false, pAttached: true, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 10.0f, 1.0f},
    sizeOfPool: 80, numParticlesMin: 50, numParticlesMax: 350, releasePerSecMin: 130.0f, releasePerSecMax: 130.0f, lightRadius: 4.0f,
    lightSetting: 0, emitRadiusMin: 0.0f, emitRadiusMax: 0.0f, emitAngleMin: 0.0f, emitAngleMax: 0.0f, emitOutwardOnly: 0,
    emitSpeedMin: 2.0f, emitSpeedMax: 2.0f, emitSizeMin: 1.0f, emitSizeMax: 1.0f, sizeSquishMin: 0.8f, sizeSquishMax: 1.2f, rotMinDPS: 12,
    rotMaxDPS: 20, fireAnimTimeScaleMin: 3.0f, fireAnimTimeScaleMax: 3.0f, fireSizeGrowMin: 1.0f, fireSizeGrowMax: 1.0f,
    fireTint: {{255, 230, 230, 255}, {230, 230, 230, 255}}, smokeAnimTimeScaleMin: 3.5f, smokeAnimTimeScaleMax: 3.5f,
    smokeSizeGrowMin: 0.4f, smokeSizeGrowMax: 0.8f, smokeSizeAscendMin: 0.0f, smokeSizeAscendMax: 0.0f,
    smokeTintS: {{120, 120, 120, 0}, {80, 80, 80, 0}}, smokeTintE: {{32, 32, 32, 0}, {0, 0, 0, 0}}, smokeTintSpeedMin: 6.0f,
    smokeTintSpeedMax: 6.0f, smokeAlphaMin: 128, smokeAlphaMax: 200, smokeAlphaFadeSpeedMin: 200.0f, smokeAlphaFadeSpeedMax: 200.0f,
    renderExploFirstFrame: 4.0f, renderExploTransitionFrame: 14.0f, renderExploLastFrame: 32.0f, renderSmokeTransitionScale: 0.7f,
};

const FXPARAM_FinalDebris fxparam_debris_tatooine_bld_xplo = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 70.0f, 1.0f},
    sizeOfPool: 96, preRollSec: 0.0f, shapeDebris: true, numToEmitMin: 10, numToEmitMax: 10, releasePerSecMin: 0.0f,
    releasePerSecMax: 0.0f, emitRadiusMin: 0.0f, emitRadiusMax: 1.0f, emitHeightMin: 0.0f, emitHeightMax: 0.0f, emitOutwardOnly: true,
    particleVolumeInM3: 0.01f, sizeUpscaleMax: 1.0f, minOf1perVolume: true, subMatrixName: 0, size: 0.2f, sizeMinMul: 4, sizeMaxMul: 8,
    emitAngleMin: 0.0f, emitAngleMax: 180.0f, parentObjSpeedScale: 0.8f, speed: 10.0f, speedMinMul: 1, speedMaxMul: 6, lifeTimeMin: 10.0f,
    lifeTimeMax: 30.0f, spinBySpeedScale: 0.0f, spinDegPerSecMin: 200.0f, spinDegPerSecMax: 600.0f, gravity: 80.0f, verticalBoost: 10.0f,
    verticalBoostMinMul: 1, verticalBoostMaxMul: 2, speedDecayAfterTime: 0.1f, speedDecayUpToTime: 1.5f,
    speedDecayMinSpeedThreshold: 100.0f, speedDecayPerSecond: 400.0f, speedDecayGravAfterTime: 0.1f, speedDecayGravUpToTime: 4.0f,
    speedDecayGravMinSpeedThreshold: 50.0f, speedDecayGravPerSecond: 500.0f, fadeOutWhenLifeBelow: 0.5f, lightEmitterCollectRadius: 200.0f,
    Odds_MtlLrgRound: 0, Odds_MtlLrgTwist: 0, Odds_MtlSmlRound: 0, Odds_MtlSmlTwist: 3, Odds_StnSmlRound: 0, Odds_StnMedRound: 0,
    Odds_StnLrgRound: 10, collWith3do: false, bounceEvery: 1, minBounces: 1, maxBounces: 3, dieAfterBounce: false,
    bounceFrictionScale: 0.2f, bounceSpinDecay: 0.8f, triggerDefaultEvent: false, hitEventName: 0, createMarks: true, markType: 0,
    markScale: 0.5f, markColorA: {49, 49, 49, 47}, markColorB: {40, 40, 40, 83}, markDuration: 40.0f, enableTint: false,
    useHMapColorAtEmitPos: false, baseColor: {255, 255, 255, 255}, col_HUE_percentage: 0.01f, col_SAT_percentageMin: 0.1f,
    col_SAT_percentageMax: 0.1f, col_BRI_percentageMin: 0.05f, col_BRI_percentageMax: 0.05f, fireSmokeTrailPercentage: 5,
    fireSmokeParam: &fxparam_debris_fire_tatooine_bld_xplo, fireTrailPercentage: 0, fireTrailParam: 0, smokeTrailPercentage: 0,
    smokeTrailParam: 0,
};

const FXPARAM_EXPLO_CLUSTER fxparam_explo_tatooine_bld_xplo = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    useObjPos: false, useClsnP: false, useObjBSphere: true, usePropertyName: 0, minCount: 8, maxCount: 8, radius: 0.1f, radiusMinMul: 8,
    radiusMaxMul: 10, scatterShape: VEC3(1.0f, 1.0f, 1.0f), useUpperSphereHalfOnly: true, sizeRadRelative: true, size: 0.3f, sizeMinMul: 3,
    sizeMaxMul: 5, animSpeed: 5.0f, animSpeedMinMul: 5, animSpeedMaxMul: 7, rotate: 5.0f, rotateMinMul: 1, rotateMaxMul: 3,
    rndDelay: -3.0f, rndDelayMinMul: 1, rndDelayMaxMul: 1, firstAtCenter: false, firstExtraScale: 1.0f, firstFrameOffset: 3.0f,
    firstDisplace: VEC3(0.0f, 0.0f, 0.0f), createLight: true, createLightEvery: false, createDetail: false, createDetailEvery: false,
    createGlow: true, createGlowEvery: false, glowScale: 2.0f,
};

const FXPARAM_ScorchMark fxparam_scorch_mark_tatooine_bld_xplo = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    type: 0, stMode: false, gndScaleXmin: 14.0f, gndScaleXmax: 14.0f, gndScaleZmin: 14.0f, gndScaleZmax: 14.0f, gndRaiseY: 0.1f,
    gndMinAlpha: 100, gndMaxAlpha: 100, gndColor: {0, 0, 0, 255}, gndLifeTime: 30.0f, fltScaleXmin: 70.0f, fltScaleXmax: 70.0f,
    fltScaleZmin: 70.0f, fltScaleZmax: 70.0f, fltRaiseY: 0.5f, fltMinAlpha: 100, fltMaxAlpha: 100, fltColor: {0, 0, 0, 255},
    fltLifeTime: 20.0f, maxRndRotate: 180.0f,
};

const FXPARAM_SmokeMaverick fxparam_smoke_tatooine_bld_xplo = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    startsAtHit: false, diameter: 4.0f, diameterAdd: 0.0f, growth: 4.0f, aniSpd: 4.0f, aniSpdAdd: 0.0f, startFrm: 0.0f, delay: 0.0f,
    fadeOut: 32.0f, colors: {{0, 0, 0, 43}, {0, 0, 0, 117}}, parentObjSpeedScale: 1.0f, velocity: VEC3(0.0f, 0.2f, 0.0f),
    unk_58: VEC3(0.0f, 0.0f, 0.0f),
};

const FXPARAM_SmokeMaverick fxparam_smoke_tatooine_bld_xplo_flt = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    startsAtHit: false, diameter: 50.0f, diameterAdd: 0.0f, growth: 5.0f, aniSpd: 2.0f, aniSpdAdd: 0.0f, startFrm: 0.0f, delay: 0.0f,
    fadeOut: 30.0f, colors: {{0, 0, 0, 41}, {0, 0, 0, 203}}, parentObjSpeedScale: 1.0f, velocity: VEC3(0.0f, 2.0f, 0.0f),
    unk_58: VEC3(0.0f, 0.0f, 0.0f),
};

FxPart vfx_tatooine_bld_xplo_ground_parts[] = {
    {FX_FINAL_DEBRIS, &fxparam_debris_tatooine_bld_xplo},
    {FX_EXPLO_CLUSTER, &fxparam_explo_tatooine_bld_xplo},
    {FX_SCORCH_MARK, &fxparam_scorch_mark_tatooine_bld_xplo},
    {FX_SMOKE_MAVERICK, &fxparam_smoke_tatooine_bld_xplo},
    {FX_LIST_END},
};

FxPart vfx_tatooine_bld_xplo_flight_parts[] = {
    {FX_FINAL_DEBRIS, &fxparam_debris_tatooine_bld_xplo_flt},
    {FX_EXPLO_CLUSTER, &fxparam_explo_tatooine_bld_xplo},
    {FX_EXPLO_LIGHT, &fxg_light_medium_flt},
    {FX_SCORCH_MARK, &fxparam_scorch_mark_tatooine_bld_xplo},
    {FX_SMOKE_MAVERICK, &fxparam_smoke_tatooine_bld_xplo_flt},
    {FX_LIST_END},
};

FxStep vfx_tatooine_bld_xplo_steps[] = {
    FX_START_PARTS_IF(FX_IN_FLIGHT, vfx_tatooine_bld_xplo_flight_parts, vfx_tatooine_bld_xplo_ground_parts),
    FX_STOP,
    FX_END,
};

FxEvent vfx_tatooine_bld_xplo[] = {{"all", 0, true, {steps: vfx_tatooine_bld_xplo_steps}}};

const FXPARAM_FIRE_SMOKE fxparam_dfs_tatooine_big_bld_xplo_flt = {
    pPrio: 0, pProtected: false, pAttached: true, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 120.0f, 1.0f},
    sizeOfPool: 80, numParticlesMin: 50, numParticlesMax: 350, releasePerSecMin: 130.0f, releasePerSecMax: 130.0f, lightRadius: 4.0f,
    lightSetting: 0, emitRadiusMin: 0.0f, emitRadiusMax: 0.0f, emitAngleMin: 0.0f, emitAngleMax: 0.0f, emitOutwardOnly: 0,
    emitSpeedMin: 2.0f, emitSpeedMax: 2.0f, emitSizeMin: 15.0f, emitSizeMax: 15.0f, sizeSquishMin: 0.8f, sizeSquishMax: 1.2f,
    rotMinDPS: 12, rotMaxDPS: 20, fireAnimTimeScaleMin: 3.0f, fireAnimTimeScaleMax: 3.0f, fireSizeGrowMin: 1.0f, fireSizeGrowMax: 1.0f,
    fireTint: {{255, 230, 230, 255}, {230, 230, 230, 255}}, smokeAnimTimeScaleMin: 3.5f, smokeAnimTimeScaleMax: 3.5f,
    smokeSizeGrowMin: 0.4f, smokeSizeGrowMax: 0.8f, smokeSizeAscendMin: 0.0f, smokeSizeAscendMax: 0.0f,
    smokeTintS: {{120, 120, 120, 0}, {80, 80, 80, 0}}, smokeTintE: {{32, 32, 32, 0}, {0, 0, 0, 0}}, smokeTintSpeedMin: 6.0f,
    smokeTintSpeedMax: 6.0f, smokeAlphaMin: 128, smokeAlphaMax: 200, smokeAlphaFadeSpeedMin: 200.0f, smokeAlphaFadeSpeedMax: 200.0f,
    renderExploFirstFrame: 4.0f, renderExploTransitionFrame: 14.0f, renderExploLastFrame: 32.0f, renderSmokeTransitionScale: 0.7f,
};

const FXPARAM_FinalDebris fxparam_d_tatooine_big_bld_xplo_flt = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 70.0f, 1.0f},
    sizeOfPool: 96, preRollSec: 0.0f, shapeDebris: true, numToEmitMin: 10, numToEmitMax: 10, releasePerSecMin: 0.0f,
    releasePerSecMax: 0.0f, emitRadiusMin: 0.0f, emitRadiusMax: 1.0f, emitHeightMin: 0.0f, emitHeightMax: 0.0f, emitOutwardOnly: true,
    particleVolumeInM3: 0.01f, sizeUpscaleMax: 1.0f, minOf1perVolume: true, subMatrixName: 0, size: 5.0f, sizeMinMul: 8, sizeMaxMul: 12,
    emitAngleMin: 0.0f, emitAngleMax: 60.0f, parentObjSpeedScale: 0.8f, speed: 160.0f, speedMinMul: 4, speedMaxMul: 6, lifeTimeMin: 5.0f,
    lifeTimeMax: 15.0f, spinBySpeedScale: 0.0f, spinDegPerSecMin: 300.0f, spinDegPerSecMax: 800.0f, gravity: 1200.0f, verticalBoost: 3.0f,
    verticalBoostMinMul: 1, verticalBoostMaxMul: 2, speedDecayAfterTime: 0.1f, speedDecayUpToTime: 1.5f,
    speedDecayMinSpeedThreshold: 100.0f, speedDecayPerSecond: 400.0f, speedDecayGravAfterTime: 0.1f, speedDecayGravUpToTime: 4.0f,
    speedDecayGravMinSpeedThreshold: 100.0f, speedDecayGravPerSecond: 250.0f, fadeOutWhenLifeBelow: 0.5f,
    lightEmitterCollectRadius: 200.0f, Odds_MtlLrgRound: 0, Odds_MtlLrgTwist: 0, Odds_MtlSmlRound: 0, Odds_MtlSmlTwist: 3,
    Odds_StnSmlRound: 0, Odds_StnMedRound: 0, Odds_StnLrgRound: 10, collWith3do: false, bounceEvery: 1, minBounces: 1, maxBounces: 3,
    dieAfterBounce: false, bounceFrictionScale: 0.2f, bounceSpinDecay: 0.8f, triggerDefaultEvent: false, hitEventName: 0,
    createMarks: true, markType: 0, markScale: 0.6f, markColorA: {49, 49, 49, 47}, markColorB: {40, 40, 40, 83}, markDuration: 20.0f,
    enableTint: false, useHMapColorAtEmitPos: false, baseColor: {255, 255, 255, 255}, col_HUE_percentage: 0.01f,
    col_SAT_percentageMin: 0.1f, col_SAT_percentageMax: 0.1f, col_BRI_percentageMin: 0.05f, col_BRI_percentageMax: 0.05f,
    fireSmokeTrailPercentage: 4, fireSmokeParam: &fxparam_dfs_tatooine_big_bld_xplo_flt, fireTrailPercentage: 0, fireTrailParam: 0,
    smokeTrailPercentage: 0, smokeTrailParam: 0,
};

const FXPARAM_ScorchMark fxparam_mark_tatooine_big_bld_xplo = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    type: 0, stMode: false, gndScaleXmin: 14.0f, gndScaleXmax: 14.0f, gndScaleZmin: 14.0f, gndScaleZmax: 14.0f, gndRaiseY: 0.1f,
    gndMinAlpha: 80, gndMaxAlpha: 100, gndColor: {0, 0, 0, 255}, gndLifeTime: 20.0f, fltScaleXmin: 200.0f, fltScaleXmax: 200.0f,
    fltScaleZmin: 200.0f, fltScaleZmax: 200.0f, fltRaiseY: 0.5f, fltMinAlpha: 100, fltMaxAlpha: 100, fltColor: {0, 0, 0, 255},
    fltLifeTime: 20.0f, maxRndRotate: 180.0f,
};

const FXPARAM_SmokeMaverick fxparam_s_tatooine_big_bld_xplo_flt = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    startsAtHit: false, diameter: 250.0f, diameterAdd: 0.0f, growth: 80.0f, aniSpd: 2.0f, aniSpdAdd: 0.0f, startFrm: 0.0f, delay: 0.0f,
    fadeOut: 40.0f, colors: {{0, 0, 0, 140}, {0, 0, 0, 140}}, parentObjSpeedScale: 1.0f, velocity: VEC3(0.0f, 10.0f, 0.0f),
    unk_58: VEC3(0.0f, 0.0f, 0.0f),
};

FxPart vfx_tatooine_big_bld_xplo_parts[] = {
    {FX_FINAL_DEBRIS, &fxparam_d_tatooine_big_bld_xplo_flt},
    {FX_EXPLO_CLUSTER, &fxparam_explo_tatooine_bld_xplo},
    {FX_EXPLO_LIGHT, &fxg_light_medium_flt},
    {FX_SCORCH_MARK, &fxparam_mark_tatooine_big_bld_xplo},
    {FX_SMOKE_MAVERICK, &fxparam_s_tatooine_big_bld_xplo_flt},
    {FX_LIST_END},
};

FxBranch vfx_tatooine_big_bld_xplo_branches[] = {{0, FX_ALWAYS, vfx_tatooine_big_bld_xplo_parts}};
FxGroup vfx_tatooine_big_bld_xplo_group = {0, 1, vfx_tatooine_big_bld_xplo_branches};
FxEvent vfx_tatooine_big_bld_xplo[] = {{"all", 0, false, {group: &vfx_tatooine_big_bld_xplo_group}}};

const FXPARAM_EXPLO_CLUSTER fxparam_explo_fondor_gen_fence = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, -20.0f, 0.0f), pLocName: 0,
    useObjPos: false, useClsnP: false, useObjBSphere: true, usePropertyName: 0, minCount: 15, maxCount: 15, radius: 1.3f, radiusMinMul: 1,
    radiusMaxMul: 1, scatterShape: VEC3(1.0f, 0.5f, 1.0f), useUpperSphereHalfOnly: true, sizeRadRelative: true, size: 0.2f, sizeMinMul: 2,
    sizeMaxMul: 5, animSpeed: 5.0f, animSpeedMinMul: 5, animSpeedMaxMul: 10, rotate: 5.0f, rotateMinMul: 1, rotateMaxMul: 3,
    rndDelay: -3.0f, rndDelayMinMul: 1, rndDelayMaxMul: 1, firstAtCenter: false, firstExtraScale: 1.0f, firstFrameOffset: 3.0f,
    firstDisplace: VEC3(0.0f, 0.0f, 0.0f), createLight: true, createLightEvery: false, createDetail: false, createDetailEvery: false,
    createGlow: true, createGlowEvery: false, glowScale: 3.0f,
};

FxPart vfx_fondor_gen_fence_xplo_fondor_shipyards_parts[] = {
    {FX_EXPLO_CLUSTER, &fxparam_explo_fondor_gen_fence},
    {FX_LIST_END},
};

FxBranch vfx_fondor_gen_fence_xplo_fondor_shipyards_branches[] = {{0, FX_ALWAYS, vfx_fondor_gen_fence_xplo_fondor_shipyards_parts}};
FxGroup vfx_fondor_gen_fence_xplo_fondor_shipyards_group = {0, 1, vfx_fondor_gen_fence_xplo_fondor_shipyards_branches};
FxEvent vfx_fondor_gen_fence_xplo[] = {{"lvl_W_05_FondorShipyards", 0, false, {group: &vfx_fondor_gen_fence_xplo_fondor_shipyards_group}}};

const FXPARAM_EXPLO_CLUSTER fxparam_explo_fondor_gen = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    useObjPos: false, useClsnP: false, useObjBSphere: true, usePropertyName: 0, minCount: 8, maxCount: 8, radius: 0.1f, radiusMinMul: 9,
    radiusMaxMul: 1, scatterShape: VEC3(1.0f, 0.5f, 1.0f), useUpperSphereHalfOnly: true, sizeRadRelative: true, size: 0.3f, sizeMinMul: 3,
    sizeMaxMul: 5, animSpeed: 5.0f, animSpeedMinMul: 5, animSpeedMaxMul: 7, rotate: 5.0f, rotateMinMul: 1, rotateMaxMul: 3,
    rndDelay: -3.0f, rndDelayMinMul: 1, rndDelayMaxMul: 1, firstAtCenter: false, firstExtraScale: 1.0f, firstFrameOffset: 3.0f,
    firstDisplace: VEC3(0.0f, 0.0f, 0.0f), createLight: true, createLightEvery: false, createDetail: false, createDetailEvery: false,
    createGlow: true, createGlowEvery: false, glowScale: 3.0f,
};

const FXPARAM_FireBurst fxparam_debris_fire_fondor_gen = {
    pPrio: 110, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 25.0f, 0.0f), 30.0f, 2.0f}, lod: {{2500.0f, 4000.0f, 9000.0f}},
    sizeOfPool: 64, numParticlesMin: 100, numParticlesMax: 100, releasePerSecMin: 40.0f, releasePerSecMax: 40.0f, emitSpeedMin: 0.0f,
    emitSpeedMax: 0.0f, animTimeScaleMin: 1.2f, animTimeScaleMax: 1.2f, emitSizeMin: 15.0f, emitSizeMax: 15.0f, sizeGrowMin: 0.0f,
    sizeGrowMax: 0.0f, sizeSquishMin: 0.9f, sizeSquishMax: 1.1f, rotMinDPS: 12, rotMaxDPS: 20, emitRadiusMin: 0.1f, emitRadiusMax: 0.1f,
    emitAngleMin: 0.0f, emitAngleMax: 10.0f, emitOutwardOnly: 0, attached: 1, lightRadius: 50.0f, lightSetting: 0,
    emitterMoveDir: VEC3(0.0f, 0.0f, 0.0f), offsetVector: VEC3(0.0f, 0.0f, 0.0f), enableTint: 0, tint: {{0, 0, 0, 0}, {0, 0, 0, 0}},
};

const FXPARAM_FinalDebris fxparam_debris_fondor_gen = {
    pPrio: 100, pProtected: false, pAttached: false, pOffset: VEC3(44.97f, 62.96f, 114.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 70.0f, 1.0f},
    sizeOfPool: 32, preRollSec: 0.0f, shapeDebris: false, numToEmitMin: 32, numToEmitMax: 32, releasePerSecMin: 0.0f,
    releasePerSecMax: 0.0f, emitRadiusMin: 20.0f, emitRadiusMax: 36.0f, emitHeightMin: 5.0f, emitHeightMax: 45.0f, emitOutwardOnly: true,
    particleVolumeInM3: 0.01f, sizeUpscaleMax: 1.0f, minOf1perVolume: true, subMatrixName: 0, size: 4.0f, sizeMinMul: 3, sizeMaxMul: 5,
    emitAngleMin: 4.0f, emitAngleMax: 60.0f, parentObjSpeedScale: 0.8f, speed: 20.0f, speedMinMul: 5, speedMaxMul: 7, lifeTimeMin: 5.0f,
    lifeTimeMax: 5.0f, spinBySpeedScale: 0.0f, spinDegPerSecMin: 300.0f, spinDegPerSecMax: 300.0f, gravity: 180.0f, verticalBoost: 0.0f,
    verticalBoostMinMul: 1, verticalBoostMaxMul: 1, speedDecayAfterTime: 100.0f, speedDecayUpToTime: 1.5f,
    speedDecayMinSpeedThreshold: 100.0f, speedDecayPerSecond: 400.0f, speedDecayGravAfterTime: 0.1f, speedDecayGravUpToTime: 4.0f,
    speedDecayGravMinSpeedThreshold: 100.0f, speedDecayGravPerSecond: 260.0f, fadeOutWhenLifeBelow: 0.5f, lightEmitterCollectRadius: 50.0f,
    Odds_MtlLrgRound: 6, Odds_MtlLrgTwist: 10, Odds_MtlSmlRound: 0, Odds_MtlSmlTwist: 0, Odds_StnSmlRound: 0, Odds_StnMedRound: 0,
    Odds_StnLrgRound: 0, collWith3do: true, bounceEvery: 1, minBounces: 1, maxBounces: 4, dieAfterBounce: true, bounceFrictionScale: 0.8f,
    bounceSpinDecay: 0.8f, triggerDefaultEvent: false, hitEventName: 0, createMarks: false, markType: 0, markScale: 0.6f,
    markColorA: {49, 49, 49, 47}, markColorB: {40, 40, 40, 83}, markDuration: 20.0f, enableTint: false, useHMapColorAtEmitPos: false,
    baseColor: {255, 255, 255, 255}, col_HUE_percentage: 0.01f, col_SAT_percentageMin: 0.1f, col_SAT_percentageMax: 0.1f,
    col_BRI_percentageMin: 0.05f, col_BRI_percentageMax: 0.05f, fireSmokeTrailPercentage: 0, fireSmokeParam: 0, fireTrailPercentage: 35,
    fireTrailParam: &fxparam_debris_fire_fondor_gen, smokeTrailPercentage: 0, smokeTrailParam: 0,
};

FxPart vfx_fondor_gen_xplo_fondor_shipyards_parts[] = {
    {FX_FINAL_DEBRIS, &fxparam_debris_fondor_gen},
    {FX_EXPLO_CLUSTER, &fxparam_explo_fondor_gen},
    {FX_EXPLO_LIGHT, &fxg_light_medium_flt},
    {FX_LIST_END},
};

FxBranch vfx_fondor_gen_xplo_fondor_shipyards_branches[] = {{0, FX_ALWAYS, vfx_fondor_gen_xplo_fondor_shipyards_parts}};
FxGroup vfx_fondor_gen_xplo_fondor_shipyards_group = {0, 1, vfx_fondor_gen_xplo_fondor_shipyards_branches};
FxEvent vfx_fondor_gen_xplo[] = {{"lvl_W_05_FondorShipyards", 0, false, {group: &vfx_fondor_gen_xplo_fondor_shipyards_group}}};

const FXPARAM_SmokeMaverick fxparam_smoke_spider_cave = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    startsAtHit: false, diameter: 4.0f, diameterAdd: 0.0f, growth: 0.5f, aniSpd: 1.0f, aniSpdAdd: 0.0f, startFrm: 0.0f, delay: 0.0f,
    fadeOut: 40.0f, colors: {{0, 0, 0, 167}, {0, 0, 0, 196}}, parentObjSpeedScale: 0.0f, velocity: VEC3(0.0f, 0.2f, 0.0f),
    unk_58: VEC3(0.0f, 0.0f, 0.0f),
};

const FXPARAM_FinalDebris fxparam_debris_spider_cave = {
    pPrio: 100, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 100.0f, 1.0f},
    sizeOfPool: 64, preRollSec: 0.0f, shapeDebris: false, numToEmitMin: 64, numToEmitMax: 64, releasePerSecMin: 0.0f,
    releasePerSecMax: 0.0f, emitRadiusMin: 0.0f, emitRadiusMax: 1.1f, emitHeightMin: 0.0f, emitHeightMax: 1.0f, emitOutwardOnly: true,
    particleVolumeInM3: 0.01f, sizeUpscaleMax: 1.0f, minOf1perVolume: true, subMatrixName: 0, size: 0.1f, sizeMinMul: 7, sizeMaxMul: 9,
    emitAngleMin: 3.0f, emitAngleMax: 90.0f, parentObjSpeedScale: 0.8f, speed: 0.2f, speedMinMul: 7, speedMaxMul: 9, lifeTimeMin: 25.0f,
    lifeTimeMax: 45.0f, spinBySpeedScale: 0.0f, spinDegPerSecMin: 500.0f, spinDegPerSecMax: 700.0f, gravity: 10.0f, verticalBoost: 0.0f,
    verticalBoostMinMul: 1, verticalBoostMaxMul: 1, speedDecayAfterTime: 100.0f, speedDecayUpToTime: 1.5f,
    speedDecayMinSpeedThreshold: 100.0f, speedDecayPerSecond: 400.0f, speedDecayGravAfterTime: 0.1f, speedDecayGravUpToTime: 4.0f,
    speedDecayGravMinSpeedThreshold: 100.0f, speedDecayGravPerSecond: 260.0f, fadeOutWhenLifeBelow: 0.5f, lightEmitterCollectRadius: 50.0f,
    Odds_MtlLrgRound: 0, Odds_MtlLrgTwist: 0, Odds_MtlSmlRound: 0, Odds_MtlSmlTwist: 0, Odds_StnSmlRound: 0, Odds_StnMedRound: 8,
    Odds_StnLrgRound: 10, collWith3do: false, bounceEvery: 1, minBounces: 1, maxBounces: 2, dieAfterBounce: false,
    bounceFrictionScale: 0.2f, bounceSpinDecay: 0.8f, triggerDefaultEvent: false, hitEventName: 0, createMarks: false, markType: 0,
    markScale: 0.6f, markColorA: {49, 49, 49, 47}, markColorB: {40, 40, 40, 83}, markDuration: 20.0f, enableTint: true,
    useHMapColorAtEmitPos: false, baseColor: {67, 59, 60, 255}, col_HUE_percentage: 0.01f, col_SAT_percentageMin: 0.1f,
    col_SAT_percentageMax: 0.1f, col_BRI_percentageMin: 0.05f, col_BRI_percentageMax: 0.05f, fireSmokeTrailPercentage: 0,
    fireSmokeParam: 0, fireTrailPercentage: 0, fireTrailParam: 0, smokeTrailPercentage: 0, smokeTrailParam: 0,
};

const FXPARAM_EXPLO_CLUSTER fxparam_explo_spider_cave = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    useObjPos: false, useClsnP: false, useObjBSphere: true, usePropertyName: 0, minCount: 3, maxCount: 3, radius: 0.1f, radiusMinMul: 8,
    radiusMaxMul: 8, scatterShape: VEC3(1.0f, 0.5f, 1.0f), useUpperSphereHalfOnly: true, sizeRadRelative: false, size: 1.0f, sizeMinMul: 2,
    sizeMaxMul: 3, animSpeed: 7.5f, animSpeedMinMul: 4, animSpeedMaxMul: 6, rotate: 5.0f, rotateMinMul: 1, rotateMaxMul: 3,
    rndDelay: -3.0f, rndDelayMinMul: 1, rndDelayMaxMul: 1, firstAtCenter: false, firstExtraScale: 1.0f, firstFrameOffset: 3.0f,
    firstDisplace: VEC3(0.0f, 0.0f, 0.0f), createLight: true, createLightEvery: false, createDetail: false, createDetailEvery: false,
    createGlow: true, createGlowEvery: false, glowScale: 3.0f,
};

FxPart vfx_dagobah_spider_cave_xplo_dagobah_parts[] = {
    {FX_FINAL_DEBRIS, &fxparam_debris_spider_cave},
    {FX_SMOKE_MAVERICK, &fxparam_smoke_spider_cave},
    {FX_EXPLO_CLUSTER, &fxparam_explo_spider_cave},
    {FX_LIST_END},
};

FxBranch vfx_dagobah_spider_cave_xplo_dagobah_branches[] = {{0, FX_ALWAYS, vfx_dagobah_spider_cave_xplo_dagobah_parts}};
FxGroup vfx_dagobah_spider_cave_xplo_dagobah_group = {0, 1, vfx_dagobah_spider_cave_xplo_dagobah_branches};
FxEvent vfx_dagobah_spider_cave_xplo[] = {{"lvl_B_04_Dagobah", 0, false, {group: &vfx_dagobah_spider_cave_xplo_dagobah_group}}};

const FXPARAM_L3DCustomSparks fxparam_sparks_speeder_bike_saber_hit = {
    pPrio: 25, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 20.0f, 1.0f}, lod: {{1000.0f, 1000.0f, 1000.0f}},
    inLocalCoords: 0, sizeOfPool: 128, preRoll: 0.1f, emitterLifeTime: 0.3f, minSparksPerBurst: 128, maxSparksPerBurst: 128,
    pauseAfterBurst: 10.0f, pauseMaxMultiplier: 20, releasePerSecMin: 600.0f, releasePerSecMax: 600.0f, emitRadiusMin: 0.01f,
    emitRadiusMax: 0.01f, emitHeightMin: 0.0f, emitHeightMax: 0.0f, emitAngleMin: 0.0f, emitAngleMax: 180.0f, emitSpeedMin: 1.0f,
    emitSpeedMax: 4.0f, lifetime: 0.3f, lifetimeMaxMultiplier: 10, gravity: 10.0f, length: 0.1f, lengthMaxMultiplier: 8,
    colors: {
        {{255, 244, 238, 200}, {222, 143, 18, 200}}, {{255, 183, 120, 200}, {255, 248, 118, 200}},
        {{255, 157, 128, 200}, {212, 237, 255, 200}},
    },
    fadeSpeedMin: 100.0f, fadeSpeedMax: 300.0f, glowColor1: {255, 142, 82, 200}, glowColor2: {255, 255, 255, 200}, glowIntensityMin: 200,
    glowIntensityMax: 200, glowSize: 5.0f, counterscaleDistance: 200.0f, counterScaleMinSize: 32, counterScaleMaxSize: 40,
    frontPointScale: 1.2f,
};

const FXPARAM_SmokeMaverick fxparam_smoke_speeder_bike_saber_hit = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    startsAtHit: true, diameter: 0.1f, diameterAdd: 0.0f, growth: 0.9f, aniSpd: 20.0f, aniSpdAdd: 0.0f, startFrm: 0.0f, delay: 0.0f,
    fadeOut: 100.0f, colors: {{251, 251, 251, 194}, {243, 243, 243, 150}}, parentObjSpeedScale: 1.0f, velocity: VEC3(0.0f, 0.0f, 0.0f),
    unk_58: VEC3(0.0f, 0.0f, 0.0f),
};

FxPart vfx_speederbike_saber_hit_parts[] = {
    {FX_L3D_CUSTOM_SPARKS, &fxparam_sparks_speeder_bike_saber_hit},
    {FX_SMOKE_MAVERICK, &fxparam_smoke_speeder_bike_saber_hit},
    {FX_LIST_END},
};

FxBranch vfx_speederbike_saber_hit_branches[] = {{0, FX_ALWAYS, vfx_speederbike_saber_hit_parts}};
FxGroup vfx_speederbike_saber_hit_group = {0, 1, vfx_speederbike_saber_hit_branches};
FxEvent vfx_speederbike_saber_hit[] = {{"all", 0, false, {group: &vfx_speederbike_saber_hit_group}}};

const FXPARAM_FIRE_SMOKE fxparam_deb_f_bakura_bridge = {
    pPrio: 0, pProtected: false, pAttached: true, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 60.0f, 1.0f},
    sizeOfPool: 64, numParticlesMin: 300, numParticlesMax: 400, releasePerSecMin: 100.0f, releasePerSecMax: 100.0f, lightRadius: 20.0f,
    lightSetting: 0, emitRadiusMin: 0.0f, emitRadiusMax: 0.0f, emitAngleMin: 0.0f, emitAngleMax: 0.0f, emitOutwardOnly: 0,
    emitSpeedMin: 1.0f, emitSpeedMax: 1.0f, emitSizeMin: 20.0f, emitSizeMax: 20.0f, sizeSquishMin: 0.8f, sizeSquishMax: 1.2f,
    rotMinDPS: 12, rotMaxDPS: 20, fireAnimTimeScaleMin: 4.5f, fireAnimTimeScaleMax: 5.0f, fireSizeGrowMin: 0.0f, fireSizeGrowMax: 0.0f,
    fireTint: {{255, 175, 3, 172}, {230, 2, 17, 162}}, smokeAnimTimeScaleMin: 1.0f, smokeAnimTimeScaleMax: 1.0f, smokeSizeGrowMin: 1.1f,
    smokeSizeGrowMax: 1.1f, smokeSizeAscendMin: 0.0f, smokeSizeAscendMax: 0.0f, smokeTintS: {{120, 120, 120, 0}, {80, 80, 80, 0}},
    smokeTintE: {{32, 32, 32, 0}, {0, 0, 0, 0}}, smokeTintSpeedMin: 6.0f, smokeTintSpeedMax: 6.0f, smokeAlphaMin: 100, smokeAlphaMax: 180,
    smokeAlphaFadeSpeedMin: 200.0f, smokeAlphaFadeSpeedMax: 200.0f, renderExploFirstFrame: 4.0f, renderExploTransitionFrame: 14.0f,
    renderExploLastFrame: 32.0f, renderSmokeTransitionScale: 0.7f,
};

const FXPARAM_FIRE_SMOKE fxparam_deb_f_bakura_bridge_1 = {
    pPrio: 0, pProtected: false, pAttached: true, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 100.0f, 1.0f},
    sizeOfPool: 64, numParticlesMin: 100, numParticlesMax: 300, releasePerSecMin: 120.0f, releasePerSecMax: 120.0f, lightRadius: 20.0f,
    lightSetting: 0, emitRadiusMin: 0.0f, emitRadiusMax: 0.0f, emitAngleMin: 0.0f, emitAngleMax: 0.0f, emitOutwardOnly: 0,
    emitSpeedMin: 1.0f, emitSpeedMax: 1.0f, emitSizeMin: 14.0f, emitSizeMax: 14.0f, sizeSquishMin: 0.8f, sizeSquishMax: 1.2f,
    rotMinDPS: 12, rotMaxDPS: 20, fireAnimTimeScaleMin: 2.5f, fireAnimTimeScaleMax: 2.5f, fireSizeGrowMin: 0.0f, fireSizeGrowMax: 0.0f,
    fireTint: {{255, 230, 230, 172}, {230, 230, 230, 162}}, smokeAnimTimeScaleMin: 2.0f, smokeAnimTimeScaleMax: 2.0f,
    smokeSizeGrowMin: 1.1f, smokeSizeGrowMax: 1.1f, smokeSizeAscendMin: 0.0f, smokeSizeAscendMax: 0.0f,
    smokeTintS: {{120, 120, 120, 0}, {80, 80, 80, 0}}, smokeTintE: {{32, 32, 32, 0}, {0, 0, 0, 0}}, smokeTintSpeedMin: 6.0f,
    smokeTintSpeedMax: 6.0f, smokeAlphaMin: 100, smokeAlphaMax: 180, smokeAlphaFadeSpeedMin: 200.0f, smokeAlphaFadeSpeedMax: 200.0f,
    renderExploFirstFrame: 4.0f, renderExploTransitionFrame: 14.0f, renderExploLastFrame: 32.0f, renderSmokeTransitionScale: 0.7f,
};

const FXPARAM_FIRE_SMOKE fxparam_deb_f_bakura_bridge_2 = {
    pPrio: 0, pProtected: false, pAttached: true, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 250.0f, 1.0f},
    sizeOfPool: 96, numParticlesMin: 200, numParticlesMax: 200, releasePerSecMin: 120.0f, releasePerSecMax: 120.0f, lightRadius: 20.0f,
    lightSetting: 0, emitRadiusMin: 0.0f, emitRadiusMax: 0.0f, emitAngleMin: 0.0f, emitAngleMax: 0.0f, emitOutwardOnly: 0,
    emitSpeedMin: 1.0f, emitSpeedMax: 1.0f, emitSizeMin: 14.0f, emitSizeMax: 14.0f, sizeSquishMin: 0.8f, sizeSquishMax: 1.2f,
    rotMinDPS: 12, rotMaxDPS: 20, fireAnimTimeScaleMin: 1.0f, fireAnimTimeScaleMax: 1.0f, fireSizeGrowMin: 0.0f, fireSizeGrowMax: 0.0f,
    fireTint: {{255, 230, 230, 172}, {230, 230, 230, 162}}, smokeAnimTimeScaleMin: 1.0f, smokeAnimTimeScaleMax: 1.0f,
    smokeSizeGrowMin: 1.1f, smokeSizeGrowMax: 1.1f, smokeSizeAscendMin: 0.0f, smokeSizeAscendMax: 0.0f,
    smokeTintS: {{120, 120, 120, 0}, {80, 80, 80, 0}}, smokeTintE: {{32, 32, 32, 0}, {0, 0, 0, 0}}, smokeTintSpeedMin: 6.0f,
    smokeTintSpeedMax: 6.0f, smokeAlphaMin: 100, smokeAlphaMax: 180, smokeAlphaFadeSpeedMin: 200.0f, smokeAlphaFadeSpeedMax: 200.0f,
    renderExploFirstFrame: 4.0f, renderExploTransitionFrame: 14.0f, renderExploLastFrame: 32.0f, renderSmokeTransitionScale: 0.7f,
};

const void *debris_bakura_bridge_choices[] = {
    &fxparam_deb_f_bakura_bridge, &fxparam_deb_f_bakura_bridge_1, &fxparam_deb_f_bakura_bridge_2,
};

FxChoice debris_bakura_bridge_choice = {3, 0, 0, debris_bakura_bridge_choices};

const FXPARAM_FinalDebris fxparam_debris_bakura_bridge = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 70.0f, 1.0f},
    sizeOfPool: 128, preRollSec: 0.0f, shapeDebris: true, numToEmitMin: 10, numToEmitMax: 10, releasePerSecMin: 0.0f,
    releasePerSecMax: 0.0f, emitRadiusMin: 0.0f, emitRadiusMax: 1.0f, emitHeightMin: 0.0f, emitHeightMax: 0.0f, emitOutwardOnly: true,
    particleVolumeInM3: 0.01f, sizeUpscaleMax: 1.0f, minOf1perVolume: true, subMatrixName: 0, size: 2.0f, sizeMinMul: 4, sizeMaxMul: 5,
    emitAngleMin: 0.0f, emitAngleMax: 60.0f, parentObjSpeedScale: 1.0f, speed: 50.0f, speedMinMul: 1, speedMaxMul: 4, lifeTimeMin: 4.0f,
    lifeTimeMax: 6.0f, spinBySpeedScale: 0.0f, spinDegPerSecMin: 100.0f, spinDegPerSecMax: 500.0f, gravity: 300.0f, verticalBoost: 20.0f,
    verticalBoostMinMul: 1, verticalBoostMaxMul: 1, speedDecayAfterTime: 100.0f, speedDecayUpToTime: 1.5f,
    speedDecayMinSpeedThreshold: 100.0f, speedDecayPerSecond: 400.0f, speedDecayGravAfterTime: 100.0f, speedDecayGravUpToTime: 4.0f,
    speedDecayGravMinSpeedThreshold: 90.0f, speedDecayGravPerSecond: 700.0f, fadeOutWhenLifeBelow: 0.5f, lightEmitterCollectRadius: 200.0f,
    Odds_MtlLrgRound: 5, Odds_MtlLrgTwist: 10, Odds_MtlSmlRound: 0, Odds_MtlSmlTwist: 0, Odds_StnSmlRound: 0, Odds_StnMedRound: 0,
    Odds_StnLrgRound: 0, collWith3do: false, bounceEvery: 2, minBounces: 4, maxBounces: 7, dieAfterBounce: true, bounceFrictionScale: 0.5f,
    bounceSpinDecay: 0.9f, triggerDefaultEvent: false, hitEventName: 0, createMarks: false, markType: 0, markScale: 1.0f,
    markColorA: {49, 49, 49, 47}, markColorB: {40, 40, 40, 83}, markDuration: 20.0f, enableTint: false, useHMapColorAtEmitPos: false,
    baseColor: {255, 157, 0, 255}, col_HUE_percentage: 0.01f, col_SAT_percentageMin: 0.1f, col_SAT_percentageMax: 0.1f,
    col_BRI_percentageMin: 0.05f, col_BRI_percentageMax: 0.05f, fireSmokeTrailPercentage: 50,
    fireSmokeParam: FX_ONE_OF(debris_bakura_bridge_choice), fireTrailPercentage: 0, fireTrailParam: 0, smokeTrailPercentage: 0,
    smokeTrailParam: 0,
};

const FXPARAM_EXPLO_CLUSTER fxparam_explo_bakura_bridge = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    useObjPos: false, useClsnP: false, useObjBSphere: true, usePropertyName: 0, minCount: 13, maxCount: 13, radius: 1.0f, radiusMinMul: 1,
    radiusMaxMul: 1, scatterShape: VEC3(1.0f, 0.1f, 0.16f), useUpperSphereHalfOnly: false, sizeRadRelative: true, size: 0.1f,
    sizeMinMul: 5, sizeMaxMul: 7, animSpeed: 8.75f, animSpeedMinMul: 3, animSpeedMaxMul: 6, rotate: 3.0f, rotateMinMul: 1, rotateMaxMul: 3,
    rndDelay: -3.0f, rndDelayMinMul: 1, rndDelayMaxMul: 1, firstAtCenter: true, firstExtraScale: 1.5f, firstFrameOffset: 3.0f,
    firstDisplace: VEC3(0.0f, 0.0f, 0.0f), createLight: true, createLightEvery: false, createDetail: false, createDetailEvery: false,
    createGlow: true, createGlowEvery: false, glowScale: 4.0f,
};

FxPart vfx_bakura_bridge_xplo_bakura_parts[] = {
    {FX_FINAL_DEBRIS, &fxparam_debris_bakura_bridge},
    {FX_EXPLO_CLUSTER, &fxparam_explo_bakura_bridge},
    {FX_EXPLO_LIGHT, &fxg_light_medium_flt},
    {FX_LIST_END},
};

FxBranch vfx_bakura_bridge_xplo_bakura_branches[] = {{0, FX_ALWAYS, vfx_bakura_bridge_xplo_bakura_parts}};
FxGroup vfx_bakura_bridge_xplo_bakura_group = {0, 1, vfx_bakura_bridge_xplo_bakura_branches};
FxEvent vfx_bakura_bridge_xplo[] = {{"lvl_W_01_Bakura", 0, false, {group: &vfx_bakura_bridge_xplo_bakura_group}}};

const FXPARAM_WaterSplash fxparam_water_splash_cutscene1_flt = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f},
    startSizeMin: 5.0f, startSizeMax: 5.0f, endSizeMin: 8.0f, endSizeMax: 8.0f, startHeightMin: 10.0f, startHeightMax: 10.0f,
    endHeightMin: 20.0f, endHeightMax: 20.0f, timeMin: 0.6f, timeMax: 1.0f, timeIntoScale: 0.4f, timeAlphaFadeStart: 0.5f, tintIsRange: 0,
    tintA: {255, 255, 255, 70}, tintB: {255, 255, 255, 50}, dirAndSpeed: VEC3(0.0f, 0.0f, 0.0f),
};

const FXPARAM_WaterSmoke fxparam_water_smoke_cutscene1_flt = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 2.0f, 0.0f), 15.0f, 1.0f}, lod: {{500.0f, 800.0f, 1000.0f}},
    sizeOfPool: 8, numParticlesMin: 64, numParticlesMax: 64, releaseRate: 128.0f, preRoll: 0.08f, scatterRadiusMin: 2.0f,
    scatterRadiusMax: 6.0f, emitAngleMin: 0.0f, emitAngleMax: 40.0f, outwardOnly: 0, emitSpeedMin: 1.0f, emitSpeedMax: 1.0f, gravity: 0.0f,
    startSizeMin: 4.0f, startSizeMax: 4.0f, sizeGrowMin: 3.0f, sizeGrowMax: 3.0f, startFrameRnd: 4.0f, animSpeedMin: 0.75f,
    animSpeedMax: 0.75f, tintA: {255, 255, 255, 20}, tintB: {255, 255, 255, 10}, alphaFadeSpeedMin: 20.0f, alphaFadeSpeedMax: 60.0f,
    lightScatter: 1, additiveBlend: 0, covFadeBegin: 0.4f, covFadeEnd: 1.0f,
};

const FXPARAM_WaterParticles fxparam_water_particles_cutscene1_flt = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 15.0f, 0.0f), 20.0f, 1.0f}, lod: {{500.0f, 800.0f, 1000.0f}},
    sizeOfPool: 32, numParticlesMin: 8, numParticlesMax: 8, releaseRate: 32.0f, preRoll: 0.1f, scatterRadiusMin: 0.5f,
    scatterRadiusMax: 4.0f, emitAngleMin: 4.0f, emitAngleMax: 20.0f, outwardOnly: 1, speed: 0.5f, speedMinMul: 18, speedMaxMul: 26,
    verticalBoost: 2.0f, verticalBoostMinMul: 3, verticalBoostMaxMul: 9, gravity: 30.0f, size: 0.5f, sizeMinMul: 4, sizeMaxMul: 6,
    spinDegPerSecMin: 0.0f, spinDegPerSecMax: 20.0f, sizeGrow: 2.0f, sizeGrowMinMul: 2, sizeGrowMaxMul: 4, tintA: {240, 245, 255, 95},
    tintB: {255, 255, 255, 34}, alphaFadeSpeedMin: 100.0f, alphaFadeSpeedMax: 200.0f, covFadeBegin: 0.4f, covFadeEnd: 1.0f,
    lightScatter: 1, additiveBlend: 0, linkedSmokeParam: &fxparam_water_smoke_cutscene1_flt,
};

const FXPARAM_WaterSplash fxparam_water_splash_cutscene2_flt = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f},
    startSizeMin: 10.0f, startSizeMax: 10.0f, endSizeMin: 16.0f, endSizeMax: 16.0f, startHeightMin: 20.0f, startHeightMax: 20.0f,
    endHeightMin: 40.0f, endHeightMax: 40.0f, timeMin: 1.0f, timeMax: 1.5f, timeIntoScale: 0.4f, timeAlphaFadeStart: 0.5f, tintIsRange: 0,
    tintA: {255, 255, 255, 70}, tintB: {255, 255, 255, 50}, dirAndSpeed: VEC3(0.0f, 0.0f, 0.0f),
};

const FXPARAM_WaterSmoke fxparam_water_smoke_cutscene2_flt = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 1.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 2.0f, 0.0f), 20.0f, 1.0f}, lod: {{500.0f, 800.0f, 1000.0f}},
    sizeOfPool: 16, numParticlesMin: 64, numParticlesMax: 64, releaseRate: 256.0f, preRoll: 0.08f, scatterRadiusMin: 2.0f,
    scatterRadiusMax: 12.0f, emitAngleMin: 0.0f, emitAngleMax: 40.0f, outwardOnly: 0, emitSpeedMin: 2.0f, emitSpeedMax: 2.0f,
    gravity: 0.0f, startSizeMin: 8.0f, startSizeMax: 8.0f, sizeGrowMin: 6.0f, sizeGrowMax: 6.0f, startFrameRnd: 2.0f, animSpeedMin: 0.5f,
    animSpeedMax: 0.5f, tintA: {255, 255, 255, 30}, tintB: {255, 255, 255, 20}, alphaFadeSpeedMin: 10.0f, alphaFadeSpeedMax: 30.0f,
    lightScatter: 1, additiveBlend: 0, covFadeBegin: 0.4f, covFadeEnd: 1.0f,
};

const FXPARAM_WaterParticles fxparam_water_particles_cutscene2_flt = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 20.0f, 0.0f), 35.0f, 1.0f}, lod: {{500.0f, 800.0f, 1000.0f}},
    sizeOfPool: 32, numParticlesMin: 16, numParticlesMax: 16, releaseRate: 32.0f, preRoll: 0.1f, scatterRadiusMin: 0.5f,
    scatterRadiusMax: 8.0f, emitAngleMin: 3.0f, emitAngleMax: 16.0f, outwardOnly: 1, speed: 1.0f, speedMinMul: 14, speedMaxMul: 22,
    verticalBoost: 4.2f, verticalBoostMinMul: 3, verticalBoostMaxMul: 9, gravity: 40.0f, size: 1.0f, sizeMinMul: 4, sizeMaxMul: 6,
    spinDegPerSecMin: 0.0f, spinDegPerSecMax: 14.0f, sizeGrow: 1.5f, sizeGrowMinMul: 4, sizeGrowMaxMul: 8, tintA: {240, 245, 255, 95},
    tintB: {255, 255, 255, 34}, alphaFadeSpeedMin: 50.0f, alphaFadeSpeedMax: 100.0f, covFadeBegin: 0.4f, covFadeEnd: 1.0f, lightScatter: 1,
    additiveBlend: 0, linkedSmokeParam: &fxparam_water_smoke_cutscene2_flt,
};

const FXPARAM_WaterSplash fxparam_water_splash_cutscene3_flt = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f},
    startSizeMin: 16.0f, startSizeMax: 16.0f, endSizeMin: 27.0f, endSizeMax: 27.0f, startHeightMin: 33.0f, startHeightMax: 33.0f,
    endHeightMin: 66.0f, endHeightMax: 66.0f, timeMin: 1.0f, timeMax: 1.6f, timeIntoScale: 0.4f, timeAlphaFadeStart: 0.7f, tintIsRange: 0,
    tintA: {255, 255, 255, 70}, tintB: {255, 255, 255, 50}, dirAndSpeed: VEC3(0.0f, 0.0f, 0.0f),
};

const FXPARAM_WaterSmoke fxparam_water_smoke_cutscene3_flt = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 2.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 2.0f, 0.0f), 15.0f, 1.0f}, lod: {{500.0f, 800.0f, 1000.0f}},
    sizeOfPool: 24, numParticlesMin: 64, numParticlesMax: 64, releaseRate: 384.0f, preRoll: 0.08f, scatterRadiusMin: 2.0f,
    scatterRadiusMax: 18.0f, emitAngleMin: 0.0f, emitAngleMax: 40.0f, outwardOnly: 0, emitSpeedMin: 4.0f, emitSpeedMax: 4.0f,
    gravity: 0.0f, startSizeMin: 10.0f, startSizeMax: 10.0f, sizeGrowMin: 12.0f, sizeGrowMax: 12.0f, startFrameRnd: 2.0f,
    animSpeedMin: 0.5f, animSpeedMax: 0.5f, tintA: {255, 255, 255, 30}, tintB: {255, 255, 255, 20}, alphaFadeSpeedMin: 10.0f,
    alphaFadeSpeedMax: 30.0f, lightScatter: 1, additiveBlend: 0, covFadeBegin: 0.4f, covFadeEnd: 1.0f,
};

const FXPARAM_WaterParticles fxparam_water_particles_cutscene3_flt = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 15.0f, 0.0f), 20.0f, 1.0f}, lod: {{500.0f, 800.0f, 1000.0f}},
    sizeOfPool: 32, numParticlesMin: 24, numParticlesMax: 24, releaseRate: 48.0f, preRoll: 0.1f, scatterRadiusMin: 2.0f,
    scatterRadiusMax: 16.0f, emitAngleMin: 1.0f, emitAngleMax: 12.0f, outwardOnly: 1, speed: 1.2f, speedMinMul: 16, speedMaxMul: 25,
    verticalBoost: 4.5f, verticalBoostMinMul: 5, verticalBoostMaxMul: 12, gravity: 40.0f, size: 1.0f, sizeMinMul: 6, sizeMaxMul: 9,
    spinDegPerSecMin: 0.0f, spinDegPerSecMax: 10.0f, sizeGrow: 1.5f, sizeGrowMinMul: 6, sizeGrowMaxMul: 11, tintA: {240, 245, 255, 95},
    tintB: {255, 255, 255, 34}, alphaFadeSpeedMin: 32.0f, alphaFadeSpeedMax: 80.0f, covFadeBegin: 0.4f, covFadeEnd: 1.0f, lightScatter: 1,
    additiveBlend: 0, linkedSmokeParam: &fxparam_water_smoke_cutscene3_flt,
};

const FXPARAM_Smoke dummy_craft_debris_smoke = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f}, lod: {{1000.0f, 1000.0f, 1000.0f}},
    startsAtHit: false, isUpright: 0, blend: false, additiveBlend: 0, sizeOfPool: 96, numParticles: 64, preRollSec: 0.0f, emitRadiusMin: 0.5f,
    emitRadiusMax: 1.0f, emitAngleMin: 0.0f, emitAngleMax: 30.0f, releasePerSec: 60.0f, releasePerSecVariation: 0.2f,
    releaseDecrease: 0.0f, releaseDecreaseVariation: 0.0f, lifeTime: 0.0f, lifeTimeVariation: 0.0f, size: 6.0f, sizeVariation: 0.1f,
    sizeScale: 1.0f, sizeScaleGrow: 0.0f, endSize: 9.0f, endSizeVariation: 0.1f, sizeSquish: 0.8f, unk_9c: 1.2f, speed: 4.0f, speedVariation: 0.0f,
    riseMin: 0.0f, riseMax: 0.0f, frameSpeed: 200.0f, frameSpeedVariation: 0.2f, rotMinDPS: 12, rotMaxDPS: 20, alphaDecrease: 800.0f, stopsLoopingEarly: 0,
    colors: {{32, 32, 32, 160}, {64, 64, 64, 210}}, withHeat: 0, useOffset: false, attachOffset: VEC3(0.0f, 0.0f, 0.0f), attachPartName: 0,
    attachToObject: true, stopsWithoutOwner: 1,
};

const FXPARAM_ShapeDebris dummy_shape_debris_craft_explo = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 600.0f, 1.0f},
    sizeOfPool: 500, usesSmallModels: 0, particleVolumeInM3: 68.0f, sizeUpscaleMax: 1.0f, minOf1perVolume: 1, size: 1.0f, sizeMinMul: 1, sizeMaxMul: 20, verticalBoostMin: 40.0f,
    verticalBoostMax: 80.0f, gravity: 200.0f, parentObjSpeedScale: 0.8f, speedMin: 400.0f, speedMax: 750.0f, lifeTimeMin: 1.0f, lifeTimeRndAdd: 5.0f,
    spinBySpeed: 1, spinDegPerSecMin: 300.0f, spinDegPerSecMax: 700.0f, unk_7c: 0, fireSmokeTrailPercentage: 0, fireSmokeParam: 0,
    fireTrailPercentage: 0, fireTrailParam: 0, smokeTrailPercentage: 0, smokeTrailParam: 0, fadeOutWhenLifeBelow: 0.5f,
    lightEmitterCollectRadius: 200.0f, speedDecayAfterTime: 0.1f, speedDecayUpToTime: 1.5f, speedDecayMinSpeedThreshold: 100.0f,
    speedDecayPerSecond: 400.0f, speedDecayGravAfterTime: 0.1f, speedDecayGravUpToTime: 1.5f, speedDecayGravMinSpeedThreshold: 100.0f,
    speedDecayGravPerSecond: 400.0f, collWith3do: true, bounceEvery: 5, minBounces: 1, maxBounces: 1, bounceFrictionScale: 0.4f,
    bounceSpinDecay: 0.9f, createMarks: false, markType: false, markScale: 0.5f, markColors: {{160, 0, 0, 200}, {200, 0, 0, 200}}, markDuration: 2.0f,
};

const FXPARAM_Shocksphere dummy_shocksphere_craft_explo = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f},
    useObjectShape: 1, expandRetract: 1, atBSphereCenter: 1, alwaysUpright: 0, startShape: VEC3(1.0f, 1.0f, 1.0f),
    endShape: VEC3(1.0f, 1.0f, 1.0f), startSizeMin: 0.1f, startSizeMax: 0.1f, endSizeMin: 1.0f, endSizeMax: 1.0f, timeMin: 0.24f,
    timeMax: 0.32f, timeAlphaFadeStart: 0.6f, timeIntoScale: 0.4f, attach2Object: 0, customTint: 0, tintIsRange: 0, alternateTexture: 0,
    tintA: {255, 255, 255, 200}, tintB: {255, 255, 255, 150}, spinMajorAxisOnly: 1, minSpinDeg: 500.0f, maxSpinDeg: 600.0f,
    // dirAndSpeed was not given: it is 0
};

const FXPARAM_FireBurst dummy_fire_burst_shape_craft_explo01 = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 100.0f, 1.0f}, lod: {{2000.0f, 4000.0f, 6000.0f}},
    sizeOfPool: 100, numParticlesMin: 80, numParticlesMax: 120, releasePerSecMin: 60.0f, releasePerSecMax: 60.0f, emitSpeedMin: 0.0f,
    emitSpeedMax: 0.0f, animTimeScaleMin: 2.0f, animTimeScaleMax: 2.0f, emitSizeMin: 15.0f, emitSizeMax: 20.0f, sizeGrowMin: 0.0f,
    sizeGrowMax: 0.0f, sizeSquishMin: 1.0f, sizeSquishMax: 1.0f, rotMinDPS: 12, rotMaxDPS: 20, emitRadiusMin: 1.0f, emitRadiusMax: 3.0f,
    emitAngleMin: 1.0f, emitAngleMax: 2.0f, emitOutwardOnly: 0, attached: 0, lightRadius: 0.0f, lightSetting: 0,
    emitterMoveDir: VEC3(0.0f, 0.0f, 0.0f), offsetVector: VEC3(0.0f, 0.0f, 0.0f), enableTint: 0, tint: {{0, 0, 0, 0}, {0, 0, 0, 0}},
};

const FXPARAM_FireBurst dummy_fire_burst_shape_craft_explo02 = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 50.0f, 1.0f}, lod: {{2000.0f, 4000.0f, 6000.0f}},
    sizeOfPool: 32, numParticlesMin: 32, numParticlesMax: 96, releasePerSecMin: 80.0f, releasePerSecMax: 80.0f, emitSpeedMin: 0.0f,
    emitSpeedMax: 0.0f, animTimeScaleMin: 3.0f, animTimeScaleMax: 4.0f, emitSizeMin: 5.0f, emitSizeMax: 8.0f, sizeGrowMin: 0.0f,
    sizeGrowMax: 0.0f, sizeSquishMin: 1.0f, sizeSquishMax: 1.0f, rotMinDPS: 12, rotMaxDPS: 20, emitRadiusMin: 0.0f, emitRadiusMax: 0.0f,
    emitAngleMin: 1.0f, emitAngleMax: 2.0f, emitOutwardOnly: 0, attached: 0, lightRadius: 0.0f, lightSetting: 0,
    emitterMoveDir: VEC3(0.0f, 0.0f, 0.0f), offsetVector: VEC3(0.0f, 0.0f, 0.0f), enableTint: 0, tint: {{0, 0, 0, 0}, {0, 0, 0, 0}},
};

const FXPARAM_FireBurst dummy_fire_burst_shape_craft_explo03 = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 80.0f, 1.0f}, lod: {{2000.0f, 4000.0f, 6000.0f}},
    sizeOfPool: 64, numParticlesMin: 16, numParticlesMax: 48, releasePerSecMin: 40.0f, releasePerSecMax: 40.0f, emitSpeedMin: 0.0f,
    emitSpeedMax: 0.0f, animTimeScaleMin: 2.8f, animTimeScaleMax: 2.8f, emitSizeMin: 10.0f, emitSizeMax: 15.0f, sizeGrowMin: 1.0f,
    sizeGrowMax: 1.0f, sizeSquishMin: 1.0f, sizeSquishMax: 1.4f, rotMinDPS: 12, rotMaxDPS: 20, emitRadiusMin: 0.0f, emitRadiusMax: 0.0f,
    emitAngleMin: 1.0f, emitAngleMax: 2.0f, emitOutwardOnly: 0, attached: 0, lightRadius: 0.0f, lightSetting: 0,
    emitterMoveDir: VEC3(0.0f, 0.0f, 0.0f), offsetVector: VEC3(0.0f, 0.0f, 0.0f), enableTint: 0, tint: {{0, 0, 0, 0}, {0, 0, 0, 0}},
};

const FXPARAM_FireBurstShape dummy_fire_burst_shape_craft_explo = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    numberOfBurstMin: 40, numberOfBurstMax: 50, burstParam1: &dummy_fire_burst_shape_craft_explo01,
    burstParam2: &dummy_fire_burst_shape_craft_explo02, burstParam3: &dummy_fire_burst_shape_craft_explo02,
    burstParam4: &dummy_fire_burst_shape_craft_explo03, emitterSpeedMin: 100.0f, emitterSpeedMax: 320.0f, emitterGravity: 100.0f,
};

const FXPARAM_EXPLO_AT_OBJ_CENTER dummy_single_xplo_craft_explo = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    atBSphereCenter: true, minCount: 0, maxCount: 0, minScatterRadiusScale: 0.0f, maxScatterRadiusScale: 0.0f, minDiameterScale: 5.0f,
    diameterRndAddScale: 0.0f, speedScale: 1.0f, speedScaleRndAdd: 0.0f, rotMinDPS: 12, rotMaxDPS: 20, startDelay: 0.0f,
    createLight: false, createDetail: true, createGlowSingle: true, createGlowEvery: true,
};

const FXPARAM_ExploLight dummy_light_craft_explo = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    localOffset: VEC3(0.0f, 0.0f, 0.0f), radius: 400.0f, totalTimeMin: 0.8f, totalTimeMax: 0.8f, fadeBeforeEndMin: 0.2f,
    fadeBeforeEndMax: 0.2f, defaultPalette: 1, defaultModPalette: 0, modulationSpeed: 0.0f, numColors: 0,
    colors: {
        {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150},
        {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150},
        {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150},
    },
};

const FXPARAM_ShapeDebris dummy_shape_debris_craft_explo_medium = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 600.0f, 1.0f},
    sizeOfPool: 300, usesSmallModels: 0, particleVolumeInM3: 50.0f, sizeUpscaleMax: 1.0f, minOf1perVolume: 1, size: 1.0f, sizeMinMul: 1, sizeMaxMul: 12, verticalBoostMin: 40.0f,
    verticalBoostMax: 80.0f, gravity: 200.0f, parentObjSpeedScale: 0.8f, speedMin: 400.0f, speedMax: 750.0f, lifeTimeMin: 1.0f, lifeTimeRndAdd: 5.0f,
    spinBySpeed: 1, spinDegPerSecMin: 300.0f, spinDegPerSecMax: 700.0f, unk_7c: 0, fireSmokeTrailPercentage: 0, fireSmokeParam: 0,
    fireTrailPercentage: 0, fireTrailParam: 0, smokeTrailPercentage: 0, smokeTrailParam: 0, fadeOutWhenLifeBelow: 0.5f,
    lightEmitterCollectRadius: 200.0f, speedDecayAfterTime: 0.1f, speedDecayUpToTime: 1.5f, speedDecayMinSpeedThreshold: 100.0f,
    speedDecayPerSecond: 400.0f, speedDecayGravAfterTime: 0.1f, speedDecayGravUpToTime: 1.5f, speedDecayGravMinSpeedThreshold: 100.0f,
    speedDecayGravPerSecond: 400.0f, collWith3do: true, bounceEvery: 5, minBounces: 1, maxBounces: 1, bounceFrictionScale: 0.4f,
    bounceSpinDecay: 0.9f, createMarks: false, markType: false, markScale: 0.5f, markColors: {{160, 0, 0, 200}, {200, 0, 0, 200}}, markDuration: 2.0f,
};

const FXPARAM_FireBurst dummy_fire_burst_shape_craft_explo_medium01 = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 100.0f, 1.0f}, lod: {{2000.0f, 4000.0f, 6000.0f}},
    sizeOfPool: 100, numParticlesMin: 80, numParticlesMax: 120, releasePerSecMin: 60.0f, releasePerSecMax: 60.0f, emitSpeedMin: 0.0f,
    emitSpeedMax: 0.0f, animTimeScaleMin: 2.0f, animTimeScaleMax: 2.0f, emitSizeMin: 15.0f, emitSizeMax: 20.0f, sizeGrowMin: 0.0f,
    sizeGrowMax: 0.0f, sizeSquishMin: 1.0f, sizeSquishMax: 1.0f, rotMinDPS: 12, rotMaxDPS: 20, emitRadiusMin: 1.0f, emitRadiusMax: 3.0f,
    emitAngleMin: 1.0f, emitAngleMax: 2.0f, emitOutwardOnly: 0, attached: 0, lightRadius: 0.0f, lightSetting: 0,
    emitterMoveDir: VEC3(0.0f, 0.0f, 0.0f), offsetVector: VEC3(0.0f, 0.0f, 0.0f), enableTint: 0, tint: {{0, 0, 0, 0}, {0, 0, 0, 0}},
};

const FXPARAM_FireBurst dummy_fire_burst_shape_craft_explo_medium02 = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 50.0f, 1.0f}, lod: {{2000.0f, 4000.0f, 6000.0f}},
    sizeOfPool: 32, numParticlesMin: 32, numParticlesMax: 96, releasePerSecMin: 80.0f, releasePerSecMax: 80.0f, emitSpeedMin: 0.0f,
    emitSpeedMax: 0.0f, animTimeScaleMin: 3.0f, animTimeScaleMax: 4.0f, emitSizeMin: 5.0f, emitSizeMax: 8.0f, sizeGrowMin: 0.0f,
    sizeGrowMax: 0.0f, sizeSquishMin: 1.0f, sizeSquishMax: 1.0f, rotMinDPS: 12, rotMaxDPS: 20, emitRadiusMin: 0.0f, emitRadiusMax: 0.0f,
    emitAngleMin: 1.0f, emitAngleMax: 2.0f, emitOutwardOnly: 0, attached: 0, lightRadius: 0.0f, lightSetting: 0,
    emitterMoveDir: VEC3(0.0f, 0.0f, 0.0f), offsetVector: VEC3(0.0f, 0.0f, 0.0f), enableTint: 0, tint: {{0, 0, 0, 0}, {0, 0, 0, 0}},
};

const FXPARAM_FireBurst dummy_fire_burst_shape_craft_explo_medium03 = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 80.0f, 1.0f}, lod: {{2000.0f, 4000.0f, 6000.0f}},
    sizeOfPool: 64, numParticlesMin: 16, numParticlesMax: 48, releasePerSecMin: 40.0f, releasePerSecMax: 40.0f, emitSpeedMin: 0.0f,
    emitSpeedMax: 0.0f, animTimeScaleMin: 2.8f, animTimeScaleMax: 2.8f, emitSizeMin: 10.0f, emitSizeMax: 15.0f, sizeGrowMin: 1.0f,
    sizeGrowMax: 1.0f, sizeSquishMin: 1.0f, sizeSquishMax: 1.4f, rotMinDPS: 12, rotMaxDPS: 20, emitRadiusMin: 0.0f, emitRadiusMax: 0.0f,
    emitAngleMin: 1.0f, emitAngleMax: 2.0f, emitOutwardOnly: 0, attached: 0, lightRadius: 0.0f, lightSetting: 0,
    emitterMoveDir: VEC3(0.0f, 0.0f, 0.0f), offsetVector: VEC3(0.0f, 0.0f, 0.0f), enableTint: 0, tint: {{0, 0, 0, 0}, {0, 0, 0, 0}},
};

const FXPARAM_FireBurstShape dummy_fire_burst_shape_craft_explo_medium = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    numberOfBurstMin: 20, numberOfBurstMax: 30, burstParam1: &dummy_fire_burst_shape_craft_explo_medium01,
    burstParam2: &dummy_fire_burst_shape_craft_explo_medium02, burstParam3: &dummy_fire_burst_shape_craft_explo_medium02,
    burstParam4: &dummy_fire_burst_shape_craft_explo_medium03, emitterSpeedMin: 100.0f, emitterSpeedMax: 320.0f, emitterGravity: 100.0f,
};

const FXPARAM_EXPLO_AT_OBJ_CENTER dummy_single_xplo_craft_explo_medium = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    atBSphereCenter: true, minCount: 0, maxCount: 0, minScatterRadiusScale: 0.0f, maxScatterRadiusScale: 0.0f, minDiameterScale: 4.0f,
    diameterRndAddScale: 0.0f, speedScale: 1.5f, speedScaleRndAdd: 0.0f, rotMinDPS: 12, rotMaxDPS: 20, startDelay: 0.0f,
    createLight: false, createDetail: true, createGlowSingle: true, createGlowEvery: true,
};

const FXPARAM_ExploLight dummy_light_craft_explo_medium = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    localOffset: VEC3(0.0f, 0.0f, 0.0f), radius: 300.0f, totalTimeMin: 0.8f, totalTimeMax: 0.8f, fadeBeforeEndMin: 0.2f,
    fadeBeforeEndMax: 0.2f, defaultPalette: 1, defaultModPalette: 0, modulationSpeed: 0.0f, numColors: 0,
    colors: {
        {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150},
        {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150},
        {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150},
    },
};

const FXPARAM_ShapeDebris dummy_shape_debris_craft_explo_small_2 = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 600.0f, 1.0f},
    sizeOfPool: 384, usesSmallModels: 0, particleVolumeInM3: 1.0f, sizeUpscaleMax: 1.0f, minOf1perVolume: 1, size: 0.5f, sizeMinMul: 4, sizeMaxMul: 8, verticalBoostMin: 20.0f,
    verticalBoostMax: 40.0f, gravity: 140.0f, parentObjSpeedScale: 0.8f, speedMin: 150.0f, speedMax: 300.0f, lifeTimeMin: 1.0f, lifeTimeRndAdd: 5.0f,
    spinBySpeed: 1, spinDegPerSecMin: 300.0f, spinDegPerSecMax: 700.0f, unk_7c: 0, fireSmokeTrailPercentage: 0, fireSmokeParam: 0,
    fireTrailPercentage: 0, fireTrailParam: 0, smokeTrailPercentage: 0, smokeTrailParam: 0, fadeOutWhenLifeBelow: 0.5f,
    lightEmitterCollectRadius: 200.0f, speedDecayAfterTime: 0.1f, speedDecayUpToTime: 1.5f, speedDecayMinSpeedThreshold: 100.0f,
    speedDecayPerSecond: 400.0f, speedDecayGravAfterTime: 0.1f, speedDecayGravUpToTime: 1.5f, speedDecayGravMinSpeedThreshold: 100.0f,
    speedDecayGravPerSecond: 400.0f, collWith3do: true, bounceEvery: 5, minBounces: 1, maxBounces: 1, bounceFrictionScale: 0.4f,
    bounceSpinDecay: 0.9f, createMarks: false, markType: false, markScale: 0.5f, markColors: {{160, 0, 0, 200}, {200, 0, 0, 200}}, markDuration: 2.0f,
};

const FXPARAM_ShapeDebris dummy_shape_debris_craft_explo_small_gnd = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 600.0f, 1.0f},
    sizeOfPool: 192, usesSmallModels: 0, particleVolumeInM3: 1.0f, sizeUpscaleMax: 1.0f, minOf1perVolume: 1, size: 0.1f, sizeMinMul: 3, sizeMaxMul: 10, verticalBoostMin: 10.0f,
    verticalBoostMax: 18.0f, gravity: 60.0f, parentObjSpeedScale: 0.8f, speedMin: 20.0f, speedMax: 50.0f, lifeTimeMin: 1.0f, lifeTimeRndAdd: 5.0f,
    spinBySpeed: 1, spinDegPerSecMin: 300.0f, spinDegPerSecMax: 700.0f, unk_7c: 0, fireSmokeTrailPercentage: 0, fireSmokeParam: 0,
    fireTrailPercentage: 0, fireTrailParam: 0, smokeTrailPercentage: 0, smokeTrailParam: 0, fadeOutWhenLifeBelow: 0.5f,
    lightEmitterCollectRadius: 200.0f, speedDecayAfterTime: 0.1f, speedDecayUpToTime: 1.5f, speedDecayMinSpeedThreshold: 100.0f,
    speedDecayPerSecond: 400.0f, speedDecayGravAfterTime: 0.1f, speedDecayGravUpToTime: 1.5f, speedDecayGravMinSpeedThreshold: 100.0f,
    speedDecayGravPerSecond: 400.0f, collWith3do: true, bounceEvery: 5, minBounces: 1, maxBounces: 1, bounceFrictionScale: 0.4f,
    bounceSpinDecay: 0.9f, createMarks: false, markType: false, markScale: 0.5f, markColors: {{160, 0, 0, 200}, {200, 0, 0, 200}}, markDuration: 2.0f,
};

const FXPARAM_FireBurst dummy_fire_burst_shape_craft_explo_small01 = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 50.0f, 1.0f}, lod: {{2000.0f, 4000.0f, 6000.0f}},
    sizeOfPool: 32, numParticlesMin: 32, numParticlesMax: 96, releasePerSecMin: 80.0f, releasePerSecMax: 80.0f, emitSpeedMin: 0.0f,
    emitSpeedMax: 0.0f, animTimeScaleMin: 3.0f, animTimeScaleMax: 4.0f, emitSizeMin: 5.0f, emitSizeMax: 8.0f, sizeGrowMin: 0.0f,
    sizeGrowMax: 0.0f, sizeSquishMin: 1.0f, sizeSquishMax: 1.0f, rotMinDPS: 12, rotMaxDPS: 20, emitRadiusMin: 0.0f, emitRadiusMax: 0.0f,
    emitAngleMin: 1.0f, emitAngleMax: 2.0f, emitOutwardOnly: 0, attached: 0, lightRadius: 0.0f, lightSetting: 0,
    emitterMoveDir: VEC3(0.0f, 0.0f, 0.0f), offsetVector: VEC3(0.0f, 0.0f, 0.0f), enableTint: 0, tint: {{0, 0, 0, 0}, {0, 0, 0, 0}},
};

const FXPARAM_FireBurst dummy_fire_burst_shape_craft_explo_small02 = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 80.0f, 1.0f}, lod: {{2000.0f, 4000.0f, 6000.0f}},
    sizeOfPool: 64, numParticlesMin: 16, numParticlesMax: 48, releasePerSecMin: 40.0f, releasePerSecMax: 40.0f, emitSpeedMin: 0.0f,
    emitSpeedMax: 0.0f, animTimeScaleMin: 2.8f, animTimeScaleMax: 2.8f, emitSizeMin: 7.0f, emitSizeMax: 11.0f, sizeGrowMin: 1.0f,
    sizeGrowMax: 1.0f, sizeSquishMin: 1.0f, sizeSquishMax: 1.4f, rotMinDPS: 12, rotMaxDPS: 20, emitRadiusMin: 0.0f, emitRadiusMax: 0.0f,
    emitAngleMin: 1.0f, emitAngleMax: 2.0f, emitOutwardOnly: 0, attached: 0, lightRadius: 0.0f, lightSetting: 0,
    emitterMoveDir: VEC3(0.0f, 0.0f, 0.0f), offsetVector: VEC3(0.0f, 0.0f, 0.0f), enableTint: 0, tint: {{0, 0, 0, 0}, {0, 0, 0, 0}},
};

const FXPARAM_FireBurstShape dummy_fire_burst_shape_craft_explo_small = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    numberOfBurstMin: 7, numberOfBurstMax: 14, burstParam1: &dummy_fire_burst_shape_craft_explo_small01,
    burstParam2: &dummy_fire_burst_shape_craft_explo_small01, burstParam3: &dummy_fire_burst_shape_craft_explo_small02,
    burstParam4: &dummy_fire_burst_shape_craft_explo_small02, emitterSpeedMin: 100.0f, emitterSpeedMax: 200.0f, emitterGravity: 120.0f,
};

const FXPARAM_FireBurst dummy_fire_burst_shape_craft_explo_small01_gnd = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 50.0f, 1.0f}, lod: {{2000.0f, 4000.0f, 6000.0f}},
    sizeOfPool: 32, numParticlesMin: 32, numParticlesMax: 96, releasePerSecMin: 80.0f, releasePerSecMax: 80.0f, emitSpeedMin: 0.0f,
    emitSpeedMax: 0.0f, animTimeScaleMin: 3.0f, animTimeScaleMax: 4.0f, emitSizeMin: 1.0f, emitSizeMax: 2.4f, sizeGrowMin: 0.0f,
    sizeGrowMax: 0.0f, sizeSquishMin: 1.0f, sizeSquishMax: 1.0f, rotMinDPS: 12, rotMaxDPS: 20, emitRadiusMin: 0.0f, emitRadiusMax: 0.0f,
    emitAngleMin: 1.0f, emitAngleMax: 2.0f, emitOutwardOnly: 0, attached: 0, lightRadius: 0.0f, lightSetting: 0,
    emitterMoveDir: VEC3(0.0f, 0.0f, 0.0f), offsetVector: VEC3(0.0f, 0.0f, 0.0f), enableTint: 0, tint: {{0, 0, 0, 0}, {0, 0, 0, 0}},
};

const FXPARAM_FireBurst dummy_fire_burst_shape_craft_explo_small02_gnd = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 80.0f, 1.0f}, lod: {{2000.0f, 4000.0f, 6000.0f}},
    sizeOfPool: 64, numParticlesMin: 16, numParticlesMax: 48, releasePerSecMin: 40.0f, releasePerSecMax: 40.0f, emitSpeedMin: 0.0f,
    emitSpeedMax: 0.0f, animTimeScaleMin: 2.8f, animTimeScaleMax: 2.8f, emitSizeMin: 2.0f, emitSizeMax: 4.0f, sizeGrowMin: 1.0f,
    sizeGrowMax: 1.0f, sizeSquishMin: 1.0f, sizeSquishMax: 1.4f, rotMinDPS: 12, rotMaxDPS: 20, emitRadiusMin: 0.0f, emitRadiusMax: 0.0f,
    emitAngleMin: 1.0f, emitAngleMax: 2.0f, emitOutwardOnly: 0, attached: 0, lightRadius: 0.0f, lightSetting: 0,
    emitterMoveDir: VEC3(0.0f, 0.0f, 0.0f), offsetVector: VEC3(0.0f, 0.0f, 0.0f), enableTint: 0, tint: {{0, 0, 0, 0}, {0, 0, 0, 0}},
};

const FXPARAM_FireBurstShape dummy_fire_burst_shape_craft_explo_small_gnd = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    numberOfBurstMin: 14, numberOfBurstMax: 26, burstParam1: &dummy_fire_burst_shape_craft_explo_small01_gnd,
    burstParam2: &dummy_fire_burst_shape_craft_explo_small01_gnd, burstParam3: &dummy_fire_burst_shape_craft_explo_small02_gnd,
    burstParam4: &dummy_fire_burst_shape_craft_explo_small02_gnd, emitterSpeedMin: 50.0f, emitterSpeedMax: 80.0f, emitterGravity: 60.0f,
};

const FXPARAM_EXPLO_AT_OBJ_CENTER dummy_single_xplo_craft_explo_small = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    atBSphereCenter: true, minCount: 0, maxCount: 0, minScatterRadiusScale: 0.0f, maxScatterRadiusScale: 0.0f, minDiameterScale: 4.0f,
    diameterRndAddScale: 0.0f, speedScale: 1.5f, speedScaleRndAdd: 0.0f, rotMinDPS: 12, rotMaxDPS: 20, startDelay: 0.0f,
    createLight: false, createDetail: true, createGlowSingle: true, createGlowEvery: true,
};

const FXPARAM_EXPLO_AT_OBJ_CENTER dummy_single_xplo_craft_explo_small_gnd = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    atBSphereCenter: true, minCount: 0, maxCount: 0, minScatterRadiusScale: 0.0f, maxScatterRadiusScale: 0.0f, minDiameterScale: 4.0f,
    diameterRndAddScale: 0.0f, speedScale: 1.5f, speedScaleRndAdd: 0.0f, rotMinDPS: 12, rotMaxDPS: 20, startDelay: 0.0f,
    createLight: false, createDetail: true, createGlowSingle: true, createGlowEvery: true,
};

const FXPARAM_ExploLight dummy_light_craft_explo_small = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    localOffset: VEC3(0.0f, 0.0f, 0.0f), radius: 100.0f, totalTimeMin: 0.8f, totalTimeMax: 0.8f, fadeBeforeEndMin: 0.2f,
    fadeBeforeEndMax: 0.2f, defaultPalette: 1, defaultModPalette: 0, modulationSpeed: 0.0f, numColors: 0,
    colors: {
        {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150},
        {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150},
        {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150},
    },
};

const FXPARAM_ExploLight dummy_light_craft_explo_small_gnd = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    localOffset: VEC3(0.0f, 0.0f, 0.0f), radius: 40.0f, totalTimeMin: 0.8f, totalTimeMax: 0.8f, fadeBeforeEndMin: 0.2f,
    fadeBeforeEndMax: 0.2f, defaultPalette: 1, defaultModPalette: 0, modulationSpeed: 0.0f, numColors: 0,
    colors: {
        {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150},
        {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150},
        {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150}, {255, 255, 255, 150},
    },
};

FxPart vfx_calamaricruiser_xplo_flight_parts[] = {
    {FX_SHAPE_DEBRIS, &dummy_shape_debris_craft_explo_small_2},
    {FX_FIRE_BURST_SHAPE, &dummy_fire_burst_shape_craft_explo_small},
    {FX_SHOCKSPHERE, &dummy_shocksphere_craft_explo},
    {FX_EXPLO_AT_OBJ_CENTER, &dummy_single_xplo_craft_explo_medium},
    {FX_EXPLO_LIGHT, &dummy_light_craft_explo_medium},
    {FX_LIST_END},
};

FxBranch vfx_calamaricruiser_xplo_flight_branches[] = {{0, FX_ALWAYS, vfx_calamaricruiser_xplo_flight_parts}};
FxGroup vfx_calamaricruiser_xplo_flight_group = {0, 1, vfx_calamaricruiser_xplo_flight_branches};

FxPart vfx_calamaricruiser_xplo_ground_parts[] = {
    {FX_SHAPE_DEBRIS, &dummy_shape_debris_craft_explo_small_gnd},
    {FX_FIRE_BURST_SHAPE, &dummy_fire_burst_shape_craft_explo_small_gnd},
    {FX_SHOCKSPHERE, &dummy_shocksphere_craft_explo},
    {FX_EXPLO_AT_OBJ_CENTER, &dummy_single_xplo_craft_explo_small_gnd},
    {FX_EXPLO_LIGHT, &dummy_light_craft_explo_small_gnd},
    {FX_LIST_END},
};

FxBranch vfx_calamaricruiser_xplo_ground_branches[] = {{0, FX_ALWAYS, vfx_calamaricruiser_xplo_ground_parts}};
FxGroup vfx_calamaricruiser_xplo_ground_group = {0, 1, vfx_calamaricruiser_xplo_ground_branches};

FxStep vfx_calamaricruiser_xplo_steps[] = {
    FX_START_IF(FX_IN_FLIGHT, vfx_calamaricruiser_xplo_flight_group, vfx_calamaricruiser_xplo_ground_group),
    FX_STOP,
    FX_END,
};

FxEvent vfx_calamaricruiser_xplo[] = {{"all", 0, true, {steps: vfx_calamaricruiser_xplo_steps}}};

FxPart vfx_cloudcar_xplo_flight_parts[] = {
    {FX_SHAPE_DEBRIS, &dummy_shape_debris_craft_explo_small_2},
    {FX_FIRE_BURST_SHAPE, &dummy_fire_burst_shape_craft_explo_small},
    {FX_SHOCKSPHERE, &dummy_shocksphere_craft_explo},
    {FX_EXPLO_AT_OBJ_CENTER, &dummy_single_xplo_craft_explo_medium},
    {FX_EXPLO_LIGHT, &dummy_light_craft_explo_medium},
    {FX_LIST_END},
};

FxBranch vfx_cloudcar_xplo_flight_branches[] = {{0, FX_ALWAYS, vfx_cloudcar_xplo_flight_parts}};
FxGroup vfx_cloudcar_xplo_flight_group = {0, 1, vfx_cloudcar_xplo_flight_branches};

FxPart vfx_cloudcar_xplo_ground_parts[] = {
    {FX_SHAPE_DEBRIS, &dummy_shape_debris_craft_explo_small_gnd},
    {FX_FIRE_BURST_SHAPE, &dummy_fire_burst_shape_craft_explo_small_gnd},
    {FX_SHOCKSPHERE, &dummy_shocksphere_craft_explo},
    {FX_EXPLO_AT_OBJ_CENTER, &dummy_single_xplo_craft_explo_small_gnd},
    {FX_EXPLO_LIGHT, &dummy_light_craft_explo_small_gnd},
    {FX_LIST_END},
};

FxBranch vfx_cloudcar_xplo_ground_branches[] = {{0, FX_ALWAYS, vfx_cloudcar_xplo_ground_parts}};
FxGroup vfx_cloudcar_xplo_ground_group = {0, 1, vfx_cloudcar_xplo_ground_branches};

FxStep vfx_cloudcar_xplo_steps[] = {
    FX_START_IF(FX_IN_FLIGHT, vfx_cloudcar_xplo_flight_group, vfx_cloudcar_xplo_ground_group),
    FX_STOP,
    FX_END,
};

FxEvent vfx_cloudcar_xplo[] = {{"all", 0, true, {steps: vfx_cloudcar_xplo_steps}}};

FxPart vfx_door_xplo_flight_parts[] = {
    {FX_SHAPE_DEBRIS, &dummy_shape_debris_craft_explo_small_2},
    {FX_FIRE_BURST_SHAPE, &dummy_fire_burst_shape_craft_explo_small},
    {FX_SHOCKSPHERE, &dummy_shocksphere_craft_explo},
    {FX_EXPLO_AT_OBJ_CENTER, &dummy_single_xplo_craft_explo_medium},
    {FX_EXPLO_LIGHT, &dummy_light_craft_explo_medium},
    {FX_LIST_END},
};

FxBranch vfx_door_xplo_flight_branches[] = {{0, FX_ALWAYS, vfx_door_xplo_flight_parts}};
FxGroup vfx_door_xplo_flight_group = {0, 1, vfx_door_xplo_flight_branches};

FxPart vfx_door_xplo_ground_parts[] = {
    {FX_SHAPE_DEBRIS, &dummy_shape_debris_craft_explo_small_gnd},
    {FX_FIRE_BURST_SHAPE, &dummy_fire_burst_shape_craft_explo_small_gnd},
    {FX_SHOCKSPHERE, &dummy_shocksphere_craft_explo},
    {FX_EXPLO_AT_OBJ_CENTER, &dummy_single_xplo_craft_explo_small_gnd},
    {FX_EXPLO_LIGHT, &dummy_light_craft_explo_small_gnd},
    {FX_LIST_END},
};

FxBranch vfx_door_xplo_ground_branches[] = {{0, FX_ALWAYS, vfx_door_xplo_ground_parts}};
FxGroup vfx_door_xplo_ground_group = {0, 1, vfx_door_xplo_ground_branches};

FxStep vfx_door_xplo_steps[] = {
    FX_START_IF(FX_IN_FLIGHT, vfx_door_xplo_flight_group, vfx_door_xplo_ground_group),
    FX_STOP,
    FX_END,
};

FxEvent vfx_door_xplo[] = {{"all", 0, true, {steps: vfx_door_xplo_steps}}};

FxPart vfx_liftplatform_xplo_flight_parts[] = {
    {FX_SHAPE_DEBRIS, &dummy_shape_debris_craft_explo_small_2},
    {FX_FIRE_BURST_SHAPE, &dummy_fire_burst_shape_craft_explo_small},
    {FX_SHOCKSPHERE, &dummy_shocksphere_craft_explo},
    {FX_EXPLO_AT_OBJ_CENTER, &dummy_single_xplo_craft_explo_medium},
    {FX_EXPLO_LIGHT, &dummy_light_craft_explo_medium},
    {FX_LIST_END},
};

FxBranch vfx_liftplatform_xplo_flight_branches[] = {{0, FX_ALWAYS, vfx_liftplatform_xplo_flight_parts}};
FxGroup vfx_liftplatform_xplo_flight_group = {0, 1, vfx_liftplatform_xplo_flight_branches};

FxPart vfx_liftplatform_xplo_ground_parts[] = {
    {FX_SHAPE_DEBRIS, &dummy_shape_debris_craft_explo_small_gnd},
    {FX_FIRE_BURST_SHAPE, &dummy_fire_burst_shape_craft_explo_small_gnd},
    {FX_SHOCKSPHERE, &dummy_shocksphere_craft_explo},
    {FX_EXPLO_AT_OBJ_CENTER, &dummy_single_xplo_craft_explo_small_gnd},
    {FX_EXPLO_LIGHT, &dummy_light_craft_explo_small_gnd},
    {FX_LIST_END},
};

FxBranch vfx_liftplatform_xplo_ground_branches[] = {{0, FX_ALWAYS, vfx_liftplatform_xplo_ground_parts}};
FxGroup vfx_liftplatform_xplo_ground_group = {0, 1, vfx_liftplatform_xplo_ground_branches};

FxStep vfx_liftplatform_xplo_steps[] = {
    FX_START_IF(FX_IN_FLIGHT, vfx_liftplatform_xplo_flight_group, vfx_liftplatform_xplo_ground_group),
    FX_STOP,
    FX_END,
};

FxEvent vfx_liftplatform_xplo[] = {{"all", 0, true, {steps: vfx_liftplatform_xplo_steps}}};

FxPart vfx_rolling_log_xplo_flight_parts[] = {
    {FX_SHAPE_DEBRIS, &dummy_shape_debris_craft_explo_small_2},
    {FX_FIRE_BURST_SHAPE, &dummy_fire_burst_shape_craft_explo_small},
    {FX_SHOCKSPHERE, &dummy_shocksphere_craft_explo},
    {FX_EXPLO_AT_OBJ_CENTER, &dummy_single_xplo_craft_explo_medium},
    {FX_EXPLO_LIGHT, &dummy_light_craft_explo_medium},
    {FX_LIST_END},
};

FxBranch vfx_rolling_log_xplo_flight_branches[] = {{0, FX_ALWAYS, vfx_rolling_log_xplo_flight_parts}};
FxGroup vfx_rolling_log_xplo_flight_group = {0, 1, vfx_rolling_log_xplo_flight_branches};

FxPart vfx_rolling_log_xplo_ground_parts[] = {
    {FX_SHAPE_DEBRIS, &dummy_shape_debris_craft_explo_small_gnd},
    {FX_FIRE_BURST_SHAPE, &dummy_fire_burst_shape_craft_explo_small_gnd},
    {FX_SHOCKSPHERE, &dummy_shocksphere_craft_explo},
    {FX_EXPLO_AT_OBJ_CENTER, &dummy_single_xplo_craft_explo_small_gnd},
    {FX_EXPLO_LIGHT, &dummy_light_craft_explo_small_gnd},
    {FX_LIST_END},
};

FxBranch vfx_rolling_log_xplo_ground_branches[] = {{0, FX_ALWAYS, vfx_rolling_log_xplo_ground_parts}};
FxGroup vfx_rolling_log_xplo_ground_group = {0, 1, vfx_rolling_log_xplo_ground_branches};

FxStep vfx_rolling_log_xplo_steps[] = {
    FX_START_IF(FX_IN_FLIGHT, vfx_rolling_log_xplo_flight_group, vfx_rolling_log_xplo_ground_group),
    FX_STOP,
    FX_END,
};

FxEvent vfx_rolling_log_xplo[] = {{"all", 0, true, {steps: vfx_rolling_log_xplo_steps}}};

FxPart vfx_smashing_log_xplo_flight_parts[] = {
    {FX_SHAPE_DEBRIS, &dummy_shape_debris_craft_explo_small_2},
    {FX_FIRE_BURST_SHAPE, &dummy_fire_burst_shape_craft_explo_small},
    {FX_SHOCKSPHERE, &dummy_shocksphere_craft_explo},
    {FX_EXPLO_AT_OBJ_CENTER, &dummy_single_xplo_craft_explo_medium},
    {FX_EXPLO_LIGHT, &dummy_light_craft_explo_medium},
    {FX_LIST_END},
};

FxBranch vfx_smashing_log_xplo_flight_branches[] = {{0, FX_ALWAYS, vfx_smashing_log_xplo_flight_parts}};
FxGroup vfx_smashing_log_xplo_flight_group = {0, 1, vfx_smashing_log_xplo_flight_branches};

FxPart vfx_smashing_log_xplo_ground_parts[] = {
    {FX_SHAPE_DEBRIS, &dummy_shape_debris_craft_explo_small_gnd},
    {FX_FIRE_BURST_SHAPE, &dummy_fire_burst_shape_craft_explo_small_gnd},
    {FX_SHOCKSPHERE, &dummy_shocksphere_craft_explo},
    {FX_EXPLO_AT_OBJ_CENTER, &dummy_single_xplo_craft_explo_small_gnd},
    {FX_EXPLO_LIGHT, &dummy_light_craft_explo_small_gnd},
    {FX_LIST_END},
};

FxBranch vfx_smashing_log_xplo_ground_branches[] = {{0, FX_ALWAYS, vfx_smashing_log_xplo_ground_parts}};
FxGroup vfx_smashing_log_xplo_ground_group = {0, 1, vfx_smashing_log_xplo_ground_branches};

FxStep vfx_smashing_log_xplo_steps[] = {
    FX_START_IF(FX_IN_FLIGHT, vfx_smashing_log_xplo_flight_group, vfx_smashing_log_xplo_ground_group),
    FX_STOP,
    FX_END,
};

FxEvent vfx_smashing_log_xplo[] = {{"all", 0, true, {steps: vfx_smashing_log_xplo_steps}}};

FxPart vfx_catapult_xplo_flight_parts[] = {
    {FX_SHAPE_DEBRIS, &dummy_shape_debris_craft_explo_small_2},
    {FX_FIRE_BURST_SHAPE, &dummy_fire_burst_shape_craft_explo_small},
    {FX_SHOCKSPHERE, &dummy_shocksphere_craft_explo},
    {FX_EXPLO_AT_OBJ_CENTER, &dummy_single_xplo_craft_explo_medium},
    {FX_EXPLO_LIGHT, &dummy_light_craft_explo_medium},
    {FX_LIST_END},
};

FxBranch vfx_catapult_xplo_flight_branches[] = {{0, FX_ALWAYS, vfx_catapult_xplo_flight_parts}};
FxGroup vfx_catapult_xplo_flight_group = {0, 1, vfx_catapult_xplo_flight_branches};

FxPart vfx_catapult_xplo_ground_parts[] = {
    {FX_SHAPE_DEBRIS, &dummy_shape_debris_craft_explo_small_gnd},
    {FX_FIRE_BURST_SHAPE, &dummy_fire_burst_shape_craft_explo_small_gnd},
    {FX_SHOCKSPHERE, &dummy_shocksphere_craft_explo},
    {FX_EXPLO_AT_OBJ_CENTER, &dummy_single_xplo_craft_explo_small_gnd},
    {FX_EXPLO_LIGHT, &dummy_light_craft_explo_small_gnd},
    {FX_LIST_END},
};

FxBranch vfx_catapult_xplo_ground_branches[] = {{0, FX_ALWAYS, vfx_catapult_xplo_ground_parts}};
FxGroup vfx_catapult_xplo_ground_group = {0, 1, vfx_catapult_xplo_ground_branches};

FxStep vfx_catapult_xplo_steps[] = {
    FX_START_IF(FX_IN_FLIGHT, vfx_catapult_xplo_flight_group, vfx_catapult_xplo_ground_group),
    FX_STOP,
    FX_END,
};

FxEvent vfx_catapult_xplo[] = {{"all", 0, true, {steps: vfx_catapult_xplo_steps}}};

FxPart vfx_imperial_drone_xplo_flight_parts[] = {
    {FX_SHAPE_DEBRIS, &dummy_shape_debris_craft_explo_small_2},
    {FX_FIRE_BURST_SHAPE, &dummy_fire_burst_shape_craft_explo_small},
    {FX_SHOCKSPHERE, &dummy_shocksphere_craft_explo},
    {FX_EXPLO_AT_OBJ_CENTER, &dummy_single_xplo_craft_explo_medium},
    {FX_EXPLO_LIGHT, &dummy_light_craft_explo_medium},
    {FX_LIST_END},
};

FxBranch vfx_imperial_drone_xplo_flight_branches[] = {{0, FX_ALWAYS, vfx_imperial_drone_xplo_flight_parts}};
FxGroup vfx_imperial_drone_xplo_flight_group = {0, 1, vfx_imperial_drone_xplo_flight_branches};

FxPart vfx_imperial_drone_xplo_ground_parts[] = {
    {FX_SHAPE_DEBRIS, &dummy_shape_debris_craft_explo_small_gnd},
    {FX_FIRE_BURST_SHAPE, &dummy_fire_burst_shape_craft_explo_small_gnd},
    {FX_SHOCKSPHERE, &dummy_shocksphere_craft_explo},
    {FX_EXPLO_AT_OBJ_CENTER, &dummy_single_xplo_craft_explo_small_gnd},
    {FX_EXPLO_LIGHT, &dummy_light_craft_explo_small_gnd},
    {FX_LIST_END},
};

FxBranch vfx_imperial_drone_xplo_ground_branches[] = {{0, FX_ALWAYS, vfx_imperial_drone_xplo_ground_parts}};
FxGroup vfx_imperial_drone_xplo_ground_group = {0, 1, vfx_imperial_drone_xplo_ground_branches};

FxStep vfx_imperial_drone_xplo_steps[] = {
    FX_START_IF(FX_IN_FLIGHT, vfx_imperial_drone_xplo_flight_group, vfx_imperial_drone_xplo_ground_group),
    FX_STOP,
    FX_END,
};

FxEvent vfx_imperial_drone_xplo[] = {{"all", 0, true, {steps: vfx_imperial_drone_xplo_steps}}};

FxPart vfx_imperialsubmarine_xplo_flight_parts[] = {
    {FX_SHAPE_DEBRIS, &dummy_shape_debris_craft_explo_small_2},
    {FX_FIRE_BURST_SHAPE, &dummy_fire_burst_shape_craft_explo_small},
    {FX_SHOCKSPHERE, &dummy_shocksphere_craft_explo},
    {FX_EXPLO_AT_OBJ_CENTER, &dummy_single_xplo_craft_explo_medium},
    {FX_EXPLO_LIGHT, &dummy_light_craft_explo_medium},
    {FX_LIST_END},
};

FxBranch vfx_imperialsubmarine_xplo_flight_branches[] = {{0, FX_ALWAYS, vfx_imperialsubmarine_xplo_flight_parts}};
FxGroup vfx_imperialsubmarine_xplo_flight_group = {0, 1, vfx_imperialsubmarine_xplo_flight_branches};

FxPart vfx_imperialsubmarine_xplo_ground_parts[] = {
    {FX_SHAPE_DEBRIS, &dummy_shape_debris_craft_explo_small_gnd},
    {FX_FIRE_BURST_SHAPE, &dummy_fire_burst_shape_craft_explo_small_gnd},
    {FX_SHOCKSPHERE, &dummy_shocksphere_craft_explo},
    {FX_EXPLO_AT_OBJ_CENTER, &dummy_single_xplo_craft_explo_small_gnd},
    {FX_EXPLO_LIGHT, &dummy_light_craft_explo_small_gnd},
    {FX_LIST_END},
};

FxBranch vfx_imperialsubmarine_xplo_ground_branches[] = {{0, FX_ALWAYS, vfx_imperialsubmarine_xplo_ground_parts}};
FxGroup vfx_imperialsubmarine_xplo_ground_group = {0, 1, vfx_imperialsubmarine_xplo_ground_branches};

FxStep vfx_imperialsubmarine_xplo_steps[] = {
    FX_START_IF(FX_IN_FLIGHT, vfx_imperialsubmarine_xplo_flight_group, vfx_imperialsubmarine_xplo_ground_group),
    FX_STOP,
    FX_END,
};

FxEvent vfx_imperialsubmarine_xplo[] = {{"all", 0, true, {steps: vfx_imperialsubmarine_xplo_steps}}};

FxPart vfx_landspeeder_xplo_flight_parts[] = {
    {FX_SHAPE_DEBRIS, &dummy_shape_debris_craft_explo_small_2},
    {FX_FIRE_BURST_SHAPE, &dummy_fire_burst_shape_craft_explo_small},
    {FX_SHOCKSPHERE, &dummy_shocksphere_craft_explo},
    {FX_EXPLO_AT_OBJ_CENTER, &dummy_single_xplo_craft_explo_medium},
    {FX_EXPLO_LIGHT, &dummy_light_craft_explo_medium},
    {FX_LIST_END},
};

FxBranch vfx_landspeeder_xplo_flight_branches[] = {{0, FX_ALWAYS, vfx_landspeeder_xplo_flight_parts}};
FxGroup vfx_landspeeder_xplo_flight_group = {0, 1, vfx_landspeeder_xplo_flight_branches};

FxPart vfx_landspeeder_xplo_ground_parts[] = {
    {FX_SHAPE_DEBRIS, &dummy_shape_debris_craft_explo_small_gnd},
    {FX_FIRE_BURST_SHAPE, &dummy_fire_burst_shape_craft_explo_small_gnd},
    {FX_SHOCKSPHERE, &dummy_shocksphere_craft_explo},
    {FX_EXPLO_AT_OBJ_CENTER, &dummy_single_xplo_craft_explo_small_gnd},
    {FX_EXPLO_LIGHT, &dummy_light_craft_explo_small_gnd},
    {FX_LIST_END},
};

FxBranch vfx_landspeeder_xplo_ground_branches[] = {{0, FX_ALWAYS, vfx_landspeeder_xplo_ground_parts}};
FxGroup vfx_landspeeder_xplo_ground_group = {0, 1, vfx_landspeeder_xplo_ground_branches};

FxStep vfx_landspeeder_xplo_steps[] = {
    FX_START_IF(FX_IN_FLIGHT, vfx_landspeeder_xplo_flight_group, vfx_landspeeder_xplo_ground_group),
    FX_STOP,
    FX_END,
};

FxEvent vfx_landspeeder_xplo[] = {{"all", 0, true, {steps: vfx_landspeeder_xplo_steps}}};

FxPart vfx_mawshieldgen_xplo_flight_parts[] = {
    {FX_SHAPE_DEBRIS, &dummy_shape_debris_craft_explo_small_2},
    {FX_FIRE_BURST_SHAPE, &dummy_fire_burst_shape_craft_explo_small},
    {FX_SHOCKSPHERE, &dummy_shocksphere_craft_explo},
    {FX_EXPLO_AT_OBJ_CENTER, &dummy_single_xplo_craft_explo_medium},
    {FX_EXPLO_LIGHT, &dummy_light_craft_explo_medium},
    {FX_LIST_END},
};

FxBranch vfx_mawshieldgen_xplo_flight_branches[] = {{0, FX_ALWAYS, vfx_mawshieldgen_xplo_flight_parts}};
FxGroup vfx_mawshieldgen_xplo_flight_group = {0, 1, vfx_mawshieldgen_xplo_flight_branches};

FxPart vfx_mawshieldgen_xplo_ground_parts[] = {
    {FX_SHAPE_DEBRIS, &dummy_shape_debris_craft_explo_small_gnd},
    {FX_FIRE_BURST_SHAPE, &dummy_fire_burst_shape_craft_explo_small_gnd},
    {FX_SHOCKSPHERE, &dummy_shocksphere_craft_explo},
    {FX_EXPLO_AT_OBJ_CENTER, &dummy_single_xplo_craft_explo_small_gnd},
    {FX_EXPLO_LIGHT, &dummy_light_craft_explo_small_gnd},
    {FX_LIST_END},
};

FxBranch vfx_mawshieldgen_xplo_ground_branches[] = {{0, FX_ALWAYS, vfx_mawshieldgen_xplo_ground_parts}};
FxGroup vfx_mawshieldgen_xplo_ground_group = {0, 1, vfx_mawshieldgen_xplo_ground_branches};

FxStep vfx_mawshieldgen_xplo_steps[] = {
    FX_START_IF(FX_IN_FLIGHT, vfx_mawshieldgen_xplo_flight_group, vfx_mawshieldgen_xplo_ground_group),
    FX_STOP,
    FX_END,
};

FxEvent vfx_mawshieldgen_xplo[] = {{"all", 0, true, {steps: vfx_mawshieldgen_xplo_steps}}};

FxPart vfx_skiffrailgunner_xplo_flight_parts[] = {
    {FX_SHAPE_DEBRIS, &dummy_shape_debris_craft_explo_small_2},
    {FX_FIRE_BURST_SHAPE, &dummy_fire_burst_shape_craft_explo_small},
    {FX_SHOCKSPHERE, &dummy_shocksphere_craft_explo},
    {FX_EXPLO_AT_OBJ_CENTER, &dummy_single_xplo_craft_explo_medium},
    {FX_EXPLO_LIGHT, &dummy_light_craft_explo_medium},
    {FX_LIST_END},
};

FxBranch vfx_skiffrailgunner_xplo_flight_branches[] = {{0, FX_ALWAYS, vfx_skiffrailgunner_xplo_flight_parts}};
FxGroup vfx_skiffrailgunner_xplo_flight_group = {0, 1, vfx_skiffrailgunner_xplo_flight_branches};

FxPart vfx_skiffrailgunner_xplo_ground_parts[] = {
    {FX_SHAPE_DEBRIS, &dummy_shape_debris_craft_explo_small_gnd},
    {FX_FIRE_BURST_SHAPE, &dummy_fire_burst_shape_craft_explo_small_gnd},
    {FX_SHOCKSPHERE, &dummy_shocksphere_craft_explo},
    {FX_EXPLO_AT_OBJ_CENTER, &dummy_single_xplo_craft_explo_small_gnd},
    {FX_EXPLO_LIGHT, &dummy_light_craft_explo_small_gnd},
    {FX_LIST_END},
};

FxBranch vfx_skiffrailgunner_xplo_ground_branches[] = {{0, FX_ALWAYS, vfx_skiffrailgunner_xplo_ground_parts}};
FxGroup vfx_skiffrailgunner_xplo_ground_group = {0, 1, vfx_skiffrailgunner_xplo_ground_branches};

FxStep vfx_skiffrailgunner_xplo_steps[] = {
    FX_START_IF(FX_IN_FLIGHT, vfx_skiffrailgunner_xplo_flight_group, vfx_skiffrailgunner_xplo_ground_group),
    FX_STOP,
    FX_END,
};

FxEvent vfx_skiffrailgunner_xplo[] = {{"all", 0, true, {steps: vfx_skiffrailgunner_xplo_steps}}};

FxPart vfx_techupgrade_xplo_flight_parts[] = {
    {FX_SHAPE_DEBRIS, &dummy_shape_debris_craft_explo_small_2},
    {FX_FIRE_BURST_SHAPE, &dummy_fire_burst_shape_craft_explo_small},
    {FX_SHOCKSPHERE, &dummy_shocksphere_craft_explo},
    {FX_EXPLO_AT_OBJ_CENTER, &dummy_single_xplo_craft_explo_medium},
    {FX_EXPLO_LIGHT, &dummy_light_craft_explo_medium},
    {FX_LIST_END},
};

FxBranch vfx_techupgrade_xplo_flight_branches[] = {{0, FX_ALWAYS, vfx_techupgrade_xplo_flight_parts}};
FxGroup vfx_techupgrade_xplo_flight_group = {0, 1, vfx_techupgrade_xplo_flight_branches};

FxPart vfx_techupgrade_xplo_ground_parts[] = {
    {FX_SHAPE_DEBRIS, &dummy_shape_debris_craft_explo_small_gnd},
    {FX_FIRE_BURST_SHAPE, &dummy_fire_burst_shape_craft_explo_small_gnd},
    {FX_SHOCKSPHERE, &dummy_shocksphere_craft_explo},
    {FX_EXPLO_AT_OBJ_CENTER, &dummy_single_xplo_craft_explo_small_gnd},
    {FX_EXPLO_LIGHT, &dummy_light_craft_explo_small_gnd},
    {FX_LIST_END},
};

FxBranch vfx_techupgrade_xplo_ground_branches[] = {{0, FX_ALWAYS, vfx_techupgrade_xplo_ground_parts}};
FxGroup vfx_techupgrade_xplo_ground_group = {0, 1, vfx_techupgrade_xplo_ground_branches};

FxStep vfx_techupgrade_xplo_steps[] = {
    FX_START_IF(FX_IN_FLIGHT, vfx_techupgrade_xplo_flight_group, vfx_techupgrade_xplo_ground_group),
    FX_STOP,
    FX_END,
};

FxEvent vfx_techupgrade_xplo[] = {{"all", 0, true, {steps: vfx_techupgrade_xplo_steps}}};

FxPart vfx_hothioncannon_xplo_flight_parts[] = {
    {FX_SHAPE_DEBRIS, &dummy_shape_debris_craft_explo_small_2},
    {FX_FIRE_BURST_SHAPE, &dummy_fire_burst_shape_craft_explo_small},
    {FX_SHOCKSPHERE, &dummy_shocksphere_craft_explo},
    {FX_EXPLO_AT_OBJ_CENTER, &dummy_single_xplo_craft_explo_medium},
    {FX_EXPLO_LIGHT, &dummy_light_craft_explo_medium},
    {FX_LIST_END},
};

FxBranch vfx_hothioncannon_xplo_flight_branches[] = {{0, FX_ALWAYS, vfx_hothioncannon_xplo_flight_parts}};
FxGroup vfx_hothioncannon_xplo_flight_group = {0, 1, vfx_hothioncannon_xplo_flight_branches};

FxPart vfx_hothioncannon_xplo_ground_parts[] = {
    {FX_SHAPE_DEBRIS, &dummy_shape_debris_craft_explo_small_gnd},
    {FX_FIRE_BURST_SHAPE, &dummy_fire_burst_shape_craft_explo_small_gnd},
    {FX_SHOCKSPHERE, &dummy_shocksphere_craft_explo},
    {FX_EXPLO_AT_OBJ_CENTER, &dummy_single_xplo_craft_explo_small_gnd},
    {FX_EXPLO_LIGHT, &dummy_light_craft_explo_small_gnd},
    {FX_LIST_END},
};

FxBranch vfx_hothioncannon_xplo_ground_branches[] = {{0, FX_ALWAYS, vfx_hothioncannon_xplo_ground_parts}};
FxGroup vfx_hothioncannon_xplo_ground_group = {0, 1, vfx_hothioncannon_xplo_ground_branches};

FxStep vfx_hothioncannon_xplo_steps[] = {
    FX_START_IF(FX_IN_FLIGHT, vfx_hothioncannon_xplo_flight_group, vfx_hothioncannon_xplo_ground_group),
    FX_STOP,
    FX_END,
};

FxEvent vfx_hothioncannon_xplo[] = {{"all", 0, true, {steps: vfx_hothioncannon_xplo_steps}}};

FxPart vfx_dsexhaust_xplo_flight_parts[] = {
    {FX_SHAPE_DEBRIS, &dummy_shape_debris_craft_explo_small_2},
    {FX_FIRE_BURST_SHAPE, &dummy_fire_burst_shape_craft_explo_small},
    {FX_SHOCKSPHERE, &dummy_shocksphere_craft_explo},
    {FX_EXPLO_AT_OBJ_CENTER, &dummy_single_xplo_craft_explo_medium},
    {FX_EXPLO_LIGHT, &dummy_light_craft_explo_medium},
    {FX_LIST_END},
};

FxBranch vfx_dsexhaust_xplo_flight_branches[] = {{0, FX_ALWAYS, vfx_dsexhaust_xplo_flight_parts}};
FxGroup vfx_dsexhaust_xplo_flight_group = {0, 1, vfx_dsexhaust_xplo_flight_branches};

FxPart vfx_dsexhaust_xplo_ground_parts[] = {
    {FX_SHAPE_DEBRIS, &dummy_shape_debris_craft_explo_small_gnd},
    {FX_FIRE_BURST_SHAPE, &dummy_fire_burst_shape_craft_explo_small_gnd},
    {FX_SHOCKSPHERE, &dummy_shocksphere_craft_explo},
    {FX_EXPLO_AT_OBJ_CENTER, &dummy_single_xplo_craft_explo_small_gnd},
    {FX_EXPLO_LIGHT, &dummy_light_craft_explo_small_gnd},
    {FX_LIST_END},
};

FxBranch vfx_dsexhaust_xplo_ground_branches[] = {{0, FX_ALWAYS, vfx_dsexhaust_xplo_ground_parts}};
FxGroup vfx_dsexhaust_xplo_ground_group = {0, 1, vfx_dsexhaust_xplo_ground_branches};

FxStep vfx_dsexhaust_xplo_steps[] = {
    FX_START_IF(FX_IN_FLIGHT, vfx_dsexhaust_xplo_flight_group, vfx_dsexhaust_xplo_ground_group),
    FX_STOP,
    FX_END,
};

FxEvent vfx_dsexhaust_xplo[] = {{"all", 0, true, {steps: vfx_dsexhaust_xplo_steps}}};

FxPart vfx_mawtrain_xplo_flight_parts[] = {
    {FX_SHAPE_DEBRIS, &dummy_shape_debris_craft_explo_small_2},
    {FX_FIRE_BURST_SHAPE, &dummy_fire_burst_shape_craft_explo_small},
    {FX_SHOCKSPHERE, &dummy_shocksphere_craft_explo},
    {FX_EXPLO_AT_OBJ_CENTER, &dummy_single_xplo_craft_explo_medium},
    {FX_EXPLO_LIGHT, &dummy_light_craft_explo_medium},
    {FX_LIST_END},
};

FxBranch vfx_mawtrain_xplo_flight_branches[] = {{0, FX_ALWAYS, vfx_mawtrain_xplo_flight_parts}};
FxGroup vfx_mawtrain_xplo_flight_group = {0, 1, vfx_mawtrain_xplo_flight_branches};

FxPart vfx_mawtrain_xplo_ground_parts[] = {
    {FX_SHAPE_DEBRIS, &dummy_shape_debris_craft_explo_small_gnd},
    {FX_FIRE_BURST_SHAPE, &dummy_fire_burst_shape_craft_explo_small_gnd},
    {FX_SHOCKSPHERE, &dummy_shocksphere_craft_explo},
    {FX_EXPLO_AT_OBJ_CENTER, &dummy_single_xplo_craft_explo_small_gnd},
    {FX_EXPLO_LIGHT, &dummy_light_craft_explo_small_gnd},
    {FX_LIST_END},
};

FxBranch vfx_mawtrain_xplo_ground_branches[] = {{0, FX_ALWAYS, vfx_mawtrain_xplo_ground_parts}};
FxGroup vfx_mawtrain_xplo_ground_group = {0, 1, vfx_mawtrain_xplo_ground_branches};

FxStep vfx_mawtrain_xplo_steps[] = {
    FX_START_IF(FX_IN_FLIGHT, vfx_mawtrain_xplo_flight_group, vfx_mawtrain_xplo_ground_group),
    FX_STOP,
    FX_END,
};

FxEvent vfx_mawtrain_xplo[] = {{"all", 0, true, {steps: vfx_mawtrain_xplo_steps}}};

FxPart vfx_academyradiotower_xplo_flight_parts[] = {
    {FX_SHAPE_DEBRIS, &dummy_shape_debris_craft_explo_small_2},
    {FX_FIRE_BURST_SHAPE, &dummy_fire_burst_shape_craft_explo_small},
    {FX_SHOCKSPHERE, &dummy_shocksphere_craft_explo},
    {FX_EXPLO_AT_OBJ_CENTER, &dummy_single_xplo_craft_explo_medium},
    {FX_EXPLO_LIGHT, &dummy_light_craft_explo_medium},
    {FX_LIST_END},
};

FxBranch vfx_academyradiotower_xplo_flight_branches[] = {{0, FX_ALWAYS, vfx_academyradiotower_xplo_flight_parts}};
FxGroup vfx_academyradiotower_xplo_flight_group = {0, 1, vfx_academyradiotower_xplo_flight_branches};

FxPart vfx_academyradiotower_xplo_ground_parts[] = {
    {FX_SHAPE_DEBRIS, &dummy_shape_debris_craft_explo_small_gnd},
    {FX_FIRE_BURST_SHAPE, &dummy_fire_burst_shape_craft_explo_small_gnd},
    {FX_SHOCKSPHERE, &dummy_shocksphere_craft_explo},
    {FX_EXPLO_AT_OBJ_CENTER, &dummy_single_xplo_craft_explo_small_gnd},
    {FX_EXPLO_LIGHT, &dummy_light_craft_explo_small_gnd},
    {FX_LIST_END},
};

FxBranch vfx_academyradiotower_xplo_ground_branches[] = {{0, FX_ALWAYS, vfx_academyradiotower_xplo_ground_parts}};
FxGroup vfx_academyradiotower_xplo_ground_group = {0, 1, vfx_academyradiotower_xplo_ground_branches};

FxStep vfx_academyradiotower_xplo_steps[] = {
    FX_START_IF(FX_IN_FLIGHT, vfx_academyradiotower_xplo_flight_group, vfx_academyradiotower_xplo_ground_group),
    FX_STOP,
    FX_END,
};

FxEvent vfx_academyradiotower_xplo[] = {{"all", 0, true, {steps: vfx_academyradiotower_xplo_steps}}};

FxPart vfx_academysearchlight_xplo_flight_parts[] = {
    {FX_SHAPE_DEBRIS, &dummy_shape_debris_craft_explo_small_2},
    {FX_FIRE_BURST_SHAPE, &dummy_fire_burst_shape_craft_explo_small},
    {FX_SHOCKSPHERE, &dummy_shocksphere_craft_explo},
    {FX_EXPLO_AT_OBJ_CENTER, &dummy_single_xplo_craft_explo_medium},
    {FX_EXPLO_LIGHT, &dummy_light_craft_explo_medium},
    {FX_LIST_END},
};

FxBranch vfx_academysearchlight_xplo_flight_branches[] = {{0, FX_ALWAYS, vfx_academysearchlight_xplo_flight_parts}};
FxGroup vfx_academysearchlight_xplo_flight_group = {0, 1, vfx_academysearchlight_xplo_flight_branches};

FxPart vfx_academysearchlight_xplo_ground_parts[] = {
    {FX_SHAPE_DEBRIS, &dummy_shape_debris_craft_explo_small_gnd},
    {FX_FIRE_BURST_SHAPE, &dummy_fire_burst_shape_craft_explo_small_gnd},
    {FX_SHOCKSPHERE, &dummy_shocksphere_craft_explo},
    {FX_EXPLO_AT_OBJ_CENTER, &dummy_single_xplo_craft_explo_small_gnd},
    {FX_EXPLO_LIGHT, &dummy_light_craft_explo_small_gnd},
    {FX_LIST_END},
};

FxBranch vfx_academysearchlight_xplo_ground_branches[] = {{0, FX_ALWAYS, vfx_academysearchlight_xplo_ground_parts}};
FxGroup vfx_academysearchlight_xplo_ground_group = {0, 1, vfx_academysearchlight_xplo_ground_branches};

FxStep vfx_academysearchlight_xplo_steps[] = {
    FX_START_IF(FX_IN_FLIGHT, vfx_academysearchlight_xplo_flight_group, vfx_academysearchlight_xplo_ground_group),
    FX_STOP,
    FX_END,
};

FxEvent vfx_academysearchlight_xplo[] = {{"all", 0, true, {steps: vfx_academysearchlight_xplo_steps}}};

FxPart vfx_bespinbaloon_xplo_flight_parts[] = {
    {FX_SHAPE_DEBRIS, &dummy_shape_debris_craft_explo_small_2},
    {FX_FIRE_BURST_SHAPE, &dummy_fire_burst_shape_craft_explo_small},
    {FX_SHOCKSPHERE, &dummy_shocksphere_craft_explo},
    {FX_EXPLO_AT_OBJ_CENTER, &dummy_single_xplo_craft_explo_medium},
    {FX_EXPLO_LIGHT, &dummy_light_craft_explo_medium},
    {FX_LIST_END},
};

FxBranch vfx_bespinbaloon_xplo_flight_branches[] = {{0, FX_ALWAYS, vfx_bespinbaloon_xplo_flight_parts}};
FxGroup vfx_bespinbaloon_xplo_flight_group = {0, 1, vfx_bespinbaloon_xplo_flight_branches};

FxPart vfx_bespinbaloon_xplo_ground_parts[] = {
    {FX_SHAPE_DEBRIS, &dummy_shape_debris_craft_explo_small_gnd},
    {FX_FIRE_BURST_SHAPE, &dummy_fire_burst_shape_craft_explo_small_gnd},
    {FX_SHOCKSPHERE, &dummy_shocksphere_craft_explo},
    {FX_EXPLO_AT_OBJ_CENTER, &dummy_single_xplo_craft_explo_small_gnd},
    {FX_EXPLO_LIGHT, &dummy_light_craft_explo_small_gnd},
    {FX_LIST_END},
};

FxBranch vfx_bespinbaloon_xplo_ground_branches[] = {{0, FX_ALWAYS, vfx_bespinbaloon_xplo_ground_parts}};
FxGroup vfx_bespinbaloon_xplo_ground_group = {0, 1, vfx_bespinbaloon_xplo_ground_branches};

FxStep vfx_bespinbaloon_xplo_steps[] = {
    FX_START_IF(FX_IN_FLIGHT, vfx_bespinbaloon_xplo_flight_group, vfx_bespinbaloon_xplo_ground_group),
    FX_STOP,
    FX_END,
};

FxEvent vfx_bespinbaloon_xplo[] = {{"all", 0, true, {steps: vfx_bespinbaloon_xplo_steps}}};

FxPart vfx_bespinpowergenerator_xplo_flight_parts[] = {
    {FX_SHAPE_DEBRIS, &dummy_shape_debris_craft_explo_small_2},
    {FX_FIRE_BURST_SHAPE, &dummy_fire_burst_shape_craft_explo_small},
    {FX_SHOCKSPHERE, &dummy_shocksphere_craft_explo},
    {FX_EXPLO_AT_OBJ_CENTER, &dummy_single_xplo_craft_explo_medium},
    {FX_EXPLO_LIGHT, &dummy_light_craft_explo_medium},
    {FX_LIST_END},
};

FxBranch vfx_bespinpowergenerator_xplo_flight_branches[] = {{0, FX_ALWAYS, vfx_bespinpowergenerator_xplo_flight_parts}};
FxGroup vfx_bespinpowergenerator_xplo_flight_group = {0, 1, vfx_bespinpowergenerator_xplo_flight_branches};

FxPart vfx_bespinpowergenerator_xplo_ground_parts[] = {
    {FX_SHAPE_DEBRIS, &dummy_shape_debris_craft_explo_small_gnd},
    {FX_FIRE_BURST_SHAPE, &dummy_fire_burst_shape_craft_explo_small_gnd},
    {FX_SHOCKSPHERE, &dummy_shocksphere_craft_explo},
    {FX_EXPLO_AT_OBJ_CENTER, &dummy_single_xplo_craft_explo_small_gnd},
    {FX_EXPLO_LIGHT, &dummy_light_craft_explo_small_gnd},
    {FX_LIST_END},
};

FxBranch vfx_bespinpowergenerator_xplo_ground_branches[] = {{0, FX_ALWAYS, vfx_bespinpowergenerator_xplo_ground_parts}};
FxGroup vfx_bespinpowergenerator_xplo_ground_group = {0, 1, vfx_bespinpowergenerator_xplo_ground_branches};

FxStep vfx_bespinpowergenerator_xplo_steps[] = {
    FX_START_IF(FX_IN_FLIGHT, vfx_bespinpowergenerator_xplo_flight_group, vfx_bespinpowergenerator_xplo_ground_group),
    FX_STOP,
    FX_END,
};

FxEvent vfx_bespinpowergenerator_xplo[] = {{"all", 0, true, {steps: vfx_bespinpowergenerator_xplo_steps}}};

const FXPARAM_ScorchMark dummy_scorch_mark_apc = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    type: 0, stMode: false, gndScaleXmin: 1.5f, gndScaleXmax: 1.5f, gndScaleZmin: 6.0f, gndScaleZmax: 6.0f, gndRaiseY: 0.1f,
    gndMinAlpha: 200, gndMaxAlpha: 200, gndColor: {0, 0, 0, 255}, gndLifeTime: 30.0f, fltScaleXmin: 8.0f, fltScaleXmax: 8.0f,
    fltScaleZmin: 20.0f, fltScaleZmax: 20.0f, fltRaiseY: 0.2f, fltMinAlpha: 200, fltMaxAlpha: 200, fltColor: {0, 0, 0, 255},
    fltLifeTime: 30.0f, maxRndRotate: 0.0f,
};

// All of them. FxEventManager::RS_registerLevelEvents registers them.
FxEventName fx_event_names[] = {
    {"VFX_implandingshipXplo", 1, vfx_implandingship_xplo},
    {"VFX_implanderXplo", 1, vfx_implander_xplo},
    {"VFX_implanderatstXplo", 1, vfx_implanderatst_xplo},
    {"VFX_rebeltransportXplo", 1, vfx_rebeltransport_xplo},
    {"VFX_rebelcruiserXplo", 1, vfx_rebelcruiser_xplo},
    {"VFX_blockaderunnerXplo", 1, vfx_blockaderunner_xplo},
    {"VFX_imperialescortcarrierXplo", 1, vfx_imperialescortcarrier_xplo},
    {"VFX_republicgunshipXplo", 1, vfx_republicgunship_xplo},
    {"VFX_sdtopshieldgenXplo", 1, vfx_sdtopshieldgen_xplo},
    {"VFX_sdbotshieldgenXplo", 1, vfx_sdbotshieldgen_xplo},
    {"VFX_sdcommanddeckXplo", 1, vfx_turret_xplo},
    {"VFX_imperialtankerXplo", 1, vfx_imperialtanker_xplo},
    {"VFX_impshuttleXplo", 1, vfx_impshuttle_xplo},
    {"VFX_apcXplo", 1, vfx_apc_xplo},
    {"VFX_apcGunTurretXplo", 1, vfx_turret_xplo},
    {"VFX_impboxHit", 2, vfx_impbox_hit},
    {"VFX_impboxXplo", 1, vfx_impbox_xplo},
    {"VFX_footprintATST", 1, vfx_footprint_atst},
    {"VFX_footprintATAT", 1, vfx_footprint_atat},
    {"VFX_footprintCharacter", 1, vfx_footprint_character},
    {"VFX_footprintTaunTaun", 1, vfx_footprint_taun_taun},
    {"VFX_dsdeflectorXplo", 1, vfx_dsdeflector_xplo},
    {"VFX_dsdeflectorDebrisXplo", 1, vfx_dsdeflector_debris_xplo},
    {"VFX_mawgunsphereXplo", 1, vfx_mawgunsphere_xplo},
    {"VFX_grenadeExplo", 1, vfx_grenade_explo},
    {"VFX_tiebombExplo", 1, vfx_tiebomb_explo},
    {"VFX_ywingbombExplo", 1, vfx_ywingbomb_explo},
    {"VFX_asteroidBreakSmall", 1, vfx_asteroid_break_small},
    {"VFX_asteroidBreakMedium", 1, vfx_asteroid_break_medium},
    {"VFX_asteroidBreakLarge", 1, vfx_asteroid_break_large},
    {"VFX_electricDischargeIon", 1, vfx_electric_discharge_ion},
    {"VFX_electricDischargeIonPlayer", 1, vfx_electric_discharge_ion_player},
    {"VFX_concussionHit", 1, vfx_concussion_hit},
    {"VFX_concussionHitPlayer", 1, vfx_concussion_hit_player},
    {"VFX_debrisHitsWorld", 1, vfx_debris_hits_world},
    {"VFX_turretXplo", 1, vfx_turret_xplo},
    {"VFX_mawguntowerHit", 1, vfx_default_hit},
    {"VFX_mawguntowerXplo", 1, vfx_mawguntower_xplo},
    {"VFX_mawrefineryTorch", 1, vfx_mawrefinery_torch},
    {"VFX_mawbaseXplo", 1, vfx_mawbase_xplo},
    {"VFX_multiplayerBaseXplo", 1, vfx_multiplayer_base_xplo},
    {"VFX_cloakingDeviceXplo", 1, vfx_cloaking_device_xplo},
    {"VFX_hothgeneratorHit", 1, vfx_hothgenerator_hit},
    {"VFX_hothgeneratorXplo", 1, vfx_hothgenerator_xplo},
    {"VFX_hothcrateHit", 1, vfx_default_hit},
    {"VFX_hothcrateXplo", 1, vfx_hothcrate_xplo},
    {"VFX_hothcannonHit", 1, vfx_default_hit},
    {"VFX_hothcannonXplo", 1, vfx_hothcannon_xplo},
    {"VFX_hothturretHit", 1, vfx_default_hit},
    {"VFX_hothturretXplo", 1, vfx_hothturret_xplo},
    {"VFX_hothobservationHit", 1, vfx_default_hit},
    {"VFX_hothobservationXplo", 1, vfx_hothobservation_xplo},
    {"VFX_yavinlightHit", 1, vfx_default_hit},
    {"VFX_yavinlight1Xplo", 1, vfx_yavinlight1_xplo},
    {"VFX_yavinlight2Xplo", 1, vfx_yavinlight2_xplo},
    {"VFX_bespingascontainerHit", 1, vfx_default_hit},
    {"VFX_bespingascontainerXplo", 1, vfx_bespingascontainer_xplo},
    {"VFX_bespinturbolaserHit", 1, vfx_default_hit},
    {"VFX_bespinturbolaserXplo", 1, vfx_bespinturbolaser_xplo},
    {"VFX_tieKill", 1, vfx_tie_kill},
    {"VFX_tieDestroy", 1, vfx_tie_destroy},
    {"VFX_tieDestroyCrashed", 1, vfx_tie_destroy_crashed},
    {"VFX_tieWaterSplash", 1, vfx_tie_water_splash},
    {"VFX_atptKill", 1, vfx_atpt_kill},
    {"VFX_atptDebrisColl", 1, vfx_atpt_debris_coll},
    {"VFX_academyBldGenericXplo", 1, vfx_academy_bld_generic_xplo},
    {"VFX_academybuildingHit", 1, vfx_default_hit},
    {"VFX_academyaabuildingturretHit", 1, vfx_default_hit},
    {"VFX_academyaabuildingturretXplo", 1, vfx_bakuramistow_xplo},
    {"VFX_academyBldCellCamExplo", 1, vfx_academy_bld_cell_cam_explo},
    {"VFX_academyRadarXplo", 1, vfx_academy_radar_xplo},
    {"VFX_academyRadarHit", 1, vfx_default_hit},
    {"VFX_atstKill", 1, vfx_atst_kill},
    {"VFX_atstDestroy", 1, vfx_atst_destroy},
    {"VFX_atstheadBlowUp", 1, vfx_atsthead_blow_up},
    {"VFX_atstRollingLog", 1, vfx_atst_rolling_log},
    {"VFX_atstSwingingLog", 1, vfx_atst_swinging_log},
    {"VFX_atatDestroy", 1, vfx_atat_destroy},
    {"VFX_atatDestroyScorch", 1, vfx_atat_destroy_scorch},
    {"VFX_atatHeadBlowUpDebris", 1, vfx_atat_head_blow_up_debris},
    {"VFX_atatHeadBlowUp", 1, vfx_atat_head_blow_up},
    {"VFX_playerCraftXplo", 1, vfx_nsf_xplo},
    {"VFX_awingXplo", 1, vfx_nsf_xplo},
    {"VFX_xwingXplo", 1, vfx_nsf_xplo},
    {"VFX_ywingXplo", 1, vfx_nsf_xplo},
    {"VFX_bwingXplo", 1, vfx_nsf_xplo},
    {"VFX_skyhopperXplo", 1, vfx_nsf_xplo},
    {"VFX_slave1Xplo", 1, vfx_nsf_xplo},
    {"VFX_nsfXplo", 1, vfx_nsf_xplo},
    {"VFX_falconXplo", 1, vfx_nsf_xplo},
    {"VFX_jsfXplo", 1, vfx_nsf_xplo},
    {"VFX_snowspeederXplo", 1, vfx_nsf_xplo},
    {"VFX_landspeederXplo", 1, vfx_nsf_xplo},
    {"VFX_speederbikeXplo", 1, vfx_speederbike_xplo},
    {"VFX_droidXplo", 1, vfx_droid_xplo},
    {"VFX_intdroidXplo", 1, vfx_intdroid_xplo},
    {"VFX_omega4xplocontainerXplo", 1, vfx_omega4_xplocontainer_xplo},
    {"VFX_omega4relaydishXplo", 1, vfx_omega4_relaydish_xplo},
    {"VFX_omega4turbineSXplo", 1, vfx_omega4_turbine_s_xplo},
    {"VFX_omega4turbineMXplo", 1, vfx_omega4_turbine_m_xplo},
    {"VFX_omega4turbineLXplo", 1, vfx_omega4_turbine_l_xplo},
    {"VFX_omega4turbineHit", 1, vfx_omega4_turbine_hit},
    {"VFX_ralltiirBombXplo", 1, vfx_ralltiir_bomb_xplo},
    {"VFX_ralltiirBombDrag", 2, vfx_ralltiir_bomb_drag},
    {"VFX_ralltiirbridgeHit", 1, vfx_default_hit},
    {"VFX_genericStaticHit", 1, vfx_generic_static_hit},
    {"VFX_indoorPortalHit", 1, vfx_indoor_portal_hit},
    {"VFX_defaultHitPlayer", 2, vfx_default_hit_player},
    {"VFX_defaultHitPlayerWorld", 1, vfx_default_hit_player_world},
    {"VFX_defaultHit", 1, vfx_default_hit},
    {"VFX_playerFellInWater", 1, vfx_player_fell_in_water},
    {"VFX_playerDeathFireSmoke", 1, vfx_player_death_fire_smoke},
    {"VFX_tatooineBldXplo", 1, vfx_tatooine_bld_xplo},
    {"VFX_bakuramistowXplo", 1, vfx_bakuramistow_xplo},
    {"VFX_tatooineBigBldXplo", 1, vfx_tatooine_big_bld_xplo},
    {"VFX_fondorGenXplo", 1, vfx_fondor_gen_xplo},
    {"VFX_fondorGenFenceXplo", 1, vfx_fondor_gen_fence_xplo},
    {"VFX_dagobahSpiderCaveXplo", 1, vfx_dagobah_spider_cave_xplo},
    {"VFX_bespinbridgeXplo", 1, vfx_bespinbridge_xplo},
    {"VFX_bespinbridgeHit", 1, vfx_default_hit},
    {"VFX_academyplatformHit", 1, vfx_default_hit},
    {"VFX_academyshuttleplatformHit", 1, vfx_default_hit},
    {"VFX_bakuraBridgeXplo", 1, vfx_bakura_bridge_xplo},
    {"VFX_mouseBotXplo", 1, vfx_mouse_bot_xplo},
    {"VFX_battleDroidKill", 1, vfx_battle_droid_kill},
    {"VFX_ds2turretHit", 1, vfx_default_hit},
    {"VFX_ds2turretXplo", 1, vfx_dsturret_xplo},
    {"VFX_dsturretHit", 1, vfx_default_hit},
    {"VFX_dsturretXplo", 1, vfx_dsturret_xplo},
    {"VFX_sdioncannonHit", 1, vfx_default_hit},
    {"VFX_sdioncannonXplo", 2, vfx_sd_ioncannon_xplo},
    {"VFX_sandCrawlerXplo", 1, vfx_sand_crawler_xplo},
    {"VFX_dagobahSpiderHit", 1, vfx_dagobah_spider_hit},
    {"VFX_characterHit", 1, vfx_character_hit},
    {"VFX_capitalshipXplo", 1, vfx_capitalship_xplo},
    {"VFX_sdbombtargetXplo", 1, vfx_capitalship_xplo},
    {"VFX_craftXplo", 1, vfx_craft_xplo},
    {"VFX_spacedebrisXplo", 1, vfx_craft_xplo},
    {"VFX_objsimpleXplo", 1, vfx_craft_xplo},
    {"VFX_tripodcarryXplo", 1, vfx_imptripod_xplo},
    {"VFX_imptripodXplo", 1, vfx_imptripod_xplo},
    {"VFX_rebeltripodXplo", 1, vfx_imptripod_xplo},
    {"VFX_spacedebrisHit", 1, vfx_default_hit},
    {"VFX_droidHit", 1, vfx_default_hit},
    {"VFX_doorHit", 1, vfx_default_hit},
    {"VFX_liftplatformHit", 1, vfx_default_hit},
    {"VFX_worldHit", 1, vfx_world_hit},
    {"VFX_treeHit", 1, vfx_default_hit},
    {"VFX_craftdebrisFire", 1, vfx_craftdebris_fire},
    {"VFX_tieFireTrail", 1, vfx_tie_fire_trail},
    {"VFX_tieSmokeTrail", 1, vfx_tie_smoke_trail},
    {"VFX_debrisHitGroundLightSmall", 1, vfx_debris_hit_ground_light_small},
    {"VFX_probedroidKill", 1, vfx_probedroid_kill},
    {"VFX_probedroidWaterSplash", 1, vfx_probedroid_water_splash},
    {"VFX_blokeHit", 1, vfx_bloke_hit},
    {"VFX_wpnMslSmkTrail", 1, vfx_wpn_msl_smk_trail},
    {"VFX_wpnPlyMslSmkTrail", 1, vfx_wpn_ply_msl_smk_trail},
    {"VFX_wpnPlyClusSmkTrail", 1, vfx_wpn_ply_clus_smk_trail},
    {"VFX_conTrailBlue", 1, vfx_con_trail_blue},
    {"VFX_conTrailRed", 1, vfx_con_trail_red},
    {"VFX_conTrailWhite", 1, vfx_con_trail_white},
    {"VFX_conTrailGreen", 1, vfx_con_trail_green},
    {"VFX_CSRTSparkExplosionEventHandler", 1, vfx_csrt_spark_explosion_event_handler},
    {"VFX_SparksPlanetaryFlightHit", 1, vfx_sparks_planetary_flight_hit},
    {"VFX_SparksIndoorPortalSmokeExplosion", 1, vfx_sparks_indoor_portal_smoke_explosion},
    {"VFX_academysearchlightHit", 1, vfx_default_hit},
    {"VFX_academysearchlightXplo", 1, vfx_academysearchlight_xplo},
    {"VFX_calamaricruiserXplo", 1, vfx_calamaricruiser_xplo},
    {"VFX_cloudcarXplo", 1, vfx_cloudcar_xplo},
    {"VFX_doorXplo", 1, vfx_door_xplo},
    {"VFX_liftplatformXplo", 1, vfx_liftplatform_xplo},
    {"VFX_liftplatformXplo", 1, vfx_liftplatform_xplo},
    {"VFX_rollingLogHit", 1, vfx_default_hit},
    {"VFX_rollingLogXplo", 1, vfx_rolling_log_xplo},
    {"VFX_catapultHit", 1, vfx_default_hit},
    {"VFX_catapultXplo", 1, vfx_catapult_xplo},
    {"VFX_smashingLogHit", 1, vfx_default_hit},
    {"VFX_smashingLogXplo", 1, vfx_smashing_log_xplo},
    {"VFX_imperialDroneHit", 1, vfx_default_hit},
    {"VFX_imperialDroneXplo", 1, vfx_imperial_drone_xplo},
    {"VFX_imperialsubmarineHit", 1, vfx_default_hit},
    {"VFX_imperialsubmarineXplo", 1, vfx_imperialsubmarine_xplo},
    {"VFX_landspeederXplo", 1, vfx_landspeeder_xplo},
    {"VFX_mawshieldgenXplo", 1, vfx_mawshieldgen_xplo},
    {"VFX_skiffrailgunnerXplo", 1, vfx_skiffrailgunner_xplo},
    {"VFX_speederbikeSaberHit", 1, vfx_speederbike_saber_hit},
    {"VFX_techupgradeHit", 1, vfx_default_hit},
    {"VFX_techupgradeXplo", 1, vfx_techupgrade_xplo},
    {"VFX_hothioncannonHit", 1, vfx_default_hit},
    {"VFX_hothioncannonXplo", 1, vfx_hothioncannon_xplo},
    {"VFX_radarscreenHit", 1, vfx_default_hit},
    {"VFX_dsdeflectorHit", 1, vfx_default_hit},
    {"VFX_dsexhaustHit", 1, vfx_default_hit},
    {"VFX_dsexhaustXplo", 1, vfx_dsexhaust_xplo},
    {"VFX_mawbaseHit", 1, vfx_default_hit},
    {"VFX_mawtrainHit", 1, vfx_default_hit},
    {"VFX_mawtrainXplo", 1, vfx_mawtrain_xplo},
    {"VFX_mawgunsphereHit", 1, vfx_default_hit},
    {"VFX_academyradiotowerHit", 1, vfx_default_hit},
    {"VFX_academyradiotowerXplo", 1, vfx_academyradiotower_xplo},
    {"VFX_bespinbaloonHit", 1, vfx_default_hit},
    {"VFX_bespinbaloonXplo", 1, vfx_bespinbaloon_xplo},
    {"VFX_bespinballoonengineHit", 1, vfx_default_hit},
    {"VFX_bespinballoonengineXplo", 1, vfx_bespinballoonengine_xplo},
    {"VFX_bespingasplatformHit", 1, vfx_default_hit},
    {"VFX_bespinpowergeneratorHit", 1, vfx_default_hit},
    {"VFX_bespinpowergeneratorXplo", 1, vfx_bespinpowergenerator_xplo},
    {"VFX_ds2coreHit", 1, vfx_default_hit},
};

FxEventNameList fx_event_name_list = {sizeof(fx_event_names) / sizeof(fx_event_names[0]), fx_event_names};
