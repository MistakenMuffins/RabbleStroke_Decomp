#ifndef ION_SPARKS_H
#define ION_SPARKS_H

// The lightning on objects that an ion weapon has hit, and the beams of shields, which use the same textures.

#include "objects/object.h"
#include "shading/texture_priority.h"
#include "shading/tev.h"

enum {
    ION_LAYERS = 5, // the texture lies over itself so many times, turned in other ways
    ION_KIND_COUNT = 4,
    ION_KIND_NO_SCALE = 4, // has the texture and the color of kind 0
    ION_BEAM_COUNT = 256
};

struct IonTexture {
    LoadedTexture texture;
    int is_loaded;
};

struct IonBeam {
    Vec3 start;
    Vec3 end;
    float width;
};

extern "C" {

extern const char *ion_texture_names[ION_KIND_COUNT]; // the names of the textures
extern Matrix34 ion_hull_texture_matrix; // how the texture lies on a hull. RS_ionSparksSetupDraw changes two of its numbers
extern Color ion_colors[ION_KIND_COUNT];
extern Matrix34 ion_beam_texture_matrix; // the same for the beams
extern IonTexture ion_textures[ION_KIND_COUNT];
extern IonBeam ion_beam_list[ION_BEAM_COUNT]; // of this frame
extern unsigned int ion_beam_count; // how many of them there are
extern Color ion_beam_color; // of the beams

// Sets up the graphics chip for the lightning. angles: of the layers, in degrees; the two scales are for the texture.
void RS_ionSparksSetupDraw(const Vec3 *angles, float scale_s, float scale_t, int kind);
void RS_ionBeamAdd(const Vec3 *start, const Vec3 *end, float width); // draws a beam in this frame
void RS_ionBeamsClear(); // forgets the beams of this frame

}

#endif
