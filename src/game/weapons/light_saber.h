#ifndef LIGHT_SABER_H
#define LIGHT_SABER_H

// How a light saber (WPNLightSaber) is drawn: a flat picture that is distorted by noise.

#include "objects/object.h"
#include "shading/texture_priority.h"

enum {
    SABER_COLOR_COUNT = 3,
    SABER_NOISE_COUNT = 3, // one is changed while the graphics chip still draws with another one
    SABER_NOISE_SIDE = 32,
    SABER_HISTORY_COUNT = 20 // the length of WPNLightSaber::history
};

extern "C" {

extern const char *const light_saber_texture_names[SABER_COLOR_COUNT]; // the names of the textures
extern LoadedTexture light_saber_textures[SABER_COLOR_COUNT];
extern unsigned char *light_saber_noise_pixels[SABER_NOISE_COUNT]; // the pixels of the noise, one byte each
extern TextureObject light_saber_noise_textures[SABER_NOISE_COUNT];
extern unsigned char light_saber_noise_number; // which noise is used now
extern float light_saber_wave_phase; // the noise is the product of two sine curves; where they start
extern float light_saber_other_wave_phase;
extern unsigned char light_saber_needs_noise; // whether a light saber is there that needs new noise

void RS_lightSabersInit(); // loads the textures
void RS_lightSabersUpdateNoise(float seconds); // makes new noise

}

#endif
