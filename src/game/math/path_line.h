#ifndef PATH_LINE_H
#define PATH_LINE_H

#include "math/vector.h"

struct L3Dline;

// Where something is on a line (an L3Dline), which way the line goes there and how far the object leans into the turn.
struct LinePlace {
    int point_count; // these two are copied from the L3Dline
    float *distances;
    const Vec3 *points; // the curve goes from the second one to the last but one
    const float *curves; // 15 numbers for each part of the line: from them RS_linePlaceGetPartTime works out where a distance is between two points
    int part; // the part of the line that it is on
    Vec3 velocity; // of the last frame
    float lean; // how far an object that follows the line leans to the side now, in radians (RS_linePlaceSetDistance)
    float max_lean; // at most so far
    float lean_factor; // how strongly it leans
    Vec3 position; // the place on the line, seen from the object of the level data
    Vec3 right; // to the right, turned with the lean
    Vec3 forward;
    float speed;

    float RS_getLength() const { return distances[point_count - 3]; }
};

// A line that something follows without a Path, for example a camera.
struct PathLine : LinePlace {
    L3Dline *l3d_obj; // the level data that it was made from; its points are relative to that object's position
    L3Dline *next_l3d_line; // the one after that, if it is known already
    float distance; // how far along the line it is
    int is_loop; // at the end it starts again if no other line follows
    Transform start; // of the line
    Transform end;

    PathLine() NAMED(PathLine__ctor);
    float RS_getDistance() const { return distance; }
    void RS_setDistance(float new_distance) { distance = new_distance; }
    void RS_setLoop(int new_is_loop) { is_loop = new_is_loop; }
};

extern "C" {

extern char *line_curve_data; // the data for the curves of all lines of the level, set by RS_linePlaceSetCurveData

void RS_linePlaceInit(LinePlace *place, const L3Dline *l3d_line); // puts it onto a line
void RS_linePlaceSetLean(LinePlace *place, float max_lean, float lean_factor); // sets how it leans; max_lean in degrees
int RS_linePlaceFindPart(const LinePlace *place, float distance); // which part of the line a distance is on
float RS_linePlaceGetPartTime(const LinePlace *place, float distance); // how far along its part a distance is, from 0 to 1
void RS_linePlaceGetPosition(const LinePlace *place, Vec3 *result, float distance); // where the line is at a distance
void RS_linePlaceGetDirection(const LinePlace *place, Vec3 *result, float distance); // which way it goes there, with the length 1
void RS_linePlaceSetDistance(LinePlace *place, float distance, float speed); // puts it at this distance from the start of the line
void RS_linePlaceGetTransform(const LinePlace *place, Transform *result, const Vec3 *line_position); // its transform; line_position is added, may be 0
// How far along the line the place next to position is. is_loop: whether a place in front of the start is on the last part.
float RS_linePlaceFindNearest(LinePlace *place, const Vec3 *position, const Vec3 *line_position, int is_loop);

void RS_pathLineFindEnds(PathLine *line); // works out start and end
void RS_pathLineGetTransform(PathLine *line, Transform *result); // where it is on the line now, and the axes that it has there, in the level
void RS_pathLineGetLocalTransform(PathLine *line, Transform *result); // the same without the position of the object that the line was made from: see RS_linePlaceGetTransform

}

#endif
