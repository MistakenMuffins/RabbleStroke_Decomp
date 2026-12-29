#ifndef FIGURE_PICTURES_H
#define FIGURE_PICTURES_H

// The flat pictures that stand for small figures (OBJbloke), the members of flocks and characters when they are far away. Everything that wants one adds it
// to a list each frame, and RS_figurePicturesDraw draws them all.

#include "common.h"
#include "math_asm.h"
#include "graphics/side_pictures.h"
#include "shading/tev.h"
#include "shading/texture_priority.h"
#include "math/vector.h"

enum {
    FIGURE_TEXTURE_COUNT = 18, // two for each kind of figure: it moves, it shoots; both are the same for a womp rat
    FIGURE_TEXTURE_WOMPRAT = 14, // the first of its two
    FIGURE_TEXTURE_CHARACTERS = 16, // from here on: the lists of the characters' pictures, which have textures of their own
    MAX_FIGURE_PICTURES = 450
};

enum { FIGURE_HAS_SHADOW = 0x80 }; // in FigurePicture::kind

// One picture of this frame.
struct FigurePicture {
    Vec3 position; // of its feet
    signed char direction[3]; // which way the figure looks, times 64
    unsigned char character; // 0: a small figure; else 1 + the list in character_picture_lists: above CHARACTER_PICTURE_COUNT a dead one
    float width; // of the picture, as a part of the texture
    float frame; // of the animation; -1 for a character: its textures are not set
    unsigned short room; // that it is in, or 0xffff
    unsigned char column; // the first picture of the animation; for a character: which SidePictures of its list
    unsigned char alpha;
    unsigned char kind; // which kind of figure it is, plus FIGURE_HAS_SHADOW
    unsigned char target_kind; // what it is for the target computer; 0: not shown there
};

// The measures of a picture and its place in the texture. RS_figurePicturesDraw keeps them in the locked cache.
struct FigurePictureShape {
    float half_x; // from the middle to an edge along the camera's side axis: the x of that; half_z is its z
    float height;
    float half_z;
    float s; // the left edge in the texture; for characters: from which of the 8 sides it is seen
    float t; // the upper edge
};

#define FIGURE_PICTURE_SHAPES ((FigurePictureShape *)0xe0000000) // the locked cache

extern "C" {

extern LoadedTexture *figure_textures[FIGURE_TEXTURE_COUNT]; // 0: the level has none for this kind
extern unsigned short *figure_picture_lists[FIGURE_TEXTURE_COUNT]; // for each texture: the numbers of the pictures that use it, in figure_pictures
extern unsigned short figure_texture_picture_counts[FIGURE_TEXTURE_COUNT]; // how many those are
extern unsigned short figure_texture_shadow_counts[FIGURE_TEXTURE_COUNT]; // how many of them have a shadow
extern unsigned short max_figure_pictures; // MAX_FIGURE_PICTURES
extern FigurePicture *figure_pictures;
extern unsigned short figure_picture_count; // how many pictures there are in this frame
extern Material bloke_picture_material; // for small figures
extern Material character_picture_material; // for characters
extern Material figure_shadow_material; // for the shadows
extern Vec3 figure_picture_normal; // every picture gets this normal for its light, whichever way it is turned; it points to the camera and a little upwards

}

#endif
