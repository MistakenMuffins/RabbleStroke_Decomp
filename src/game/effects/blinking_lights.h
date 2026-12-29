#ifndef BLINKING_LIGHTS_H
#define BLINKING_LIGHTS_H

// The blinking lights on ships and buildings. All lights of a group ("blg") blink together. Some also have a beam.

#include "models/model.h"
#include "shading/texture_priority.h"
#include "math/vector.h"

enum { BLINKING_LIGHT_COLOR_COUNT = 5 };

struct BlinkingLightKind {
    int color;
    float size;
    float offset; // so far towards the camera, so that it is not inside of the model
    float fade_in_time; // these four are the parts of the time between two flashes
    float on_time;
    float fade_out_time;
    float off_time;
    float phase; // so much earlier than others
    float brightness;
    float direction_cosine; // it is only seen from in front, inside of this angle; -1: from everywhere
    float beam_length; // 0: it has no beam
    float beam_widening;
    const char *unk_30; // UNUSED: an offset or an address
};

struct BlinkingLightGroup {
    BlinkingLightKind *kind;
    unsigned int light_count;
    const char *locator_names[1]; // the nodes of the model where the lights are; as many as there are lights
};

struct BlinkingLightGroups {
    const char *model_name;
    const char *level_name; // only in levels whose name begins like this, such as "lvl_L_06_Hoth"; 0: in all of them
    unsigned int count;
    BlinkingLightGroup *groups[1]; // as many as there are
};

// Where the lights of a group are on one model.
struct BlinkingLightPlaces {
    int *bones; // for each light: 0: none, -1: the light is not there
    Matrix34 **matrices; // from the bone, or from the model without one; can be 0
};

struct BlinkingLightModel {
    BlinkingLightGroups *groups;
    BlinkingLightPlaces places[1]; // as many as there are groups
};

// A group of a model that is drawn in this frame.
struct BlinkingLight {
    Matrix34 matrix; // of the model
    Matrix34 *bones;
    BlinkingLightModel *model;
    unsigned char group;
    unsigned char alpha;
};

struct BlinkingLightBeam {
    Matrix34 matrix;
    Matrix34 *bones;
    BlinkingLightModel *model;
    float length;
    float width;
    float widening;
    unsigned char group;
    unsigned char brightness;
    unsigned char unk_46[0x4c - 0x46];
};

// The file with the lights of all models. It has offsets, which RS_blinkingLightsFixOffsets turns into addresses.
struct BlinkingLightFile {
    unsigned int count;
    BlinkingLightGroups *models[0]; // as many as there are
};

// How long the beams of a model instance are now; only for models that have some. They are in a list.
struct BlinkingLightLengths {
    BlinkingLightLengths *next;
    BlinkingLightLengths *previous; // or 0
    ModelInstance *instance;
    unsigned int count;
    float lengths[1]; // for each group of lights: 0: they are off, 1: normal
};

extern "C" {

extern unsigned int blinking_light_counts[BLINKING_LIGHT_COLOR_COUNT]; // how many there are of each color in this frame
extern BlinkingLight *blinking_lights[BLINKING_LIGHT_COLOR_COUNT];
extern LoadedTexture blinking_light_textures[BLINKING_LIGHT_COLOR_COUNT];
extern const char *const blinking_light_texture_names[BLINKING_LIGHT_COLOR_COUNT]; // the names of their files
extern BlinkingLightFile *blinking_light_file;
extern unsigned int blinking_light_beam_count; // how many beams there are
extern BlinkingLightBeam *blinking_light_beams;
extern unsigned int max_blinking_light_beams; // how many there may be
extern BlinkingLightLengths *blinking_light_lengths; // the first one of the list
extern int blinking_light_extension; // the place of the blinking lights in the extensions of a model
extern float blinking_light_seconds; // the time of the blinking lights, in seconds
extern LoadedTexture blinking_light_beam_texture; // of the beams
extern Color blinking_light_beam_color; // the material color of the beams

void RS_blinkingLightsSetupDraw(); // sets up drawing the lights
void RS_blinkingLightsSetupBeamDraw(); // and the beams
void RS_blinkingLightsDraw();
void RS_blinkingLightsLoad(); // loads their files when the game starts
void RS_blinkingLightsFixOffsets(); // makes addresses out of the offsets in their file
void RS_blinkingLightsInit(); // makes room for the lights of a frame
void RS_blinkingLightsFree(); // gives it back
void RS_blinkingLightsUpdate(float seconds); // lets the time go on
void RS_blinkingLightsAddMiniInstance(MiniInstance *instance, Matrix34 matrix); // adds the lights of one model
int RS_blinkingLightsSetBeamLength(unsigned int model_instance, unsigned int group, float length); // sets the length of a group's beams, 1 is normal; returns whether it could

// These are the functions of the model extension, see ModelExtension.
bool RS_blinkingLightsAddBeams(void *model_data, void *instance_data, ModelInstance *instance, Matrix34 matrix, int unk_r7, void *unk_r8); // adds beams
void RS_blinkingLightsAddLights(void *model_data, void *instance_data, ModelInstance *instance, Matrix34 matrix, int unk_r7, void *unk_r8); // adds lights
void *RS_blinkingLightsCreateModelData(Model *model);
void RS_blinkingLightsFreeModelData(void *model_data);
void *RS_blinkingLightsCreateInstanceData(void *model_data, ModelInstance *instance);
void RS_blinkingLightsFreeInstanceData(void *model_data, void *instance_data, ModelInstance *instance);
void RS_screenFlashRequest(int view, float strength); // the light shines into this view: makes the glare at least 0.7 times this strong

}

#endif
