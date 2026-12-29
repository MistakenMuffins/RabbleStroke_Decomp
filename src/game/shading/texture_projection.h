#ifndef TEXTURE_PROJECTION_H
#define TEXTURE_PROJECTION_H

// How the textures of a material lie on what is drawn. RS_materialSetupDraw takes these from the material, unless one of them is turned on: then it is used for
// whatever is drawn, as the skies do to move a texture.

#include "math/vector.h"

struct TextureProjection {
    int source; // what the texture coordinates are made of: COORD_SOURCE_...
    int matrix_id; // TEXTURE_MATRIX_...
    int post_matrix_id; // SECOND_MATRIX_...: used after the first one
    unsigned char normalizes; // what the first matrix gives is made 1 long before the second one
    unsigned char uses_2x4; // the first matrix has two rows; always so for texture coordinates
    unsigned char is_on; // the material's own are not used

    TextureProjection() NAMED(TextureProjection__ctor);
    void RS_reset() NAMED(TextureProjection__RS_reset);
    void RS_setSource(int new_source, unsigned char new_uses_2x4) NAMED(TextureProjection__RS_setSource);
    void RS_setMatrixId(int id) NAMED(TextureProjection__RS_setMatrixId);
    void RS_setPostMatrixId(int id, unsigned char new_normalizes) NAMED(TextureProjection__RS_setPostMatrixId);
    void RS_turnOn(unsigned char new_is_on) { is_on = new_is_on; }
    int RS_isOn() const { return is_on != 0; }
    void RS_loadMatrix(Matrix34 matrix) NAMED(TextureProjection__RS_loadMatrix);
    void RS_loadPostMatrix(Matrix34 matrix) NAMED(TextureProjection__RS_loadPostMatrix);
};

struct TextureProjections {
    TextureProjection items[5]; // by MATERIAL_USE_...: MATERIAL_USE_COUNT of them
};

extern "C" {

extern TextureProjections *texture_projections;
void RS_textureProjectionsInit(); // makes them

}

#endif
