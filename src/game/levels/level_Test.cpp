// The classes LEVELtest, LEVELtestSigmund, LEVELtestTony, LEVELtestThomas, LEVELtestAlisha and more.

class type_info;
#pragma implementation "LEVELtest"
#pragma implementation "LEVELtestSigmund"
#pragma implementation "LEVELtestTony"
#pragma implementation "LEVELtestThomas"
#pragma implementation "LEVELtestAlisha"
#pragma implementation "LEVELtestUnknown"

#include "hud/hud.h"
#include "levels/level.h"
#include "levels/levels.h"
#include "main/game_state.h"
#include "main/message_box.h"
#include "player/player.h"
#include "sky/sky.h"

int LEVELtest::RS_getPartPlayerType(int part, int player)
{
    return PLAYER::PLAYER_TYPE_LUKE_YAVIN;
}

int LEVELtest::RS_keepsPlayerType(int part, int player)
{
    return 1;
}

// The settings that the programmers' test levels share.
void LEVELtest::RS_overrideDefaults()
{
    GAMElevel::RS_overrideDefaults();
    folder = "test01";
    in_space = 0;
    cockpit_view_angle = 70.0f;
    view_angle = 70.0f;
    matrix_count = 2048;
    far_distance = 250.0f;
    laser_light_size = 2.5f;
    projected_shadow_alpha = 170;
    frame_memory_size = 512 * 1024;
    vm_page_count = 384;
    portal_flags = 2;
    player_count = 1;
    bloom.is_filled_in = 1;
    models.unk_10 = 1;
    RS_playerSetStartWeapons(0, test_start_weapons);
}

// Loads one of the programmers' test levels.
void LEVELtest::RS_levelStart()
{
    RS_levelLoad(this);
    player_manager->flags |= PLAYERS_NEAR_CAMERA;
    if (!RS_skyCreate(0, 0))
        RS_skyStarsCreate(15);
}

void LEVELtest::RS_free()
{
    GAMElevel::RS_free();
}

void LEVELtest::RS_update(float seconds, int is_paused)
{
    GAMElevel::RS_update(seconds, is_paused);
}

int LEVELtestSigmund::RS_getPartPlayerType(int part, int player)
{
    return PLAYER::PLAYER_TYPE_LUKE_SNOW_SPEEDER;
}

// The settings of a programmer's test level, on foot.
void LEVELtestSigmund::RS_overrideDefaults()
{
    GAMElevel::RS_overrideDefaults();
    folder = "testSigmund";
    in_space = 0;
    far_distance = 800.0f;
    RS_radarsSetCenterKind(&radars_switch, RADAR_AROUND_CAMERA, 0.0f);
    RS_radarsSetRange(&radars_switch, 1000.0f);
    RS_radarsSetGoalFade(&radars_switch, 0.0f, 0.0001f);
    matrix_count = 4224;
}

void LEVELtestSigmund::RS_levelStart()
{
    RS_levelLoad(this);
    if (!RS_skyCreate(0, 0)) {
        RS_skyHothCreate(15, 0);
    }
}

int LEVELtestTony::RS_getPartPlayerType(int part, int player)
{
    return PLAYER::PLAYER_TYPE_XWING;
}

// The settings of a programmer's test level.
void LEVELtestTony::RS_overrideDefaults()
{
    GAMElevel::RS_overrideDefaults();
    far_distance = 250.0f;
    folder = "testTony";
    player_count = 1;
    projected_shadow_alpha = 160;
    matrix_count = 12 * 1024;
    far_distance = 400.0f;
    RS_playerSetStartWeapons(0, test_tony_start_weapons);
}

int LEVELtestThomas::RS_getPartPlayerType(int part, int player)
{
    return PLAYER::PLAYER_TYPE_LUKE_STORM_TROOPER;
}

// The settings of a programmer's test level.
void LEVELtestThomas::RS_overrideDefaults()
{
    GAMElevel::RS_overrideDefaults();
    folder = "testThomas";
    far_distance = 800.0f;
}

void LEVELtestThomas::RS_levelStart()
{
    RS_levelLoad(this);
    RS_skyCreate(0, 0);
}

int LEVELtestAlisha::RS_getPartPlayerType(int part, int player)
{
    return PLAYER::PLAYER_TYPE_LUKE_STORM_TROOPER;
}

// The settings of a level for trying things out: only its glow is different.
void LEVELtestAlisha::RS_overrideDefaults()
{
    GAMElevel::RS_overrideDefaults();
    bloom.illum_source = 1;
    bloom.gauss_amplify = 10;
    bloom.gauss_tap_scale = 0.5f;
    bloom.color.r = 255;
    bloom.color.g = 255;
    bloom.color.b = 255;
    bloom.color.a = 100;
    bloom.is_filled_in = 1;
    far_distance = 400.0f;
    folder = "testAlisha";
}

// Loads a programmer's test level.
void LEVELtestAlisha::RS_levelStart()
{
    RS_levelLoad(this);
    RS_gameFlagsSet(1, GAME_FLAG_HELD);
    RS_skyCreate(0, 0);
}

// The settings of a test level.
void LEVELtestUnknown::RS_overrideDefaults()
{
    GAMElevel::RS_overrideDefaults();
    folder = "LEVELtestUnknown";
}
