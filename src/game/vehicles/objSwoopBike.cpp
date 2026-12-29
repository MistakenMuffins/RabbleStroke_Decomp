// The class OBJswoopBike.

class type_info;
#pragma implementation "OBJswoopBike"
#pragma implementation "OBJvehicle"

#include "audio/events.h"
#include "globals.h"
#include "objects/object.h"
#include "player/player.h"
#include "vehicles/speeder_bike.h"

extern const DustSettings swoop_bike_dust_settings;
extern const NodeNames swoop_bike_node_names;

const DustSettings *OBJswoopBike::RS_getDustSettings()
{
    return &swoop_bike_dust_settings;
}

OBJswoopBike *OBJswoopBike::RS_create(int type)
{
    return new OBJswoopBike(type);
}

void OBJswoopBike::RS_delete()
{
    RS_free();
    delete this;
}

// Sets up a speeder.
void OBJswoopBike::RS_init()
{
    OBJcraft::RS_init();
    node_names = &swoop_bike_node_names;
    RS_objectAddDrawFlags(this, SHADOW_FAR_DETAIL, DRAW_FADES_NEARER);
    RS_setSoundOn(1);
}

void OBJswoopBike::RS_free()
{
    RS_setSoundOn(0);
    OBJcraft::RS_free();
}

// Puts the parts of a swoop bike that move back to where they are at first.
void OBJswoopBike::RS_resetModelParts()
{
    RS_simaSetPart(*this, 2, 0.0f);
    RS_simaSetPart(*this, 3, 0.0f);
    RS_simaSetPart(*this, 4, 0.0f);
    RS_simaSetPart(*this, 5, 0.0f);
    RS_simaSetPart(*this, 6, 0.0f);
    RS_simaSetPart(*this, 7, 0.0f);
}

extern "C" {

void RS_swoopbikeSetEngineEffect(OBJswoopBike *object, int is_on)
{
    if (is_on) {
        if (RS_csServicesIsPlaying(&current_game->cutscenes))
            RS_eventTurnOnAtObject(*object, "cutscene_swoopbike_engine");
        else
            RS_eventTurnOnAtObject(*object, "wingmen_swoopbike_engine");
    } else {
        if (RS_csServicesIsPlaying(&current_game->cutscenes))
            RS_eventTurnOffAtObject(*object, "cutscene_swoopbike_engine");
        else
            RS_eventTurnOffAtObject(*object, "wingmen_swoopbike_engine");
    }
}

}

int OBJswoopBike::RS_answerSoundQuestion(int query, AUD::ServiceAnswer *answer)
{
    if (query == AUD::SOUND_QUESTION_ENGINE_SPEEDS) {
        if (RS_csServicesIsPlaying(&current_game->cutscenes)) {
            answer->engine_speeds.low = answer->engine_speeds.high = 25.0f;
        } else {
            answer->engine_speeds.low = 0.0f;
            answer->engine_speeds.high = 50.0f;
        }
        return 1;
    }
    return R3Object::RS_answerSoundQuestion(query, answer);
}

// A swoop bike takes the damage of a hit. A hit from close by has an effect of its own.
void OBJswoopBike::RS_showHit(Message *message)
{
    RS_hitPlaySound(message);
    if (message->type == MESSAGE_CLOSE_HIT)
        RS_eventPlayFromHitAtObject(this, message, "VFX_defaultHitPlayer");
    else
        OBJcraft::RS_showHit(message);
}

// A speeder bike or a swoop bike explodes.
int OBJswoopBike::RS_destroyed(Message *message)
{
    RS_eventPlayFromHitAtObject(this, message, "generic_small_xplo");
    if (RS_objOwnerPlayerIndex(this) >= 0)
        RS_eventPlayFromHitAtObject(this, message, "VFX_playerCraftXplo");
    else
        RS_eventPlayFromHitAtObject(this, message, "VFX_speederbikeXplo");
    return 0;
}

// Updates the model of a speeder for one frame.
void OBJswoopBike::RS_update()
{
    RS_simaUpdateModel(*this);
}

// Updates the dust that a speeder blows up for one frame.
void OBJswoopBike::RS_updateEffects()
{
    RS_surfaceDustUpdate(*this, frame_seconds);
}
