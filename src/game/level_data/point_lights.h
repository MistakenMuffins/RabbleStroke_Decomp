#ifndef POINT_LIGHTS_H
#define POINT_LIGHTS_H

#include "level_data/level_data.h"
#include "math/vector.h"

// The lights of a level that stay where they are.

struct SimpleShape; // something simple to draw; what RS_postInstanceCreate returns

struct PointLight {
    float size;
    float phase; // of the change of its glow's height, in radians
    float speed; // of that
    SimpleShape *glow; // or 0
    Color color;
    Vec3 position;
};

extern "C" {

extern unsigned short level_light_count; // how many there are
extern PointLight *level_lights;
extern Color level_light_glow_color; // black: nothing sets it

void RS_levelLightsInit(); // makes them from the level data
void RS_levelLightsDrawGlows(); // draws their glows
void RS_levelLightsFree();
void RS_levelLightsUpdate(float seconds); // changes the height of the glows
void RS_levelLightsApply(); // lets them light what is around them

// Makes one. drawn_points: its outline, if that is not the same as points; 0: it is.
SimpleShape *RS_postInstanceCreate(unsigned char kind, int form, int material, const Vec3 *points, int point_count, const Vec3 *drawn_points, int drawn_point_count);
void RS_postInstanceFree(SimpleShape *shape);
void RS_postInstanceSetRadiusScale(SimpleShape *shape, float radius_scale);
void RS_postInstanceAdd(SimpleShape *shape, int opacity, const Color *color, Matrix34 matrix, int model); // draws it; model: an instance, for SIMPLE_SHAPE_MODEL

}

#endif
