
class type_info;
#pragma implementation "OBJcapitalShip"

#include "audio/events.h"
#include "objects/object.h"

extern "C" {

int RS_capitalShipDestroyed(R3Object *object, Message *message)
{
    RS_eventPlayFromHitAtObject(object, message, "VFX_capitalshipXplo");
    return 1;
}

}
