// The class LEVELhangar.

class type_info;
#pragma implementation "LEVELhangar"

#include "arcade/arcade.h"
#include "audio/audio.h"
#include "audio/events.h"
#include "audio/narrator.h"
#include "camera/camera.h"
#include "cutscene/cutscene.h"
#include "globals.h"
#include "graphics/view.h"
#include "hud/hud.h"
#include "hud/pause.h"
#include "level_data/level_data.h"
#include "level_data/level_objects.h"
#include "levels/hangar.h"
#include "levels/level.h"
#include "levels/level_numbers.h"
#include "main/saved_game.h"
#include "math_asm.h"
#include "menus/level_select.h"
#include "objects/object.h"
#include "player/player.h"
#include "system/pad.h"

enum { HANGAR_PLACE_MAX = 32 };

// The settings that all hangars share.
void LEVELhangar::RS_overrideDefaults()
{
    player_count = RS_hangarGetPlayerCount();
    GAMElevel::RS_overrideDefaults();
    in_space = 0;
    has_gravity = 1;
    bloom.illum_source = 1;
    bloom.is_filled_in = 1;
    bloom.gauss_amplify = 8;
    bloom.gauss_tap_scale = 1.0f;
    bloom.color.r = 255;
    bloom.color.g = 255;
    bloom.color.b = 245;
    bloom.color.a = 255;
    portal_flags |= 0x40;
    sound.ground_kind = 3;
    sound.surface = SURFACE_GROUND;
    far_distance = 400.0f;
    sound.unk_6 = 0;
    sound.unk_0 = 0.5f;
    RS_radarsSetCenterKind(&radars_switch, RADAR_AROUND_CAMERA, 0.0f);
    RS_radarsSetRange(&radars_switch, 1000.0f);
    RS_radarsSetGoalFade(&radars_switch, 0.0f, 0.0001f);
    game_hud.is_hidden = 1;
    models.first_shade_count = 10;
    models.second_shade_count = 30;
    models.first_shade_size = 224;
    models.second_shade_size = 96;
    player_manager_start_flags = PLAYERS_NEAR_CAMERA | 0x80;
    if (player_count == 2) {
        display_mode = "hangar_aa_2vp";
        flags |= GAME_NO_SHADOWS_ON_DECORATIONS;
    } else {
        display_mode = "letterboxed_soft_1vp_aa";
    }
    for (unsigned int i = 0; i < 2; i++) {
        hangar_taken_craft[i] = PLAYER::PLAYER_TYPE_COUNT;
        RS_playerSetStartWeapons(i, hangar_start_weapons);
    }
    controllers = player_count == 1 ? 1 : 3;
}

// Puts the players in a hangar in front of the craft that each of them had last: finds the places for that, exchanges the start of a player with
// them. In the hangars of two levels it makes one X-wing one that can't be flown: it only stands there.
void RS_hangarPlacePlayers()
{
    if (!dynamic_cast<LEVELhangar *>((GAME *)current_game))
        return;

    L3DhangarPlace *places[HANGAR_PLACE_MAX];
    unsigned int count = 0;
    L3Dobject *l3d_obj;
    unsigned int handle = RS_l3dFindByClass(L3D_CLASS_HANGAR_PLACE, 0);
    while ((l3d_obj = RS_l3dFromHandle(handle))) {
        if (count < HANGAR_PLACE_MAX) {
            places[count] = (L3DhangarPlace *)l3d_obj;
            handle = RS_l3dFindByClass(L3D_CLASS_HANGAR_PLACE, handle);
            count++;
        } else {
            break;
        }
    }

    for (unsigned int i = 0; i < RS_viewGetCount(); i++) {
        if (i >= count)
            places[i] = (L3DhangarPlace *)RS_playerFindStart(i); // no place is left: he stays at his start. The loop below only reads real places
        for (unsigned int j = i; j < count; j++) {
            if (RS_hangarPlaceGetPlayerType(places[j], 0) == hangar_start_craft[i]
                || RS_hangarPlaceGetPlayerType(places[j], 1) == hangar_start_craft[i]) {
                if ((RS_hangarPlaceGetPlayerType(places[i], 0) != hangar_start_craft[i]
                     && RS_hangarPlaceGetPlayerType(places[i], 1) != hangar_start_craft[i]) || places[i]->order >= places[j]->order) {
                    l3d_obj = places[j];
                    places[j] = places[i];
                    places[i] = (L3DhangarPlace *)l3d_obj;
                    break;
                }
            }
        }
    }

    for (unsigned int i = 0; i < RS_viewGetCount(); i++) {
        Matrix34 matrix;
        RS_l3dGetMatrix(matrix, places[i]);
        RS_l3dSetMatrix(RS_playerFindStart(i), matrix);
    }

    int craft = 0;
    for (unsigned int i = 0; i < 2; i++) {
        unsigned int best_order = 0;
        L3DhangarCraft *best = 0;
        switch (i) {
        case 0:
            craft = PLAYER::PLAYER_TYPE_XWING;
            break;
        case 1:
            craft = PLAYER::PLAYER_TYPE_AWING;
            break;
        }
        if ((hangar_level == LEVEL_NUMBER_COOP_10_DS2 || hangar_level == LEVEL_NUMBER_COOP_04_MAW) && craft == PLAYER::PLAYER_TYPE_XWING) {
            for (handle = RS_l3dFindByClass(L3D_CLASS_HANGAR_CRAFT, 0); (l3d_obj = RS_l3dFromHandle(handle));
                 handle = RS_l3dFindByClass(L3D_CLASS_HANGAR_CRAFT, handle)) {
                if (RS_hangarCraftGetPlayerType(l3d_obj) == craft) {
                    unsigned int j;
                    for (j = 0; j < count; j++) {
                        if (RS_l3dFromHandle(places[j]->craft_handle) == l3d_obj) {
                            if (!best || places[j]->order > best_order) {
                                best = (L3DhangarCraft *)l3d_obj;
                                best_order = places[j]->order;
                            }
                            break;
                        }
                    }
                    if (j >= count)
                        best = (L3DhangarCraft *)l3d_obj;
                }
            }
            if (best)
                best->is_not_flyable = 1;
        }
    }
}

// Loads a hangar: what is written on the screen, the pictures of the buttons, and the music.
void LEVELhangar::RS_levelStart()
{
    LEVELhangar *hangar = (LEVELhangar *)this;
    RS_levelLoad(hangar);
    hangar->choosing_count = hangar->player_count;
    hangar->speech_delay = 0.0f;
    hangar->idle_time = 10.0f;
    RS_curveStart(&hangar->curves[0], 0.0f, 0.0f, 0.0f, 0, 0);
    RS_curveStart(&hangar->curves[1], 0.0f, 0.0f, 0.0f, 0, 0);
    for (unsigned int i = 0; i < hangar->player_count; i++) {
        hangar->chosen_craft[i] = 0;
        hangar->craft[i] = 0;
        player_manager->RS_playerManagerSetIgnoredButtons(i, PAD_BUTTON_A | PAD_BUTTON_B);
        RS_tweenStart(&hangar->view_darkness[i], 0.0f, 0.0f, 0.0f, 0.0f);
        hangar->is_stick_held[i] = 0;
    }
    RS_hangarTextPicturesLoad();
    hangar->select_text = new HangarSelectText;
    RS_hangarSelectTextInit(hangar->select_text, hangar->RS_getHangarIndex() == 2);
    RS_tweenStart(&hangar->select_text->fade, 0.0f, 1.0f, 1.0f, 0.0f);
    hangar->waiting_text = new HangarWaitingText;
    RS_hangarWaitingTextInit(hangar->waiting_text);
    RS_tweenStart(&hangar->waiting_text->fade, 0.0f, 0.0f, 0.0f, 0.0f);
    hangar->craft_text = new HangarCraftText;
    RS_hangarCraftTextInit(hangar->craft_text);
    RS_tweenStart(&hangar->craft_text->fade, 0.0f, 1.0f, 1.0f, 0.0f);
    hangar->buttons = new HangarButtons;
    RS_hangarButtonsInit(hangar->buttons);
    if (hangar->player_count == 1)
        RS_tweenStart(&hangar->buttons->fade, 0.0f, 1.0f, 1.0f, 0.0f);
    else
        RS_tweenStart(&hangar->buttons->fade, 0.0f, 0.0f, 0.0f, 0.0f);
    RS_renderRegisterPass(main_renderer, 4, 0, RS_hangarDrawPass);
    RS_musicStopAll();
    if (level_mode.is_coop == 1)
        RS_eventTurnOn("mus_hangar_coop");
    else
        RS_eventTurnOn("mus_hangar");
}

// Frees what was written on the screen, and lets the players go on.
void LEVELhangar::RS_free()
{
    LEVELhangar *hangar = (LEVELhangar *)this;
    RS_hangarSelectTextFree(hangar->select_text);
    delete hangar->select_text;
    RS_hangarWaitingTextFree(hangar->waiting_text);
    delete hangar->waiting_text;
    RS_hangarCraftTextFree(hangar->craft_text);
    delete hangar->craft_text;
    RS_hangarButtonsFree(hangar->buttons);
    delete hangar->buttons;
    RS_hangarTextPicturesFree();
    for (int i = 0; i < hangar->player_count; i++)
        player_manager->entries[i].player->RS_resumePlaying(0);
    RS_renderUnregisterPass(main_renderer, 4);
    hangar->GAMElevel::RS_free();
}

// Which craft there are in a hangar with one player: depends on the hangar, the level and his prizes. Once he has done the level he can take all that he
// has won.
void RS_hangarListCampaignCraft(int level, int hangar)
{
    switch (hangar) {
    case LEVEL_NUMBER_HANGAR_CALAMARI:
        if (level == LEVEL_NUMBER_W_01_BAKURA) {
            RS_hangarAddShownCraft(PLAYER::PLAYER_TYPE_XWING);
            RS_hangarAddOfferedCraft(PLAYER::PLAYER_TYPE_BWING);
            RS_hangarAddShownCraft(PLAYER::PLAYER_TYPE_AWING);
            RS_hangarAddShownCraft(PLAYER::PLAYER_TYPE_BWING);
            RS_hangarAddOfferedCraft(PLAYER::PLAYER_TYPE_YWING);
            RS_hangarAddShownCraft(PLAYER::PLAYER_TYPE_FALCON);
            if (RS_profileHasPrize(&current_saved_game, current_saved_game.profile, PRIZE_TIE_BOMBER))
                RS_hangarAddShownCraft(PLAYER::PLAYER_TYPE_TIE_BOMBER);
            if (RS_profileHasPrize(&current_saved_game, current_saved_game.profile, PRIZE_TIE_HUNTER))
                RS_hangarAddOfferedCraft(PLAYER::PLAYER_TYPE_TIE_HUNTER);
            if (RS_profileHasPrize(&current_saved_game, current_saved_game.profile, PRIZE_NSF))
                RS_hangarAddShownCraft(PLAYER::PLAYER_TYPE_NSF);
            if (RS_profileHasPrize(&current_saved_game, current_saved_game.profile, PRIZE_SLAVE))
                RS_hangarAddShownCraft(PLAYER::PLAYER_TYPE_SLAVE);
            if (RS_profileHasPrize(&current_saved_game, current_saved_game.profile, PRIZE_JSF))
                RS_hangarAddShownCraft(PLAYER::PLAYER_TYPE_JSF);
        } else {
            RS_hangarAddOfferedCraft(PLAYER::PLAYER_TYPE_XWING);
            RS_hangarAddOfferedCraft(PLAYER::PLAYER_TYPE_BWING);
            RS_hangarAddOfferedCraft(PLAYER::PLAYER_TYPE_AWING);
            RS_hangarAddOfferedCraft(PLAYER::PLAYER_TYPE_BWING);
            RS_hangarAddOfferedCraft(PLAYER::PLAYER_TYPE_YWING);
            RS_hangarAddOfferedCraft(PLAYER::PLAYER_TYPE_FALCON);
            if (RS_profileHasPrize(&current_saved_game, current_saved_game.profile, PRIZE_TIE_BOMBER))
                RS_hangarAddOfferedCraft(PLAYER::PLAYER_TYPE_TIE_BOMBER);
            if (RS_profileHasPrize(&current_saved_game, current_saved_game.profile, PRIZE_TIE_HUNTER))
                RS_hangarAddOfferedCraft(PLAYER::PLAYER_TYPE_TIE_HUNTER);
            if (RS_profileHasPrize(&current_saved_game, current_saved_game.profile, PRIZE_NSF))
                RS_hangarAddOfferedCraft(PLAYER::PLAYER_TYPE_NSF);
            if (RS_profileHasPrize(&current_saved_game, current_saved_game.profile, PRIZE_SLAVE))
                RS_hangarAddOfferedCraft(PLAYER::PLAYER_TYPE_SLAVE);
            if (RS_profileHasPrize(&current_saved_game, current_saved_game.profile, PRIZE_JSF))
                RS_hangarAddOfferedCraft(PLAYER::PLAYER_TYPE_JSF);
            if (RS_profileHasPrize(&current_saved_game, current_saved_game.profile, PRIZE_FALCON))
                RS_hangarAddOfferedCraft(PLAYER::PLAYER_TYPE_FALCON);
            if (RS_saveIsFlagOn(&current_saved_game, PROFILE_CRAFT_RUDI))
                RS_hangarAddUnlockedCraft(PLAYER::PLAYER_TYPE_RUDI);
        }
        break;
    case LEVEL_NUMBER_HANGAR_YAVIN:
        RS_hangarAddOfferedCraft(PLAYER::PLAYER_TYPE_XWING);
        RS_hangarAddOfferedCraft(PLAYER::PLAYER_TYPE_YWING);
        break;
    case LEVEL_NUMBER_HANGAR_HOTH:
        RS_hangarAddOfferedCraft(PLAYER::PLAYER_TYPE_SNOW_SPEEDER);
        RS_hangarAddShownCraft(PLAYER::PLAYER_TYPE_XWING);
        RS_hangarAddShownCraft(PLAYER::PLAYER_TYPE_FALCON);
        break;
    case LEVEL_NUMBER_HANGAR_IMPERIAL:
        RS_hangarAddOfferedCraft(51); // the arcade games
        RS_hangarAddOfferedCraft(52);
        if (RS_saveIsFlagOn(&current_saved_game, PROFILE_ARCADE_1))
            RS_hangarAddUnlockedCraft(51);
        if (RS_saveIsFlagOn(&current_saved_game, PROFILE_ARCADE_2))
            RS_hangarAddUnlockedCraft(52);
        if (RS_saveIsFlagOn(&current_saved_game, PROFILE_ARCADE_3))
            RS_hangarAddUnlockedCraft(53);
        RS_hangarAddOfferedCraft(PLAYER::PLAYER_TYPE_TIE_FIGHTER);
        RS_hangarAddOfferedCraft(PLAYER::PLAYER_TYPE_TIE_VADER);
        RS_hangarAddOfferedCraft(PLAYER::PLAYER_TYPE_IMPERIAL_SHUTTLE);
        break;
    }
    if (RS_profileGetMedal(&current_saved_game, current_saved_game.profile, level) > 0) {
        for (int i = 0; hangar_campaign_prizes[i].craft != PLAYER::PLAYER_TYPE_COUNT; i++) {
            if (RS_hangarIsCraftOffered(hangar_campaign_prizes[i].craft)
                && (hangar_campaign_prizes[i].prize == 255 || RS_profileHasPrize(&current_saved_game, current_saved_game.profile,
                    hangar_campaign_prizes[i].prize)))
                RS_hangarAddUnlockedCraft(hangar_campaign_prizes[i].craft);
        }
    }
}

// Which craft there are in a hangar with two players, see RS_hangarListCampaignCraft.
void RS_hangarListCoopCraft(int level, int hangar)
{
    switch (hangar) {
    case LEVEL_NUMBER_HANGAR_CALAMARI:
        if (level == LEVEL_NUMBER_COOP_04_MAW || level == LEVEL_NUMBER_COOP_10_DS2) {
            RS_hangarAddShownCraft(PLAYER::PLAYER_TYPE_AWING);
            RS_hangarAddShownCraft(PLAYER::PLAYER_TYPE_BWING);
            RS_hangarAddShownCraft(PLAYER::PLAYER_TYPE_XWING);
            RS_hangarAddShownCraft(PLAYER::PLAYER_TYPE_YWING);
            RS_hangarAddShownCraft(PLAYER::PLAYER_TYPE_FALCON);
            if (RS_profileHasPrize(&current_saved_game, current_saved_game.profile, PRIZE_COOP_TIE_FIGHTER))
                RS_hangarAddShownCraft(PLAYER::PLAYER_TYPE_TIE_FIGHTER);
            if (RS_profileHasPrize(&current_saved_game, current_saved_game.profile, PRIZE_COOP_TIE_VADER))
                RS_hangarAddShownCraft(PLAYER::PLAYER_TYPE_TIE_VADER);
            if (RS_profileHasPrize(&current_saved_game, current_saved_game.profile, PRIZE_COOP_NSF))
                RS_hangarAddShownCraft(PLAYER::PLAYER_TYPE_NSF);
            if (RS_profileHasPrize(&current_saved_game, current_saved_game.profile, PRIZE_COOP_JSF))
                RS_hangarAddShownCraft(PLAYER::PLAYER_TYPE_JSF);
            if (RS_profileHasPrize(&current_saved_game, current_saved_game.profile, PRIZE_COOP_SLAVE))
                RS_hangarAddShownCraft(PLAYER::PLAYER_TYPE_SLAVE);
        } else {
            RS_hangarAddOfferedCraft(PLAYER::PLAYER_TYPE_AWING);
            RS_hangarAddOfferedCraft(PLAYER::PLAYER_TYPE_BWING);
            RS_hangarAddOfferedCraft(PLAYER::PLAYER_TYPE_XWING);
            RS_hangarAddOfferedCraft(PLAYER::PLAYER_TYPE_YWING);
            RS_hangarAddOfferedCraft(PLAYER::PLAYER_TYPE_FALCON);
            if (RS_profileHasPrize(&current_saved_game, current_saved_game.profile, PRIZE_COOP_TIE_FIGHTER))
                RS_hangarAddOfferedCraft(PLAYER::PLAYER_TYPE_TIE_FIGHTER);
            if (RS_profileHasPrize(&current_saved_game, current_saved_game.profile, PRIZE_COOP_TIE_VADER))
                RS_hangarAddOfferedCraft(PLAYER::PLAYER_TYPE_TIE_VADER);
            if (RS_profileHasPrize(&current_saved_game, current_saved_game.profile, PRIZE_COOP_NSF))
                RS_hangarAddOfferedCraft(PLAYER::PLAYER_TYPE_NSF);
            if (RS_profileHasPrize(&current_saved_game, current_saved_game.profile, PRIZE_COOP_JSF))
                RS_hangarAddOfferedCraft(PLAYER::PLAYER_TYPE_JSF);
            if (RS_profileHasPrize(&current_saved_game, current_saved_game.profile, PRIZE_COOP_SLAVE))
                RS_hangarAddOfferedCraft(PLAYER::PLAYER_TYPE_SLAVE);
            if (RS_saveIsFlagOn(&current_saved_game, PROFILE_CRAFT_RUDI))
                RS_hangarAddUnlockedCraft(PLAYER::PLAYER_TYPE_RUDI);
        }
        break;
    case LEVEL_NUMBER_HANGAR_YAVIN:
        RS_hangarAddOfferedCraft(PLAYER::PLAYER_TYPE_XWING);
        RS_hangarAddOfferedCraft(PLAYER::PLAYER_TYPE_YWING);
        break;
    case LEVEL_NUMBER_HANGAR_HOTH:
        RS_hangarAddOfferedCraft(PLAYER::PLAYER_TYPE_SNOW_SPEEDER);
        RS_hangarAddShownCraft(PLAYER::PLAYER_TYPE_XWING);
        RS_hangarAddShownCraft(PLAYER::PLAYER_TYPE_FALCON);
        break;
    case LEVEL_NUMBER_HANGAR_IMPERIAL:
        RS_hangarAddOfferedCraft(PLAYER::PLAYER_TYPE_TIE_FIGHTER);
        RS_hangarAddOfferedCraft(PLAYER::PLAYER_TYPE_TIE_VADER);
        RS_hangarAddOfferedCraft(PLAYER::PLAYER_TYPE_IMPERIAL_SHUTTLE);
        break;
    }
    if (level != LEVEL_NUMBER_COOP_04_MAW && level != LEVEL_NUMBER_COOP_10_DS2
        && (RS_profileGetMedal(&current_saved_game, current_saved_game.profile, level) > 0 || level == LEVEL_NUMBER_COOP_15_ENDURANCE)) {
        for (int i = 0; hangar_coop_prizes[i].craft != PLAYER::PLAYER_TYPE_COUNT; i++) {
            if (RS_hangarIsCraftOffered(hangar_coop_prizes[i].craft)
                && (hangar_coop_prizes[i].prize == 255 || RS_profileHasPrize(&current_saved_game, current_saved_game.profile,
                    hangar_coop_prizes[i].prize)))
                RS_hangarAddUnlockedCraft(hangar_coop_prizes[i].craft);
        }
    }
    if (level == LEVEL_NUMBER_COOP_02_ISON && RS_profileGetMedal(&current_saved_game, current_saved_game.profile, LEVEL_NUMBER_COOP_02_ISON) <= 0
        && RS_hangarIsCraftOffered(PLAYER::PLAYER_TYPE_NSF)) {
        RS_hangarAddUnlockedCraft(PLAYER::PLAYER_TYPE_NSF);
        hangar_start_craft[1] = PLAYER::PLAYER_TYPE_NSF;
    }
}

// Works out which hangar comes before a level, and which craft are in it. hangar: gets its number. only_asks: nothing is prepared.
// Returns 0 if the level has none.
int RS_buildHangar(int level, int *hangar, int only_asks)
{
    unsigned int i;
    int number;
    int has_two_players = 0;
    if (only_asks) {
        for (i = 0; hangar_levels[i].level != LEVEL_NUMBER_NONE && hangar_levels[i].level != level; i++) {
        }
        number = hangar_levels[i].hangar;
        if (number == LEVEL_NUMBER_NONE) {
            *hangar = number;
            return 0;
        }
        *hangar = number;
        return 1;
    }

    hangar_shown_craft[0] = hangar_unlocked_craft[0] = hangar_offered_craft[0] = PLAYER::PLAYER_TYPE_COUNT;
    hangar_level = level;
    for (i = 0; i < 2; i++)
        hangar_taken_craft[i] = PLAYER::PLAYER_TYPE_COUNT;
    for (i = 0; hangar_levels[i].level != LEVEL_NUMBER_NONE && hangar_levels[i].level != level; i++) {
    }
    if (level == LEVEL_NUMBER_COOP_07_ACADEMY) { // the Imperial Academy: other craft by day than at night
        OSCalendarTime clock;
        OSTicksToCalendarTime(OSGetTime(), &clock);
        if (clock.hour >= 6 && clock.hour <= 17)
            i++;
    }
    int craft = hangar_levels[i].craft[0];
    if (craft != 51) // one more than PLAYER_TYPE_COUNT; probably: he gets no new one
        RS_hangarAddUnlockedCraft(craft);
    int second_craft = hangar_levels[i].craft[1];
    RS_hangarAddUnlockedCraft(second_craft);
    number = hangar_levels[i].hangar;
    hangar_start_craft[0] = craft;
    hangar_start_craft[1] = second_craft;
    if (number == LEVEL_NUMBER_NONE) {
        *hangar = number;
        return 0;
    }
    has_two_players = second_craft != PLAYER::PLAYER_TYPE_COUNT ? 1 : 0;
    if (has_two_players)
        RS_hangarListCoopCraft(level, number);
    else
        RS_hangarListCampaignCraft(level, number);
    hangar_player_types[0] = hangar_levels[i].player_types[0];
    hangar_player_types[1] = hangar_levels[i].player_types[1];
    *hangar = number;
    return 1;
}

// Lets the players choose their craft, and updates what is written on the screen. With two players the view of one who has chosen gets darker.
void LEVELhangar::RS_update(float seconds, int is_paused)
{
    if (!RS_gamehubWasEndRequested() && !is_paused) {
        for (unsigned int i = 0; i < player_count; i++) {
            RS_tweenUpdate(&view_darkness[i], seconds);
            RS_hangarUpdateChoice(this, i);
        }
        RS_hangarUpdateNarrator(this, seconds);
        for (unsigned int i = 0; i < player_count; i++)
            RS_objectAddDrawFlags(player_manager->entries[i].player->RS_getObject(), SHADOW_ON | SHADOW_NEARER | SHADOW_NEVER_FLAT | SHADOW_ON_OBJECTS, 0);
        RS_hangarSelectTextUpdate(select_text, seconds);
        RS_hangarWaitingTextUpdate(waiting_text, seconds);
        RS_hangarCraftTextUpdate(craft_text, seconds);
        RS_hangarButtonsUpdate(buttons, seconds);
        if ((unsigned int)player_count > 1) {
            for (unsigned int i = 0; i < player_count; i++) {
                if (current_camera_manager && current_camera_manager->viewports[i] && current_camera_manager->viewports[i]->active_camera)
                    current_camera_manager->viewports[i]->active_camera->lens.is_letterboxed = 1;
                RS_renderSetViewDarkness(main_renderer, i, (u8)RS_tweenGetValue(&view_darkness[i]));
            }
        }
    }
    GAMElevel::RS_update(seconds, is_paused);
}

// Lets a player choose a craft in the hangar. Finds what he stands before; A takes it, and the hangar is over when everyone has something. Instead of a
// craft it can be one of the three arcade games. B leaves the hangar.
void RS_hangarUpdateChoice(LEVELhangar *hangar, int player)
{
    int is_at_craft = 0;
    const Vec3 *position = &player_manager->RS_getPlayer(player)->RS_getTransform()->position;
    if (RS_gamehubWasEndRequested() || hangar->chosen_craft[player])
        return;

    L3Dobject *l3d_obj;
    for (unsigned int handle = RS_l3dFindByClass(L3D_CLASS_HANGAR_CRAFT, 0); (l3d_obj = RS_l3dFromHandle(handle));
         handle = RS_l3dFindByClass(L3D_CLASS_HANGAR_CRAFT, handle)) {
        int type = RS_hangarCraftGetPlayerType(l3d_obj);
        if (type == PLAYER::PLAYER_TYPE_COUNT || !RS_hangarCraftIsThere((L3DhangarCraft *)l3d_obj, 0))
            continue;
        unsigned int *area = ((L3DhangarCraft *)l3d_obj)->areas;
        if (!area)
            continue;
        while ((l3d_obj = RS_l3dFromHandle(*area))) {
            if (RS_areaContainsPoint(position, l3d_obj, 1.0f))
                break;
            area++;
        }
        if (l3d_obj) {
            is_at_craft = 1;
            if (hangar->craft[player] == handle)
                break;
            hangar->craft[player] = handle;
            RS_hangarCraftTextShow(hangar->craft_text, player, type, RS_hangarCanTakeCraft(hangar, player, handle));
            hangar->idle_time = 10.0f;
        }
    }
    if (!is_at_craft && hangar->craft[player]) {
        hangar->craft[player] = 0;
        RS_hangarCraftTextShow(hangar->craft_text, player, -1, 0);
    }

    if (RS_padGet(player)->new_buttons & PAD_BUTTON_A) {
        if (hangar->craft[player] && RS_hangarCanTakeCraft(hangar, player, hangar->craft[player])) {
            unsigned int handle = hangar->craft[player];
            hangar->chosen_craft[player] = handle;
            l3d_obj = RS_l3dFromHandle(handle);
            unsigned int type = RS_hangarCraftGetPlayerType(l3d_obj);
            hangar_taken_craft[player] = type;
            if (type >= PLAYER::PLAYER_TYPE_COUNT) {
                switch (type) {
                case 51:
                    arcade_game = ARCADE_STAR_WARS;
                    break;
                case 52:
                    arcade_game = ARCADE_EMPIRE;
                    break;
                case 53:
                    arcade_game = ARCADE_JEDI;
                    break;
                }
                hangar_taken_craft[player] = PLAYER::PLAYER_TYPE_COUNT;
                hangar->RS_setResult(1, 0);
                RS_gamehubRequestEnd(0);
                RS_tweenGoTo(&hangar->craft_text->fade, 0.0f, 1.0f, 0.0f);
                RS_tweenGoTo(&hangar->select_text->fade, 0.0f, 1.0f, 0.0f);
                RS_tweenGoTo(&hangar->waiting_text->fade, 0.0f, 1.0f, 0.0f);
                RS_tweenGoTo(&hangar->buttons->fade, 0.0f, 1.0f, 0.0f);
                if (level_mode.is_coop == 1)
                    RS_eventTurnOff("mus_hangar_coop");
                else
                    RS_eventTurnOff("mus_hangar");
                hangar->RS_startLeaveMusic();
            } else {
                player_manager->RS_getPlayer(player)->RS_stopPlaying();
                RS_hangarCraftTextShow(hangar->craft_text, player, -1, 0);
                RS_hangarStopNarrator(hangar, player);
                HangarCraft *craft = RS_hangarCraftFromLevelData(l3d_obj);
                if (craft)
                    RS_hangarCraftShowPilot(craft, 1);
                if (--hangar->choosing_count <= 0) {
                    if (level_mode.is_coop == 1)
                        RS_eventTurnOff("mus_hangar_coop");
                    else
                        RS_eventTurnOff("mus_hangar");
                    hangar->RS_startLeaveMusic();
                    RS_csHangarSetPlace(player, l3d_obj);
                    RS_csServicesPlayNow(hangar->RS_getCutscenes(), CS_SCENE_HANGAR);
                    hangar->RS_setResult(1, 0);
                    RS_gamehubRequestEnd(1);
                    RS_tweenGoTo(&hangar->craft_text->fade, 0.0f, 0.0f, 0.0f);
                    RS_tweenGoTo(&hangar->select_text->fade, 0.0f, 0.0f, 0.0f);
                    RS_tweenGoTo(&hangar->waiting_text->fade, 0.0f, 0.0f, 0.0f);
                    RS_tweenGoTo(&hangar->buttons->fade, 0.0f, 0.0f, 0.0f);
                } else {
                    RS_tweenGoTo(&hangar->view_darkness[player], 128.0f, 0.5f, 0.0f);
                    RS_hangarWaitingTextShow(hangar->waiting_text, player);
                    RS_csHangarSetPlace(player, l3d_obj);
                }
            }
        } else {
            RS_eventPlay("frontend_no");
        }
    } else if (RS_padGet(player)->new_buttons & PAD_BUTTON_B) {
        RS_musicSetFrontendState(FRONTEND_MUSIC_NONE);
        RS_musicKeepZone();
        RS_hangarStopNarrator(hangar, -1);
        hangar->RS_setResult(0, 0);
        RS_gamehubRequestEnd(1);
        for (unsigned int i = 0; i < 2; i++)
            hangar_taken_craft[i] = PLAYER::PLAYER_TYPE_COUNT;
    }
}

// Lets the narrator tell about the craft in the hangar: when a player moves the stick, or by himself after a while if there is
// only one player.
void RS_hangarUpdateNarrator(LEVELhangar *hangar, float seconds)
{
    unsigned int craft = 0;
    int player = 0;

    hangar->speech_delay = RS_max(hangar->speech_delay - seconds, 0.0f);
    if (hangar->speech_delay == 0.0f) {
        for (int i = 0; i < player_manager->RS_getCount(); i++) {
            if (!hangar->craft[i] || hangar->chosen_craft[i])
                continue;

            float x;
            float y;

            RS_padGetAxis(i, &x, PAD_C_STICK_X);
            RS_padGetAxis(i, &y, PAD_C_STICK_Y);

            if (RS_abs(x) > RS_abs(y) ? RS_abs(x) >= 0.75f : RS_abs(y) >= 0.75f) {
                if (!hangar->is_stick_held[i]) {
                    hangar->is_stick_held[i] = true;
                    player = i;
                    craft = hangar->craft[i];
                    hangar->speech_delay = 2.0f;
                    break;
                }
            } else {
                hangar->is_stick_held[i] = false;
            }
        }
    }

    if (player_manager->RS_getCount() == 1 && hangar->craft[0] && !hangar->chosen_craft[0] && !RS_speechQueueHasSpeaker(SPEECH_NARRATOR)
        && !RS_speechIsSpeakerPlaying(SPEECH_NARRATOR)) {
        hangar->idle_time -= seconds;
        if (hangar->idle_time <= 0.0f) {
            craft = hangar->craft[0];
            hangar->idle_time = 30.0f;
            player = 0;
        }
    }

    if (!craft)
        return;

    const L3Dobject *l3d_obj = RS_l3dFromHandle(craft);
    const char **speech = 0;

    if (l3d_obj) {
        switch (RS_hangarCraftGetPlayerType(l3d_obj)) {
        case 0:
            speech = xwing_hangar_speech;
            break;
        case 5:
            speech = ywing_hangar_speech;
            break;
        case 2:
            speech = awing_hangar_speech;
            break;
        case 1:
            speech = bwing_hangar_speech;
            break;
        case 4:
            speech = snowspeeder_hangar_speech;
            break;
        case 6:
            speech = falcon_hangar_speech;
            break;
        case 10:
            speech = tie_hangar_speech;
            break;
        case LEVEL_NUMBER_HANGAR_YAVIN:
            speech = vader_tie_hangar_speech;
            break;
        case 20:
            speech = nsf1_hangar_speech;
            break;
        case 28:
            speech = jsf_hangar_speech;
            break;
        case 18:
            speech = slave1_hangar_speech;
            break;
        case 16:
            speech = imperial_shuttle_hangar_speech;
            break;
        case LEVEL_NUMBER_HANGAR_HOTH:
            speech = tiebomber_hangar_speech;
            break;
        case LEVEL_NUMBER_HANGAR_IMPERIAL:
            speech = tiehunter_hangar_speech;
            break;
        case 21:
            speech = rudimobil_hangar_speech;
            break;
        }
    }

    if (speech) {
        RS_speechQueueClear();
        RS_speechStop();
        for (; *speech; speech++)
            RS_speechQueueAdd(*speech, SND_PAN_CENTER, SPEECH_NARRATOR, 255, 0.0f);
        hangar->speech_player = player;
    }
}

// Whether a player can take a craft in the hangar: it has to be there, and nobody else may have taken it.
// craft: a handle of the level data.
int RS_hangarCanTakeCraft(LEVELhangar *hangar, int player, unsigned int craft)
{
    L3Dobject *l3d_obj = RS_l3dFromHandle(craft);
    if (!l3d_obj)
        return 0;
    if (!RS_hangarCraftIsFlyable((L3DhangarCraft *)l3d_obj, 0))
        return 0;
    for (int i = 0; i < player_manager->count; i++) {
        if (i != player && hangar->chosen_craft[i] == craft)
            return 0;
    }
    return 1;
}

// Adds a craft that a player has won to all three lists of the hangar.
void RS_hangarAddUnlockedCraft(int craft)
{
    if (RS_isWon(craft))
        return;
    RS_addWon(craft);
    if (!RS_isShown(craft))
        RS_addShown(craft);
    RS_hangarAddOfferedCraft(craft);
}

// Adds a craft that a player can take to the lists of the hangar.
void RS_hangarAddOfferedCraft(int craft)
{
    if (RS_isOffered(craft))
        return;
    RS_addOffered(craft);
    if (!RS_isShown(craft))
        RS_addShown(craft);
}

// What a player starts as in the hangar: the same as in each of its parts.
int LEVELhangar::RS_getFirstPlayerType(int player)
{
    return RS_getPartPlayerType(0, player);
}

int LEVELhangar::RS_keepsPlayerType(int part, int player)
{
    return 0;
}

// The hangars that do nothing of their own when the players have chosen: the base class and the Imperial one.
void LEVELhangar::RS_startLeaveMusic()
{
}

// Constructor of the texts about the craft in the hangar.
HangarCraftText::HangarCraftText()
{
}

// What a player starts as in a hangar.
int LEVELhangar::RS_getPartPlayerType(int part, int player)
{
    return hangar_player_types[player];
}

// Returns how many players are in the hangar.
int RS_hangarGetPlayerCount()
{
    if (hangar_player_types[1] != PLAYER::PLAYER_TYPE_COUNT)
        return 2;
    return 1;
}

// Silences the narrator of the hangar if he speaks and this player started him, or always with player -1.
void RS_hangarStopNarrator(LEVELhangar *hangar, int player)
{
    if ((RS_speechQueueHasSpeaker(SPEECH_NARRATOR) || RS_speechIsSpeakerPlaying(SPEECH_NARRATOR)) && (player < 0 || hangar->speech_player == player)) {
        RS_speechQueueClear();
        RS_speechStop();
    }
}

// Returns whether a kind of craft (a PLAYER::PLAYER_TYPE) stands in the hangar.
int RS_hangarIsCraftShown(int player_type)
{
    for (unsigned int i = 0; i < HANGAR_CRAFT_MAX && hangar_shown_craft[i] != PLAYER::PLAYER_TYPE_COUNT; i++) {
        if (hangar_shown_craft[i] == player_type)
            return 1;
    }
    return 0;
}

// Returns whether a player has won a kind of craft.
int RS_hangarIsCraftUnlocked(int player_type)
{
    for (unsigned int i = 0; i < HANGAR_CRAFT_MAX && hangar_unlocked_craft[i] != PLAYER::PLAYER_TYPE_COUNT; i++) {
        if (hangar_unlocked_craft[i] == player_type)
            return 1;
    }
    return 0;
}

// Returns whether a player can take a kind of craft.
int RS_hangarIsCraftOffered(int player_type)
{
    for (unsigned int i = 0; i < HANGAR_CRAFT_MAX && hangar_offered_craft[i] != PLAYER::PLAYER_TYPE_COUNT; i++) {
        if (hangar_offered_craft[i] == player_type)
            return 1;
    }
    return 0;
}

// Adds a craft that only stands in the hangar to its list.
void RS_hangarAddShownCraft(int craft)
{
    if (!RS_isShown(craft))
        RS_addShown(craft);
}

// Returns what a player took in the hangar, a PLAYER::PLAYER_TYPE. It only counts in the first part of the level that he chose it for,
// and never in the level with the number 19.
int RS_hangarGetTakenCraft(int player)
{
    int part;
    int number = RS_levelHistoryGet(&part, 0);
    if (number == hangar_level && part == 0 && number != 19)
        return hangar_taken_craft[player];
    return PLAYER::PLAYER_TYPE_COUNT;
}

// Draws what is written on the screen of the hangar that is played.
void RS_hangarDrawPass(int view, Viewport *viewport, ViewCamera *camera)
{
    LEVELhangar *hangar = dynamic_cast<LEVELhangar *>(current_level);
    if (hangar)
        RS_hangarButtonsDraw(hangar->buttons, viewport);
}
