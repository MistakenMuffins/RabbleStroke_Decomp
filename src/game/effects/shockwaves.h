#ifndef SHOCKWAVES_H
#define SHOCKWAVES_H

// Flat rings that grow, with the texture "shockwave". PDLShockwaveManager is something else: it draws a model.

#include "graphics/image.h"
#include "shading/tev.h"

struct Shockwave {
    Vec3 position;
    Vec3 side; // the way to two opposite corners
    Vec3 forward; // and to the other two
    float growth; // per second
    float radius;
    float time_left; // in seconds; 0: over
};

enum { SHOCKWAVES_IN_GROUP = 10 };

struct ShockwaveGroup {
    Shockwave waves[SHOCKWAVES_IN_GROUP];
    ShockwaveGroup *next;
};

// Its texture is freed by the destructor.
struct ShockwaveTexture : LoadedTexture {
    ~ShockwaveTexture() { RS_textureFree(this); }
};

struct Shockwaves {
    ShockwaveTexture texture;
    ShockwaveGroup *groups; // or 0
    Material material;

    Shockwaves()
    {
        texture.flags = 0;
        groups = 0;
    }

    ~Shockwaves()
    {
        RS_textureFree(&texture);

        ShockwaveGroup *group = groups;
        while (group) {
            ShockwaveGroup *old_group = group;
            group = group->next;
            delete old_group;
        }
    }

    void RS_draw() NAMED(PDLShockwaveManager__RS_draw);
};

extern "C" {

extern Shockwaves *flat_shockwaves;

void RS_flatShockwaveDraw(const Shockwave *wave); // draws one
void RS_fxFlatShockwavesFree(); // removes all of them and frees their memory

}

#endif
