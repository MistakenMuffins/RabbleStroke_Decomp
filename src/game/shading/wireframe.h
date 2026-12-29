#ifndef WIREFRAME_H
#define WIREFRAME_H

// Draws the shapes of a model as lines, for example for the targeting computer.

#include "models/model.h"
#include "shading/tev.h"

// What the lines look like.
struct WireframeLook {
    TextureObject texture;
    Material material;
};

extern "C" {

extern WireframeLook *wireframe_look;
extern Color black_and_white_line_color; // used for all lines while the game is shown in black and white (bit 10 of RS_saveIsFlagOn)

// These three draw the edges of all polygons. With counts_only they draw nothing, and only return how many bytes of commands that would make.
unsigned int RS_wireframeDrawShape(ModelShapes *shapes, int shape, int counts_only);
unsigned int RS_wireframeDrawNode(ModelShapes *shapes, ModelShapeNode *node, int counts_only); // of a node and what is below it
int RS_wireframeDrawPolygons(const ModelPolygons *polygons, const Vec3 *points, int counts_only); // of one node

}

#endif
