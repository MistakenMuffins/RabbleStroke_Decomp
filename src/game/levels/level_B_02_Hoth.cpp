// The class LEVEL_B_02_Hoth.

class type_info;
#pragma implementation "LEVEL_B_02_Hoth"

#include "audio/events.h"
#include "levels/level.h"
#include "levels/levels.h"
#include "player/player.h"

// The settings of the bonus level on Hoth: parts 0 and 1 on foot, the others in space.
void LEVEL_B_02_Hoth::RS_overrideDefaults()
{
    LEVELbonus::RS_overrideDefaults();
    folder = "B_02_Hoth";
    if (part <= 1) {
        if (part == 0)
            portal_flags |= 2;
        in_space = 0;
        has_gravity = 1;
        portal_effect_kind |= 2;
        if (part == 0) {
            sound.unk_6 = 1;
            sound.unk_0 = 0.5f;
            sound.ground_kind = 5;
            sound.surface = SURFACE_SNOW;
            sound.unk_40 = 2;
            sound.unk_8 = 340.0f;
            sound.unk_2c = 1.5f;
            sound.unk_1c = -5.0f;
            sound.unk_c = 1.0f;
            sound.unk_10 = 0.0f;
            sound.unk_14 = 0.8f;
            sound.unk_18 = 0.9f;
            sound.unk_20 = 0.0f;
            sound.unk_24 = 0.0f;
            sound.unk_28 = 0.0f;
            sound.unk_30 = 10;
            sound.unk_34 = 0.5f;
            sound.unk_38 = 100000.0f;
            sound.unk_3c = 0;
            sound.reverb.is_on = 1;
            sound.reverb.time = 0.6f;
            sound.reverb.pre_delay = 0.01f;
            sound.reverb.damping = 0.8f;
            sound.reverb.coloration = 0.67f;
            sound.reverb.crosstalk = 1.0f;
            sound.reverb.mix = 1.0f;
            sound.unk_74 = 1;
            sound.unk_78 = 0;
        } else {
            sound.ground_kind = 5;
            sound.unk_6 = 0;
            sound.surface = SURFACE_SNOW;
            sound.reverb.is_on = 0;
        }
        models.first_shade_count = 0;
        models.second_shade_count = 4;
        models.first_picture_count = 0;
        models.second_picture_count = 0;
        EffectSettings &effects = this->effects;
        effects.shockwave_count = 1;
        effects.shocksphere_count = 1;
        effects.RS_setWaterRippleCount(0, 0);
        effects.contrails.con_trail_count = 0;
        effects.blast_wave_count = 1;
        flags |= GAME_COPIES_ALL_COLORS;
        texture_counts[0] = 3;
        texture_counts[1] = 5;
        texture_counts[2] = 7;
        texture_counts[3] = 8;
        texture_counts[4] = 8;
        models.first_picture_count = 0;
        models.second_picture_count = 0;
        if (part == 0) {
            matrix_count = 4096;
            vm_page_count = 190;
            fifo_size = 450 * 1024;
            frame_memory_size = 700 * 1024;
            lightmap_block_count = 924;
            cutscene_memory = &hoth_cutscene_memory;
        } else {
            matrix_count = 2048;
            vm_page_count = 216;
            fifo_size = 400 * 1024;
            frame_memory_size = 900 * 1024;
            texture_buffer_size = 4 * 1024 * 1024;
            lightmap_block_count = 2000;
        }
    } else {
        in_space = 1;
        has_gravity = 0;
        sound.unk_6 = 2;
        matrix_count = 64;
        fifo_size = 1500 * 1024;
        frame_memory_size = 1000 * 1024;
        far_distance = 15000.0f;
    }
}

// What a player starts as: Han on foot in the first two parts, then the Millennium Falcon.
int LEVEL_B_02_Hoth::RS_getPartPlayerType(int part, int player)
{
    if (part <= 1)
        return PLAYER::PLAYER_TYPE_HAN_EMPIRE;
    return PLAYER::PLAYER_TYPE_FALCON;
}

int LEVEL_B_02_Hoth::RS_keepsPlayerType(int part, int)
{
    return part <= 1;
}

// Loads the bonus level on Hoth. Its last part is in space.
void LEVEL_B_02_Hoth::RS_levelStart()
{
    LEVELbonus::RS_levelStart();
    if (part == 2) {
        RS_skyCreate(0, 0);
        player_manager->flags |= PLAYERS_WITHOUT_GROUND;
    }
}

void LEVEL_B_02_Hoth::RS_startAmbience()
{
    RS_eventTurnOn("atmo_hoth_int");
}

void LEVEL_B_02_Hoth::RS_stopAmbience()
{
    RS_eventTurnOff("atmo_hoth_int");
}
