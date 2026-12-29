#ifndef MONSTER_LASER_H
#define MONSTER_LASER_H

// The functions of OBJmonsterLaser.

#include "objects/object.h"

extern "C" {

extern OBJmonsterLaser *big_monster_laser; // the big laser, or 0
extern const NodeNames big_monster_laser_node_names; // the names of the models of the big laser,
extern const NodeNames small_monster_laser_node_names; // and of the small ones
extern const LaserShot small_monster_laser_shot; // a shot of a small laser
extern const LaserShot big_monster_laser_shot; // the two parts of a shot of the big one: the one that does the damage,
extern const LaserShot big_monster_laser_glow; // and the one that is seen, probably

// Whether a line hits the point where the shots meet, while the laser fires; for the search for hits (RS_collideAddTest). The second one is for something with a radius.
int RS_rayHitsMonsterLaser(const Vec3 *start, const Vec3 *direction, float length, int flags, GroundHit *hit);
int RS_sweepHitsMonsterLaser(const Vec3 *start, const Vec3 *direction, float length, float radius, int flags, GroundHit *hit);

}

#endif
