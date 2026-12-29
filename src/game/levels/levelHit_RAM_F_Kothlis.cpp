#include "audio/events.h"
#include "levels/level.h"
#include "levels/levels.h"

void LEVEL_vs_RAM_F_Kothlis::RS_playHitEffects(Message *message)
{
    RS_worldHitShowEffects(message);
    RS_hitPlaySound(message);
}
