// The class LEVEL_coop_10_DS2.

class type_info;
#pragma implementation "LEVEL_coop_10_DS2"

#include "graphics/view.h"
#include "graphics/viewport.h"
#include "hud/pause.h"
#include "levels/level.h"
#include "player/player.h"
#include "player/player_config.h"
#include "sky/sky.h"
#include "weapons/laser.h"

// The settings of the attack on the second Death Star for two players together.
void LEVEL_coop_10_DS2::RS_overrideDefaults()
{
    LEVELcoop::RS_overrideDefaults();
    folder = "coop_10_DS2";
    object_node_count = max_object_count * 11;
    if (part == 0) {
        in_space = 1;
        has_gravity = 1;
        models.queue_parts = 5400;
        models.queue_instances = 1560;
        tiles.max_quad_tiles = 3584;
        tiles.emboss_depth_scale = 2.5f;
        tiles.emboss_depth_scale_bias = 0.95f;
        tiles.fade_start = 900.0f;
        tiles.fade_end = 1200.0f;
        tiles.emboss_off_distance = 350.0f;
        tiles.normal_general_bend = 0.294f;
        tiles.normal_height_bend = 0.009f;
        tiles.normal_bend_bias = 0.0f;
        far_distance = 4000.0f;
        player_manager_start_flags = PLAYERS_NO_CHASE_CAMERA;
        vm_page_count = 191;
        fifo_size = 1600 * 1024;
        frame_memory_size = 1000 * 1024;
        shadow_camera_distance = 300.0f;
    } else {
        portal_flags = 12;
        in_space = 1;
        has_gravity = 1;
        player_manager_start_flags = PLAYERS_ONE_START_SHOT | PLAYERS_WITHOUT_GROUND | PLAYERS_NO_CHASE_CAMERA;
        far_distance = 24000.0f;
        vm_page_count = 116;
        fifo_size = 1500 * 1024;
        frame_memory_size = 1000 * 1024;
        cutscene_memory = &coop_death_star_cutscene_memory;
    }
    projected_shadow_alpha = 150;
}

// What the player starts as in the attack on the second Death Star: like in all levels, but with the small Millennium Falcon,
// which fits inside.
int LEVEL_coop_10_DS2::RS_getPlayerType(int player)
{
    int type = GAMElevel::RS_getPlayerType(player);
    if (type == PLAYER::PLAYER_TYPE_FALCON)
        type = PLAYER::PLAYER_TYPE_FALCON_SMALL;
    return type;
}

int LEVEL_coop_10_DS2::RS_getPartPlayerType(int part, int player)
{
    if (player == 1)
        return PLAYER::PLAYER_TYPE_FALCON;
    return PLAYER::PLAYER_TYPE_XWING;
}

int LEVEL_coop_10_DS2::RS_keepsPlayerType(int part, int player)
{
    return 1;
}

// Loads the second Death Star for two players together. The X-wing flies as fast as the Millennium Falcon there.
void LEVEL_coop_10_DS2::RS_levelStart()
{
    LEVELcoop::RS_levelStart();
    RS_skyStarsCreate(15);
    player_configs.entries[PLAYER::PLAYER_TYPE_XWING]->RS_copySpeeds(player_configs.entries[PLAYER::PLAYER_TYPE_FALCON]);
    RS_renderRegisterPass(main_renderer, 3, 0, RS_deathStar2DrawEffects);
    RS_resetBattle();
    RS_ds2ShieldMakeBall();
}

// The end of a part of the second Death Star for two players: frees the ball of the shields, and takes back the pass that LEVEL_coop_10_DS2::RS_levelStart has added.
void LEVEL_coop_10_DS2::RS_free()
{
    RS_ds2ShieldFreeBall();
    RS_renderUnregisterPass(main_renderer, 3);
    GAMElevel::RS_free();
}

// Draws the objects of GRP_FX_POST_ORTHOGONAL_RENDER of the second Death Star flat on the screen, as a pass of the renderer.
void RS_deathStar2DrawEffects(int, Viewport *viewport, ViewCamera *)
{
    float projection[4][4];

    RS_mtx44Ortho(projection, 240.0f, -240.0f, -320.0f, 320.0f, 0.0f, 100000.0f);
    RS_viewportPushProjection(viewport, projection, 1, 1);
    RS_objectDrawAllOfType(GRP_FX_POST_ORTHOGONAL_RENDER, 3);
    RS_viewportPopProjection(viewport, 1);
}

// Updates the attack on the second Death Star for two players together, and the battle in its first part.
void LEVEL_coop_10_DS2::RS_update(float seconds, int is_paused)
{
    GAMElevel::RS_update(seconds, is_paused);
    if (!is_paused) {
        if (part == 0)
            RS_updateBattle(seconds);
    }
}
