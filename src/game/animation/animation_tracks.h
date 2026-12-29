#ifndef ANIMATION_TRACKS_H
#define ANIMATION_TRACKS_H

#include "animation/animation.h"

// Finds a track that is not used and marks it.
inline int ANIMhandler::RS_allocateTrack()
{
    if (used_tracks != 0xff) { // a bit for each of the MAX_ANIM_TRACKS
        for (int i = 0; i < MAX_ANIM_TRACKS; i++) {
            if (!RS_isUsed(i)) {
                used_tracks |= 1 << i;
                used_count++;
                return i;
            }
        }
    } else {
        RS_debugPrint("ANIMhandler::_allocateTrack: Out of tracks!\n");
    }
    return -1;
}

#endif
