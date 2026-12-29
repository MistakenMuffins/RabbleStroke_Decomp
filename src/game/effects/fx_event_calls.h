#ifndef FX_EVENT_CALLS_H
#define FX_EVENT_CALLS_H

#include "common.h"

struct R3Object;
struct EffectPlace;

// Functions that the events of the effects call (FX_CALL in fx_events.h), with the object that the event is for. UNUSED: place.
extern "C" {

// An AT-ST is destroyed: RS_atstFall with is_burning and has_smoke.
void RS_atstDestroyedHeadBlowsUp(R3Object *object, const EffectPlace *place); // no, yes
void RS_atstDestroyedWithSmoke(R3Object *object, const EffectPlace *place); // yes, yes
void RS_atstDestroyedWithSparks(R3Object *object, const EffectPlace *place); // yes, no
void RS_tieEventBreakWings(R3Object *object, const EffectPlace *place);
void OBJtieCraft__RS_startFallTurning(R3Object *object, const EffectPlace *place);
void OBJtieCraft__RS_startFallWithDebris(R3Object *object, const EffectPlace *place);

}

#endif
