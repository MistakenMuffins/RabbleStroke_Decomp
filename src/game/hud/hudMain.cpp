#include "graphics/view.h"
#include "hud/captions.h"
#include "hud/hud.h"
#include "hud/target_computer.h"
#include "player/player.h"

// The displays over the picture of the game, not there yet.
Hud game_hud;

// Makes the whole HUD ready for a level: that of one player or of two. Does nothing while it is hidden.
void RS_hudInit(Hud *hud)
{
    if (!hud->is_hidden) {
        hud->player_count = RS_viewGetCount() == 1 ? 1 : 2;
        for (unsigned int i = 0; i < hud->player_count; i++) {
            hud->opacity[i] = 1.0f;
            hud->fade[i] = 1.0f;
            hud->is_on_panels[i] = 0;
        }
        RS_radarsInit(&radars_switch);
        RS_crosshairsInit(&crosshairs_switch);
        RS_hintsInit(&hints_switch);
        RS_healthDisplaysInit(&health_display_switch);
        RS_hudTimersInit(&hud_timers);
        RS_targetDisplaysInit(&target_display_switch);
        RS_targetCompInit(&target_computer_switch);
        RS_commandCrossesInit(&command_cross_switch);
        RS_captionsInit(&caption_queue);
        RS_pauseSetForbidden(0);
        hud->is_on = 1;
    }
}

// Removes the whole HUD of a level.
void RS_hudFree(Hud *hud)
{
    if (hud->is_on) {
        RS_hintsFree(&hints_switch);
        RS_crosshairsFree(&crosshairs_switch);
        RS_radarsFree(&radars_switch);
        RS_healthDisplaysFree(&health_display_switch);
        RS_hudTimersFree(&hud_timers);
        RS_targetDisplaysFree(&target_display_switch);
        RS_targetCompFree(&target_computer_switch);
        RS_commandCrossesFree(&command_cross_switch);
        RS_captionsFree(&caption_queue);
        hud->is_on = 0;
    }
}

// Updates the whole HUD for one frame: the captions, and unless it is hidden the radars, hints, crosshairs, health, timers, targeting displays and
// command crosses.
void RS_hudUpdate(Hud *hud, float seconds)
{
    if (hud->is_on) {
        RS_captionsUpdate(&caption_queue, seconds);
        if (!hud->is_hidden) {
            for (unsigned int i = 0; i < player_manager->RS_getCount(); i++)
                hud->is_on_panels[i] = 0;
            RS_radarsUpdate(&radars_switch, seconds);
            RS_hintsUpdate(&hints_switch, seconds);
            RS_crosshairsUpdate(&crosshairs_switch, seconds);
            RS_healthDisplaysUpdate(&health_display_switch, seconds);
            RS_hudTimersUpdate(&hud_timers, seconds);
            RS_targetDisplaysUpdate(&target_display_switch, seconds);
            RS_targetCompUpdate(&target_computer_switch, seconds);
            RS_commandCrossesUpdate(&command_cross_switch, seconds);
        }
    }
}

// Draws everything of the display that isn't in the world: radars, crosshairs, hints, health and command crosses.
void RS_hudPanels(Hud *hud)
{
    if (hud->is_on && !hud->is_hidden) {
        RS_shadingResetMaterial(shading_state);
        RS_hudSetScaleForScreen();
        RS_radarsDraw(&radars_switch);
        RS_crosshairsDraw(&crosshairs_switch);
        RS_hintsDraw(&hints_switch);
        RS_healthDisplaysDraw(&health_display_switch);
        RS_commandCrossesDraw(&command_cross_switch);
        RS_hudTimersDraw(&hud_timers);
    }
}

// Draws the parts of a player's HUD that hang in his cockpit: health, crosshair, command cross and radar, each on a panel of its own. Only if the
// cockpit has them; then they are not drawn over the picture as well.
void RS_hudDrawOnPanels(Hud *hud, int player)
{
    hud->is_on_panels[player] = 0;

    PLAYERcraft *craft = player_manager->RS_getCraft(player);

    if (craft && craft->cockpit && RS_cockpitGetPanelMatrices(craft->cockpit, hud->panels[player])) {
        hud->is_on_panels[player] = 1;
        RS_shadingResetMaterial(shading_state);
        RS_healthDisplaysDrawOnPanel(&health_display_switch, player, hud->panels[player][HUD_PANEL_HEALTH]);
        RS_crosshairsDrawOnPanel(&crosshairs_switch, player, hud->panels[player][HUD_PANEL_CROSSHAIR]);
        RS_commandCrossesDrawOnPanel(&command_cross_switch, player, hud->panels[player][HUD_PANEL_COMMAND_CROSS]);
        RS_radarsDrawOnPanel(&radars_switch, player, hud->panels[player][HUD_PANEL_RADAR]);
    }
}

// Hides the HUD of one player, or of all (-1). Does nothing without is_at_once.
// BUG: for all players it also writes the opacity of player -1 at the end.
void RS_hudHide(Hud *hud, int is_at_once, int player)
{
    if (player < 0) {
        for (unsigned int i = 0; i < hud->player_count; i++)
            RS_hudHide(hud, is_at_once, i);
    }
    if (is_at_once)
        hud->opacity[player] = 0.0f;
}

// Shows the HUD of one player, or of all (-1). Does nothing without is_at_once.
// BUG: as in RS_hudHide.
void RS_hudShow(Hud *hud, int is_at_once, int player)
{
    if (player < 0) {
        for (unsigned int i = 0; i < hud->player_count; i++)
            RS_hudShow(hud, is_at_once, i);
    }
    if (is_at_once)
        hud->opacity[player] = 1.0f;
}

// Puts back the settings of the radars, the command crosses and the targeting displays, before a level sets its own.
void RS_hudResetSettings(Hud *) // not used
{
    RS_radarsResetSettings(&radars_switch);
    RS_commandCrossesUseUsualOrders(&command_cross_switch);
    RS_targetDisplaysResetColors(&target_display_switch);
}
