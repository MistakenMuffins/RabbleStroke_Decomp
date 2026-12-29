#ifndef GROUND_COVER_H
#define GROUND_COVER_H

// The grass and the small stones on the ground of a level: both are drawn as flat planes, one above the other, with the shape of the ground.

#include "landscape/landscape.h"
#include "levels/level.h"
#include "shading/light_set.h"
#include "objects/object_table.h"

enum GroundCoverKind {
    GROUND_COVER_GRASS = 0,
    GROUND_COVER_PEBBLES = 1,
    GROUND_COVER_KIND_COUNT = 2
};

enum GroundCoverPass {
    GROUND_COVER_COLOR_PASS = 0, // where nothing is written to the z buffer before
    GROUND_COVER_Z_PASS = 1, // GrassSettings::z_pre_pass
    GROUND_COVER_COLOR_AFTER_Z_PASS = 2
};

enum {
    NOISE_SIZE = 128, // the texture with the blades has this many pixels from side to side
    TINT_COUNT = 64,
    MASK_CORNER_COUNT = 9, // corners of a cell from side to side
    MAX_GROUND_COVER_CELLS = 512
};

// A cell of the ground that has some on it.
struct GroundCoverCell {
    int column;
    int row;
    float distance; // the square of how far it is from the camera, in cells
    const LandscapeCellDraw *draw;
    const float (*texture_matrix)[4]; // these two: of the material that the pebbles lie on; 0 for the grass
    TextureObject *texture;
    int material;
    int weight; // LANDSCAPE_WEIGHT_...
    TextureObject *mask_texture; // these two: 0 if no other material is mixed in
    unsigned int mask_command; // for the graphics chip: where the pixels of the mask are
};

struct GroundCover {
    unsigned char *noise;
    TextureObject noise_texture;
    Color *tints; // of the blades: TINT_COUNT of them
    Vec2 *mask_corners[2]; // where the 9 * 9 corners of a cell are in a mask, one for each of its sizes
    Color light_color; // all lights of the level together. Its alpha: how well one sees the grass from the height of the camera; nothing is drawn if it is 0
    int weight; // these five: what the graphics chip is set up for
    int is_inverted;
    int stage;
    TextureObject *mask_texture;
    float x_bend; // these two: how far the wind is, in radians
    float z_bend;
    GroundCoverCell *cells;
    unsigned short *order; // the numbers of the cells, sorted by distance
    TextureObject *height_texture;
    TextureObject *texture;
    GrassSettings *settings[GROUND_COVER_KIND_COUNT]; // of the level that is played; 0 if there is none
    Color ambient_color;

    GroundCover() { RS_memClear(this, sizeof(*this)); }
};

// How much brighter the last stage makes the color: for its shift.
inline int RS_getLightScale()
{
    if (current_light_set->flags & LIGHT_SET_SCALE_2)
        return 1;
    if (current_light_set->flags & LIGHT_SET_OVERBRIGHT)
        return 2;
    return 0;
}

extern "C" {

extern GroundCover level_ground_cover;
extern float ground_cover_mask_sizes[2]; // how many pixels the masks for two and for three materials have from side to side

void RS_groundCoverPrepareCell(GroundCoverCell *cell, int kind); // works out what is needed to draw a cell
// Sets the graphics chip up for a cell. Only what is different from the last one is sent.
void RS_groundCoverSetupCell(GroundCover *cover, int kind, int pass, int weight, TextureObject *mask_texture, unsigned int mask_command, const float (*texture_matrix)[4],
    TextureObject *texture, int material);
void RS_groundCoverDrawCell(const GroundCoverCell *cell, unsigned int planes, const Vec3 *step, int kind, int pass, const Color *ambient_color); // draws a cell
void RS_groundCoverInitKind(GroundCover *cover, int kind); // gets it ready for a level
void RS_grassMakeTexture(GroundCover *cover, int density_threshold); // makes the pixels of the noise
void RS_groundCoverFreeKind(GroundCover *cover, int kind); // frees its memory
void RS_groundCoverUpdateLightColor(GroundCover *cover, int kind); // works out light_color
void RS_groundCoverSetupLight(GroundCover *cover, int kind, int pass); // sets up the light
void RS_groundCoverSetupFadeLight(GroundCover *cover, int kind); // sets up the light that makes it fade far away
void RS_groundCoverSetVertexFormats(GroundCover *cover, int kind); // sets up the kinds of numbers in the vertices
void RS_groundCoverSetVertexParts(GroundCover *cover, int kind, int pass); // and what each of them has
void RS_groundCoverForgetSetup(GroundCover *cover); // forgets what the graphics chip is set up for
extern const unsigned char grass_blade_heights[4][4]; // how high a blade is at each of the 4 * 4 pixels around it, in 128ths
extern const Vec2 grass_plane_offsets[10]; // where the texture of each plane of the grass starts, with GrassSettings::use_rnd_offset
extern Color ground_cover_fade_ambient; // these three: of the light that makes it fade far away: what is left without it,
extern Color ground_cover_fade_material; // of the ground, its alpha is GrassSettings::blend_alpha,
extern Color ground_cover_fade_light; // and of the light itself
void RS_groundCoverSetupPass(GroundCover *cover, int kind, int pass); // sets up what is the same for all cells: textures, the first stages and how the pixels are written
void RS_groundCoverLoadMatrices(GroundCover *cover, int kind, Vec3 *step, int first_matrix); // loads the matrices for the planes; step: from one to the next

}

#endif
