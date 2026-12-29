#ifndef HOMING_H
#define HOMING_H

#include "objects/object.h"

// The part of the homing missiles and torpedoes that finds the target and steers.
struct Homing : TargetFinder {
    float turn_speed; // in degrees per second
    float signal_time; // while its target is a player: goes from 1 to 0 in half a second, then the color on the radar changes; 0: it is not on the radar

    bool RS_hasTarget() { return RS_handleToObject(target.object_handle) != 0; }
};

extern "C" {

// Sets up how something looks for its targets. record: its level data, or 0. kind: 1: the settings are those for its missiles, else those for its guns.
void RS_aiTargetingInit(TargetFinder *finder, R3Object *object, const void *record, int muzzle, int kind);
int RS_targetFinderAddKind(TargetFinder *finder, unsigned int targets); // sets what it attacks: a number from the level data; returns 0 if the list is full
void RS_targetFinderForgetTarget(TargetFinder *finder); // forgets its target
int RS_targetFinderUpdate(TargetFinder *finder, float seconds); // looks for a target, once in eight frames; returns whether it has one
void RS_targetFinderResetTurns(); // when a level starts: no object looks for targets yet
void RS_aiFireResetTurns(); // the same for those that look whether they may fire
void RS_homingInitTargeting(Homing *homing, R3Object *object, int muzzle, const void *record); // sets it up; it turns by 90 degrees per second
int RS_homingUpdateRadar(Homing *homing); // changes the mark on the radar while the target is a player or belongs to one; returns whether it is so
int RS_homingTurnToTarget(Homing *homing); // turns it towards its target for one frame; returns whether it has one

Quaternion *RS_quatMult(Quaternion *result, const Quaternion *a, const Quaternion *b); // a * b: turns by b first, then by a
Quaternion *RS_quatFromAxisDeg(Quaternion *result, const Vec3 *axis, float angle); // in degrees
Quaternion *RS_quatFromAxisRad(Quaternion *result, const Vec3 *axis, float angle); // in radians
Quaternion *RS_quatFromUnitAxisDeg(Quaternion *result, const Vec3 *axis, float angle); // in degrees; the axis has to have the length 1
Quaternion *RS_quatFromUnitAxisRad(Quaternion *result, const Vec3 *axis, float angle); // the same in radians
Quaternion *RS_quatTurnBetween(Quaternion *result, const Vec3 *from, const Vec3 *to); // the rotation that turns one direction into another
float RS_quatToAxisRad(Vec3 *axis, const Quaternion *rotation); // the opposite: gets the axis and returns the angle, in radians
Vec3 *RS_vec3RotateByQuat(Vec3 *result, const Vec3 *vector, const Quaternion *rotation); // turns a vector
Quaternion *RS_quatFromMtx(Quaternion *result, const Matrix34 matrix); // the rotation of a matrix; returns result
void RS_transformRotate(Transform *transform, const Quaternion *rotation); // turns it

}

#endif
