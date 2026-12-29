#ifndef FX_H
#define FX_H

// What the effects share.

#include "math/vector.h"

enum { PLACED_BOX = 0, PLACED_SPHERE = 1 };

// The bounding volume of a part of a model, in the level.
struct PlacedVolume {
    Vec3 center;
    union {
        Vec3 axes[3]; // of a box
        float radius; // of a sphere
    };
    Vec3 half_size;
    float volume;
    unsigned char kind; // PLACED_...
};

// Where a place in a box is, that is given along its axes.
#define RS_GET_PLACE_IN_BOX(result, box, place) \
    { \
        (result).u.values[0] = (box).center.u.values[0] + (box).axes[0].u.values[0] * (place).u.values[0] \
            + (box).axes[1].u.values[0] * (place).u.values[1] + (box).axes[2].u.values[0] * (place).u.values[2]; \
        (result).u.values[1] = (box).center.u.values[1] + (box).axes[0].u.values[1] * (place).u.values[0] \
            + (box).axes[1].u.values[1] * (place).u.values[1] + (box).axes[2].u.values[1] * (place).u.values[2]; \
        (result).u.values[2] = (box).center.u.values[2] + (box).axes[0].u.values[2] * (place).u.values[0] \
            + (box).axes[1].u.values[2] * (place).u.values[1] + (box).axes[2].u.values[2] * (place).u.values[2]; \
    }

struct FxState {
    // The volumes of the model that was asked for last: effects ask for the same one again and again.
    PlacedVolume *volumes; // room for 256
    int sphere_count;
    int box_count;
    int model_instance;
    Transform place;
    float min_volume;
    float total_volume;

    float time; // in seconds
    int unk_60; // set to 1 when a level starts; nothing reads it
};

enum { MAX_MODEL_VOLUMES = 256 };

// A place in a box, from where it is along its axes.
inline void RS_boxPlace(Vec3 &result, const PlacedVolume &box, const Vec3 &place)
{
    result.u.values[0] = box.center.u.values[0] + box.axes[0].u.values[0] * place.u.values[0] + box.axes[1].u.values[0] * place.u.values[1]
        + box.axes[2].u.values[0] * place.u.values[2];
    result.u.values[1] = box.center.u.values[1] + box.axes[0].u.values[1] * place.u.values[0] + box.axes[1].u.values[1] * place.u.values[1]
        + box.axes[2].u.values[1] * place.u.values[2];
    result.u.values[2] = box.center.u.values[2] + box.axes[0].u.values[2] * place.u.values[0] + box.axes[1].u.values[2] * place.u.values[1]
        + box.axes[2].u.values[2] * place.u.values[2];
}

extern "C" {

extern FxState fx_state;

int RS_vec3IsNear(const Vec3 *a, const Vec3 *b); // whether they are nearly equal

struct ModelShapeNode; // in model.h
// The same for a node of a model's shape; first: where in volumes to begin.
int RS_volumesListNode(int *sphere_count, int *box_count, PlacedVolume *volumes, int max_count, int first, float min_volume, Matrix34 matrix,
    const ModelShapeNode *node);
// Lists the volumes of a model's parts that are not smaller than min_volume, and returns how many there are. The second is for one
// part and what hangs on it.
int RS_volumesListModel(int *sphere_count, int *box_count, const Transform *place, int model_instance, PlacedVolume *volumes, int max_count,
    float min_volume);
int RS_volumesListModelPart(int *sphere_count, int *box_count, const Transform *place, int model_instance, int part, PlacedVolume *volumes, int max_count,
    float min_volume);

// The same, but they keep the last list and return it: effects pick places on a model at random from it. total_volume: the sum of the
// volumes.
PlacedVolume *RS_fxModelVolumes(int *box_count, int *sphere_count, float *total_volume, const Transform *place, int model_instance,
    float min_volume);
PlacedVolume *RS_fxModelPartVolumes(int *box_count, int *sphere_count, float *total_volume, const Transform *place, int model_instance, int part,
    float min_volume);
PlacedVolume *RS_fxModelNamedPartVolumes(int *box_count, int *sphere_count, float *total_volume, const Transform *place, int model_instance,
    const char *part_name, float min_volume); // nothing if there is no such part

// The color at a place of a row of colors. index and t: between that one and the next. is_ring: after the last one comes the first.
Color *RS_fxColorRowBlend(Color *result, const Color *colors, int count, int is_ring, int index, float t);
Color *RS_fxColorRowGet(Color *result, const Color *colors, int count, int is_ring, float place); // place: 1.5 is between the second and the third

void RS_fxColorRandomize(Color *color, float hue, float saturation, float brightness); // changes a color at random, by at most so much

}

// Mixes two colors.
inline Color *RS_blendColors(Color *result, const Color *a, const Color *b, float t)
{
    result->r = (unsigned char)(a->r * (1.0f - t) + b->r * t);
    result->g = (unsigned char)(a->g * (1.0f - t) + b->g * t);
    result->b = (unsigned char)(a->b * (1.0f - t) + b->b * t);
    result->a = (unsigned char)(a->a * (1.0f - t) + b->a * t);
    return result;
}

#endif
