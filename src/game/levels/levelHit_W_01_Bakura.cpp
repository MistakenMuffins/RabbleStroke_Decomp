#include "audio/events.h"
#include "levels/level.h"

// What a hit does on Bakura: its sound, and only in the second part effects on the ground.
void LEVEL_W_01_Bakura::RS_playHitEffects(Message *message)
{
    RS_hitPlaySound(message);
    if (part == 1)
        RS_worldHitShowEffects(message);
}
