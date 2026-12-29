#ifndef MODEL_PICTURE_H
#define MODEL_PICTURE_H

// The pictures of models that something else is drawn with. model.h has the functions.

#include "models/model.h"
#include "shading/texture_priority.h"
#include "math/vector.h"

struct ModelPicture {
    unsigned short size;
    unsigned char unk_2[0x4 - 0x2];
    TextureObject texture;
    unsigned char view; // that it is for
    unsigned char unk_25[0x28 - 0x25];
    void *pixels;
    float radius; // of what it shows
    Matrix34 matrix; // from the camera's view to a place in the picture
    Matrix34 height_matrix; // from the camera's view to a place in the ramp of the shadows, which is 0 at the water and 1 a little above it
    AnimState *animation; // what it is of
    Color color;
};

struct StageCounters;

extern "C" {

void RS_modelReflectionSetMatrices(ModelPicture *picture, Matrix34 view, Matrix34 mirrored_view, Matrix34 camera_matrix, float distance); // its matrices
void RS_modelReflectionSetupDraw(ModelPicture *picture); // sets up drawing it, before the water
void RS_modelReflectionAddWaterlineStage(ModelPicture *picture, StageCounters *counters); // nothing shows that is under the water

}

#endif
