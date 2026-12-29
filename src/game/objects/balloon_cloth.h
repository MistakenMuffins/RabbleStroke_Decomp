#ifndef BALLOON_CLOTH_H
#define BALLOON_CLOTH_H

// Small functions for the cloth of a balloon (OBJballoonCloth), used by several of its functions.

#include "globals.h"
#include "models/model.h"
#include "objects/object.h"
#include "physics/physics.h"

// The matrix of a named node (NODE_LOCATOR_MATRIX) of a model instance.
inline Matrix34 *RS_getBone(int model, int part)
{
    return RS_modelInstanceGetNodeMatrix(model, RS_modelNamedNode(model, part), 0);
}

inline void RS_getPosition(Vec3 &result, Matrix34 matrix)
{
    result.RS_set(matrix[0][3], matrix[1][3], matrix[2][3]);
}

#endif
