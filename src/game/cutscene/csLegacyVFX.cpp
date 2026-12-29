#include "cutscene/cutscene.h"
#include "effects/effect.h"
#include "models/model.h"
#include "objects/object.h"

// CUTEVENT_TYPE_fxSmokeEmitter: smoke at a place. It is not finished: it only finds the place.
//
// The place and the values of the event are not used. node: of the cutscene's model, 1 more than its number; 0: at the object.
void RS_csrtSmokeEmitter(R3Object *object, const Transform *, const void *, int model, int node)
{
    if (object) {
        Transform transform;

        if (node == 0)
            transform = object->transform;
        else
            RS_transformFromMtx(&transform, *RS_modelInstanceGetNodeMatrix(model, node - 1, 0));
        RS_debugPrint("TODO: Creation of smoke emitter via events needs to be discussed!");
    }
}

// Makes an explosion for an event of a cutscene: at a place of its model, or at the start of the scene if the event names none.
void RS_csrtSpawnExplo(const CSEventMessage *event, int model)
{
    const CSExploValues *values = (const CSExploValues *)event->values;
    Vec3 position;

    if (event->node == 0) {
        position.RS_clear();
    } else {
        Matrix34 &matrix = *RS_modelInstanceGetNodeMatrix(model, event->node - 1, 0);
        position.u.values[0] = matrix[0][3];
        position.u.values[1] = matrix[1][3];
        position.u.values[2] = matrix[2][3];
    }
    RS_fxSpawnExplo(-1, &position, values->first_diameter, values->last_diameter - values->first_diameter, values->speed, 0.0f, 0.0f, false, true);
}
