#include "audio/audio.h"
#include "audio/events.h"
#include "characters/character.h"
#include "collision/model_ray.h"
#include "globals.h"
#include "level_data/level_data.h"
#include "levels/level.h"
#include "models/model.h"
#include "objects/generic_object.h"
#include "objects/object.h"
#include "objects/object_search.h"
#include "objects/object_table.h"
#include "stdlib.h"
#include "tiles/tile_map.h"
#include "levels/level_numbers.h"

// Puts a reverb with these settings into the way of all sounds.
inline void RS_startReverb(SND_AUX_REVERBHI *data, const ReverbEffect &settings)
{
    RS_memClear(data, sizeof(SND_AUX_REVERBHI));
    data->tempDisableFX = 0;
    data->coloration = settings.coloration;
    data->mix = settings.mix;
    data->time = settings.time;
    data->damping = settings.damping;
    data->preDelay = settings.pre_delay;
    data->crosstalk = settings.crosstalk;
    fn_7F65AC90(data);
    sndSetAuxProcessingCallbacks(0, fn_7F65AC34, data, SND_AUX_NOMIDI, 0, 0, 0, SND_AUX_NOMIDI, 0);
}

// Takes over the settings of the level that is played, and switches the reverb on if it has one.
void RS_audioReverbStart(AudioReverb *reverb)
{
    level_reverb_time = current_game->reverb_time;
    level_has_reverb = current_game->has_reverb;
    level_reverb_coloration = current_game->reverb_coloration;
    level_reverb_damping = current_game->reverb_damping;
    level_reverb_mix = current_game->reverb_mix;
    level_reverb_crosstalk = current_game->reverb_crosstalk;
    level_reverb_pre_delay = current_game->reverb_pre_delay;
    if (level_has_reverb) {
        ReverbEffect settings(level_reverb_coloration, level_reverb_mix, level_reverb_time, level_reverb_damping, level_reverb_pre_delay,
                              level_reverb_crosstalk);

        RS_startReverb(&audio_reverb_data, settings);
        reverb->is_off = 0;
    }
}

// Whether the sounds of an event get reverb. If the level has it at all, these do: the steps and the landing of characters, and what is hit; on one level also the
// steps of the AT-ST.
int RS_audioEventHasReverb(const char *event_name)
{
    int part;

    if (current_game->has_reverb) {
        if (!RS_gsysStrncmp(event_name, "footstep", 8) || !RS_gsysStrncmp(event_name, "player_character_landon", 23)
            || !RS_gsysStrncmp(event_name, "object_wood_hitby", 17) || !RS_gsysStrncmp(event_name, "object_metal_hitby", 18)
            || !RS_gsysStrncmp(event_name, "object_glass_hitby", 18) || !RS_gsysStrncmp(event_name, "object_earth_hitby", 18))
            return 1;
        if (RS_levelHistoryGet(&part, 0) == LEVEL_NUMBER_W_04_OMEGA4 && !RS_stringCompareNoCase(event_name, "atst_footstep"))
            return 1;
    }
    return 0;
}

// Finds out what is below a place, for the sounds of the footsteps there. The areas of the level data for that come first, then what stands up to 20 meters below:
// a dead character, an object of the level that one can walk on, or what an object says that it is made of. Else it is what the level has everywhere, but for
// some heights on two levels.
int RS_footstepGetSurface(Vec3 place, int is_player)
{
    int surface = current_game->surface;
    ObjectIterator iterator;

    for (int handle = RS_objectIterFirst(GRP_FOOTSTEPBOX, &iterator); handle != NO_HANDLE; handle = RS_objectIterNext(&iterator)) {
        R3Object *box = RS_handleToObject(handle);
        int box_surface = 0;

        if (static_cast<OBJaudioObject *>(box)->RS_getFootstep(place, &box_surface))
            return box_surface;
    }

    int type = GRP_WALKABLE;
    GroundHit hit;

    if (RS_collideLine(&place, &minus_y_vector, 20.0f, RAY_OBJECTS | RAY_TREES, &hit, &type, 1, 0, 0) && hit.kind == HIT_KIND_OBJECT) {
        R3Object *object = RS_handleToObject(hit.object_handle);
        OBJcharacter *character = dynamic_cast<OBJcharacter *>(object);

        if (character && character->action == CHARACTER_IS_DEAD)
            return SURFACE_BODY;

        GenericStaticAI *thing = dynamic_cast<GenericStaticAI *>(object);

        if (thing) {
            L3DgenericStatic *l3d_obj = (L3DgenericStatic *)thing->RS_getAi()->l3d_obj;

            if (l3d_obj->is_walkable) {
                if (l3d_obj->kind == GENERIC_STATIC_METAL)
                    return SURFACE_METAL;
                if (l3d_obj->kind == GENERIC_STATIC_EARTH)
                    return SURFACE_GRITTY;
                if (l3d_obj->kind == GENERIC_STATIC_WOOD)
                    return SURFACE_WOOD;
                if (l3d_obj->kind == GENERIC_STATIC_WOODEN_FLOOR)
                    return SURFACE_WOOD;
            }
        }

        GenericMovingAI *moving = dynamic_cast<GenericMovingAI *>(object);

        if (moving) {
            L3DgenericMoving *l3d_obj = (L3DgenericMoving *)moving->RS_getAi()->l3d_obj;

            if (l3d_obj->is_walkable) {
                if (l3d_obj->kind == GENERIC_MOVING_EARTH)
                    return SURFACE_GRITTY;
                if (l3d_obj->kind == GENERIC_MOVING_WOOD)
                    return SURFACE_WOOD;
                if (l3d_obj->kind == GENERIC_MOVING_SWIMS)
                    return SURFACE_MUD;
            }
        }

        AUD::ServiceAnswer answer;

        if (object->RS_answerSoundQuestion(AUD::SOUND_QUESTION_MATERIAL, &answer)) {
            switch (answer.material) {
            case SOUND_MATERIAL_METAL:
                return SURFACE_METAL;
            case SOUND_MATERIAL_WOOD:
                return SURFACE_GROUND;
            case SOUND_MATERIAL_EARTH:
                return SURFACE_GRITTY;
            case SOUND_MATERIAL_WATER:
                return SURFACE_WATER;
            case SOUND_MATERIAL_GLASS:
                return SURFACE_GROUND;
            case SOUND_MATERIAL_FLESH:
                return SURFACE_MUD;
            }
        }
    }

    int part;

    switch (RS_levelHistoryGet(&part, 0)) {
    case LEVEL_NUMBER_W_02_EP2:
        if (part == 1 && place.u.values[1] > -158.0f)
            surface = SURFACE_GRITTY;
        break;
    case LEVEL_NUMBER_TRAINING:
        if (part == 0 && place.u.values[1] > 128.0 && place.u.values[1] < 135.0f)
            surface = SURFACE_GRITTY;
        if (part == 2 && place.u.values[1] > 156.0f)
            surface = SURFACE_GRITTY;
        break;
    }
    return surface;
}

// Plays the sound of a footstep for what is below a place: there are other sounds for the player's own character, for troopers and for walking and running, and some
// for stairs. In the cutscenes of the hangars there is none, and it returns 0.
int RS_footstepPlay(const Transform *place, int is_player, int is_trooper, int is_walking)
{
    int level = RS_levelHistoryGet(0, 0);

    if (level >= LEVEL_NUMBER_HANGAR_CALAMARI && level <= LEVEL_NUMBER_HANGAR_YAVIN && RS_csServicesIsPlaying(&current_game->cutscenes))
        return 0;

    unsigned char surface = RS_footstepGetSurface(place->position, is_player);

    if (!is_player) {
        if (is_walking) {
            if (!is_trooper) {
                switch (surface) {
                case SURFACE_GRASS:
                    RS_eventPlayAtPlace(place, "footstep_nonplayer_walk_grass");
                    break;
                case SURFACE_DIRT:
                    RS_eventPlayAtPlace(place, "footstep_nonplayer_walk_dirt");
                    break;
                case SURFACE_SNOW:
                    RS_eventPlayAtPlace(place, "footstep_nonplayer_walk_snow");
                    break;
                case SURFACE_GROUND:
                    if (RS_isOnStairs(place))
                        RS_eventPlayAtPlace(place, "footstep_nonplayer_walk_stairs_ground");
                    else
                        RS_eventPlayAtPlace(place, "footstep_nonplayer_walk_ground");
                    break;
                case SURFACE_GRITTY:
                    if (RS_isOnStairs(place))
                        RS_eventPlayAtPlace(place, "footstep_nonplayer_walk_stairs_gritty");
                    else
                        RS_eventPlayAtPlace(place, "footstep_nonplayer_walk_gritty");
                    break;
                case SURFACE_METAL:
                    if (RS_isOnStairs(place))
                        RS_eventPlayAtPlace(place, "footstep_nonplayer_walk_stairs_metal");
                    else
                        RS_eventPlayAtPlace(place, "footstep_nonplayer_walk_metal");
                    break;
                case SURFACE_WATER:
                    RS_eventPlayAtPlace(place, "footstep_nonplayer_walk_water");
                    break;
                case SURFACE_MUD:
                    RS_eventPlayAtPlace(place, "footstep_nonplayer_walk_mud");
                    break;
                case SURFACE_GRAVEL:
                    RS_eventPlayAtPlace(place, "footstep_nonplayer_walk_gravel");
                    break;
                case SURFACE_BODY:
                    RS_eventPlayAtPlace(place, "footstep_generic_walk_body");
                    break;
                case SURFACE_WOOD:
                    RS_eventPlayAtPlace(place, "footsteps_generic_walk_wood"); // the other places have "footstep_generic_walk_wood"
                    break;
                }
            } else {
                switch (surface) {
                case SURFACE_GRASS:
                    RS_eventPlayAtPlace(place, "footstep_nonplayer_trooper_walk_grass");
                    break;
                case SURFACE_DIRT:
                    RS_eventPlayAtPlace(place, "footstep_nonplayer_trooper_walk_dirt");
                    break;
                case SURFACE_SNOW:
                    RS_eventPlayAtPlace(place, "footstep_nonplayer_trooper_walk_snow");
                    break;
                case SURFACE_GROUND:
                    RS_eventPlayAtPlace(place, "footstep_nonplayer_trooper_walk_ground");
                    break;
                case SURFACE_GRITTY:
                    RS_eventPlayAtPlace(place, "footstep_nonplayer_trooper_walk_gritty");
                    break;
                case SURFACE_METAL:
                    RS_eventPlayAtPlace(place, "footstep_nonplayer_trooper_walk_metal");
                    break;
                case SURFACE_WATER:
                    RS_eventPlayAtPlace(place, "footstep_nonplayer_trooper_walk_water");
                    break;
                case SURFACE_MUD:
                    RS_eventPlayAtPlace(place, "footstep_nonplayer_trooper_walk_mud");
                    break;
                case SURFACE_GRAVEL:
                    RS_eventPlayAtPlace(place, "footstep_nonplayer_trooper_walk_gravel");
                    break;
                case SURFACE_BODY:
                    RS_eventPlayAtPlace(place, "footstep_generic_walk_body");
                    break;
                case SURFACE_WOOD:
                    RS_eventPlayAtPlace(place, "footstep_generic_walk_wood");
                    break;
                }
            }
        } else {
            if (!is_trooper) {
                switch (surface) {
                case SURFACE_GRASS:
                    RS_eventPlayAtPlace(place, "footstep_nonplayer_run_grass");
                    break;
                case SURFACE_DIRT:
                    RS_eventPlayAtPlace(place, "footstep_nonplayer_run_dirt");
                    break;
                case SURFACE_SNOW:
                    RS_eventPlayAtPlace(place, "footstep_nonplayer_run_snow");
                    break;
                case SURFACE_GROUND:
                    if (RS_isOnStairs(place))
                        RS_eventPlayAtPlace(place, "footstep_nonplayer_run_stairs_ground");
                    else
                        RS_eventPlayAtPlace(place, "footstep_nonplayer_run_ground");
                    break;
                case SURFACE_GRITTY:
                    if (RS_isOnStairs(place))
                        RS_eventPlayAtPlace(place, "footstep_nonplayer_run_stairs_gritty");
                    else
                        RS_eventPlayAtPlace(place, "footstep_nonplayer_run_gritty");
                    break;
                case SURFACE_METAL:
                    if (RS_isOnStairs(place))
                        RS_eventPlayAtPlace(place, "footstep_nonplayer_run_stairs_metal");
                    else
                        RS_eventPlayAtPlace(place, "footstep_nonplayer_run_metal");
                    break;
                case SURFACE_WATER:
                    RS_eventPlayAtPlace(place, "footstep_nonplayer_run_water");
                    break;
                case SURFACE_MUD:
                    RS_eventPlayAtPlace(place, "footstep_nonplayer_run_mud");
                    break;
                case SURFACE_GRAVEL:
                    RS_eventPlayAtPlace(place, "footstep_nonplayer_run_gravel");
                    break;
                case SURFACE_BODY:
                    RS_eventPlayAtPlace(place, "footstep_generic_run_body");
                    break;
                case SURFACE_WOOD:
                    RS_eventPlayAtPlace(place, "footstep_generic_run_wood");
                    break;
                }
            } else {
                switch (surface) {
                case SURFACE_GRASS:
                    RS_eventPlayAtPlace(place, "footstep_nonplayer_trooper_run_grass");
                    break;
                case SURFACE_DIRT:
                    RS_eventPlayAtPlace(place, "footstep_nonplayer_trooper_run_dirt");
                    break;
                case SURFACE_SNOW:
                    RS_eventPlayAtPlace(place, "footstep_nonplayer_trooper_run_snow");
                    break;
                case SURFACE_GROUND:
                    RS_eventPlayAtPlace(place, "footstep_nonplayer_trooper_run_ground");
                    break;
                case SURFACE_GRITTY:
                    RS_eventPlayAtPlace(place, "footstep_nonplayer_trooper_run_gritty");
                    break;
                case SURFACE_METAL:
                    RS_eventPlayAtPlace(place, "footstep_nonplayer_trooper_run_metal");
                    break;
                case SURFACE_WATER:
                    RS_eventPlayAtPlace(place, "footstep_nonplayer_trooper_run_water");
                    break;
                case SURFACE_MUD:
                    RS_eventPlayAtPlace(place, "footstep_nonplayer_trooper_run_mud");
                    break;
                case SURFACE_GRAVEL:
                    RS_eventPlayAtPlace(place, "footstep_nonplayer_trooper_run_gravel");
                    break;
                case SURFACE_BODY:
                    RS_eventPlayAtPlace(place, "footstep_generic_run_body");
                    break;
                case SURFACE_WOOD:
                    RS_eventPlayAtPlace(place, "footstep_generic_run_wood");
                    break;
                }
            }
        }
    } else {
        if (is_walking) {
            if (!is_trooper) {
                switch (surface) {
                case SURFACE_GRASS:
                    RS_eventPlayAtPlace(place, "footstep_player_walk_grass");
                    break;
                case SURFACE_DIRT:
                    RS_eventPlayAtPlace(place, "footstep_player_walk_dirt");
                    break;
                case SURFACE_SNOW:
                    RS_eventPlayAtPlace(place, "footstep_player_walk_snow");
                    break;
                case SURFACE_GROUND:
                    if (RS_isOnStairs(place))
                        RS_eventPlayAtPlace(place, "footstep_player_walk_stairs_ground");
                    else
                        RS_eventPlayAtPlace(place, "footstep_player_walk_ground");
                    break;
                case SURFACE_GRITTY:
                    if (RS_isOnStairs(place))
                        RS_eventPlayAtPlace(place, "footstep_player_walk_stairs_gritty");
                    else
                        RS_eventPlayAtPlace(place, "footstep_player_walk_gritty");
                    break;
                case SURFACE_METAL:
                    if (RS_isOnStairs(place))
                        RS_eventPlayAtPlace(place, "footstep_player_walk_stairs_metal");
                    else
                        RS_eventPlayAtPlace(place, "footstep_player_walk_metal");
                    break;
                case SURFACE_WATER:
                    RS_eventPlayAtPlace(place, "footstep_player_walk_water");
                    break;
                case SURFACE_MUD:
                    RS_eventPlayAtPlace(place, "footstep_player_walk_mud");
                    break;
                case SURFACE_GRAVEL:
                    RS_eventPlayAtPlace(place, "footstep_player_walk_gravel");
                    break;
                case SURFACE_BODY:
                    RS_eventPlayAtPlace(place, "footstep_generic_walk_body");
                    break;
                case SURFACE_WOOD:
                    RS_eventPlayAtPlace(place, "footstep_generic_walk_wood");
                    break;
                }
            } else {
                switch (surface) {
                case SURFACE_GRASS:
                    RS_eventPlayAtPlace(place, "footstep_player_trooper_walk_grass");
                    break;
                case SURFACE_DIRT:
                    RS_eventPlayAtPlace(place, "footstep_player_trooper_walk_dirt");
                    break;
                case SURFACE_SNOW:
                    RS_eventPlayAtPlace(place, "footstep_player_trooper_walk_snow");
                    break;
                case SURFACE_GROUND:
                    if (RS_isOnStairs(place))
                        RS_eventPlayAtPlace(place, "footstep_player_trooper_walk_stairs_ground");
                    else
                        RS_eventPlayAtPlace(place, "footstep_player_trooper_walk_ground");
                    break;
                case SURFACE_GRITTY:
                    if (RS_isOnStairs(place))
                        RS_eventPlayAtPlace(place, "footstep_player_trooper_walk_stairs_gritty");
                    else
                        RS_eventPlayAtPlace(place, "footstep_player_trooper_walk_gritty");
                    break;
                case SURFACE_METAL:
                    if (RS_isOnStairs(place))
                        RS_eventPlayAtPlace(place, "footstep_player_trooper_walk_stairs_metal");
                    else
                        RS_eventPlayAtPlace(place, "footstep_player_trooper_walk_metal");
                    break;
                case SURFACE_WATER:
                    RS_eventPlayAtPlace(place, "footstep_player_trooper_walk_water");
                    break;
                case SURFACE_MUD:
                    RS_eventPlayAtPlace(place, "footstep_player_trooper_walk_mud");
                    break;
                case SURFACE_GRAVEL:
                    RS_eventPlayAtPlace(place, "footstep_player_trooper_walk_gravel");
                    break;
                case SURFACE_BODY:
                    RS_eventPlayAtPlace(place, "footstep_generic_walk_body");
                    break;
                case SURFACE_WOOD:
                    RS_eventPlayAtPlace(place, "footstep_generic_walk_wood");
                    break;
                }
            }
        } else {
            if (!is_trooper) {
                switch (surface) {
                case SURFACE_GRASS:
                    RS_eventPlayAtPlace(place, "footstep_player_run_grass");
                    break;
                case SURFACE_DIRT:
                    RS_eventPlayAtPlace(place, "footstep_player_run_dirt");
                    break;
                case SURFACE_SNOW:
                    RS_eventPlayAtPlace(place, "footstep_player_run_snow");
                    break;
                case SURFACE_GROUND:
                    if (RS_isOnStairs(place))
                        RS_eventPlayAtPlace(place, "footstep_player_run_stairs_ground");
                    else
                        RS_eventPlayAtPlace(place, "footstep_player_run_ground");
                    break;
                case SURFACE_GRITTY:
                    if (RS_isOnStairs(place))
                        RS_eventPlayAtPlace(place, "footstep_player_run_stairs_gritty");
                    else
                        RS_eventPlayAtPlace(place, "footstep_player_run_gritty");
                    break;
                case SURFACE_METAL:
                    if (RS_isOnStairs(place))
                        RS_eventPlayAtPlace(place, "footstep_player_run_stairs_metal");
                    else
                        RS_eventPlayAtPlace(place, "footstep_player_run_metal");
                    break;
                case SURFACE_WATER:
                    RS_eventPlayAtPlace(place, "footstep_player_run_water");
                    break;
                case SURFACE_MUD:
                    RS_eventPlayAtPlace(place, "footstep_player_run_mud");
                    break;
                case SURFACE_GRAVEL:
                    RS_eventPlayAtPlace(place, "footstep_player_run_gravel");
                    break;
                case SURFACE_BODY:
                    RS_eventPlayAtPlace(place, "footstep_generic_run_body");
                    break;
                case SURFACE_WOOD:
                    RS_eventPlayAtPlace(place, "footstep_generic_run_wood");
                    break;
                }
            } else {
                switch (surface) {
                case SURFACE_GRASS:
                    RS_eventPlayAtPlace(place, "footstep_player_trooper_run_grass");
                    break;
                case SURFACE_DIRT:
                    RS_eventPlayAtPlace(place, "footstep_player_trooper_run_dirt");
                    break;
                case SURFACE_SNOW:
                    RS_eventPlayAtPlace(place, "footstep_player_trooper_run_snow");
                    break;
                case SURFACE_GROUND:
                    if (RS_isOnStairs(place))
                        RS_eventPlayAtPlace(place, "footstep_player_trooper_run_stairs_ground");
                    else
                        RS_eventPlayAtPlace(place, "footstep_player_trooper_run_ground");
                    break;
                case SURFACE_GRITTY:
                    if (RS_isOnStairs(place))
                        RS_eventPlayAtPlace(place, "footstep_player_trooper_run_stairs_gritty");
                    else
                        RS_eventPlayAtPlace(place, "footstep_player_trooper_run_gritty");
                    break;
                case SURFACE_METAL:
                    if (RS_isOnStairs(place))
                        RS_eventPlayAtPlace(place, "footstep_player_trooper_run_stairs_metal");
                    else
                        RS_eventPlayAtPlace(place, "footstep_player_trooper_run_metal");
                    break;
                case SURFACE_WATER:
                    RS_eventPlayAtPlace(place, "footstep_player_trooper_run_water");
                    break;
                case SURFACE_MUD:
                    RS_eventPlayAtPlace(place, "footstep_player_trooper_run_mud");
                    break;
                case SURFACE_GRAVEL:
                    RS_eventPlayAtPlace(place, "footstep_player_trooper_run_gravel");
                    break;
                case SURFACE_BODY:
                    RS_eventPlayAtPlace(place, "footstep_generic_run_body");
                    break;
                case SURFACE_WOOD:
                    RS_eventPlayAtPlace(place, "footstep_generic_run_wood");
                    break;
                }
            }
        }
    }
    return 1;
}

// Makes audio_reverb.
void RS_audioReverbCreate()
{
    RS_audioReverbInit(new AudioReverb);
}

// Keeps a new AudioReverb as audio_reverb.
AudioReverb *RS_audioReverbInit(AudioReverb *reverb)
{
    audio_reverb = reverb;
    return reverb;
}

// Sets lbl_800A1270. Only cutscenes do: to 0, or back to what it was. It is 0 at the start, so it always stays that.
void fn_7F5C76A4(int value)
{
    lbl_800A1270 = value;
}

// Returns lbl_800A1270, which a cutscene keeps to put it back.
unsigned char fn_7F5C76AC()
{
    return lbl_800A1270;
}

// Switches audio_reverb on, if there is one.
void RS_levelReverbStart()
{
    if (audio_reverb)
        RS_audioReverbStart(audio_reverb);
}

// Switches audio_reverb off, if there is one.
void RS_levelReverbStop()
{
    if (audio_reverb)
        RS_audioReverbStop(audio_reverb);
}

// Takes the reverb out of the way of the sounds again.
inline void RS_stopReverb(SND_AUX_REVERBHI *data)
{
    sndSetAuxProcessingCallbacks(0, 0, 0, SND_AUX_NOMIDI, 0, 0, 0, SND_AUX_NOMIDI, 0);
    fn_7F65ACD0(data);
}

// Switches the reverb off, if the level has one.
void RS_audioReverbStop(AudioReverb *reverb)
{
    if (current_game->has_reverb) {
        reverb->is_off = 1;
        RS_stopReverb(&audio_reverb_data);
    }
}

// Whether a place is on stairs.
int RS_footstepIsOnStairs(const Transform *place)
{
    return RS_isOnStairs(place);
}
