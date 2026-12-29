#ifndef CUTSCENE_CRAFT_H
#define CUTSCENE_CRAFT_H

// Ships in cutscenes.

#include "objects/object.h"

namespace csObjGeneric {

// A ship with a pilot.
template <class CRAFT>
struct CS_Hangar : CRAFT {
    struct OBJcockpitPilot : R3Object {
        int ship_handle; // the ship that he sits in

        OBJcockpitPilot(int type) : R3Object(type) {}
        virtual void RS_delete();
    };

    int pilot_handle; // or -1

    CS_Hangar(int type) : CRAFT(type), pilot_handle(-1) {}
    virtual ~CS_Hangar();
};

}

#endif
