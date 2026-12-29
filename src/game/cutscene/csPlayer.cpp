// The classes CSObjServices and CSPlayer.

class type_info;
#pragma implementation "CSObjServices"
#pragma implementation "CSPlayer"

#include "arcade/arcade.h"
#include "audio/audio.h"
#include "audio/level_audio.h"
#include "audio/music.h"
#include "audio/narrator.h"
#include "cutscene/cutscene.h"
#include "cutscene/cutscene_create.h"
#include "cutscene/cutscene_playback.h"
#include "cutscene/cutscene_sounds.h"
#include "data/data_manager.h"
#include "globals.h"
#include "graphics/image.h"
#include "graphics/view.h"
#include "graphics/viewport.h"
#include "graphics_library.h"
#include "hud/hud.h"
#include "hud/pause.h"
#include "hud/pause_memory.h"
#include "landscape/landscape.h"
#include "level_data/level_data.h"
#include "levels/level.h"
#include "main/saved_game.h"
#include "models/model.h"
#include "movie/video.h"
#include "objects/object.h"
#include "objects/object_table.h"
#include "player/player.h"
#include "portals/portals.h"
#include "shading/light_set.h"
#include "shading/movie_screen.h"
#include "shading/projected_light.h"
#include "shading/scattering.h"
#include "shading/tev.h"
#include "sky/sky.h"
#include "stdlib.h"
#include "tiles/tile_map.h"
#include "vegetation/vegetation.h"

#define CUTSCENE_FRAME_RATE 24.0f

// Makes memory free for a cutscene.
//
// size: for the main heap. The sizes below 0 are for heaps of the cutscene: screen_size from the memory of the targeting displays, frame_size from that for the
// graphics chip.
CSMemory::CSMemory(int size, int screen_size, int frame_size, int unk_r7)
{
    if (frame_size < 0) {
        unsigned int count = -frame_size;

        frame_region.start = RS_frameMemoryTakeEnd(frame_memory, count);
        frame_region.next = (char *)frame_region.start;
        if (frame_region.start) {
            frame_region.size = count;
            frame_region.free = count;
        } else {
            frame_region.size = 0;
            frame_region.free = 0;
        }
    } else {
        frame_region.start = 0;
        frame_region.next = 0;
        frame_region.size = 0;
        frame_region.free = 0;
    }
    if (screen_size < 0) {
        unsigned int count = -screen_size;

        RS_targetDisplaysFreePictures(&target_display_switch);
        screen_region.start = RS_gfxFifoTakeMemory(count);
        screen_region.next = (char *)screen_region.start;
        if (screen_region.start) {
            screen_region.size = count;
            screen_region.free = count;
        } else {
            screen_region.size = 0;
            screen_region.free = 0;
        }
    } else {
        screen_region.start = 0;
        screen_region.next = 0;
        screen_region.size = 0;
        screen_region.free = 0;
    }
    is_allocated[0] = is_allocated[1] = 0;
    blocks[0] = blocks[1] = 0;
    if (size > 0) {
        unsigned int block;

        if (frame_region.size <= size) {
            blocks[0] = frame_region.start;
            block_sizes[0] = frame_region.size;
            size -= frame_region.size;
            frame_region.next = 0;
            frame_region.free = 0;
            block = 1;
        } else if (screen_region.size <= size) {
            blocks[0] = screen_region.start;
            block_sizes[0] = screen_region.size;
            size -= screen_region.size;
            screen_region.next = 0;
            screen_region.free = 0;
            block = 1;
        } else {
            block = 0;
        }
        if (size > 0) {
            if (frame_region.free >= size) {
                blocks[block] = frame_region.next;
                block_sizes[block] = size;
                frame_region.free -= size;
                if (frame_region.free)
                    frame_region.next += size;
                else
                    frame_region.next = 0;
            } else if (screen_region.free >= size) {
                blocks[block] = screen_region.next;
                block_sizes[block] = size;
                screen_region.free -= size;
                if (screen_region.free)
                    screen_region.next += size;
                else
                    screen_region.next = 0;
            } else {
                blocks[block] = RS_memAlloc(size, 6);
                if (blocks[block]) {
                    block_sizes[block] = size;
                    is_allocated[block] = 1;
                }
            }
        }
        for (block = 0; block < 2; block++) {
            if (blocks[block])
                RS_vmAddPool(blocks[block], block_sizes[block]);
        }
    }
    heap_count = 0;
    if (frame_region.free)
        RS_heapCreate(&heaps[heap_count++], frame_region.next, frame_region.free, 1);
    if (screen_region.free)
        RS_heapCreate(&heaps[heap_count++], screen_region.next, screen_region.free, 1);
    old_max_vertices = unk_r7 ? RS_landscapeSetMaxVertices(unk_r7) : 0;
}

// Gives the memory back that a cutscene had.
CSMemory::~CSMemory()
{
    for (unsigned int i = 0; i < heap_count; i++)
        RS_heapRemove(heaps[i]);
    for (unsigned int block = 0; block < 2; block++) {
        if (blocks[block]) {
            RS_vmRemovePool(blocks[block]);
            if (is_allocated[block])
                RS_memFree(blocks[block]);
        }
    }
    if (screen_region.start) {
        DCInvalidateRange(screen_region.start, screen_region.size);
        RS_gfxFifoGiveBackMemory(screen_region.start);
    }
    if (frame_region.start) {
        DCInvalidateRange(frame_region.start, frame_region.size);
        RS_frameMemoryGiveBackEnd(frame_memory, frame_region.start);
    }
    if (old_max_vertices)
        RS_landscapeSetMaxVertices(old_max_vertices);
}

// The two flags are those of CSPlayer.
static inline void RS_startCraftNodes(CSCraftNodes *craft_nodes, int is_ep2_scene, int is_death_star_scene)
{
    craft_nodes->is_filled = 0;
    craft_nodes->unk_bit_1 = 0;
    craft_nodes->unk_bit_2 = is_ep2_scene;
    craft_nodes->uses_hangar_name = is_death_star_scene;
    RS_csCraftNodesClear(craft_nodes);
}

// Returns which player's craft has this name, or 0.
static inline int RS_getCraftPlayer(const char *texts, const CSActorInfo *info)
{
    int player = 0;
    static int prefix_length = RS_gsysStrlen(player_craft_prefix);
    const char *actor_name = texts + info->name;
    int length = prefix_length;

    if (!RS_gsysStrncmpNoCase(player_craft_prefix, actor_name, length))
        player = texts[info->name + length] - '1';
    return player;
}

// Describes the object that an actor needs. The two names are for the craft of a player; else they are 0.
static inline CSObjectInfo RS_getObjectInfo(const CSActorInfo *info, const char *texts, const char *model_name, const char *type_name)
{
    CSObjectInfo object_info;

    object_info.model_name = model_name && *model_name ? model_name : texts + info->model_name;
    object_info.animation_name = info->animation_name != -1 ? texts + info->animation_name : 0;
    object_info.loop_count = info->unk_14;
    object_info.speed = info->speed;
    object_info.start = info->start;
    object_info.has_parts = info->part_count ? 1 : 0;
    object_info.type_name = type_name && *type_name ? type_name : texts + info->kind_name;
    object_info.actor_type = texts + info->type_name;
    object_info.l3d_name = texts + info->name;
    return object_info;
}

// The same for both names of an object.
static inline void RS_setNames(const char *&type_name, const char *&model_name, const char *name)
{
    type_name = name;
    model_name = name;
}

extern "C" {

// Loads a cutscene and starts it: notes how the game looks now, makes the model whose animation moves everything, the actors, the events, the sounds and the
// cameras.
//
// sender: for both scripts, which can be 0.
void RS_csPlayerLoad(CSPlayer *cutscene, const char *name, const void *start_script, const void *end_script, L3Dobject *sender)
{
    int has_range;
    unsigned int i;

    RS_gamehubSetStopped(1);
    RS_movieShadersStopMovie();
    cutscene->settings = new CSSavedSettings;
    if (!cutscene->settings)
        return;

    cutscene->settings->was_in_space = current_game->in_space;
    cutscene->settings->had_gravity = current_game->has_gravity;
    cutscene->settings->near_distance = RS_viewGet(0)->camera->near_distance;
    cutscene->settings->far_distance = RS_viewGet(0)->camera->far_distance;
    cutscene->settings->has_light_scattering = RS_scatteringIsOn();
    cutscene->settings->fog_type = current_game->viewport_fog_type;
    cutscene->settings->fog_start = current_game->viewport_fog_start;
    cutscene->settings->fog_end = current_game->viewport_fog_end;
    cutscene->settings->fog_color = current_game->viewport_fog_color;
    cutscene->settings->has_new_fog = 0;

    LightSet *light_set = RS_lightSetGet(1);

    if (light_set)
        cutscene->settings->light_set_flags = light_set->flags;
    RS_aiSharedCutsceneBegin(&ai_shared, &cutscene->settings->unk_2c);

    cutscene->end_script = end_script;
    cutscene->sender = sender;
    if (start_script)
        RS_scriptRun(start_script, 1, sender, sender);
    RS_csServicesHideObjects(cutscene);
    has_range = 0;
    RS_csPlayerSetObjectsInvulnerable(cutscene, 1);
    RS_playerManagerSetPaused(player_manager, 1);
    RS_fxExplosionsRemoveAll();
    RS_fxSmokePuffsRemoveAll();
    RS_fxSparksRemoveAll();
    RS_laserShotsRemoveAll();
    RS_ionRearFXRemoveAll();

    char file_name[128];

    RS_gsysStrcpy(file_name, name);
    RS_gsysStrcat(file_name, "_cs");
    cutscene->scene = (CSScene *)RS_textureFind(file_name, 0);
    RS_gsysStrcpy(file_name, name);
    RS_gsysStrcat(file_name, "_nm");
    cutscene->named_nodes = (NamedNodes *)RS_textureFind(file_name, 0);

    cutscene->model = RS_modelInstanceCreate(name, 0, 0, 0);
    RS_modelInstanceSetFlags(cutscene->model, INSTANCE_FLAG_IN_VIEW);

    AnimClip *clip = RS_simaFindAnimation(cutscene->model);

    RS_modelInstancePrepareClip(cutscene->model, clip, &cutscene->range);
    RS_modelInstanceStartClip(cutscene->model, &cutscene->range, 0);

    AnimState *animation = RS_modelInstanceGetAnimation(cutscene->model);

    if (cutscene->named_nodes) {
        has_range = 1;

        float start = RS_getPlayFrame(cutscene->named_nodes, animation, "start", cutscene->range.first_frame);
        float first = start;
        float end = RS_getPlayFrame(cutscene->named_nodes, animation, "end", cutscene->range.last_frame);
        float preroll = RS_getPlayFrame(cutscene->named_nodes, animation, "prerollstart", start);

        if (start > preroll) {
            cutscene->start_time = start;
            first = preroll;
        } else {
            cutscene->start_time = cutscene->range.first_frame;
        }
        if (cutscene->range.first_frame < first)
            cutscene->range.first_frame = first;
        if (cutscene->range.last_frame > end)
            cutscene->range.last_frame = end;
    }

    cutscene->time = cutscene->range.first_frame;
    cutscene->usual_brightness = 1.0f;
    cutscene->brightness = 1.0f;
    current_game->is_cutscene_preroll = cutscene->time < cutscene->start_time;
    RS_modelInstanceSetTrackFrame(cutscene->model, 0, cutscene->time);
    RS_modelInstanceUpdatePose(cutscene->model);

    ModelParts parts;
    CSCraftNodes craft_nodes;

    RS_modelInstanceGetParts(cutscene->model, &parts);
    RS_startCraftNodes(&craft_nodes, cutscene->unk_bit_8, cutscene->unk_bit_9);
    RS_csCraftNodesFind(&craft_nodes, parts.named_nodes);

    if (cutscene->scene->actor_count) {
        cutscene->actors = new CSRTObjReference[cutscene->scene->actor_count];
        for (i = 0; i < cutscene->scene->actor_count; i++) {
            const CSActorInfo *info = cutscene->scene->RS_getActor(i);
            const char *texts = cutscene->scene->RS_getTexts();
            const char *type_name;
            const char *model_name;
            int node;

            RS_setNames(type_name, model_name, 0);
            node = -1;
            if (!fn_8003D4C8("player", texts + info->type_name)) {
                int player = RS_getCraftPlayer(texts, info);
                int model_index = craft_nodes.uses_hangar_name ? 2 : 1;
                int type_index = craft_nodes.uses_hangar_name ? 2 : 0;

                model_name = cutscene_craft_names[player_manager->entries[player].player->type].names[model_index];
                type_name = cutscene_craft_names[player_manager->entries[player].player->type].names[type_index];
                if (craft_nodes.is_filled)
                    node = craft_nodes.nodes[0][craft_nodes.next++];
            }

            CSObjectInfo object_info = RS_getObjectInfo(info, texts, model_name, type_name);
            float start;
            float end;

            cutscene->actors[i].node = node;
            RS_csActorCreateObject(&cutscene->actors[i], info, texts, &object_info, &start, &end);
            if (!has_range && info->animation_name != -1) {
                if (cutscene->range.first_frame > start)
                    cutscene->range.first_frame = start;
                if (cutscene->range.last_frame < end)
                    cutscene->range.last_frame = end;
            }
        }
    } else {
        cutscene->actors = 0;
    }

    cutscene->uses_clip = 1;
    cutscene->old_sky_draw_mode = (unsigned char)current_game->sky_draw_mode;
    cutscene->is_quiet = 0;
    cutscene->old_light_scattering = current_game->light_scattering;
    cutscene->events = RS_animGetEvents(animation, &cutscene->event_count);
    if (cutscene->event_count) {
        cutscene->channels = new CSRTChannel[cutscene->event_count];
        for (i = 0; i < cutscene->event_count; i++)
            RS_csrtChannelInit(&cutscene->channels[i], &cutscene->events[i], cutscene->time, cutscene, cutscene->actors, cutscene->scene->actor_count,
                RS_animGetEventTexts(animation) + cutscene->events[i].name_offset);
    } else {
        cutscene->channels = 0;
    }
    cutscene->sounds = RS_cutsceneSoundsFind(cutscene->name);
    RS_csPlayerInitCameras(cutscene);
    static const int quiet_speakers[4] = {5, 1, 2, 0}; // these say nothing while a cutscene plays
    RS_speechSetMuted(quiet_speakers, 4);
    RS_pausableSoundsSetVoicesQuiet(1);
    RS_csPlayerSetAmbience(cutscene, 1);
    cutscene->settings->unk_0 = fn_7F5C76AC();
    cutscene->had_light_scattering = RS_scatteringIsOn();
    cutscene->music = 0;
    cutscene->has_scroller = 0;
    cutscene->is_skipped = 0;
    cutscene->ends_with_movie = 0;
}

}

// Destructor of a cutscene: the game looks as before again.
CSPlayer::~CSPlayer()
{
    is_list_locked = 1;
    usual_brightness = RS_screenGet()->brightness;
    RS_cutsceneSoundsStop(sounds);
    delete[] channels;
    RS_vegetationRestoreTreeDensity();
    delete[] actors;
    RS_modelInstanceRemove(model);
    RS_fxExplosionsRemoveAll();
    RS_fxSmokePuffsRemoveAll();
    RS_fxSparksRemoveAll();
    RS_laserShotsRemoveAll();
    RS_ionRearFXRemoveAll();
    RS_csPlayerFreeCameras(this);
    RS_csPlayerSetObjectsInvulnerable(this, 0);
    RS_csServicesShowObjects(this);
    RS_playerManagerSetPaused(player_manager, 0);
    current_game->is_cutscene_preroll = 0;

    if (!uses_clip) { // the world was not drawn
        RS_tilesSetViewportVisible(0, 1);
        RS_landscapeSetViewportVisible(0, 1);
        RS_vegetationSetViewportVisible(0, 1);
        RS_vegTypesSetHidden(0);
        RS_portalsSetEnabled(1);
        RS_rainTurnOn();

        LightList *lights = RS_worldLightsGetList();

        RS_scatteringSetOn(settings->has_light_scattering);
        if (lights)
            lights->is_off = 0;

        HARVEYS *harveys = dynamic_cast<HARVEYS *>(current_level);

        if (harveys)
            harveys->RS_setBattleOn(1);
        RS_lightningSetOn(1);
        RS_getLevelAudio()->RS_startAmbience();
    }

    current_game->light_scattering = old_light_scattering;
    game_hud.is_hidden = 0;
    current_game->sky_draw_mode = old_sky_draw_mode;
    RS_speechQueueRemoveSpeaker(3);
    RS_speechStopSpeaker(3);
    RS_speechSetMuted(0, 0);
    RS_musicCutscenesStop();
    fn_7F5C76A4(settings->unk_0);
    RS_pausableSoundsSetVoicesQuiet(0);
    RS_scatteringSetOn(had_light_scattering);
    RS_gamehubSetStopped(0);
    RS_gameSetCutsceneDone(0);
    if (music)
        RS_memFree(music);
    RS_gameSetCutsceneBrightness(1.0f);
    current_game->in_space = settings->was_in_space;
    current_game->has_gravity = settings->had_gravity;
    RS_aiSharedCutsceneEnd(&ai_shared, settings->unk_2c);
    if (settings->has_new_fog)
        RS_viewportPopFog(RS_viewGet(0)->viewport);
    RS_cameraSetClip(RS_viewGet(0)->camera, settings->near_distance, settings->far_distance);

    LightSet *light_set = RS_lightSetGet(1);

    if (light_set)
        light_set->flags = settings->light_set_flags;
    delete settings;
    RS_csPlayerEnd(this);
    RS_saveSetCutsceneSeen(&current_saved_game, scene_number);
    if (end_script)
        RS_scriptRun(end_script, 1, sender, sender);

    if (player_manager) {
        for (unsigned int i = 0; i < player_manager->RS_getCount(); i++) {
            PLAYER *player = player_manager->entries[i].player;

            if (player) {
                Vec3 position = player->RS_getTransform()->position;

                RS_landscapeCacheUpdate(i, &position);
            }
        }
    }
}

// Goes on with a cutscene for one frame: poses its model, moves the actors, sends the events, sets the cameras and looks whether a player skips it.
// Returns 0 when it is over.
int RS_csPlayerUpdate(CSPlayer *cutscene, float seconds)
{
    unsigned int i;

    current_game->is_cutscene_preroll = cutscene->time < cutscene->start_time;
    RS_modelInstanceSetTrackFrame(cutscene->model, 0, cutscene->time);
    RS_modelInstanceUpdatePose(cutscene->model);

    AnimState *model = RS_modelInstanceGetAnimation(cutscene->model);

    for (i = 0; i < cutscene->scene->actor_count; i++)
        RS_csActorUpdate(&cutscene->actors[i], model, cutscene->model, seconds);
    RS_objectUpdateAllOfType(GRP_CUTSCENE_CHILD_OBJ, seconds);
    for (i = 0; i < cutscene->event_count; i++)
        RS_csrtChannelUpdate(&cutscene->channels[i], cutscene->time, seconds);
    RS_cutsceneSoundsUpdate(cutscene->sounds, cutscene->time);
    RS_csPlayerUpdateCamera(cutscene);
    if (cutscene->camera_sets) {
        const CSCameraSetInfo *sets = cutscene->camera_header->RS_getSets(cutscene->scene);

        for (i = 0; i < sets->set_count; i++)
            RS_csPlayerUpdateSceneLight(&cutscene->camera_sets[i], seconds);
    }

    // The model is already put to where it will be in the next frame.
    float next_time = cutscene->time + seconds * CUTSCENE_FRAME_RATE;

    if (next_time > cutscene->range.last_frame)
        next_time = cutscene->range.last_frame;
    RS_modelInstanceSetTrackFrame(cutscene->model, 0, next_time);
    if (RS_csPlayerUpdateLetterbox(cutscene))
        RS_gameSetCutsceneBrightness(0.0f);
    else
        RS_gameSetCutsceneBrightness(cutscene->brightness);
    if (!cutscene->is_quiet)
        cutscene->time += seconds * CUTSCENE_FRAME_RATE;
    if (cutscene->time > cutscene->range.last_frame) {
        cutscene->time = cutscene->range.last_frame;
        for (i = 0; i < cutscene->event_count; i++)
            RS_csrtChannelUpdate(&cutscene->channels[i], cutscene->time, seconds);
        current_game->cutscenes.is_cutscene_skipped = 0;
        RS_gameSetCutsceneDone(1);
        if (cutscene->flags & CUTSCENE_ENDS_WITH_MOVIE)
            RS_movieShadersPrepareShutdown();
        return 0;
    }
    // The game hears about the end 0.3 seconds early, except with a scroller.
    if (!(cutscene->flags & CUTSCENE_HAS_SCROLLER) && cutscene->time >= cutscene->range.last_frame - 0.3f * CUTSCENE_FRAME_RATE)
        RS_gameSetCutsceneDone(1);
    else
        RS_gameSetCutsceneDone(0);
    if (cutscene->RS_canSkip() && RS_saveIsCutsceneSeen(&current_saved_game, cutscene->scene_number)) {
        if (cutscene->flags & CUTSCENE_HAS_SCROLLER) {
            for (i = 0; i < 4; i++) {
                if (current_game->controllers >> i & 1 && RS_csPlayerSkipPressed(i))
                    cutscene->flags |= CUTSCENE_SKIPPED;
            }
        } else if (cutscene->time >= 1.0f) {
            for (i = 0; i < 4; i++) {
                if (current_game->controllers >> i & 1 && RS_csPlayerSkipPressed(i)) {
                    if (cutscene->flags & CUTSCENE_STARTS_AGAIN) {
                        cutscene->time = 1240.0f;
                    } else {
                        current_game->cutscenes.is_cutscene_skipped = 1;
                        return 0;
                    }
                }
            }
        }
    }
    return 1;
}

// Sets up the cameras of a cutscene: its camera sets, and which of them change their camera during the cutscene.
void RS_csPlayerInitCameras(CSPlayer *cutscene)
{
    AnimState *model = RS_modelInstanceGetAnimation(cutscene->model);

    cutscene->camera_header = cutscene->scene->RS_getCameras();

    const CSCameraSetInfo *sets = cutscene->camera_header->RS_getSets(cutscene->scene);

    if (sets->set_count) {
        unsigned int i;

        cutscene->camera_sets = new CSCameraSet[sets->set_count];
        for (i = 0; i < sets->set_count; i++)
            RS_csCameraSetInit(&cutscene->camera_sets[i], cutscene->actors, cutscene->scene->actor_count, i, cutscene->scene);
        if (sets->cut_count) {
            cutscene->camera_cuts = new CSCameraCut[sets->cut_count];
            for (i = 0; i < sets->cut_count; i++)
                RS_csCameraCutInit(&cutscene->camera_cuts[i], &sets->cuts[i], RS_animGetTrackValues(model, 0), cutscene->camera_sets, cutscene->camera_header);
        } else {
            // Without them each set has its first camera all the time.
            for (i = 0; i < sets->set_count; i++)
                cutscene->camera_sets[i].camera = RS_csCameraGetValid(cutscene->camera_sets[i].camera, cutscene->camera_header);
            cutscene->camera_cuts = 0;
        }
    } else {
        cutscene->camera_cuts = 0;
        cutscene->camera_sets = 0;
    }
}

// Notes which cutscene is about to be loaded, and makes the memory free that it needs.
void CSPlayer::RS_setScene(int scene)
{
    const CutsceneMemory *needs = current_level->cutscene_memory;

    current_cutscene_memory = 0;
    while (needs) {
        if (needs->cutscene == scene) {
            RS_frameQueueWaitForIdle();
            current_cutscene_memory = new CSMemory(needs->sizes[0], needs->sizes[1], needs->sizes[2], needs->sizes[3]);
            RS_dataManSetCustomAlloc(RS_csMemoryAlloc, RS_csMemoryFree);
            break;
        }
        needs = needs->next;
    }
    scene_number = scene;
    current_level->RS_loadPartPack(scene, name);
    starts_again = fn_8003D4C8("coop_10_DS2.02c08", name) == 0;
    unk_bit_8 = fn_8003D4C8("W_02_Ep2.02c00", name) == 0;
    unk_bit_9 = fn_8003D4C8("coop_01_DS1.01c00", name) == 0;
}

// Whether the level's sounds in the background are on during a cutscene.
int CSPlayer::RS_hasAmbience()
{
    return has_ambience;
}

// Allocates memory while a cutscene is loaded: from its own heaps if they have room, else as usual.
//
// flags: see RS_memAlloc. Nearly all callers there give 2 and 4.
void *RS_csMemoryAlloc(unsigned int size, int flags)
{
    if (current_cutscene_memory && (flags & 6)) {
        void *memory = current_cutscene_memory->RS_allocate(size);

        if (memory)
            return memory;
    }
    return RS_memAlloc(size, flags);
}

// Frees memory of RS_csMemoryAlloc.
void RS_csMemoryFree(void *memory)
{
    if (!current_cutscene_memory || !current_cutscene_memory->RS_free(memory))
        RS_memFree(memory);
}

// The lists of nodes are empty. CSCraftNodes::RS_clear does the same, but it counts its loop in another way.
void RS_csCraftNodesClear(CSCraftNodes *craft_nodes)
{
    craft_nodes->next = 0;
    craft_nodes->ends[0] = craft_nodes->nodes[0];
    for (unsigned int i = 0; i < 2; i++)
        craft_nodes->ends[i + 1] = craft_nodes->nodes[i + 1];
}

// Looks for the nodes of a cutscene that have the name of the first player's craft.
void RS_csCraftNodesFind(CSCraftNodes *craft_nodes, NamedNodes *named_nodes)
{
    if (named_nodes && player_manager->count) {
        NamedNodeSearch search;
        char name[64];

        craft_nodes->RS_clear();
        sprintf(name, craft_node_name_format, 0, cutscene_craft_names[player_manager->entries[0].player->type].names[0]);
        if (RS_modelStartNodeSearch(&search, named_nodes, "matrixarray")) {
            do {
                if (!fn_8003D4C8(search.name, name)) {
                    craft_nodes->is_filled = 1;
                    *craft_nodes->ends[0] = search.node.index;
                    craft_nodes->ends[0]++;
                }
            } while (RS_modelNextNamedNode(&search));
        }
    }
}

// Runs the scripts that belong to the start and to the end of a cutscene, for one that isn't played.
void RS_csPlayerRunScripts(int scene)
{
    if (cutscene_scenes[scene].start_script)
        RS_scriptRun(cutscene_scenes[scene].start_script, 1, cutscene_scenes[scene].sender, cutscene_scenes[scene].sender);
    if (cutscene_scenes[scene].end_script)
        RS_scriptRun(cutscene_scenes[scene].end_script, 1, cutscene_scenes[scene].sender, cutscene_scenes[scene].sender);
}

// Makes the player of a cutscene.
CSPlayer *RS_csPlayerNew()
{
    return new CSPlayer;
}

// Loads one of the level's cutscenes.
void RS_csPlayerLoadScene(CSPlayer *cutscene, int scene)
{
    cutscene->RS_load(cutscene_scenes[scene].name, cutscene_scenes[scene].start_script, cutscene_scenes[scene].end_script,
                      cutscene_scenes[scene].sender);
}

// Draws the cutscene's own model, if it has something to draw.
void CSPlayer::RS_draw(int mode)
{
    if (model && RS_animHasMeshes(RS_modelInstanceGetAnimation(model))) {
        Matrix34 matrix;

        RS_mtxIdentity(matrix);
        if (mode == 1)
            RS_modelInstanceDraw(model, 0, 0, matrix, 0, 0.0f, 0);
    }
}

// Removes the camera sets of a cutscene.
void RS_csPlayerFreeCameras(CSPlayer *cutscene)
{
    delete[] cutscene->camera_sets;
    delete[] cutscene->camera_cuts;
}

// Lets the camera sets of a cutscene change their cameras.
void RS_csPlayerUpdateCamera(CSPlayer *cutscene)
{
    if (cutscene->camera_cuts) {
        const CSCameraSetInfo *sets = cutscene->camera_header->RS_getSets(cutscene->scene);

        for (unsigned int i = 0; i < sets->cut_count; i++)
            RS_csCameraCutUpdate(&cutscene->camera_cuts[i], cutscene->camera_sets, i == 0, cutscene->camera_header);
    }
}

// Returns whether one of the camera sets of a cutscene gets another camera now.
int RS_csPlayerUpdateLetterbox(CSPlayer *cutscene)
{
    int is_cut = 0;

    if (cutscene->camera_cuts) {
        const CSCameraSetInfo *sets = cutscene->camera_header->RS_getSets(cutscene->scene);

        for (unsigned int i = 0; i < sets->cut_count; i++)
            is_cut = (is_cut != 0) | (RS_csCameraCutIsPending(&cutscene->camera_cuts[i], cutscene->camera_sets, cutscene->camera_header) != 0);
    }
    return is_cut;
}

// Moves the cameras of the views to where the cameras of the cutscene are now.
void CSPlayer::RS_moveCameras()
{
    if (camera_sets) {
        CSCameraSetInfo *sets = camera_header->RS_getSets(scene);

        for (unsigned int i = 0; i < sets->set_count; i++)
            RS_csCameraSetMoveCamera(&camera_sets[i], 0, RS_modelInstanceGetAnimation(model), uses_clip, settings->near_distance,
                settings->far_distance);
    }
}

// Remembers the name of a cutscene's music, in memory of its own.
void RS_csPlayerSetMusic(CSPlayer *cutscene, const char *name)
{
    if (cutscene->music)
        RS_memFree(cutscene->music);
    cutscene->music = (char *)RS_memAlloc(RS_gsysStrlen(name) + 1, 0);
    RS_gsysStrcpy(cutscene->music, name);
}

// The name of a cutscene's music.
const char *RS_csPlayerGetMusic(CSPlayer *cutscene)
{
    return cutscene->music;
}

// Finds the nodes that a node of a cutscene's model belongs to, and adds the node itself. count: first how many there is room for,
// then how many there are.
void RS_csPlayerGetParentNodes(CSPlayer *cutscene, unsigned short *nodes, int *count, unsigned short node)
{
    RS_findCutsceneNodes(cutscene, nodes, count, node);
}

// Each of these sets an effect of the cameras of a cutscene that belong to a node of its model.
void RS_csPlayerSetDepthOfField(CSPlayer *cutscene, int camera, int is_on, float width, float blurriness)
{
    if (cutscene->camera_sets) {
        const CSCameraSetInfo *info = cutscene->camera_header->RS_getSets(cutscene->scene);
        unsigned short nodes[128];
        int count = 128;
        AnimState *model = RS_modelInstanceGetAnimation(cutscene->model);

        RS_findCutsceneNodes(cutscene, nodes, &count, camera);
        for (unsigned int i = 0; i < info->set_count; i++)
            RS_csCameraSetSetDepthOfField(&cutscene->camera_sets[i], model, nodes, (unsigned short)count, is_on, width, blurriness);
    }
}

void RS_csPlayerSetMotionBlur(CSPlayer *cutscene, int camera, int is_on, float amount, float bias)
{
    if (cutscene->camera_sets) {
        const CSCameraSetInfo *info = cutscene->camera_header->RS_getSets(cutscene->scene);
        unsigned short nodes[128];
        int count = 128;
        AnimState *model = RS_modelInstanceGetAnimation(cutscene->model);

        RS_findCutsceneNodes(cutscene, nodes, &count, camera);
        for (unsigned int i = 0; i < info->set_count; i++)
            RS_csCameraSetSetMotionBlur(&cutscene->camera_sets[i], model, nodes, (unsigned short)count, is_on, amount, bias);
    }
}

void RS_csPlayerSetGroundFog(CSPlayer *cutscene, int camera, int is_on, const CSGroundFog *fog)
{
    if (cutscene->camera_sets) {
        const CSCameraSetInfo *info = cutscene->camera_header->RS_getSets(cutscene->scene);
        unsigned short nodes[128];
        int count = 128;
        AnimState *model = RS_modelInstanceGetAnimation(cutscene->model);

        RS_findCutsceneNodes(cutscene, nodes, &count, camera);
        for (unsigned int i = 0; i < info->set_count; i++)
            RS_csCameraSetSetGroundFog(&cutscene->camera_sets[i], model, nodes, (unsigned short)count, is_on, fog);
    }
}

void RS_csPlayerSetOverExposure(CSPlayer *cutscene, int camera, int is_on, Color color)
{
    if (cutscene->camera_sets) {
        const CSCameraSetInfo *info = cutscene->camera_header->RS_getSets(cutscene->scene);
        unsigned short nodes[128];
        int count = 128;
        AnimState *model = RS_modelInstanceGetAnimation(cutscene->model);

        RS_findCutsceneNodes(cutscene, nodes, &count, camera);
        for (unsigned int i = 0; i < info->set_count; i++)
            RS_csCameraSetSetOverExposure(&cutscene->camera_sets[i], model, nodes, (unsigned short)count, is_on, color);
    }
}

void RS_csPlayerSetColorCorrection(CSPlayer *cutscene, int camera, int is_on, Color color)
{
    if (cutscene->camera_sets) {
        const CSCameraSetInfo *info = cutscene->camera_header->RS_getSets(cutscene->scene);
        unsigned short nodes[128];
        int count = 128;
        AnimState *model = RS_modelInstanceGetAnimation(cutscene->model);

        RS_findCutsceneNodes(cutscene, nodes, &count, camera);
        for (unsigned int i = 0; i < info->set_count; i++)
            RS_csCameraSetSetColorCorrection(&cutscene->camera_sets[i], model, nodes, (unsigned short)count, is_on, color);
    }
}

// Draws a projection over the picture of the camera set of a cutscene that has a camera which belongs to a node; without a
// projection it ends that. The first set is left out: it is the view of the game. Returns 0 if there is no such set.
int RS_csPlayerSetProjection(CSPlayer *cutscene, int camera, CSVFXprojection *projection)
{
    if (cutscene->camera_sets) {
        const CSCameraSetInfo *info = cutscene->camera_header->RS_getSets(cutscene->scene);
        unsigned short nodes[128];
        int count = 128;
        AnimState *model = RS_modelInstanceGetAnimation(cutscene->model);

        RS_findCutsceneNodes(cutscene, nodes, &count, camera);
        for (unsigned int i = 1; i < info->set_count; i++) {
            if (RS_csCameraSetSetProjection(&cutscene->camera_sets[i], model, nodes, (unsigned short)count, projection))
                return 1;
        }
    }
    return 0;
}

// Turns the level's own fog on or off during a cutscene.
void RS_csrtSetFog(CSPlayer *cutscene, int is_on)
{
    RS_csPlayerReplaceFog(cutscene, is_on ? cutscene->settings->fog_type : 0, cutscene->settings->fog_start, cutscene->settings->fog_end,
        &cutscene->settings->fog_color);
}

// Gives the view of the game another fog during a cutscene.
void RS_csPlayerReplaceFog(CSPlayer *cutscene, int type, float start, float end, const Color *color)
{
    Viewport *viewport = RS_viewGet(0)->viewport;

    if (cutscene->settings->has_new_fog)
        RS_viewportPopFog(viewport);
    RS_viewportPushFog(viewport, type, start, end, color);
    cutscene->settings->has_new_fog = 1;
}

// Gives the handle of an actor of a cutscene.
int RS_csPlayerGetActorHandle(CSPlayer *cutscene, int actor)
{
    return cutscene->actors[actor].handle;
}

// Removes an actor of a cutscene.
void RS_csPlayerDeactivateActor(CSPlayer *cutscene, int actor)
{
    cutscene->actors[actor].RS_deactivate();
}

int fn_7F3804A0(CSPlayer *cutscene)
{
    return cutscene->settings->unk_0;
}

// Turns the light scattering on or off during a cutscene. It only goes on if the settings of the cutscene have one.
void RS_csPlayerSetLightScatteringOn(CSPlayer *cutscene, int is_on)
{
    if (!is_on || cutscene->settings->has_light_scattering)
        RS_scatteringSetOn(is_on);
}

// Gives the level another light scattering during a cutscene.
void RS_csPlayerSetLightScattering(CSPlayer *cutscene, const LightScattering *light_scattering)
{
    current_game->light_scattering = *light_scattering;
}

// Gives the level its own light scattering again.
void RS_csPlayerRestoreLightScattering(CSPlayer *cutscene)
{
    current_game->light_scattering = cutscene->old_light_scattering;
}

// Turns the lights of all camera sets of a cutscene on.
void CSPlayer::RS_setLights()
{
    if (camera_sets) {
        CSCameraSetInfo *sets = camera_header->RS_getSets(scene);

        for (unsigned int i = 0; i < sets->set_count; i++)
            RS_csCameraSetUseLights(&camera_sets[i], RS_modelInstanceGetAnimation(model));
    }
}

// Lets all camera sets of a cutscene use the lights of the level, or stops that.
void RS_csrtSetLevelLights(CSPlayer *cutscene, int is_on)
{
    const CSCameraSetInfo *info = cutscene->camera_header->RS_getSets(cutscene->scene);

    if (cutscene->camera_sets) {
        for (unsigned int i = 0; i < info->set_count; i++)
            cutscene->camera_sets[i].uses_level_lights = is_on;
    }
}

// Lets all camera sets of a cutscene use the lights of the cutscene, or stops that.
void RS_csrtSetCutsceneLights(CSPlayer *cutscene, int is_on)
{
    const CSCameraSetInfo *info = cutscene->camera_header->RS_getSets(cutscene->scene);

    if (cutscene->camera_sets) {
        for (unsigned int i = 0; i < info->set_count; i++)
            cutscene->camera_sets[i].uses_cutscene_lights = is_on;
    }
}

// Draws the pictures of a cutscene's camera sets that go to textures: all sets but the first, which is the view of the game.
void CSPlayer::RS_drawCameraPictures()
{
    if (camera_sets) {
        const CSCameraSetInfo *info = camera_header->RS_getSets(scene);

        for (unsigned int i = 1; i < info->set_count; i++)
            RS_csCameraSetDrawPicture(&camera_sets[i]);
    }
}

// does nothing for a cutscene.
void CSPlayer::RS_drawBeforeWorld()
{
}

// Draws the projections of a cutscene over the view of the game.
void CSPlayer::RS_drawProjections()
{
    if (camera_sets) {
        const CSCameraSetInfo *info = camera_header->RS_getSets(scene);

        for (unsigned int i = 1; i < info->set_count; i++)
            RS_csCameraSetDrawProjection(&camera_sets[i]);
    }
}

// Where a cutscene is, in frames.
float RS_csPlayerGetFrame(const CSPlayer *cutscene)
{
    return cutscene->time;
}

// What an object answers to an event of a cutscene that it has no use for.
int CSObjServices::RS_csSendEvent(const CSEventMessage *, int *)
{
    return CS_EVENT_UNUSED;
}

// An object stands still for a cutscene, or goes on: with that its sounds do too, unless it plays in the cutscene itself.
void CSObjServices::RS_setHidden(int is_frozen, int is_in_cutscene)
{
    if (!is_in_cutscene)
        RS_pausableSoundsSetObjectQuiet(dynamic_cast<R3Object *>(this), is_frozen);
}

// Stops the sounds of all actors of a cutscene for a while, as long as a text scrolls, or lets them go on.
void RS_csPlayerSetQuiet(CSPlayer *cutscene, int is_quiet)
{
    cutscene->is_quiet = is_quiet;
    for (unsigned int i = 0; i < cutscene->scene->actor_count; i++)
        RS_csActorSetQuiet(&cutscene->actors[i], is_quiet);
}

// Says whether things fall in a cutscene.
void RS_csrtSetHasGravity(CSPlayer *cutscene, int has_gravity)
{
    current_game->has_gravity = has_gravity;
}

// Says whether a cutscene is in space.
void RS_csrtSetInSpace(CSPlayer *cutscene, int is_in_space)
{
    current_game->in_space = is_in_space;
}

// A cutscene is over: tells the level about it and gives the memory back that was made free for it.
void RS_csPlayerEnd(CSPlayer *cutscene)
{
    current_level->RS_freePartPack(cutscene->scene_number);
    if (current_cutscene_memory) {
        RS_dataManSetCustomAlloc(0, 0);
        RS_frameQueueWaitForIdle();
        delete current_cutscene_memory;
        current_cutscene_memory = 0;
    }
}

// Whether a cutscene may go on. If somebody has asked for its end it was the last one or was skipped: then the level's sounds in the background start
// or stop, and it returns 0. In the cases without a movie screen it goes on as long as there are movies.
int CSPlayer::RS_canStartNext()
{
    CSServices::RS_canStartNext();
    if (RS_gamehubWasEndRequested()) {
        RS_gamehubSetStopped(0);
        RS_movieShadersStopMovie();
        if (!RS_gameIsCutsceneRequested()) {
            if (current_game->RS_isCutsceneSkipped()) {
                RS_gamehubEndWithoutFade();
                RS_getLevelAudio()->RS_stopSublevelAudio();
                return 0;
            }
            RS_getLevelAudio()->RS_stopSublevelAudio();
            return 0;
        }
    } else if (!RS_vidManagerIsEmpty()) {
        return 0;
    }
    return 1;
}

// Turns the level's sounds in the background on or off during a cutscene.
void RS_csPlayerSetAmbience(CSPlayer *cutscene, int is_on)
{
    if (is_on)
        RS_getLevelAudio()->RS_startAmbience();
    else
        RS_getLevelAudio()->RS_stopAmbience();
    cutscene->has_ambience = is_on;
}

// The display mode that a cutscene is drawn with (see DisplayMode in view.h): most have black bars, two of the frontend's have none.
const char *RS_csPlayerGetDisplayMode(CSPlayer *cutscene)
{
    const char *name = cutscene->name;

    if (RS_stringCompareNoCase("frontend.05c00", name) == 0 || RS_stringCompareNoCase("frontend.05c01", name) == 0)
        return frontend_cutscene_display_mode;
    return cutscene_display_mode;
}
