#ifndef ESCORT_CARRIER_GUNS_H
#define ESCORT_CARRIER_GUNS_H

// Makes the three kinds of guns of an escort carrier, for the one of the level and the one of a cutscene.

#include "characters/character.h"

// Make a gun and return its handle.
static inline int RS_createFrontGun(int priority, L3Dobject *l3d_object)
{
    OBJimpEscortCarrierFrontGunAI *gun = new OBJimpEscortCarrierFrontGunAI(priority);
    gun->RS_initFromLevel(l3d_object);
    return gun->WObject::handle;
}

static inline int RS_createCenterGun(int priority, L3Dobject *l3d_object)
{
    OBJimpEscortCarrierCenterGunAI *gun = new OBJimpEscortCarrierCenterGunAI(priority);
    gun->RS_initFromLevel(l3d_object);
    return gun->WObject::handle;
}

static inline int RS_createMainGun(int priority, L3Dobject *l3d_object)
{
    OBJimpEscortCarrierMainGunAI *gun = new OBJimpEscortCarrierMainGunAI(priority);
    gun->RS_initFromLevel(l3d_object);
    return gun->WObject::handle;
}

#endif
