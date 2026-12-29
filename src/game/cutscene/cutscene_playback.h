#ifndef CUTSCENE_PLAYBACK_H
#define CUTSCENE_PLAYBACK_H

// What a cutscene and the scene of a player in the hangar share when they start.

#include "cutscene/cutscene.h"
#include "graphics/image.h"
#include "movie/video.h"
#include "models/model.h"

// A number that the animation of a model gives for the playing of itself, or default_frame if the file has none.
static inline float RS_getPlayFrame(NamedNodes *names, AnimState *animation, const char *name, float default_frame)
{
    char group[256];
    NamedNode node;

    RS_gsysStrcpy(group, "playbackcontrol_");
    RS_gsysStrcat(group, name);
    if (RS_modelFindNamedNode(&node, names, "userattrib", group))
        return *(const float *)&RS_animGetTrackValues(animation, 0)[node.index];
    return default_frame;
}

#endif
