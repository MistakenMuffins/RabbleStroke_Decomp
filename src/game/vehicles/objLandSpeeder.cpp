// The classes OBJlandSpeeder and OBJvehicle.

class type_info;
#pragma implementation "OBJlandSpeeder"
#pragma implementation "OBJvehicle"

#include "audio/events.h"
#include "globals.h"
#include "objects/object.h"
#include "vehicles/speeder_bike.h"

extern const DustSettings landspeeder_dust_settings;
extern const NodeNames landspeeder_node_names;

const DustSettings *OBJlandSpeeder::RS_getDustSettings()
{
    return &landspeeder_dust_settings;
}

OBJlandSpeeder *OBJlandSpeeder::RS_create(int type)
{
    return new OBJlandSpeeder(type);
}

void OBJlandSpeeder::RS_delete()
{
    RS_free();
    delete this;
}

// Sets up a speeder.
void OBJlandSpeeder::RS_init()
{
    OBJcraft::RS_init();
    node_names = &landspeeder_node_names;
    RS_objectAddDrawFlags(this, SHADOW_FAR_DETAIL, DRAW_FADES_NEARER);
    RS_setSoundOn(1);
}

void OBJlandSpeeder::RS_free()
{
    RS_setSoundOn(0);
    OBJcraft::RS_free();
}

// Updates the model of a speeder for one frame.
void OBJlandSpeeder::RS_update()
{
    RS_simaUpdateModel(*this);
}

// Updates the dust that a speeder blows up for one frame.
void OBJlandSpeeder::RS_updateEffects()
{
    RS_surfaceDustUpdate(*this, frame_seconds);
}

// Turns the steering wheel, part 3 of the land speeder's model.
void RS_landspeederTurnSteeringWheel(OBJlandSpeeder &speeder, float amount)
{
    RS_simaSetPart(speeder, 3, amount);
}

// The vehicle is destroyed: it explodes, a player's with another effect.
int OBJlandSpeeder::RS_destroyed(Message *message)
{
    if (RS_objOwnerPlayerIndex(this) >= 0)
        RS_eventPlayFromHitAtObject(this, message, "VFX_playerCraftXplo");
    else
        RS_eventPlayFromHitAtObject(this, message, "VFX_landspeederXplo");
    RS_eventPlayFromHitAtObject(this, message, "wingmen_craft_small_xplo");
    return 1;
}

extern "C" {

void RS_landspeederSetEngineEffect(OBJlandSpeeder *object, int is_on)
{
    if (is_on) {
        if (RS_csServicesIsPlaying(&current_game->cutscenes))
            RS_eventTurnOnAtObject(*object, "cutscene_landspeeder_engine");
        else
            RS_eventTurnOnAtObject(*object, "wingmen_landspeeder_engine");
    } else {
        if (RS_csServicesIsPlaying(&current_game->cutscenes))
            RS_eventTurnOffAtObject(*object, "cutscene_landspeeder_engine");
        else
            RS_eventTurnOffAtObject(*object, "wingmen_landspeeder_engine");
    }
}

}
