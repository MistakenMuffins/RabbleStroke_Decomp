// The class LEVELimperialIndoorBonusCommon.

class type_info;
#pragma implementation "LEVELimperialIndoorBonusCommon"

#include "audio/events.h"
#include "levels/level.h"
#include "levels/levels.h"
#include "player/player.h"

// A hit also runs the scripts of the hit boxes that it is in.
void LEVELimperialIndoorBonusCommon::RS_playHitEffects(Message *message)
{
    if (message->hit)
        RS_hitBoxesRunScripts(message);
    RS_worldHitShowEffects(message);
    RS_hitPlaySound(message);
}

void LEVEL_B_01_DeathStarEscape::RS_playHitEffects(Message *message)
{
    if (message->hit)
        RS_hitBoxesRunScripts(message);
    RS_worldHitShowEffects(message);
    RS_hitPlaySound(message);
}
