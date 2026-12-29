// The class LEVEL_W_02_Ep2.

class type_info;
#pragma implementation "LEVEL_W_02_Ep2"

#include "audio/events.h"
#include "hud/hud.h"
#include "levels/level.h"
#include "levels/levels.h"
#include "player/player.h"

// The settings of the level of the second film: in space, then on foot, then in space again.
void LEVEL_W_02_Ep2::RS_overrideDefaults()
{
    RS_gameCreateLandscapeSettings(this);
    LEVELcamp::RS_overrideDefaults();
    folder = "W_02_Ep2";
    switch (part) {
    case 0:
        far_distance = 8800.0f;
        in_space = 1;
        sound.unk_6 = 2;
        has_gravity = 0;
        sound.unk_70 = 0;
        frame_memory_size = 512 * 1024;
        texture_buffer_size = 8000 * 1024;
        break;
    case 1:
        texture_buffer_size = 3192 * 1024;
        in_space = 0;
        has_gravity = 1;
        landscape->texture_weight = 4.0f;
        sound.unk_70 = 0;
        sound.reverb.is_on = 0;
        sound.unk_60 = 1;
        sound.unk_6 = 3;
        far_distance = 800.0f;
        sound.surface = SURFACE_DIRT;
        sound.unk_64 = 200;
        sound.unk_6c = 50;
        sound.unk_0 = 0.5f;
        sound.unk_68 = 300;
        RS_radarsSetCenterKind(&radars_switch, RADAR_AROUND_CAMERA, 0.0f);
        RS_radarsSetRange(&radars_switch, 1000.0f);
        RS_radarsSetGoalFade(&radars_switch, 0.0f, 0.0001f);
        models.second_shade_count = 12;
        models.first_shade_count = 2;
        models.first_picture_count = 0;
        models.second_picture_count = 0;
        effects.RS_setWaterRippleCount(1, 1);
        matrix_count = 4200;
        frame_memory_size = 1200 * 1024;
        vm_page_count = 541;
        fifo_size = 1600 * 1024;
        flags |= GAME_COPIES_ALL_COLORS;
        break;
    case 2:
        in_space = 1;
        has_gravity = 0;
        far_distance = 8800.0f;
        sound.unk_6 = 2;
        sound.unk_70 = 0;
        frame_memory_size = 512 * 1024;
        texture_buffer_size = 8000 * 1024;
        break;
    }
}

// What the player starts as in each part of the level of the second film: an X-wing, Wedge on foot, then a Jedi starfighter.
int LEVEL_W_02_Ep2::RS_getPartPlayerType(int part, int player)
{
    switch (part) {
    case 0:
        return PLAYER::PLAYER_TYPE_XWING;
    case 1:
        return PLAYER::PLAYER_TYPE_WEDGE;
    case 2:
        return PLAYER::PLAYER_TYPE_JSF;
    default:
        return PLAYER::PLAYER_TYPE_AWING;
    }
}

int LEVEL_W_02_Ep2::RS_keepsPlayerType(int part, int player)
{
    return 0;
}

// Loads the level of the second film. Its last part is in space.
void LEVEL_W_02_Ep2::RS_levelStart()
{
    LEVELcamp::RS_levelStart();
    RS_skyCreate(0, 0);
    if (part == 2)
        player_manager->flags |= PLAYERS_WITHOUT_GROUND;
}

void LEVEL_W_02_Ep2::RS_startAmbience()
{
    if (part == 1)
        RS_eventTurnOn("atmo_geonosis");
}

void LEVEL_W_02_Ep2::RS_stopAmbience()
{
    if (part == 1)
        RS_eventTurnOff("atmo_geonosis");
}
