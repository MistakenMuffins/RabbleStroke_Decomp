// How an actor of a cutscene gets its object.
#ifndef CUTSCENE_ACTOR_H
#define CUTSCENE_ACTOR_H

#include "cutscene/cutscene.h"
#include "objects/object.h"

inline void CSRTObjReference::RS_setObject(R3Object *object, const CSActorInfo *info, const char *texts)
{
    if (object) {
        handle = object->handle;

        ModelNodeSearch search;

        this->info = info;
        if (info->camera_set) {
            RS_objectRemoveType(object, GRP_PRE_RENDER);
            RS_objectRemoveType(object, GRP_DRAW_IN_TGT_COMP);
            RS_objectRemoveType(object, GRP_DRAW_NOT_IN_TGT_COMP);
        }
        if (info->part_count) {
            parts = new int[info->part_count];
            for (unsigned int i = 0; i < info->part_count; i++) {
                const char *name = texts + info->parts[i].name_offset;
                int found = 0;

                if (RS_modelNodeSearchStart(&search, object->model_handle, 1)) {
                    do {
                        if (!fn_8003D4C8(search.name, name)) {
                            found = 1;
                            break;
                        }
                    } while (RS_modelNodeSearchNext(&search));
                }
                parts[i] = found ? search.index : -1;
            }
        } else {
            parts = 0;
        }
    } else {
        RS_csActorForgetObject(this);
    }
}

#endif
