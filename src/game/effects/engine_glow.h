#ifndef ENGINE_GLOW_H
#define ENGINE_GLOW_H

// The glows of the engines of ships.

#include "effects/light_glow.h"
#include "objects/object.h"
#include "shading/texture_priority.h"
#include "math/vector.h"

struct EngineGlow {
    float size;
    float stretch; // how much wider than high it is
    float flicker; // up to so much of the size is added at random
    float forward; // how far it is from the place of its node
    int texture; // in engine_glow_textures
    unsigned char alpha;
};

// The same glow at some nodes of a ship's model.
struct EngineGlowGroup {
    unsigned char node_count;
    const int *nodes;
    EngineGlow glow;
    const LightGlowType *light; // or 0 if it has none
};

struct EngineGlows {
    unsigned char group_count;
    const EngineGlowGroup *groups;
};

enum { ENGINE_GLOW_TEXTURE_COUNT = 6, ENGINE_FLICKER_COUNT = 32, FLAME_FLICKER_COUNT = 64 };

extern "C" {

extern LoadedTexture engine_glow_textures[ENGINE_GLOW_TEXTURE_COUNT]; // their textures
extern float engine_glow_flicker[ENGINE_FLICKER_COUNT]; // random numbers from 0 to 1 for the flicker; RS_engineGlowUpdateFlicker makes new ones
extern float engine_flame_flicker[FLAME_FLICKER_COUNT]; // the same for flames, from RS_engineFlameUpdateFlicker
extern unsigned int next_flame_flicker; // which of these a flame takes next
extern Color engine_flame_color; // of the material for flames; every vertex has its own color

void RS_engineGlowSetupDraw(Matrix34 view_matrix, const EngineGlow *glow); // prepares the graphics chip for drawing such glows
void RS_engineGlowDraw(const EngineGlow *glow, const Transform *place, int view); // draws one
void RS_engineFlameSetupDraw(); // prepares the graphics chip for drawing flames
// Draws one. aspect: how high its ring is, where 1 is a circle.
void RS_engineFlameDraw(Matrix34 matrix, float width, float length, float radius, float flicker, unsigned int sides, const Color colors[4], float alpha, float aspect);
void RS_engineGlowUpdateFlicker(float seconds); // makes new numbers for the flicker of the glows
void RS_engineFlameUpdateFlicker(float seconds); // and of the flames

}

#endif
