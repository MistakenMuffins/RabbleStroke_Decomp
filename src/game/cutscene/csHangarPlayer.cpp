// The class CSHangarPlayer.

class type_info;
#pragma implementation "CSHangarPlayer"

#include "audio/level_audio.h"
#include "cutscene/cutscene.h"
#include "cutscene/cutscene_playback.h"
#include "graphics/image.h"
#include "graphics/view.h"
#include "hud/pause.h"
#include "level_data/level_data.h"
#include "levels/level.h"
#include "math/vector.h"
#include "models/model.h"
#include "movie/video.h"
#include "objects/object.h"
#include "player/player.h"
#include "vehicles/hangar_craft.h"

inline CSHangarScene::CSHangarScene()
    : entry(0), scene(0), names(0), actor(0), model(0), frame(0.0f),
      camera_header(0), camera_sets(0), camera_cuts(0), is_over(false)
{
}

// Starts the cutscenes of the hangar: one for each player who has chosen a craft. These players' views are not darkened any more.
void RS_csHangarPlayerStart(CSHangarPlayer *player)
{
    RS_gamehubSetStopped(1);
    player->time = 0.0f;
    player->RS_loadFiles();
    player->scene_count = 0;
    player->scenes = new CSHangarScene[2];
    for (unsigned int i = 0; i < 2; i++) {
        if (hangar_scene_places[i]) {
            RS_renderSetViewDarkness(main_renderer, i, 0);
            RS_csHangarSceneStart(&player->scenes[i], i, hangar_scene_places[i]);
            player->scene_count++;
        }
    }
    player->letterbox = player->brightness = 1.0f;
}

inline CSHangarScene::~CSHangarScene()
{
    delete actor;
    if (model)
        RS_modelInstanceRemove(model);
    delete[] camera_sets;
    delete[] camera_cuts;
    RS_playerManagerSetPaused(player_manager, 0);
    RS_gamehubSetStopped(0);
    RS_gameSetCutsceneDone(0);
}

// Destructor of the cutscenes of the hangar: frees the scenes of the players and their files, and the game goes on.
CSHangarPlayer::~CSHangarPlayer()
{
    brightness = RS_screenGet()->brightness;
    delete[] scenes;
    RS_gameSetCutsceneBrightness(1.0f);
    RS_getGame()->is_picture_hidden = 0;
    RS_end();
}

// Remembers the place in the hangar that a player has chosen his craft at: CSHangarPlayer plays the scene with it.
void RS_csHangarSetPlace(int player, L3Dobject *l3d_obj)
{
    hangar_scene_places[player] = l3d_obj;
}

// Forgets what RS_csHangarSetPlace has set.
void RS_csHangarForgetPlaces()
{
    for (unsigned int i = 0; i < 2; i++)
        hangar_scene_places[i] = 0;
}

// Starts the scene of a player in the hangar: finds its files, starts its model, its craft and its cameras. The animation is played from "start" to
// "end" if the model has these two; both are in frames.
void RS_csHangarSceneStart(CSHangarScene *scene, int player, L3Dobject *l3d_obj)
{
    char name[128];

    scene->entry = &cutscene_scenes[static_cast<L3DhangarCraft *>(l3d_obj)->scene];
    if (scene->entry->start_script)
        RS_scriptRun(scene->entry->start_script, 1, scene->entry->sender, scene->entry->sender);
    RS_gsysStrcpy(name, scene->entry->name);
    RS_gsysStrcat(name, "_cs");
    scene->scene = (CSScene *)RS_textureFind(name, 0); // it finds any file in memory
    RS_gsysStrcpy(name, scene->entry->name);
    RS_gsysStrcat(name, "_nm");
    scene->names = (NamedNodes *)RS_textureFind(name, 0);

    scene->model = RS_modelInstanceCreate(scene->entry->name, 0, 0, 0);
    RS_modelInstanceSetFlags(scene->model, INSTANCE_FLAG_IN_VIEW);
    AnimClip *clip = RS_simaFindAnimation(scene->model);
    RS_modelInstancePrepareClip(scene->model, clip, &scene->range);
    RS_modelInstanceStartClip(scene->model, &scene->range, 0);

    AnimState *animation = RS_modelInstanceGetAnimation(scene->model);
    float first_frame = RS_getPlayFrame(scene->names, animation, "start", scene->range.first_frame);
    float last_frame = RS_getPlayFrame(scene->names, animation, "end", scene->range.last_frame);
    if (!(scene->range.first_frame >= first_frame))
        scene->range.first_frame = first_frame;
    if (!(scene->range.last_frame <= last_frame))
        scene->range.last_frame = last_frame;
    scene->frame = scene->range.first_frame;
    RS_modelInstanceSetTrackFrame(scene->model, 0, scene->frame);
    RS_modelInstanceUpdatePose(scene->model);

    scene->actor = new CSRTObjReference;
    RS_csActorCreateFromLevelObject(scene->actor, scene->scene->RS_getActor(0), scene->scene->RS_getTexts(), l3d_obj);

    R3Object *actor = RS_handleToObject(scene->actor->handle);
    OBJcsGeneric *object;
    if (actor && (object = dynamic_cast<OBJcsGeneric *>(actor)) != 0) {
        OBJhangarCraft *craft = dynamic_cast<OBJhangarCraft *>(RS_handleToObject(object->other_handle));
        if (craft)
            RS_hangarCraftGetReady(craft);
    }
    RS_csHangarSceneCreateCameras(scene);
}

// Makes the player of the cutscenes of the hangar.
CSHangarPlayer *RS_csHangarPlayerNew()
{
    return new CSHangarPlayer;
}

CSHangarPlayer::CSHangarPlayer()
{
    scenes = 0;
}

// Plays the scenes of all players further; that of the second begins 6 seconds later. Returns 0 when all are over.
int CSHangarPlayer::RS_update(float seconds)
{
    int over_count = 0;

    time += seconds;
    RS_gameSetCutsceneBrightness(letterbox);
    for (unsigned int i = 0; i < 2; i++) {
        if (hangar_scene_places[i]) {
            float scene_seconds = time > i * 6.0f ? seconds : 0.0f;
            if (!RS_csHangarSceneUpdate(&scenes[i], i, scene_seconds))
                over_count++;
        }
    }
    return over_count == scene_count ? 0 : 1;
}

static inline void RS_drawScene(const CSHangarScene *scene, int mode)
{
    if (scene->model && RS_animHasMeshes(RS_modelInstanceGetAnimation(scene->model))) {
        Matrix34 matrix;

        RS_mtxIdentity(matrix);
        if (mode == 1)
            RS_modelInstanceDraw(scene->model, 0, 0, matrix, 0, 0.0f, 0);
    }
}

// Draws the models of the scenes, in one of the steps of the drawing.
void CSHangarPlayer::RS_draw(int unk_r4)
{
    for (unsigned int i = 0; i < 2; i++) {
        if (hangar_scene_places[i])
            RS_drawScene(&scenes[i], unk_r4);
    }
}

void CSHangarPlayer::RS_drawProjections() {}

// Loads the files of the cutscenes that the players see in the hangar.
void CSHangarPlayer::RS_loadFiles()
{
    for (unsigned int i = 0; i < 2; i++) {
        L3DhangarCraft *place = static_cast<L3DhangarCraft *>(hangar_scene_places[i]);
        if (place) {
            char name[80];
            current_level->RS_loadPartPack(place->scene, name);
        }
    }
}

// Frees the files of the cutscenes that the players see in the hangar.
void CSHangarPlayer::RS_end()
{
    for (unsigned int i = 0; i < 2; i++) {
        L3DhangarCraft *place = static_cast<L3DhangarCraft *>(hangar_scene_places[i]);
        if (place)
            current_level->RS_freePartPack(place->scene);
    }
}

static inline void RS_setSceneCameras(CSHangarScene *scene, int player)
{
    if (scene->camera_sets) {
        const CSCameraSetInfo *info = scene->camera_header->RS_getSets(scene->scene);
        for (unsigned int i = 0; i < info->set_count; i++)
            RS_csCameraSetMoveCamera(&scene->camera_sets[i], player, RS_modelInstanceGetAnimation(scene->model), 1,
                                     RS_viewGet(player)->camera->near_distance, RS_viewGet(player)->camera->far_distance);
    }
}

// Puts the cameras of the scenes where their models have them.
void CSHangarPlayer::RS_moveCameras()
{
    for (unsigned int i = 0; i < 2; i++) {
        if (hangar_scene_places[i])
            RS_setSceneCameras(&scenes[i], i);
    }
}

void CSHangarPlayer::RS_drawCameraPictures() {}

void CSHangarPlayer::RS_drawBeforeWorld() {}

// Ends the cutscenes of the hangar: the game goes on.
int CSHangarPlayer::RS_canStartNext()
{
    RS_gamehubSetStopped(0);
    return 0;
}
