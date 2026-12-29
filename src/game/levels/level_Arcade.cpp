// The class LEVEL_Arcade.

class type_info;
#pragma implementation "LEVEL_Arcade"

#include "arcade/arcade.h"
#include "graphics/rendering.h"
#include "graphics/view.h"
#include "hud/hud.h"
#include "hud/pause.h"
#include "levels/level.h"
#include "levels/level_special.h"
#include "main/saved_game.h"
#include "math/vector.h"

// The settings of the old arcade games: a level without players of its own, and with a glow.
void LEVEL_Arcade::RS_overrideDefaults()
{
    player_count = 1;
    level_mode.is_coop = 0;
    GAMElevel::RS_overrideDefaults();
    folder = "arcade";
    flags |= GAME_IS_ARCADE;
    has_players = 0;
    game_hud.is_hidden = 1;
    arcade_level = this;
    bloom.illum_source = 1;
    bloom.gauss_amplify = 8;
    bloom.gauss_tap_scale = 1.0f;
    bloom.color.r = 255;
    bloom.color.g = 255;
    bloom.color.b = 245;
    bloom.color.a = 255;
    bloom.is_filled_in = 1;
    display_mode = "frontend_aa";
    frame_memory_size = 1024 * 1024;
    far_distance = 400.0f;
}

// Loads the level of the arcade games: starts the one that was chosen, and puts its own functions into the passes of the renderer.
void LEVEL_Arcade::RS_levelStart()
{
    RS_levelLoad(this);
    RS_pauseSetForbidden(0);

    SavedGame *saved = &current_saved_game;

    RS_arcadeStart(arcade_game, &saved->arcade_records, 0);

    Renderer *renderer = main_renderer;

    RS_renderRegisterPass(renderer, 0, 1, RS_arcadeDrawGlowPass);
    RS_renderRegisterPass(renderer, 2, 1, RS_arcadeDrawEffectsPass);
    RS_renderRegisterPass(renderer, 3, 1, 0);
    RS_renderRegisterPass(renderer, 4, 1, RS_arcadeDrawPicturesPass);
}

// The end of the arcade games: the passes of the renderer are as before, and new records make the game save.
void LEVEL_Arcade::RS_free()
{
    Renderer *renderer = main_renderer;

    RS_renderUnregisterPass(renderer, 0);
    RS_renderUnregisterPass(renderer, 2);
    RS_renderUnregisterPass(renderer, 3);
    RS_renderUnregisterPass(renderer, 4);
    if (RS_arcadeEnd())
        current_saved_game.is_changed = 1;
    GAMElevel::RS_free();
    arcade_level = 0;
}

// Updates the level of the arcade games for one frame, then the games.
void LEVEL_Arcade::RS_update(float seconds, int is_paused)
{
    GAMElevel::RS_update(seconds, is_paused);
    RS_arcadeUpdate(seconds, is_paused);
}

// Puts the camera of the arcade games in the middle of the level, not turned.
void LEVEL_Arcade::RS_updateCameras(float)
{
    Matrix34 matrix;

    RS_mtxIdentity(matrix);
    RS_cameraSetMatrix(RS_viewGet(0)->camera, matrix);
}

// Draws the effects of the arcade games' level, as a pass of the renderer (LEVEL_Arcade::RS_levelStart).
void RS_arcadeDrawEffectsPass(int, Viewport *, ViewCamera *)
{
    RS_fxDraw();
}

// Draws the pictures of the arcade games again, without their glow, and the fade over them, as a pass of the renderer.
void RS_arcadeDrawPicturesPass(int, Viewport *viewport, ViewCamera *)
{
    RS_arcadeDraw(viewport, 0);
    RS_pauseDrawFade(viewport);
}

// Draws the pictures of the arcade games, as a pass of the renderer.
void RS_arcadeDrawGlowPass(int, Viewport *viewport, ViewCamera *)
{
    RS_arcadeDraw(viewport, 1);
}
