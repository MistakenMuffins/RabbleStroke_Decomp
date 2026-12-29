#ifndef MARKS_H
#define MARKS_H

// Marks that explosions, feet and so on leave behind. Their textures are called exploMark, atatMark and so on.

#include "landscape/landscape.h"
#include "shading/tev.h"
#include "graphics/view.h"

// In Mark::flags.
enum { MARK_FADES_OUT = 1, MARK_FADES_IN = 2 };

enum { MARK_KIND_COUNT = 6 };

struct MarkOnLandscape {
    Vec3 position;
    float middle_height; // of the area
    float half_height; // from there to its highest and lowest place
    LandscapeArea area;
};

struct Mark {
    Mark *next;
    float time_left; // in seconds; it fades in the last one
    float duration;
    float age; // only counted with MARK_FADES_IN
    unsigned char flags;
    signed char normal[3]; // 64 is a length of 1
    Color color; // if it has no list of colors
    union {
        Vec3 corners[4];
        MarkOnLandscape ground; // for a kind that lies on the landscape (mark_is_on_landscape)
    };
    const Color *colors; // the colors that it goes through, or 0
    unsigned char color_count;
    unsigned char visible_views; // one bit for each view
    unsigned char unk_4e[2];
    float width;
    float height;
};

struct Marks {
    Mark *free;
    Mark *first[MARK_KIND_COUNT]; // for each kind
    Mark *last[MARK_KIND_COUNT];
    TextureObject textures[MARK_KIND_COUNT];
    Material material_1; // for kind 1
    Material material_4;
    Material material_3;
    Material material_5;
    Material material_0;
    Material material_2;
    int count;
    Mark marks[1]; // as many as were asked for
};

extern "C" {

extern Marks *level_marks;
extern unsigned char mark_is_on_landscape[MARK_KIND_COUNT]; // for each kind of mark, whether it lies on the landscape
extern const float mark_squared_view_distances[MARK_KIND_COUNT]; // for each kind of mark, how far away it can be seen (squared)

void RS_viewportSetDepthOffset(Viewport *viewport, float offset); // draws nearer to the camera, so that a mark is in front of what it is on
void RS_gfxSetDepth(int function, int writes_depth); // GXSetZMode, if it changes
void RS_colorLerpList(Color *result, const Color *colors, unsigned int count, float part); // where it is in a list of colors
void RS_constantColorSet(int tev_register, const Color *color); // GXSetTevColor, if it changes
void RS_marksDraw(); // draws all marks for the current view
void RS_marksSetupDraw(ViewCamera *camera); // prepares the graphics chip for that
void RS_markDrawFlat(const Vec3 *corners, signed char normal_x, signed char normal_y, signed char normal_z); // draws a mark
void RS_markDrawOnLandscape(Mark *mark, int *has_matrices); // draws one on the landscape
void RS_groundPictureLoadMatrix(const Vec3 *center, const float size[2]); // lays a picture of this size over the ground around a place
// Makes a mark: at a place, whose y axis is the normal. color can be 0 (white), as can colors.
void RS_markAdd(int kind, unsigned char flags, const Transform *place, float width, float height, float duration,
                 const Color *color, const Color *colors, unsigned char color_count);

extern const char *const mark_texture_names[MARK_KIND_COUNT]; // the names of the textures

void RS_marksRemoveAll(); // takes away all marks
void RS_marksUpdate(float seconds); // lets them grow older
Mark *RS_marksTakeFree(Marks *marks); // a free one, or the oldest

// Draws all marks of a kind.
void RS_marksDrawKind(int kind, Mark *mark, Viewport *viewport, const Vec3 *camera_position, const Vec3 *camera_direction,
                 unsigned char view_bit, int is_on_landscape, int fog);

}

#endif
