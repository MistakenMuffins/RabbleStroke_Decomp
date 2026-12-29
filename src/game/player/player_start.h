#ifndef PLAYER_START_H
#define PLAYER_START_H

#include "level_data/level_data.h"

// The place where the first player starts, by its name, or 0.
inline L3DplayerStart *RS_findFirstStart()
{
    return static_cast<L3DplayerStart *>(RS_l3dFindByName("player_StartPosition"));
}

inline int RS_isFirstStart(const L3DplayerStart *start) { return start == RS_findFirstStart(); }

#endif
