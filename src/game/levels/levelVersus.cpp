// The class LEVELversus.

class type_info;
#pragma implementation "LEVELversus"

#include "audio/events.h"
#include "hud/hud.h"
#include "hud/pause.h"
#include "levels/level.h"
#include "levels/level_versus.h"
#include "main/saved_game.h"
#include "objects/multiplayer.h"
#include "objects/object.h"
#include "player/player.h"
#include "scripts/script.h"

// The settings that all levels for two players against each other share: much is cheaper to draw, because everything is drawn twice. The rest is what the players
// have chosen for this level in the menu.
void LEVELversus::RS_overrideDefaults()
{
    player_count = 2;
    GAMElevel::RS_overrideDefaults();
    has_no_landscape = 1;
    sound.unk_6 = 2;
    cockpit_view_angle = 45.0f;
    view_angle = 30.0f;
    frame_memory_size = 384 * 1024;
    models.second_picture_size = 64;
    models.first_picture_size = 128;
    models.first_picture_count = 6;
    models.second_picture_count = 15;
    RS_radarsSetCenterKind(&radars_switch, RADAR_AROUND_PLAYER_TILTED, 0.0f);
    RS_radarsSetRange(&radars_switch, 8000.0f);
    RS_commandCrossesUseVersusOrders(&command_cross_switch);
    controllers = 3; // both players'

    const VersusSettings *settings = RS_saveGetVersusRules(&current_saved_game, RS_levelHistoryGet(0, 0));
    if (settings) {
        if (!(settings->flags & VERSUS_FLAG_TARGETING_1))
            player_lock_settings[0] = 0;
        else if (!(settings->flags & VERSUS_FLAG_ADVANCED_TARGETING_1))
            player_lock_settings[0] = 1;
        else
            player_lock_settings[0] = 2;
        if (!(settings->flags & VERSUS_FLAG_TARGETING_2))
            player_lock_settings[1] = 0;
        else if (!(settings->flags & VERSUS_FLAG_ADVANCED_TARGETING_2))
            player_lock_settings[1] = 1;
        else
            player_lock_settings[1] = 2;
        player_has_r2_unit[0] = settings->has_droid[0];
        player_has_r2_unit[1] = settings->has_droid[1];
        player_health_shares[0] = (float)settings->health[0] * 0.01f;
        player_health_shares[1] = (float)settings->health[1] * 0.01f;
        RS_livesSet(&player_lives, 0, settings->lives);
        RS_livesSet(&player_lives, 1, settings->lives);
    }
    flags |= GAME_PLAYERS_HIT_EACH_OTHER | GAME_PLAYERS_GROW | GAME_PLAYERS_FADE | GAME_WINGMEN_GROW;
}

void LEVELversus::RS_levelStart()
{
    RS_levelLoad(this);
}

// What a player starts as in a multiplayer level (a PLAYER::PLAYER_TYPE): as the settings say.
int LEVELversus::RS_getPartPlayerType(int part, int player)
{
    return RS_saveGetVersusRules(&current_saved_game, RS_levelHistoryGet(0, 0))->player_types[player];
}

// What a player starts as when the level begins: the same.
int LEVELversus::RS_getFirstPlayerType(int player)
{
    return RS_saveGetVersusRules(&current_saved_game, RS_levelHistoryGet(0, 0))->player_types[player];
}

// LEVELversus::RS_update, every frame: ends the level when the time that its rules allow is over.
void LEVELversus::RS_update(float seconds, int is_paused)
{
    GAMElevel::RS_update(seconds, is_paused);
    VersusGame *versus = RS_frontendGetVersusGame();
    if (versus->type != 4 && RS_saveGetVersusRules(&current_saved_game, RS_levelHistoryGet(0, 0))->time_limit != 255
        && (finished_script_timers >> versus->time_limit_timer) & 1 && !RS_gamehubWasEndRequested()) {
        RS_setResult(0, 0);
        RS_gamehubRequestEnd(0);
    }
}

void LEVELversus::RS_playHitEffects(Message *message)
{
    RS_worldHitShowEffects(message);
    RS_hitPlaySound(message);
}
