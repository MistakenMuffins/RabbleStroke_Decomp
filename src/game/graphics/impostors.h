#ifndef IMPOSTORS_H
#define IMPOSTORS_H

// Impostors: small models are drawn as a picture of them that faces the camera (ModelExtra in model.h).

#include "shading/light_set.h"
#include "models/model.h"
#include "portals/portals.h"
#include "shading/texture_priority.h"

// The flags for RS_animDraw and RS_miniInstanceDraw when a model is drawn into a picture of its own. The lowest one leaves the lights as they are set up: it doesn't
// choose those that reach the model.
enum { IMPOSTOR_MODEL_FLAGS = 1 | INSTANCE_FLAG_IN_VIEW | INSTANCE_FLAG_AT_ONCE };

enum {
    IMPOSTOR_LEVEL_COUNT = 5, // how many sizes the pictures have
    IMPOSTOR_LARGEST_SIZE = 64, // the size of level 0 in pixels; each one after it is half as large
    MAX_IMPOSTOR_TEXTURES = 2048,
    IMPOSTOR_TIMEOUT = 4, // a texture that was given back is only used again after so many frames
    IMPOSTOR_LEAST_PIXELS = 4 // a model that doesn't cover more of them isn't drawn at all
};

// All textures for impostors.
struct ImpostorPool {
    unsigned int used_bits[MAX_IMPOSTOR_TEXTURES / 32]; // one bit for each texture that is taken
    unsigned char timeouts[MAX_IMPOSTOR_TEXTURES]; // not 0: it was given back, and so many frames have gone by since then
    unsigned short used_count;
    unsigned short count;
    unsigned short level_used_counts[IMPOSTOR_LEVEL_COUNT];
    unsigned short level_counts[IMPOSTOR_LEVEL_COUNT];
    unsigned short level_starts[IMPOSTOR_LEVEL_COUNT]; // the number of the first texture of each size
    unsigned char *pixels;
    TextureObject *textures;
};

// A picture that waits to be drawn, until RS_impostorsDraw draws all of them.
struct ImpostorRecord {
    ModelExtraView *view;
    Sphere sphere;
    unsigned int lights; // the numbers of those that are on, see RS_lightListPack
    unsigned char glow; // GlowPass::target_mode when it was added
    unsigned char unk_19;
    unsigned char alpha; // how well it is seen
};

// The commands of RS_impostorsRunCommand.
enum {
    IMPOSTORS_BEGIN = 0, // pictures may be added from now on
    IMPOSTORS_FLUSH = 1, // draws those that wait
    IMPOSTORS_END = 2, // the same, and none may be added any more
    IMPOSTORS_BEGIN_FLAT = 3, // until the next one only pictures that are there already are used, and drawn without lights
    IMPOSTORS_END_FLAT = 4
};

extern "C" {

extern Material impostor_material; // the pictures are drawn with it
extern TextureObject impostor_texture; // its texture, which only stands for that of each picture
// How many pixels a sphere covers, and how wide and high it is. If its center is not at least radius in front of the camera, both are 32767 and the result is
// very large. pixels: ViewCamera::pixels_side and pixels_up.
float fn_8003F178(short *size, const Vec3 *center, Matrix34 view_matrix, const float *pixels, float radius);
void fn_8003F244(const Vec3 *direction, const Vec3 *center, float radius); // sends a square that is turned to a direction

extern Viewport *impostor_viewport; // the pictures are drawn in it
extern int is_adding_impostors; // whether pictures may be added
extern int lbl_800A0D54; // these three are only cleared, never read
extern int lbl_800A0D64;
extern int lbl_800A0D68;
extern float impostor_screen_pixels; // how many pixels the whole screen has with the black lines at its borders, times ViewCamera::aspect_scale
extern int are_impostors_flat; // since IMPOSTORS_BEGIN_FLAT
extern int impostor_record_count; // how many pictures wait
extern unsigned int max_impostor_records; // and how many there is room for
extern ImpostorRecord *impostor_records; // those pictures
extern ImpostorPool *impostor_pool;
extern ImpostorRecord *impostor_record_memory; // the memory for impostor_records
extern unsigned char next_impostor_number; // ModelExtra::number of the next one
extern unsigned char impostor_change_bits[2]; // for each view the number of the bit in AnimState::changes

extern int are_side_picture_lights_set; // whether the light is changed by RS_sidePicturesSetLights now
extern LightColor saved_ambient_color; // these two: what RS_sidePicturesRestoreLights puts back
extern Vec3 saved_light_directions[2]; // LightSet::direction and LightSet::view_direction

void RS_impostorsInit(); // starts all of this
void RS_impostorsDraw(); // draws the pictures that wait
// Makes the picture for a view again.
void RS_impostorUpdatePicture(ModelExtraView *view, ModelExtra *extra, ModelShade *shade, Matrix34 matrix, float radius, AnimState *animation, float unlit_part,
    float distance, const Vec3 *center, const Vec3 *direction, const Vec3 *eye, const Vec3 *axes, const Vec3 *up, unsigned char alpha);
void RS_impostorsSetRecords(ImpostorRecord *records, unsigned int max_count); // sets the memory for the pictures that wait
int RS_impostorChooseLevel(int width, int height); // the level for a picture of this size, 0 to 4; below 0: larger than 64 pixels, or not above 0
ModelExtra *RS_impostorInit(ModelExtra *extra); // clears one; 0: makes it
int RS_preImpostorPoolObtainTexture(ModelExtraView *view, int level); // takes a texture for it. Returns 0 if all are used
int RS_preImpostorPoolHasTexture(int level); // whether there are textures left of this size

// Lights a model with one or two lights of its own, until RS_sidePicturesRestoreLights. Used for pictures of models.
void RS_sidePicturesSetLights(MaterialList *materials, Matrix34 view_matrix, const LightColor *ambient_color, unsigned int light_count, const Color *colors,
    const Vec3 *directions);
void RS_sidePicturesRestoreLights();

}

#endif
