#ifndef WEAPON_FRAME_H
#define WEAPON_FRAME_H

// What the kinds of weapons load for a level, free after it and do in every frame. Those of the lasers are in laser.h, those of the light sabers in
// light_saber.h and those of the bombs in bomb.h.

extern "C" {

void RS_weaponSystemInit(); // loads what the weapons need, for a level
void RS_weaponSystemFree(); // frees it
void RS_weaponSystemUpdate(float seconds); // updates all shots and the like for one frame

void RS_lasersInit(unsigned char view_count); // the lasers
void RS_lasersFree();

// These six do nothing.
void fn_7F313054();
void RS_protonTorpedoesInit();
void RS_concussionMissilesInit();
void RS_protonTorpedoesFree();
void RS_concussionMissilesFree();
void RS_timedShotsFree(); // the sonic mines

void RS_lightSabersFree(); // frees the textures and the noise of the light sabers
void RS_rocketsResetCount(); // sets ai_rocket_count to 0

void RS_stunShotsInit(); // the shots of the stun guns
void RS_stunShotsFree();
void RS_stunTrailsUpdate(float seconds);

void RS_timedShotsInit(); // the sonic mines
void RS_timedShotsUpdate(float seconds);

}

#endif
