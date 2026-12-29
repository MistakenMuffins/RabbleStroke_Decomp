// The class LEVELcoop.

class type_info;
#pragma implementation "LEVELcoop"

#include "audio/events.h"
#include "hud/hud.h"
#include "levels/level.h"

// The settings that all levels for two players together share. Most of them make things cheaper to draw, because everything is
// drawn twice.
void LEVELcoop::RS_overrideDefaults()
{
    player_count = 2;
    level_mode.is_coop = 1;
    GAMElevel::RS_overrideDefaults();
    has_no_landscape = 1;
    sound.unk_6 = 2;
    view_angle = 30.0f;
    cockpit_view_angle = 45.0f;
    models.second_picture_size = 64;
    models.first_picture_size = 128;
    models.first_picture_count = 6;
    models.second_picture_count = 15;
    RS_radarsSetCenterKind(&radars_switch, RADAR_AROUND_PLAYER_TILTED, 0.0f);
    RS_radarsSetRange(&radars_switch, 8000.0f);
    laser_light_size = 30.0f;
    flags |= GAME_PLAYERS_GROW | GAME_WINGMEN_GROW;
    controllers = 3; // both players'
    frame_memory_size = 384 * 1024;
}

void LEVELcoop::RS_levelStart()
{
    RS_levelLoad(this);
}

void LEVELcoop::RS_playHitEffects(Message *message)
{
    RS_worldHitShowEffects(message);
    RS_hitPlaySound(message);
}
