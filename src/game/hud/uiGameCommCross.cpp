#include "audio/events.h"
#include "audio/narrator.h"
#include "characters/character.h"
#include "cutscene/cutscene.h"
#include "globals.h"
#include "graphics/view.h"
#include "hud/button_press.h"
#include "hud/hud.h"
#include "hud/target_computer.h"
#include "level_data/level_data.h"
#include "math/vector.h"
#include "math_asm.h"
#include "objects/object_table.h"
#include "player/player.h"
#include "system/gba_link.h"
#include "system/pad.h"

// What a cross says for one kind of orders (CommandCross::speeches): SPEECH_MENU_OPENS, then the four orders, then the answers to them.
enum { SPEECH_MENU_OPENS = 0, SPEECH_ORDER_UP = 1, SPEECH_ANSWER_UP = 5, SPEECH_COUNT = 9 };

// Whether the command crosses are there: RS_commandCrossesInit makes them.
CommandCrosses command_cross_switch;

IMGextended command_cross_images[COMMAND_IMAGE_COUNT];

// Sets everything in a new command cross: it is closed, and nothing is said when an order is given.
void RS_commandCrossInit(CommandCross *cross, int player)
{
    cross->player = player;
    cross->step = COMMAND_CROSS_CLOSED;
    cross->opacity = 0.0f;
    cross->menu_opacity = 1.0f;
    cross->order = ORDER_NONE;
    cross->weapon_count = 3;
    cross->ground_groups[0] = 0xffff;
    cross->wingman_count = 0;
    cross->can_choose = 0;
    cross->is_blocked = 0;
    cross->is_on_foot = 0;
    cross->targets[0].count = 0;
    cross->targets[1].count = 0;
    cross->targets[2].count = 0;
    cross->targets[3].count = 0;
    cross->next_menu = COMMAND_MENU_NONE;
    cross->menu = COMMAND_MENU_NONE;
    cross->menu_to_confirm = COMMAND_MENU_NONE;
    cross->order_kind = ORDER_KIND_NONE;
    cross->open_delay = 10.0f;
    cross->is_opened_by_player = 0;
    was_wingmen_menu_open = 0;
    no_player_opened_command_cross = 1;
    cross->unk_11 = 1;
    cross->direction = COMMAND_DIRECTION_NONE;
    for (unsigned int kind = 0; kind < ORDER_KIND_NONE; kind++) {
        for (unsigned int i = 0; i < SPEECH_COUNT; i++)
            RS_gsysStrcpy(cross->speeches[kind][i], "<Nothing>");
    }
    RS_commandCrossReset(cross);
    RS_commandCrossResetGba(cross);

    HudGlow *glow = &cross->glow;

    glow->color = command_glow_color;
    glow->blur_count = 0;
    glow->blur = 1.7f;
    RS_hudGlowSetAlphaRange(glow, 70, 140);
}

// Draws one command at its place, with a shadow.
static inline void RS_drawCommand(IMGextended *image, int place, int is_chosen, float opacity)
{
    HudOffset shadow_offset = command_cross_image_offsets[place];

    shadow_offset.x++;
    shadow_offset.y--;
    RS_hudElementDraw(image, &shadow_offset, &command_shadow_color, opacity, 0);
    RS_hudElementDraw(image, &command_cross_image_offsets[place], is_chosen ? &chosen_command_color : &command_color, opacity, 0);
}

// Draws the four commands of a command cross's menu, each with a shadow. chosen: the direction whose command has another color.
void RS_commandCrossDrawCommands(CommandCross *cross, int menu, int chosen, float opacity)
{
    float shown_opacity = cross->opacity * opacity;

    if (shown_opacity == 0.0f)
        return;
    if ((cross->menus[menu].used & COMMAND_USED_TOP) && cross->menus[menu].commands[COMMAND_DIRECTION_UP] != COMMAND_NONE)
        RS_drawCommand(&command_cross_images[cross->menus[menu].commands[COMMAND_DIRECTION_UP]], COMMAND_PLACE_TOP, chosen == COMMAND_DIRECTION_UP, shown_opacity);
    if ((cross->menus[menu].used & COMMAND_USED_RIGHT) && cross->menus[menu].commands[COMMAND_DIRECTION_RIGHT] != COMMAND_NONE)
        RS_drawCommand(&command_cross_images[cross->menus[menu].commands[COMMAND_DIRECTION_RIGHT]], COMMAND_PLACE_RIGHT, chosen == COMMAND_DIRECTION_RIGHT, shown_opacity);
    if ((cross->menus[menu].used & COMMAND_USED_BOTTOM) && cross->menus[menu].commands[COMMAND_DIRECTION_DOWN] != COMMAND_NONE)
        RS_drawCommand(&command_cross_images[cross->menus[menu].commands[COMMAND_DIRECTION_DOWN]], COMMAND_PLACE_BOTTOM, chosen == COMMAND_DIRECTION_DOWN, shown_opacity);
    if ((cross->menus[menu].used & COMMAND_USED_LEFT) && cross->menus[menu].commands[COMMAND_DIRECTION_LEFT] != COMMAND_NONE)
        RS_drawCommand(&command_cross_images[cross->menus[menu].commands[COMMAND_DIRECTION_LEFT]], COMMAND_PLACE_LEFT, chosen == COMMAND_DIRECTION_LEFT, shown_opacity);
}

// Draws a player's command cross: its glow, the four quarters of the cross, the sign in its middle and the commands. When an order has just been
// given, the two quarters next to the chosen command fly away in that direction. While the cross changes to another menu, both menus are shown.
void RS_commandCrossDraw(CommandCross *cross, float opacity)
{
    int chosen = COMMAND_NOT_CHOSEN;

    if (has_versus_orders && cross->is_from_link)
        opacity = 0.0f;
    if (cross->step == COMMAND_CROSS_CLOSED || cross->opacity * opacity == 0.0f)
        return;
    RS_hudSetPlace(&command_cross_places[cross->player + (game_hud.player_count == 1 ? 0 : 1)]);
    if (!RS_hudGetPanel()) {
        HudGlow *glow = &cross->glow;

        if (RS_hudGlowIsEmpty(glow)) {
            RS_hudGlowBegin(glow, 1);
            command_cross_images[COMMAND_IMAGE_CROSS].RS_setBrightness(IMAGE_TWICE_AS_BRIGHT);
            RS_hudElementDraw(&command_cross_images[COMMAND_IMAGE_CROSS], &command_cross_image_offsets[0], 0, 1.0f, 0);
            RS_hudElementDraw(&command_cross_images[COMMAND_IMAGE_CROSS], &command_cross_image_offsets[1], 0, 1.0f, 0);
            RS_hudElementDraw(&command_cross_images[COMMAND_IMAGE_CROSS], &command_cross_image_offsets[2], 0, 1.0f, 0);
            RS_hudElementDraw(&command_cross_images[COMMAND_IMAGE_CROSS], &command_cross_image_offsets[3], 0, 1.0f, 0);
            command_cross_images[COMMAND_IMAGE_CROSS].RS_setBrightness(0);
            RS_hudGlowEnd(glow, 1);
        }
        RS_hudGlowDraw(glow);
    }

    if (cross->step == COMMAND_CROSS_ORDER_GIVEN) {
        float way = 1.0f - (cosf((1.0f - cross->step_time) * 3.14159274f) + 1.0f) * 0.5f; // 0 to 1

        int step_count = 3; // the quarters are drawn three times, one behind the other

        for (int i = 0; i < step_count; i++) {
            float quarter_opacity = cross->opacity * (1.0f - way) / ((step_count - i) * 0.5f);
            float distance = way / (i + 1) * 25.0f;
            Matrix34 matrix;

            switch (cross->chosen_direction) {
            case COMMAND_DIRECTION_UP:
                RS_mtxFromTranslation(matrix, 0.0f, distance, 0.0f);
                RS_hudElementDraw(&command_cross_images[COMMAND_IMAGE_CROSS], &command_cross_image_offsets[0],
                                  &command_glow_color, quarter_opacity, &matrix);
                RS_hudElementDraw(&command_cross_images[COMMAND_IMAGE_CROSS], &command_cross_image_offsets[1],
                                  &command_glow_color, quarter_opacity, &matrix);
                break;
            case COMMAND_DIRECTION_RIGHT:
                RS_mtxFromTranslation(matrix, distance, 0.0f, 0.0f);
                RS_hudElementDraw(&command_cross_images[COMMAND_IMAGE_CROSS], &command_cross_image_offsets[1],
                                  &command_glow_color, quarter_opacity, &matrix);
                RS_hudElementDraw(&command_cross_images[COMMAND_IMAGE_CROSS], &command_cross_image_offsets[2],
                                  &command_glow_color, quarter_opacity, &matrix);
                break;
            case COMMAND_DIRECTION_DOWN:
                RS_mtxFromTranslation(matrix, 0.0f, -distance, 0.0f);
                RS_hudElementDraw(&command_cross_images[COMMAND_IMAGE_CROSS], &command_cross_image_offsets[2],
                                  &command_glow_color, quarter_opacity, &matrix);
                RS_hudElementDraw(&command_cross_images[COMMAND_IMAGE_CROSS], &command_cross_image_offsets[3],
                                  &command_glow_color, quarter_opacity, &matrix);
                break;
            case COMMAND_DIRECTION_LEFT:
                RS_mtxFromTranslation(matrix, -distance, 0.0f, 0.0f);
                RS_hudElementDraw(&command_cross_images[COMMAND_IMAGE_CROSS], &command_cross_image_offsets[3],
                                  &command_glow_color, quarter_opacity, &matrix);
                RS_hudElementDraw(&command_cross_images[COMMAND_IMAGE_CROSS], &command_cross_image_offsets[0],
                                  &command_glow_color, quarter_opacity, &matrix);
                break;
            }
        }
        if ((int)(cross->step_time * 8.0f) & 1) // the chosen command blinks
            chosen = cross->chosen_direction;
    }

    RS_hudElementDraw(&command_cross_images[COMMAND_IMAGE_CROSS], &command_cross_image_offsets[0], 0, cross->opacity * opacity, 0);
    RS_hudElementDraw(&command_cross_images[COMMAND_IMAGE_CROSS], &command_cross_image_offsets[1], 0, cross->opacity * opacity, 0);
    RS_hudElementDraw(&command_cross_images[COMMAND_IMAGE_CROSS], &command_cross_image_offsets[2], 0, cross->opacity * opacity, 0);
    RS_hudElementDraw(&command_cross_images[COMMAND_IMAGE_CROSS], &command_cross_image_offsets[3], 0, cross->opacity * opacity, 0);

    if (cross->menu == COMMAND_MENU_GROUND)
        RS_hudElementDraw(&command_cross_images[COMMAND_IMAGE_GROUND_SIGN], &command_cross_image_offsets[COMMAND_PLACE_MIDDLE], &command_sign_color,
                          cross->opacity * opacity * cross->menu_opacity, 0);
    else if (cross->next_menu == COMMAND_MENU_GROUND)
        RS_hudElementDraw(&command_cross_images[COMMAND_IMAGE_GROUND_SIGN], &command_cross_image_offsets[COMMAND_PLACE_MIDDLE], &command_sign_color,
                          cross->opacity * opacity * (1.0f - cross->menu_opacity), 0);
    if (cross->menu == COMMAND_MENU_EWOKS)
        RS_hudElementDraw(&command_cross_images[COMMAND_IMAGE_EWOKS_SIGN], &command_cross_image_offsets[COMMAND_PLACE_MIDDLE], &command_sign_color,
                          cross->opacity * opacity * cross->menu_opacity, 0);
    else if (cross->next_menu == COMMAND_MENU_EWOKS)
        RS_hudElementDraw(&command_cross_images[COMMAND_IMAGE_EWOKS_SIGN], &command_cross_image_offsets[COMMAND_PLACE_MIDDLE], &command_sign_color,
                          cross->opacity * opacity * (1.0f - cross->menu_opacity), 0);
    if (cross->menu == COMMAND_MENU_REPAIR || cross->menu == COMMAND_MENU_OPEN)
        RS_hudElementDraw(&command_cross_images[COMMAND_IMAGE_REPAIR_SIGN], &command_cross_image_offsets[COMMAND_PLACE_MIDDLE], &command_sign_color,
                          cross->opacity * opacity * cross->menu_opacity, 0);
    else if (cross->next_menu == COMMAND_MENU_REPAIR || cross->next_menu == COMMAND_MENU_OPEN)
        RS_hudElementDraw(&command_cross_images[COMMAND_IMAGE_REPAIR_SIGN], &command_cross_image_offsets[COMMAND_PLACE_MIDDLE], &command_sign_color,
                          cross->opacity * opacity * (1.0f - cross->menu_opacity), 0);

    RS_commandCrossDrawCommands(cross, cross->menu, chosen, cross->menu_opacity * opacity);
    if (cross->next_menu != COMMAND_MENU_NONE)
        RS_commandCrossDrawCommands(cross, cross->next_menu, chosen, (1.0f - cross->menu_opacity) * opacity);
}

// Updates the command cross of a player for one frame: opens and closes its menus and gives the order that is chosen, with the
// player's directional buttons or his Game Boy Advance.
void RS_commandCrossUpdate(CommandCross *cross, float seconds)
{
    int handles[8];
    PLAYER *player = player_manager->RS_getPlayer(cross->player);
    PLAYERcraft *craft = player_manager->RS_getCraft(cross->player);
    int count;
    int i = 0;

    cross->is_on_foot = player->is_on_foot == 1;
    count = RS_wingmenGetHandles(&ai_shared, 8, handles);
    cross->wingman_count = 0;
    for (; i < count; i++) {
        if (RS_wingmanGetPlayer(&ai_shared, handles[i]) == cross->player)
            cross->wingman_count++;
    }

    if (!cross->menus[COMMAND_MENU_WINGMEN].is_filled)
        RS_commandCrossFindTargets(cross);
    RS_commandCrossUpdateGba(cross, seconds);

    switch (cross->step) {
    case COMMAND_CROSS_APPEARS:
        cross->step_time += seconds * 2.0f;
        if (cross->step_time >= 1.0f) {
            cross->step = COMMAND_CROSS_OPEN;
            cross->step_time = 10.0f;
            cross->opacity = 1.0f;
            RS_commandCrossSetCanChoose(cross, 1);
        } else {
            cross->opacity = cross->step_time;
        }
        break;
    case COMMAND_CROSS_OPEN:
        if (cross->menu != COMMAND_MENU_REPAIR && cross->menu != COMMAND_MENU_LOCKS && cross->menu != COMMAND_MENU_TRAINING) {
            cross->step_time -= seconds;
            if (cross->step_time <= 0.0f) {
                cross->order = ORDER_TIME_OVER;
                cross->order_kind = cross->menu == COMMAND_MENU_WINGMEN ? ORDER_KIND_WINGMEN
                    : cross->menu == COMMAND_MENU_GROUND || cross->menu == COMMAND_MENU_EWOKS ? ORDER_KIND_EWOKS : ORDER_KIND_NONE;
                RS_commandCrossOpenMenu(cross, COMMAND_MENU_NONE);
                RS_commandCrossClearGroundGroups(cross);
                RS_commandCrossRunOrderScript(cross);
            }
        } else if (cross->menu == COMMAND_MENU_LOCKS) {
            if (!RS_targetCompHasViewLocks(&target_computer_switch, cross->player)) {
                RS_commandCrossOpenMenu(cross, COMMAND_MENU_NONE);
                RS_commandCrossOpenLocks(cross, 0);
                RS_targetCompClearLocks(&target_computer_switch, cross->player);
            }
        } else if (cross->menu == COMMAND_MENU_REPAIR) {
            if (!craft || !craft->RS_hasDroid() || RS_playerStateGet(&craft->player_state))
                RS_commandCrossOpenRepair(cross, 0);
        }
        break;
    case COMMAND_CROSS_DISAPPEARS:
        cross->step_time -= seconds * 2.0f;
        if (cross->step_time <= 0.0f) {
            cross->step = COMMAND_CROSS_CLOSED;
            cross->opacity = cross->step_time = 0.0f;
            cross->menu_to_confirm = cross->menu = cross->next_menu = COMMAND_MENU_NONE;
            for (i = 0; i < COMMAND_MENU_COUNT; i++)
                cross->menus[i].is_open = 0;
            if (cross->open_delay < 20.0f)
                cross->open_delay = 20.0f;
            cross->is_from_link = 0;
        } else {
            cross->opacity = cross->step_time;
        }
        break;
    case COMMAND_CROSS_ORDER_GIVEN:
        cross->step_time -= seconds * 2.0f;
        if (cross->step_time <= 0.0f) {
            if (cross->menu_to_confirm != COMMAND_MENU_NONE)
                RS_commandCrossOpenMenu(cross, COMMAND_MENU_CONFIRM);
            else
                RS_commandCrossOpenMenu(cross, COMMAND_MENU_NONE);
        }
        break;
    case COMMAND_CROSS_CHANGES_MENU:
        cross->step_time += seconds * 4.0f;
        if (cross->step_time >= 1.0f) {
            cross->menu = cross->next_menu;
            cross->next_menu = COMMAND_MENU_NONE;
            cross->step = COMMAND_CROSS_OPEN;
            cross->step_time = 10.0f;
            cross->menu_opacity = 1.0f;
            RS_commandCrossSetCanChoose(cross, 1);
        } else {
            cross->menu_opacity = 1.0f - cross->step_time;
        }
        break;
    case COMMAND_CROSS_CLOSED:
        if (!cross->is_blocked && (cross->menus[COMMAND_MENU_WINGMEN].used & COMMAND_USED_ANY) && (cross->wingman_count || has_ewok_orders)
            && !RS_playerStateGet(&player->player_state) && (!craft || !craft->RS_isTowCableOut())) {
            if (!has_ewok_orders && (!has_versus_orders || !cross->is_linked)) {
                cross->open_delay -= seconds;
                if (cross->open_delay <= 0.0f) {
                    cross->is_opened_by_player = 0;
                    cross->open_delay = 20.0f;
                    RS_commandCrossOpenOrders(cross, 0);
                }
            }
            if (RS_getPressed(player->RS_getInput(), PAD_BUTTON_LEFT | PAD_BUTTON_RIGHT | PAD_BUTTON_DOWN | PAD_BUTTON_UP) != 0.0f) {
                cross->is_opened_by_player = 1;
                if (has_ewok_orders)
                    RS_commandCrossOpenOrders(cross, 1);
                else
                    RS_commandCrossOpenOrders(cross, 0);
                cross->is_opened_by_player = 0;
                no_player_opened_command_cross = 0;
            }
        }
        break;
    }

    if (RS_targetDisplayIsOn(&target_display_switch, cross->player) && (cross->step == COMMAND_CROSS_CLOSED || cross->step == COMMAND_CROSS_OPEN)) {
        if (cross->menu != COMMAND_MENU_LOCKS && RS_targetCompHasViewLocks(&target_computer_switch, cross->player)) {
            RS_commandCrossOpenLocks(cross, 1);
            if (cross->step == COMMAND_CROSS_CLOSED)
                RS_commandCrossOpenOrders(cross, 0);
        } else if (cross->menu == COMMAND_MENU_LOCKS && !RS_targetCompHasViewLocks(&target_computer_switch, cross->player)) {
            RS_commandCrossOpenLocks(cross, 0);
        }
    }

    if (cross->can_choose) {
        bool is_chosen = false;
        int direction = 0;
        int order = ORDER_NONE;

        if ((cross->menus[cross->menu].used & COMMAND_USED_TOP)
            && (RS_getPressed(player->RS_getInput(), PAD_BUTTON_UP) != 0.0f || cross->direction == COMMAND_DIRECTION_UP)) {
            direction = COMMAND_DIRECTION_UP;
            order = ORDER_UP;
            is_chosen = true;
        } else if ((cross->menus[cross->menu].used & COMMAND_USED_BOTTOM)
            && (RS_getPressed(player->RS_getInput(), PAD_BUTTON_DOWN) != 0.0f || cross->direction == COMMAND_DIRECTION_DOWN)) {
            direction = COMMAND_DIRECTION_DOWN;
            order = ORDER_DOWN;
            is_chosen = true;
        } else if ((cross->menus[cross->menu].used & COMMAND_USED_LEFT)
            && (RS_getPressed(player->RS_getInput(), PAD_BUTTON_LEFT) != 0.0f || cross->direction == COMMAND_DIRECTION_LEFT)) {
            direction = COMMAND_DIRECTION_LEFT;
            order = ORDER_LEFT;
            is_chosen = true;
        } else if ((cross->menus[cross->menu].used & COMMAND_USED_RIGHT)
            && (RS_getPressed(player->RS_getInput(), PAD_BUTTON_RIGHT) != 0.0f || cross->direction == COMMAND_DIRECTION_RIGHT)) {
            direction = COMMAND_DIRECTION_RIGHT;
            order = ORDER_RIGHT;
            is_chosen = true;
        }

        if (is_chosen) {
            cross->direction = COMMAND_DIRECTION_NONE;
            switch (cross->menu) {
            case COMMAND_MENU_WINGMEN:
                switch (order) {
                case ORDER_UP:
                    RS_wingmenFormUp(&ai_shared, cross->player);
                    RS_commandCrossSayOrder(cross, ORDER_KIND_WINGMEN, COMMAND_DIRECTION_UP);
                    break;
                case ORDER_DOWN:
                    cross->menu_to_confirm = COMMAND_MENU_WINGMEN;
                    order = ORDER_NONE;
                    break;
                case ORDER_LEFT:
                    RS_commandCrossMarkTargets(cross, 1, 1, -1, -1);
                    RS_wingmenAttack(&ai_shared, cross->player, cross->player == 0 ? GRP_WINGMAN_PLAYER_1_TARGETS : GRP_WINGMAN_PLAYER_2_TARGETS);
                    RS_commandCrossSayOrder(cross, ORDER_KIND_WINGMEN, COMMAND_DIRECTION_LEFT);
                    cross->open_delay = 50.0f;
                    break;
                case ORDER_RIGHT:
                    RS_commandCrossMarkTargets(cross, 1, 0, -1, -1);
                    RS_wingmenAttack(&ai_shared, cross->player, cross->player == 0 ? GRP_WINGMAN_PLAYER_1_TARGETS : GRP_WINGMAN_PLAYER_2_TARGETS);
                    RS_commandCrossSayOrder(cross, ORDER_KIND_WINGMEN, COMMAND_DIRECTION_RIGHT);
                    cross->open_delay = 50.0f;
                    break;
                }
                cross->chosen_direction = direction;
                cross->order = order;
                cross->order_kind = ORDER_KIND_WINGMEN;
                if (order != ORDER_NONE)
                    RS_commandCrossRunOrderScript(cross);
                break;
            case COMMAND_MENU_WINGMEN_STAY:
                switch (order) {
                case ORDER_UP:
                    RS_wingmenFormUp(&ai_shared, cross->player);
                    RS_commandCrossSayOrder(cross, ORDER_KIND_WINGMEN, COMMAND_DIRECTION_UP);
                    break;
                case ORDER_DOWN:
                    RS_wingmenStay(&ai_shared, cross->player);
                    RS_commandCrossSayOrder(cross, ORDER_KIND_WINGMEN, COMMAND_DIRECTION_DOWN);
                    break;
                case ORDER_LEFT:
                    RS_commandCrossMarkTargets(cross, 1, 1, -1, -1);
                    RS_wingmenAttack(&ai_shared, cross->player, cross->player == 0 ? GRP_WINGMAN_PLAYER_1_TARGETS : GRP_WINGMAN_PLAYER_2_TARGETS);
                    RS_commandCrossSayOrder(cross, ORDER_KIND_WINGMEN, COMMAND_DIRECTION_LEFT);
                    cross->open_delay = 50.0f;
                    break;
                case ORDER_RIGHT:
                    RS_commandCrossMarkTargets(cross, 1, 0, -1, -1);
                    RS_wingmenAttack(&ai_shared, cross->player, cross->player == 0 ? GRP_WINGMAN_PLAYER_1_TARGETS : GRP_WINGMAN_PLAYER_2_TARGETS);
                    RS_commandCrossSayOrder(cross, ORDER_KIND_WINGMEN, COMMAND_DIRECTION_RIGHT);
                    cross->open_delay = 50.0f;
                    break;
                }
                cross->chosen_direction = direction;
                cross->order = order;
                cross->order_kind = ORDER_KIND_WINGMEN;
                if (order != ORDER_NONE)
                    RS_commandCrossRunOrderScript(cross);
                break;
            case COMMAND_MENU_VERSUS:
                switch (order) {
                case ORDER_UP:
                    RS_wingmenFormUp(&ai_shared, cross->player);
                    RS_commandCrossSayOrder(cross, ORDER_KIND_WINGMEN, COMMAND_DIRECTION_UP);
                    break;
                case ORDER_DOWN:
                    RS_commandCrossFireWingmenWeapons(cross);
                    RS_commandCrossSayOrder(cross, ORDER_KIND_WINGMEN, COMMAND_DIRECTION_DOWN);
                    cross->open_delay = 50.0f;
                    break;
                case ORDER_LEFT:
                    RS_commandCrossMarkTargets(cross, 1, 1, cross->player == 0 ? GRP_AIMING_AID_TEAM_1 : GRP_AIMING_AID_TEAM_2, -1);
                    RS_wingmenAttack(&ai_shared, cross->player, cross->player == 0 ? GRP_WINGMAN_PLAYER_1_TARGETS : GRP_WINGMAN_PLAYER_2_TARGETS);
                    RS_commandCrossSayOrder(cross, ORDER_KIND_WINGMEN, COMMAND_DIRECTION_LEFT);
                    cross->open_delay = 50.0f;
                    break;
                case ORDER_RIGHT:
                    RS_commandCrossMarkTargets(cross, 1, 0, -1, cross->player);
                    RS_wingmenAttack(&ai_shared, cross->player, cross->player == 0 ? GRP_WINGMAN_PLAYER_1_TARGETS : GRP_WINGMAN_PLAYER_2_TARGETS);
                    RS_commandCrossSayOrder(cross, ORDER_KIND_WINGMEN, COMMAND_DIRECTION_RIGHT);
                    cross->open_delay = 50.0f;
                    break;
                }
                cross->chosen_direction = direction;
                cross->order = order;
                cross->order_kind = ORDER_KIND_WINGMEN;
                if (order != ORDER_NONE)
                    RS_commandCrossRunOrderScript(cross);
                break;
            case COMMAND_MENU_TRAINING:
                switch (order) {
                case ORDER_UP:
                    RS_commandCrossSayOrder(cross, ORDER_KIND_WINGMEN, COMMAND_DIRECTION_UP);
                    break;
                case ORDER_DOWN:
                    RS_commandCrossSayOrder(cross, ORDER_KIND_WINGMEN, COMMAND_DIRECTION_DOWN);
                    break;
                case ORDER_LEFT:
                    RS_commandCrossSayOrder(cross, ORDER_KIND_WINGMEN, COMMAND_DIRECTION_LEFT);
                    break;
                case ORDER_RIGHT:
                    RS_commandCrossSayOrder(cross, ORDER_KIND_WINGMEN, COMMAND_DIRECTION_RIGHT);
                    break;
                }
                cross->chosen_direction = direction;
                cross->order = order;
                cross->order_kind = ORDER_KIND_WINGMEN;
                if (order != ORDER_NONE)
                    RS_commandCrossRunOrderScript(cross);
                break;
            case COMMAND_MENU_LOCKS:
                switch (order) {
                case ORDER_UP:
                    RS_wingmenFormUp(&ai_shared, cross->player);
                    RS_commandCrossSayOrder(cross, ORDER_KIND_WINGMEN, COMMAND_DIRECTION_UP);
                    break;
                case ORDER_DOWN:
                    cross->menu_to_confirm = COMMAND_MENU_WINGMEN;
                    order = ORDER_NONE;
                    break;
                case ORDER_RIGHT:
                case ORDER_LEFT:
                    RS_commandCrossMarkLockedTargets(cross);
                    RS_wingmenAttack(&ai_shared, cross->player, cross->player == 0 ? GRP_WINGMAN_PLAYER_1_TARGETS : GRP_WINGMAN_PLAYER_2_TARGETS);
                    cross->open_delay = 50.0f;
                    break;
                }
                cross->chosen_direction = direction;
                cross->order = order;
                cross->order_kind = ORDER_KIND_WINGMEN;
                if (order != ORDER_NONE)
                    RS_commandCrossRunOrderScript(cross);
                if (cross->order == ORDER_LEFT || cross->order == ORDER_RIGHT)
                    RS_targetCompClearLocks(&target_computer_switch, cross->player);
                break;
            case COMMAND_MENU_GROUND:
                switch (order) {
                case ORDER_UP:
                    RS_commandCrossOrderGround(cross, COMMAND_DIRECTION_UP);
                    break;
                case ORDER_DOWN:
                    cross->menu_to_confirm = COMMAND_MENU_GROUND;
                    order = ORDER_NONE;
                    break;
                case ORDER_LEFT:
                    RS_commandCrossOrderGround(cross, COMMAND_DIRECTION_LEFT);
                    break;
                case ORDER_RIGHT:
                    RS_commandCrossOrderGround(cross, COMMAND_DIRECTION_RIGHT);
                    break;
                }
                RS_commandCrossClearGroundGroups(cross);
                cross->chosen_direction = direction;
                cross->order = order;
                cross->order_kind = ORDER_KIND_EWOKS;
                if (order != ORDER_NONE)
                    RS_commandCrossRunOrderScript(cross);
                break;
            case COMMAND_MENU_EWOKS:
                RS_eventPlay("endorhan_ewok_attackhorn");
                switch (order) {
                case ORDER_UP:
                    RS_commandCrossSayOrder(cross, ORDER_KIND_EWOKS, COMMAND_DIRECTION_UP);
                    break;
                case ORDER_LEFT:
                    RS_commandCrossSayOrder(cross, ORDER_KIND_EWOKS, COMMAND_DIRECTION_LEFT);
                    break;
                case ORDER_RIGHT:
                    RS_commandCrossSayOrder(cross, ORDER_KIND_EWOKS, COMMAND_DIRECTION_RIGHT);
                    break;
                case ORDER_DOWN:
                    cross->menu_to_confirm = COMMAND_MENU_EWOKS;
                    order = ORDER_NONE;
                    break;
                }
                RS_commandCrossClearGroundGroups(cross);
                cross->chosen_direction = direction;
                cross->order = order;
                cross->order_kind = ORDER_KIND_EWOKS;
                if (order != ORDER_NONE)
                    RS_commandCrossRunOrderScript(cross);
                break;
            case COMMAND_MENU_REPAIR:
                if (craft) {
                    RS_eventPlay("frontend_yes");
                    craft->RS_setHealth(craft->RS_getHealth() / craft->RS_getHealthPart());
                    craft->RS_setCanRepair(0);
                }
                cross->chosen_direction = direction;
                cross->order = ORDER_NONE;
                cross->order_kind = ORDER_KIND_NONE;
                break;
            case COMMAND_MENU_OPEN:
                if (order == ORDER_UP) {
                    RS_eventPlay("frontend_yes");
                    RS_commandCrossSayOrder(cross, ORDER_KIND_EWOKS, COMMAND_DIRECTION_UP);
                }
                RS_commandCrossClearGroundGroups(cross);
                cross->chosen_direction = direction;
                cross->order = order;
                cross->order_kind = ORDER_KIND_EWOKS;
                if (order != ORDER_NONE)
                    RS_commandCrossRunOrderScript(cross);
                break;
            case COMMAND_MENU_CONFIRM:
                if (order == ORDER_UP) {
                    order = ORDER_NONE;
                    if (cross->menu_to_confirm == COMMAND_MENU_WINGMEN) {
                        order = ORDER_DOWN;
                        RS_wingmenFlee(&ai_shared, cross->player);
                        RS_commandCrossSayOrder(cross, ORDER_KIND_WINGMEN, COMMAND_DIRECTION_DOWN);
                        cross->is_blocked = 1;
                    } else if (cross->menu_to_confirm == COMMAND_MENU_GROUND || cross->menu_to_confirm == COMMAND_MENU_EWOKS) {
                        RS_commandCrossOrderGround(cross, COMMAND_DIRECTION_DOWN);
                        order = ORDER_DOWN;
                    }
                } else {
                    order = ORDER_NONE;
                }
                cross->chosen_direction = direction;
                cross->order = order;
                cross->menu_to_confirm = COMMAND_MENU_NONE;
                RS_commandCrossRunOrderScript(cross);
                break;
            }
        }

        if (is_chosen) {
            RS_commandCrossSetCanChoose(cross, 0);
            if (cross->step != COMMAND_CROSS_APPEARS && cross->step != COMMAND_CROSS_DISAPPEARS)
                cross->step_time = 1.0f;
            cross->step = COMMAND_CROSS_ORDER_GIVEN;
        }
    }

    RS_hudGlowUpdate(&cross->glow, seconds);
}

// Opens a menu of a command cross, unless one that is more important is open, or closes the open one with COMMAND_MENU_NONE. The
// one that was open before a menu for repairs or for locks comes back when that is closed.
void RS_commandCrossOpenMenu(CommandCross *cross, int menu)
{
    if (menu == COMMAND_MENU_NONE && cross->step != COMMAND_CROSS_CLOSED) {
        if (cross->step == COMMAND_CROSS_DISAPPEARS)
            return;
        cross->menus[cross->menu].is_open = 0;
        switch (cross->menu) {
        case COMMAND_MENU_REPAIR:
            if (!cross->menus[COMMAND_MENU_GROUND].is_open) {
                if (!cross->menus[COMMAND_MENU_EWOKS].is_open) {
                    if (cross->menus[COMMAND_MENU_LOCKS].is_open)
                        menu = COMMAND_MENU_LOCKS;
                } else {
                    menu = COMMAND_MENU_EWOKS;
                }
            } else {
                menu = COMMAND_MENU_GROUND;
            }
            cross->menus[COMMAND_MENU_REPAIR].is_open = 0;
            break;
        case COMMAND_MENU_LOCKS:
            if (!cross->menus[COMMAND_MENU_GROUND].is_open) {
                if (cross->menus[COMMAND_MENU_EWOKS].is_open)
                    menu = COMMAND_MENU_EWOKS;
            } else {
                menu = COMMAND_MENU_GROUND;
            }
            cross->menus[COMMAND_MENU_LOCKS].is_open = 0;
            break;
        default:
            menu = COMMAND_MENU_NONE;
            break;
        }
        if (menu == COMMAND_MENU_NONE) {
            cross->step = COMMAND_CROSS_DISAPPEARS;
            cross->step_time = 1.0f;
            cross->next_menu = menu;
            cross->RS_setCanChoose(0);
            return;
        }
    }

    switch (menu) {
    case COMMAND_MENU_WINGMEN:
    case COMMAND_MENU_WINGMEN_STAY:
    case COMMAND_MENU_TRAINING:
        if (cross->menus[COMMAND_MENU_WINGMEN].is_open || cross->menus[COMMAND_MENU_REPAIR].is_open
            || cross->menus[COMMAND_MENU_LOCKS].is_open || cross->menus[COMMAND_MENU_GROUND].is_open
            || cross->menus[COMMAND_MENU_EWOKS].is_open || cross->menus[COMMAND_MENU_CONFIRM].is_open)
            return;
        break;
    case COMMAND_MENU_VERSUS:
        if (cross->menus[COMMAND_MENU_VERSUS].is_open || cross->menus[COMMAND_MENU_REPAIR].is_open
            || cross->menus[COMMAND_MENU_LOCKS].is_open || cross->menus[COMMAND_MENU_GROUND].is_open
            || cross->menus[COMMAND_MENU_EWOKS].is_open || cross->menus[COMMAND_MENU_CONFIRM].is_open)
            return;
        if (!cross->weapon_count)
            cross->menus[COMMAND_MENU_VERSUS].used &= ~COMMAND_USED_BOTTOM;
        else
            cross->menus[COMMAND_MENU_VERSUS].used |= COMMAND_USED_BOTTOM;
        break;
    case COMMAND_MENU_GROUND:
    case COMMAND_MENU_OPEN:
        if (cross->menus[COMMAND_MENU_REPAIR].is_open || cross->menus[COMMAND_MENU_GROUND].is_open
            || cross->menus[COMMAND_MENU_CONFIRM].is_open)
            return;
        break;
    case COMMAND_MENU_EWOKS:
        if (cross->menus[COMMAND_MENU_REPAIR].is_open || cross->menus[COMMAND_MENU_EWOKS].is_open
            || cross->menus[COMMAND_MENU_CONFIRM].is_open)
            return;
        break;
    case COMMAND_MENU_REPAIR:
    case COMMAND_MENU_LOCKS:
        if (cross->menus[COMMAND_MENU_REPAIR].is_open || cross->menus[COMMAND_MENU_GROUND].is_open
            || cross->menus[COMMAND_MENU_EWOKS].is_open || cross->menus[COMMAND_MENU_CONFIRM].is_open)
            return;
        break;
    case COMMAND_MENU_CONFIRM:
        break;
    default:
        return;
    }

    cross->menus[menu].is_open = 1;
    if (cross->step == COMMAND_CROSS_CLOSED) {
        cross->step = COMMAND_CROSS_APPEARS;
        cross->order = ORDER_NOT_GIVEN;
        cross->next_menu = COMMAND_MENU_NONE;
        cross->step_time = 0.0f;
        cross->opacity = 0.0f;
        cross->menu = menu;
    } else {
        cross->step = COMMAND_CROSS_CHANGES_MENU;
        cross->step_time = 0.0f;
        cross->opacity = 1.0f;
        cross->next_menu = menu;
        if (menu != COMMAND_MENU_CONFIRM)
            cross->menu_to_confirm = COMMAND_MENU_NONE;
    }

    const char *speech = 0;

    if (menu == COMMAND_MENU_WINGMEN) {
        if ((!cross->is_opened_by_player && !was_wingmen_menu_open) || no_player_opened_command_cross)
            speech = cross->speeches[ORDER_KIND_WINGMEN][SPEECH_MENU_OPENS];
        if (!was_wingmen_menu_open) {
            was_wingmen_menu_open = cross->unk_11;
            cross->unk_11++;
        }
    } else if (menu == COMMAND_MENU_GROUND || menu == COMMAND_MENU_EWOKS) {
        speech = cross->speeches[ORDER_KIND_EWOKS][SPEECH_MENU_OPENS];
    }

    if (speech) {
        if ((menu == COMMAND_MENU_GROUND || menu == COMMAND_MENU_EWOKS) && RS_speechIsSpeakerPlaying(SPEECH_COMMANDS)) {
            RS_speechQueueRemoveSpeaker(SPEECH_COMMANDS);
            RS_speechStopSpeaker(SPEECH_COMMANDS);
            RS_speechQueueAdd(speech, SND_PAN_CENTER, SPEECH_COMMANDS, 255, 0.0f);
        } else if (!RS_speechIsSpeakerPlaying(0) && !RS_speechIsSpeakerPlaying(SPEECH_COMMANDS) && !RS_speechQueueHasSpeaker(0) && !RS_speechQueueHasSpeaker(SPEECH_COMMANDS)) {
            RS_speechQueueAdd(speech, SND_PAN_CENTER, SPEECH_COMMANDS, 255, 0.0f);
        }
    }
    cross->RS_setCanChoose(0);
}

// Sets the orders of all menus of a command cross to what they are at first.
// The objects that can be attacked and those on the ground that get orders are forgotten.
void RS_commandCrossReset(CommandCross *cross)
{
    cross->targets[0].count = 0;
    cross->targets[1].count = 0;
    cross->targets[2].count = 0;
    cross->targets[3].count = 0;
    cross->ground_groups[0] = 0xffff;
    cross->menus[COMMAND_MENU_WINGMEN].commands[0] = COMMAND_FORM;
    cross->menus[COMMAND_MENU_WINGMEN].commands[1] = COMMAND_NONE;
    cross->menus[COMMAND_MENU_WINGMEN].commands[2] = COMMAND_FLEE;
    cross->menus[COMMAND_MENU_WINGMEN].commands[3] = COMMAND_NONE;
    cross->menus[COMMAND_MENU_WINGMEN].is_filled = 0;
    cross->menus[COMMAND_MENU_WINGMEN].is_open = 0;
    cross->menus[COMMAND_MENU_WINGMEN].used = COMMAND_USED_TOP | COMMAND_USED_BOTTOM;

    cross->menus[COMMAND_MENU_WINGMEN_STAY].commands[0] = COMMAND_FORM;
    cross->menus[COMMAND_MENU_WINGMEN_STAY].commands[1] = COMMAND_NONE;
    cross->menus[COMMAND_MENU_WINGMEN_STAY].commands[2] = COMMAND_STAY;
    cross->menus[COMMAND_MENU_WINGMEN_STAY].commands[3] = COMMAND_NONE;
    cross->menus[COMMAND_MENU_WINGMEN_STAY].is_filled = 0;
    cross->menus[COMMAND_MENU_WINGMEN_STAY].is_open = 0;
    cross->menus[COMMAND_MENU_WINGMEN_STAY].used = COMMAND_USED_TOP | COMMAND_USED_BOTTOM;

    cross->menus[COMMAND_MENU_GROUND].commands[0] = COMMAND_DEFEND;
    cross->menus[COMMAND_MENU_GROUND].commands[1] = COMMAND_NONE;
    cross->menus[COMMAND_MENU_GROUND].commands[2] = COMMAND_RETREAT;
    cross->menus[COMMAND_MENU_GROUND].commands[3] = COMMAND_NONE;
    cross->menus[COMMAND_MENU_GROUND].is_filled = 0;
    cross->menus[COMMAND_MENU_GROUND].is_open = 0;
    cross->menus[COMMAND_MENU_GROUND].used = COMMAND_USED_TOP | COMMAND_USED_BOTTOM;

    cross->menus[COMMAND_MENU_EWOKS].commands[0] = COMMAND_CATAPULT;
    cross->menus[COMMAND_MENU_EWOKS].commands[1] = COMMAND_LOG_SWING;
    cross->menus[COMMAND_MENU_EWOKS].commands[2] = COMMAND_RETREAT;
    cross->menus[COMMAND_MENU_EWOKS].commands[3] = COMMAND_LOG_ROLL;
    cross->menus[COMMAND_MENU_EWOKS].is_filled = 0;
    cross->menus[COMMAND_MENU_EWOKS].is_open = 0;
    cross->menus[COMMAND_MENU_EWOKS].used = COMMAND_USED_ANY;

    cross->menus[COMMAND_MENU_VERSUS].commands[0] = COMMAND_FORM;
    cross->menus[COMMAND_MENU_VERSUS].commands[1] = COMMAND_PLAYER;
    cross->menus[COMMAND_MENU_VERSUS].commands[2] = COMMAND_WEAPON;
    cross->menus[COMMAND_MENU_VERSUS].commands[3] = COMMAND_ATTACK;
    cross->menus[COMMAND_MENU_VERSUS].is_filled = 1;
    cross->menus[COMMAND_MENU_VERSUS].is_open = 0;
    cross->menus[COMMAND_MENU_VERSUS].used = COMMAND_USED_ANY;

    cross->menus[COMMAND_MENU_TRAINING].commands[0] = COMMAND_FORM;
    cross->menus[COMMAND_MENU_TRAINING].commands[1] = COMMAND_ATTACK;
    cross->menus[COMMAND_MENU_TRAINING].commands[2] = COMMAND_FLEE;
    cross->menus[COMMAND_MENU_TRAINING].commands[3] = COMMAND_ATTACK;
    cross->menus[COMMAND_MENU_TRAINING].is_filled = 1;
    cross->menus[COMMAND_MENU_TRAINING].is_open = 0;
    cross->menus[COMMAND_MENU_TRAINING].used = COMMAND_USED_ANY;

    cross->menus[COMMAND_MENU_REPAIR].commands[0] = COMMAND_REPAIR;
    cross->menus[COMMAND_MENU_REPAIR].commands[1] = COMMAND_REPAIR;
    cross->menus[COMMAND_MENU_REPAIR].commands[2] = COMMAND_REPAIR;
    cross->menus[COMMAND_MENU_REPAIR].commands[3] = COMMAND_REPAIR;
    cross->menus[COMMAND_MENU_REPAIR].is_filled = 1;
    cross->menus[COMMAND_MENU_REPAIR].is_open = 0;
    cross->menus[COMMAND_MENU_REPAIR].used = COMMAND_USED_ANY;

    cross->menus[COMMAND_MENU_OPEN].commands[0] = COMMAND_OPEN;
    cross->menus[COMMAND_MENU_OPEN].commands[1] = COMMAND_NONE;
    cross->menus[COMMAND_MENU_OPEN].commands[2] = COMMAND_NONE;
    cross->menus[COMMAND_MENU_OPEN].commands[3] = COMMAND_NONE;
    cross->menus[COMMAND_MENU_OPEN].is_filled = 1;
    cross->menus[COMMAND_MENU_OPEN].is_open = 0;
    cross->menus[COMMAND_MENU_OPEN].used = COMMAND_USED_TOP;

    cross->menus[COMMAND_MENU_LOCKS].commands[0] = COMMAND_FORM;
    cross->menus[COMMAND_MENU_LOCKS].commands[1] = COMMAND_ATTACK;
    cross->menus[COMMAND_MENU_LOCKS].commands[2] = COMMAND_FLEE;
    cross->menus[COMMAND_MENU_LOCKS].commands[3] = COMMAND_ATTACK;
    cross->menus[COMMAND_MENU_LOCKS].is_filled = 1;
    cross->menus[COMMAND_MENU_LOCKS].is_open = 0;
    cross->menus[COMMAND_MENU_LOCKS].used = COMMAND_USED_ANY;

    cross->menus[COMMAND_MENU_CONFIRM].commands[0] = COMMAND_CONFIRM;
    cross->menus[COMMAND_MENU_CONFIRM].commands[1] = COMMAND_NONE;
    cross->menus[COMMAND_MENU_CONFIRM].commands[2] = COMMAND_CANCEL;
    cross->menus[COMMAND_MENU_CONFIRM].commands[3] = COMMAND_NONE;
    cross->menus[COMMAND_MENU_CONFIRM].is_filled = 1;
    cross->menus[COMMAND_MENU_CONFIRM].is_open = 0;
    cross->menus[COMMAND_MENU_CONFIRM].used = COMMAND_USED_TOP | COMMAND_USED_BOTTOM;
}

// Fills the first menu of a player's orders for the wingmen: goes through two lists of object classes that can be attacked, and
// adds an order for each class that the level has.
void RS_commandCrossFindTargets(CommandCross *cross)
{
    int i;

    for (i = 0; command_first_target_classes[i] != 0xffff; i++) {
        unsigned int handle = RS_l3dFindByClass(command_first_target_classes[i], 0);

        if (RS_getHandleKind(handle) == HANDLE_LEVEL_DATA)
            RS_commandCrossAddTarget(cross, 1, handle, 0, 1);
    }

    for (i = 0; command_second_target_classes[i] != 0xffff; i++) {
        unsigned int handle = RS_l3dFindByClass(command_second_target_classes[i], 0);

        if (RS_getHandleKind(handle) == HANDLE_LEVEL_DATA)
            RS_commandCrossAddTarget(cross, 1, handle, 1, 1);
    }

    cross->menus[COMMAND_MENU_WINGMEN].is_filled = 1;
}

// Adds an object of the level data to those that can be attacked with one of the orders of a command cross. The picture of the
// order shows what kind of object it is.
void RS_commandCrossAddTarget(CommandCross *cross, int is_wingmen, unsigned int handle, int is_second_list, int is_whole_class)
{
    L3Dobject *l3d_obj = RS_l3dObjectFromHandle(handle);
    if (!l3d_obj)
        return;

    CommandTargets *targets;
    int menu;

    if (is_wingmen) {
        targets = &cross->targets[is_second_list ? 0 : 1];
        menu = cross->is_on_foot != 0 ? COMMAND_MENU_WINGMEN_STAY : COMMAND_MENU_WINGMEN;
    } else {
        targets = &cross->targets[!is_second_list ? 3 : 2];
        menu = COMMAND_MENU_GROUND;
    }

    int direction = is_second_list ? COMMAND_DIRECTION_LEFT : COMMAND_DIRECTION_RIGHT;

    cross->menus[menu].used |= is_second_list ? COMMAND_USED_LEFT : COMMAND_USED_RIGHT;
    if (cross->menus[menu].commands[direction] == COMMAND_NONE || cross->menus[menu].commands[direction] == COMMAND_ATTACK) {
        int command;

        switch (l3d_obj->object_class) {
        case L3D_CLASS_ATST:
            command = COMMAND_ATST;
            break;
        case L3D_CLASS_ATPT:
            command = COMMAND_ATPT;
            break;
        case L3D_CLASS_TIE_FIGHTER:
        case L3D_CLASS_TIE_INTERCEPTOR:
        case L3D_CLASS_TIE_BOMBER:
        case L3D_CLASS_TIE_VADER:
            command = COMMAND_TIES;
            break;
        case L3D_CLASS_GUN_56:
        case L3D_CLASS_GUN_57:
        case L3D_CLASS_STAR_DESTROYER_GUN_58:
        case L3D_CLASS_STAR_DESTROYER_GUN_59:
        case L3D_CLASS_DEATH_STAR_GUN:
        case L3D_CLASS_DEATH_STAR_2_TURRET:
        case L3D_CLASS_TURBO_LASER:
        case L3D_CLASS_GUN_77:
        case L3D_CLASS_MAW_GUN_SPHERE:
        case L3D_CLASS_MAW_GUN_TOWER:
        case L3D_CLASS_GUN_298:
            command = COMMAND_GUNS;
            break;
        case L3D_CLASS_APC:
            command = COMMAND_APC;
            break;
        case L3D_CLASS_SUBMARINE:
            command = COMMAND_SUBS;
            break;
        default:
            command = COMMAND_ATTACK;
            break;
        }
        cross->menus[menu].commands[direction] = command;
    }
    if (targets->count < COMMAND_TARGET_COUNT) {
        targets->handles[targets->count] = handle;
        targets->is_whole_class[targets->count] = is_whole_class;
        targets->count++;
    }
    cross->menus[menu].is_filled = 1;
}

// Gives an order to all groups on the ground. With the directions to the right and to the left they attack the objects of one of the two
// lists. With the other two only RS_commandCrossSayOrder does something.
void RS_commandCrossOrderGround(CommandCross *cross, int direction)
{
    int handles[20];

    if (direction == COMMAND_DIRECTION_LEFT)
        RS_commandCrossMarkTargets(cross, 0, 1, -1, -1);
    else if (direction == COMMAND_DIRECTION_RIGHT)
        RS_commandCrossMarkTargets(cross, 0, 0, -1, -1);
    for (int i = 0; cross->ground_groups[i] != 0xffff; i++) {
        for (int j = RS_l3dAddObjectHandles(handles, 20, cross->ground_groups[i], 0) - 1; j >= 0; j--) {
            WObject *object = RS_handleResolve(handles[j]);

            if (object) {
                switch (direction) {
                case COMMAND_DIRECTION_UP: {
                    OBJflock *flock = dynamic_cast<OBJflock *>(object);
                    break;
                }
                case COMMAND_DIRECTION_DOWN: {
                    OBJflock *flock = dynamic_cast<OBJflock *>(object);
                    break;
                }
                case COMMAND_DIRECTION_RIGHT:
                case COMMAND_DIRECTION_LEFT: {
                    AI *ai = dynamic_cast<AI *>(object);

                    if (ai)
                        ai->RS_setTargetType(0, GRP_TROOP_TARGETS);
                    break;
                }
                }
            }
        }
    }
    RS_commandCrossSayOrder(cross, 1, direction);
}

// Chooses what the player's wingmen or those on the ground attack: gives the objects the type that they look for, and takes it away
// from all others. Returns whether there is anything.
int RS_commandCrossMarkTargets(CommandCross *cross, int is_wingmen, int is_second_list, int object_type, int player)
{
    int type;
    CommandTargets *targets;
    ObjectIterator iterator;
    int count = 0;
    WObject *object;

    if (is_wingmen) {
        type = cross->player == 0 ? GRP_WINGMAN_PLAYER_1_TARGETS : GRP_WINGMAN_PLAYER_2_TARGETS;
        targets = &cross->targets[is_second_list ? 0 : 1];
    } else {
        type = GRP_TROOP_TARGETS;
        targets = &cross->targets[!is_second_list ? 3 : 2];
    }
    for (int handle = RS_objectIterFirst(type, &iterator); handle != NO_HANDLE; handle = RS_objectIterFirst(type, &iterator)) {
        object = RS_handleResolve(handle);

        if (object)
            RS_objectRemoveType(object, type);
    }
    if (object_type != -1) {
        for (int handle = RS_objectIterFirst(object_type, &iterator); handle != NO_HANDLE; handle = RS_objectIterNext(&iterator)) {
            object = RS_handleResolve(handle);

            if (object && !RS_objectHasType(object, type)) {
                RS_objectAddType(object, type);
                count++;
            }
        }
    } else if (player >= 0) {
        PLAYER *other = player_manager->RS_getPlayer(cross->player == 0);

        if (!other)
            return 0;
        RS_objectAddType(other->RS_getObject(), type);
        return 1;
    } else {
        count = 0;
        for (int i = 0; i < targets->count; i++) {
            L3Dobject *l3d_obj = RS_l3dObjectFromHandle(targets->handles[i]);
            RecordObjectIterator record_iterator;

            if (!l3d_obj)
                continue;
            if (targets->is_whole_class[i]) {
                int object_class = l3d_obj->object_class;

                for (unsigned int l3d_handle = RS_l3dFindByClass(object_class, 0); (l3d_obj = RS_l3dObjectFromHandle(l3d_handle)) != 0;
                     l3d_handle = RS_l3dFindByClass(object_class, l3d_handle)) {
                    for (int handle = RS_recordObjectIterFirst(l3d_obj, &record_iterator); handle != NO_HANDLE;
                         handle = RS_recordObjectIterNext(&record_iterator)) {
                        object = RS_handleResolve(handle);

                        if (object && !RS_objectHasType(object, type)) {
                            RS_objectAddType(object, type);
                            count++;
                        }
                    }
                }
            } else {
                for (int handle = RS_recordObjectIterFirst(l3d_obj, &record_iterator); handle != NO_HANDLE;
                     handle = RS_recordObjectIterNext(&record_iterator)) {
                    object = RS_handleResolve(handle);

                    if (object) {
                        RS_objectAddType(object, type);
                        count++;
                    }
                }
            }
        }
    }
    return count > 0 ? 1 : 0;
}

// The player's wingmen attack what the targeting computer has locks on: gives these objects the type that the wingmen look for, and
// takes it away from all others. Returns whether there is anything.
int RS_commandCrossMarkLockedTargets(CommandCross *cross)
{
    int type = cross->player == 0 ? GRP_WINGMAN_PLAYER_1_TARGETS : GRP_WINGMAN_PLAYER_2_TARGETS;
    ObjectIterator iterator;
    int count;
    WObject *object;

    for (int handle = RS_objectIterFirst(type, &iterator); handle != NO_HANDLE; handle = RS_objectIterNext(&iterator)) {
        object = RS_handleResolve(handle);

        if (object)
            RS_objectRemoveType(object, type);
    }

    const WeaponTarget *targets = RS_targetCompGetLockTargets(&target_computer_switch, cross->player, &count);

    if (!count)
        return 0;
    for (unsigned int i = 0; i < count; i++) {
        object = RS_handleResolve(targets[i].object_handle);

        if (object && !RS_objectHasType(object, type))
            RS_objectAddType(object, type);
    }
    return 1;
}

// Says the two sentences of an order that a player has given with a command cross: first the one of who gives it, then the answer. A speech that
// starts with < is none, like <Nothing> at first.
void RS_commandCrossSayOrder(CommandCross *cross, int kind, int direction)
{
    const char *order;
    const char *answer;

    switch (direction) {
    case COMMAND_DIRECTION_UP:
        order = cross->speeches[kind][SPEECH_ORDER_UP];
        answer = cross->speeches[kind][SPEECH_ANSWER_UP];
        break;
    case COMMAND_DIRECTION_RIGHT:
        order = cross->speeches[kind][SPEECH_ORDER_UP + COMMAND_DIRECTION_RIGHT];
        answer = cross->speeches[kind][SPEECH_ANSWER_UP + COMMAND_DIRECTION_RIGHT];
        break;
    case COMMAND_DIRECTION_DOWN:
        order = cross->speeches[kind][SPEECH_ORDER_UP + COMMAND_DIRECTION_DOWN];
        answer = cross->speeches[kind][SPEECH_ANSWER_UP + COMMAND_DIRECTION_DOWN];
        break;
    case COMMAND_DIRECTION_LEFT:
        order = cross->speeches[kind][SPEECH_ORDER_UP + COMMAND_DIRECTION_LEFT];
        answer = cross->speeches[kind][SPEECH_ANSWER_UP + COMMAND_DIRECTION_LEFT];
        break;
    default:
        answer = 0;
        order = 0;
        break;
    }
    if (order && RS_gsysStrlen(order) > 0 && order[0] != '<')
        RS_speechQueueAdd(order, SND_PAN_CENTER, SPEECH_COMMANDS, 255, 0.0f);
    if (answer && RS_gsysStrlen(answer) > 0 && answer[0] != '<')
        RS_speechQueueAdd(answer, SND_PAN_CENTER, SPEECH_COMMANDS, 255, 0.0f);
}

// The player's wingmen fire their second weapon, at what the targeting computer has locks on or else at what the player aims at.
void RS_commandCrossFireWingmenWeapons(CommandCross *cross)
{
    int count;
    int handles[4];
    const WeaponTarget *targets = RS_targetCompGetLockTargets(&target_computer_switch, cross->player, &count);

    if (!count)
        targets = RS_targetCompGetTarget(&target_computer_switch, cross->player);

    int wingman_count = RS_wingmenGetHandles(&ai_shared, 4, handles);

    for (int i = 0; i < wingman_count; i++) {
        if (RS_wingmanGetPlayer(&ai_shared, handles[i]) == cross->player) {
            R3Object *object = RS_handleToObject(handles[i]);

            if (!object)
                continue;

            WPNbasic *weapons = dynamic_cast<WPNbasic *>(object);

            if (weapons) {
                WPNCtrlBase *weapon = RS_ownerGetWeapon(weapons, 1); // the second one

                if (weapon) {
                    if (weapon->RS_getKind() == 3 && targets) { // rockets: they only follow a target that is locked
                        WPNCtrlRocket *rocket = (WPNCtrlRocket *)weapon;

                        if (count) {
                            if (rocket->homing.turn_speed > 0.0f)
                                rocket->is_unguided = 0;
                        } else {
                            rocket->is_unguided = 1;
                        }
                        weapon->RS_aimAt(targets, targets ? 1 : 0);
                    }
                    weapon->RS_fire();
                }
            }
        }
    }

    if (cross->weapon_count) {
        cross->weapon_count--;
        if (!cross->weapon_count)
            cross->menus[COMMAND_MENU_VERSUS].used &= ~COMMAND_USED_BOTTOM;
    }
}

// Goes to a step of the command cross. With COMMAND_CROSS_OPEN the cross is fully visible, the player can choose, and
// step_time starts at 10 seconds.
inline void RS_setStep(CommandCross *cross, int step)
{
    cross->step = step;
    if (step == COMMAND_CROSS_OPEN) {
        cross->step_time = 10.0f;
        cross->opacity = 1.0f;
        cross->RS_setCanChoose(1);
    }
}

// Lets a player give orders with a Game Boy Advance: shows the orders that can be given now on it, and gives the one that is
// chosen there.
void RS_commandCrossUpdateGba(CommandCross *cross, float seconds)
{
    bool is_changed = false;

    if (RS_gbaPlayerIsConnected(&gba_links, cross->player)) {
        if (!cross->is_linked)
            cross->is_linked = true;
    } else if (cross->is_linked) {
        cross->is_linked = false;
        cross->link_used = 0;
        cross->link_is_shown = false;
        cross->link_menu = COMMAND_MENU_NONE;
        RS_gbaPlayerHidePictures(&gba_links, cross->player);
    }

    if (cross->is_linked) {
        if (cross->menu != COMMAND_MENU_NONE) {
            if (cross->menu != cross->link_menu) {
                cross->link_menu = cross->menu;
                is_changed = true;
            }
        } else if (cross->wingman_count > 0 && !cross->is_blocked
                   && game_hud.RS_getOpacity(cross->player) > 0.0f && !RS_pauseIsOpenOrOpening()) {
            int menu;

            if (cross->is_on_foot)
                menu = COMMAND_MENU_WINGMEN_STAY;
            else if (has_versus_orders)
                menu = COMMAND_MENU_VERSUS;
            else
                menu = has_training_orders ? COMMAND_MENU_TRAINING : COMMAND_MENU_WINGMEN;

            if (cross->link_menu != menu) {
                cross->link_menu = menu;
                is_changed = true;
            }
        } else if (cross->link_menu != COMMAND_MENU_NONE) {
            cross->link_menu = COMMAND_MENU_NONE;
            cross->link_is_shown = false;
            RS_gbaPlayerHidePictures(&gba_links, cross->player);
        }

        if (!is_changed && cross->link_menu != COMMAND_MENU_NONE) {
            unsigned int pressed;
            int direction = COMMAND_DIRECTION_NONE;

            if (RS_gbaPlayerGetPressed(&gba_links, cross->player, &pressed)) {
                switch (pressed) { // numbered like the pictures of RS_gbaPlayerSetPictures
                case 0:
                    direction = COMMAND_DIRECTION_UP;
                    break;
                case 1:
                    direction = COMMAND_DIRECTION_LEFT;
                    break;
                case 2:
                    direction = COMMAND_DIRECTION_RIGHT;
                    break;
                case 3:
                    direction = COMMAND_DIRECTION_DOWN;
                    break;
                }
            }

            cross->link_delay = RS_max(cross->link_delay - seconds, 0.0f);
            if (direction != cross->link_direction && cross->link_delay <= 0.0f) {
                cross->link_direction = direction;
                if (direction != COMMAND_DIRECTION_NONE) {
                    cross->menu = cross->link_menu;
                    cross->direction = direction;
                    cross->link_delay = 1.0f;
                    RS_setStep(cross, COMMAND_CROSS_OPEN);
                    cross->is_from_link = true;
                } else {
                    cross->link_delay = 0.05f;
                }
            }
        }

        if (cross->link_menu != COMMAND_MENU_NONE && cross->menus[cross->link_menu].used != cross->link_used)
            is_changed = true;
    }

    if (is_changed) {
        cross->link_used = cross->menus[cross->link_menu].used;

        int picture_0 = cross->link_used & COMMAND_USED_TOP ? cross->menus[cross->link_menu].commands[COMMAND_DIRECTION_UP] : COMMAND_NONE;
        int picture_2 = cross->link_used & COMMAND_USED_RIGHT ? cross->menus[cross->link_menu].commands[COMMAND_DIRECTION_RIGHT] : COMMAND_NONE;
        int picture_3 = cross->link_used & COMMAND_USED_BOTTOM ? cross->menus[cross->link_menu].commands[COMMAND_DIRECTION_DOWN] : COMMAND_NONE;
        int picture_1 = cross->link_used & COMMAND_USED_LEFT ? cross->menus[cross->link_menu].commands[COMMAND_DIRECTION_LEFT] : COMMAND_NONE;

        RS_gbaPlayerSetPictures(&gba_links, cross->player, picture_0, picture_1, picture_2, picture_3);
        if (!cross->link_is_shown) {
            cross->link_is_shown = true;
            RS_gbaPlayerShowPictures(&gba_links, cross->player);
        }
    }
}

// Makes a command cross for each player and loads the pictures.
void RS_commandCrossesInit(CommandCrosses *crosses)
{
    for (unsigned int i = 0; i < game_hud.player_count; i++) {
        player_command_crosses[i] = new CommandCross;
        RS_commandCrossInit(player_command_crosses[i], i);
    }
    for (unsigned int i = 0; i < COMMAND_IMAGE_COUNT; i++)
        command_cross_images[i].RS_init(command_cross_image_names[i], 1);
    RS_imageSetAlphaTexture(&command_cross_images[COMMAND_IMAGE_CROSS], "sComCrossA");
    crosses->is_on = 1;
}

// Removes the command crosses of all players and their pictures.
void RS_commandCrossesFree(CommandCrosses *crosses)
{
    for (unsigned int i = 0; i < game_hud.player_count; i++) {
        RS_commandCrossRelease(player_command_crosses[i]);
        delete player_command_crosses[i];
    }
    for (unsigned int i = 0; i < COMMAND_IMAGE_COUNT; i++)
        RS_imageFree(&command_cross_images[i]);
    crosses->is_on = 0;
}

// Updates the command crosses of all players.
void RS_commandCrossesUpdate(CommandCrosses *crosses, float seconds)
{
    if (!crosses->is_on)
        return;
    for (int i = 0; i < game_hud.player_count; i++)
        RS_commandCrossUpdate(player_command_crosses[i], seconds);
}

// Draws the command crosses of all players whose part of the HUD can be seen.
void RS_commandCrossesDraw(CommandCrosses *crosses)
{
    if (!crosses->is_on)
        return;
    for (int i = 0; i < game_hud.player_count; i++) {
        float opacity = game_hud.RS_getOpacity(i);

        if (opacity > 0.0f && !game_hud.RS_isOnPanels(i))
            RS_commandCrossDraw(player_command_crosses[i], opacity);
    }
}

// Draws a player's command cross on its panel in the cockpit.
void RS_commandCrossesDrawOnPanel(CommandCrosses *crosses, int player, Matrix34 panel)
{
    int first = game_hud.RS_getFirstPlace();

    RS_shadingResetMaterial(shading_state);
    RS_hudSetPanel(panel, &command_cross_places[first + player], command_cross_panel_size, &command_cross_panel_scale, &command_cross_panel_offset);
    RS_commandCrossDraw(player_command_crosses[player], 1.0f);
    RS_hudSetPanel(0, 0, 1.0f, 0, 0);
}

// Lets a player give the order "weapon" three more times in a versus game.
void RS_commandCrossesRefillWeapon(CommandCrosses *crosses, int player)
{
    RS_commandCrossRefillWeapon(player_command_crosses[player]);
}

// Sets the orders of all menus of a player's command cross to what they are at first; -1: for all players.
void RS_commandCrossesReset(CommandCrosses *crosses, int player)
{
    if (!crosses->is_on)
        return;
    if (player < 0) {
        for (unsigned int i = 0; i < game_hud.player_count; i++)
            RS_commandCrossesReset(crosses, i);
    } else {
        RS_commandCrossReset(player_command_crosses[player]);
    }
}

// Adds objects that can be attacked to a player's command cross; -1: to those of all players. This one is for the orders to the
// wingmen; the copy RS_commandCrossesAddGroundTarget is for those on the ground.
void RS_commandCrossesAddWingmenTarget(CommandCrosses *crosses, unsigned int handle, int is_second_list, int is_whole_class, int player)
{
    if (!crosses->is_on)
        return;
    if (player < 0) {
        for (unsigned int i = 0; i < game_hud.player_count; i++)
            RS_commandCrossesAddWingmenTarget(crosses, handle, is_second_list, is_whole_class, i);
    } else {
        RS_commandCrossAddTarget(player_command_crosses[player], 1, handle, is_second_list, is_whole_class);
    }
}

// Adds objects that can be attacked to a player's command cross; -1: to those of all players.
void RS_commandCrossesAddGroundTarget(CommandCrosses *crosses, unsigned int handle, int is_second_list, int is_whole_class, int player)
{
    if (!crosses->is_on)
        return;
    if (player < 0) {
        for (unsigned int i = 0; i < game_hud.player_count; i++)
            RS_commandCrossesAddGroundTarget(crosses, handle, is_second_list, is_whole_class, i);
    } else {
        RS_commandCrossAddTarget(player_command_crosses[player], 0, handle, is_second_list, is_whole_class);
    }
}

// Allows one of the four orders of a player's command cross, or forbids it; -1: for all players.
void RS_commandCrossesAllowOrder(CommandCrosses *crosses, int number, int is_allowed, int player, int is_ground)
{
    if (!crosses->is_on)
        return;
    if (player < 0) {
        for (unsigned int i = 0; i < game_hud.player_count; i++)
            RS_commandCrossesAllowOrder(crosses, number, is_allowed, i, is_ground);
    } else if (player < game_hud.player_count) {
        RS_commandCrossAllowOrder(player_command_crosses[player], number, is_allowed, is_ground);
    }
}

// Adds a group on the ground to a player's command cross; -1: to those of all players.
void RS_commandCrossesAddGroundGroup(CommandCrosses *crosses, u32 handle, int player)
{
    if (!crosses->is_on)
        return;
    if (player < 0) {
        for (unsigned int i = 0; i < game_hud.player_count; i++)
            RS_commandCrossesAddGroundGroup(crosses, handle, i);
    } else {
        RS_commandCrossAddGroundGroup(player_command_crosses[player], handle);
    }
}

// Opens the menu of a player's command cross with the orders for the wingmen, or the one for those who fight on the ground; -1: for all players.
void RS_commandCrossesOpenOrders(CommandCrosses *crosses, int is_ground, int player)
{
    if (!crosses->is_on)
        return;
    if (player < 0) {
        for (unsigned int i = 0; i < game_hud.player_count; i++)
            RS_commandCrossesOpenOrders(crosses, is_ground, i);
    } else {
        RS_commandCrossOpenOrders(player_command_crosses[player], is_ground);
    }
}

// Opens or closes the menu of a player's command cross in which R2 can be told to repair the craft.
void RS_commandCrossesOpenRepair(CommandCrosses *crosses, int is_open, int player)
{
    RS_commandCrossOpenRepair(player_command_crosses[player], is_open);
}

// Blocks a player's command cross, or allows it again; -1: those of all players. The level's scripts do it.
void RS_commandCrossesSetBlocked(CommandCrosses *crosses, int is_blocked, int player)
{
    if (!crosses->is_on)
        return;
    if (player < 0) {
        for (unsigned int i = 0; i < game_hud.player_count; i++)
            RS_commandCrossesSetBlocked(crosses, is_blocked, i);
    } else {
        player_command_crosses[player]->is_blocked = is_blocked;
    }
}

// Sets what a player's command cross says for one kind of orders: when a menu opens, for each order and as the answer to it; -1: for all players.
void RS_commandCrossesSetSpeeches(CommandCrosses *crosses, int kind, const char *const *speeches, int player)
{
    if (!crosses->is_on)
        return;
    if (player < 0) {
        for (unsigned int i = 0; i < game_hud.player_count; i++)
            RS_commandCrossesSetSpeeches(crosses, kind, speeches, i);
    } else {
        RS_commandCrossSetSpeeches(player_command_crosses[player], kind, speeches);
    }
}

// Returns in which kind of menu a player gave the last order; -1: the first player who gave one.
int RS_commandCrossesGetOrderKind(CommandCrosses *crosses, int player)
{
    if (!crosses->is_on)
        return ORDER_KIND_NONE;
    if (player < 0) {
        for (unsigned int i = 0; i < game_hud.player_count; i++) {
            if (player_command_crosses[i]->order_kind != ORDER_KIND_NONE)
                return player_command_crosses[i]->order_kind;
        }
        return ORDER_KIND_NONE;
    }
    return player_command_crosses[player]->order_kind;
}

// Returns the last order that a player gave with the command cross; -1: that of the first player who gave one.
int RS_commandCrossesGetOrder(CommandCrosses *crosses, int player)
{
    if (!crosses->is_on)
        return ORDER_NONE;
    if (player < 0) {
        for (unsigned int i = 0; i < game_hud.player_count; i++) {
            if (player_command_crosses[i]->order_kind != ORDER_KIND_NONE)
                return player_command_crosses[i]->order;
        }
        return ORDER_NONE;
    }
    return player_command_crosses[player]->order;
}

// Returns whether a player's command cross is open on the screen; -1: that of any player.
int RS_commandCrossIsOpen(CommandCrosses *crosses, int player)
{
    if (!crosses->is_on)
        return 0;
    if (player < 0) {
        for (player = 0; player < game_hud.player_count; player++) {
            if (RS_commandCrossIsOpen(crosses, player))
                return 1;
        }
        return 0;
    }
    return player_command_crosses[player]->step != COMMAND_CROSS_CLOSED && !player_command_crosses[player]->is_from_link;
}

// How often a player can still give the order "weapon".
int RS_commandCrossesGetWeaponCount(CommandCrosses *crosses, int player)
{
    if (!crosses->is_on)
        return 0;
    return player_command_crosses[player]->weapon_count;
}

// The usual orders in the command crosses again.
void RS_commandCrossesUseUsualOrders(CommandCrosses *crosses)
{
    has_ewok_orders = 0;
    has_versus_orders = 0;
    has_training_orders = 0;
}

// Turns on the orders for the Ewoks in the command crosses, on Endor.
void RS_commandCrossesUseEwokOrders(CommandCrosses *crosses)
{
    has_ewok_orders = 1;
}

// Turns on the orders for the versus levels in the command crosses.
void RS_commandCrossesUseVersusOrders(CommandCrosses *crosses)
{
    has_versus_orders = 1;
}

// Turns on the orders for the training level in the command crosses.
void RS_commandCrossesUseTrainingOrders(CommandCrosses *crosses)
{
    has_training_orders = 1;
}

// Shows nothing any more on the Game Boy Advance of a command cross's player.
void RS_commandCrossRelease(CommandCross *cross)
{
    RS_commandCrossClearGbaScreen(cross);
}

// Opens the menu of a command cross with the orders for the wingmen, or the one for those who fight on the ground.
void RS_commandCrossOpenOrders(CommandCross *cross, int is_ground)
{
    if (is_ground == 1) {
        int menu;

        if (cross->is_on_foot)
            menu = has_ewok_orders ? COMMAND_MENU_EWOKS : COMMAND_MENU_OPEN;
        else
            menu = has_ewok_orders ? COMMAND_MENU_EWOKS : COMMAND_MENU_GROUND;
        RS_commandCrossOpenMenu(cross, menu);
    } else {
        int menu;

        if (cross->is_on_foot)
            menu = COMMAND_MENU_WINGMEN_STAY;
        else if (has_versus_orders)
            menu = COMMAND_MENU_VERSUS;
        else if (has_training_orders)
            menu = COMMAND_MENU_TRAINING;
        else
            menu = COMMAND_MENU_WINGMEN;
        RS_commandCrossOpenMenu(cross, menu);
    }
}

// Allows one of the four orders of a command cross, or forbids it.
void RS_commandCrossAllowOrder(CommandCross *cross, unsigned int number, int is_allowed, int is_ground)
{
    int menu;

    if (is_ground)
        menu = has_ewok_orders ? COMMAND_MENU_EWOKS : COMMAND_MENU_GROUND;
    else
        menu = cross->is_on_foot ? COMMAND_MENU_WINGMEN_STAY : COMMAND_MENU_WINGMEN;

    if (number < COMMAND_COUNT) {
        if (is_allowed)
            cross->menus[menu].used |= 1 << number;
        else
            cross->menus[menu].used &= ~(1 << number);
    }
}

// Opens or closes the menu in which R2 can be told to repair the craft.
int RS_commandCrossOpenRepair(CommandCross *cross, int is_open)
{
    if (!is_open) {
        if (cross->menu == COMMAND_MENU_REPAIR || cross->next_menu == COMMAND_MENU_REPAIR)
            RS_commandCrossOpenMenu(cross, COMMAND_MENU_NONE);
    } else if (cross->menu != COMMAND_MENU_REPAIR && cross->next_menu != COMMAND_MENU_REPAIR) {
        RS_commandCrossOpenMenu(cross, COMMAND_MENU_REPAIR);
    }
    return 0;
}

// Opens the menu of a command cross for the locks of the targeting computer, or closes the open one.
void RS_commandCrossOpenLocks(CommandCross *cross, int is_open)
{
    RS_commandCrossOpenMenu(cross, is_open ? COMMAND_MENU_LOCKS : COMMAND_MENU_NONE);
}

// Lets the player choose orders with a command cross, or stops that.
void RS_commandCrossSetCanChoose(CommandCross *cross, int value)
{
    if (value) {
        if (!cross->can_choose)
            cross->can_choose = 1;
    } else if (cross->can_choose) {
        cross->can_choose = value;
    }
}

// Adds a group of objects to those that the orders for the ground are given to, if there is room.
void RS_commandCrossAddGroundGroup(CommandCross *cross, unsigned int handle)
{
    if (RS_getHandleKind(handle) != HANDLE_LEVEL_DATA)
        return;
    for (int i = 0; i < COMMAND_TARGET_COUNT; i++) {
        if (cross->ground_groups[i] == 0xffff) {
            cross->ground_groups[i] = handle;
            cross->ground_groups[i + 1] = 0xffff;
            return;
        }
    }
}

// Empties the list of those on the ground that get the orders of a command cross.
void RS_commandCrossClearGroundGroups(CommandCross *cross)
{
    cross->ground_groups[0] = 0xffff;
}

// Sets the names of the speeches that a command cross uses for one kind of orders.
void RS_commandCrossSetSpeeches(CommandCross *cross, int kind, const char *const *speeches)
{
    for (int i = 0; i < SPEECH_COUNT; i++)
        RS_gsysStrcpy(cross->speeches[kind][i], speeches[i]);
}

// Runs the script that the player's part of the level data has for when an order was given with the command cross.
void RS_commandCrossRunOrderScript(CommandCross *cross)
{
    L3Dplayer10 *start = (L3Dplayer10 *)player_manager->RS_getPlayer(cross->player)->RS_getOtherL3dObject();

    if (!start)
        return;
    if (start->object_class != L3D_CLASS_PLAYER_10)
        return;
    if (start->order_script)
        RS_scriptRun(start->RS_getAddress(start->order_script), 1, start, start);
}

// Lets the player of a command cross give the order "weapon" three more times in a versus game.
void RS_commandCrossRefillWeapon(CommandCross *cross)
{
    cross->weapon_count = 3;
    cross->menus[COMMAND_MENU_VERSUS].used |= COMMAND_USED_BOTTOM;
}

// Resets the part of a command cross for the player's Game Boy Advance: it shows nothing, and nothing was pressed.
void RS_commandCrossResetGba(CommandCross *cross)
{
    cross->link_menu = COMMAND_MENU_NONE;
    cross->link_used = 0;
    cross->link_is_shown = 0;
    cross->link_direction = COMMAND_DIRECTION_NONE;
    cross->link_delay = 0.0f;
    cross->is_linked = 0;
    cross->is_from_link = 0;
}

// Shows nothing any more on the Game Boy Advance of a command cross's player.
void RS_commandCrossClearGbaScreen(CommandCross *cross)
{
    RS_gbaPlayerHidePictures(&gba_links, cross->player);
}
