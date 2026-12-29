#ifndef SD_BOMB_TARGET_H
#define SD_BOMB_TARGET_H

// Inline functions for the bomb targets of a crashed star destroyer.

#include "vehicles/star_destroyer.h"

// The model of a bomb target for a stage.
inline const char *RS_getBombTargetModel(const OBJsdBombTarget *target, int stage)
{
    if (stage <= SD_BOMB_TARGET_DAMAGED_STAGES)
        return sd_bomb_target_model_names[target->number][stage];
    return "SD_D4";
}

inline void RS_setBombTargetStage(OBJsdBombTarget *target, int stage)
{
    if (target->stage == stage)
        return;
    RS_objectSetModelByName(target, RS_getBombTargetModel(target, stage), 0, 0);
    RS_modelInstanceUpdatePose(target->model_handle);
    target->RS_changeTransform();
    target->RS_applyTransform();
    target->stage = stage > SD_BOMB_TARGET_DESTROYED ? SD_BOMB_TARGET_DESTROYED : stage;
    RS_objectSetHealth(target, target->stage > SD_BOMB_TARGET_DAMAGED_STAGES ? 0 : SD_BOMB_TARGET_HEALTH, 0);
}

#endif
