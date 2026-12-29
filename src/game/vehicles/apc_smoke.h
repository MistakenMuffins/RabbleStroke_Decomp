#ifndef APC_SMOKE_H
#define APC_SMOKE_H

#include "effects/effect_params.h"

extern "C" {

// The smoke of an APC (OBJaPC); RS_apcSmokeStaticInit fills them in.
extern const FXPARAM_Smoke apc_smoke_without_landscape; // where the level has no landscape
extern const FXPARAM_Smoke apc_smoke_with_landscape; // and elsewhere

}

#endif
