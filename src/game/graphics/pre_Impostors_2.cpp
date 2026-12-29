// Impostors, the pictures that small models are drawn as: see impostors.h.

#include "globals.h"
#include "graphics/impostors.h"
#include "models/model.h"
#include "objects/object_table.h"

// Clears an impostor, or makes one if the parameter is 0. For each view it gets directions that nothing can have, so that its picture is made before it is drawn.
ModelExtra *RS_impostorInit(ModelExtra *extra)
{
    int size = sizeof(ModelExtra) + (current_game->player_count - 1) * sizeof(ModelExtraView); // ModelExtra has the first view

    if (!extra)
        extra = (ModelExtra *)RS_memAlloc(size, 0);
    RS_memClear(extra, size);
    extra->number = next_impostor_number++;
    for (unsigned int i = 0; i < current_game->player_count; i++) {
        extra->views[i].is_new = 1;
        extra->views[i].back.u.values[0] = 1000000.0f;
        extra->views[i].front.u.values[0] = -1000000.0f;
    }
    return extra;
}
