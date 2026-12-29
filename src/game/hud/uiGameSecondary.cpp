#include "graphics/view.h"
#include "graphics/viewport.h"
#include "hud/hud.h"
#include "main/saved_game.h"
#include "math/vector.h"
#include "math_asm.h"
#include "models/model.h"
#include "objects/object.h"
#include "player/player.h"
#include "weapons/weapon.h"

// The crosshairs of all players, which are off until RS_crosshairsInit makes them, and their pictures.
Crosshairs crosshairs_switch;

CrosshairData crosshair_data;

// Where the bars of the two charges begin in Crosshair::charge_palette. The first bar of the second one is also the last of the laser.
enum { CROSSHAIR_LASER_BARS = 1, CROSSHAIR_CHARGE_BARS = 72 };

// Makes the crosshairs: loads their pictures, and gives each player's crosshair its first values.
void RS_crosshairsInit(Crosshairs *crosshairs)
{
    crosshairs->is_on = 1;
    crosshair_data.numbers.RS_init("sLfNumbers", 1);
    crosshair_data.frame.RS_init("sPwrUpFrame", 1);
    RS_imageSetAlphaTexture(&crosshair_data.frame, "sPwrUpFrameAlpha");
    crosshair_data.frame.RS_useScreenPixels();
    crosshair_data.frame_c.RS_init("sPwrUpFrame", 1);
    RS_imageSetAlphaTexture(&crosshair_data.frame_c, "sPwrUpFrameAlphaC");
    crosshair_data.frame_c.RS_useScreenPixels();
    crosshair_data.spread.RS_init("sPwrUpSpread", 1);
    RS_imageSetAlphaTexture(&crosshair_data.spread, "sPwrUpSpreadAlpha");
    crosshair_data.spread_b.RS_init("sPwrUpSpread", 1);
    crosshair_data.button_a.RS_init("sPwrUpButtonA", 1);
    crosshair_data.button_b.RS_init("sPwrUpButtonB", 1);
    crosshair_data.seconds[CROSSHAIR_SECOND_P].RS_init("sPwrUpSecC", 1);
    RS_imageSetAlphaTexture(&crosshair_data.seconds[CROSSHAIR_SECOND_P], "sPwrUpSecP");
    crosshair_data.seconds[CROSSHAIR_SECOND_P].RS_useScreenPixels();
    crosshair_data.seconds[CROSSHAIR_SECOND_H].RS_init("sPwrUpSecC", 1);
    RS_imageSetAlphaTexture(&crosshair_data.seconds[CROSSHAIR_SECOND_H], "sPwrUpSecH");
    crosshair_data.seconds[CROSSHAIR_SECOND_H].RS_useScreenPixels();
    crosshair_data.seconds[CROSSHAIR_SECOND_PH].RS_init("sPwrUpSecC", 1);
    RS_imageSetAlphaTexture(&crosshair_data.seconds[CROSSHAIR_SECOND_PH], "sPwrUpSecPH");
    crosshair_data.seconds[CROSSHAIR_SECOND_PH].RS_useScreenPixels();

    for (unsigned int i = 0; i < game_hud.player_count; i++) {
        Crosshair *crosshair;

        crosshair_data.crosshairs[i] = crosshair = new Crosshair;
        crosshair->unk_0 = 0;
        crosshair->unk_4 = 0.0f;
        crosshair->unk_8 = CROSSHAIR_WEAPON_NONE;
        crosshair->model = 0;
        crosshair->angle = 0.0f;
        crosshair->unk_71 = 0;
        crosshair->unk_70 = 0;
        crosshair->upgrade = 0;
        crosshair->hides_button_a = 0;
        crosshair->fade = crosshair->first_fade = 1.0f;
        for (unsigned int j = 0; j < CROSSHAIR_WEAPON_COUNT; j++) {
            crosshair->weapons[j].fade = 0.0f;
            crosshair->weapons[j].model = 0;
            crosshair->weapons[j].ammo = 0;
            crosshair->weapons[j].kind = CROSSHAIR_WEAPON_NONE;
            crosshair->weapons[j].weapon = 0;
            crosshair->weapons[j].character_weapons = 0;
        }
        crosshair->glow.RS_setLight(1.4f, 40, crosshair_glow_color, 50, 125);
        crosshair->charge_palette = RS_imageCopyPalette(&crosshair_data.spread);
        RS_crosshairsSetCharge(crosshairs, i, 0.0f);
        RS_crosshairsSetLaserCharge(crosshairs, i, 0.0f);
    }
}

// Removes the crosshairs of all players and their pictures.
void RS_crosshairsFree(Crosshairs *crosshairs)
{
    for (unsigned int i = 0; i < game_hud.player_count; i++) {
        Crosshair *crosshair = crosshair_data.crosshairs[i];

        if (crosshair->model)
            RS_modelInstanceRemove(crosshair->model);
        for (unsigned int j = 0; j < CROSSHAIR_WEAPON_COUNT; j++) {
            if (crosshair->weapons[j].model)
                RS_modelInstanceRemove(crosshair->weapons[j].model);
        }
        delete crosshair->charge_palette;
        delete crosshair;
    }
    RS_imageFree(&crosshair_data.numbers);
    RS_imageFree(&crosshair_data.frame);
    RS_imageFree(&crosshair_data.frame_c);
    RS_imageFree(&crosshair_data.spread);
    RS_imageFree(&crosshair_data.spread_b);
    RS_imageFree(&crosshair_data.button_a);
    RS_imageFree(&crosshair_data.button_b);
    RS_imageFree(&crosshair_data.seconds[CROSSHAIR_SECOND_P]);
    RS_imageFree(&crosshair_data.seconds[CROSSHAIR_SECOND_H]);
    RS_imageFree(&crosshair_data.seconds[CROSSHAIR_SECOND_PH]);
    crosshairs->is_on = 0;
}

// Updates the crosshairs of all players for one frame: turns the models of the weapons next to them, lets the parts for the two buttons and these
// weapons appear and disappear, and counts the ammo. A weapon that has disappeared is removed.
void RS_crosshairsUpdate(Crosshairs *crosshairs, float seconds)
{
    for (unsigned int i = 0; i < game_hud.player_count; i++) {
        Crosshair *crosshair = crosshair_data.crosshairs[i];

        crosshair->angle = RS_remainder(crosshair->angle - seconds * 45.0f, 360.0f);
        RS_hudGlowUpdate(&crosshair->glow, seconds);

        if (crosshair->fade < 0.0f) {
            if ((crosshair->fade += seconds * 2.0f) > 0.0f)
                crosshair->fade = 0.0f;
        }
        if (crosshair->fade > 0.0f) {
            if ((crosshair->fade += seconds * 2.0f) > 1.0f)
                crosshair->fade = 1.0f;
        }

        if (crosshair->first_fade < 0.0f) {
            if ((crosshair->first_fade += seconds * 2.0f) > 0.0f)
                crosshair->first_fade = 0.0f;
        }
        if (crosshair->first_fade > 0.0f) {
            if ((crosshair->first_fade += seconds * 2.0f) > 1.0f)
                crosshair->first_fade = 1.0f;
        }

        RS_crosshairUpdateAmmo(i);

        for (unsigned int j = 0; j < CROSSHAIR_WEAPON_COUNT; j++) {
            if (crosshair->weapons[j].kind == CROSSHAIR_WEAPON_NONE)
                continue;

            crosshair->weapons[j].flash = RS_max(crosshair->weapons[j].flash - seconds, 0.0f);

            if (crosshair->weapons[j].fade < 0.0f) {
                crosshair->weapons[j].fade += seconds;
                if (crosshair->weapons[j].fade >= 0.0f) {
                    RS_frameQueueWaitForLastPicture();
                    RS_modelInstanceRemove(crosshair->weapons[j].model);
                    crosshair->weapons[j].model = 0;
                    crosshair->weapons[j].kind = CROSSHAIR_WEAPON_NONE;
                }
            } else {
                crosshair->weapons[j].fade += seconds;
                if (crosshair->weapons[j].fade > 1.0f)
                    crosshair->weapons[j].fade = 1.0f;
            }
        }
    }
}

// A hint uses the second button of a player's weapons, or doesn't any more: they may not fire with it, and the part of the crosshair for it
// disappears.
void RS_crosshairsSetButtonALocked(Crosshairs *crosshairs, int player, int is_locked)
{
    if (crosshairs->is_on) {
        if (is_locked) {
            RS_ownerBroadcastWeaponEvent(player_manager->RS_getPlayer(player), WEAPON_EVENT_LOCK_SECOND, 0);
            crosshair_data.crosshairs[player]->fade = -RS_abs(crosshair_data.crosshairs[player]->fade);
        } else {
            RS_ownerBroadcastWeaponEvent(player_manager->RS_getPlayer(player), WEAPON_EVENT_UNLOCK_SECOND, 0);
            if ((crosshair_data.crosshairs[player]->fade = -RS_abs(crosshair_data.crosshairs[player]->fade)) <= 0.0f) // always, so that it starts again
                crosshair_data.crosshairs[player]->fade = 0.01f;
        }
    }
}

// A hint uses the first button of a player's weapons, or doesn't any more: they may not fire with it, and the part of the crosshair for it
// disappears.
void RS_crosshairsSetButtonBLocked(Crosshairs *crosshairs, int player, int is_locked)
{
    if (crosshairs->is_on) {
        if (is_locked) {
            if (player_manager->RS_getPlayer(player))
                RS_ownerBroadcastWeaponEvent(player_manager->RS_getPlayer(player), WEAPON_EVENT_LOCK_FIRST, 0);
            crosshair_data.crosshairs[player]->first_fade = -RS_abs(crosshair_data.crosshairs[player]->first_fade);
        } else {
            if (player_manager->RS_getPlayer(player))
                RS_ownerBroadcastWeaponEvent(player_manager->RS_getPlayer(player), WEAPON_EVENT_UNLOCK_FIRST, 0);
            if ((crosshair_data.crosshairs[player]->first_fade = -RS_abs(crosshair_data.crosshairs[player]->first_fade)) <= 0.0f) // always, so that it starts again
                crosshair_data.crosshairs[player]->first_fade = 0.01f;
        }
    }
}

// Colors the bars of a charge at the crosshair: as many as there is charge, from the last one down, from one color to another. The others are cleared.
void RS_crosshairColorChargeBars(unsigned short *colors, int last, const Color *from, const Color *to, float charge)
{
    int filled = (int)(last * charge);
    float step = 1.0f / filled;
    float part = 0.0f;
    int i = last;

    for (; i > last - filled; i--) {
        int r = from->r + (int)((to->r - from->r) * part);
        int g = from->g + (int)((to->g - from->g) * part);
        int b = from->b + (int)((to->b - from->b) * part);

        // 0x8000: opaque, with 5 bits for each part
        colors[i] = 0x8000 | (r >> 3) << 10 | (g >> 3) << 5 | b >> 3;
        part += step;
    }
    for (; i >= 0; i--)
        colors[i] = 0;
}

// The name of the model of a kind of weapon, or 0.
static inline const char *RS_getWeaponModelName(int kind)
{
    switch (kind) {
    case CROSSHAIR_WEAPON_MISSILE:
    case CROSSHAIR_WEAPON_MISSILE_SECOND:
        return "wireOverlayMissile";
    case CROSSHAIR_WEAPON_TORPEDO:
        return "wireOverlayTorpedo";
    case CROSSHAIR_WEAPON_CLUSTER_MISSILE:
        return "wireOverlayClusterMissile";
    case CROSSHAIR_WEAPON_BOMB:
        return "wireOverlayBomb";
    case CROSSHAIR_WEAPON_GRENADE:
        return "wireOverlayLukesHothGrenade";
    case CROSSHAIR_WEAPON_RIFLE:
        return "wireOverlayStormtrooperRifle";
    case CROSSHAIR_WEAPON_SONIC_MINE:
        return "wireOverlaySonicMine";
    }
    return 0;
}

// Shows a weapon next to a player's crosshair: the weapons that are there for the same button go away, and a free place gets the model of the
// new one.
CrosshairWeapon *RS_crosshairReplaceWeapon(int player, int kind, int is_only_removed)
{
    Crosshair *crosshair = crosshair_data.crosshairs[player];
    int button = kind == CROSSHAIR_WEAPON_RIFLE || kind == CROSSHAIR_WEAPON_MISSILE_SECOND ? 1 : 0;
    unsigned int i;

    for (i = 0; i < CROSSHAIR_WEAPON_COUNT; i++) {
        if (crosshair->weapons[i].button == button && crosshair->weapons[i].kind != CROSSHAIR_WEAPON_NONE) {
            if (crosshair->weapons[i].fade > 0.0f)
                crosshair->weapons[i].fade = -crosshair->weapons[i].fade;
            crosshair->weapons[i].character_weapons = 0;
            crosshair->weapons[i].weapon = 0;
        }
    }
    if (is_only_removed || kind == CROSSHAIR_WEAPON_NONE)
        return 0;

    // A place without a model is the best, then the one that this button had, then one whose weapon goes away.
    CrosshairWeapon *weapon = 0;

    for (i = 0; i < CROSSHAIR_WEAPON_COUNT; i++) {
        if (!crosshair->weapons[i].model) {
            weapon = &crosshair->weapons[i];
            break;
        }
        if (crosshair->weapons[i].button == button && (!weapon || weapon->button != button))
            weapon = &crosshair->weapons[i];
        else if (crosshair->weapons[i].fade <= 0.0f && !weapon)
            weapon = &crosshair->weapons[i];
    }
    if (weapon->model) {
        RS_frameQueueWaitForLastPicture();
        RS_modelInstanceRemove(weapon->model);
        weapon->model = 0;
    }
    weapon->fade = 0.0f;
    weapon->flash = 1.0f;
    weapon->button = button;
    weapon->shows_no_ammo = 0;
    weapon->ammo = 0;
    weapon->kind = kind;
    weapon->weapon = 0;
    weapon->character_weapons = 0;

    const char *name = RS_getWeaponModelName(kind);

    if (name) {
        weapon->model = RS_modelInstanceCreate(name, 0, 0, 0);
        RS_modelInstanceUseDisplayList(weapon->model);
    } else {
        weapon->model = 0;
    }
    return weapon;
}

// Shows a weapon that a player has got next to his crosshair, with its model and its ammo, or takes it away when he has lost it. Of the
// lasers only the rifles that characters hold are shown, and the ion cannon isn't.
void RS_crosshairsSetWeapon(Crosshairs *crosshairs, WPNPlayerBase *weapon, int is_removed)
{
    if (!crosshairs->is_on)
        return;

    PLAYER *player = weapon->RS_getPlayer();

    if (!player)
        return;

    CrosshairWeapon *shown;

    switch (weapon->RS_getKind()) {
    case PLAYER_WEAPON_LASER: {
        OBJcharacterWeapon *character_weapon = dynamic_cast<OBJcharacterWeapon *>(weapon->RS_getShip());

        if (!character_weapon)
            break;
        switch (character_weapon->weapon_type) {
        case OBJcharacterWeapon::WEAPON_TYPE_BLASTER:
        case OBJcharacterWeapon::WEAPON_TYPE_SABER_1:
        case OBJcharacterWeapon::WEAPON_TYPE_SABER_2:
        case OBJcharacterWeapon::WEAPON_TYPE_HARPOON:
        case OBJcharacterWeapon::WEAPON_TYPE_TROOPER_BLASTER:
            break;
        case OBJcharacterWeapon::WEAPON_TYPE_RIFLE:
        case OBJcharacterWeapon::WEAPON_TYPE_SNOW_TROOPER: {
            shown = RS_crosshairReplaceWeapon(player->player, CROSSHAIR_WEAPON_RIFLE, is_removed);

            if (shown) {
                shown->character_weapons = dynamic_cast<WPNbasic *>(character_weapon);
                if (player->type == PLAYER::PLAYER_TYPE_TAUNTAUN)
                    shown->shows_no_ammo = 1;
            }
            break;
        }
        case OBJcharacterWeapon::WEAPON_TYPE_STUN_RIFLE: {
            shown = RS_crosshairReplaceWeapon(player->player, CROSSHAIR_WEAPON_RIFLE, is_removed);

            if (shown)
                shown->character_weapons = dynamic_cast<WPNbasic *>(character_weapon);
            break;
        }
        }
        break;
    }
    case PLAYER_WEAPON_ION:
        break;
    case PLAYER_WEAPON_BOMB: {
        int index = player->player;

        crosshair_data.crosshairs[index]->upgrade = current_saved_game.RS_getUpgrade(UPGRADE_BOMBS);
        shown = RS_crosshairReplaceWeapon(player->player, CROSSHAIR_WEAPON_BOMB, is_removed);

        if (shown)
            shown->weapon = dynamic_cast<WPNPlayerBomb *>(weapon);
        break;
    }
    case PLAYER_WEAPON_ROCKET: {
        unsigned char upgrade = 0;
        WPNplayerRocket *rocket = dynamic_cast<WPNplayerRocket *>(weapon);
        int kind;

        if (!rocket->control)
            break;
        switch (rocket->control->shot.kind) {
        case ROCKET_PROTON_TORPEDO:
            if (!RS_saveGetVersusRules(&current_saved_game, -1))
                upgrade = current_saved_game.RS_getUpgrade(UPGRADE_PROTON_TORPEDOES);
            kind = CROSSHAIR_WEAPON_TORPEDO;
            break;
        case ROCKET_CONCUSSION_MISSILE:
            if (!RS_saveGetVersusRules(&current_saved_game, -1))
                upgrade = current_saved_game.RS_getUpgrade(UPGRADE_CONCUSSION_MISSILES);
            kind = CROSSHAIR_WEAPON_MISSILE;
            if (rocket->trigger_kind)
                kind = CROSSHAIR_WEAPON_MISSILE_SECOND;
            break;
        case ROCKET_GRENADE:
            if (!RS_saveGetVersusRules(&current_saved_game, -1))
                upgrade = current_saved_game.RS_getUpgrade(UPGRADE_CONCUSSION_MISSILES);
            kind = CROSSHAIR_WEAPON_MISSILE;
            break;
        case ROCKET_CLUSTER_MISSILE:
            if (!RS_saveGetVersusRules(&current_saved_game, -1))
                upgrade = current_saved_game.RS_getUpgrade(UPGRADE_CLUSTER_MISSILES);
            kind = CROSSHAIR_WEAPON_CLUSTER_MISSILE;
            break;
        case ROCKET_SONIC_MINE:
            kind = CROSSHAIR_WEAPON_SONIC_MINE;
            break;
        default:
            kind = CROSSHAIR_WEAPON_NONE;
            break;
        }

        shown = RS_crosshairReplaceWeapon(player->player, kind, is_removed);

        if (shown)
            shown->weapon = rocket;
        crosshair_data.crosshairs[player->player]->upgrade = upgrade;
        break;
    }
    case PLAYER_WEAPON_GRENADE: {
        WPNPlayerGrenade *grenades = dynamic_cast<WPNPlayerGrenade *>(weapon);

        crosshair_data.crosshairs[player->player]->upgrade = 0;

        shown = RS_crosshairReplaceWeapon(player->player, CROSSHAIR_WEAPON_GRENADE, is_removed);

        if (shown)
            shown->weapon = grenades;
        break;
    }
    default:
        crosshair_data.crosshairs[player->player]->upgrade = 0;
        break;
    }
    RS_crosshairUpdateAmmo(player->player);
}

// Counts the ammo of the weapons that are shown next to a player's crosshair. The picture flashes when there is more than before.
void RS_crosshairUpdateAmmo(int player)
{
    Crosshair *crosshair = crosshair_data.crosshairs[player];

    for (unsigned int i = 0; i < CROSSHAIR_WEAPON_COUNT; i++) {
        if (crosshair->weapons[i].kind == CROSSHAIR_WEAPON_NONE)
            continue;

        int ammo = crosshair->weapons[i].ammo;

        if (crosshair->weapons[i].character_weapons)
            crosshair->weapons[i].ammo = (int)crosshair->weapons[i].character_weapons->RS_getAmmo(0);
        if (crosshair->weapons[i].weapon)
            crosshair->weapons[i].ammo = crosshair->weapons[i].weapon->ammo;
        if (ammo < crosshair->weapons[i].ammo)
            crosshair->weapons[i].flash = 1.0f;
    }
}

// Draws the crosshairs of all players that are not drawn in their cockpit.
void RS_crosshairsDraw(Crosshairs *crosshairs)
{
    int first = game_hud.RS_getFirstPlace();

    if (!crosshairs->is_on)
        return;
    RS_shadingResetMaterial(shading_state);
    for (int i = 0; i < game_hud.player_count; i++) {
        float opacity = game_hud.RS_getOpacity(i);
        Crosshair *crosshair = crosshair_data.crosshairs[i];

        if (opacity > 0.0f && !game_hud.RS_isOnPanels(i)) {
            RS_hudSetPlace(&crosshair_places[first + i]);
            if (RS_hudGlowIsEmpty(&crosshair->glow)) {
                RS_hudGlowBegin(&crosshair->glow, 1);
                RS_hudElementDraw(&crosshair_data.frame, &crosshair_image_offsets[CROSSHAIR_PLACE_FRAME], &crosshair_frame_color, opacity, 0);
                RS_hudGlowEnd(&crosshair->glow, 1);
            }
            RS_hudGlowDraw(&crosshair->glow);
            RS_crosshairsDrawPlayer(crosshairs, i, opacity);
        }
    }
}

// The number of the settings for a type of player in crosshair_panels.
static inline int RS_findCrosshairPanel(const PLAYER *pilot)
{
    int i;

    for (i = 0; crosshair_panels[i].player_type != PLAYER::PLAYER_TYPE_COUNT && crosshair_panels[i].player_type != pilot->type; i++)
        ;
    return i;
}

// Draws a player's crosshair on its panel in the cockpit, with the size and the place for the craft that he flies.
void RS_crosshairsDrawOnPanel(Crosshairs *crosshairs, int player, Matrix34 panel)
{
    int first = game_hud.RS_getFirstPlace();
    PLAYER *pilot = player_manager->RS_getPlayer(player);

    RS_shadingResetMaterial(shading_state);

    int i = RS_findCrosshairPanel(pilot);

    RS_hudSetPanel(panel, &crosshair_places[first + player], crosshair_panels[i].size, &crosshair_panels[i].scale, &crosshair_panels[i].offset);
    RS_crosshairsDrawPlayer(crosshairs, player, 1.0f);
    RS_hudSetPanel(0, 0, 1.0f, 0, 0);
}

// Draws a player's crosshair with the charge of his weapon around it, and next to it his second weapons: for each one a small model that turns
// and how much ammo is left. The number flashes when he gets more.
void RS_crosshairsDrawPlayer(Crosshairs *crosshairs, int player, float opacity)
{
    int first = game_hud.RS_getFirstPlace();
    Crosshair *crosshair = crosshair_data.crosshairs[player];
    Viewport *viewport = RS_screenGet()->viewport;
    int is_on_panel = RS_hudGetPanel() ? 1 : 0;
    float projection[4][4];
    Matrix34 matrix;

    RS_hudSetPlace(&crosshair_places[first + player]);
    if (is_on_panel) {
        crosshair_data.spread_b.RS_setPalette(crosshair->charge_palette);
        RS_hudElementDraw(&crosshair_data.spread_b, &crosshair_image_offsets[CROSSHAIR_PLACE_SPREAD], &crosshair_spread_color, opacity, 0);
        RS_hudElementDraw(&crosshair_data.frame_c, &crosshair_image_offsets[CROSSHAIR_PLACE_FRAME], &crosshair_frame_color, opacity, 0);
    } else {
        crosshair_data.spread.RS_setPalette(crosshair->charge_palette);
        RS_hudElementDraw(&crosshair_data.spread, &crosshair_image_offsets[CROSSHAIR_PLACE_SPREAD], &crosshair_spread_color, opacity, 0);
        // BUG: this switches on whether there is an upgrade, so cases 2 and 3 never happen. It
        // looks the same: every level from 1 to 3 comes to case 1, which draws the picture of that level.
        switch (crosshair->upgrade != 0) {
        case 0:
            break;
        case 1:
        case 2:
        case 3:
            RS_hudElementDraw(&crosshair_data.seconds[crosshair->upgrade - 1], &crosshair_image_offsets[CROSSHAIR_PLACE_SECOND],
                &crosshair_frame_color, opacity, 0);
            break;
        }
        RS_hudElementDraw(&crosshair_data.frame, &crosshair_image_offsets[CROSSHAIR_PLACE_FRAME], &crosshair_frame_color, opacity, 0);
        if (!crosshair->hides_button_a)
            RS_hudElementDraw(&crosshair_data.button_a, &crosshair_image_offsets[CROSSHAIR_PLACE_BUTTON_A], &crosshair_button_color,
                opacity * RS_abs(crosshair->fade), 0);
        RS_hudElementDraw(&crosshair_data.button_b, &crosshair_image_offsets[CROSSHAIR_PLACE_BUTTON_B], &crosshair_button_color,
            opacity * RS_abs(crosshair->first_fade), 0);
    }

    for (int i = 0; i < CROSSHAIR_WEAPON_COUNT; i++) {
        if (crosshair->weapons[i].kind == CROSSHAIR_WEAPON_NONE)
            continue;

        int button = 0;

        if (crosshair->weapons[i].button)
            button = 1;

        float button_opacity = opacity * RS_abs(!button ? crosshair->first_fade : crosshair->fade);

        if (button_opacity == 0.0f)
            continue;
        if (crosshair->weapons[i].model) {
            RS_shadingResetMaterial(shading_state);
            RS_modelInstanceSetColor(crosshair->weapons[i].model, crosshair_weapon_color.r, crosshair_weapon_color.g, crosshair_weapon_color.b,
                (unsigned char)(button_opacity * RS_abs(crosshair->weapons[i].fade) * crosshair_weapon_color.a));
            if (is_on_panel) {
                float scale = crosshair_weapon_models[crosshair->weapons[i].kind].scale * crosshair_weapon_places[first
                    + player][button].scale_x * 0.15f;

                RS_mtxFromScaleFactors(matrix, scale, -scale, scale);
                RS_mtxRotY(matrix, -crosshair->angle);
                fn_8003ED90(matrix, 0.45f, 0.7f, 0.0f);
                PSMTXConcat(matrix, *RS_hudGetPanel(), matrix);
                RS_depthStateSetCompare(LINES_ALWAYS);
                RS_modelInstanceDrawWireframe(crosshair->weapons[i].model, matrix, 6, 1, 0);
                RS_depthStateSetCompare(LINES_IN_FRONT);
            } else {
                RS_makePerspective(projection, 100.0f, 4.0f / 3.0f, 1.0f, 100000.0f);
                projection[0][2] -= crosshair_weapon_models[crosshair->weapons[i].kind].x + crosshair_weapon_places[first + player][button].x;
                projection[1][2] -= crosshair_weapon_models[crosshair->weapons[i].kind].y + crosshair_weapon_places[first + player][button].y;
                RS_viewportPushProjection(viewport, projection, 0, 1);
                RS_mtxFromScale(matrix, crosshair_weapon_models[crosshair->weapons[i].kind].scale * crosshair_weapon_places[first
                    + player][button].scale_x);
                RS_mtxRotY(matrix, crosshair->angle);
                fn_8003ED90(matrix, 0.0f, 0.0f, -10.0f);
                RS_depthStateSetCompare(LINES_ALWAYS);
                RS_modelInstanceDrawWireframe(crosshair->weapons[i].model, matrix, 6, 1, 0);
                RS_depthStateSetCompare(LINES_IN_FRONT);
                RS_viewportPopProjection(viewport, 1);
            }
        }

        Color color;
        HudOffset place;

        if (crosshair->weapons[i].flash > 0.0f) {
            // Twice to the other color and back, and a little larger meanwhile
            float part = RS_clamp((RS_cos(crosshair->weapons[i].flash * 12.566371f) + 1.0f) * 0.5f, 0.0f, 1.0f);

            RS_colorLerp(&color, &crosshair_number_color, &crosshair_number_flash_color, part);
            crosshair_data.numbers.RS_setScale((1.0f - part) * 0.05f + 0.4f);
        } else {
            crosshair_data.numbers.RS_setScale(0.4f);
            color = crosshair_number_color;
        }

        int ammo = crosshair->weapons[i].ammo;

        if (crosshair->weapons[i].shows_no_ammo)
            continue;
        // The hundreds, the tens and the ones
        if (ammo > 99) {
            place = crosshair_image_offsets[CROSSHAIR_PLACE_NUMBERS + button];

            place.x -= 21;
            crosshair_data.numbers.RS_setPart(RS_getDigitX(ammo / 100), 0, DIGIT_WIDTH, 0);
            RS_hudElementDraw(&crosshair_data.numbers, &place, &color,
                button_opacity * RS_abs(crosshair->weapons[i].fade), 0);
        }
        if (ammo > 9) {
            place = crosshair_image_offsets[CROSSHAIR_PLACE_NUMBERS + button];

            place.x -= 10;
            crosshair_data.numbers.RS_setPart(RS_getDigitX(ammo / 10), 0, DIGIT_WIDTH, 0);
            RS_hudElementDraw(&crosshair_data.numbers, &place, &color,
                button_opacity * RS_abs(crosshair->weapons[i].fade), 0);
        }
        crosshair_data.numbers.RS_setPart(RS_getDigitX(ammo), 0, DIGIT_WIDTH, 0);
        RS_hudElementDraw(&crosshair_data.numbers, &crosshair_image_offsets[CROSSHAIR_PLACE_NUMBERS + button], &color,
            button_opacity * RS_abs(crosshair->weapons[i].fade), 0);
    }
}

// Constructor of the crosshairs' pictures.
CrosshairData::CrosshairData()
{
}

// Shows at a player's crosshair how far the ion cannon or stun gun is charged.
void RS_crosshairsSetCharge(Crosshairs *crosshairs, int player, float charge)
{
    if (crosshairs->is_on) {
        Crosshair *crosshair = crosshair_data.crosshairs[player];

        crosshair->charge = charge;
        RS_crosshairColorChargeBars(&crosshair->charge_palette->colors[CROSSHAIR_CHARGE_BARS], 72, &crosshair_charge_start_color,
            &crosshair_charge_end_color, charge);
    }
}

// How far the ion cannon or stun gun is charged, as the crosshair shows it.
float RS_crosshairsGetCharge(Crosshairs *crosshairs, int player)
{
    if (!crosshairs->is_on)
        return 0.0f;
    return crosshair_data.crosshairs[player]->charge;
}

// Shows at a player's crosshair how far the laser is charged.
void RS_crosshairsSetLaserCharge(Crosshairs *crosshairs, int player, float charge)
{
    if (crosshairs->is_on) {
        Crosshair *crosshair = crosshair_data.crosshairs[player];

        crosshair->laser_charge = charge;
        RS_crosshairColorChargeBars(&crosshair->charge_palette->colors[CROSSHAIR_LASER_BARS], CROSSHAIR_CHARGE_BARS - CROSSHAIR_LASER_BARS,
            &crosshair_laser_start_color, &crosshair_laser_end_color, charge);
    }
}
