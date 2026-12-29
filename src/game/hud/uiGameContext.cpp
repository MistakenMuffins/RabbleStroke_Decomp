#include "audio/events.h"
#include "camera/camera.h"
#include "camera/player_camera.h"
#include "characters/character.h"
#include "hud/button_press.h"
#include "hud/hud.h"
#include "hud/pause.h"
#include "hud/target_computer.h"
#include "math_asm.h"
#include "objects/floaty_force_object.h"
#include "objects/object.h"
#include "objects/object_search.h"
#include "objects/object_table.h"
#include "objects/placed_bombs.h"
#include "player/player.h"
#include "player_craft/player_gun.h"
#include "player_craft/player_walker.h"
#include "shading/texture_priority.h"
#include "system/pad.h"

// Asks one kind of hint, if it wants to know about changes from a mode to another.
#define ASK(from, to, function) \
    if (HUD_IS_MODE(hud, hud->mode, from) && HUD_IS_MODE(hud, mode, to)) { \
        int answer = function(hud, hud->mode, mode); \
        if (answer == HUD_CHANGE_ALLOWED || answer == HUD_CHANGE_ALLOWED_LAST) \
            is_allowed = 1; \
        if (answer == HUD_CHANGE_ALLOWED_LAST || answer == HUD_CHANGE_ENDED) \
            break; \
    }

// Colors 1 to 53 of ion_palette are the ring around the symbol of the ion cannon.
enum { ION_RING_COLORS_END = 54 };

// Whether the hints of what a player can do are there: RS_hintsInit makes them.
UIContexts hints_switch;

// The numbers of the players in a race.
IMGextended race_number_image;

// Makes the hints of all players.
void RS_hintsInit(UIContexts *contexts)
{
    race_number_image.RS_init("sLfNumbers", 1);
    for (unsigned int i = 0; i < game_hud.player_count; i++) {
        player_hints[i] = new UICTX;
        RS_hintsInitPlayer(player_hints[i], i);
    }
    contexts->is_on = 1;
}

// Removes the hints of all players and their pictures.
void RS_hintsFree(UIContexts *contexts)
{
    RS_imageFree(&race_number_image);
    for (unsigned int i = 0; i < game_hud.player_count; i++) {
        RS_hintsFreePlayer(player_hints[i]);
        delete player_hints[i];
    }
    contexts->is_on = 0;
}

// Updates the hints of a player for one frame: fades the pictures in or out, and beeps twice while a new one flashes.
void RS_hintsUpdatePlayer(UICTX *hud, float seconds)
{
    RS_hudGlowUpdate(&hud->glow, seconds);
    RS_hintUpdateMode(hud, seconds);
    hud->c_stick_time = RS_remainder(hud->c_stick_time + seconds * 3.0f, 4.0f);
    hud->c_stick_step = (unsigned char)hud->c_stick_time;
    if (hud->c_stick_step > 2)
        hud->c_stick_step = 1;
    for (int i = 0; i < 4; i++) {
        if (hud->pictures[i].picture) {
            if (hud->pictures[i].is_hidden) {
                if (hud->pictures[i].opacity >= 0.0f) {
                    if ((hud->pictures[i].opacity -= seconds * 4.0f) < 0.0f)
                        hud->pictures[i].opacity = 0.0f;
                }
            } else {
                if (hud->pictures[i].opacity >= 0.0f) {
                    hud->pictures[i].opacity += seconds * 4.0f;
                    if (hud->pictures[i].opacity > 1.0f)
                        hud->pictures[i].opacity = 1.0f;
                }
            }
            if (hud->pictures[i].opacity < 0.0f) {
                hud->pictures[i].opacity += seconds * 4.0f;
                if (hud->pictures[i].opacity >= 0.0f) {
                    hud->pictures[i].opacity = 0.0f;
                    hud->pictures[i].picture = HUD_PICTURE_NONE;
                    hud->pictures[i].is_hidden = 0;
                }
            }
            if (hud->pictures[i].flash >= 0.75f && hud->pictures[i].flash - seconds * 2.0f < 0.75f)
                RS_eventPlay("context_beep");
            if (hud->pictures[i].flash >= 0.25f && hud->pictures[i].flash - seconds * 2.0f < 0.25f)
                RS_eventPlay("context_beep");
            if (hud->pictures[i].flash > 0.0f) {
                hud->pictures[i].flash -= seconds * 2.0f;
                if (hud->pictures[i].flash < 0.0f)
                    hud->pictures[i].flash = 0.0f;
            }
        }
    }
}

// Draws the hints of a player: the stronger one of the two pictures with its button and a glow around that, then the other one. In a race also a line
// from the start to the goal, with the number of each player as far along it as he has come.
void RS_hintsDrawPlayer(UICTX *hud, float opacity)
{
    float strongest = 0.0f;
    int is_glowing = 0;

    if (opacity > 0.0f && (hud->pictures[0].picture || hud->pictures[1].picture)) {
        int i;
        int best;

        RS_hudSetPlace(&hint_places[hud->layout].picture);
        best = 0;
        for (i = 0; i < 2; i++) {
            if (hud->pictures[i].picture) {
                float shown = RS_abs(hud->pictures[i].opacity);

                if (shown > strongest) {
                    strongest = shown;
                    best = i;
                }
            }
        }
        strongest *= opacity;
        for (i = 0; i < 2; i++) {
            if (i == 0) {
                if (hud->pictures[best].button != hud->glow_button) {
                    hud->glow.RS_clear();
                    hud->glow_button = hud->pictures[best].button;
                }
                if (!RS_hudGlowIsEmpty(&hud->glow))
                    continue;
                RS_hudGlowBegin(&hud->glow, 1);
                is_glowing = 1;
            } else {
                if (is_glowing)
                    RS_hudGlowEnd(&hud->glow, 1);
                RS_hudGlowDraw(&hud->glow);
            }
            switch (hud->pictures[best].button) {
            case HUD_BUTTON_A:
                RS_hintDrawPicture(hud, HUD_FRAME, strongest, 0.0f);
                break;
            case HUD_BUTTON_B:
            case HUD_BUTTON_ION_RELEASED:
            case HUD_BUTTON_ION_PRESSED:
                RS_hintDrawPicture(hud, HUD_FRAME, strongest, 0.0f);
                break;
            case HUD_BUTTON_C:
                RS_hintDrawPicture(hud, HUD_FRAME_C, strongest, 0.0f);
                break;
            case HUD_BUTTON_NONE:
                RS_hintDrawPicture(hud, HUD_FRAME_NONE, strongest, 0.0f);
                break;
            }
        }
        RS_hudSetPlace(&hint_places[hud->layout].button);
        RS_hintDrawPicture(hud, hud->pictures[best].button, strongest, hud->pictures[best].flash);
        RS_hudSetPlace(&hint_places[hud->layout].picture);
        RS_hintDrawPicture(hud, hud->pictures[best].picture, RS_abs(hud->pictures[best].opacity) * opacity, hud->pictures[best].flash);

        best = (best + 1) % 2; // the other one
        if (hud->pictures[best].picture)
            RS_hintDrawPicture(hud, hud->pictures[best].picture, RS_abs(hud->pictures[best].opacity) * opacity, hud->pictures[best].flash);
    }
    if (hud->mode == HUD_MODE_RACE) {
        Matrix34 matrix;

        RS_hudSetPlace(race_hint_place);
        RS_mtxFromScaleFactors(matrix, 22.0f, 1.0f, 1.0f);
        if (RS_hudGlowIsEmpty(&hud->glow)) {
            RS_hudGlowBegin(&hud->glow, 1);
            RS_hudElementDraw(hud->RS_getImage(UI_IMAGE_RACE_B), race_hint_line_offset, &race_hint_color, 1.0f, &matrix);
            RS_hudElementDraw(hud->RS_getImage(UI_IMAGE_RACE_A), race_hint_start_offset, &race_hint_color, 1.0f, 0);
            RS_hudElementDraw(hud->RS_getImage(UI_IMAGE_RACE_C), race_hint_end_offset, &race_hint_color, 1.0f, 0);
            RS_hudGlowEnd(&hud->glow, 1);
        }
        RS_hudGlowDraw(&hud->glow);
        RS_hudElementDraw(hud->RS_getImage(UI_IMAGE_RACE_B), race_hint_line_offset, &race_hint_color, 1.0f, &matrix);
        RS_hudElementDraw(hud->RS_getImage(UI_IMAGE_RACE_A), race_hint_start_offset, &race_hint_color, 1.0f, 0);
        RS_hudElementDraw(hud->RS_getImage(UI_IMAGE_RACE_C), race_hint_end_offset, &race_hint_color, 1.0f, 0);
        for (int i = player_manager->RS_getCount() - 1; i >= 0; i--) {
            int player = hud->race_hint.ranking[i];
            HudPlace place;

            place.x = (1.0f - hud->race_hint.distances[player]) * 352.0f + race_hint_place[0].x; // the line is 352 wide

            float height = RS_textureGetHeight(hud->RS_getImage(UI_IMAGE_RACE_B));
            float half = race_hint_place[0].scale_y * 0.5f;

            place.y = race_hint_place[0].y - height * half;
            place.y += player & 1 ? -8.0f : 8.0f;
            place.scale_x = race_hint_place[0].scale_x * hud->race_hint.number_scales[player];
            place.scale_y = race_hint_place[0].scale_y * hud->race_hint.number_scales[player];
            RS_hudSetPlace(&place);
            race_number_image.RS_setPart(player * DIGIT_WIDTH, 0, DIGIT_WIDTH, 0);
            RS_hudElementDraw(&race_number_image, race_number_offset, &race_number_colors[player], 1.0f, 0);
        }
    }
}

// One of the pictures of the hints. Loads it when it is used for the first time. 0 if there is no such texture.
IMGextended *UICTX::RS_getImage(int image)
{
    if (!image_numbers[image]) {
        if (!RS_textureFind(hint_image_names[image], 0))
            return 0;
        image_numbers[image] = ++image_count;
        RS_getLoadedImage(image)->RS_init(hint_image_names[image], 1);
        if (image >= UI_IMAGE_FRAME_A && image <= UI_IMAGE_FRAME_E)
            RS_getLoadedImage(image)->uses_screen_pixels = 1;
        if (image == UI_IMAGE_ION_BASE)
            RS_imageSetAlphaTexture(RS_getLoadedImage(image), "cSymIonAlpha");
        if (image == UI_IMAGE_ION_COLOR) {
            RS_imageSetAlphaTexture(RS_getLoadedImage(image), "cSymIonAlpha");
            if (!ion_palette)
                ion_palette = RS_imageCopyPalette(RS_getLoadedImage(image));
            images[image_numbers[image] - 1].RS_setPalette(ion_palette);
        }
    }
    return RS_getLoadedImage(image);
}

// Mixes a color with white.
static inline void RS_brighten(Color *result, const Color *color, float part)
{
    result->r = (unsigned char)(color->r * (1.0f - part) + part * 255.0f);
    result->g = (unsigned char)(color->g * (1.0f - part) + part * 255.0f);
    result->b = (unsigned char)(color->b * (1.0f - part) + part * 255.0f);
    result->a = (unsigned char)(color->a * (1.0f - part) + part * 255.0f);
}

// Draws one picture of a hint: what to do, a button or the frame around the two. flash: 1 to 0, it gets brighter and darker twice.
void RS_hintDrawPicture(UICTX *hud, int picture, float opacity, float flash)
{
    int image;
    const Color *color;
    const HudOffset *offset;

    switch (picture) {
    case HUD_PICTURE_HARPOON:
        image = UI_IMAGE_HARPOON;
        color = &hint_harpoon_saber_door_color;
        offset = &hint_harpoon_offset;
        break;
    case HUD_PICTURE_SABER:
        image = UI_IMAGE_SABER;
        color = &hint_harpoon_saber_door_color;
        offset = &hint_saber_offset;
        break;
    case HUD_PICTURE_DOOR_OPEN:
        image = UI_IMAGE_DOOR_OPEN;
        color = &hint_harpoon_saber_door_color;
        offset = &hint_picture_offset;
        break;
    case HUD_PICTURE_DOOR_CLOSE:
        image = UI_IMAGE_DOOR_CLOSE;
        color = &hint_harpoon_saber_door_color;
        offset = &hint_picture_offset;
        break;
    case HUD_PICTURE_GRENADE:
        image = UI_IMAGE_GRENADE;
        color = &hint_picture_color;
        offset = &hint_picture_offset;
        break;
    case HUD_PICTURE_BOMB:
        image = UI_IMAGE_BOMB;
        color = &hint_picture_color;
        offset = &hint_picture_offset;
        break;
    case HUD_PICTURE_CHARGE:
        image = UI_IMAGE_CHARGE;
        color = &hint_picture_color;
        offset = &hint_picture_offset;
        break;
    case HUD_PICTURE_BUMP:
        image = UI_IMAGE_BUMP;
        color = &hint_picture_color;
        offset = &hint_picture_offset;
        break;
    case HUD_PICTURE_BUMP_MIRRORED:
        image = UI_IMAGE_BUMP;
        color = &hint_picture_color;
        offset = &hint_mirrored_picture_offset;
        break;
    case HUD_PICTURE_FALCON_GUN:
        image = UI_IMAGE_FALCON_GUN;
        color = &hint_picture_color;
        offset = &hint_picture_offset;
        break;
    case HUD_PICTURE_TAUNTAUN:
        image = UI_IMAGE_TAUNTAUN;
        color = &hint_picture_color;
        offset = &hint_picture_offset;
        break;
    case HUD_PICTURE_LEAVE:
        image = UI_IMAGE_LEAVE;
        color = &hint_picture_color;
        offset = &hint_picture_offset;
        break;
    case HUD_PICTURE_TOW_ATAT:
        image = UI_IMAGE_TOW_ATAT;
        color = &hint_picture_color;
        offset = &hint_picture_offset;
        break;
    case HUD_PICTURE_TRIPOD:
        image = UI_IMAGE_TRIPOD;
        color = &hint_picture_color;
        offset = &hint_picture_offset;
        break;
    case HUD_PICTURE_ION_HINT:
        RS_hintDrawPicture(hud, HUD_PICTURE_ION_BASE, opacity, flash);
        image = UI_IMAGE_ION_COLOR;
        color = &hint_ion_color;
        offset = &hint_picture_offset;
        break;
    case HUD_PICTURE_ION_BASE:
        image = UI_IMAGE_ION_BASE;
        color = &hint_ion_color;
        offset = &hint_picture_offset;
        break;
    case HUD_PICTURE_MOVE:
        image = UI_IMAGE_MOVE;
        color = &hint_picture_color;
        offset = &hint_picture_offset;
        break;
    case HUD_BUTTON_A:
        image = UI_IMAGE_BUTTON_A;
        color = &hint_button_color;
        offset = &hint_button_a_offset;
        break;
    case HUD_BUTTON_B:
        image = UI_IMAGE_BUTTON_B;
        color = &hint_button_color;
        offset = &hint_button_offset;
        break;
    case HUD_BUTTON_C:
        image = UI_IMAGE_BUTTON_C1 + hud->c_stick_step;
        color = &hint_c_stick_color;
        offset = &hint_button_offset;
        break;
    case HUD_BUTTON_ION_RELEASED:
        image = UI_IMAGE_ION_RELEASED;
        color = &hint_button_color;
        offset = &hint_button_offset;
        break;
    case HUD_BUTTON_ION_PRESSED:
        image = UI_IMAGE_ION_PRESSED;
        color = &hint_button_color;
        offset = &hint_button_offset;
        break;
    case HUD_FRAME_C:
        image = UI_IMAGE_FRAME_A;
        color = &hint_glow_color;
        offset = &hint_frame_offset;
        break;
    case HUD_FRAME:
        image = UI_IMAGE_FRAME_B;
        color = &hint_glow_color;
        offset = &hint_frame_offset;
        break;
    case HUD_FRAME_NONE:
        image = UI_IMAGE_FRAME_E;
        color = &hint_glow_color;
        offset = &hint_empty_frame_offset;
        break;
    default:
        return;
    }

    IMGextended *drawn = hud->RS_getImage(image);

    if (!drawn)
        return;
    if (flash > 0.0f) {
        flash = (1.0f - cosf(flash * 3.1415927f * 2.0f * 2.0f)) * 0.5f;
        if (picture == HUD_BUTTON_B || picture == HUD_BUTTON_A) {
            RS_hudElementDraw(drawn, offset, color, opacity, 0);
            drawn->flags |= IMAGE_ONLY_SHAPE;
            RS_hudElementDraw(drawn, offset, color, opacity * flash * 0.5f, 0);
            drawn->flags &= ~IMAGE_ONLY_SHAPE;
        } else {
            Color bright;

            RS_brighten(&bright, color, flash);
            RS_hudElementDraw(drawn, offset, &bright, opacity, 0);
        }
    } else {
        RS_hudElementDraw(drawn, offset, color, opacity, 0);
    }
}

// Changes the mode of a player's hints, if the hints allow it: each one is asked and gets itself ready or ends. Returns whether it worked.
int RS_hintSetMode(UICTX *hud, int mode)
{
    int is_allowed = 0;

    do {
        ASK(HUD_MODE_ANY, HUD_MODE_ANY, RS_hintTowOnModeChange)
        ASK(HUD_MODE_ANY, HUD_MODE_ANY, RS_hintDoorOnModeChange)
        ASK(HUD_MODE_ANY, HUD_MODE_ANY, RS_hintGrappleOnModeChange)
        ASK(HUD_MODE_ANY, HUD_MODE_ANY, RS_hintTripodOnModeChange)
        ASK(HUD_MODE_ANY, HUD_MODE_ANY, RS_hintRaceOnModeChange)
        ASK(HUD_MODE_ANY, HUD_MODE_ANY, RS_hintSaberOnModeChange)
        ASK(HUD_MODE_ANY, HUD_MODE_ANY, RS_hintBombOnModeChange)
        ASK(HUD_MODE_ANY, HUD_MODE_ANY, RS_hintDetonatorChargeOnModeChange)
        ASK(HUD_MODE_ANY, HUD_MODE_ANY, RS_hintCraftChangeOnModeChange)
        ASK(HUD_MODE_ANY, HUD_MODE_ANY, RS_hintFloatyOnModeChange)
        ASK(HUD_MODE_ANY, HUD_MODE_ANY, RS_hintCircleWalkerOnModeChange)
        ASK(HUD_MODE_ANY, HUD_MODE_ANY, RS_hintLeaveTripodOnModeChange)
        ASK(HUD_MODE_ANY, HUD_MODE_ANY, RS_hintBumpOnModeChange)
        ASK(HUD_MODE_ANY, HUD_MODE_ANY, RS_hintIonChargeOnModeChange)
        ASK(HUD_MODE_ANY, HUD_MODE_ANY, RS_hintMoveOnModeChange)
        ASK(HUD_MODE_ANY, HUD_MODE_NONE, RS_hintNoneOnModeChange)
    } while (0);
    if (!is_allowed)
        return 0;
    hud->mode = mode;
    return 1;
}

// Updates the hint that a player sees now: asks the function for each group of modes, until one says that it has taken care of the hint.
void RS_hintUpdateMode(UICTX *hud, float seconds)
{
    do {
        if (HUD_IS_MODE(hud, hud->mode, HUD_MODES_TOW) && RS_hintTowUpdate(hud, seconds) == 1)
            break;
        if (HUD_IS_MODE(hud, hud->mode, HUD_MODES_DOOR) && RS_hintDoorUpdate(hud, seconds) == 1)
            break;
        if (HUD_IS_MODE(hud, hud->mode, HUD_MODES_GRAPPLE) && RS_hintGrappleUpdate(hud, seconds) == 1)
            break;
        if (HUD_IS_MODE(hud, hud->mode, HUD_MODES_TRIPOD) && RS_hintTripodUpdate(hud, seconds) == 1)
            break;
        if (HUD_IS_MODE(hud, hud->mode, HUD_MODE_RACE) && RS_hintRaceUpdate(hud, seconds) == 1)
            break;
        if (HUD_IS_MODE(hud, hud->mode, HUD_MODES_SABER) && RS_hintSaberUpdate(hud, seconds) == 1)
            break;
        if (HUD_IS_MODE(hud, hud->mode, HUD_MODE_BOMB) && RS_hintBombUpdate(hud, seconds) == 1)
            break;
        if (HUD_IS_MODE(hud, hud->mode, HUD_MODE_CHARGE) && RS_hintDetonatorChargeUpdate(hud, seconds) == 1)
            break;
        if (HUD_IS_MODE(hud, hud->mode, HUD_MODE_CHANGE) && RS_hintCraftChangeUpdate(hud, seconds) == 1)
            break;
        if (HUD_IS_MODE(hud, hud->mode, HUD_MODE_FLOATY) && RS_hintFloatyUpdate(hud, seconds) == 1)
            break;
        if (HUD_IS_MODE(hud, hud->mode, HUD_MODE_LEAVE) && RS_hintLeaveTripodUpdate(hud, seconds) == 1)
            break;
        if (HUD_IS_MODE(hud, hud->mode, HUD_MODE_ION_HINT) && RS_hintIonChargeUpdate(hud, seconds) == 1)
            break;
        if (HUD_IS_MODE(hud, hud->mode, HUD_MODE_MOVE) && RS_hintMoveUpdate(hud, seconds) == 1)
            break;
    } while (0);
}

// Shows a picture of the hints with its button; any other picture that is there fades out. Without a picture they only fade out, except that one
// of them goes at once if both places are used. While button A or B belongs to a hint, the weapons can't be fired with it.
// Returns 0 if the picture is there already and doesn't fade out: then it is not shown again.
int RS_hintShowPicture(UICTX *hud, int picture, int button)
{
    int i;

    if (!picture) {
        switch (button) {
        case HUD_BUTTON_A:
            RS_crosshairsSetButtonALocked(&crosshairs_switch, hud->player, 0);
            break;
        case HUD_BUTTON_B:
            RS_crosshairsSetButtonBLocked(&crosshairs_switch, hud->player, 0);
            break;
        }
    } else {
        switch (button) {
        case HUD_BUTTON_A:
            RS_crosshairsSetButtonALocked(&crosshairs_switch, hud->player, 1);
            break;
        case HUD_BUTTON_B:
            RS_crosshairsSetButtonBLocked(&crosshairs_switch, hud->player, 1);
            break;
        }
    }
    // Picture 2 would be shown again in any case, but there is none: RS_hintDrawPicture draws nothing for it.
    for (i = 0; i < 2; i++) {
        if (hud->pictures[i].picture == picture && hud->pictures[i].opacity > 0.0f && picture != 2)
            return 0;
    }

    int place; // where the picture comes: a free place, or that of the one that has faded most; -1: it is there already

    for (i = 0, place = 0; i < 2; i++) {
        if (hud->pictures[i].picture != picture) {
            if (hud->pictures[i].opacity == 0.0f) {
                hud->pictures[i].opacity = 0.0f;
                hud->pictures[i].picture = HUD_PICTURE_NONE;
                hud->pictures[i].is_hidden = 0;
            } else if (hud->pictures[i].opacity > 0.0f) {
                hud->pictures[i].opacity = -hud->pictures[i].opacity;
            }
        }
        if (hud->pictures[i].picture == picture) {
            place = -1;
            hud->pictures[i].opacity = RS_abs(hud->pictures[i].opacity);
            hud->pictures[i].flash = 1.0f;
        }
        if (place >= 0 && (hud->pictures[i].picture == HUD_PICTURE_NONE || hud->pictures[i].opacity > hud->pictures[place].opacity))
            place = i;
    }
    if (place >= 0) {
        hud->pictures[place].picture = picture;
        hud->pictures[place].button = button;
        hud->pictures[place].opacity = 0.0f;
        hud->pictures[place].flash = 1.0f;
        hud->pictures[place].is_hidden = 0;
    }
    if (hud->pictures[i].picture) // the same in both cases
        return 1;
    return 1;
}

// Whether a mode of UICTX belongs to a group of modes, or is the same.
int RS_hintModeIsInGroup(int mode, int group)
{
    int result = 0;

    switch (mode) {
    case HUD_MODE_ANY:
        return 1;
    case HUD_MODE_TOW:
    case HUD_MODE_TOW_HARPOON:
    case HUD_MODE_TOW_SHOOT:
    case HUD_MODE_TOW_CLIMB:
    case HUD_MODE_TOW_SABER:
    case HUD_MODE_TOW_CUT:
    case HUD_MODE_TOW_OPEN:
    case HUD_MODE_TOW_GRENADE:
    case HUD_MODE_TOW_AIM:
    case HUD_MODE_TOW_THROW:
    case HUD_MODE_TOW_THROWN:
    case HUD_MODE_TOW_BOARD:
        result = group == HUD_MODES_TOW;
        break;
    case HUD_MODE_DOOR:
    case HUD_MODE_DOOR_OPEN:
    case HUD_MODE_DOOR_CLOSE:
        result = group == HUD_MODES_DOOR;
        break;
    case HUD_MODE_GRAPPLE:
    case HUD_MODE_GRAPPLE_READY:
    case HUD_MODE_GRAPPLE_AIM:
    case HUD_MODE_GRAPPLE_SHOOT:
        result = group == HUD_MODES_GRAPPLE;
        break;
    case HUD_MODE_TRIPOD:
        result = group == HUD_MODES_TRIPOD;
        break;
    case HUD_MODE_RACE:
        result = group == HUD_MODE_RACE;
        break;
    case HUD_MODE_SABER:
    case HUD_MODE_SABER_B:
        result = group == HUD_MODES_SABER;
        break;
    case HUD_MODE_BOMB:
        result = group == HUD_MODE_BOMB;
        break;
    case HUD_MODE_CHARGE:
        result = group == HUD_MODE_CHARGE;
        break;
    case HUD_MODE_CHANGE:
        result = group == HUD_MODE_CHANGE;
        break;
    case HUD_MODE_FLOATY:
        result = group == HUD_MODE_FLOATY;
        break;
    case HUD_MODE_TOW_WALKER:
        result = group == HUD_MODE_TOW_WALKER;
        break;
    case HUD_MODE_LEAVE:
        result = group == HUD_MODE_LEAVE;
        break;
    case HUD_MODE_BUMP:
    case HUD_MODE_BUMP_MIRRORED:
        result = group == HUD_MODES_BUMP;
        break;
    case HUD_MODE_ION_HINT:
        result = group == HUD_MODE_ION_HINT;
        break;
    case HUD_MODE_MOVE:
        result = group == HUD_MODE_MOVE;
        break;
    }
    return result;
}

// How a player on foot destroys an AT-AT: when the mode of the hints changes to the next step, does what that step needs and shows its pictures.
// He shoots the harpoon at the walker, climbs up the rope, cuts the walker open with the lightsaber and throws a grenade in, or goes in himself.
// When the hints of another kind come, he gets back what he had before.
int RS_hintTowOnModeChange(UICTX *hud, int old_mode, int mode)
{
    PLAYER *player = player_manager->RS_getPlayer(hud->player);

    if (mode == HUD_MODE_TOW && hud->RS_belongsTo(hud->mode, HUD_MODES_TOW))
        return HUD_CHANGE_ENDED;

    OBJcharacter *character = player ? dynamic_cast<OBJcharacter *>(player) : 0;
    OBJcharacterWeapon *weapon = character ? RS_characterGetWeapon(character) : 0;

    if ((!weapon || weapon->weapon_type != OBJcharacterWeapon::WEAPON_TYPE_HARPOON) && character)
        weapon = RS_characterGetSecondWeapon(character);

    OBJcharacterWeaponHarpoon *harpoon = weapon ? dynamic_cast<OBJcharacterWeaponHarpoon *>(weapon) : 0;

    if (hud->RS_belongsTo(hud->mode, HUD_MODES_TOW) && !hud->RS_belongsTo(mode, HUD_MODES_TOW)) {
        if (hud->tow_hint.has_point) {
            player_manager->RS_getPlayer(hud->player)->RS_setLookPointUsed(0);
            hud->tow_hint.has_point = 0;
        }
        if (hud->tow_hint.has_other_weapon) {
            RS_characterSetWeaponType(character, OBJcharacterWeapon::WEAPON_TYPE_BLASTER, 0);
            hud->tow_hint.has_other_weapon = 0;
        }
        if (hud->tow_hint.has_harpoon) {
            if (harpoon)
                RS_harpoonLetGo(harpoon);
            RS_characterRemoveSecondWeapon(character);
            hud->tow_hint.has_harpoon = 0;
        }
        player->RS_getInput()->RS_setAxisOff(AXIS_STICK_Y, 0);
        player->RS_getInput()->RS_setAxisOff(AXIS_LOOK_Y, 0);
        player->RS_getInput()->RS_setButtonOff(BUTTON_COCKPIT, 0);
        player->RS_getInput()->RS_setButtonOff(BUTTON_TARGETING, 0);
        RS_targetCompClearLocks(&target_computer_switch, player->player);
    }

    switch (mode) {
    case HUD_MODE_TOW:
        hud->tow_hint.walker = NO_HANDLE;
        hud->tow_hint.part = 0;
        hud->tow_hint.is_boarding = 0;
        hud->tow_hint.has_point = 0;
        hud->tow_hint.has_other_weapon = 0;
        hud->tow_hint.has_harpoon = 0;
        hud->tow_hint.is_button_shown = 0;
        RS_hintShowPicture(hud, HUD_PICTURE_HARPOON, HUD_BUTTON_C);
        break;
    case HUD_MODE_TOW_HARPOON: {
        PLAYERactor *actor = dynamic_cast<PLAYERactor *>(player);

        actor->RS_endSpecialView();
        RS_characterSetWeaponType(character, OBJcharacterWeapon::WEAPON_TYPE_HARPOON, 0);
        RS_targetCompSetHidden(&target_computer_switch, player->player, 1, 0);
        hud->tow_hint.has_other_weapon = 1;
        break;
    }
    case HUD_MODE_TOW_SHOOT:
        if (hud->tow_hint.walker == NO_HANDLE || !RS_handleToObject(hud->tow_hint.walker)) {
            hud->tow_hint.walker = NO_HANDLE;
            RS_hintSetMode(hud, HUD_MODE_NONE);
            return HUD_CHANGE_ENDED;
        }
        RS_harpoonAimAtWalker(harpoon, hud->tow_hint.walker, hud->tow_hint.part);
        break;
    case HUD_MODE_TOW_CLIMB: {
        RS_characterPutWeaponAway(character);

        PLAYERactor *actor = dynamic_cast<PLAYERactor *>(player);

        actor->RS_selectWeapon(actor->RS_getBestGun());
        RS_harpoonStartClimb(harpoon);
        hud->tow_hint.has_harpoon = 1;
        hud->tow_hint.has_other_weapon = 0;
        RS_hintShowPicture(hud, HUD_PICTURE_NONE, HUD_BUTTON_B);
        break;
    }
    case HUD_MODE_TOW_SABER: {
        PLAYERactor *actor = dynamic_cast<PLAYERactor *>(player);

        actor->RS_setWeaponButtons(1, 1);
        player->RS_getInput()->RS_setButtonOff(BUTTON_COCKPIT, 1);
        player->RS_getInput()->RS_setButtonOff(BUTTON_TARGETING, 1);
        player->RS_getInput()->RS_setAxisOff(AXIS_STICK_Y, 1);
        player->RS_getInput()->RS_setAxisOff(AXIS_LOOK_Y, 1);
        hud->tow_hint.has_other_weapon = 1;
        hud->tow_hint.delay = 0.5f;
        break;
    }
    case HUD_MODE_TOW_CUT: {
        OBJcharacterWeaponLightSaber *saber = dynamic_cast<OBJcharacterWeaponLightSaber *>(RS_characterGetWeapon(character));
        R3Object *walker = RS_handleToObject(hud->tow_hint.walker);
        Transform hole;

        RS_modelInstanceGetPartTransform(&hole, walker->model_handle, walker->matrix, WALKER_PART_HOLE);
        RS_saberStrikeAt(saber, &hole.position);
        hud->tow_hint.delay = 0.3f;
        break;
    }
    case HUD_MODE_TOW_OPEN:
        RS_atatOpenHatch(dynamic_cast<OBJaTATAI *>(RS_handleToObject(hud->tow_hint.walker)));
        hud->tow_hint.delay = hud->tow_hint.is_boarding ? 0.75f : 0.3f;
        RS_hintShowPicture(hud, HUD_PICTURE_NONE, HUD_BUTTON_A);
        break;
    case HUD_MODE_TOW_GRENADE: {
        PLAYERactor *actor = dynamic_cast<PLAYERactor *>(player);

        actor->RS_setWeaponButtons(0, 1);
        hud->tow_hint.has_other_weapon = 0;
        RS_hintShowPicture(hud, HUD_PICTURE_GRENADE, HUD_BUTTON_B);
        RS_targetCompSetHidden(&target_computer_switch, player->player, 1, 1);
        break;
    }
    case HUD_MODE_TOW_AIM:
        if (!player->RS_isInCockpitView())
            player->RS_getCameraManager()->RS_toggleCockpit(0);
        player->look_pitch_offset = -30.0f;
        player->RS_getInput()->RS_setAxisOff(AXIS_STICK_Y, 0);
        player->RS_getInput()->RS_setAxisOff(AXIS_LOOK_Y, 0);
        RS_hintShowPicture(hud, HUD_PICTURE_NONE, HUD_BUTTON_B);
        RS_hintShowPicture(hud, HUD_PICTURE_NONE, HUD_BUTTON_A);
        RS_targetCompClearLocks(&target_computer_switch, player->player);
        RS_targetCompSetHidden(&target_computer_switch, player->player, 0, 1);
        RS_targetCompSetTapFlag(&target_computer_switch, player->player, 0, 1);
        break;
    case HUD_MODE_TOW_THROW: {
        RS_hintShowPicture(hud, HUD_PICTURE_GRENADE, HUD_BUTTON_B);

        WeaponTarget target;

        target.object_handle = hud->tow_hint.walker;
        target.point = WALKER_POINT_HOLE;
        RS_targetCompSetLockMode(&target_computer_switch, player->player, 1);
        RS_targetCompSetMaxLocks(&target_computer_switch, player->player, 1);
        RS_targetCompAddWaitingLock(&target_computer_switch, player->player, &target);
        RS_targetCompSetLockKind(&target_computer_switch, player->player, target.object_handle, TARGET_LOCK_NORMAL);
        break;
    }
    case HUD_MODE_TOW_THROWN:
        hud->tow_hint.delay = 0.5f;
        break;
    case HUD_MODE_TOW_BOARD:
        if (hud->tow_hint.has_other_weapon) {
            RS_characterSetWeaponType(character, OBJcharacterWeapon::WEAPON_TYPE_BLASTER, 0);
            hud->tow_hint.has_other_weapon = 0;
        }
        RS_harpoonLetGo(harpoon);
        RS_targetCompSetHidden(&target_computer_switch, player->player, 0, 0);
        break;
    default:
        return HUD_CHANGE_NOT_MINE;
    }
    return HUD_CHANGE_ALLOWED;
}

// Updates the hints for how a player on foot destroys an AT-AT, and goes on to the next step when the player has done what this one asks for:
// see RS_hintTowOnModeChange, which begins each step. In the end the grenade brings the walker down, or the player takes over its guns.
int RS_hintTowUpdate(UICTX *hud, float seconds)
{
    PLAYER *player = player_manager->RS_getPlayer(hud->player);

    Input *input = player ? player->RS_getInput() : 0; // UNUSED: never read
    OBJcharacter *character = player ? dynamic_cast<OBJcharacter *>(player) : 0;
    OBJcharacterWeapon *weapon = character ? RS_characterGetWeapon(character) : 0;
    OBJcharacterWeapon *held_weapon = weapon;

    if ((!held_weapon || held_weapon->weapon_type != OBJcharacterWeapon::WEAPON_TYPE_HARPOON) && character)
        weapon = RS_characterGetSecondWeapon(character);

    OBJcharacterWeaponHarpoon *harpoon = weapon ? dynamic_cast<OBJcharacterWeaponHarpoon *>(weapon) : 0;

    if (RS_playerStateGet(&player->player_state)) {
        RS_hintSetMode(hud, HUD_MODE_NONE);
        return 0;
    }

    switch (hud->mode) {
    case HUD_MODE_TOW:
        if (!hud->tow_hint.has_point && hud->tow_hint.walker != NO_HANDLE) {
            TAGpoint point;

            point.RS_setTarget(hud->tow_hint.walker, hud->tow_hint.part, zero_vector);
            player->RS_setLookPoint(&point);
            player->RS_setLookPointUsed(1);
            hud->tow_hint.has_point = 1;
        }
        if (RS_hintIsCStickPushed(hud) && player->RS_getActorState() != ACTOR_CROUCHES)
            RS_hintSetMode(hud, HUD_MODE_TOW_HARPOON);
        break;
    case HUD_MODE_TOW_HARPOON:
        if (weapon && weapon->weapon_type == OBJcharacterWeapon::WEAPON_TYPE_HARPOON)
            RS_hintSetMode(hud, HUD_MODE_TOW_SHOOT);
        break;
    case HUD_MODE_TOW_SHOOT:
        if (harpoon->weapon_state == HARPOON_STUCK) // its plug is stuck in the walker, and the player hangs at the rope
            RS_hintSetMode(hud, HUD_MODE_TOW_CLIMB);
        break;
    case HUD_MODE_TOW_CLIMB:
        if (harpoon) {
            R3Object *object = RS_handleToObject(hud->tow_hint.walker);
            OBJaTATAI *walker = object ? dynamic_cast<OBJaTATAI *>(object) : 0;
            float distance = RS_harpoonGetPlugDistance(harpoon);

            if (distance < 0.8f) {
                if (!hud->tow_hint.is_button_shown) {
                    RS_hintShowPicture(hud, HUD_PICTURE_SABER, HUD_BUTTON_A);
                    hud->tow_hint.is_button_shown = 1;
                    if (walker && !hud->tow_hint.is_boarding)
                        walker->is_hatch_in_reach = 1;
                }
            } else if (distance > 0.95f) {
                if (hud->tow_hint.is_button_shown) {
                    RS_hintShowPicture(hud, HUD_PICTURE_NONE, HUD_BUTTON_A);
                    hud->tow_hint.is_button_shown = 0;
                    if (walker && !hud->tow_hint.is_boarding)
                        walker->is_hatch_in_reach = 0;
                }
            }
            if (hud->tow_hint.is_button_shown && RS_isPressed(hud->player, PAD_BUTTON_A))
                RS_hintSetMode(hud, HUD_MODE_TOW_SABER);
        }
        break;
    case HUD_MODE_TOW_SABER: {
        OBJcharacterWeaponLightSaber *saber = dynamic_cast<OBJcharacterWeaponLightSaber *>(held_weapon);

        hud->tow_hint.delay -= seconds;
        if (saber) {
            saber->cut_walker_handle = hud->tow_hint.walker;
            if (hud->tow_hint.delay <= 0.0f && RS_isPressed(hud->player, PAD_BUTTON_A))
                RS_hintSetMode(hud, HUD_MODE_TOW_CUT);
        } else if (hud->tow_hint.delay <= 0.0f) {
            RS_hintSetMode(hud, HUD_MODE_TOW_CLIMB);
        }
        break;
    }
    case HUD_MODE_TOW_CUT:
        hud->tow_hint.delay -= seconds;
        if (hud->tow_hint.delay <= 0.0f)
            RS_hintSetMode(hud, HUD_MODE_TOW_OPEN);
        break;
    case HUD_MODE_TOW_OPEN:
        hud->tow_hint.delay -= seconds;
        if (hud->tow_hint.delay <= 0.0f) {
            if (hud->tow_hint.is_boarding)
                RS_hintSetMode(hud, HUD_MODE_TOW_BOARD);
            else
                RS_hintSetMode(hud, HUD_MODE_TOW_GRENADE);
        }
        break;
    case HUD_MODE_TOW_GRENADE:
        if (RS_isPressed(hud->player, PAD_BUTTON_B))
            RS_hintSetMode(hud, HUD_MODE_TOW_AIM);
        break;
    case HUD_MODE_TOW_AIM:
    case HUD_MODE_TOW_THROW: {
        if (!player->RS_isInCockpitView()) {
            RS_hintSetMode(hud, HUD_MODE_TOW_GRENADE);
            return 0;
        }

        R3Object *walker = RS_handleToObject(hud->tow_hint.walker);
        Vec3 hole;

        walker->RS_getAimPoint(WALKER_POINT_HOLE, &hole);

        const Transform &view = player->RS_getCameraManager()->RS_getActiveCamera()->transform;
        Vec3 direction;

        direction.RS_setDifference(hole, view.position);
        RS_vec3Normalize(&direction);
        if (direction.RS_dot(view.rotation[2]) > 0.995f) {
            if (hud->mode == HUD_MODE_TOW_AIM) {
                RS_hintSetMode(hud, HUD_MODE_TOW_THROW);
                return 0;
            }
            if (RS_isPressed(hud->player, PAD_BUTTON_B)) {
                WPNPlayerGrenade *grenade = dynamic_cast<WPNPlayerGrenade *>(player->RS_getWeapon(2));

                if (grenade) {
                    // From a little to the side of the camera, in a high arc
                    Transform start = view;
                    Vec3 target;

                    start.position.RS_addScaled(start.rotation[0], -0.5f);
                    target.RS_setAlong(hole, walker->transform.rotation[1], -0.2f);
                    RS_transformTurnTowards(&start, &target, 3.1415927f);
                    RS_mtxRotateLocalAxisDeg(&start, 0, -20.0f);
                    start.velocity.RS_setScaled(start.rotation[2], 7.5f);
                    start.speed = 7.5f;
                    grenade->RS_throw(&start, 1);
                    RS_hintSetMode(hud, HUD_MODE_TOW_THROWN);
                }
            }
        } else if (hud->mode == HUD_MODE_TOW_THROW) {
            RS_hintSetMode(hud, HUD_MODE_TOW_AIM);
        }
        break;
    }
    case HUD_MODE_TOW_THROWN:
        hud->tow_hint.delay -= seconds;
        if (hud->tow_hint.delay <= 0.0f) {
            Transform place;
            Message message;
            float side = 0.0f; // never changed: the player could stand further to the side
            ObjectIterator iterator;
            R3Object *object;

            RS_initMessage(message);
            for (int handle = RS_objectIterFirst(GRP_BOMBS, &iterator); handle != NO_HANDLE; handle = RS_objectIterNext(&iterator)) {
                object = RS_handleToObject(handle);
                if (object && dynamic_cast<WPNgrenade *>(object))
                    RS_objectRemoveByHandle(handle);
            }

            object = RS_handleToObject(hud->tow_hint.walker);
            if (object)
                place = object->transform;
            else
                place = *player->RS_getTransform();
            RS_characterSetWeaponType(character, OBJcharacterWeapon::WEAPON_TYPE_BLASTER, 0);
            hud->tow_hint.has_other_weapon = 0;
            RS_harpoonLetGo(harpoon);
            if (object) {
                message.type = MESSAGE_COLLAPSE;
                message.weapon = WEAPON_ID_GRENADE_INSIDE;
                object->RS_handleMessage(&message);
            }
            // A camera shot shows how the walker falls. After it the player is put here, 7 above the walker's place and 1 behind it.
            place.position.RS_addScaled(place.rotation[0], side * 10.0f);
            place.position.RS_addScaled(place.rotation[1], 7.0f);
            place.position.RS_addScaled(place.rotation[2], -1.0f);
            RS_transformStraighten(&place);
            player->RS_startCameraShot(0, hud->tow_hint.walker, 2.5f, &place);
            RS_targetCompSetHidden(&target_computer_switch, player->player, 0, 0);
            RS_hintSetMode(hud, HUD_MODE_NONE);
        }
        break;
    case HUD_MODE_TOW_BOARD: {
        int old_type = player->type;

        RS_hintSetMode(hud, HUD_MODE_NONE);

        Transform place = *player->RS_getTransform();

        RS_playerManagerSwapCraft(player_manager, player->player, PLAYER::PLAYER_TYPE_ATAT_GUN, &place, 0);

        OBJaTATGunPlayer *gun = dynamic_cast<OBJaTATGunPlayer *>(player_manager->RS_getPlayer(hud->player)->RS_getObject());

        gun->RS_setWalker(hud->tow_hint.walker, old_type);
        break;
    }
    }
    return 0;
}

// A door can be opened or closed: when the mode of the hints changes to that, waits for the door, or shows the picture for one of the two.
int RS_hintDoorOnModeChange(UICTX *hud, int old_mode, int mode)
{
    if (mode == HUD_MODE_DOOR && hud->RS_belongsTo(hud->mode, HUD_MODES_DOOR))
        return HUD_CHANGE_ENDED;
    if (hud->RS_belongsTo(hud->mode, HUD_MODES_DOOR) && !hud->RS_belongsTo(mode, HUD_MODES_DOOR)) {
        // it ends
    }
    switch (mode) {
    case HUD_MODE_DOOR:
        hud->object = NO_HANDLE;
        break;
    case HUD_MODE_DOOR_OPEN:
        RS_hintShowPicture(hud, HUD_PICTURE_DOOR_OPEN, HUD_BUTTON_C);
        break;
    case HUD_MODE_DOOR_CLOSE:
        RS_hintShowPicture(hud, HUD_PICTURE_DOOR_CLOSE, HUD_BUTTON_C);
        break;
    default:
        return HUD_CHANGE_NOT_MINE;
    }
    return HUD_CHANGE_ALLOWED;
}

// Updates the hint for a door: shows whether it can be opened or closed, and does that when the player pushes the C stick.
int RS_hintDoorUpdate(UICTX *hud, float seconds)
{
    PLAYER *player = player_manager->RS_getPlayer(hud->player);

    if (player)
        player->RS_getInput();

    R3Object *object = RS_handleToObject(hud->object);
    OBJdoor *door = object ? dynamic_cast<OBJdoor *>(object) : 0;

    switch (hud->mode) {
    case HUD_MODE_DOOR:
        if (door) {
            if (door->openness == 0.0f)
                RS_hintSetMode(hud, HUD_MODE_DOOR_OPEN);
            else
                RS_hintSetMode(hud, HUD_MODE_DOOR_CLOSE);
        }
        break;
    case HUD_MODE_DOOR_OPEN:
        if (door && door->openness == 1.0f) {
            RS_hintSetMode(hud, HUD_MODE_DOOR_CLOSE);
        } else if (RS_hintIsCStickPushed(hud)) {
            if (door)
                door->RS_open();
            RS_hintSetMode(hud, HUD_MODE_DOOR_CLOSE);
        }
        break;
    case HUD_MODE_DOOR_CLOSE:
        if (door && door->openness == 0.0f) {
            RS_hintSetMode(hud, HUD_MODE_DOOR_OPEN);
        } else if (RS_hintIsCStickPushed(hud)) {
            if (door)
                door->RS_close();
            RS_hintSetMode(hud, HUD_MODE_DOOR_OPEN);
        }
        break;
    }
    return 0;
}

// The grappling hook: when the mode of the hints changes to one of its modes, shows the pictures for that. While the player aims he is turned
// towards the wall that the target is on, and the camera changes; the targeting computer gets a lock on the target when it can be shot at.
int RS_hintGrappleOnModeChange(UICTX *hud, int old_mode, int mode)
{
    PLAYER *player = player_manager->RS_getPlayer(hud->player);

    if (mode == HUD_MODE_GRAPPLE && hud->RS_belongsTo(hud->mode, HUD_MODES_GRAPPLE))
        return HUD_CHANGE_ENDED;
    if (hud->RS_belongsTo(hud->mode, HUD_MODES_GRAPPLE) && !hud->RS_belongsTo(mode, HUD_MODES_GRAPPLE) && player->RS_isInCockpitView())
        player->RS_getCameraManager()->RS_toggleCockpit(0);

    switch (mode) {
    case HUD_MODE_GRAPPLE:
        hud->grapple_hint.target = NO_HANDLE;
        hud->grapple_hint.unk_4 = 0;
        break;
    case HUD_MODE_GRAPPLE_READY:
        if (player->RS_isInCockpitView())
            player->RS_getCameraManager()->RS_toggleCockpit(0);
        RS_hintShowPicture(hud, HUD_PICTURE_HARPOON, HUD_BUTTON_C);
        break;
    case HUD_MODE_GRAPPLE_AIM: {
        Transform transform = *player->RS_getTransform();
        Vec3 way;

        way.RS_setDifference(RS_handleToObject(hud->grapple_hint.target)->transform.position, transform.position);
        // Along the x or the z axis of the level, whichever is nearer
        if (RS_abs(way.RS_dot(x_vector)) > RS_abs(way.RS_dot(z_vector)))
            way.RS_setScaled(x_vector, way.u.values[0] < 0.0f ? -1.0f : 1.0f);
        else
            way.RS_setScaled(z_vector, way.u.values[2] < 0.0f ? -1.0f : 1.0f);
        RS_vec3RemoveAxis(&way, &way, &transform.rotation[1]);
        RS_vec3Normalize(&way);
        RS_transformTurnToDirection(&transform, &way, 3.14159274f);
        player->RS_setRotationFromTransform(&transform);
        if (!player->RS_isInCockpitView())
            player->RS_getCameraManager()->RS_toggleCockpit(0);
        RS_hintShowPicture(hud, HUD_PICTURE_NONE, HUD_BUTTON_A);
        RS_hintShowPicture(hud, HUD_PICTURE_NONE, HUD_BUTTON_B);
        RS_targetCompClearLocks(&target_computer_switch, player->player);
        RS_targetCompSetTapFlag(&target_computer_switch, player->player, 0, 1);
        break;
    }
    case HUD_MODE_GRAPPLE_SHOOT: {
        RS_hintShowPicture(hud, HUD_PICTURE_HARPOON, HUD_BUTTON_A);

        WeaponTarget target;

        target.object_handle = hud->grapple_hint.target;
        target.point = 0;
        RS_targetCompSetLockMode(&target_computer_switch, player->player, 1);
        RS_targetCompSetMaxLocks(&target_computer_switch, player->player, 1);
        RS_targetCompAddWaitingLock(&target_computer_switch, player->player, &target);
        RS_targetCompSetLockKind(&target_computer_switch, player->player, target.object_handle, TARGET_LOCK_NORMAL);
        break;
    }
    default:
        return HUD_CHANGE_NOT_MINE;
    }
    return HUD_CHANGE_ALLOWED;
}

// Updates the hint for the grappling hook: the player aims with the C stick, looks at the target and shoots with A, or stops with B.
int RS_hintGrappleUpdate(UICTX *hud, float seconds)
{
    PLAYER *player = player_manager->RS_getPlayer(hud->player);
    R3Object *object = RS_handleToObject(hud->grapple_hint.target);

    if (player)
        player->RS_getInput();

    if (hud->mode != HUD_MODE_GRAPPLE && !object) {
        RS_hintSetMode(hud, HUD_MODE_NONE);
        return 0;
    }
    switch (hud->mode) {
    case HUD_MODE_GRAPPLE:
        RS_hintSetMode(hud, HUD_MODE_GRAPPLE_READY);
        break;
    case HUD_MODE_GRAPPLE_READY:
        if (RS_hintIsCStickPushed(hud))
            RS_hintSetMode(hud, HUD_MODE_GRAPPLE_AIM);
        break;
    case HUD_MODE_GRAPPLE_AIM:
    case HUD_MODE_GRAPPLE_SHOOT: {
        if (!player->RS_isInCockpitView()) {
            RS_hintSetMode(hud, HUD_MODE_GRAPPLE_READY);
            return 0;
        }

        CAMERA *camera = player->RS_getCameraManager()->RS_getActiveCamera();
        Vec3 direction;

        direction.RS_setDifference(object->transform.position, camera->transform.position);
        RS_vec3Normalize(&direction);
        if (direction.RS_dot(camera->transform.rotation[2]) > 0.99f) {
            if (hud->mode == HUD_MODE_GRAPPLE_AIM) {
                RS_hintSetMode(hud, HUD_MODE_GRAPPLE_SHOOT);
                return 0;
            }
            if (RS_isPressed(hud->player, PAD_BUTTON_A)) {
                dynamic_cast<OBJgrapplingHookTargetAI *>(object)->RS_onHookHit();
                RS_hintSetMode(hud, HUD_MODE_NONE);
                return 0;
            }
        } else if (hud->mode == HUD_MODE_GRAPPLE_SHOOT) {
            RS_hintSetMode(hud, HUD_MODE_GRAPPLE_AIM);
        } else if (RS_isPressed(hud->player, PAD_BUTTON_B)) {
            RS_hintSetMode(hud, HUD_MODE_GRAPPLE_READY);
        }
        break;
    }
    }
    return 0;
}

// Updates the hint for a tripod gun: when the player pushes the C stick, he climbs on it. Not on a tauntaun.
int RS_hintTripodUpdate(UICTX *hud, float seconds)
{
    PLAYER *player = player_manager->RS_getPlayer(hud->player);

    if (player)
        player->RS_getInput();

    R3Object *object = RS_handleToObject(hud->object);

    if (!object)
        RS_hintSetMode(hud, HUD_MODE_NONE);
    else if (player && player->is_on_foot == 1 && player->type != PLAYER::PLAYER_TYPE_TAUNTAUN && hud->mode == HUD_MODE_TRIPOD && RS_hintIsCStickPushed(hud)
        && player->RS_isAlive())
        RS_tripodGunMount(dynamic_cast<OBJimperialTripodGunAI *>(object));
    return 0;
}

// Updates the hint of a race for one frame: ranks the players by their distance to the middle of the goal. The number of the first one gets larger, and
// the factor of his craft for the time between two speed-ups goes up to 1; for the others both go down.
int RS_hintRaceUpdate(UICTX *hud, float seconds)
{
    const float half = 0.5f;

    if (hud->race_hint.goal && player_manager) {
        Matrix34 matrix;
        Vec3 center;
        unsigned int count;
        unsigned int i;

        RS_mtxFromRotX(matrix, hud->race_hint.goal->rotation[0]);
        RS_mtxFromRotY(matrix, hud->race_hint.goal->rotation[1]); // both replace the matrix, so that only the last one counts
        RS_mtxFromRotZ(matrix, hud->race_hint.goal->rotation[2]);
        RS_mtxTranslate(matrix, &hud->race_hint.goal->position);
        center.RS_setScaled(hud->race_hint.goal->size, half);
        PSMTXMultVec(&center, matrix, &center);

        for (count = 0; count < player_manager->RS_getCount(); count++) {
            float distance = RS_vec3Distance(&player_manager->RS_getPlayer(count)->RS_getTransform()->position, &center);

            if (distance > hud->race_hint.longest_distance)
                hud->race_hint.longest_distance = distance;
            hud->race_hint.distances[count] = distance / hud->race_hint.longest_distance;
            hud->race_hint.ranking[count] = count;
        }

        for (i = 0; i < count; i++) {
            for (unsigned int j = i + 1; j < count; j++) {
                if (hud->race_hint.distances[hud->race_hint.ranking[i]] > hud->race_hint.distances[hud->race_hint.ranking[j]]) {
                    unsigned char player = hud->race_hint.ranking[i];
                    hud->race_hint.ranking[i] = hud->race_hint.ranking[j];
                    hud->race_hint.ranking[j] = player;
                }
            }
        }

        const float lowest = 0.6f; // for the craft's factor
        const float highest = 1.0f;
        const float smallest = 0.4f; // for a number
        hud->race_hint.number_scales[hud->race_hint.ranking[0]] = RS_min(hud->race_hint.number_scales[hud->race_hint.ranking[0]] + seconds * half, half);
        if (player_manager->RS_getCraft(hud->race_hint.ranking[0])) {
            float factor = RS_clamp(player_manager->RS_getCraft(hud->race_hint.ranking[0])->RS_getSpeedupWaitScale()
                                    + seconds * 0.4f, lowest, highest);
            player_manager->RS_getCraft(hud->race_hint.ranking[0])->RS_setSpeedupWaitScale(factor);
        }

        for (i = 1; i < count; i++) {
            hud->race_hint.number_scales[hud->race_hint.ranking[i]] = RS_max(hud->race_hint.number_scales[hud->race_hint.ranking[i]] - seconds * half, smallest);
            if (player_manager->RS_getCraft(hud->race_hint.ranking[i])) {
                float factor = RS_clamp(player_manager->RS_getCraft(hud->race_hint.ranking[i])->RS_getSpeedupWaitScale()
                                        - seconds * 0.2f, lowest, highest);
                player_manager->RS_getCraft(hud->race_hint.ranking[i])->RS_setSpeedupWaitScale(factor);
            }
        }
    }

    return 0;
}

// Updates the hint that now is the time to use the lightsaber: it ends when its time is over or when the player presses the button. With A, the first
// player's character strikes.
int RS_hintSaberUpdate(UICTX *hud, float seconds)
{
    hud->saber_hint.age += seconds;
    if (hud->saber_hint.duration > 0.0f && hud->saber_hint.age >= hud->saber_hint.duration)
        RS_hintSetMode(hud, HUD_MODE_NONE);
    switch (hud->mode) {
    case HUD_MODE_SABER:
        if (RS_isPressed(hud->player, PAD_BUTTON_A)) {
            if (player_manager) {
                PLAYERactor *actor = player_manager->entries[0].player_actor;

                if (actor)
                    actor->RS_strikeOnGround(0, 0);
            }
            RS_hintSetMode(hud, HUD_MODE_NONE);
        }
        break;
    case HUD_MODE_SABER_B:
        if (RS_isPressed(hud->player, PAD_BUTTON_B))
            RS_hintSetMode(hud, HUD_MODE_NONE);
        break;
    }
    return 0;
}

// Updates the hint for a bomb: when the player presses B, his snow speeder picks it up and the hint ends.
int RS_hintBombUpdate(UICTX *hud, float seconds)
{
    if (hud->mode == HUD_MODE_BOMB) {
        if (RS_isPressed(hud->player, PAD_BUTTON_B)) {
            R3Object *object = RS_handleToObject(hud->object);

            if (object) {
                OBJralltiirBombAI *bomb = dynamic_cast<OBJralltiirBombAI *>(object);

                if (bomb)
                    RS_ralltiirBombLift(bomb, player_manager->RS_getPlayer(hud->player)->player);
            }
            RS_hintSetMode(hud, HUD_MODE_NONE);
        }
    }
    return 0;
}

// Updates the hint for lifting an object with the Force: tells it when the player taps B.
int RS_hintFloatyUpdate(UICTX *hud, float seconds)
{
    if (hud->mode == HUD_MODE_FLOATY && RS_isPressed(hud->player, PAD_BUTTON_B)) {
        R3Object *object = RS_handleToObject(hud->object);

        if (object) {
            OBJfloatyForceObjectAI *floaty = dynamic_cast<OBJfloatyForceObjectAI *>(object);

            if (floaty)
                RS_floatyAddTap(floaty);
        }
    }
    return 0;
}

// The hint how to leave a tripod gun: shows it when the player hasn't fired for a second, and takes it away when he does.
int RS_hintLeaveTripodUpdate(UICTX *hud, float seconds)
{
    if (hud->mode == HUD_MODE_LEAVE) {
        hud->leave_hint.delay = RS_max(hud->leave_hint.delay - seconds, 0.0f);
        if (hud->leave_hint.delay <= 0.0f) {
            int is_firing = (player_manager->RS_getPlayer(hud->player)->RS_getInput())->RS_getSecondTrigger() > 0.1f;

            if (!is_firing)
                hud->leave_hint.idle_time = RS_min(hud->leave_hint.idle_time + seconds, 10000.0f);
            else
                hud->leave_hint.idle_time = 0.0f;

            if (hud->leave_hint.is_shown) {
                if (is_firing) {
                    hud->leave_hint.is_shown = false;
                    RS_hintShowPicture(hud, HUD_PICTURE_NONE, HUD_BUTTON_B);
                }
            } else if (hud->leave_hint.idle_time > 1.0f) {
                hud->leave_hint.is_shown = true;
                RS_hintShowPicture(hud, HUD_PICTURE_LEAVE, HUD_BUTTON_B);
                hud->leave_hint.delay = 1.0f;
            }
        }
    }
    return 0;
}

// How an ion cannon is charged: starts with the released button, when the mode of the hints changes to that. RS_hintIonChargeUpdate does the rest.
int RS_hintIonChargeOnModeChange(UICTX *hud, int old_mode, int mode)
{
    if (hud->RS_belongsTo(hud->mode, HUD_MODE_ION_HINT) && !hud->RS_belongsTo(mode, HUD_MODE_ION_HINT))
        return HUD_CHANGE_ALLOWED;
    if (!hud->RS_belongsTo(hud->mode, HUD_MODE_ION_HINT) && hud->RS_belongsTo(mode, HUD_MODE_ION_HINT)) {
        hud->ion_hint.step = ION_HINT_RELEASED;
        hud->ion_hint.times_left = 2;
        hud->ion_hint.time_left = 1.0f;
        hud->ion_hint.charge = 0.0f;
        RS_hintShowPicture(hud, HUD_PICTURE_ION_HINT, HUD_BUTTON_ION_RELEASED);
    }
    return HUD_CHANGE_ALLOWED;
}

// Shows how an ion cannon is charged, twice: the button is pressed, the ring around the symbol fills up, and the button is released.
int RS_hintIonChargeUpdate(UICTX *hud, float seconds)
{
    if (hud->mode != HUD_MODE_ION_HINT)
        return 0;

    hud->ion_hint.time_left -= seconds;
    if (hud->ion_hint.time_left <= 0.0f) {
        switch (hud->ion_hint.step) {
        case ION_HINT_FIRED:
            if (--hud->ion_hint.times_left == 0) {
                RS_hintSetMode(hud, HUD_MODE_NONE);
                return 0;
            }
            hud->ion_hint.step = ION_HINT_RELEASED;
            // and start again
        case ION_HINT_RELEASED:
            hud->ion_hint.step++;
            hud->ion_hint.time_left = 0.5f;
            for (unsigned int i = 0; i < 2; i++) {
                if (hud->pictures[i].picture == HUD_PICTURE_ION_HINT) {
                    hud->pictures[i].button = HUD_BUTTON_ION_PRESSED;
                    break;
                }
            }
            break;
        case ION_HINT_PRESSED:
            hud->ion_hint.step = ION_HINT_CHARGING;
            hud->ion_hint.time_left = 2.5f;
            break;
        case ION_HINT_CHARGING:
            hud->ion_hint.step = ION_HINT_FIRED;
            hud->ion_hint.time_left = 0.5f;
            hud->ion_hint.charge = 0.0f;
            for (unsigned int i = 0; i < 2; i++) {
                if (hud->pictures[i].picture == HUD_PICTURE_ION_HINT) {
                    hud->pictures[i].button = HUD_BUTTON_ION_RELEASED;
                    break;
                }
            }
            break;
        }
    }
    if (hud->ion_hint.step == ION_HINT_CHARGING)
        hud->ion_hint.charge = RS_min(hud->ion_hint.charge + seconds * 0.5f, 1.0f);

    IMGextended *image = hud->RS_getImage(UI_IMAGE_ION_COLOR);

    if (image) {
        unsigned int end = (unsigned int)((1.0f - hud->ion_hint.charge) * (float)ION_RING_COLORS_END) + 1; // from here on the ring is filled

        for (unsigned int i = 1; i < ION_RING_COLORS_END; i++) {
            if (i < end)
                hud->ion_palette->colors[i] = 0;
            else
                hud->ion_palette->colors[i] = *(image->file->colors + i);
        }
    }
    return 0;
}

// Updates the hint how to move: shows the picture, and ends the hint when the player goes faster, with the right trigger, or after ten seconds.
int RS_hintMoveUpdate(UICTX *hud, float seconds)
{
    if (hud->mode == HUD_MODE_MOVE) {
        hud->move_hint.time_left -= seconds;
        if (hud->move_hint.time_left <= 0.0f) {
            hud->move_hint.time_left = 10.0f;
            hud->move_hint.count++;
            if (hud->move_hint.count > 1)
                RS_hintSetMode(hud, HUD_MODE_NONE);
            else
                RS_hintShowPicture(hud, HUD_PICTURE_MOVE, HUD_BUTTON_NONE);
        }
        if (hud->move_hint.count > 0) {
            PLAYER *player = player_manager->RS_getPlayer(hud->player);

            if (player && player->RS_getInput()->RS_getButtonAndAxis(BUTTON_FASTER, AXIS_FASTER) > 0.5f)
                RS_hintSetMode(hud, HUD_MODE_NONE);
        }
    }
    return 0;
}

// Updates the hints of all players for one frame.
void RS_hintsUpdate(UIContexts *contexts, float seconds)
{
    if (!RS_gamehubIsStopped()) {
        for (unsigned int i = 0; i < game_hud.player_count; i++)
            RS_hintsUpdatePlayer(player_hints[i], seconds);
    }
}

// Draws the hints of all players.
void RS_hintsDraw(UIContexts *contexts)
{
    if (contexts->is_on) {
        for (unsigned int i = 0; i < game_hud.player_count; i++)
            RS_hintsDrawPlayer(player_hints[i], game_hud.RS_getOpacity(i));
    }
}

// Whether a player is shown any hint.
int RS_hintsIsAnyShown(UIContexts *contexts, int player)
{
    if (!contexts->is_on)
        return 0;
    return player_hints[player]->mode ? 1 : 0;
}

// Shows a player on foot the hint that he can shoot the harpoon at an AT-AT that he stands under. part: the part of the walker that it goes to.
int RS_hintsShowTow(UIContexts *contexts, int player, int walker, int part)
{
    if (contexts->is_on) {
        UICTX *hud = player_hints[player];

        if (RS_hintSetMode(hud, HUD_MODE_TOW)) {
            TowHint *hint = hud->RS_getTowHint();

            hint->walker = walker;
            hint->part = part;
            return 1;
        }
    }
    return 0;
}

// Like RS_hintsShowTow, and marks the hint: in the end the player goes into the walker. OBJaTATAI::update asks for it for some walkers.
int RS_hintsShowTowBoarding(UIContexts *contexts, int player, int walker, int part)
{
    if (contexts->is_on) {
        UICTX *hud = player_hints[player];

        if (hud->RS_showTowHint(walker, part)) {
            hud->RS_getTowHint()->is_boarding = 1;
            return 1;
        }
    }
    return 0;
}

// Shows a player the hint that he can open or close a door.
int RS_hintsShowDoor(UIContexts *contexts, int player, int door)
{
    if (contexts->is_on) {
        UICTX *hud = player_hints[player];

        if (RS_hintSetMode(hud, HUD_MODE_DOOR)) {
            *hud->RS_getObject(HUD_MODES_DOOR) = door;
            return 1;
        }
    }
    return 0;
}

// Shows a player the hint that he can use the grappling hook at a target.
int RS_hintsShowGrapple(UIContexts *contexts, int player, int target)
{
    if (contexts->is_on) {
        UICTX *hud = player_hints[player];

        if (RS_hintSetMode(hud, HUD_MODE_GRAPPLE)) {
            hud->RS_getGrappleHint()->target = target;
            return 1;
        }
    }
    return 0;
}

// Shows a player the hint that he can use a tripod gun.
int RS_hintsShowTripod(UIContexts *contexts, int player, int gun)
{
    if (contexts->is_on) {
        UICTX *hud = player_hints[player];

        if (RS_hintSetMode(hud, HUD_MODE_TRIPOD)) {
            *hud->RS_getObject(HUD_MODES_TRIPOD) = gun;
            return 1;
        }
    }
    return 0;
}

// Shows the first player the hint for the next goal of a race.
int RS_hintsShowRaceGoal(UIContexts *contexts, const L3Dobject *goal)
{
    if (contexts->is_on) {
        UICTX *hud = player_hints[0];

        if (RS_hintSetMode(hud, HUD_MODE_RACE)) {
            hud->RS_getRaceHint()->goal = goal;
            return 1;
        }
    }
    return 0;
}

// Shows a player for some seconds the hint that now is the time to use his lightsaber.
int RS_hintsShowSaber(UIContexts *contexts, int player, float duration)
{
    if (contexts->is_on) {
        UICTX *hud = player_hints[player];

        if (RS_hintSetMode(hud, HUD_MODE_SABER)) {
            hud->RS_getSaberHint()->duration = duration;
            return 1;
        }
    }
    return 0;
}

// Shows a player the hint that he can pick up a bomb (on Ralltiir).
int RS_hintsShowBomb(UIContexts *contexts, int player, int bomb)
{
    if (contexts->is_on) {
        UICTX *hud = player_hints[player];

        if (RS_hintSetMode(hud, HUD_MODE_BOMB)) {
            *hud->RS_getObject(HUD_MODE_BOMB) = bomb;
            return 1;
        }
    }
    return 0;
}

// Shows a player the hint that he can place a detonator charge.
int RS_hintsShowDetonatorCharge(UIContexts *contexts, int player, int charge)
{
    if (contexts->is_on) {
        UICTX *hud = player_hints[player];

        if (RS_hintSetMode(hud, HUD_MODE_CHARGE)) {
            *hud->RS_getObject(HUD_MODE_CHARGE) = charge;
            return 1;
        }
    }
    return 0;
}

// Shows a player a few times that he can change to the guns of the Millennium Falcon, or to the tauntaun.
int RS_hintsShowCraftChange(UIContexts *contexts, int player, int is_falcon)
{
    if (contexts->is_on) {
        UICTX *hud = player_hints[player];

        if (RS_hintSetMode(hud, HUD_MODE_CHANGE)) {
            hud->RS_getChangeHint()->is_falcon = is_falcon;
            return 1;
        }
    }
    return 0;
}

// Shows a player the hint for an OBJfloaty that he is next to.
int RS_hintsShowFloaty(UIContexts *contexts, int player, int floaty)
{
    if (contexts->is_on) {
        UICTX *hud = player_hints[player];

        if (RS_hintSetMode(hud, HUD_MODE_FLOATY)) {
            *hud->RS_getObject(HUD_MODE_FLOATY) = floaty;
            return 1;
        }
    }
    return 0;
}

// Shows a player the hint that he has to fly around the walker that his tow cable is tied to.
int RS_hintsShowCircleWalker(UIContexts *contexts, int player)
{
    int result;

    if (contexts->is_on)
        result = RS_hintSetMode(player_hints[player], HUD_MODE_TOW_WALKER);
    else
        result = 0;
    return result;
}

// Gets the hint ready how to leave a tripod gun. RS_tripodGunMount calls it when a player has climbed on one.
int RS_hintsShowLeaveTripod(UIContexts *contexts, int player)
{
    int result;

    if (contexts->is_on)
        result = RS_hintSetMode(player_hints[player], HUD_MODE_LEAVE);
    else
        result = 0;
    return result;
}

// Shows a player the hint that he can bump into the one next to him with his bike. The pictures for the two sides are mirrored.
int RS_hintsShowBump(UIContexts *contexts, int player, int is_negative_side)
{
    if (!contexts->is_on)
        return 0;
    return RS_hintSetMode(player_hints[player], is_negative_side ? HUD_MODE_BUMP : HUD_MODE_BUMP_MIRRORED);
}

// Shows a player how an ion cannon is charged.
int RS_hintsShowIonCharge(UIContexts *contexts, int player)
{
    int result;

    if (contexts->is_on)
        result = RS_hintSetMode(player_hints[player], HUD_MODE_ION_HINT);
    else
        result = 0;
    return result;
}

// Shows a player the hint how to move, if its texture is loaded.
int RS_hintsShowMove(UIContexts *contexts, int player)
{
    int result;

    if (!contexts->is_on)
        result = 0;
    else if (RS_textureFind("cSymMoveR", 0))
        result = RS_hintSetMode(player_hints[player], HUD_MODE_MOVE);
    else
        result = 0;
    return result;
}

// Shows a player the hint how to move at once.
int RS_hintsShowMoveNow(UIContexts *contexts, int player)
{
    if (contexts->is_on) {
        UICTX *hud = player_hints[player];

        if (RS_hintSetMode(hud, HUD_MODE_MOVE)) {
            hud->RS_getMoveHint()->time_left = 0.0f;
            return 1;
        }
    }
    return 0;
}

// Takes the hint of the harpoon for a walker away again, but not from when the player takes the harpoon until he has thrown the grenade or goes in.
int RS_hintsHideTow(UIContexts *contexts, int player, int walker)
{
    if (contexts->is_on) {
        UICTX *hud = player_hints[player];
        TowHint *hint = hud->RS_getTowHint();

        if (hint && hint->walker == walker) {
            if (hud->mode != HUD_MODE_TOW && hud->mode != HUD_MODE_TOW_BOARD && hud->mode != HUD_MODE_TOW_THROWN && hint->walker != NO_HANDLE)
                return 0;
            return RS_hintSetMode(hud, HUD_MODE_NONE);
        }
    }
    return 0;
}

// Takes the hint for a door away again.
int RS_hintsHideDoor(UIContexts *contexts, int player, int door)
{
    if (contexts->is_on) {
        UICTX *hud = player_hints[player];

        int *object = hud->RS_getObject(HUD_MODES_DOOR);

        if (object && *object == door)
            return RS_hintSetMode(hud, HUD_MODE_NONE);
    }
    return 0;
}

// Takes the hint for a target of the grappling hook away again.
int RS_hintsHideGrapple(UIContexts *contexts, int player, int target)
{
    if (contexts->is_on) {
        UICTX *hud = player_hints[player];

        GrappleHint *hint = hud->RS_getGrappleHint();

        if (hint && hint->target == target)
            return RS_hintSetMode(hud, HUD_MODE_NONE);
    }
    return 0;
}

// Takes the hint for a tripod gun away again.
int RS_hintsHideTripod(UIContexts *contexts, int player, int gun)
{
    if (contexts->is_on) {
        UICTX *hud = player_hints[player];

        int *object = hud->RS_getObject(HUD_MODES_TRIPOD);

        if (object && *object == gun)
            return RS_hintSetMode(hud, HUD_MODE_NONE);
    }
    return 0;
}

// Takes the lightsaber hint away again.
int RS_hintsHideSaber(UIContexts *contexts, int player)
{
    if (!contexts->is_on)
        return 0;

    UICTX *hud = player_hints[player];

    return hud->RS_getSaberHint() ? RS_hintSetMode(hud, HUD_MODE_NONE) : 0;
}

// Takes the hint for a bomb away again.
int RS_hintsHideBomb(UIContexts *contexts, int player, int bomb)
{
    if (contexts->is_on) {
        UICTX *hud = player_hints[player];

        int *object = hud->RS_getObject(HUD_MODE_BOMB);

        if (object && *object == bomb)
            return RS_hintSetMode(hud, HUD_MODE_NONE);
    }
    return 0;
}

// Takes the hint for a detonator charge away again.
int RS_hintsHideDetonatorCharge(UIContexts *contexts, int player, int charge)
{
    if (contexts->is_on) {
        UICTX *hud = player_hints[player];

        int *object = hud->RS_getObject(HUD_MODE_CHARGE);

        if (object && *object == charge)
            return RS_hintSetMode(hud, HUD_MODE_NONE);
    }
    return 0;
}

// Takes the hint for an OBJfloaty away again.
int RS_hintsHideFloaty(UIContexts *contexts, int player, int floaty)
{
    if (contexts->is_on) {
        UICTX *hud = player_hints[player];

        int *object = hud->RS_getObject(HUD_MODE_FLOATY);

        if (object && *object == floaty)
            return RS_hintSetMode(hud, HUD_MODE_NONE);
    }
    return 0;
}

// Takes the hint away again that tells a player to fly around the walker.
int RS_hintsHideCircleWalker(UIContexts *contexts, int player)
{
    if (!contexts->is_on)
        return 0;

    UICTX *hud = player_hints[player];

    return RS_hintModesBelongTogether(hud, HUD_MODE_TOW_WALKER, hud->mode) ? RS_hintSetMode(hud, HUD_MODE_NONE) : 0;
}

// Ends the hint of RS_hintsShowLeaveTripod.
int RS_hintsHideLeaveTripod(UIContexts *contexts, int player)
{
    if (!contexts->is_on)
        return 0;

    UICTX *hud = player_hints[player];

    return RS_hintModesBelongTogether(hud, HUD_MODE_LEAVE, hud->mode) ? RS_hintSetMode(hud, HUD_MODE_NONE) : 0;
}

// Takes the hint away again that a player can bump into the one next to him.
int RS_hintsHideBump(UIContexts *contexts, int player)
{
    if (!contexts->is_on)
        return 0;

    UICTX *hud = player_hints[player];

    return RS_hintModesBelongTogether(hud, HUD_MODES_BUMP, hud->mode) ? RS_hintSetMode(hud, HUD_MODE_NONE) : 0;
}

// Takes the hint how to move away again.
int RS_hintsHideMove(UIContexts *contexts, int player)
{
    if (!contexts->is_on)
        return 0;

    UICTX *hud = player_hints[player];

    return RS_hintModesBelongTogether(hud, HUD_MODE_MOVE, hud->mode) ? RS_hintSetMode(hud, HUD_MODE_NONE) : 0;
}

// Sets everything in a player's hints: no pictures, no mode, and the glow of the button.
void RS_hintsInitPlayer(UICTX *hud, unsigned char player)
{
    hud->player = player;
    lbl_800A2F58 = 1;
    if (game_hud.player_count <= 1)
        hud->layout = 0;
    else
        hud->layout = player + 1;
    for (unsigned int i = 0; i < 6; i++) {
        hud->pictures[i].picture = HUD_PICTURE_NONE;
        hud->pictures[i].opacity = 0.0f;
    }
    hud->glow_button = HUD_PICTURE_BOMB; // no button: the glow is made anew for the first one

    HudGlow *glow = &hud->glow;

    glow->color = hint_glow_color;
    glow->blur = 1.0f;
    glow->blur_count = 20;
    RS_hudGlowSetAlphaRange(glow, 70, 140);
    hud->mode = HUD_MODE_NONE;
    hud->is_c_stick_pushed = 0;
    hud->c_stick_step = 0;
    hud->c_stick_time = 0.0f;
    RS_memClear(hud->image_numbers, sizeof hud->image_numbers);
    hud->image_count = 0;
    hud->ion_palette = 0;
}

// Frees the pictures of a player's hints.
void RS_hintsFreePlayer(UICTX *hud)
{
    if (hud->ion_palette)
        delete hud->ion_palette;
    for (unsigned int i = 0; i < hud->image_count; i++)
        RS_imageFree(&hud->images[i]);
    hud->image_count = 0;
}

// Whether one of two modes of UICTX belongs to the other.
int RS_hintModesBelongTogether(UICTX *hud, int mode, int other)
{
    if (RS_hintModeIsInGroup(mode, other))
        return 1;
    return RS_hintModeIsInGroup(other, mode);
}

// A player can use a tripod gun: shows its picture, and the C stick, when the mode of the hints changes to that. Not while he sees the hint for the
// grappling hook. RS_hintsShowTripod sets the object afterwards.
int RS_hintTripodOnModeChange(UICTX *hud, int old_mode, int mode)
{
    if (mode == HUD_MODE_TRIPOD && hud->RS_belongsTo(hud->mode, HUD_MODES_GRAPPLE))
        return HUD_CHANGE_ENDED;
    if (hud->RS_belongsTo(hud->mode, HUD_MODES_TRIPOD) && !hud->RS_belongsTo(mode, HUD_MODES_TRIPOD)) {
        // it ends
    }
    if (mode == HUD_MODE_TRIPOD) {
        hud->object = NO_HANDLE;
        RS_hintShowPicture(hud, HUD_PICTURE_TRIPOD, HUD_BUTTON_C);
    }
    return HUD_CHANGE_ALLOWED;
}

// A race begins: clears what the hints keep for it, when their mode changes to that.
int RS_hintRaceOnModeChange(UICTX *hud, int old_mode, int mode)
{
    if (mode == HUD_MODE_RACE) {
        if (hud->mode == HUD_MODE_RACE)
            return HUD_CHANGE_ENDED;
        hud->race_hint.goal = 0;
        hud->race_hint.longest_distance = -1.0f;
        for (unsigned int i = 0; i < 2; i++) {
            hud->race_hint.distances[i] = 1.0f;
            hud->race_hint.number_scales[i] = 0.4f;
            hud->race_hint.ranking[i] = i;
        }
    }
    return HUD_CHANGE_ALLOWED;
}

// Now is the time to use the lightsaber: shows its picture, with one of two buttons, when the mode of the hints changes to that.
int RS_hintSaberOnModeChange(UICTX *hud, int old_mode, int mode)
{
    switch (mode) {
    case HUD_MODE_SABER:
        hud->saber_hint.age = 0.0f;
        RS_hintShowPicture(hud, HUD_PICTURE_SABER, HUD_BUTTON_A);
        break;
    case HUD_MODE_SABER_B:
        hud->saber_hint.age = 0.0f;
        RS_hintShowPicture(hud, HUD_PICTURE_SABER, HUD_BUTTON_B);
        break;
    }
    return HUD_CHANGE_ALLOWED;
}

// The player can pick up a bomb: shows its picture, when the mode of the hints changes to that.
int RS_hintBombOnModeChange(UICTX *hud, int old_mode, int mode)
{
    if (mode == HUD_MODE_BOMB) {
        hud->object = NO_HANDLE;
        RS_hintShowPicture(hud, HUD_PICTURE_BOMB, HUD_BUTTON_B);
    }
    return HUD_CHANGE_ALLOWED;
}

// The player can place a detonator charge: shows its picture, when the mode of the hints changes to that.
int RS_hintDetonatorChargeOnModeChange(UICTX *hud, int old_mode, int mode)
{
    if (mode == HUD_MODE_CHARGE) {
        hud->object = NO_HANDLE;
        RS_hintShowPicture(hud, HUD_PICTURE_CHARGE, HUD_BUTTON_C);
    }
    return HUD_CHANGE_ALLOWED;
}

// Updates the hint for a detonator charge: when the player pushes the C stick, the charge is placed and the hint ends.
int RS_hintDetonatorChargeUpdate(UICTX *hud, float seconds)
{
    if (hud->mode == HUD_MODE_CHARGE && RS_hintIsCStickPushed(hud)) {
        R3Object *object = RS_handleToObject(hud->object);

        if (object) {
            OBJdetonatorChargeAI *charge = dynamic_cast<OBJdetonatorChargeAI *>(object);

            if (charge) {
                charge->RS_place();
                RS_eventTurnOnAtObject(*object, "endorhan_charge_beep");
            }
        }
        RS_hintSetMode(hud, HUD_MODE_NONE);
    }
    return 0;
}

// Whether a player has just pushed the C stick to a side. Once for each time.
int RS_hintIsCStickPushed(UICTX *hud)
{
    PLAYER *player = player_manager->RS_getPlayer(hud->player);

    if (player) {
        float x = RS_abs(player->RS_getInput()->axes[PAD_C_STICK_X]);
        float y = RS_abs(player->RS_getInput()->axes[PAD_C_STICK_Y]);

        if ((x > y ? x : y) >= 0.75f) {
            if (!hud->is_c_stick_pushed) {
                hud->is_c_stick_pushed = 1;
                return 1;
            }
        } else {
            hud->is_c_stick_pushed = 0;
        }
    }
    return 0;
}

// The player can change to the guns of the Falcon or to the tauntaun: gets the hint ready, when the mode of the hints changes to that. RS_hintCraftChangeUpdate
// shows the picture.
int RS_hintCraftChangeOnModeChange(UICTX *hud, int old_mode, int mode)
{
    if (mode == HUD_MODE_CHANGE) {
        hud->change_hint.is_falcon = 0;
        hud->change_hint.time = 0.0f;
        hud->change_hint.count = 0;
    }
    return HUD_CHANGE_ALLOWED;
}

// Updates the hint that the player can change to the guns of the Falcon or to the tauntaun: every half second the picture comes or goes, three times.
int RS_hintCraftChangeUpdate(UICTX *hud, float seconds)
{
    if (hud->mode == HUD_MODE_CHANGE) {
        hud->change_hint.time += seconds;
        if (hud->change_hint.time >= 0.5) {
            hud->change_hint.time = 0.0f;
            hud->change_hint.count++;
            if (hud->change_hint.count > 5)
                RS_hintSetMode(hud, HUD_MODE_NONE);
            else if (hud->change_hint.is_falcon)
                RS_hintShowPicture(hud, hud->change_hint.count & 1 ? HUD_PICTURE_FALCON_GUN : HUD_PICTURE_NONE, HUD_BUTTON_C);
            else
                RS_hintShowPicture(hud, hud->change_hint.count & 1 ? HUD_PICTURE_TAUNTAUN : HUD_PICTURE_NONE, HUD_BUTTON_C);
        }
    }
    return 0;
}

// The player can lift an object with the Force: shows the same picture as for a detonator charge, when the mode of the hints changes to that.
int RS_hintFloatyOnModeChange(UICTX *hud, int old_mode, int mode)
{
    if (mode == HUD_MODE_FLOATY) {
        hud->object = NO_HANDLE;
        RS_hintShowPicture(hud, HUD_PICTURE_CHARGE, HUD_BUTTON_B);
    }
    return HUD_CHANGE_ALLOWED;
}

// The player should fly around the walker that his tow cable is tied to: shows the picture, when the mode of the hints changes to that.
int RS_hintCircleWalkerOnModeChange(UICTX *hud, int old_mode, int mode)
{
    if (mode == HUD_MODE_TOW_WALKER)
        RS_hintShowPicture(hud, HUD_PICTURE_TOW_ATAT, HUD_BUTTON_B);
    return HUD_CHANGE_ALLOWED;
}

// The player has climbed on a tripod gun: shows how he can leave it, when the mode of the hints changes to that.
int RS_hintLeaveTripodOnModeChange(UICTX *hud, int old_mode, int mode)
{
    if (mode == HUD_MODE_LEAVE) {
        hud->leave_hint.delay = 1.0f;
        hud->leave_hint.idle_time = 0.0f;
        hud->leave_hint.is_shown = true;
        RS_hintShowPicture(hud, HUD_PICTURE_LEAVE, HUD_BUTTON_B);
    }
    return HUD_CHANGE_ALLOWED;
}

// The player can bump into the one next to him: shows the picture for that side, when the mode of the hints changes to that.
int RS_hintBumpOnModeChange(UICTX *hud, int old_mode, int mode)
{
    switch (mode) {
    case HUD_MODE_BUMP:
        RS_hintShowPicture(hud, HUD_PICTURE_BUMP, HUD_BUTTON_B);
        break;
    case HUD_MODE_BUMP_MIRRORED:
        RS_hintShowPicture(hud, HUD_PICTURE_BUMP_MIRRORED, HUD_BUTTON_B);
        break;
    }
    return HUD_CHANGE_ALLOWED;
}

// How to move: gets the hint ready, when the mode of the hints changes to that. RS_hintMoveUpdate shows the picture a second later.
int RS_hintMoveOnModeChange(UICTX *hud, int old_mode, int mode)
{
    if (mode == HUD_MODE_MOVE) {
        hud->move_hint.count = 0;
        hud->move_hint.time_left = 1.0f;
    }
    return HUD_CHANGE_ALLOWED;
}

// No hint any more: fades out both pictures, when the mode of the hints changes to that.
int RS_hintNoneOnModeChange(UICTX *hud, int old_mode, int mode)
{
    RS_hintShowPicture(hud, HUD_PICTURE_NONE, HUD_BUTTON_A);
    RS_hintShowPicture(hud, HUD_PICTURE_NONE, HUD_BUTTON_B);
    return HUD_CHANGE_ALLOWED;
}
