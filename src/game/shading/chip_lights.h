#ifndef CHIP_LIGHTS_H
#define CHIP_LIGHTS_H

// The eight lights of the graphics chip, one bit for each (shading/).

#include "graphics_library.h"
#include "shading/tev.h"

enum { CHIP_LIGHT_COUNT = 8 };

extern "C" {

extern unsigned char first_reserved_light; // those with a lower number are not given away by RS_chipLightReserve
extern unsigned char reserved_chip_lights; // which ones are in use
extern int used_light_mask; // a bit for each light of the graphics chip that falls on what is drawn now
extern int used_point_light_mask; // the point lights among them
extern int main_light_number; // the number of the light with FRAME_LIGHT_MAIN among them

void RS_chipLightsSetFirstReserved(unsigned char first);
int RS_chipLightReserve(const char *name);
void RS_chipLightRelease(int light);
void RS_shadingUpdateChanCtrl();

// How the lights go into the graphics chip's two color channels, for RS_shadingSetChanCtrl. The haze of the air takes the color of the first one for itself.
enum {
    CHANNELS_NONE = -1, // not set up by RS_shadingSetChanCtrl
    CHANNELS_WITHOUT_LIGHTS = 0, // no light
    CHANNELS_ONE = 1, // all lights in one color
    CHANNELS_LIGHTS_AND_POINTS = 2, // the first color without the point lights, the second one with nothing but them
    CHANNELS_LIGHTS_IN_ALPHA = 3, // the point lights in the first color and the others in its alpha, which is one channel for the chip
    CHANNELS_HAZE_LIGHTS_AND_POINTS = 4, // the haze, the others in the alpha of the second channel, the point lights in its color
    CHANNELS_HAZE_AND_ONE = 5 // the haze, all lights in the second color
};

// What one color channel of the graphics chip was given last.
struct ColorChannel {
    unsigned char is_enabled;
    int ambient_source; // -1: not known
    int material_source;
    int light_mask;
    int channel; // CHANNEL_COLOR_0, CHANNEL_ALPHA_1 and so on
};

enum { COLOR_CHANNEL_COUNT = 2 };

// How the light is set up for everything that is drawn now, by RS_shadingSetChanCtrl.
struct ColorChannels {
    int channel_setup; // CHANNELS_...
    int uses_lights; // whether all lights of used_light_mask are used, else only the point lights
    ColorChannel channels[COLOR_CHANNEL_COUNT];
    unsigned char count; // so many are on
};

extern ColorChannels current_color_channels;

// Lights that are kept for other things than the lights of the frame.
enum { KEPT_LIGHT_COUNT = 1 };
extern int kept_lights[KEPT_LIGHT_COUNT];
extern unsigned char used_kept_lights; // which of them are in use
extern const struct LightObject *chip_light_objects[CHIP_LIGHT_COUNT]; // what each light of the chip was set to last by RS_chipLightSet
extern short chip_light_numbers[CHIP_LIGHT_COUNT]; // FrameLight::chip_number of what each light of the chip was set to, or -1

int fn_800186E0(unsigned int value); // how many bits before the first 1

void RS_keptLightsReserve(); // reserves them
void RS_keptLightsRelease(); // and gives them back
int RS_keptLightObtain(); // one of them that is not in use, or 0
void RS_keptLightRelease(int light); // that one is not in use any more
void RS_keptLightsForgetObjects();
void RS_chipLightSet(int light, const struct LightObject *object, int is_forced); // sets a light of the chip, if it is not set already

}

// The graphics chip has none of the lights of the frame any more.
inline void RS_forgetChipLights()
{
    for (unsigned int i = 0; i < CHIP_LIGHT_COUNT; i++)
        chip_light_numbers[i] = -1;
    fn_7F63749C();
}

#endif
