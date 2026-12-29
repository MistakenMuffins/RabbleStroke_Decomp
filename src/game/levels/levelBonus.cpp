// The class LEVELbonus.

class type_info;
#pragma implementation "LEVELbonus"

#include "audio/events.h"
#include "levels/level.h"

// The settings that all bonus levels share.
void LEVELbonus::RS_overrideDefaults()
{
    player_count = 1;
    level_mode.is_coop = 0;
    GAMElevel::RS_overrideDefaults();
    sound.unk_70 = 1;
}

void LEVELbonus::RS_levelStart()
{
    RS_levelLoad(this);
}

void LEVELbonus::RS_playHitEffects(Message *message)
{
    RS_worldHitShowEffects(message);
    RS_hitPlaySound(message);
}
