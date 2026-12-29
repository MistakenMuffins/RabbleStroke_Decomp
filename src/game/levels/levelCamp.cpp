// The class LEVELcamp.

class type_info;
#pragma implementation "LEVELcamp"

#include "audio/events.h"
#include "hud/hud.h"
#include "levels/level.h"

// The settings that all levels of the campaign share.
void LEVELcamp::RS_overrideDefaults()
{
    player_count = 1;
    level_mode.is_coop = 0;
    GAMElevel::RS_overrideDefaults();
    RS_radarsSetCenterKind(&radars_switch, RADAR_AROUND_PLAYER_TILTED, 0.0f);
    RS_radarsSetRange(&radars_switch, 8000.0f);
    sound.unk_70 = 1;
}

void LEVELcamp::RS_levelStart()
{
    RS_levelLoad(this);
}

void LEVELcamp::RS_playHitEffects(Message *message)
{
    RS_worldHitShowEffects(message);
    RS_hitPlaySound(message);
}
