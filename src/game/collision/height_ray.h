#ifndef HEIGHT_RAY_H
#define HEIGHT_RAY_H

// The search for what a line hits on the ground of a level (landscape.h), or something with a radius that moves along it. It goes through the height map from
// cell to cell, and through a cell from square to square: only where the line is between the lowest and the highest place of a cell. Each square of the ground
// is two triangles.

#include "landscape/landscape.h"
#include "math_asm.h"
#include "models/model.h"

// The sides of a square.
enum { HEIGHT_SIDE_LEFT, HEIGHT_SIDE_TOP, HEIGHT_SIDE_RIGHT, HEIGHT_SIDE_BOTTOM, HEIGHT_NO_SIDE };

// Where a line is on its way through the squares of a grid. t: how far along the line, from 0 to 1.
struct HeightWalk {
    // Only for something with a radius: its line in the size of the world.
    const Vec3 *start;
    const Vec3 *line;
    float length;
    float radius;
    unsigned char is_along_x; // the line goes further along x than along z

    const short *corner; // the height at the first corner of the square, in 256ths of a step
    short column_step; // these two: how far it is from there to the next cell and to the next square on the way, in numbers
    short column_way;
    short next_column; // and how far to the corner in the next column
    int row_step; // the same for the rows
    int row_way;
    int next_row;
    // The heights near the camera are kept in a square that starts again at its other side: these have to be added there.
    short column_step_wrap;
    short next_column_wrap;
    int row_step_wrap;
    int next_row_wrap;
    short wrap_cell_column; // the last cell before that
    short wrap_column; // the last corner
    short wrap_cell_row;
    short wrap_row;

    unsigned char level; // of detail: a square is 1 << this wide
    short column;
    short row;
    short end_column; // the first one that does not belong to the part any more that is kept at this level of detail
    short end_row;
    unsigned short side; // where the line comes in: HEIGHT_SIDE_...

    float x; // where the line starts and how far it goes, in blocks of level 0
    float z;
    float way_x;
    float way_z;
    float y;
    float way_y;
    float step_x; // how much t grows from column to column
    float step_z;
    float step_x_height; // and the height of the line
    float step_z_height;
    // Only for something with a radius: how large it is in blocks, how far it reaches to the side where the line gets to the next side of a square, and how
    // much its height changes the one of the line.
    float radius_x;
    float radius_z;
    float radius_y;
    // The same in blocks of this level, or in its squares for the walk through a block.
    float level_x;
    float level_z;
    float level_way_x;
    float level_way_z;
    float level_step_x;
    float level_step_z;
    float level_step_x_height;
    float level_step_z_height;

    float next_x; // t where the line gets to the next column
    float next_z;
    float t;
    float reach_x; // how much t it takes until something with a radius is all the way through
    float reach_z;
    float last_x; // it ends there
    float last_z;
    float next_x_height; // of the line
    float next_z_height;
    float height;
    float low; // of the line in this square
    float high;
    float level_radius_x;
    float level_radius_z;
};

// What a search needs for a moment, and what it has found.
struct HeightSearch {
    unsigned char goes_right; // the way that the line goes: to higher columns and rows
    unsigned char goes_down;
    short side_x; // where it gets into the next column and the next row then
    short side_z;
    float first; // the part of the line that is in the box around all of the ground, from 0 to 1
    float last;
    Vec3 middle; // of that box
    Vec3 half_size;
    float fraction; // of that part: where the nearest hit is so far. 1: none
    Vec3 normal; // of the ground there
    Vec3 up; // only for something with a radius, which can hit an edge: from there to its middle
    Vec3 position;
    unsigned char kind; // GroundHit::kind
    unsigned char part; // GroundHit::hit_part
};

extern "C" {

extern HeightSearch height_search;

void RS_heightWalkFindSquare(HeightWalk *walk); // finds the square that walk->x and z are in, and its heights
void RS_heightWalkFindBlock(HeightWalk *walk, int goes_right, int goes_down, int has_radius); // goes on in the part with the next level of detail

// Whether a line hits the ground or the water of the landscape, and the same for something with a radius; for the search for hits (RS_collideAddTest).
int RS_sweepHitsLandscape(const Vec3 *start, const Vec3 *direction, float length, float radius, int flags, GroundHit *hit);
void RS_landscapeCollideInit(); // gets ready for the ground of a level, and lets the search for hits know
void RS_landscapeCollideEnd(); // the opposite

// The parts of that search. start and line are in blocks, and the height in steps.
int RS_landscapeClipLine(Vec3 *start, Vec3 *line, float radius, float height_radius); // cuts off what is outside of the box around the ground; 0: nothing is left
int RS_rayHitsGround(const Vec3 *start, const Vec3 *line); // the ground
int RS_rayHitsWater(const Vec3 *start, const Vec3 *line, float radius); // the water, from above. Returns whether anything was hit so far
int RS_sweepHitsGround(const Vec3 *start, const Vec3 *line, float radius, float height_radius, const Vec3 *full_start, const Vec3 *full_line, float length,
    float full_radius); // the ground for something with a radius
int RS_rayHitsGroundBlock(HeightWalk *blocks); // the squares of a block
void RS_sweepHitsGroundBlock(HeightWalk *blocks); // the same for something with a radius
int RS_rayHitsGroundSquare(HeightWalk *squares, HeightWalk *blocks, float t, float height, unsigned short side); // one square; side: where the line leaves it
void RS_sweepHitsGroundRow(HeightWalk *squares, HeightWalk *blocks, float t, float start, float line, short place, short way, short block, int end_block, short step,
    int wrap_block, int wrap, unsigned char count);
// The two triangles of a square, for something with a radius, and the edges of one of them.
int RS_sweepHitsGroundSquare(GroundHit *hit, const Vec3 *start, const Vec3 *direction, float length, float radius, float x, float z, float size, float height,
    float right_height, float below_height, float last_height);
unsigned char RS_sweepHitsTriangleEdges(GroundHit *hit, const Vec3 *start, const Vec3 *direction, float length, float radius, unsigned int edges,
    const Vec3 *points, const Vec3 *normal);
unsigned int RS_triangleGetOutsideEdges(const Vec3 *place, const Vec3 *points, const Vec3 *normal); // a bit for each edge of a triangle that a place on its plane is outside of

// The heights at the four corners of a square, in steps.
void RS_groundSquareGetHeights(const HeightWalk *walk, const short *corner, int column, int row, float *height, float *right_height, float *below_height, float *last_height);
int RS_rayIsUnderSquareSide(float from, float to, float corner, float start, float way, float t, float height);
int RS_rayIsUnderSquareDiagonal(const HeightWalk *squares, const HeightWalk *blocks, float right_height, float below_height, float column, float row);
float RS_rayMeetsTrianglePlane(const HeightWalk *squares, const HeightWalk *blocks, float height, float slope_x, float slope_z, float column, float row);

// Go on to the next column, or the next row. Return 0 if the line ends before that, or if it leaves the block.
int RS_rayNextGroundBlock(HeightWalk *walk, float *next, float *next_height, short *cell, float t_step, float height_step, int end, short way, int step, int wrap_cell,
    int wrap, unsigned short side);
int RS_sweepNextGroundBlock(HeightWalk *walk, float *next, float *next_height, short *cell, float t_step, float height_step, float last, int end, short way, short step,
    int wrap_cell, int wrap, unsigned short side);
int RS_rayNextGroundSquare(HeightWalk *walk, float *next, float *next_height, short *cell, float t_step, float height_step, int end, short way, int step,
    unsigned short side);
int RS_sweepNextGroundSquare(HeightWalk *walk, float *next, float *next_height, short *cell, float t_step, float height_step, float last, int end, short way, short step,
    unsigned short side);

}

inline float RS_getHighest(float height, float right_height, float below_height, float last_height)
{
    float below = below_height >= last_height ? below_height : last_height;
    float above = height >= right_height ? height : right_height;

    return above >= below ? above : below;
}

// The nearest number of a square that is not outside of a block.
inline int RS_clampSquare(short square, short first, int last)
{
    short inside = square >= first ? square : first;

    return inside <= last ? inside : last;
}

// How much the place on a line, from 0 to 1, grows from square to square. way: how many squares the line goes.
inline float RS_getHeightStep(float way)
{
    float size = RS_abs(way);

    return size >= 1e-16f ? 1.0f / size : 1e16f;
}

#endif
