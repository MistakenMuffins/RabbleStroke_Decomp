#ifndef FX_SYSTEMS_H
#define FX_SYSTEMS_H

// What the game calls of every kind of effect: when a level starts and ends, in each frame, and for each view. Kinds that have a header of their own are
// declared there (con_trail.h, blast_waves.h, rain.h, pdl_manager.h, light_glow.h, engine_glow.h, sun_glare.h, impact.h, marks.h and others).

#include "common.h"

extern "C" {

// When a level starts. The numbers are how many there can be; they stand in EffectSettings.
void RS_fxExploStreaksInit(); // the streaks of explosions
void RS_fxMissileSmokeInit(); // the smoke of missiles
void RS_fxDirtInit(); // the pictures for shimmering air
void RS_fxSparksInit(const int *unk_r3); // sparks; it does not use the number
void RS_fxShockwavesInit(const int *count); // shockwaves
void RS_fxShockspheresInit(const int *count); // shock spheres
void RS_fxBreakingGlassInit(); // splinters of glass
void RS_fxWaterRipplesInit(const int *count); // ripples on water
void RS_fxWaterSplashesInit(const int *count); // splashes
void RS_fxWaterInit(); // spray
void RS_fxWaterfallSprayInit(); // the spray of waterfalls
void RS_fxWaterWakeInit(); // the wake of something in the water
void RS_fxCraftDustInit(); // the dust below craft
void RS_fxTwistersInit(); // twisters
void RS_fxEngineGlowsInit(); // the textures of the glows of engines
void RS_fxLightGlowsInit(); // the glows around lamps
void RS_fxFlatShockwavesInit(); // flat shockwaves
void RS_fxLeavesInit(const int *count); // leaves
void RS_fxGroundCoverInit(); // grass and pebbles
void RS_ionSparksLoadTextures(); // lightning
void RS_fxLightEffectsInit(int count); // light effects
void RS_fxMarksInit(int count); // marks
void RS_fxScreenFlashInit(); // the flashes that fill a view
void RS_worldHitsInit(); // what hits on the world leave behind
void RS_pickupLoadSettings(); // the things that characters can pick up

// When a level ends: the same kinds again, nearly in the opposite order.
void RS_fxMarksFree(); // marks
void RS_fxLightEffectsFree(); // light effects
void RS_ionSparksFreeTextures(); // lightning
void RS_fxGroundCoverFree(); // grass and pebbles
void fn_7F58BD4C(); // does nothing
void RS_fxLightGlowsFree(); // the glows around lamps
void RS_fxEngineGlowsFree(); // the textures of the glows of engines
void RS_fxTwistersFree(); // twisters
void RS_fxCraftDustFree(); // the dust below craft
void RS_fxWaterWakeFree(); // the wake of something in the water
void RS_fxWaterfallSprayFree(); // the spray of waterfalls
void RS_fxWaterFree(); // does nothing
void RS_fxWaterSplashesFree(); // splashes
void RS_fxWaterRipplesFree(); // ripples
void RS_fxBreakingGlassFree(); // splinters of glass
void RS_fxShockspheresFree(); // shock spheres
void RS_fxShockwavesFree(); // shockwaves
void RS_fxElectricFree(); // electric discharges
void RS_fxSparksFree(); // sparks
void RS_fxDirtFree(); // shimmering air
void RS_fxMissileSmokeFree(); // the smoke of missiles
void RS_fxExploStreaksFree(); // the streaks of explosions
void RS_fxSmokeFree(); // smoke

// In each frame.
void RS_flatShockwavesUpdate(float seconds); // flat shockwaves
void RS_groundCoverUpdate(float seconds); // the wind in the grass
void RS_placedEffectsUpdate(float seconds); // the effects that objects of the level data have

// For the view that is drawn now.
void RS_ionBeamsDraw(); // ion sparks
void RS_flatShockwavesDraw(); // flat shockwaves
void RS_screenFlashDraw(); // the flash that fills it

}

#endif
