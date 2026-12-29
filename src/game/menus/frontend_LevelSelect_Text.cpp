#include "hud/hud.h"
#include "math/vector.h"
#include "math_asm.h"
#include "menus/level_select.h"
#include "menus/menu_text.h"
#include "shading/text_images.h"
#include "levels/level_numbers.h"

// The pictures of the buttons, not loaded yet.
ScreenImage menu_button_pictures[BUTTON_PICTURE_COUNT];

// Finds the text with the name of a level. The names of the texts are made of two parts: the first one says whether it is for one or for two
// players.
const Text *RS_levelSelectGetLevelName(int level)
{
    char text_name[80];
    int is_single;

    switch (level) {
    case LEVEL_NUMBER_COOP_01_DS1:
        is_single = 0;
        level_text_name = "l01";
        break;
    case LEVEL_NUMBER_COOP_02_ISON:
        is_single = 0;
        level_text_name = "l02";
        break;
    case LEVEL_NUMBER_COOP_03_HOTH:
        is_single = 0;
        level_text_name = "l03";
        break;
    case LEVEL_NUMBER_COOP_04_MAW:
        is_single = 0;
        level_text_name = "l04";
        break;
    case LEVEL_NUMBER_COOP_05_RAZOR:
        is_single = 0;
        level_text_name = "l05";
        break;
    case LEVEL_NUMBER_COOP_06_KOTHLIS:
        is_single = 0;
        level_text_name = "l06";
        break;
    case LEVEL_NUMBER_COOP_07_ACADEMY:
        is_single = 0;
        level_text_name = "l07";
        break;
    case LEVEL_NUMBER_COOP_08_BESPIN:
        is_single = 0;
        level_text_name = "l08";
        break;
    case LEVEL_NUMBER_COOP_09_ENDOR:
        is_single = 0;
        level_text_name = "l09";
        break;
    case LEVEL_NUMBER_COOP_10_DS2:
        is_single = 0;
        level_text_name = "l10";
        break;
    case LEVEL_NUMBER_COOP_11_FALCON_GUNNER:
        is_single = 0;
        level_text_name = "b01";
        break;
    case LEVEL_NUMBER_COOP_12_ASTEROIDS:
        is_single = 0;
        level_text_name = "b02";
        break;
    case LEVEL_NUMBER_COOP_15_ENDURANCE:
        is_single = 0;
        level_text_name = "b05";
        break;
    case LEVEL_NUMBER_TRAINING:
        is_single = 1;
        level_text_name = "t01";
        break;
    case LEVEL_NUMBER_E_01_LUKE:
        is_single = 1;
        level_text_name = "e01";
        break;
    case LEVEL_NUMBER_E_02_HAN:
        is_single = 1;
        level_text_name = "e02";
        break;
    case LEVEL_NUMBER_L_01_YAVIN:
        is_single = 1;
        level_text_name = "l01";
        break;
    case LEVEL_NUMBER_L_02_DANTOOINE:
        is_single = 1;
        level_text_name = "l02";
        break;
    case LEVEL_NUMBER_L_03_RALLTIIR:
        is_single = 1;
        level_text_name = "l03";
        break;
    case LEVEL_NUMBER_L_04_RALLTIIR_PART2:
        is_single = 1;
        level_text_name = "l04";
        break;
    case LEVEL_NUMBER_L_06_HOTH:
        is_single = 1;
        level_text_name = "l06";
        break;
    case LEVEL_NUMBER_W_01_BAKURA:
        is_single = 1;
        level_text_name = "w01";
        break;
    case LEVEL_NUMBER_W_02_EP2:
        is_single = 1;
        level_text_name = "w02";
        break;
    case LEVEL_NUMBER_W_03_OMEGA3AND4:
        is_single = 1;
        level_text_name = "w03";
        break;
    case LEVEL_NUMBER_W_04_OMEGA4:
        is_single = 1;
        level_text_name = "w04";
        break;
    case LEVEL_NUMBER_W_05_FONDOR_SHIPYARDS:
        is_single = 1;
        level_text_name = "w05";
        break;
    case LEVEL_NUMBER_B_01_DEATH_STAR_ESCAPE:
        is_single = 1;
        level_text_name = "b01";
        break;
    case LEVEL_NUMBER_B_02_HOTH:
        is_single = 1;
        level_text_name = "b02";
        break;
    case LEVEL_NUMBER_B_03_BESPIN:
        is_single = 1;
        level_text_name = "b03";
        break;
    case LEVEL_NUMBER_B_04_DAGOBAH:
        is_single = 1;
        level_text_name = "b04";
        break;
    case LEVEL_NUMBER_B_05_SARLACC_PIT:
        is_single = 1;
        level_text_name = "b05";
        break;
    case LEVEL_NUMBER_B_06_EXECUTOR:
        is_single = 1;
        level_text_name = "b06";
        break;
    case LEVEL_NUMBER_B_07_ENDURANCE:
        is_single = 1;
        level_text_name = "b07";
        break;
    default:
        is_single = 0;
        level_text_name = "? undefined ?";
        break;
    }
    sprintf(text_name, "%s%s", level_text_prefixes[is_single], level_text_name);
    return RS_levelSelectFindText(text_name);
}

// Sets up a text of the menu with the levels. The table of the texts says how it lies next to its place and how large its letters are.
void RS_menuTextSetUp(TextImage *image, const Text *text, const Vec2 *place, float size, const Color *color, int shadow, const u16 *letters)
{
    RS_textImageSetFont(image, RS_textGetLoadedFont(text));
    if (place)
        RS_textImageSetPosition(image, place->values[0], place->values[1]);
    else
        RS_textImageSetPosition(image, 0.0f, 0.0f);
    RS_textImageSetShadow(image, 1, 1.5f, 1.5f, 0.7f);
    if (text->alignment & TEXT_LEFT)
        RS_textImageSetAlignment(image, TEXT_IMAGE_LEFT);
    else if (text->alignment & TEXT_RIGHT)
        RS_textImageSetAlignment(image, TEXT_IMAGE_RIGHT);
    else
        RS_textImageSetAlignment(image, TEXT_IMAGE_CENTER);
    if (color)
        RS_textImageSetColor(image, 0, color->r, color->g, color->b, color->a);
    else
        RS_textImageSetColor(image, 0, 255, 255, 255, 255);
    switch (shadow) {
    case 1:
        RS_textImageSetShadow(image, 1, 1.5f, 1.5f, 0.7f);
        break;
    case 2:
        RS_textImageSetShadow(image, 1, 2.2f, 2.2f, 0.7f);
        break;
    }
    RS_textImageSetSize(image, size * text->size);
    RS_textImageSetOpacity(image, 1.0f);
    RS_textImageSetVisible(image, 1);
    RS_textImageSetText(image, letters ? letters : text->text);
    if (place)
        RS_textPlaceNextTo(image, text, place->values[0], place->values[1], 0, 0);
}

// Loads the pictures of the buttons for the menu with the levels, and puts two of them into the font of its texts.
void RS_levelSelectLoadButtons()
{
    menu_button_pictures[BUTTON_PICTURE_Y].RS_init("yButton", 1);
    menu_button_pictures[BUTTON_PICTURE_A].RS_init("sPwrUpButtonA", 1);
    menu_button_pictures[BUTTON_PICTURE_C_STICK].RS_init("sPwrUpButtonC3", 1);
    menu_button_pictures[BUTTON_PICTURE_C_STICK + 1].RS_init("sPwrUpButtonC2", 1);
    menu_button_pictures[BUTTON_PICTURE_C_STICK + 2].RS_init("sPwrUpButtonC1", 1);
    RS_fontsLoadAll();

    const Text *text = RS_findMenuText("LvlDesc");

    RS_fontSetLetterPicture(RS_textGetLoadedFont(text), LETTER_C_STICK, &menu_button_pictures[BUTTON_PICTURE_C_STICK + 1], 12, 10, -4, 0,
                            0.8f / (text->size * 0.8f));
    text = RS_findMenuText("Unlock2");
    RS_fontSetLetterPicture(RS_textGetLoadedFont(text), LETTER_BUTTON_A, &menu_button_pictures[BUTTON_PICTURE_A], 20, 20, -5, 0,
                            0.5f / (text->size * 0.6f));
}

// Updates the names of the levels in their menu for one frame: they fade in or out, and where there are two arrows for one place
// they change every second.
void RS_levelNamesUpdate(LevelNames *names, float seconds)
{
    const float speed = 4.0f;
    int i;

    RS_tweenUpdate(names, seconds);

    float old_time = names->turn_time;

    names->turn_time = RS_remainder(old_time + seconds, 1.0f);
    if (old_time > names->turn_time) {
        for (i = 0; i <= 1; i++) {
            // The arrows for left and up have the same place, and those for right and down.
            if ((names->names[i].ways & (WAY_LEFT | WAY_UP)) == (WAY_LEFT | WAY_UP))
                names->names[i].shown_ways = (names->names[i].shown_ways & ~(WAY_LEFT | WAY_UP))
                                             | (names->names[i].shown_ways & WAY_UP ? WAY_LEFT : WAY_UP);
            if ((names->names[i].ways & (WAY_RIGHT | WAY_DOWN)) == (WAY_RIGHT | WAY_DOWN))
                names->names[i].shown_ways = (names->names[i].shown_ways & ~(WAY_RIGHT | WAY_DOWN))
                                             | (names->names[i].shown_ways & WAY_DOWN ? WAY_RIGHT : WAY_DOWN);
        }
    }

    RS_sin((names->turn_time + 0.75f) * 2.0f * 3.14159265f); // UNUSED: RS_levelNamesDrawMedalsAndArrows works it out again

    float highest = 1.0f;

    if (names->fade < 0.0f)
        names->fade = RS_min(names->fade + seconds * speed, 0.0f);
    else if (names->fade > 0.0f)
        names->fade = RS_min(names->fade + seconds * speed, highest);

    for (i = 0; i < 2; i++) {
        float opacity;

        if (names->names[i].fade > 0.0f)
            names->names[i].fade = RS_min(names->names[i].fade + seconds * speed, 1.0f);
        else if (names->names[i].fade < 0.0f)
            names->names[i].fade = RS_min(names->names[i].fade + seconds * speed, 0.0f);

        opacity = RS_abs(names->names[i].fade) * RS_tweenGetValue(names);
        RS_textImageSetVisible(&names->names[i].image, opacity != 0.0f);
        RS_textImageSetOpacity(&names->names[i].image, opacity);
    }
}

// Shows the name of another level in the menu, with its medal and the arrows. The last name fades out.
//
// place: 0: the name begins at the left edge, 2: it ends at the right edge, else it is in the middle.
void RS_levelNamesShow(LevelNames *names, int level, unsigned int ways, int place)
{
    const Text *text = RS_levelSelectGetLevelName(level);
    int i;

    if (level < 0) {
        for (i = 0; i < 2; i++)
            names->names[i].fade = -RS_abs(names->names[i].fade);
        return;
    }

    int slot = 0;

    for (i = 0; i < 2; i++) {
        if (names->names[i].fade == 0.0f || names->names[i].fade < names->names[slot].fade)
            slot = i;
    }
    for (i = 0; i < 2; i++) {
        names->names[i].fade = i != slot ? -RS_abs(names->names[i].fade) : 1.0f / 60.0f;
    }
    names->names[slot].ways = ways;
    names->names[slot].shown_ways = (ways & (WAY_LEFT | WAY_UP)) == (WAY_LEFT | WAY_UP) ? WAY_LEFT : ways & (WAY_LEFT | WAY_UP);
    if ((ways & (WAY_RIGHT | WAY_DOWN)) == (WAY_RIGHT | WAY_DOWN))
        names->names[slot].shown_ways |= WAY_RIGHT;
    else
        names->names[slot].shown_ways |= ways & (WAY_RIGHT | WAY_DOWN);
    switch (ways) {
    case WAY_LEFT:
    case WAY_RIGHT:
    case WAY_UP:
    case WAY_LEFT | WAY_UP:
    case WAY_DOWN:
    case WAY_RIGHT | WAY_DOWN:
        names->names[slot].is_one_sided = 1;
        break;
    default:
        names->names[slot].is_one_sided = 0;
        break;
    }

    RS_textImageSetFont(&names->names[slot].image, RS_textGetLoadedFont(text));
    names->names[slot].image.RS_setView(-1);
    RS_textImageSetSize(&names->names[slot].image, text->size);
    RS_textImageSetColor(&names->names[slot].image, 0, menu_text_color.r, menu_text_color.g, menu_text_color.b, 255);
    RS_textImageSetShadow(&names->names[slot].image, 1, 2.2f, 2.2f, 0.7f);
    RS_textImageSetOpacity(&names->names[slot].image, 0.0f);
    RS_textImageSetVisible(&names->names[slot].image, 1);
    switch (place) {
    case 0:
        RS_textImageSetPosition(&names->names[slot].image, 0.14f, 395.0f / 480.0f);
        RS_textImageSetAlignment(&names->names[slot].image, TEXT_IMAGE_LEFT);
        break;
    case 2:
        RS_textImageSetPosition(&names->names[slot].image, 0.86f, 395.0f / 480.0f);
        RS_textImageSetAlignment(&names->names[slot].image, TEXT_IMAGE_RIGHT);
        break;
    default:
        RS_textImageSetPosition(&names->names[slot].image, 0.5f, 395.0f / 480.0f);
        RS_textImageSetAlignment(&names->names[slot].image, TEXT_IMAGE_CENTER);
        break;
    }
    RS_textImageSetText(&names->names[slot].image, text->text);

    Vec2 low;
    Vec2 high;

    RS_textImageMeasure(&names->names[slot].image, &low.values[0], &high.values[0], &low.values[1], &high.values[1]);
    names->names[slot].left.values[0] = (low.values[0] - 0.5f) * 2.0f - 25.0f / 320.0f;
    names->names[slot].left.values[1] = 1.0f - (low.values[1] + high.values[1]);
    names->names[slot].right.values[0] = (high.values[0] - 0.5f) * 2.0f + 25.0f / 320.0f;
    names->names[slot].right.values[1] = 1.0f - (low.values[1] + high.values[1]);

    switch (RS_profileGetMedal(&current_saved_game, current_saved_game.profile, level)) {
    case SAVED_MEDAL_BRONZE:
        names->names[slot].medal = LEVEL_MEDAL_BRONZE;
        break;
    case SAVED_MEDAL_SILVER:
        names->names[slot].medal = LEVEL_MEDAL_SILVER;
        break;
    case SAVED_MEDAL_GOLD:
        names->names[slot].medal = LEVEL_MEDAL_GOLD;
        break;
    default:
        names->names[slot].medal = LEVEL_MEDAL_NONE;
        break;
    }
    if (RS_profileHasAceMedal(&current_saved_game, current_saved_game.profile, level))
        names->names[slot].medal = LEVEL_MEDAL_FINAL;
}

// Draws what belongs to the names of the levels in their menu: a medal on both sides, and arrows for the ways to other levels, which go
// slowly on and off.
void RS_levelNamesDrawMedalsAndArrows(LevelNames *names, Viewport *viewport)
{
    HudPlace place;

    place.scale_y = 0.5f;
    place.scale_x = 0.5f;

    HudOffset shadow_offset;
    HudOffset offset;
    int i;

    offset.alignment = shadow_offset.alignment = IMAGE_DRAW_CENTERED;
    offset.x = offset.y = 0;
    shadow_offset.x = 2;
    shadow_offset.y = -2;
    RS_hudSetScaleForViewport(viewport);
    RS_hudSetPlace(0);

    for (i = 0; i < 2; i++) {
        float opacity = RS_abs(names->names[i].fade) * RS_tweenGetValue(names);

        if (opacity != 0.0f && names->names[i].medal != LEVEL_MEDAL_NONE) {
            IMGextended *medal = &names->medals[names->names[i].medal - 1];

            place.x = names->names[i].left.values[0];
            place.y = names->names[i].left.values[1];
            RS_hudSetRelativePlace(&place);
            RS_hudElementDraw(medal, &offset, 0, opacity, 0);
            place.x = names->names[i].right.values[0];
            place.y = names->names[i].right.values[1];
            RS_hudSetRelativePlace(&place);
            RS_hudElementDraw(medal, &offset, 0, opacity, 0);
        }
    }

    place.scale_x = place.scale_y = 1.0f;

    float brightness = RS_clamp((RS_sin((names->turn_time + 0.75f) * 2.0f * 3.14159265f) + 1.0f) * 0.5f, 0.0f, 1.0f);

    for (i = 0; i < 2; i++) {
        float opacity = RS_abs(names->names[i].fade) * RS_tweenGetValue(names) * brightness * RS_abs(names->fade);

        if (opacity == 0.0f)
            continue;

        place.x = names->names[i].left.values[0];
        place.y = names->names[i].left.values[1];
        offset.alignment = shadow_offset.alignment = IMAGE_DRAW_CENTERED;
        RS_hudSetRelativePlace(&place);
        if (names->names[i].shown_ways & WAY_LEFT) {
            RS_hudElementDraw(&names->arrows[ARROW_LEFT], &shadow_offset, &arrow_shadow_color, opacity, 0);
            RS_hudElementDraw(&names->arrows[ARROW_LEFT], &offset, &menu_text_color, opacity, 0);
        }
        if (names->names[i].shown_ways & WAY_UP) {
            RS_hudElementDraw(&names->arrows[ARROW_UP], &shadow_offset, &arrow_shadow_color, opacity, 0);
            RS_hudElementDraw(&names->arrows[ARROW_UP], &offset, &menu_text_color, opacity, 0);
        }
        if (names->names[i].is_one_sided && names->names[i].shown_ways & WAY_RIGHT) {
            offset.alignment = shadow_offset.alignment = IMAGE_DRAW_CENTERED | IMAGE_DRAW_MIRROR_X;
            RS_hudElementDraw(&names->arrows[ARROW_LEFT], &shadow_offset, &arrow_shadow_color, opacity, 0);
            RS_hudElementDraw(&names->arrows[ARROW_LEFT], &offset, &menu_text_color, opacity, 0);
        }
        if (names->names[i].is_one_sided && names->names[i].shown_ways & WAY_DOWN) {
            offset.alignment = shadow_offset.alignment = IMAGE_DRAW_CENTERED | IMAGE_DRAW_MIRROR_Y;
            RS_hudElementDraw(&names->arrows[ARROW_UP], &shadow_offset, &arrow_shadow_color, opacity, 0);
            RS_hudElementDraw(&names->arrows[ARROW_UP], &offset, &menu_text_color, opacity, 0);
        }

        place.x = names->names[i].right.values[0];
        place.y = names->names[i].right.values[1];
        RS_hudSetRelativePlace(&place);
        if (names->names[i].shown_ways & WAY_RIGHT) {
            offset.alignment = shadow_offset.alignment = IMAGE_DRAW_CENTERED | IMAGE_DRAW_MIRROR_X;
            RS_hudElementDraw(&names->arrows[ARROW_LEFT], &shadow_offset, &arrow_shadow_color, opacity, 0);
            RS_hudElementDraw(&names->arrows[ARROW_LEFT], &offset, &menu_text_color, opacity, 0);
        }
        if (names->names[i].shown_ways & WAY_DOWN) {
            offset.alignment = shadow_offset.alignment = IMAGE_DRAW_CENTERED | IMAGE_DRAW_MIRROR_Y;
            RS_hudElementDraw(&names->arrows[ARROW_UP], &shadow_offset, &arrow_shadow_color, opacity, 0);
            RS_hudElementDraw(&names->arrows[ARROW_UP], &offset, &menu_text_color, opacity, 0);
        }
        if (names->names[i].is_one_sided && names->names[i].shown_ways & WAY_LEFT) {
            offset.alignment = shadow_offset.alignment = IMAGE_DRAW_CENTERED;
            RS_hudElementDraw(&names->arrows[ARROW_LEFT], &shadow_offset, &arrow_shadow_color, opacity, 0);
            RS_hudElementDraw(&names->arrows[ARROW_LEFT], &offset, &menu_text_color, opacity, 0);
        }
        if (names->names[i].is_one_sided && names->names[i].shown_ways & WAY_UP) {
            offset.alignment = shadow_offset.alignment = IMAGE_DRAW_CENTERED;
            RS_hudElementDraw(&names->arrows[ARROW_UP], &shadow_offset, &arrow_shadow_color, opacity, 0);
            RS_hudElementDraw(&names->arrows[ARROW_UP], &offset, &menu_text_color, opacity, 0);
        }
    }
}

// Sets up the title of the menu with the levels, and the text about the C-stick.
void RS_levelSelectHelpInit(LevelSelectHelp *help)
{
    Vec2 place;

    place.values[0] = 0.5f;
    place.values[1] = 58.0f / 480.0f;
    RS_showMenuText(&help->title, "SelMission", &place, 1.0f, &menu_text_color, 2, 0);
    help->frame = 0;
    help->frame_time = 5.0f;

    const Text *text = RS_findMenuText("LvlDesc");

    RS_textImageSetFont(&help->buttons, RS_textGetLoadedFont(text));
    help->buttons.RS_setView(-1);
    RS_textImageSetSize(&help->buttons, text->size * 0.6f);
    RS_textImageSetColor(&help->buttons, 0, 255, 255, 255, 255);
    RS_textImageSetShadow(&help->buttons, 1, 1.5f, 1.5f, 0.7f);
    RS_textImageSetOpacity(&help->buttons, 0.0f);
    RS_textImageSetVisible(&help->buttons, 1);
    RS_textImageSetPosition(&help->buttons, 0.5f, 98.0f / 480.0f);
    RS_textImageSetAlignment(&help->buttons, TEXT_IMAGE_CENTER);
    RS_textImageSetText(&help->buttons, text->text);
}

// Updates the title of the menu with the levels and the text about the C-stick for one frame. The stick in that text rests for five
// seconds at first, later for ten; then it moves and comes back.
void RS_levelSelectHelpUpdate(LevelSelectHelp *help, float seconds)
{
    RS_tweenUpdate(help, seconds);
    RS_textImageSetOpacity(&help->title, RS_tweenGetValue(help));
    RS_textImageSetOpacity(&help->buttons, RS_tweenGetValue(help));
    help->frame_time -= seconds;
    if (help->frame_time <= 0.0f) {
        int picture = help->frame == 3 ? 1 : help->frame;
        const Text *text = RS_findMenuText("LvlDesc");

        RS_fontRemoveLetterPicture(RS_textGetLoadedFont(text), LETTER_C_STICK);
        RS_fontSetLetterPicture(RS_textGetLoadedFont(text), LETTER_C_STICK, &menu_button_pictures[BUTTON_PICTURE_C_STICK + picture], 12, 10, -4, 0,
            0.8f / (text->size * 0.8f));
        help->frame++;
        if (help->frame >= C_STICK_FRAME_COUNT) {
            help->frame = 0;
            help->frame_time = 10.0f;
        } else {
            help->frame_time = 0.3f;
        }
    }
}

// Shows how many medal points a level costs, if it has to be bought. Returns whether the player has enough of them.
int RS_levelPriceShow(LevelPrice *price, int level, int place)
{
    if (!RS_levelIsForSale(level) || !RS_profileIsLevelLocked(&current_saved_game, current_saved_game.profile, level)) {
        price->state = PRICE_NONE;
        return 0;
    }

    int cost = RS_levelGetPrice(level);
    int points = current_saved_game.RS_getProfile().medal_points;
    const char *name;
    u16 text[1024];

    if (points < cost) {
        price->state = PRICE_TOO_HIGH;
        name = points == 1 ? "Unlock1Single" : "Unlock1";
    } else {
        price->state = PRICE_CAN_BUY;
        name = points == 1 ? "Unlock2Single" : "Unlock2";
    }
    price->place = place;
    RS_textFormat(text, RS_findMenuText(name)->text, cost, points);
    RS_showMenuText(&price->price, name, &level_price_places[price->place], 0.75f, 0, 1, text);
    price->level = level;
    return price->state == PRICE_CAN_BUY;
}

// Finds a text of the menu with the levels.
const Text *RS_levelSelectFindText(const char *name)
{
    return RS_findMenuText(name);
}

// Frees the pictures of the buttons for the menu with the levels again.
void RS_levelSelectFreeButtons()
{
    RS_fontRemoveLetterPicture(RS_textGetLoadedFont(RS_findMenuText("LvlDesc")), LETTER_C_STICK);
    RS_fontRemoveLetterPicture(RS_textGetLoadedFont(RS_findMenuText("Unlock2")), LETTER_BUTTON_A);
    for (unsigned int i = 0; i < BUTTON_PICTURE_COUNT; i++)
        RS_imageFree(&menu_button_pictures[i]);
    RS_fontsReleaseAll();
}

// Sets up the names of the levels in their menu, and loads the pictures of the medals and the arrows.
void RS_levelNamesInit(LevelNames *names)
{
    for (int i = 0; i < 2; i++) {
        names->names[i].fade = 0.0f;
        RS_textImageSetVisible(&names->names[i].image, 0);
    }
    names->turn_time = 0.0f;
    names->fade = 1.0f;
    names->medals[LEVEL_MEDAL_BRONZE - 1].RS_init("bronzeMedalIcon", 1);
    names->medals[LEVEL_MEDAL_SILVER - 1].RS_init("silverMedalIcon", 1);
    names->medals[LEVEL_MEDAL_GOLD - 1].RS_init("goldMedalIcon", 1);
    names->medals[LEVEL_MEDAL_FINAL - 1].RS_init("finalMedalIcon", 1);
    names->arrows[ARROW_LEFT].RS_init("arrow_left", 1);
    names->arrows[ARROW_UP].RS_init("arrow_up", 1);
}

// Frees the pictures of the medals and the arrows in the menu with the levels.
void RS_levelNamesFree(LevelNames *names)
{
    RS_imageFree(&names->medals[LEVEL_MEDAL_BRONZE - 1]);
    RS_imageFree(&names->medals[LEVEL_MEDAL_SILVER - 1]);
    RS_imageFree(&names->medals[LEVEL_MEDAL_GOLD - 1]);
    RS_imageFree(&names->medals[LEVEL_MEDAL_FINAL - 1]);
    RS_imageFree(&names->arrows[ARROW_LEFT]);
    RS_imageFree(&names->arrows[ARROW_UP]);
}

// Fades the arrows in the menu with the levels out or in.
void RS_levelNamesHideArrows(LevelNames *names, int is_hidden)
{
    if (is_hidden)
        names->fade = -RS_abs(names->fade);
    else
        names->fade = names->fade < 0.0f ? -names->fade : names->fade != 0.0f ? names->fade : 0.01f;
}

// UNUSED: something of the help, which has nothing to do.
void RS_levelSelectHelpFree(LevelSelectHelp *)
{
}

// Sets up the texts about the price of a level, with their other colors: color 1 of the price is green, that of the question yellow. Colors 2 and 3 of the
// question are red, and 2 blinks: probably that is the answer that is chosen.
void RS_levelPriceInit(LevelPrice *price)
{
    RS_textImageSetColor(&price->price, 1, 100, 255, 100, 255);
    RS_textImageSetColor(&price->question, 1, 251, 227, 81, 255);
    RS_textImageSetColor(&price->question, 2, 255, 100, 120, 255);
    RS_textImageSetColor(&price->question, 3, 255, 100, 120, 255);
    RS_textImageStartColorAnimation(&price->question, 2, &price_answer_blink_color_a, &price_answer_blink_color_b, 1, 1.5f);
    price->state = PRICE_NONE;
    price->question_opacity = 0.0f;
    price->price_opacity = 0.0f;
}

// UNUSED: something of the price, which has nothing to do.
void RS_levelPriceFree(LevelPrice *)
{
}

// Updates the texts about the price of a level for one frame: one of them fades in, the other one out.
void RS_levelPriceUpdate(LevelPrice *price, float seconds)
{
    if (price->state == PRICE_TOO_HIGH || price->state == PRICE_CAN_BUY)
        price->price_opacity += seconds * 2.0f;
    else
        price->price_opacity -= seconds * 2.0f;
    price->price_opacity = RS_clamp(price->price_opacity, 0.0f, 1.0f);
    if (price->state == PRICE_ASKS_YES || price->state == PRICE_ASKS_NO)
        price->question_opacity += seconds * 2.0f;
    else
        price->question_opacity -= seconds * 2.0f;
    price->question_opacity = RS_clamp(price->question_opacity, 0.0f, 1.0f);
    RS_textImageSetOpacity(&price->price, price->price_opacity);
    RS_textImageSetOpacity(&price->question, price->question_opacity);
}

// Asks whether to buy the level, with "yes" or "no" as the answer that is chosen.
void RS_levelPriceAsk(LevelPrice *price, int is_yes)
{
    if (price->state == PRICE_NONE || price->state == PRICE_TOO_HIGH)
        return;

    const char *name = is_yes ? "UnlockYes" : "UnlockNo";
    u16 text[1024];

    RS_textFormat(text, RS_findMenuText(name)->text, RS_levelGetPrice(price->level));
    RS_showMenuText(&price->question, name, &level_price_places[price->place], 0.75f, 0, 1, text);
    price->state = is_yes ? PRICE_ASKS_YES : PRICE_ASKS_NO;
}
