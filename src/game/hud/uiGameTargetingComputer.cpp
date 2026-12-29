#include "audio/events.h"
#include "globals.h"
#include "graphics/image.h"
#include "graphics/rendering.h"
#include "graphics/view.h"
#include "graphics/viewport.h"
#include "hud/hud.h"
#include "hud/pause_memory.h"
#include "hud/target_computer.h"
#include "hud/target_display.h"
#include "math_asm.h"
#include "models/model.h"
#include "objects/object.h"
#include "objects/object_table.h"
#include "player/player.h"
#include "player/stats.h"
#include "player_craft/cockpit.h"
#include "shading/texture_priority.h"
#include "system/memory_heap.h"
#include "vehicles/speeder_bike.h"

// The targeting displays, which are off until RS_targetDisplaysInit turns them on, and how large their models are.
TargetDisplaySwitch target_display_switch;

Vec3 target_display_model_scales[3] = {
    VEC3(0.99f, 0.99f, 0.99f),
    VEC3(1.4f, 1.1f, 1.1f),
    VEC3(1.19f, 1.19f, 1.0f),
};

inline void RS_setTargetDisplayMode(int player, int mode)
{
    target_displays.displays[player].mode = mode;
}

// Turns the targeting displays on: gives them their first values, makes a view for each player, and the palettes for their pictures.
void RS_targetDisplaysInit(TargetDisplaySwitch *displays)
{
    unsigned int i;

    displays->is_on = 1;
    target_displays.model = 0;
    target_displays.is_binoculars = 0;
    for (i = 0; i < 2; i++)
        target_displays.displays[i].view = 0;

    target_displays.clip = 0;
    for (i = 0; i < 4; i++) {
        target_displays.move_speeds[i] = 1.0f;
        target_displays.move_left[i] = 0.0f;
        target_displays.move_starts[i] = RS_randFloatMax(1.0f);
        target_displays.move_ends[i] = 0.0f;
    }

    for (i = 0; i < RS_viewGetCount(); i++) {
        RS_transformReset(&target_displays.displays[i].transform);
        Mtx43ToMtxScaled(&target_displays.displays[i].transform, target_displays.displays[i].matrix);
        RS_setTargetDisplayMode(i, TARGET_DISPLAY_OFF);
        target_displays.displays[i].is_place_unknown = 1;
        target_displays.displays[i].is_on = 0;
        target_displays.displays[i].unk_8 = 0;
        target_displays.displays[i].frame = -1;
        target_displays.displays[i].is_green = 0;
        target_displays.displays[i].turns_around_x = 0;
        target_displays.displays[i].is_part = 0;
        target_displays.displays[i].corner_parts[0] = target_displays.displays[i].corner_parts[1] = target_displays.displays[i].corner_parts[2] =
            target_displays.displays[i].corner_parts[3] = 0;
        target_displays.displays[i].is_part_of_object = 0;
        target_displays.displays[i].has_bomb_place = 0;
        target_displays.displays[i].camera_height = 1.0f;
        target_displays.displays[i].is_locking = 0;
        target_displays.displays[i].bomb_offset.RS_clear();
        target_displays.displays[i].view = RS_viewAllocSecondary(i);
        RS_viewportCopy(target_displays.displays[i].view->viewport, RS_viewGet(i)->viewport);
        if (RS_viewGetCount() == 1) {
            RS_viewportSetRect(target_displays.displays[i].view->viewport, target_displays.displays[i].view->viewport->RS_getX(),
                target_displays.displays[i].view->viewport->RS_getY(), 424, 272, 0);
        } else if (RS_viewGetCount() == 2) {
            RS_viewportSetRect(target_displays.displays[i].view->viewport, target_displays.displays[i].view->viewport->RS_getX() + 1 & ~1,
                target_displays.displays[i].view->viewport->RS_getY() + 1 & ~1, 376, 188, 0);
        }
    }

    target_display_model_places[0].RS_set(0.167f, 0.03f, 0.24f);
    target_display_model_places[1].RS_set(0.227f, -0.0033f, 0.24f);
    target_display_model_places[2].RS_set(0.188f, 0.009f, 0.24f);
    target_displays.model_kind = game_hud.player_count == 1 ? 0 : 1;

    target_displays.blinks[0].time_left = target_displays.blinks[1].time_left = target_displays.blinks[2].time_left = 0.0f;
    target_displays.blinks[0].durations[0] = target_displays.blinks[1].durations[0] = target_displays.blinks[2].durations[0] = 0.5f;
    target_displays.blinks[0].durations[1] = target_displays.blinks[1].durations[1] = target_displays.blinks[2].durations[1] = 0.5f;
    target_displays.blinks[0].is_own_color = target_displays.blinks[1].is_own_color = target_displays.blinks[2].is_own_color = 0;
    target_displays.blinks[0].other_color = TARGET_CRITICAL;
    target_displays.blinks[0].color = TARGET_CRITICAL_BLINK;
    target_displays.blinks[1].other_color = TARGET_ENEMY;
    target_displays.blinks[1].color = TARGET_ENEMY_BLINK;
    target_displays.blinks[2].other_color = TARGET_FRIENDLY;
    target_displays.blinks[2].color = TARGET_FRIENDLY_BLINK;

    target_displays.pictures = (TargetDisplayPictures *)RS_memAlloc(
        sizeof(TargetDisplayPictures), MEMORY_FLAG_UNUSED_4 | MEMORY_FLAG_PHYSICAL | MEMORY_FLAG_CLEAR);
    RS_targetDisplaysMakePalettes();
    GXInitTlutObj(&target_displays.pictures->palette_objects[0], target_displays.pictures->palettes[0], GX_TL_RGB5A3, TARGET_PALETTE_SIZE);
    GXInitTlutObj(&target_displays.pictures->palette_objects[1], target_displays.pictures->palettes[1], GX_TL_RGB5A3, TARGET_PALETTE_SIZE);
}

// Turns the targeting displays off: removes their views, their model and their pictures.
void RS_targetDisplaysFree(TargetDisplaySwitch *displays)
{
    if (!displays->is_on)
        return;
    int j;

    for (j = 1; j >= 0; j--) {
        if (target_displays.displays[j].view) {
            RS_viewFreeSecondary(target_displays.displays[j].view);
            target_displays.displays[j].view = 0;
        }
    }
    if (target_displays.model)
        RS_modelInstanceRemove(target_displays.model);
    target_displays.model = 0;
    target_displays.clip = 0;
    for (int i = 0; i < 2; i++) {
        for (j = 0; j < 3; j++)
            RS_textureCacheRemoveTexture(&target_displays.pictures->textures[i][j]);
    }
    if (target_displays.pictures->pixels) {
        RS_gfxFifoGiveBackMemory(target_displays.pictures->pixels);
        target_displays.pictures->pixels = 0;
    }
    RS_memFree(target_displays.pictures);
    target_displays.pictures = 0;
    displays->is_on = 0;
}

// Updates the targeting displays: they come up or go away, their colors blink, and four values that parts of the
// binoculars follow change, three of them at random.
void RS_targetDisplaysUpdate(TargetDisplaySwitch *displays, float seconds)
{
    unsigned int i;

    for (i = 0; i < 2; i++) {
        if (target_displays.displays[i].mode != TARGET_DISPLAY_OFF) {
            if (target_displays.displays[i].turn > 0.0f) {
                if ((target_displays.displays[i].turn -= seconds * 4.0f) < 0.0f)
                    target_displays.displays[i].turn = 0.0f;
            } else if (target_displays.displays[i].turn < 0.0f) {
                if ((target_displays.displays[i].turn -= seconds * 4.0f) < -1.0f) {
                    target_displays.displays[i].turn = 0.0f;
                    target_displays.displays[i].mode = TARGET_DISPLAY_OFF;
                }
            } else {
                RS_statsAddTargetingTime(&level_stats, i);
            }
            if (!player_manager->RS_getPlayer(i)->RS_isInCockpitView())
                RS_targetDisplayTurnOff(displays, i, 1);
        }
        target_displays.displays[i].is_on = 0;
        if (target_displays.displays[i].mode != TARGET_DISPLAY_OFF)
            target_displays.displays[i].is_on = 1;
        if (target_displays.displays[i].is_part && player_manager->RS_getCraft(i) && player_manager->entries[i].player->RS_isInCockpitView()
            && player_manager->RS_getCraft(i)->cockpit && player_manager->RS_getCraft(i)->cockpit->model_handle)
            target_displays.displays[i].is_on = 1;
        if (target_displays.displays[i].is_part && player_manager->entries[i].player && target_displays.displays[i].is_part_of_object)
            target_displays.displays[i].is_on = 1;
    }

    for (i = 0; i < 3; i++) {
        target_displays.blinks[i].time_left -= seconds;
        if (target_displays.blinks[i].time_left <= 0.0f) {
            target_displays.blinks[i].is_own_color = !target_displays.blinks[i].is_own_color;
            target_displays.blinks[i].time_left += target_displays.blinks[i].durations[target_displays.blinks[i].is_own_color ? 1 : 0];
            RS_targetDisplaysSetPaletteColor(target_displays.blinks[i].other_color, target_displays.blinks[i].color,
                                             target_displays.blinks[i].is_own_color ? 1 : 0);
        }
    }

    if (target_displays.model && target_displays.clip && target_displays.is_binoculars) {
        for (i = 0; i < 4; i++) {
            target_displays.move_left[i] -= target_displays.move_speeds[i] * seconds;
            if (target_displays.move_left[i] <= 0.0f) {
                target_displays.move_starts[i] = target_displays.move_ends[i];
                if (i == 2) { // always the same movement
                    target_displays.move_starts[i] = 0.0f;
                    target_displays.move_ends[i] = 1.5f;
                    target_displays.move_speeds[i] = 1.0f;
                } else if (RS_randIntMax(100) > 70) {
                    target_displays.move_speeds[i] = RS_randFloatMax(1.0f) + 1.0f;
                } else {
                    target_displays.move_ends[i] = RS_randFloatMax(2.0f) - 1.0f;
                    if (target_displays.move_ends[i] == target_displays.move_starts[i])
                        target_displays.move_ends[i] = RS_remainder(target_displays.move_starts[i] + 1.0f, 1.0f);

                    target_displays.move_speeds[i] = (i == 3 ? 1.0f : 1.5f) / RS_abs(target_displays.move_starts[i] - target_displays.move_ends[i]);
                }
                target_displays.move_left[i] = 1.0f;
            }
            // 0 to 2, slow at both ends
            float part = RS_cos(target_displays.move_left[i] * 3.1415927f) + 1.0f;

            RS_modelInstanceSetPartValue(target_displays.model, i + 4,
                target_displays.move_starts[i] + (target_displays.move_ends[i] - target_displays.move_starts[i]) * part * 0.5f, 0);
        }
        RS_modelInstanceSetTrackFrame(target_displays.model, 0, 0.0f);
        RS_modelInstanceUpdatePose(target_displays.model);
    }
    RS_targetDisplaysUpdatePictures();
}

// Starts to turn a player's targeting display on, or off with TARGET_DISPLAY_OFF. Returns 0 if it can't: the displays are off, or his is a part of
// another model.
int RS_targetDisplaySetMode(TargetDisplaySwitch *displays, int player, int mode)
{
    if (!displays->is_on || target_displays.displays[player].is_part)
        return 0;
    if (target_displays.displays[player].mode != TARGET_DISPLAY_OFF) {
        if (target_displays.displays[player].is_locking && !target_displays.is_binoculars)
            RS_targetCompClearLocks(&target_computer_switch, player);
        if (mode == TARGET_DISPLAY_OFF) {
            RS_eventPlay("targeting_computer_off");
            if (target_displays.displays[player].turn == 0.0f)
                target_displays.displays[player].turn = -0.01f;
            else if (target_displays.displays[player].turn > 0.0f)
                target_displays.displays[player].turn = -target_displays.displays[player].turn;
            return 1;
        } else {
            target_displays.displays[player].mode = mode;
            if (target_displays.displays[player].turn < 0.0f)
                target_displays.displays[player].turn = -target_displays.displays[player].turn;
            return 1;
        }
    }
    if (mode == TARGET_DISPLAY_OFF)
        return 1;

    target_displays.displays[player].mode = mode;
    target_displays.displays[player].turn = 1.0f;
    target_displays.is_binoculars = player_manager->RS_getPlayer(player)->is_on_foot == 1;
    if (dynamic_cast<PLAYERcraftBikeBase *>(player_manager->RS_getPlayer(player)))
        target_displays.is_binoculars = 1;
    if (player_manager->RS_getPlayer(player)->type == PLAYER::PLAYER_TYPE_ATAT_GUN) {
        target_displays.is_binoculars = 1;
        target_displays.displays[player].is_green = 1;
        target_displays.displays[player].turns_around_x = 1;
    }
    TargetDisplays *all_displays = &target_displays;
    int kind;

    if (all_displays->is_binoculars)
        kind = 2;
    else
        kind = game_hud.player_count == 1 ? 0 : 1;
    all_displays->model_kind = kind;
    RS_eventPlay("targeting_computer_on");
    if (mode == TARGET_DISPLAY_COMPUTER)
        RS_statsCountTargeting(&level_stats, player);
    int is_on = target_displays.displays[player].mode != TARGET_DISPLAY_OFF ? 1 : 0;

    return is_on;
}

// Draws a player's targeting display: its picture and, if it is a model of its own, that.
void RS_targetDisplayDraw(TargetDisplaySwitch *displays, int player)
{
    RS_shadingResetMaterial(shading_state);
    if (!displays->is_on)
        return;
    if (!target_displays.displays[player].is_on)
        return;
    RS_targetDisplayUpdatePlace(player);
    if (target_displays.displays[player].is_place_unknown)
        return;
    if (target_displays.displays[player].mode == TARGET_DISPLAY_COMPUTER || target_displays.displays[player].is_part) {
        RS_targetDisplayDrawComputerPicture(player);
    } else if (target_displays.displays[player].mode == TARGET_DISPLAY_BOMBS) {
        RS_targetDisplayDrawBombPicture(player);
    }
    RS_targetCompDrawInBox(&target_computer_switch, player);
    if (!target_displays.displays[player].is_part)
        RS_modelInstanceDrawAt(target_displays.model, 0, target_displays.displays[player].matrix,
                               &target_displays.displays[player].transform.position,
                               0x400 | INSTANCE_FLAG_AT_ONCE | INSTANCE_FLAG_IN_VIEW);
}

// Works out once in each frame where a player's targeting display is: the places of its four corners from the camera, and on the screen. The
// display is a part of the model of the cockpit (or of the gun that the player is at), or a model of its own that swings into the picture.
void RS_targetDisplayUpdatePlace(int player)
{
    unsigned int number = RS_gamehubGetFrame(); // of the frame, later of a corner

    if (number == target_displays.displays[player].frame)
        return;
    target_displays.displays[player].frame = number;

    ViewCamera *camera;
    Matrix34 part;
    Matrix34 object_matrix;
    int parts[4]; // of the model of the display: its corners
    Vec3 place;
    Vec4 screen;
    float (*matrix)[4]; // where the model is
    int model;

    target_displays.displays[player].is_place_unknown = 0;
    camera = current_view->camera;
    if (target_displays.displays[player].is_part) {
        if (target_displays.displays[player].is_part_of_object) {
            if (!player_manager->RS_getPlayer(player)) {
                target_displays.displays[player].is_place_unknown = 1;
                return;
            }

            R3Object *object = player_manager->RS_getPlayer(player)->RS_getObject();

            Mtx43ToMtxScaled(&object->transform, object_matrix);
            model = object->model_handle;
        } else {
            PLAYERcockpit *cockpit;
            PLAYERinfo *info = player_manager->RS_getInfo(player);

            if (!info->player || !(cockpit = info->player_craft->cockpit) || !(model = cockpit->model_handle)) {
                target_displays.displays[player].is_place_unknown = 1;
                return;
            }
            Mtx43ToMtxScaled(&cockpit->transform, object_matrix);
        }
        matrix = object_matrix;
        // From the camera
        fn_8003ED90(matrix, -camera->draw_position.u.values[0], -camera->draw_position.u.values[1], -camera->draw_position.u.values[2]);
        for (number = 0; number < 4; number++) {
            RS_modelInstanceGetPartMatrix(part, model, matrix, target_displays.displays[player].corner_parts[number]);
            target_displays.displays[player].corner_places[number].RS_set(part[0][3], part[1][3], part[2][3]);
        }
    } else {
        if (!target_displays.model) {
            target_displays.displays[player].is_place_unknown = 1;
            return;
        }

        Transform *transform = &target_displays.displays[player].transform;

        // It turns with the camera, and hangs in front of it.
        transform->rotation[2] = camera->forward[0];
        transform->rotation[1] = camera->up[0];
        transform->rotation[0] = camera->side[0];
        if (target_displays.displays[player].turn != 0.0f) {
            if (target_displays.displays[player].turns_around_x) {
                transform->position.RS_setScaled(transform->rotation[1],
                    RS_sin(RS_abs(target_displays.displays[player].turn) * 1.5707964f) * 0.4f + target_display_model_places[target_displays.model_kind].u.values[1]);
                RS_mtxRotateLocalAxisDeg(transform, 0, RS_sin(RS_abs(target_displays.displays[player].turn) * 1.5707964f) * 30.0f);
            } else {
                transform->position.RS_setScaled(transform->rotation[0],
                    RS_sin(RS_abs(target_displays.displays[player].turn) * 1.5707964f) * 0.4f + target_display_model_places[target_displays.model_kind].u.values[0]);
                RS_mtxRotateLocalAxisDeg(transform, 1, RS_sin(RS_abs(target_displays.displays[player].turn) * 1.5707964f) * 30.0f);
            }
        } else {
            transform->position.RS_setScaled(transform->rotation[0], target_display_model_places[target_displays.model_kind].u.values[0]);
        }
        transform->position.RS_addScaled(transform->rotation[1], target_display_model_places[target_displays.model_kind].u.values[1]);
        transform->position.RS_addScaled(transform->rotation[2], target_display_model_places[target_displays.model_kind].u.values[2]);
        matrix = target_displays.displays[player].matrix;
        RS_mtxFromTransformScaledXyz(transform, matrix, &target_display_model_scales[target_displays.model_kind]);

        model = target_displays.model;
        parts[0] = 0;
        parts[1] = 1;
        parts[2] = 2;
        parts[3] = 3;
        for (number = 0; number < 4; number++) {
            RS_modelInstanceGetPartMatrix(part, model, matrix, parts[number]);
            target_displays.displays[player].corner_places[number].RS_set(part[0][3], part[1][3], part[2][3]);
        }
    }

    for (number = 0; number < 4; number++) {
        fn_8003E8E0(&place, camera->view_matrix[0], &target_displays.displays[player].corner_places[number]);
        RS_mtx44MultVec3(&screen, camera->projection, &place);
        if (screen.w == 0.0f) {
            target_displays.displays[player].is_place_unknown = 1;
        } else {
            float scale = 1.0f / screen.w;

            target_displays.displays[player].corners[number].values[0] = screen.x * scale;
            target_displays.displays[player].corners[number].values[1] = screen.y * scale;
        }
    }
    if (target_displays.displays[player].corners[0].values[0] > 1.0f || target_displays.displays[player].corners[1].values[0] < -1.0f)
        target_displays.displays[player].is_place_unknown = 1;
}

// Gets the camera ready that shows from above where a bomb would fall, for the targeting display of a player. Returns its view, or 0 while the
// display doesn't show that.
View *RS_hudPreView(TargetDisplaySwitch *displays, int player)
{
    if (!displays->is_on || !RS_targetDisplayShowsPicture(player, 1) || target_displays.displays[player].mode != TARGET_DISPLAY_BOMBS)
        return 0;

    const Transform *place = player_manager->RS_getPlayer(player)->RS_getTransform();
    Transform transform;
    Matrix34 matrix;

    RS_transformReset(&transform);
    if (target_displays.displays[player].has_bomb_place) {
        target_displays.displays[player].bomb_offset.RS_setDifference(target_displays.displays[player].bomb_place, place->position);
        transform.position = target_displays.displays[player].bomb_place;
    } else {
        transform.position.RS_setSum(place->position, target_displays.displays[player].bomb_offset);
    }
    RS_vec3RemoveAxis(&transform.rotation[2], &target_displays.displays[player].bomb_offset, &y_vector);
    if (RS_vec3Normalize(&transform.rotation[2]) < 0.00001f) {
        RS_vec3RemoveAxis(&transform.rotation[2], &place->rotation[2], &y_vector);
        RS_vec3Normalize(&transform.rotation[2]);
    }
    transform.rotation[1] = y_vector;
    RS_vec3Cross(&transform.rotation[0], &transform.rotation[1], &transform.rotation[2]);
    RS_transformStraighten(&transform);
    transform.position.u.values[1] = target_displays.displays[player].camera_height * 200.0f + place->position.u.values[1];
    RS_mtxRotateLocalAxisDeg(&transform, 0, 90.0f);
    Mtx43ToMtxScaled(&transform, matrix);
    RS_cameraSetMatrix(target_displays.displays[player].view->camera, matrix);
    return target_displays.displays[player].view;
}

// Works out the two palettes of the targeting displays. The pixels of the pictures have the TARGET_... number of the object there (target_mode) in their
// upper three bits: each number has one color, whatever the lower five bits are. A color is 0x8000 and 5 bits for each part, rounded.
void RS_targetDisplaysMakePalettes()
{
    int colors = 0;

    if (target_displays.uses_other_colors)
        colors = 1;
    for (unsigned int i = 0; i < 2; i++) {
        for (unsigned int j = 0; j < TARGET_PALETTE_SIZE; j++) {
            unsigned int part = target_display_colors[colors][i][j / TARGET_SHADE_COUNT].r + 3u;
            unsigned int color = part > 255 ? 31 << 10 : (part >> 3 & 31) << 10;

            part = target_display_colors[colors][i][j / TARGET_SHADE_COUNT].g + 3u;
            color |= part > 255 ? 31 << 5 : (part >> 3 & 31) << 5;
            part = target_display_colors[colors][i][j / TARGET_SHADE_COUNT].b + 3u;
            color |= part > 255 ? 31 : part >> 3 & 31;
            target_displays.pictures->palettes[i][j] = color ? color | 0x8000 : 0; // else it is transparent
        }
        DCStoreRange(target_displays.pictures->palettes[i], sizeof(target_displays.pictures->palettes[i]));
    }
}

// Changes a color in both palettes of the targeting displays: to another one, or back to its own.
void RS_targetDisplaysSetPaletteColor(unsigned char other_color, unsigned char color, int is_own_color)
{
    if (target_displays.uses_other_colors)
        return;
    for (unsigned int i = 0; i < 2; i++) {
        int shown = is_own_color ? color : other_color;

        // Each part is rounded to 5 bits.
        unsigned int part = target_display_colors[0][i][shown].r + 3u;
        unsigned int value = part > 255 ? 31 << 10 : (part >> 3 & 31) << 10;

        part = target_display_colors[0][i][shown].g + 3u;
        value |= part > 255 ? 31 << 5 : (part >> 3 & 31) << 5;
        part = target_display_colors[0][i][shown].b + 3u;
        value |= part > 255 ? 31 : part >> 3 & 31;

        if (value)
            value |= 0x8000; // else it is transparent
        for (int j = 0; j < TARGET_SHADE_COUNT; j++)
            target_displays.pictures->palettes_by_color[i][color][j] = value;
        DCStoreRange(target_displays.pictures->palettes_by_color[i][color], sizeof(target_displays.pictures->palettes_by_color[i][color]));
    }
}

// Makes the pictures and the model of the targeting displays when one of them is on, and makes the pictures again when their size or what a
// display shows has changed. When all displays are off, removes them.
void RS_targetDisplaysUpdatePictures()
{
    int has_changed = 0;
    int shows_bombs = 0;
    int is_on = 0;
    unsigned int i;

    for (i = 0; i < game_hud.player_count; i++) {
        if (target_displays.displays[i].is_on)
            is_on = 1;
        if (target_displays.displays[i].mode == TARGET_DISPLAY_BOMBS)
            shows_bombs = 1;
        if (target_displays.pictures->modes[i] != target_displays.displays[i].mode) {
            target_displays.pictures->modes[i] = target_displays.displays[i].mode;
            has_changed = 1;
        }
        if (RS_viewGet(0)->viewport->RS_getWidth() != fn_7F639E64(&target_displays.pictures->textures[i][0]))
            has_changed = 1;
        if (RS_viewGet(0)->viewport->RS_getHeight() != fn_7F639E74(&target_displays.pictures->textures[i][0]))
            has_changed = 1;
    }

    if (is_on && has_changed && target_displays.pictures->pixels) {
        RS_gfxFifoGiveBackMemory(target_displays.pictures->pixels);
        target_displays.pictures->pixels = 0;
    }
    if (is_on) {
        if (!target_displays.pictures->pixels) {
            unsigned short bomb_width;
            unsigned short bomb_height;
            unsigned int bomb_size;

            if (shows_bombs) {
                bomb_width = target_displays.displays[0].view->viewport->RS_getWidth();
                bomb_height = target_displays.displays[0].view->viewport->RS_getHeight();
                bomb_size = GXGetTexBufferSize(bomb_width, bomb_height, TARGET_FORMAT_BOMBS, 0, 0);
            } else {
                bomb_width = bomb_height = bomb_size = 0;
            }

            unsigned short width = RS_viewGet(0)->viewport->RS_getWidth();
            unsigned short height = RS_viewGet(0)->viewport->RS_getHeight();
            unsigned int size = GXGetTexBufferSize(width, height, TARGET_FORMAT_COMPUTER, 0, 0);

            if (size < bomb_size)
                size = bomb_size;
            target_displays.pictures->pixels = RS_gfxFifoTakeMemory(size);
            for (unsigned int player = 0; player < game_hud.player_count; player++) {
                for (i = 0; i < 3; i++)
                    RS_textureCacheRemoveTexture(&target_displays.pictures->textures[player][i]);

                unsigned short used_width = target_displays.displays[player].mode == TARGET_DISPLAY_BOMBS ? bomb_width : width;
                unsigned short used_height = target_displays.displays[player].mode == TARGET_DISPLAY_BOMBS ? bomb_height : height;

                fn_7F639BE8(&target_displays.pictures->textures[player][0], target_displays.pictures->pixels, used_width, used_height,
                            TARGET_FORMAT_COMPUTER, WRAP_CLAMP, WRAP_CLAMP, 0, 0);
                fn_7F639BE8(&target_displays.pictures->textures[player][1], target_displays.pictures->pixels, used_width, used_height,
                            TARGET_FORMAT_COMPUTER, WRAP_CLAMP, WRAP_CLAMP, 0, 1);
                fn_7F63999C(&target_displays.pictures->textures[player][2], target_displays.pictures->pixels, used_width, used_height,
                            TARGET_FORMAT_BOMBS, WRAP_CLAMP, WRAP_CLAMP, 0);
                for (i = 0; i < 2; i++)
                    fn_7F639C30(&target_displays.pictures->textures[player][i], FILTER_NEAREST, FILTER_NEAREST, 0.0f, 0.0f, 0.0f, 0, 0, ANISOTROPY_1);
            }
            RS_bloomSetTargetComputer(1);
            if (!target_displays.model) {
                target_displays.model = RS_modelInstanceCreate(target_displays.is_binoculars ? "CockpitBinoculars" : "CockpitTargetComputer", 0,
                                                               INSTANCE_NO_EXTRA, target_display_model_names);
                if (target_displays.is_binoculars) {
                    AnimRange range;

                    target_displays.clip = (AnimClip *)RS_textureFind("CockpitBinoculars_an", 0);
                    RS_modelInstancePrepareClip(target_displays.model, target_displays.clip, &range);
                    RS_modelInstanceStartClip(target_displays.model, &range, 0);
                } else {
                    target_displays.clip = 0;
                }
            }
        }
    } else if (target_displays.pictures->pixels) {
        RS_gfxFifoGiveBackMemory(target_displays.pictures->pixels);
        target_displays.pictures->pixels = 0;
        RS_bloomSetTargetComputer(0);
        if (target_displays.model)
            RS_modelInstanceRemove(target_displays.model);
        target_displays.model = 0;
    }
}

// Draws the picture of the targeting computer into a player's targeting display: the objects in the colors of their kinds
// (RS_targetDisplaysMakePalettes) before a plain background. The picture is drawn moved a little to one side and to the other with the first palette,
// and then unmoved with the second one over them, so the objects have edges of another color.
void RS_targetDisplayDrawComputerPicture(int player)
{
    Viewport *viewport = current_view->viewport;
    Matrix34 matrix;
    float s[4];
    float t[4];
    unsigned int i;

    if (!RS_targetDisplayHasPicture(player, 0))
        return;
    RS_viewportUseFlatProjection(viewport);
    RS_shadingResetMaterial(shading_state);
    // The picture is used three times: twice moved with the first palette, then unmoved with the second.
    RS_mtxFromTranslation(matrix, target_picture_shift_x, target_picture_shift_y, 0.0f);
    GXLoadTexMtxImm(matrix, TEXTURE_MATRIX_0, MATRIX_IS_2X4);
    RS_mtxFromTranslation(matrix, -target_picture_shift_x, -target_picture_shift_y, 0.0f);
    GXLoadTexMtxImm(matrix, TEXTURE_MATRIX_1, MATRIX_IS_2X4);
    fn_7F63A29C(&target_displays.pictures->palette_objects[0], 0);
    fn_7F63A210(&target_displays.pictures->textures[player][0], 0);
    fn_7F63A29C(&target_displays.pictures->palette_objects[1], 1);
    fn_7F63A210(&target_displays.pictures->textures[player][1], 1);
    setTevRegisterAlpha(GX_TEVREG0, target_picture_copies_alpha);
    setTevRegisterAlpha(GX_TEVREG1, target_picture_top_alpha);
    setTevRegister(GX_TEVREG2, target_displays.displays[player].is_green ? target_picture_green_color : target_picture_color);
    GXSetNumTexGens(3);
    GXSetTexCoordGen2(0, COORDS_BY_2X4, COORDS_OF_TEXTURE_0, TEXTURE_MATRIX_0, 0, SECOND_MATRIX_NONE);
    GXSetTexCoordGen2(1, COORDS_BY_2X4, COORDS_OF_TEXTURE_0, TEXTURE_MATRIX_1, 0, SECOND_MATRIX_NONE);
    GXSetTexCoordGen2(2, COORDS_BY_2X4, COORDS_OF_TEXTURE_0, TEXTURE_MATRIX_NONE, 0, SECOND_MATRIX_NONE);
    GXSetNumTevStages(4);
    fn_7F63B978(0, 0, 0, CHANNEL_NONE);
    setTevColor(0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_TEXC, BIAS_NONE, GX_TEV_ADD, 1, SCALE_BY_1, GX_TEVPREV);
    setTevAlpha(0, GX_CA_ZERO, GX_CA_A0, GX_CA_TEXA, GX_CA_ZERO, BIAS_NONE, GX_TEV_ADD, 1, SCALE_BY_1, GX_TEVPREV);
    fn_7F63B978(1, 1, 0, CHANNEL_NONE);
    setTevColor(1, GX_CC_CPREV, GX_CC_TEXC, GX_CC_TEXA, GX_CC_ZERO, BIAS_NONE, GX_TEV_ADD, 1, SCALE_BY_1, GX_TEVPREV);
    setTevAlpha(1, GX_CA_APREV, GX_CA_A0, GX_CA_TEXA, GX_CA_ZERO, BIAS_NONE, GX_TEV_ADD, 1, SCALE_BY_1, GX_TEVPREV);
    fn_7F63B978(2, 2, 1, CHANNEL_NONE);
    setTevColor(2, GX_CC_CPREV, GX_CC_TEXC, GX_CC_TEXA, GX_CC_ZERO, BIAS_NONE, GX_TEV_ADD, 1, SCALE_BY_1, GX_TEVPREV);
    setTevAlpha(2, GX_CA_APREV, GX_CA_A1, GX_CA_TEXA, GX_CA_ZERO, BIAS_NONE, GX_TEV_ADD, 1, SCALE_BY_1, GX_TEVPREV);
    fn_7F63B978(3, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, CHANNEL_NONE);
    // With a bias of 3 this compares: where the red (scale 0) is 0, the background is added, and the same for the alpha (scale 3).
    setTevColor(3, GX_CC_CPREV, GX_CC_ZERO, GX_CC_C2, GX_CC_CPREV, 3, 1, 1, 0, GX_TEVPREV);
    setTevAlpha(3, GX_CA_APREV, GX_CA_ZERO, GX_CA_A2, GX_CA_APREV, 3, 1, 1, 3, GX_TEVPREV);
    RS_targetDisplaySetupState(NUMBER_F32);
    // The display of an object shows the middle of the picture, any other one what is behind it on the screen.
    for (i = 0; i < 4; i++) {
        if (target_displays.displays[player].is_part && target_displays.displays[player].is_part_of_object) {
            s[i] = i == 0 || i == 3 ? 0.25f : 0.75f;
            t[i] = i <= 1 ? 0.25f : 0.75f;
        } else {
            s[i] = target_displays.displays[player].corners[i].values[0] * 0.5f + 0.5f;
            t[i] = 0.5f - target_displays.displays[player].corners[i].values[1] * 0.5f;
        }
    }
    GXSetClipMode(CLIPPING_ON);
    GXBegin(PRIMITIVE_QUADS, 0, 4);
    for (i = 0; i < 4; i++) {
        RS_writeFlatPosition(target_displays.displays[player].corners[i].values[0], target_displays.displays[player].corners[i].values[1]);
        RS_writeTexCoordFloat(s[i], t[i]);
    }
    RS_viewportSetProjection(viewport);
}

// Colors the picture from above where a bomb would fall, over the whole viewport, as RS_targetDisplayDrawComputerPicture does, but with another
// background. Then draws the cross of the targeting computer.
void RS_targetDisplayColorBombPicture(int player)
{
    Matrix34 matrix;

    if (!RS_targetDisplayHasPicture(player, 1))
        return;
    if (target_displays.displays[player].mode != TARGET_DISPLAY_BOMBS)
        return;
    RS_shadingResetMaterial(shading_state);
    // The picture is used three times: twice moved with the first palette, then unmoved with the second.
    RS_mtxFromTranslation(matrix, target_picture_shift_x, target_picture_shift_y, 0.0f);
    GXLoadTexMtxImm(matrix, TEXTURE_MATRIX_0, MATRIX_IS_2X4);
    RS_mtxFromTranslation(matrix, -target_picture_shift_x, -target_picture_shift_y, 0.0f);
    GXLoadTexMtxImm(matrix, TEXTURE_MATRIX_1, MATRIX_IS_2X4);
    fn_7F63A29C(&target_displays.pictures->palette_objects[0], 0);
    fn_7F63A210(&target_displays.pictures->textures[player][0], 0);
    fn_7F63A29C(&target_displays.pictures->palette_objects[1], 1);
    fn_7F63A210(&target_displays.pictures->textures[player][1], 1);
    setTevRegisterAlpha(GX_TEVREG0, target_picture_copies_alpha);
    setTevRegisterAlpha(GX_TEVREG1, target_picture_top_alpha);
    setTevRegister(GX_TEVREG2, target_displays.displays[player].is_green ? bomb_picture_green_color : bomb_picture_color);
    GXSetNumTexGens(3);
    GXSetTexCoordGen2(0, COORDS_BY_2X4, COORDS_OF_TEXTURE_0, TEXTURE_MATRIX_0, 0, SECOND_MATRIX_NONE);
    GXSetTexCoordGen2(1, COORDS_BY_2X4, COORDS_OF_TEXTURE_0, TEXTURE_MATRIX_1, 0, SECOND_MATRIX_NONE);
    GXSetTexCoordGen2(2, COORDS_BY_2X4, COORDS_OF_TEXTURE_0, TEXTURE_MATRIX_NONE, 0, SECOND_MATRIX_NONE);
    fn_7F63B978(0, 0, 0, CHANNEL_NONE);
    setTevColor(0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_TEXC, BIAS_NONE, GX_TEV_ADD, 1, SCALE_BY_1, GX_TEVPREV);
    setTevAlpha(0, GX_CA_ZERO, GX_CA_A0, GX_CA_TEXA, GX_CA_ZERO, BIAS_NONE, GX_TEV_ADD, 1, SCALE_BY_1, GX_TEVPREV);
    fn_7F63B978(1, 1, 0, CHANNEL_NONE);
    setTevColor(1, GX_CC_CPREV, GX_CC_TEXC, GX_CC_TEXA, GX_CC_ZERO, BIAS_NONE, GX_TEV_ADD, 1, SCALE_BY_1, GX_TEVPREV);
    setTevAlpha(1, GX_CA_APREV, GX_CA_A0, GX_CA_TEXA, GX_CA_ZERO, BIAS_NONE, GX_TEV_ADD, 1, SCALE_BY_1, GX_TEVPREV);
    fn_7F63B978(2, 2, 1, CHANNEL_NONE);
    setTevColor(2, GX_CC_CPREV, GX_CC_TEXC, GX_CC_TEXA, GX_CC_ZERO, BIAS_NONE, GX_TEV_ADD, 1, SCALE_BY_1, GX_TEVPREV);
    setTevAlpha(2, GX_CA_APREV, GX_CA_A1, GX_CA_TEXA, GX_CA_ZERO, BIAS_NONE, GX_TEV_ADD, 1, SCALE_BY_1, GX_TEVPREV);
    fn_7F63B978(3, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, CHANNEL_NONE);
    // With a bias of 3 this compares: where red, green, blue or alpha (scale 3: each for itself) is 0, that of the background is added.
    setTevColor(3, GX_CC_CPREV, GX_CC_ZERO, GX_CC_C2, GX_CC_CPREV, 3, 1, 1, 3, GX_TEVPREV);
    setTevAlpha(3, GX_CA_APREV, GX_CA_ZERO, GX_CA_A2, GX_CA_APREV, 3, 1, 1, 3, GX_TEVPREV);
    GXSetNumTevStages(4);
    RS_targetDisplaySetupState(NUMBER_S8);
    GXSetClipMode(CLIPPING_ON);
    GXBegin(PRIMITIVE_QUADS, 0, 4);
    RS_writeBytePosition(-1, 1);
    RS_writeTexCoord(0, 0);
    RS_writeBytePosition(1, 1);
    RS_writeTexCoord(1, 0);
    RS_writeBytePosition(1, -1);
    RS_writeTexCoord(1, 1);
    RS_writeBytePosition(-1, -1);
    RS_writeTexCoord(0, 1);
    RS_targetCompDrawBombCross(&target_computer_switch, player);
}

// Draws the picture from above where a bomb would fall into a player's targeting display. It has its colors
// and the cross already (RS_targetDisplayGrabBombPicture).
void RS_targetDisplayDrawBombPicture(int player)
{
    Viewport *viewport = current_view->viewport;
    float s[4];
    float t[4];
    unsigned int i;

    if (!RS_targetDisplayHasPicture(player, 1))
        return;
    if (target_displays.displays[player].mode != TARGET_DISPLAY_BOMBS)
        return;
    RS_viewportUseFlatProjection(viewport);
    RS_shadingResetMaterial(shading_state);
    fn_7F63A210(&target_displays.pictures->textures[player][2], 0);
    setTevRegister(GX_TEVREG0, bomb_picture_plain_color);
    GXSetNumTexGens(1);
    GXSetTexCoordGen2(0, COORDS_BY_2X4, COORDS_OF_TEXTURE_0, TEXTURE_MATRIX_NONE, 0, SECOND_MATRIX_NONE);
    fn_7F63B978(0, 0, 0, CHANNEL_NONE);
    GXSetNumTevStages(1);
    setTevColor(0, GX_CC_ZERO, GX_CC_C0, GX_CC_TEXC, GX_CC_ZERO, BIAS_NONE, GX_TEV_ADD, 1, SCALE_BY_1, GX_TEVPREV);
    setTevAlpha(0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_A0, BIAS_NONE, GX_TEV_ADD, 1, SCALE_BY_1, GX_TEVPREV);
    RS_targetDisplaySetupState(NUMBER_F32);
    for (i = 0; i < 4; i++) {
        s[i] = i == 0 || i == 3 ? 0.0f : 1.0f;
        t[i] = i <= 1 ? 0.0f : 1.0f;
    }
    GXSetClipMode(CLIPPING_ON);
    GXBegin(PRIMITIVE_QUADS, 0, 4);
    for (i = 0; i < 4; i++) {
        RS_writeFlatPosition(target_displays.displays[player].corners[i].values[0], target_displays.displays[player].corners[i].values[1]);
        RS_writeTexCoordFloat(s[i], t[i]);
    }
    RS_viewportSetProjection(viewport);
}

// Removes the model of the targeting displays and the pixels of their pictures.
void RS_targetDisplaysFreePictures(TargetDisplaySwitch *displays)
{
    if (!displays->is_on)
        return;
    if (!target_displays.pictures->pixels)
        return;
    RS_gfxFifoGiveBackMemory(target_displays.pictures->pixels);
    target_displays.pictures->pixels = 0;
    if (target_displays.model)
        RS_modelInstanceRemove(target_displays.model);
    target_displays.model = 0;
    target_displays.clip = 0;
}

// Turns a player's targeting display off: at once, or it swings out of the picture first.
void RS_targetDisplayTurnOff(TargetDisplaySwitch *displays, int player, int is_now)
{
    if (!displays->is_on)
        return;
    if (!is_now) {
        RS_targetDisplaySetMode(displays, player, TARGET_DISPLAY_OFF);
        return;
    }
    if (target_displays.displays[player].is_locking && !target_displays.is_binoculars)
        RS_targetCompClearLocks(&target_computer_switch, player);
    target_displays.displays[player].mode = TARGET_DISPLAY_OFF;
    target_displays.displays[player].turn = 0.0f;
}

// Whether a player's targeting display is on, also while it comes up or goes away.
int RS_targetDisplayIsOn(TargetDisplaySwitch *displays, int player)
{
    if (!displays->is_on)
        return 0;
    if (target_displays.displays[player].mode != TARGET_DISPLAY_OFF)
        return 1;
    return 0;
}

// Whether a player's targeting display is still coming up or going away.
int RS_targetDisplayIsMoving(TargetDisplaySwitch *displays, int player)
{
    if (!displays->is_on)
        return 0;
    if (target_displays.displays[player].mode != TARGET_DISPLAY_OFF && target_displays.displays[player].turn != 0.0f)
        return 1;
    return 0;
}

// Sets the color of a player's targeting display: green or orange.
void RS_targetDisplaySetGreen(TargetDisplaySwitch *displays, int player, int is_green)
{
    if (displays->is_on)
        target_displays.displays[player].is_green = is_green;
}

// Says whether a player's targeting display is a part of the model of his cockpit, and which parts of the model are at its corners.
void RS_targetDisplaySetModelParts(TargetDisplaySwitch *displays, int player, int is_part, int upper_left, int upper_right, int lower_right,
                                   int lower_left)
{
    if (!displays->is_on)
        return;
    target_displays.displays[player].is_part = is_part;
    target_displays.displays[player].corner_parts[0] = upper_left;
    target_displays.displays[player].corner_parts[1] = upper_right;
    target_displays.displays[player].corner_parts[2] = lower_right;
    target_displays.displays[player].corner_parts[3] = lower_left;
    target_displays.displays[player].is_part_of_object = 0;
}

// Says whether a player's targeting display is a part of the object that he is, for example a tripod gun, and not of his cockpit.
void RS_targetDisplaySetPartOfObject(TargetDisplaySwitch *displays, int player, int is_part_of_object)
{
    if (displays->is_on)
        target_displays.displays[player].is_part_of_object = is_part_of_object;
}

// Gives the four corners of a player's targeting display on the screen, or 0 if it doesn't show the targeting computer's picture.
const Vec2 *RS_targetDisplayGetCorners(TargetDisplaySwitch *displays, int player)
{
    if (!displays->is_on)
        return 0;
    if (target_displays.displays[player].mode != TARGET_DISPLAY_COMPUTER || target_displays.displays[player].is_part
        || target_displays.displays[player].is_place_unknown)
        return 0;
    return target_displays.displays[player].corners;
}

// Copies the picture that a player's targeting display shows for the targeting computer from the screen: only its alpha, which says what kind of object
// is there (see RS_targetDisplaysMakePalettes).
void RS_targetDisplayGrabComputerPicture(TargetDisplaySwitch *displays, int player)
{
    if (!displays->is_on)
        return;

    Viewport *viewport = current_view->viewport;

    if (!RS_targetDisplayShowsPicture(player, 0))
        return;
    if (!target_displays.displays[player].is_part && target_displays.displays[player].mode != TARGET_DISPLAY_COMPUTER)
        return;

    int clears_alpha = RS_bloomIsRunningForLevel();

    RS_viewportCopyToTexture(viewport, &target_displays.pictures->textures[player][0], clears_alpha ? COPY_CLEARS_ALPHA : 0, GX_CTF_A8, 0);
}

// Copies the picture that a player's targeting display shows for bombs from the screen: first its alpha, then what
// RS_targetDisplayColorBombPicture makes of that.
void RS_targetDisplayGrabBombPicture(TargetDisplaySwitch *displays, int player)
{
    Viewport *viewport = current_view->viewport;

    if (!displays->is_on || !RS_targetDisplayShowsPicture(player, 1) || target_displays.displays[player].mode != TARGET_DISPLAY_BOMBS)
        return;
    RS_viewportCopyToTexture(viewport, &target_displays.pictures->textures[player][0], 0, GX_CTF_A8, 0);
    RS_targetDisplayColorBombPicture(player);
    RS_viewportCopyToTexture(viewport, &target_displays.pictures->textures[player][2], COPY_CLEARS_ALL, COPY_FORMAT_OF_TEXTURE, 0);
}

// The camera of a player's targeting display while it shows from above where a bomb would fall; else 0.
ViewCamera *RS_targetDisplayGetBombCamera(TargetDisplaySwitch *displays, int player)
{
    if (!displays->is_on || !RS_targetDisplayShowsPicture(player, 1) || target_displays.displays[player].mode != TARGET_DISPLAY_BOMBS)
        return 0;
    return target_displays.displays[player].view->camera;
}

// Tells a player's targeting display where a bomb would fall now. place 0: nowhere.
void RS_targetDisplaySetBombPlace(TargetDisplaySwitch *displays, int player, const Vec3 *place)
{
    if (!displays->is_on)
        return;
    if (place) {
        target_displays.displays[player].bomb_place = *place;
        target_displays.displays[player].has_bomb_place = 1;
    } else {
        target_displays.displays[player].has_bomb_place = 0;
    }
}

// Sets how high the camera of a player's targeting display is above the player, in units of 200.
void RS_targetDisplaySetCameraHeight(TargetDisplaySwitch *displays, int player, float value)
{
    if (displays->is_on)
        target_displays.displays[player].camera_height = value;
}

// How high the camera of a player's targeting display is above the player, in units of 200.
float RS_targetDisplayGetCameraHeight(TargetDisplaySwitch *displays, int player)
{
    if (!displays->is_on)
        return 1.0f;
    return target_displays.displays[player].camera_height;
}

// Whether locks are made in the picture of a player's targeting display; never with the binoculars.
int RS_targetDisplayIsLocking(TargetDisplaySwitch *displays, int player)
{
    return target_displays.is_binoculars ? 0 : target_displays.displays[player].is_locking;
}

// Sets whether locks are made in the picture of a player's targeting display.
void RS_targetDisplaySetLocking(TargetDisplaySwitch *displays, int player, int is_locking)
{
    target_displays.displays[player].is_locking = is_locking;
}

// Gives the targeting displays their usual colors (see RS_targetDisplaysMakePalettes). Called when a level starts.
void RS_targetDisplaysResetColors(TargetDisplaySwitch *displays)
{
    target_displays.uses_other_colors = 0;
}

// Whether a player's targeting display shows a picture now, either any or that for bombs.
int RS_targetDisplayShowsPicture(int player, int is_bombs)
{
    return RS_targetDisplayHasPicture(player, is_bombs);
}
