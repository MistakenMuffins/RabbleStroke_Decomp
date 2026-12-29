#ifndef CRAFT_LOADING_H
#define CRAFT_LOADING_H

// Loads the models for the craft selection.

#include "vehicles/craft_models.h"
#include "data/data_manager.h"

inline void RS_craftModelLoad(int object_class, int is_async)
{
    int i = RS_craftModelFind(object_class);

    if (!RS_modelIsLoaded(RS_l3dGetClassModelName(object_class))) {
        if (is_async)
            RS_debugPrint("OBJcraftSelectCraft::loadOpkg() async loading not yet supported.\n");
        RS_packageLoad(craft_select_models[i].file, craft_select_models[i].name, 1, 0, 0);
    }
}

#endif
