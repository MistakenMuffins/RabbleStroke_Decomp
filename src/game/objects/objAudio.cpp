
class type_info;
#pragma implementation "OBJaudioObject"

#include "audio/events.h"
#include "audio/sound_emitter.h"
#include "cutscene/cutscene.h"
#include "hud/pause.h"
#include "level_data/level_data.h"
#include "levels/level_numbers.h"
#include "models/model.h"
#include "objects/object.h"
#include "player/player.h"
#include "stdlib.h"

extern int has_barracks_war_played; // the war in the barracks has been heard

// Sets up an audio object with its level data. Its name there says what it is for, and for footsteps the name of its event says how they sound.
void OBJaudioObject::RS_initFromLevel(L3DaudioObject *l3d_obj)
{
    first_l3d_obj = l3d_obj;
    this->l3d_obj = l3d_obj;
    flags |= TRANSFORM_CHANGED;
    RS_l3dGetTransform(&transform, l3d_obj);
    RS_objectAddType(this, GRP_HARMLESS);
    touched_areas = 0;
    event_name = this->l3d_obj->RS_getEventName();
    kind = 0;
    RS_applyTransform();
    is_playing = 0;

    if (RS_gsysStrncmp(this->l3d_obj->name, "audio_footstep", 14) == 0) {
        RS_objectAddType(this, GRP_FOOTSTEPBOX);
        kind = AUDIO_OBJECT_FOOTSTEP;
        if (fn_8003D4C8(event_name, "grass") == 0)
            footstep = SURFACE_GRASS;
        else if (fn_8003D4C8(event_name, "dirt") == 0)
            footstep = SURFACE_DIRT;
        else if (fn_8003D4C8(event_name, "snow") == 0)
            footstep = SURFACE_SNOW;
        else if (fn_8003D4C8(event_name, "ground") == 0)
            footstep = SURFACE_GROUND;
        else if (fn_8003D4C8(event_name, "grittyground") == 0)
            footstep = SURFACE_GRITTY;
        else if (fn_8003D4C8(event_name, "metal") == 0)
            footstep = SURFACE_METAL;
        else if (fn_8003D4C8(event_name, "water") == 0)
            footstep = SURFACE_WATER;
        else if (fn_8003D4C8(event_name, "mud") == 0)
            footstep = SURFACE_MUD;
        else if (fn_8003D4C8(event_name, "gravel") == 0)
            footstep = SURFACE_GRAVEL;
        else if (fn_8003D4C8(event_name, "sand") == 0)
            footstep = SURFACE_SAND;
        else if (fn_8003D4C8(event_name, "body") == 0)
            footstep = SURFACE_BODY;
        else if (fn_8003D4C8(event_name, "wood") == 0)
            footstep = SURFACE_WOOD;
    } else if (RS_gsysStrlen(event_name) == 0) {
        if (fn_8003D4C8(this->l3d_obj->name, "audio_Stairs") == 0) {
            RS_objectAddType(this, GRP_CHARACTERS); // here it is the stairs
            kind = AUDIO_OBJECT_STAIRS;
        } else if (fn_8003D4C8(this->l3d_obj->name, "audio_areaBox") == 0) {
            kind = AUDIO_OBJECT_AREA_BOX;
        } else {
            kind = AUDIO_OBJECT_AREAS;
        }
    } else {
        kind = AUDIO_OBJECT_ALWAYS;
    }
}

// Updates an audio object for one frame: starts and stops its event. The events that do not wait for the player stop when the level
// ends: RS_gamehubRequestEnd sets what RS_gamehubWasEndRequested returns.
void OBJaudioObject::RS_update()
{
    int old_areas = touched_areas;

    switch (kind) {
    case AUDIO_OBJECT_ALWAYS:
        if (!is_playing && !RS_gamehubWasEndRequested()) {
            RS_setSoundOn(1);
            is_playing = 1;
        }
        if (is_playing && RS_gamehubWasEndRequested()) {
            RS_setSoundOn(0);
            is_playing = 0;
        }
        break;
    case AUDIO_OBJECT_AREA_BOX:
        if (!is_playing && !RS_gamehubWasEndRequested() && !RS_audioIsStartDelayed()) {
            RS_setSoundOn(1);
            is_playing = 1;
        }
        if (is_playing && RS_gamehubWasEndRequested()) {
            RS_setSoundOn(0);
            is_playing = 0;
        }
        break;
    case AUDIO_OBJECT_STAIRS:
    case AUDIO_OBJECT_FOOTSTEP:
        break;
    case AUDIO_OBJECT_AREAS:
        if (player_manager) {
            PLAYER *player = player_manager->RS_getPlayer(0);

            if (player) {
                const Vec3 *place = &player->RS_getTransform()->position;
                const int *areas = l3d_obj->areas;
                int i;

                for (i = 0; i < 10; i++) {
                    L3Dobject *area = RS_l3dFromHandle(areas[i]);

                    if (area) {
                        if (RS_areaContainsPoint(place, area, 1.0f))
                            touched_areas |= 1 << i;
                        else
                            touched_areas &= ~(1 << i);
                    }
                }
                if (old_areas) {
                    if (!touched_areas)
                        RS_onAreasLeft(i);
                } else {
                    if (touched_areas)
                        RS_onAreasEntered(i);
                }
            }
        }
        break;
    }
}

// Whether a place is on the stairs that an audio object stands for: in one of its areas, or at most 1 meter away.
int OBJaudioObject::RS_isOnStairs(const Transform *transform)
{
    OBJaudioObject *object = (OBJaudioObject *)this;

    if (object->kind == AUDIO_OBJECT_STAIRS) {
        const int *areas = object->l3d_obj->areas;

        for (unsigned char i = 0; i < 10; i++) {
            L3Dobject *area = RS_l3dFromHandle(areas[i]);

            if (area && RS_areaContainsPoint(&transform->position, area, 1.0f))
                return 1;
        }
    }
    return 0;
}

OBJaudioObject *OBJaudioObject::RS_create(int type)
{
    return new OBJaudioObject(type);
}

// Removes an audio object, and stops its event.
void OBJaudioObject::RS_delete()
{
    switch (kind) {
    case AUDIO_OBJECT_ALWAYS:
        RS_setSoundOn(0);
        break;
    case AUDIO_OBJECT_AREA_BOX:
        RS_setSoundOn(0);
        break;
    case AUDIO_OBJECT_STAIRS:
    case AUDIO_OBJECT_FOOTSTEP:
    case AUDIO_OBJECT_AREAS:
        break;
    }
    delete this;
}

// The first player has left the last area of an audio object: stops the event that OBJaudioObject::RS_onAreasEntered has started. Returns whether there is one.
int OBJaudioObject::RS_onAreasLeft(unsigned char)
{
    int part;

    if (fn_8003D4C8(l3d_obj->name, "audio_Barracks_War") == 0) {
        RS_eventTurnOffAtObject(*this, "arobj_yavin_barracks_war");
        return 1;
    }
    if (RS_levelHistoryGet(&part, 0) == LEVEL_NUMBER_W_05_FONDOR_SHIPYARDS && part == 1 && RS_gsysStrncmpNoCase(l3d_obj->name, "audio_object", 12) == 0) {
        RS_eventTurnOffAtObject(*this, "aobj_fondor_structure_reverb");
        return 1;
    }
    return 0;
}

// The first player has come into an area of an audio object: starts the event for it. There is one for the war in the barracks on Yavin, once, and one for the
// structure at Fondor (part 1 of its level). Returns whether it has started one.
int OBJaudioObject::RS_onAreasEntered(unsigned char)
{
    int part;

    if (fn_8003D4C8(l3d_obj->name, "audio_Barracks_War") == 0 && !has_barracks_war_played) {
        has_barracks_war_played = 1;
        RS_eventTurnOnAtObject(*this, "arobj_yavin_barracks_war");
        return 1;
    }
    if (RS_levelHistoryGet(&part, 0) == LEVEL_NUMBER_W_05_FONDOR_SHIPYARDS && part == 1 && RS_gsysStrncmpNoCase(l3d_obj->name, "audio_object", 12) == 0) {
        RS_eventTurnOnAtObject(*this, "aobj_fondor_structure_reverb");
        return 1;
    }
    return 0;
}

// How the ground sounds at a place, if it is in one of the areas of an audio object for footsteps, or at most 1 meter away. Returns whether it is.
int OBJaudioObject::RS_getFootstep(Vec3 place, int *footstep)
{
    OBJaudioObject *object = (OBJaudioObject *)this;

    if (object->kind == AUDIO_OBJECT_FOOTSTEP) {
        const int *areas = object->l3d_obj->areas;

        for (unsigned char i = 0; i < 10; i++) {
            L3Dobject *area = RS_l3dFromHandle(areas[i]);

            if (area && RS_areaContainsPoint((const Vec3 *)&place, area, 1.0f)) {
                *footstep = object->footstep;
                return 1;
            }
        }
    }
    return 0;
}

// Starts or stops the event of an audio object.
void OBJaudioObject::RS_setSoundOn(int is_on)
{
    if (is_on)
        RS_eventTurnOnAtObject(*this, event_name);
    else
        RS_eventTurnOffAtObject(*this, event_name);
}
