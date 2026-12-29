// The classes OBJyavinLight, OBJyavinLightAI, OBJyavinDecoration, OBJyavinDecorationAI, OBJyavinRadarScreen and more.

class type_info;
#pragma implementation "OBJyavinLight"
#pragma implementation "OBJyavinLightAI"
#pragma implementation "OBJyavinDecoration"
#pragma implementation "OBJyavinDecorationAI"
#pragma implementation "OBJyavinRadarScreen"
#pragma implementation "OBJyavinRadarScreenAI"
#pragma implementation "OBJyavinTempleBuilding"

#include "audio/events.h"
#include "characters/character.h"
#include "effects/effect.h"
#include "effects/fx_settings.h"
#include "globals.h"
#include "levels/level.h"
#include "models/model.h"
#include "objects/object.h"
#include "player/player.h"

int OBJyavinLightAI::RS_destroyObject(Message *message)
{
    return RS_destroy(message);
}

int OBJyavinDecorationAI::RS_destroyObject(Message *message)
{
    return RS_destroy(message);
}

int OBJyavinRadarScreenAI::RS_destroyObject(Message *message)
{
    return RS_destroy(message);
}

void OBJyavinLight::RS_delete()
{
    OBJsimple::RS_delete();
}

void OBJyavinLight::RS_showHit(Message *message)
{
    RS_eventPlayFromHitAtObject(this, message, "VFX_yavinlightHit");
    RS_hitPlaySound(message);
}

extern "C" {

// A lamp on Yavin is destroyed. There are two models of lamps, each with an explosion of its own.
int RS_yavinLightDestroyed(OBJyavinLight *light, Message *message)
{
    RS_simpleObjectRemoveShadow(light);
    if (!RS_stringCompareNoCase(RS_modelInstanceGetName(light->model_handle), "grndYavinFloorLight"))
        RS_eventPlayFromHitAtObject(light, 0, "VFX_yavinlight1Xplo");
    else if (!RS_stringCompareNoCase(RS_modelInstanceGetName(light->model_handle), "grndYavinFloorLight02"))
        RS_eventPlayFromHitAtObject(light, message, "VFX_yavinlight2Xplo");
    RS_eventPlayFromHitAtObject(light, message, "yavin_lamp_xplo");
    return 1;
}

}

// Sets up a lamp on Yavin. It can be destroyed and has a model for that.
void OBJyavinLightAI::RS_init(L3Dobject *l3d_obj)
{
    OBJsimple::l3d_obj = l3d_obj;
    RS_aiInit(l3d_obj, AI_SETS_ALL | AI_MODEL_NO_EXTRA, 0);
    RS_objectAddType(this, GRP_HARMLESS);
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    object_flags |= OBJECT_HAS_DESTROYED_MODEL;
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
    Mtx43ToMtxScaled(&transform, matrix);
}

int OBJyavinLightAI::RS_handleMessage(Message *message)
{
    RS_takeHit(message, 0);
}

void OBJyavinDecoration::RS_delete()
{
    OBJsimple::RS_delete();
}

// Sets up decoration on Yavin, which can be destroyed and walked on. It gets the shadows of others if the level data does not say otherwise. Compare
// OBJhangarDecoration::RS_init.
void OBJyavinDecorationAI::RS_init(L3Dobject *record)
{
    L3DyavinDecoration *l3d_decoration = static_cast<L3DyavinDecoration *>(record);

    OBJsimple::l3d_obj = l3d_decoration;
    RS_aiInit(l3d_decoration, AI_SETS_ALL, 0);
    RS_objectAddType(this, GRP_HARMLESS);
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    RS_objectAddType(this, GRP_WALKABLE);
    if (!(current_game->flags & GAME_NO_SHADOWS_ON_DECORATIONS)) {
        if (!l3d_decoration->gets_no_shadows) {
            RS_objectAddDrawFlags(this, SHADOW_FAR_DETAIL | SHADOW_ONLY_ON_GROUND | SHADOW_ON_OBJECTS, DRAW_SINKS);
            RS_objectAddType(this, GRP_FX_SHADOW_RECEIVER);
        }
    } else {
        RS_objectClearDrawFlags(this, SHADOW_ALL, 0);
    }
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
    Mtx43ToMtxScaled(&transform, matrix);
}

void OBJyavinRadarScreen::RS_delete()
{
    OBJsimple::RS_delete();
}

void OBJyavinRadarScreen::RS_showHit(Message *message)
{
    RS_eventPlayFromHitAtObject(this, message, "VFX_radarscreenHit");
    RS_hitPlaySound(message);
}

extern "C" {

// The radar screen on Yavin is destroyed: it explodes, and its glass breaks where it was hit. It stays in the level.
int RS_yavinRadarScreenDestroyed(OBJyavinRadarScreen *screen, Message *message)
{
    RS_simpleObjectRemoveShadow(screen);
    RS_eventPlayFromHitAtObject(screen, message, "radarscreen_explo");
    if (message->hit)
        RS_fxSpawnBreakingGlass(screen, &screen->transform, message, &fxparam_brk_glass_yavin_radar_screen);
    return 1;
}

}

// Something has hit a radar screen on Yavin. It can be destroyed from now on, if it couldn't before.
int OBJyavinRadarScreenAI::RS_handleMessage(Message *message)
{
    int result = RS_takeHit(message, 0);
    if (!RS_objectHasType(object, GRP_DESTRUCTIBLE))
        RS_objectAddType(object, GRP_DESTRUCTIBLE);
    return result;
}

// Sets up a radar screen on Yavin, which can be destroyed and walked on.
void OBJyavinRadarScreenAI::RS_init(L3Dobject *l3d_obj)
{
    OBJsimple::l3d_obj = l3d_obj;
    RS_aiInit(l3d_obj, AI_SETS_ALL, 0);
    RS_objectAddType(this, GRP_HARMLESS);
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    RS_objectAddType(this, GRP_WALKABLE);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
    Mtx43ToMtxScaled(&transform, matrix);
}

OBJyavinTempleBuilding *OBJyavinTempleBuilding::RS_create(int type)
{
    return new OBJyavinTempleBuilding(type);
}

void OBJyavinTempleBuilding::RS_delete()
{
    OBJsimple::RS_free();
    delete this;
}

// Sets up a building of the temple on Yavin.
void OBJyavinTempleBuilding::RS_init(L3Dobject *l3d_obj)
{
    RS_simpleObjectInit(this, l3d_obj);
    RS_objectAddDrawFlags(this, SHADOW_FAR_DETAIL | SHADOW_ONLY_ON_GROUND | SHADOW_LARGE_PICTURE, DRAW_SINKS);
}
