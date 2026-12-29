#ifndef SHIELD_GENERATOR_H
#define SHIELD_GENERATOR_H

// The shield generators: what only their own functions need. The classes are in object.h, character.h and level_data.h.

#include "asteroids/asteroid_field.h"
#include "characters/character.h"
#include "globals.h"
#include "effects/ion_sparks.h"
#include "level_data/level_objects.h"
#include "models/model.h"
#include "level_data/point_lights.h"

// In kind of an OBJShieldCore.
enum {
    SHIELD_KIND_0 = 0,
    SHIELD_WITHOUT_BEAMS = 1,
    SHIELD_KIND_2 = 2
};

extern "C" {

extern const NodeNames shield_gen_node_names;
extern const Color shield_panel_color_0; // the colors of the panels, one for each kind
extern const Color shield_panel_color_without_beams;
extern const Color shield_panel_color_2;
// Whether a line hits a triangle, and where.
int RS_shieldCoreRayHitsTriangle(const Vec3 *start, const Vec3 *direction, const Vec3 *corner_0, const Vec3 *corner_1, const Vec3 *corner_2,
                float *distance, float *u, float *v, Vec3 *normal);
// Finds the neighbors of all generators of its kind and makes their shield cores. min_dot: how exactly the nodes of a generator have to face its neighbors.
void RS_shieldGensCreateCores(OBJShieldGen *generator, float min_dot);

}

// The node of its model where a beam starts.
inline int RS_getBeamNode(const OBJShieldGen *generator, int beam) { return shield_gen_beam_nodes[generator->kind][beam]; }

#endif
