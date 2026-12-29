#include "globals.h"
#include "graphics/viewport.h"
#include "hud/hud.h"
#include "levels/hangar.h"
#include "main/saved_game.h"
#include "levels/level_numbers.h"
#include "math/vector.h"
#include "math_asm.h"
#include "menus/level_select.h"
#include "models/model.h"
#include "player/player.h"
#include "shading/texts.h"

// Sets up the crafts for the menu with the levels: makes an instance of each model once, as several crafts can share it, and sets up the title.
void FElevelSelectCrafts::RS_init()
{
    int i;

    RS_tweenStart(this, 0.0f, 0.0f, 0.0f, 0.0f);

    HologramCraft *craft = this->crafts;

    for (i = 0; i < HOLOGRAM_CRAFT_COUNT; i++, craft++) {
        craft->angles.values[0] = 0.0f;
        craft->angles.values[1] = 0.0f;
        craft->model = 0;
        craft->kind = -1;
    }
    is_jedi = has_human = count = 0;
    models[0].name = 0;

    for (i = 0; level_select_craft_shapes[i].craft != CRAFT_LIST_END; i++) {
        int model = 0;

        while (models[model].name && RS_stringCompareNoCase(models[model].name, level_select_craft_shapes[i].model_name))
            model++;
        if (!models[model].name) {
            models[model].name = level_select_craft_shapes[i].model_name;
            models[model].model = RS_modelInstanceCreate(models[model].name, 0, 1, 0);
            RS_modelInstanceUseDisplayList(models[model].model);
            models[model + 1].name = 0;
        }
    }

    Vec2 place;

    place.values[0] = 0.5f;
    place.values[1] = 58.0f / 480.0f;
    RS_showMenuText(&title, "AvailCraft", &place, 1.0f, &menu_text_color, 2, 0);
}

// Updates the crafts in the level menu for one frame: they turn, flicker like holograms, and fade together with their texts.
void FElevelSelectCrafts::RS_update(float seconds)
{
    RS_tweenUpdate(this, seconds);

    for (int i = 0; i < count; i++) {
        this->crafts[i].angles.values[0] = RS_remainder(this->crafts[i].angles.values[0] + seconds * 25.0f, 360.0f);
        this->crafts[i].angles.values[1] = RS_remainder(this->crafts[i].angles.values[1] + seconds * 45.0f, 360.0f);

        if (this->crafts[i].size.values[0] < this->crafts[i].target_size.values[0]) {
            this->crafts[i].size.values[0] = RS_min(this->crafts[i].size.values[0] + seconds / this->crafts[i].width_time,
                                                    this->crafts[i].target_size.values[0]);
        } else if (this->crafts[i].size.values[0] > this->crafts[i].target_size.values[0]) {
            this->crafts[i].size.values[0] = RS_clamp(this->crafts[i].size.values[0] - seconds / this->crafts[i].width_time,
                                                      this->crafts[i].target_size.values[0], this->crafts[i].size.values[0]);
        } else { // it has got there: another size
            this->crafts[i].target_size.values[0] = RS_randByte() * (0.05f / 255.0f) + 0.975f;
            this->crafts[i].width_time = RS_randByte() * (0.5f / 255.0f) + 0.1f;
        }
        if (this->crafts[i].size.values[1] < this->crafts[i].target_size.values[1]) {
            this->crafts[i].size.values[1] = RS_min(this->crafts[i].size.values[1] + seconds / (this->crafts + i)->height_time,
                                                    this->crafts[i].target_size.values[1]);
        } else if (this->crafts[i].size.values[1] > this->crafts[i].target_size.values[1]) {
            this->crafts[i].size.values[1] = RS_max(this->crafts[i].size.values[1] - seconds / (this->crafts + i)->height_time,
                                                    this->crafts[i].target_size.values[1]);
        } else {
            this->crafts[i].target_size.values[1] = RS_randByte() * (0.05f / 255.0f) + 0.975f;
            (this->crafts + i)->height_time = RS_randByte() * (0.5f / 255.0f) + 0.1f;
        }
        this->crafts[i].alpha = (unsigned char)(RS_randRange(230.0f, 255.0f) * RS_tweenGetValue(this));
    }

    RS_textImageSetSize(&message, RS_randRange(0.99f, 1.01f) * 0.6f);
    RS_textImageSetOpacity(&message, RS_clamp(RS_tweenGetValue(this) * RS_randRange(0.9f, 1.1f), 0.0f, 1.0f));
    RS_textImageSetText(&message, message_text);

    RS_textImageSetPosition(&message, 0.5f,
                count <= 1 ? 0.5f - (level_crafts_middle_y - level_craft_row_offset * 0.5f) * 0.5f : 0.5f - level_crafts_middle_y * 0.5f);
    RS_textImageSetOpacity(&title, RS_tweenGetValue(this));
}

// Shows the crafts that can be chosen for a level, and a line about the weapons and the shields. Returns 0 if there are none to choose. Hoth always shows a
// person, whatever its list says.
int FElevelSelectCrafts::RS_show(int level)
{
    RS_clear();

    const unsigned int *list = RS_listForLevel(level);

    if (!list)
        return 0;

    if (level == LEVEL_NUMBER_L_06_HOTH) {
        RS_addCraft(PLAYER::PLAYER_TYPE_LUKE_STORM_TROOPER, 1);
    } else {
        for (int i = 0; list[i] != CRAFT_LIST_END; i++)
            RS_addCraft(list[i] & CRAFT_NUMBER, (list[i] & CRAFT_FLAGS) == 0);
    }

    int has_lasers = current_saved_game.RS_getUpgrade(UPGRADE_LASERS) & 1;
    int has_shields = current_saved_game.RS_getUpgrade(UPGRADE_SHIELDS) & 1;
    const Text *parts[3];

    parts[0] = RS_levelSelectFindText("Weapons");
    if (has_human) {
        if (is_jedi)
            parts[1] = RS_levelSelectFindText("lightsaber");
        else
            parts[1] = RS_levelSelectFindText("handgun");
    } else {
        parts[1] = RS_levelSelectFindText(has_lasers ? "AdvBlasters" : "Blasters");
    }

    const char *shields;

    if (has_human)
        shields = "none";
    else
        shields = has_shields ? "AdvShields" : "Shields";
    parts[2] = RS_levelSelectFindText(shields);
    RS_textFormat(message_text, parts[0]->text, parts[1]->text, parts[2]->text);

    Vec2 place;

    place.values[0] = 0.5f;
    place.values[1] = 0.5f - level_crafts_middle_y * 0.5f;
    RS_showMenuText(&message, "Weapons", &place, 0.6f, 0, 1, message_text);
    RS_tweenGoTo(this, 1.0f, 0.5f, 0.0f);
    return 1;
}

// Adds a craft to those that the menu with the levels shows, unless level_select_craft_shapes doesn't have it.
void FElevelSelectCrafts::RS_addCraft(int craft, int is_available)
{
    int number = count;
    int kind = 0;

    while (craft != level_select_craft_shapes[kind].craft && level_select_craft_shapes[kind].craft != CRAFT_LIST_END)
        kind++;
    if (level_select_craft_shapes[kind].craft == CRAFT_LIST_END)
        return;

    this->crafts[number].kind = kind;
    this->crafts[number].angles.RS_set(RS_randFloatMax(30.0f), RS_randFloatMax(360.0f));
    this->crafts[number].size.RS_set(1.0f, 1.0f);
    this->crafts[number].target_size.RS_set(1.0f, 1.0f);
    this->crafts[number].is_available = is_available;

    int model = 0;

    while (models[model].name && RS_stringCompareNoCase(models[model].name, level_select_craft_shapes[this->crafts[number].kind].model_name))
        model++;
    this->crafts[number].model = models[model].model;
    count++;
    if (!RS_stringCompareNoCase(level_select_craft_shapes[this->crafts[number].kind].model_name, "wireOverlayHumanPlayer"))
        has_human = 1;
    // The two people with a light saber. Only the last craft counts.
    is_jedi = craft == PLAYER::PLAYER_TYPE_LUKE_DAGOBAH || craft == PLAYER::PLAYER_TYPE_LUKE_JEDI;
}

// Draws the crafts of the menu with the levels in two rows: half of them in the upper one, the rest in the lower one. A single one stands halfway between the
// middle and the upper row.
void FElevelSelectCrafts::RS_draw(Viewport *viewport)
{
    if (RS_tweenGetValue(this) <= 0.0f)
        return;
    if (this->count <= 0)
        return;
    if (this->count == 1) {
        RS_drawCraft(viewport, 0, 0.0f, level_craft_row_offset * 0.5f + level_crafts_middle_y);
        return;
    }

    int row;
    int craft;

    for (row = 0, craft = 0; row < 2; row++) {
        int count = row == 0 ? this->count / 2 : this->count - craft;
        Vec2 place;

        place.values[0] = -level_craft_column_distance * (count - 1) * 0.5f;
        place.values[1] = (row ? -level_craft_row_offset : level_craft_row_offset) + level_crafts_middle_y;
        for (int i = 0; i < count; i++) {
            RS_drawCraft(viewport, craft, place.values[0], place.values[1]);
            craft++;
            place.values[0] += level_craft_column_distance;
        }
    }
}

// Draws one of the crafts in the menu with the levels: green if the player can take it, else red. It is drawn as if it were in the middle, and
// only the projection moves it to its place. So all crafts are seen from the front.
void FElevelSelectCrafts::RS_drawCraft(Viewport *viewport, int craft, float x, float y)
{
    float projection[4][4];
    Matrix34 matrix;
    float scale = level_select_craft_shapes[this->crafts[craft].kind].scale;

    RS_makePerspective(projection, 100.0f, 4.0f / 3.0f, 1.0f, 100000.0f);
    x += level_select_craft_shapes[this->crafts[craft].kind].x;
    y += level_select_craft_shapes[this->crafts[craft].kind].y;
    projection[0][2] -= x;
    projection[1][2] -= y;
    RS_viewportPushProjection(viewport, projection, 0, 1);

    RS_mtxFromScaleFactors(matrix, scale * this->crafts[craft].size.values[0], scale * this->crafts[craft].size.values[1],
                           scale * this->crafts[craft].size.values[1]);
    RS_mtxRotX(matrix, this->crafts[craft].angles.values[0]);
    RS_mtxRotY(matrix, this->crafts[craft].angles.values[1]);
    fn_8003ED90(matrix, 0.0f, 0.0f, level_select_craft_shapes[this->crafts[craft].kind].z);

    RS_depthStateSetCompare(LINES_ALWAYS);
    if (this->crafts[craft].is_available)
        RS_modelInstanceSetColor(this->crafts[craft].model, 100, 255, 100, this->crafts[craft].alpha);
    else
        RS_modelInstanceSetColor(this->crafts[craft].model, 255, 100, 120, this->crafts[craft].alpha);
    RS_modelInstanceDrawWireframe(this->crafts[craft].model, matrix, 3, 1, 0);
    RS_depthStateSetCompare(LINES_IN_FRONT);
    RS_viewportPopProjection(viewport, 1);
}

// Frees the models of the crafts in the menu with the levels.
void FElevelSelectCrafts::RS_free()
{
    RS_frameQueueWaitForLastPicture();
    RS_clear();
    for (int i = 0; models[i].name; i++) {
        RS_modelInstanceRemove(models[i].model);
        models[i].name = 0;
    }
}

// Fades the crafts in the menu with the levels out.
void FElevelSelectCrafts::RS_fadeOut()
{
    RS_tweenGoTo(this, 0.0f, 0.25f, 0.0f);
}

// Takes all crafts out of the menu with the levels. Their models stay.
void FElevelSelectCrafts::RS_clear()
{
    count = 0;
    has_human = 0;
    is_jedi = 0;
}

// Makes a list of the crafts that there are in the hangar of a level, with those that the player doesn't have yet. Returns 0 if there are none.
const unsigned int *FElevelSelectCrafts::RS_listForLevel(int level)
{
    int hangar; // UNUSED: its number
    unsigned int craft = 0;

    RS_buildHangar(level, &hangar, 0);

    int count = 0;

    for (; craft < CRAFT_COUNT; craft++) {
        if (RS_hangarIsCraftOffered(craft) || RS_hangarIsCraftUnlocked(craft)) {
            level_craft_list[count] = RS_hangarIsCraftUnlocked(craft) ? craft : craft | CRAFT_IS_LOCKED;
            count++;
        }
    }
    level_craft_list[count] = CRAFT_LIST_END;
    return count ? level_craft_list : 0;
}
