#ifndef MODEL_BALLS_H
#define MODEL_BALLS_H

// What is behind ModelBalls (clsn.h): the balls that a model has for collisions.

#include "collision/clsn.h"
#include "models/model.h"

struct ModelBall {
    int node; // of the model that it moves with, from 1. 0: none
    const Sphere *sphere;
};

struct ModelBallData {
    int unk_0; // 0 at first
    int model; // the handle of the instance
    int count;
    ModelBall *balls; // or 0
    unsigned char shape; // SHAPE_...: which shape of the model

    // Finds the balls of a model.
    ModelBallData(int new_model, unsigned char new_shape) : shape(new_shape)
    {
        count = 0;
        balls = 0;
        unk_0 = 0;
        RS_collect(new_model);
    }

    ~ModelBallData() { delete[] balls; }

    void RS_collect(int new_model) NAMED(ModelBallData__RS_collect); // finds the balls
    void RS_addNode(const ModelShapeNode *node, int *found, int model_node) NAMED(ModelBallData__RS_addNode); // those of a node and all nodes below it
    inline void RS_addVolumes(const ModelVolumes *volumes, int *found, int model_node);
};

// Adds the balls of a node. found: how many there are so far. As long as there is no array for them it only counts them.
inline void ModelBallData::RS_addVolumes(const ModelVolumes *volumes, int *found, int model_node)
{
    if (volumes->count) {
        const ModelVolume *volume = volumes->volumes;

        for (int i = 0; i < volumes->count; i++) {
            // BUG: it only goes on to the next volume after a ball, so nothing is found behind a box
            if (volume->type == VOLUME_SPHERE) {
                const Sphere *sphere = &volume->sphere;

                if (balls) {
                    balls[*found].node = model_node;
                    balls[*found].sphere = sphere;
                }
                volume = volume->RS_getAfterSphere();
                ++*found;
            }
        }
    }
}

#endif
