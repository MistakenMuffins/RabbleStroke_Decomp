#ifndef SPACE_STATION_H
#define SPACE_STATION_H

// The space station of Bakura (OBJbakaraSpaceStation).

#include "characters/character.h"

extern "C" {

extern const NodeNames space_station_node_names;
extern const int station_gun_nodes[STATION_OBJECT_COUNT]; // the nodes of its model where the objects that belong to it are
extern const StationBeamNodes station_beam_nodes[STATION_BEAM_COUNT]; // where each of its force fields is

void RS_stationBeamDraw(StationBeam *beam, int mode); // draws a force field
int RS_stationBeamRayHits(StationBeam *beam, const Vec3 *start, const Vec3 *direction, float length, int flags, GroundHit *hit); // whether a line hits one
// The same for a triangle, like RS_shieldCoreRayHitsTriangle (shield_generator.h).
int RS_spaceStationRayHitsTriangle(const Vec3 *start, const Vec3 *direction, const Vec3 *corner_0, const Vec3 *corner_1, const Vec3 *corner_2,
                float *distance, float *u, float *v, Vec3 *normal);
// Whether a line hits one of the force fields; for the search for hits (RS_collideAddTest). The second one is for something with a radius, but it makes no difference.
int RS_rayHitsStationBeams(const Vec3 *start, const Vec3 *direction, float length, int flags, GroundHit *hit);
int RS_sweepHitsStationBeams(const Vec3 *start, const Vec3 *direction, float length, float radius, int flags, GroundHit *hit);

void OBJbakaraSpaceStationAI__RS_initFromLevel(BakaraSpaceStationAI *station, L3Dobject *l3d_obj);
void OBJbakaraSpaceStationAI__RS_update(BakaraSpaceStationAI *station);
int RS_spaceStationDisableGunCreate(L3Dobject *l3d_obj); // when the level is loaded; returns 0
void OBJbakaraSpaceStationAI__RS_pickUpObject(BakaraSpaceStationAI *station, int object_handle, int bay); // docks a ship
void OBJbakaraSpaceStationAI__RS_releaseCargo(BakaraSpaceStationAI *station, AIMOVE *ship); // lets it leave

}

#endif
