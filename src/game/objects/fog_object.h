#ifndef FOG_OBJECT_H
#define FOG_OBJECT_H

// The functions of OBJvolFog.

#include "characters/character.h"
#include "models/model.h"
#include "shading/volumetric_fog.h"

extern "C" {

extern int fog_object_count; // how many of them there are
extern int fog_object_model; // the model that all of them have: the one of the first
extern unsigned char next_fog_rim_texture; // which texture for the rim the next one gets; they take turns
extern void (*const fog_kind_inits[])(VolumetricFogSettings *settings); // the first settings of each kind

// The part of a level that fog with is_blown stays over: when it has left it on one side, it comes back on the other one.
extern BoundingBox blown_fog_area;

int RS_volFogLoadParams(OBJvolFog *object, L3Dobject *l3d_obj); // sets it up; returns 1
void RS_volFogInitSmall(VolumetricFogSettings *settings);
void RS_volFogInitLarge(VolumetricFogSettings *settings);
void RS_volFogInitOtherSmall(VolumetricFogSettings *settings);
void RS_volumetricFogFree(VolumetricFog *fog); // removes a fog
void RS_volumetricFogFreeViewPictures(VolumetricFog *fog); // frees its pictures for the view that is drawn now

}

#endif
