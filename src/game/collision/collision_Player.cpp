#include "collision/model_balls.h"

// Which of the shapes of a model is the one for something (SHAPE_...), or -1.
static inline int RS_getIndex(const int *indices, int shape)
{
    return indices[shape];
}

// Adds the balls of a part of a shape: those of its first node, and of all nodes below it.
static inline void RS_addPart(ModelBallData *data, const ModelShapePart *part, int *found, int model_node)
{
    const ModelShapeNode *node = &part->tree->root;

    data->RS_addVolumes(&node->volumes, found, model_node);
    ModelShapeNode *const *child = node->children;
    for (int j = 0; j < 8; j++) {
        const ModelShapeNode *next = *child++;

        if (next)
            data->RS_addNode(next, found, model_node);
    }
}

// Finds all balls that a shape of a model has: counts them first, and then writes them into an array of that size.
void ModelBallData::RS_collect(int new_model)
{
    ModelShapeIndices *indices;
    unsigned int i;
    const ModelShapePart *part;

    model = new_model;
    ModelShapes *shapes = RS_modelInstanceGetShapes(new_model, &indices);
    if (!shapes || !shapes->count)
        return;

    int index = RS_getIndex(indices->indices, shape);
    if (index == -1)
        return;

    const ModelShape *found = shapes->shapes[index];
    if (!found->part_count || !found) // BUG: the test for 0 comes after the first use
        return;

    for (i = 0; i < found->part_count; i++) {
        part = &found->parts[i];
        RS_addPart(this, part, &count, 0xffff); // there is no array yet, so the number of the node does not matter
    }

    if (count > 0) {
        int written = 0;

        balls = new ModelBall[count];
        for (i = 0; i < found->part_count; i++) {
            part = &found->parts[i];
            RS_addPart(this, part, &written, part->node);
        }
    }
}

// Adds the balls of a node of a model's shape, and of all nodes below it.
void ModelBallData::RS_addNode(const ModelShapeNode *node, int *found, int model_node)
{
    RS_addVolumes(&node->volumes, found, model_node);
    for (int i = 0; i < 8; i++) {
        if (node->children[i])
            RS_addNode(node->children[i], found, model_node);
    }
}

// Finds the balls of a model.
ModelBalls::ModelBalls(int model, int shape)
{
    ModelBallData *new_data = new ModelBallData(model, shape);

    count = new_data->count;
    data = new_data;
}

ModelBalls::~ModelBalls()
{
    delete data;
}

// Where one of a model's balls is, if the model is at matrix.
void ModelBalls::RS_getBall(Sphere *result, int ball, Matrix34 matrix)
{
    ModelBallData *all = data;
    int node = all->balls[ball].node;
    Matrix34 node_matrix;
    float (*place)[4]; // where the node is

    if (node == 0) {
        place = matrix;
    } else {
        PSMTXConcat(node_matrix, matrix, *RS_modelInstanceGetNodeMatrix(all->model, node - 1, 0));
        place = node_matrix;
    }
    result->radius = all->balls[ball].sphere->radius;
    PSMTXMultVec(&result->center, place, &all->balls[ball].sphere->center);
}
