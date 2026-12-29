#include "audio/events.h"
#include "levels/level.h"
#include "levels/levels.h"

void LEVEL_coop_06_Kothlis::RS_playHitEffects(Message *message)
{
    RS_worldHitShowEffects(message);
    RS_hitPlaySound(message);
}
