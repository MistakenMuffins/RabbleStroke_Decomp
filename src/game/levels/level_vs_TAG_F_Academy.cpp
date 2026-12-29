// The class LEVEL_vs_TAG_F_Academy.

class type_info;
#pragma implementation "LEVEL_vs_TAG_F_Academy"

#include "hud/hud.h"
#include "levels/level.h"
#include "levels/levels.h"
#include "player/player.h"
#include "shading/layered_fog.h"
#include "sky/sky.h"

// The settings of the game of tag at the Imperial Academy. Its fog has two layers of its own.
void LEVEL_vs_TAG_F_Academy::RS_overrideDefaults()
{
    LEVELversus::RS_overrideDefaults();
    folder = "TAG_F_Academy";
    models.queue_parts = 300;
    models.queue_instances = 300;
    tiles.max_quad_tiles = 1792;
    tiles.quads_follow_landscape = 1;
    tiles.emboss_depth_scale = 2.5f;
    tiles.emboss_depth_scale_bias = 0.95f;
    tiles.fade_start = 900.0f;
    tiles.fade_end = 1200.0f;
    projected_shadow_alpha = 140;
    in_space = 0;
    has_gravity = 1;
    layered_fogs[0].layers[0].top_level = -21.1f;
    layered_fogs[0].layers[0].bottom_level = -146.2f;
    layered_fogs[0].near_distance = -184.2f;
    layered_fogs[0].far_distance = 90.9f;
    layered_fogs[0].max_intensity = 219;
    layered_fogs[0].layers[0].in_offset = -20.0f;
    layered_fogs[0].layers[0].color_up_near.r = 87;
    layered_fogs[0].layers[0].color_up_near.g = 94;
    layered_fogs[0].layers[0].color_up_near.b = 99;
    layered_fogs[0].layers[0].color_up_near.a = 255;
    layered_fogs[1].layers[0].top_level = -151.1f;
    layered_fogs[1].layers[0].bottom_level = -200.8f;
    layered_fogs[1].near_distance = 2.7f;
    layered_fogs[1].far_distance = 150.1f;
    layered_fogs[1].max_intensity = 205;
    layered_fogs[1].layers[0].color_up_near.r = 106;
    layered_fogs[1].layers[0].color_up_near.g = 133;
    layered_fogs[1].layers[0].color_up_near.b = 129;
    layered_fogs[1].layers[0].color_up_near.a = 255;
    layered_fog_flags = LAYERED_FOG_ON;
    far_distance = 8800.0f;
    RS_radarsSetCenterKind(&radars_switch, RADAR_AROUND_PLAYER, 0.0f);
    bots.bloke_plane_count = 1;
    vm_page_count = 116;
    frame_memory_size = 1900 * 1024;
    fifo_size = 1700 * 1024;
}

int LEVEL_vs_TAG_F_Academy::RS_getPartPlayerType(int part, int player)
{
    return PLAYER::PLAYER_TYPE_SNOW_SPEEDER;
}

int LEVEL_vs_TAG_F_Academy::RS_keepsPlayerType(int part, int player)
{
    return 1;
}

// Loads the game of tag at the Imperial Academy.
void LEVEL_vs_TAG_F_Academy::RS_levelStart()
{
    LEVELversus::RS_levelStart();
    RS_skyPrefsbeltNightCreate(15);
}
