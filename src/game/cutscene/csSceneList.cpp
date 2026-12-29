#include "cutscene/cs_game.h"

// Forgets the scenes of the level.
void RS_csScenesClear()
{
    for (unsigned int i = 0; i < CS_SCENE_COUNT; i++)
        cutscene_scenes[i].name = 0;
}

// Sets what belongs to the number of a scene.
void RS_csScenesSet(int scene, const char *name, const void *start_script, const void *end_script, L3Dobject *sender)
{
    cutscene_scenes[scene].name = name;
    cutscene_scenes[scene].start_script = start_script;
    cutscene_scenes[scene].end_script = end_script;
    cutscene_scenes[scene].sender = sender;
}

// Tells whether the level has a scene with this number. The four special numbers always exist.
int RS_csScenesHas(int scene)
{
    if (scene >= CS_SCENE_HANGAR && scene <= CS_SCENE_NEXT)
        return 1;
    return cutscene_scenes[scene].name ? 1 : 0;
}
