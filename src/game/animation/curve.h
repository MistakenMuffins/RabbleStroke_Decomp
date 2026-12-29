#ifndef CURVE_H
#define CURVE_H

#include "animation/curve_type.h"
#include "math_asm.h"

extern "C" {

// type: CurveType. shape: for CURVE_CUSTOM: gives how much of its way the value has done for how much of the time is over, both 0 to 1
void RS_curveStart(Curve *curve, float from, float to, float time, int type, float (*shape)(float progress));
float RS_curveStep(Curve *curve, float time); // returns the new value
void RS_curveSetType(Curve *curve, int type, float (*shape)(float progress));
void RS_curveSetStartT(Curve *curve, float progress); // puts it at a part of its time
float RS_curveGetTimeLeft(Curve *curve); // seconds left
float RS_curveGetValueProgress(Curve *curve); // how much of its way the value has done, 0 to 1

// Limits a value to a range, without its sign, and makes it 0 to 1 along one of nine curves (RESPONSE_..., see mml_misc.h). keeps_range: from low to high
// instead. The sign comes back at the end.
float RS_responseCurve(int curve, float value, float low, float high, int keeps_range);

// The shapes of the types.
float RS_curveLinear(float progress);
float RS_curveHalfSine(float progress);
float RS_curveSineOut(float progress);
float RS_curveCosineInOut(float progress);
float RS_curveCosineIn(float progress);
float RS_curveSqrt(float progress);
float RS_curveSquare(float progress);
float RS_curveQuadInOut(float progress);

}

inline float RS_curveGetEnd(const Curve *curve) { return curve->to; }
inline float RS_curveGetValue(const Curve *curve) { return curve->value; }

// Moves a curve on from the value it has now.
inline void RS_curveMoveTo(Curve *curve, float to, float time, int type)
{
    RS_curveStart(curve, curve->value, to, time, type, 0);
}

#endif
