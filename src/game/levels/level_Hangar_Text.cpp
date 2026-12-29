#include "graphics/view.h"
#include "levels/hangar.h"
#include "main/saved_game.h"
#include "menus/level_select.h"
#include "player/player.h"
#include "shading/texts.h"
#include "stdlib.h"

// How far down the texts are: first with one player, then for each of two.
extern const float hangar_craft_name_heights[3];

extern const float hangar_upgrade_heights[3];
extern const float hangar_description_heights[2];

// Loads the pictures for the texts of the hangar: the Y button, and the C-stick, which stands in the text about a craft.
void RS_hangarTextPicturesLoad()
{
    menu_button_pictures[BUTTON_PICTURE_Y].RS_init("yButton", 1);
    menu_button_pictures[BUTTON_PICTURE_C_STICK].RS_init("sPwrUpButtonC3", 1);
    menu_button_pictures[BUTTON_PICTURE_C_STICK + 1].RS_init("sPwrUpButtonC2", 1);
    menu_button_pictures[BUTTON_PICTURE_C_STICK + 2].RS_init("sPwrUpButtonC1", 1);
    RS_fontLoad(RS_textGetFontName(RS_hangarFindText("selectCraft")), 0, 0);
    RS_fontLoad(RS_textGetFontName(RS_hangarFindText("select")), 0, 0);
    const Text *text = RS_hangarFindText("craftDescription");
    RS_fontSetLetterPicture(RS_textGetLoadedFont(text), 16, &menu_button_pictures[BUTTON_PICTURE_C_STICK + 1], 12, 10, -4, 0, 0.55f / text->size);
}

inline const Text *RS_findHangarText(const char *name)
{
    char path[80];

    sprintf(path, "Hangar/%s", name);
    return RS_textFind(path);
}

// The text with the name of a craft, or of an arcade game (51 to 53), for the hangar; 0 for others. craft: a PLAYER::PLAYER_TYPE.
const Text *RS_hangarGetCraftName(int craft)
{
    const char *name;
    switch (craft) {
    case PLAYER::PLAYER_TYPE_AWING:
        name = "AWING";
        break;
    case PLAYER::PLAYER_TYPE_BWING:
        name = "BWING";
        break;
    case PLAYER::PLAYER_TYPE_CLOUD_CAR:
        name = "CLOUDCAR";
        break;
    case PLAYER::PLAYER_TYPE_FALCON:
        name = "FALCON";
        break;
    case PLAYER::PLAYER_TYPE_NSF:
        name = "NSF";
        break;
    case PLAYER::PLAYER_TYPE_IMPERIAL_SHUTTLE:
        name = "SHUTTLE";
        break;
    case PLAYER::PLAYER_TYPE_SLAVE:
        name = "SLAVE1";
        break;
    case PLAYER::PLAYER_TYPE_SNOW_SPEEDER:
        name = "SPEEDER";
        break;
    case PLAYER::PLAYER_TYPE_SKY_HOPPER:
        name = "T16";
        break;
    case PLAYER::PLAYER_TYPE_TIE_VADER:
        name = "TIEADVANCED";
        break;
    case PLAYER::PLAYER_TYPE_TIE_FIGHTER:
        name = "TIEFIGHTER";
        break;
    case PLAYER::PLAYER_TYPE_TIE_BOMBER:
        name = "TIEBOMBER";
        break;
    case PLAYER::PLAYER_TYPE_TIE_HUNTER:
        name = "TIEHUNTER";
        break;
    case PLAYER::PLAYER_TYPE_JSF:
        name = "JSF";
        break;
    case PLAYER::PLAYER_TYPE_XWING:
        name = "XWING";
        break;
    case PLAYER::PLAYER_TYPE_YWING:
        name = "YWING";
        break;
    case 51:
        name = "ArcadeSW";
        break;
    case 52:
        name = "ArcadeESB";
        break;
    case 53:
        name = "ArcadeROJ";
        break;
    default:
        return 0;
    }
    char path[80];
    sprintf(path, "craftNames/%s", name);
    return RS_findHangarText(path);
}

// The text for the second weapon of a ship in the hangar, Hangar/wpn/..., or 0 if it has none. The first parameter is a PLAYER::PLAYER_TYPE.
// level: that of the weapon's upgrade; above 3: the one that the player has.
const Text *RS_hangarWeaponIcon(int player_type, unsigned int level)
{
    char name[80];
    const char *weapon = 0;
    int upgrade = UPGRADE_NONE;

    switch (player_type) {
    case PLAYER::PLAYER_TYPE_AWING:
    case PLAYER::PLAYER_TYPE_FALCON:
        upgrade = UPGRADE_CONCUSSION_MISSILES;
        break;
    case PLAYER::PLAYER_TYPE_XWING:
    case PLAYER::PLAYER_TYPE_BWING:
    case PLAYER::PLAYER_TYPE_TIE_HUNTER:
        upgrade = UPGRADE_PROTON_TORPEDOES;
        break;
    case PLAYER::PLAYER_TYPE_YWING:
    case PLAYER::PLAYER_TYPE_TIE_BOMBER:
        upgrade = UPGRADE_BOMBS;
        break;
    case PLAYER::PLAYER_TYPE_TIE_VADER:
    case PLAYER::PLAYER_TYPE_NSF:
        upgrade = UPGRADE_CLUSTER_MISSILES;
        break;
    case PLAYER::PLAYER_TYPE_IMPERIAL_SHUTTLE:
        weapon = "rlas";
        break;
    case PLAYER::PLAYER_TYPE_SNOW_SPEEDER:
        weapon = "tow";
        break;
    case PLAYER::PLAYER_TYPE_SLAVE:
    case PLAYER::PLAYER_TYPE_JSF:
        weapon = "sonic";
        break;
    default:
        weapon = 0;
        break;
    }
    if (!weapon && upgrade == UPGRADE_NONE)
        return 0;
    if (upgrade != UPGRADE_NONE && level > 3)
        level = RS_profileGetUpgrade(&current_saved_game, current_saved_game.profile, upgrade);
    switch (upgrade) {
    case UPGRADE_CONCUSSION_MISSILES:
        sprintf(name, "wpn/conc%d", level + 1);
        break;
    case UPGRADE_PROTON_TORPEDOES:
        sprintf(name, "wpn/prot%d", level + 1);
        break;
    case UPGRADE_BOMBS:
        sprintf(name, "wpn/bomb%d", level + 1);
        break;
    case UPGRADE_CLUSTER_MISSILES:
        sprintf(name, "wpn/clus%d", level + 1);
        break;
    default:
        sprintf(name, "wpn/%s", weapon);
        break;
    }
    return RS_findHangarText(name);
}

// Updates what is written about the crafts in the hangar: it appears and disappears, and the C-stick in it moves.
void RS_hangarCraftTextUpdate(HangarCraftText *text, float seconds)
{
    float highest = 0.0f;

    RS_tweenUpdate(&text->fade, seconds);
    for (unsigned int i = 0; i < RS_viewGetCount(); i++) {
        RS_tweenUpdate(&text->fades[i], seconds);

        float opacity = RS_tweenGetValue(&text->fades[i]) * RS_tweenGetValue(&text->fade);

        if (opacity > highest)
            highest = opacity;
        RS_textImageSetOpacity(&text->names[i], opacity);
        RS_textImageSetOpacity(&text->upgrades[i], opacity);
    }

    text->stick_picture_time -= seconds;
    if (text->stick_picture_time <= 0.0f) {
        int picture = text->stick_picture == 3 ? 1 : text->stick_picture;
        const Text *button = RS_hangarFindText("craftDescription");

        RS_fontRemoveLetterPicture(RS_textGetLoadedFont(button), 16);
        RS_fontSetLetterPicture(RS_textGetLoadedFont(button), 16, &menu_button_pictures[BUTTON_PICTURE_C_STICK + picture], 12, 10, -4, 0,
                                0.55f / button->size);
        if (++text->stick_picture >= C_STICK_FRAME_COUNT) {
            text->stick_picture = 0;
            text->stick_picture_time = 10.0f;
        } else {
            text->stick_picture_time = 0.3f;
        }
    }
    RS_textImageSetOpacity(&text->description, highest);
}

// Writes on the screen what craft stands before a player in the hangar: its name, and the picture of its upgrade.
void RS_hangarCraftTextShow(HangarCraftText *text, int player, int craft, int is_available)
{
    int view = RS_viewGetCount() == 1 ? 0 : player + 1;
    if (craft < 0) {
        RS_tweenGoTo(&text->fades[player], 0.0f, 0.5f, 0.0f);
        text->is_available[player] = 0;
        return;
    }
    text->is_available[player] = is_available;
    Vec2 place;
    place.RS_set(0.5f, hangar_craft_name_heights[view]);
    const Text *line = RS_hangarGetCraftName(craft);
    if (line)
        RS_menuTextSetUp(&text->names[player], line, &place, RS_viewGetCount() == 1 ? 1.0f : 0.7f, &menu_text_color, 2, 0);
    else
        RS_textImageSetVisible(&text->names[player], 0);
    place.values[1] = hangar_description_heights[RS_viewGetCount() - 1];
    RS_setHangarText(&text->description, "craftDescription", &place, 1.0f, 0, 1, 0);
    RS_textImageSetVisible(&text->description, craft <= PLAYER::PLAYER_TYPE_DARTH_VADER);
    line = RS_hangarWeaponIcon(craft, 255);
    if (line) {
        place.values[1] = hangar_upgrade_heights[view];
        RS_menuTextSetUp(&text->upgrades[player], line, &place, 1.0f, 0, 1, 0);
        RS_textImageSetVisible(&text->upgrades[player], 1);
    } else {
        RS_textImageSetVisible(&text->upgrades[player], 0);
    }
    if (!is_available) {
        RS_textImageSetVisible(&text->upgrades[player], 0);
        RS_textImageSetVisible(&text->names[player], 0);
    }
    text->craft[player] = craft;
    RS_tweenGoTo(&text->fades[player], 1.0f, 0.5f, 0.0f);
}

// Frees the pictures and the fonts that RS_hangarTextPicturesLoad loads for the texts of the hangar.
void RS_hangarTextPicturesFree()
{
    RS_fontRemoveLetterPicture(RS_textGetLoadedFont(RS_hangarFindText("craftDescription")), 16);
    RS_imageFree(&menu_button_pictures[BUTTON_PICTURE_Y]);
    RS_imageFree(&menu_button_pictures[BUTTON_PICTURE_C_STICK]);
    RS_imageFree(&menu_button_pictures[BUTTON_PICTURE_C_STICK + 1]);
    RS_imageFree(&menu_button_pictures[BUTTON_PICTURE_C_STICK + 2]);
    RS_fontRelease(RS_textGetLoadedFont(RS_hangarFindText("selectCraft")));
    RS_fontRelease(RS_textGetLoadedFont(RS_hangarFindText("select")));
}

// Finds a text of the hangar.
const Text *RS_hangarFindText(const char *name)
{
    char path[80];

    sprintf(path, "Hangar/%s", name);
    return RS_textFind(path);
}

// Sets up the text that tells the players to choose, in the hangar.
void RS_hangarSelectTextInit(HangarSelectText *text, int is_game)
{
    text->is_game = is_game;
    Vec2 place;
    place.values[0] = 0.5f;
    place.values[1] = RS_viewGetCount() == 1 ? hangar_select_text_heights[0] : hangar_select_text_heights[1];
    const char *name = text->is_game ? "selectGame" : "selectCraft";
    RS_setHangarText(&text->image, name, &place, RS_viewGetCount() == 1 ? 1.0f : 0.7f, &menu_text_color, 2, 0);
}

void RS_hangarSelectTextFree(HangarSelectText *text)
{
}

// Fades a text of the hangar in or out, here the one that asks the players to choose.
void RS_hangarSelectTextUpdate(HangarSelectText *text, float seconds)
{
    TextImage *image = &text->image;

    RS_tweenUpdate(&text->fade, seconds);
    RS_textImageSetOpacity(image, RS_tweenGetValue(&text->fade));
}

// Sets up the text "waiting" in the hangar, for the first player at first.
void RS_hangarWaitingTextInit(HangarWaitingText *text)
{
    text->player = 0;
    Vec2 place;
    place.values[0] = 0.5f;
    place.values[1] = hangar_waiting_text_heights[0];
    RS_setHangarText(&text->image, "waiting", &place, 1.0f, &menu_text_color, 2, 0);
}

void RS_hangarWaitingTextFree(HangarWaitingText *text)
{
}

// Fades a text of the hangar in or out.
void RS_hangarWaitingTextUpdate(HangarWaitingText *text, float seconds)
{
    TextImage *image = &text->image;

    RS_tweenUpdate(&text->fade, seconds);
    RS_textImageSetOpacity(image, RS_tweenGetValue(&text->fade));
}

// Shows a player who has chosen his craft that he has to wait for the other one.
void RS_hangarWaitingTextShow(HangarWaitingText *text, int player)
{
    text->player = player;
    Vec2 place;
    place.values[0] = 0.5f;
    place.values[1] = player == 0 ? hangar_waiting_text_heights[0] : hangar_waiting_text_heights[1];
    RS_setHangarText(&text->image, "waiting", &place, 1.0f, &menu_text_color, 2, 0);
    RS_tweenGoTo(&text->fade, 1.0f, 0.5f, 0.0f);
}

// Clears what is written about the craft in the hangar.
void RS_hangarCraftTextInit(HangarCraftText *text)
{
    RS_tweenStart(&text->fade, 0.0f, 0.0f, 0.0f, 0.0f);
    for (unsigned int i = 0; i < 2; i++) {
        text->craft[i] = -1;
        RS_tweenStart(&text->fades[i], 0.0f, 0.0f, 0.0f, 0.0f);
        text->is_available[i] = 0;
    }
    text->stick_picture_time = 5.0f;
    text->stick_picture = 0;
}

void RS_hangarCraftTextFree(HangarCraftText *text)
{
}

// Finds the pictures of the buttons for the hangar.
void RS_hangarButtonsInit(HangarButtons *buttons)
{
    buttons->pictures[HangarButtons::Y_BUTTON].RS_init("yButton", 1);
    buttons->pictures[HangarButtons::X_BUTTON].RS_init("xButton", 1);
    buttons->pictures[HangarButtons::ARROW].RS_init("sArrow", 1);
    buttons->pictures[HangarButtons::HELMET].RS_init("sHelmet", 1);
    buttons->pictures[HangarButtons::JUMP].RS_init("sPlJump", 1);
}

// Frees the pictures of the buttons for the hangar.
void RS_hangarButtonsFree(HangarButtons *buttons)
{
    for (unsigned int i = 0; i < HangarButtons::PICTURE_COUNT; i++)
        RS_imageFree(&buttons->pictures[i]);
}

// Fades the pictures of the buttons for the hangar in or out.
void RS_hangarButtonsUpdate(HangarButtons *buttons, float seconds)
{
    RS_tweenUpdate(&buttons->fade, seconds);
}

// Draws the pictures of the buttons in the hangar: Y on the left with a helmet, and X on the right.
void RS_hangarButtonsDraw(HangarButtons *buttons, Viewport *viewport)
{
    RS_hudSetScaleForViewport(viewport);
    RS_hudSetPlace(0);
    RS_hudSetRelativePlace(&hangar_y_button_place);
    RS_hudElementDraw(&buttons->pictures[HangarButtons::Y_BUTTON], &hangar_button_offsets[0], 0, RS_tweenGetValue(&buttons->fade), 0);
    RS_hudElementDraw(&buttons->pictures[HangarButtons::ARROW], &hangar_button_offsets[1], 0, RS_tweenGetValue(&buttons->fade), 0);
    RS_hudElementDraw(&buttons->pictures[HangarButtons::HELMET], &hangar_button_offsets[2], 0, RS_tweenGetValue(&buttons->fade), 0);
    RS_hudSetRelativePlace(&hangar_x_button_place);
    RS_hudElementDraw(&buttons->pictures[HangarButtons::X_BUTTON], &hangar_button_offsets[3], 0, RS_tweenGetValue(&buttons->fade), 0);
    RS_hudElementDraw(&buttons->pictures[HangarButtons::ARROW], &hangar_button_offsets[4], 0, RS_tweenGetValue(&buttons->fade), 0);
    RS_hudElementDraw(&buttons->pictures[HangarButtons::JUMP], &hangar_button_offsets[5], 0, RS_tweenGetValue(&buttons->fade), 0);
}
