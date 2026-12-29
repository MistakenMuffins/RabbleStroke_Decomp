#ifndef SCATTERING_H
#define SCATTERING_H

// How the light scattering (light_scattering.h) is drawn. The sky asks RS_scatteringIsOn before it adds the haze.

#include "shading/light_scattering.h"
#include "shading/texture_priority.h"
#include "math/vector.h"

// ScatteringState::flags. The first two say what is drawn now.
enum { SHADING_LSM_SKYDOME = 1, SHADING_LSM_CLOUDS = 2, SCATTERING_ON = 128 };
// These three are enable_space_mode, enable_skydome_only and enable_clouds_only of LightScattering. With one of the last two, only that part of the sky gets the haze (RS_scatteringAddStages).
// With the first one the light always comes straight from above.
enum { SCATTERING_SPACE_MODE = 8, SCATTERING_ONLY_SKYDOME = 16, SCATTERING_ONLY_CLOUDS = 32 };
enum { SCATTERING_LIGHT_COUNT = 3, SCATTERING_TEXTURE_SIZE = 256 };

struct ScatteringState {
    unsigned char flags; // SCATTERING_...
    unsigned char unk_1[3];
    LightScattering *scattering; // of the level, or 0
    LightScattering old_scattering; // what the textures were made with
    float angle_factors[3]; // these two are for the first light
    float distance_factors[3];
    float direction_cosine; // of angle
    float angle; // between the light and straight down
    float light_after_air[3]; // red, green and blue
    float old_angle; // what the textures were made with
    int chip_lights[SCATTERING_LIGHT_COUNT]; // each one is a bit
    int all_lights_mask; // the bits of all three
    int last_lights_mask; // and those of the last two
    unsigned char *pixels; // of all four textures, or 0
    TextureObject textures[4]; // 256 x 1, 256 x 256, and twice 1 x 256: for the sky dome and for the clouds
    Color first_light_color; // of the first light
    Color last_lights_color; // of the other two
    Vec3 direction; // of the light
    Color light_color; // for the lights with FRAME_LIGHT_SCATTERED
};

extern "C" {

extern ScatteringState scattering_state;

int RS_scatteringSetOn(int is_on); // turns the haze on or off. Returns whether it was on

void RS_scatteringSetFlags(int flags); // this is drawn from now on (SHADING_LSM_...); nothing happens if the haze is off
void RS_scatteringClearFlags(int flags); // and no longer
int RS_scatteringGetLightMask();
TextureObject *RS_scatteringGetTextures();
void RS_scatteringEndDraw();
void RS_scatteringSetupLights(); // sets the three lights
struct StageCounters;
void RS_scatteringAddSkyDomeStages(StageCounters *counters); // the haze of the sky dome
void RS_scatteringInit(LightScattering *scattering); // uses these settings from now on
void RS_scatteringFree(); // frees everything
void RS_scatteringBeginDraw(); // before something with the haze is drawn: sets the lights, and no fog
void fn_7F3C2928(); // does nothing
void RS_scatteringCreateTextures(); // makes the textures and reserves the lights
void RS_scatteringFillTextures(ScatteringState *state); // fills the textures of the haze; sets light_after_air

}

#endif
