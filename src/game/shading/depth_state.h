#ifndef DEPTH_STATE_H
#define DEPTH_STATE_H

// How far away things are drawn, and how they are compared with what is there already.

#include "shading/tev.h"

struct DepthState {
    int compare; // how the depth is compared, one of the SDK's GX_...: PASSES_IF_LESS_OR_EQUAL is the usual way
    float plane_depth; // that everything has which is drawn now (RS_depthStateSetPlane); 0: each thing has its own
    int blended_writes_depth; // whether what lets something through (with an alpha, or added) also changes the depth
};

extern "C" {

extern DepthState *depth_state;
extern Material depth_plane_material; // of the triangle that RS_depthStateSetPlane takes the depth from

}

#endif
