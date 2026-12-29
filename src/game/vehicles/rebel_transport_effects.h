#ifndef REBEL_TRANSPORT_EFFECTS_H
#define REBEL_TRANSPORT_EFFECTS_H

#include "effects/effect_params.h"

extern "C" {

// The settings of the effects on the engines of a rebel transport; RS_rebelTransportStaticInit fills them in. The name of the part is set each time.
extern FXPARAM_FIRE_SMOKE fxparam_rebel_transport_trail_big_space;
extern FXPARAM_FIRE_SMOKE fxparam_rebel_transport_trail_big_flt;
extern FXPARAM_EXPLO_AT_OBJ_CENTER fxparam_rebel_transport_trail_big_xplo;
extern FXPARAM_FIRE_SMOKE fxparam_rebel_transport_trail_small_space;
extern FXPARAM_FIRE_SMOKE fxparam_rebel_transport_trail_small_flt;
extern FXPARAM_FIRE_SMOKE fxparam_rebel_transport_fire_small_flt;
extern FXPARAM_Smoke fxparam_rebel_transport_smoke_small_flt;
extern FXPARAM_EXPLO_AT_OBJ_CENTER fxparam_rebel_transport_trail_small_xplo;

}

#endif
