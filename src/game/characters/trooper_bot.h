#ifndef TROOPER_BOT_H
#define TROOPER_BOT_H

#include "level_data/level_data.h"

// The start that the level data of all kinds of trooper have in common (L3D_ai_NiktoBot and the like).
struct L3DtrooperBot : L3Dobject {
    unsigned char unk_34[0x54 - 0x34];
    int model_name; // in bytes from the start of this; an L3DofficerCharacter has its made_model_name here

    const char *RS_getModelName() { return (const char *)RS_getAddress(model_name); }
};

// The name of the model that the level data gives an object, or 0.
inline const char *RS_l3dGetCommonModelName(L3Dobject *l3d_obj)
{
    L3Dcommon *common = l3d_obj->RS_getCommon();

    if (common && common->vrml)
        return common->vrml;
    return 0;
}

#endif
