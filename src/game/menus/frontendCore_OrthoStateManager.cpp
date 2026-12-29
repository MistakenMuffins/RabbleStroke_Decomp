// The classes OrthoStateManager, OBJfrontendSelectGame, OBJfrontendSelectGameRebelLogo and StateManagerShared.

class type_info;
#pragma implementation "OrthoStateManager"
#pragma implementation "OBJfrontendSelectGame"
#pragma implementation "OBJfrontendSelectGameRebelLogo"
#pragma implementation "StateManagerShared"
#pragma implementation "StateManager"

#include "audio/audio.h"
#include "audio/events.h"
#include "cutscene/cutscene.h"
#include "data/data_manager.h"
#include "globals.h"
#include "graphics/image.h"
#include "graphics/view.h"
#include "graphics/viewport.h"
#include "graphics_library.h"
#include "hud/hud.h"
#include "hud/pause.h"
#include "levels/hangar.h"
#include "levels/level.h"
#include "main/game_state.h"
#include "main/message_box.h"
#include "main/saved_game.h"
#include "levels/level_numbers.h"
#include "math/vector.h"
#include "math_asm.h"
#include "menus/frontend.h"
#include "menus/song_title.h"
#include "models/model.h"
#include "movie/video.h"
#include "objects/multiplayer.h"
#include "objects/object.h"
#include "objects/object_table.h"
#include "player/player.h"
#include "player/stats.h"
#include "scripts/script.h"
#include "shading/movie_screen.h"
#include "shading/tev.h"
#include "shading/text_images.h"
#include "shading/texts.h"
#include "stdlib.h"
#include "system/pad.h"
#include "weapons/laser.h"
#include "graphics_numbers.h"

enum { RANK_COUNT = 17 };

#define HALF_PI 1.5707964f

// The lines of the page with the rules of a level, by their texts. A race has only the level and the lives, and these are the lines 1 and 2 then.
enum {
    RULE_LEVEL = 1,
    RULE_TIME_LIMIT = 2,
    RULE_TARGET_SCORE = 3,
    RULE_LIVES = 4,
    RULE_WINGMEN = 5,
    RULE_POWER_UPS = 6,
    RULE_WINGMEN_KILLS = 7,
    RULE_NONE = 100 // any number that is none of the others
};

// The lines with what a player starts with, on the page where the crafts are chosen.
enum { CRAFT_RULE_FIRST_WEAPON, CRAFT_RULE_R2_UNIT, CRAFT_RULE_SECOND_WEAPON, CRAFT_RULE_SECOND_LEVEL, CRAFT_RULE_HEALTH, CRAFT_RULE_TARGETING, CRAFT_RULE_COUNT };

// These two draw the parts of the bar for a volume (RS_drawSlider): the first one sets the color, which fades in and out with the bar.
#define SET_SLIDER_COLOR(source)                     \
    color.r = source.r;                              \
    color.g = source.g;                              \
    color.b = source.b;                              \
    color.a = (u8)(source.a * menu->slider_opacity); \
    GXSetChanMatColor(CHANNEL_BOTH_0, color);        \
    GXSetTevColor(GX_TEVREG0, color);                \
    GXSetClipMode(CLIPPING_ON)

#define WRITE_RECTANGLE(left, bottom, right, top) \
    GXBegin(PRIMITIVE_QUADS, 0, 4);               \
    RS_writeFlatPosition(left, bottom);           \
    RS_writeFlatPosition(right, bottom);          \
    RS_writeFlatPosition(right, top);             \
    RS_writeFlatPosition(left, top)

// Main menu: the list of the best players moves. Five of them come from outside, stay for a while and leave again; then the other five do the
// same. When the page is left, those that are shown leave from where they are.
void FrontendCoreImpl::FrontendLeaders::RS_update(TextImage *texts)
{
    if (state == LEADERS_NONE)
        return;

    time += frame_seconds * 0.9f;
    switch (state) {
    case LEADERS_FIRST_COME:
    case LEADERS_SECOND_COME:
        if (time > 1.0f) {
            time = 0.0f;
            offset = 0.0f;
            state++;
        } else {
            float left = 1.0f - time;

            offset = left * left * left * left * left * 500.0f;
        }
        RS_place(texts);
        break;
    case LEADERS_FIRST_STAY:
    case LEADERS_SECOND_STAY:
        if (time > 5.0f) {
            time = 0.0f;
            state++;
        }
        break;
    case LEADERS_FIRST_LEAVE:
    case LEADERS_SECOND_LEAVE:
    case LEADERS_UNKNOWN_8:
    case LEADERS_UNKNOWN_9:
        if (time > 1.0f) {
            time = 0.0f;
            offset = -500.0f;
            if (state == LEADERS_FIRST_LEAVE)
                state++;
            else if (state == LEADERS_SECOND_LEAVE)
                state = LEADERS_FIRST_COME;
            else
                state = LEADERS_NONE;
            RS_show(texts);
        } else {
            offset = time * time * time * time * time * -500.0f;
        }
        RS_place(texts);
        break;
    case LEADERS_CLOSE:
        if (time > 1.0f) {
            state = LEADERS_NONE;
        } else {
            offset = time * time * 500.0f;
            offset = old_offset < 0.0f ? old_offset - offset : old_offset + offset;
            RS_place(texts);
        }
        break;
    }
}

// Main menu: puts the texts of the best players where they are now. The places and the ranks move one way, everything else the other way.
void FrontendCoreImpl::FrontendLeaders::RS_place(TextImage *texts)
{
    RS_textImageSetPosition(&texts[2], 0.109375f, (offset + 145.0f) / 480.0f);

    // There is a fourth kind of medal when he has some of the ace mode: then the columns start further to the left.
    float column = RS_profileCountAceMedals(&current_saved_game, current_saved_game.profile) ? 449.0f : 500.0f;
    float width = 49.0f;

    for (int i = 0; i < 5; i++) {
        float line = i * 50.0f + 145.0f;

        RS_textImageSetPosition(&texts[i * LEADER_TEXT_COUNT + LEADERS_FIRST_TEXT], 0.1796875f, (line - offset) / 480.0f);
        RS_textImageSetPosition(&texts[i * LEADER_TEXT_COUNT + LEADERS_FIRST_TEXT + 1], column / 640.0f, (line - offset) / 480.0f);
        RS_textImageSetPosition(&texts[i * LEADER_TEXT_COUNT + LEADERS_FIRST_TEXT + 2], 0.25f, (line + offset - 12.0f) / 480.0f);
        RS_textImageSetPosition(&texts[i * LEADER_TEXT_COUNT + LEADERS_FIRST_TEXT + 3], (column + 6.0f) / 640.0f, (line - offset) / 480.0f);
        RS_textImageSetPosition(&texts[i * LEADER_TEXT_COUNT + LEADERS_FIRST_TEXT + 4], (column + 6.0f + width) / 640.0f, (line - offset) / 480.0f);
        RS_textImageSetPosition(&texts[i * LEADER_TEXT_COUNT + LEADERS_FIRST_TEXT + 5], (column + 6.0f + width * 2.0f) / 640.0f,
                                (line - offset) / 480.0f);
        RS_textImageSetPosition(&texts[i * LEADER_TEXT_COUNT + LEADERS_FIRST_TEXT + 6], (column + 6.0f + width * 3.0f) / 640.0f,
                                (line - offset) / 480.0f);
    }
}

// Main menu: the names, ranks and medals of five of the best players are written into the texts of their page.
void FrontendCoreImpl::FrontendLeaders::RS_show(TextImage *texts)
{
    char name[256];
    const char *english_ranks[RANK_COUNT] = {
        "Trainee", "Cadet", "Ensign", "Officer", "Lieutenant", "Flight Leader", "Captain", "Squad Leader", "Gold Leader", "Major",
        "Commander", "Colonel", "General", "Line Admiral", "Fleet Admiral", "Allied Commander", "Galactic Allied Commander"
    };
    const char *french_ranks[RANK_COUNT] = {
        "Novice", "Cadet", "Enseigne", "Officier", "Lieutenant", "Commandant d'escadrille", "Capitaine", "Commandant d'escadron",
        "Leader Or", "Major", "Commandant", "Colonel", "G\xe9n\xe9ral", "Amiral de ligne", "Amiral de la flotte", "Commandant alli\xe9",
        "Commandant supr\xeame alli\xe9"
    };
    const char *german_ranks[RANK_COUNT] = {
        "Anf\xe4nger", "Kadett", "F\xe4hnrich", "Offizier", "Lieutenant", "Gruppenf\xfchrer", "Captain", "Staffelf\xfchrer", "Gold 1",
        "Major", "Commander", "Colonel", "General", "Admiral", "Flottenadmiral", "Verb\xfcndeter Commander",
        "Galaktischer verb\xfcndeter Commander"
    };
    const char *italian_ranks[RANK_COUNT] = {
        "Recluta", "Cadetto", "Guardiamarina", "Sottufficiale", "Tenente", "Capo squadriglia", "Capitano", "Caposquadra", "Capo Oro",
        "Maggiore", "Comandante", "Colonnello", "Generale", "Ammiraglio di linea", "Ammiraglio di flotta", "Comandante alleato",
        "Comandante alleato galattico"
    };
    const char *spanish_ranks[RANK_COUNT] = {
        "Aprendiz", "Cadete", "Alf\xe9rez", "Oficial", "Teniente", "Jefe Vuelo", "Capit\xe1n", "Jefe Escuadr\xf3n", "Jefe Oro", "Mayor",
        "Comandante", "Coronel", "General", "Almirante L\xednea", "Almirante Flota", "Comandante Aliado",
        "Comandante Aliado Gal\xe1" "ctico"
    };
    // The points that each rank needs: 3, 6 and 10 for a medal. The last two are also about the training and the medals of the ace mode, see below.
    unsigned char needed_points[RANK_COUNT] = {0, 7, 11, 16, 25, 36, 43, 51, 61, 71, 81, 91, 110, 130, 140, 150, 150};
    u16 text[256];
    u16 rank_name[256];
    u16 format[256];
    int first;

    if (state == LEADERS_FIRST_COME) {
        first = 0;
        RS_textImageSetFont(&texts[2], RS_textGetFont("FrntEnd_opts_leaders_firstFive"));
        RS_textImageSetText(&texts[2], RS_textFind("FrntEnd_opts_leaders_firstFive")->text);
        shows_first = 1;
    } else {
        first = 5;
        RS_textImageSetText(&texts[2], RS_textFind("FrntEnd_opts_leaders_secondFive")->text);
        RS_textImageSetFont(&texts[2], RS_textGetFont("FrntEnd_opts_leaders_secondFive"));
        shows_first = 0;
    }

    for (int i = 0; i < 5; i++) {
        const HighScore *score = current_saved_game.RS_getHighScore(i + first);

        // A character from 1 to 4 chooses one of the text's colors for the letters after it.
        sprintf(name, "%s%c%c%c", "\x01", score->name[0], score->name[1], score->name[2]);
        RS_textImageSetNarrowText(&texts[i * LEADER_TEXT_COUNT + LEADERS_FIRST_TEXT], name);

        int points = score->bronze_count * 3 + score->silver_count * 6 + score->gold_count * 10;
        int rank;

        for (rank = RANK_COUNT - 1; rank >= 0; rank--) {
            if (points >= needed_points[rank])
                break;
        }
        // All gold medals: one rank more if he has completed at least one part of the training, and one more with all medals of the ace mode.
        if (rank == RANK_COUNT - 1) {
            rank = RANK_COUNT - 3;
            if (score->flags & SAVED_FLAG_TRAINING_ALL)
                rank = RANK_COUNT - 2;
            if (score->last_medal_count == 15)
                rank++;
        }

        RS_textToWide(format, "%s\n%s");

        int language = RS_gamehubGetLanguage(SETTING_LANGUAGE);

        if (language == LANGUAGE_FRENCH)
            RS_textToWide(rank_name, french_ranks[rank]);
        else if (language == LANGUAGE_GERMAN)
            RS_textToWide(rank_name, german_ranks[rank]);
        else if (language == LANGUAGE_ITALIAN)
            RS_textToWide(rank_name, italian_ranks[rank]);
        else if (language == LANGUAGE_SPANISH)
            RS_textToWide(rank_name, spanish_ranks[rank]);
        else
            RS_textToWide(rank_name, english_ranks[rank]);
        RS_textFormat(text, format, RS_textFind(level_name_texts[score->level])->text, rank_name);
        RS_textImageSetText(&texts[i * LEADER_TEXT_COUNT + LEADERS_FIRST_TEXT + 2], text);

        sprintf(name, "\x04%d", score->bronze_count);
        RS_textImageSetNarrowText(&texts[i * LEADER_TEXT_COUNT + LEADERS_FIRST_TEXT + 3], name);
        sprintf(name, "\x04%d", score->silver_count);
        RS_textImageSetNarrowText(&texts[i * LEADER_TEXT_COUNT + LEADERS_FIRST_TEXT + 4], name);
        sprintf(name, "\x04%d", score->gold_count);
        RS_textImageSetNarrowText(&texts[i * LEADER_TEXT_COUNT + LEADERS_FIRST_TEXT + 5], name);
        if (RS_profileCountAceMedals(&current_saved_game, current_saved_game.profile)) {
            sprintf(name, "\x04%d", score->last_medal_count);
            RS_textImageSetNarrowText(&texts[i * LEADER_TEXT_COUNT + LEADERS_FIRST_TEXT + 6], name);
        } else {
            RS_textImageSetVisible(&texts[i * LEADER_TEXT_COUNT + LEADERS_FIRST_TEXT + 6], 0);
        }
    }
}

// Main menu: draws the screen above a saved game.
void FrontendCoreImpl::OBJfrontendSelectGame::RS_draw(int mode)
{
    if (hidden == -1 || !model_handle)
        return;

    Matrix34 matrix;
    Matrix34 picture_matrix; // where the picture is in the movie, which shows many at once: four next to each other, in four or five rows from the top down
    float x;
    float y;
    float height;

    Mtx43ToMtxScaled(&transform, matrix);
    if (has_five_rows) {
        x = (picture & 3) * 0.25f;
        y = 0.8f - (picture >> 2) * 0.2f;
        height = 0.2f;
    } else {
        x = (picture & 3) * 0.25f;
        y = 0.75f - (picture >> 2) * 0.25f;
        height = 0.25f;
    }
    RS_memClear(picture_matrix, sizeof(picture_matrix));
    picture_matrix[0][0] = 0.25f;
    picture_matrix[0][3] = x;
    picture_matrix[1][1] = height;
    picture_matrix[1][3] = y;
    RS_materialLoadCoordMatrix(material, 0, picture_matrix);
    RS_materialSetMovieBrightness(material, opacity);
    if (is_used)
        RS_modelInstanceSetColor(model_handle, 255, 255, 255, 255);
    else
        RS_modelInstanceSetColor(model_handle, 0, 0, 0, 255);
    switch (mode) {
    case 1:
        RS_modelInstanceDraw(model_handle, 0, 0, matrix, INSTANCE_FLAG_AT_ONCE, 0.0f, 0);
        RS_modelInstanceDraw(model_handle, 1, 0, matrix, INSTANCE_FLAG_AT_ONCE, 1.0f, 0);
        break;
    case 0:
        RS_objectDrawModel(*this, 0, model_handle);
        break;
    }
}

// Main menu: draws the sign of the Rebels for a saved game that wasn't started.
void FrontendCoreImpl::OBJfrontendSelectGameRebelLogo::RS_draw(int mode)
{
    if (hidden == -1 || !model_handle)
        return;

    Matrix34 matrix;
    Matrix34 picture_matrix; // where the picture is in the movie, which shows many at once: four next to each other, in four or five rows from the top down
    float x;
    float y;
    float height;

    Mtx43ToMtxScaled(&transform, matrix);
    if (has_five_rows) {
        x = (picture & 3) * 0.25f;
        y = 0.8f - (picture >> 2) * 0.2f;
        height = 0.2f;
    } else {
        x = (picture & 3) * 0.25f;
        y = 0.75f - (picture >> 2) * 0.25f;
        height = 0.25f;
    }
    RS_memClear(picture_matrix, sizeof(picture_matrix));
    picture_matrix[0][0] = 0.25f;
    picture_matrix[0][3] = x;
    picture_matrix[1][1] = height;
    picture_matrix[1][3] = y;
    RS_materialLoadCoordMatrix(material, 0, picture_matrix);
    switch (mode) {
    case 1:
        RS_modelInstanceDraw(model_handle, 0, 0, matrix, INSTANCE_FLAG_AT_ONCE, 0.0f, 0);
        RS_modelInstanceDraw(model_handle, 1, 0, matrix, INSTANCE_FLAG_AT_ONCE, 1.0f, 0);
        break;
    case 0:
        RS_objectDrawModel(*this, 0, model_handle);
        break;
    }
}

// Makes the models of the menu in which a saved game is chosen.
void FrontendCoreImpl::FrontendGames::RS_load()
{
    for (int i = 0; i < SHOWN_GAME_COUNT; i++) {
        games[i] = new OBJfrontendSelectGame(GRP_ROCKETS);
        games[i]->RS_init();
        logos[i] = new OBJfrontendSelectGameRebelLogo(GRP_ROCKETS);
        logos[i]->RS_init();
    }

    games[0]->RS_changeTransform().scale = GAME_SCALE;
    games[0]->RS_applyTransform();
    logos[0]->RS_changeTransform().scale = LOGO_SCALE * GAME_SCALE;
    logos[0]->RS_applyTransform();
}

// Main menu: gives the shown saved games the pictures of the levels that their players chose last. The first one shows the profile that is used, the others those
// after it. A game that wasn't started has the sign of the Rebels in place of a picture.
void FrontendCoreImpl::FrontendGames::RS_show()
{
    int profile = current_saved_game.profile;

    for (int i = 0; i < SHOWN_GAME_COUNT; i++) {
        int picture;
        int is_used;

        if (current_saved_game.profiles[profile].is_used == 1) {
            // The numbers of the levels are not in the order of the pictures, see campaign_level and coop_level.
            if (first_profile) {
                // The games of two players.
                picture = current_saved_game.profiles[profile].coop_level;
                if (picture <= LEVEL_NUMBER_COOP_10_DS2)
                    picture -= LEVEL_NUMBER_COOP_01_DS1 - 1;
                else if (picture == LEVEL_NUMBER_COOP_11_FALCON_GUNNER)
                    picture = 11;
                else if (picture == LEVEL_NUMBER_COOP_12_ASTEROIDS)
                    picture = 12;
                else
                    picture = 15;
                if (picture <= 0)
                    picture = 1;
            } else {
                switch (current_saved_game.profiles[profile].campaign_level) {
                case LEVEL_NUMBER_W_01_BAKURA:
                    picture = 1;
                    break;
                case LEVEL_NUMBER_E_01_LUKE:
                    picture = 2;
                    break;
                case LEVEL_NUMBER_E_02_HAN:
                    picture = 3;
                    break;
                case LEVEL_NUMBER_W_02_EP2:
                    picture = 5;
                    break;
                case LEVEL_NUMBER_W_03_OMEGA3AND4:
                    picture = 9;
                    break;
                case LEVEL_NUMBER_W_04_OMEGA4:
                    picture = 13;
                    break;
                case LEVEL_NUMBER_W_05_FONDOR_SHIPYARDS:
                    picture = 17;
                    break;
                case LEVEL_NUMBER_B_01_DEATH_STAR_ESCAPE:
                    picture = 6;
                    break;
                case LEVEL_NUMBER_B_02_HOTH:
                    picture = 10;
                    break;
                case LEVEL_NUMBER_B_03_BESPIN:
                    picture = 14;
                    break;
                case LEVEL_NUMBER_B_04_DAGOBAH:
                    picture = 18;
                    break;
                case LEVEL_NUMBER_B_05_SARLACC_PIT:
                    picture = 7;
                    break;
                case LEVEL_NUMBER_B_06_EXECUTOR:
                    picture = 11;
                    break;
                case LEVEL_NUMBER_B_07_ENDURANCE:
                    picture = 15;
                    break;
                case LEVEL_NUMBER_L_02_DANTOOINE:
                    picture = 4;
                    break;
                case LEVEL_NUMBER_L_03_RALLTIIR:
                    picture = 8;
                    break;
                case LEVEL_NUMBER_L_04_RALLTIIR_PART2:
                    picture = 12;
                    break;
                case LEVEL_NUMBER_L_06_HOTH:
                    picture = 16;
                    break;
                case LEVEL_NUMBER_TRAINING:
                    picture = 19;
                    break;
                case LEVEL_NUMBER_L_01_YAVIN:
                    picture = 0;
                    break;
                default:
                    picture = 0;
                    break;
                }
            }
            is_used = 1;
        } else {
            picture = 1;
            is_used = 0;
        }
        games[i]->picture = picture;
        games[i]->is_used = is_used;
        if (is_used)
            logos[i]->hidden = -1;
        else
            logos[i]->hidden = 0;

        profile++;
        if (profile == first_profile + SHOWN_GAME_COUNT)
            profile = first_profile;
    }
}

// Main menu: moves the five saved games that are shown.
void FrontendCoreImpl::FrontendGames::RS_update()
{
    int i;

    if (state == GAMES_MOVE) {
        move_time += frame_seconds * 1.6f;
        if (move_time >= 1.0f) {
            state = GAMES_STILL;
            move_time = 0.0f;
            games[0]->RS_changeTransform().scale = GAME_SCALE;
            games[0]->RS_applyTransform();
            games[1]->RS_changeTransform().scale = GAME_SCALE * 0.5f;
            games[1]->RS_applyTransform();
            games[4]->RS_changeTransform().scale = GAME_SCALE * 0.5f;
            games[3]->RS_applyTransform(); // BUG: the scale of games[4] was changed

            // Now all of them stand at their first places again, and what they show moves on instead: the pictures of the signs here, those of the games when
            // RS_updateSelectGame has chosen the next profile and calls RS_show.
            if (direction == 0) {
                unsigned char first = logos[0]->picture;

                for (i = 0; i < SHOWN_GAME_COUNT - 1; i++)
                    logos[i]->RS_setPicture(logos[i + 1]->picture);
                logos[i]->picture = first;
                RS_eventPlay("frontend_move");
            } else {
                unsigned char last = logos[SHOWN_GAME_COUNT - 1]->picture;

                for (i = SHOWN_GAME_COUNT - 1; i > 0; i--)
                    logos[i]->RS_setPicture(logos[i - 1]->picture);
                logos[i]->picture = last;
                RS_eventPlay("frontend_move");
            }
        }
    }

    for (i = 0; i < SHOWN_GAME_COUNT; i++) {
        Vec2 place;
        Transform &transform = games[i]->RS_changeTransform();

        RS_getPlace(i, &place, &transform.scale);
        transform.position.u.values[0] = place.values[0];
        transform.position.u.values[1] = place.values[1];
        // The one at the front goes, the one that takes its place comes.
        if (i == 0)
            games[i]->opacity = 1.0f - move_time;
        else if ((i == 1 && direction == 0) || (i == 4 && direction == 1))
            games[i]->opacity = move_time;

        Transform &logo_transform = logos[i]->RS_changeTransform();

        logo_transform.position.u.values[0] = transform.position.u.values[0];
        logo_transform.position.u.values[1] = transform.position.u.values[1];
        logo_transform.scale = transform.scale * LOGO_SCALE;
        games[i]->RS_applyTransform();
        logos[i]->RS_applyTransform();
    }

    if (state == GAMES_LEAVE) {
        state = GAMES_NONE;
        for (i = 0; i < SHOWN_GAME_COUNT; i++) {
            games[i]->hidden = -1;
            logos[i]->hidden = -1;
        }
    }
}

// Where a game stands: the first one is the large one at the left, the others are in a row above it.
static inline void RS_getRestPlace(int number, Vec2 *place)
{
    if (number == 0) {
        place->values[0] = -20.0f * 1.12f;
        place->values[1] = 0.0f;
    } else {
        place->values[0] = (-50.0f + number * 20.0f) * 1.12f;
        place->values[1] = 18.0f * 1.12f;
    }
}

// Main menu: where one of the five saved games is now, and how big. While they move, the one that leaves the front and the one that takes its place go along
// a quarter of an ellipse and change their size, the other three go straight on in their row.
void FrontendCoreImpl::FrontendGames::RS_getPlace(int number, Vec2 *place, float *scale)
{
    RS_getRestPlace(number, place);
    if (state == GAMES_STILL)
        return;

    int next;

    if (direction == 1) {
        next = number + 1;
        if (next == SHOWN_GAME_COUNT)
            next = 0;
    } else {
        next = number - 1;
        if (next < 0)
            next = SHOWN_GAME_COUNT - 1;
    }

    Vec2 next_place;

    RS_getRestPlace(next, &next_place);
    if (number == 0) {
        float x = next_place.values[0] - place->values[0];
        float slope = next_place.values[1] - place->values[1];

        if (RS_abs(x) > 0.01f)
            slope /= RS_abs(x);
        else
            slope = 1.0f;

        float distance = RS_abs(x);

        place->values[0] += x * sinf(move_time * HALF_PI);
        place->values[1] = next_place.values[1] - distance * cosf(move_time * HALF_PI) * slope;

        float left = 1.0f - move_time;

        *scale = left * left * left * (GAME_SCALE * 0.5f) + GAME_SCALE * 0.5f;
    } else if ((number == 1 && direction == 0) || (number == 4 && direction == 1)) {
        float x = next_place.values[0] - place->values[0];
        float slope = RS_abs(next_place.values[1] - place->values[1]);

        if (RS_abs(x) > 0.01f)
            slope /= RS_abs(x);
        else
            slope = 1.0f;

        float distance = RS_abs(x);

        place->values[0] = next_place.values[0] - x * cosf(move_time * HALF_PI);
        place->values[1] -= distance * sinf(move_time * HALF_PI) * slope;
        *scale = move_time * move_time * move_time * (GAME_SCALE * 0.5f) + GAME_SCALE * 0.5f;
    } else {
        place->values[0] += (next_place.values[0] - place->values[0]) * move_time;
        place->values[1] += (next_place.values[1] - place->values[1]) * move_time;
        *scale = GAME_SCALE * 0.5f;
    }
}

// Makes a picture one of the letters of a font.
static inline void RS_fontSetPicture(Font *font, unsigned short letter, LoadedTexture *picture, int before, int after, int drop, int has_shadow,
                                     float scale)
{
    RS_fontSetLetterPicture(font, letter, picture, before, after, drop, has_shadow, scale);
}

// The main menu starts: makes everything that its pages use, then shows the first one.
int FrontendCoreImpl::OrthoStateManager::RS_start()
{
    int i;
    int j;

    unk_56 = 1;
    RS_frontendCoreCreateTexts(core);
    menu = new FrontendMenu;
    RS_useSet(0);
    menu->first_lines[0] = 0;
    menu->last_lines[0] = 0;
    menu->text_count = 0;
    menu->selections[0] = 0;
    menu->background_model = BACKGROUND_MODEL_NONE;
    menu->next_background_model = BACKGROUND_MODEL_KEEP;
    menu->craft_model = CRAFT_MODEL_NONE;
    menu->next_craft_model = CRAFT_MODEL_KEEP;
    menu->model_numbers[0] = MODEL_NONE;
    menu->model_numbers[1] = MODEL_NONE;
    menu->next_model = MODEL_KEEP;
    menu->opacity = 255.0f;
    menu->unk_c = 0;
    menu->texts_fade_first = 0;
    menu->models_leave_first = 0;
    menu->has_medals = 0;
    menu->next_wipe = WIPE_DONE;
    menu->is_slider_on = 0;
    menu->slider_level = 0.0f;
    menu->slider_opacity = 0.0f;
    menu->slider_y = 0.0f;
    menu->waits_for_model = 0;
    menu->time = 0.0f;
    menu->next_background_movie = BACKGROUND_MOVIE_KEEP;
    menu->background_movie = 23;
    menu->demo_movie = 0;
    menu->background_movie_opacity = 0.0f;
    menu->is_movie_on = 0;
    menu->text_align_mode = 0;
    menu->is_drawing_picture = 0;
    menu->returns_to_main = 0;
    if (!current_saved_game.has_requirements)
        RS_saveLoadAceRequirements(&current_saved_game);

    for (i = 0; i < 2; i++) {
        for (j = 0; j < FRONTEND_TEXT_COUNT; j++)
            menu->text_x[i][j] = -1.0f;
        for (j = 0; j < 4; j++)
            menu->repeat_times[i].times[j] = 0.0f;
    }
    for (j = 0; j < 40; j++)
        menu->is_locked[j] = 0;

    for (int set = 0; set < 2; set++) {
        RS_useSet(set);
        for (i = 0; i < FRONTEND_TEXT_COUNT; i++) {
            RS_textImageSetShadow(&core->texts[i], 0, 4.0f, 4.0f, 0.3f);
            RS_textImageSetWrap(&core->texts[i], 0, 1.0f);
            menu->text_opacities[i] = 0.0f;
            menu->text_lights[i] = 0.0f;
            menu->text_leaders[i] = -1;
            menu->text_parts[i] = 255;
            menu->text_slides[i] = 0.0f;
            menu->text_columns[i] = 0;
        }
    }

    LightSetOptions options;

    RS_memClear(&options, sizeof(options));

    LightColor color = {45, 43, 40, 0};

    options.flags = LIGHT_SET_HAS_MAPS;
    options.ambient_color = color;
    menu->light_sets[0] = RS_lightSetCreate("frontendmedal", &options);
    options.flags = 0;
    menu->light_sets[1] = RS_lightSetCreate("frontendhelmet", &options);

    for (i = 0; i < MEDAL_MODEL_COUNT; i++) {
        menu->medals[i] = OBJfrontendMedal::RS_create(GRP_LASER_ION);
        menu->medals[i]->RS_initWithLight(i, menu->light_sets[0]);
    }
    for (j = 0; j < 2; j++) {
        for (i = 0; i < FRONTEND_MODEL_COUNT; i++) {
            menu->model_sets[j][i] = OBJfrontendAnim::RS_create(GRP_LASER_ION);
            menu->model_sets[j][i]->RS_init(i);
            menu->model_sets[j][i]->set = j;
        }
    }
    for (i = 0; i < 2; i++) {
        menu->versus_crafts[i] = OBJfrontendWireframeModel::RS_create(GRP_LASER_ION);
        menu->versus_crafts[i]->RS_init();
    }
    menu->helmet = OBJfrontendHelmet::RS_create(GRP_LASER_ION);
    menu->helmet->RS_init(menu->light_sets[1]);

    menu->streak.RS_load();
    menu->arcs.RS_load();
    menu->bars[0].RS_setColor(144, 39, 63, 128);
    menu->bars[1].RS_setColor(176, 139, 51, 128);
    menu->pictures.RS_setHalfSize(0);
    menu->pictures.RS_setBlur(2.3f, 0);
    menu->pictures.color = menu_glow_color;
    menu->pictures.RS_setAlphas(200, 255);
    for (i = 0; i < 2; i++)
        menu->overlay_viewports[i] = 0;

    menu->font = RS_textGetFont("FranklinGotCdITC_24_400_N");
    menu->franklin_font = RS_fontLoadByFamily("FranklinGothicNo2", 24, 400, 0, 0, 0);
    menu->small_franklin_font = RS_fontLoadByFamily("FranklinGothicNo2", 12, 400, 0, 0, 0);
    menu->starwars_font = RS_fontLoadByFamily("STARWARS", 24, 400, 0, 0, 0);

    // The medals and the large words are letters of the font. Some languages have pictures of their own. The first three are the medals, the last one that of the
    // ace mode.
    for (i = 0; i < LETTER_PICTURE_COUNT; i++) {
        char name[128];

        sprintf(name, "%s_%s", letter_picture_names[i], RS_gamehubGetLanguageCode(SETTING_LANGUAGE));

        TextureFile *file = RS_textureFind(name, 0);

        if (!file)
            file = RS_textureFind(letter_picture_names[i], 0);
        RS_textureInit(&menu->letter_pictures[i], file, 1);
        if (i <= 2)
            RS_fontSetPicture(menu->font, i + FIRST_LETTER_PICTURE, &menu->letter_pictures[i], 10, -10, -6, 1, 0.7f);
        else if (i == LETTER_PICTURE_COUNT - 1)
            RS_fontSetPicture(menu->font, i + FIRST_LETTER_PICTURE, &menu->letter_pictures[i], 10, -10, -6, 1, 0.7f);
        else
            RS_fontSetPicture(menu->font, i + FIRST_LETTER_PICTURE, &menu->letter_pictures[i], 0, 0, 0, 1, 1.0f);
    }

    for (i = 0; i < 2; i++)
        menu->transition.images[i].RS_init(transition_image_names[i], 1);
    menu->games.RS_load();
    RS_setPageMethods();

    int part;
    int level = RS_levelHistoryGet(&part, 1);

    if (level == LEVEL_NUMBER_FRONTEND && part == MENU_CREDITS)
        level = RS_levelHistoryGet(&part, 2);
    menu->level = level;
    menu->level_part = part;

    // Which page comes first depends on the level that was just played, by its number, and on how it ended. versus.result: VERSUS_GIVEN_UP: it was left in the
    // pause menu; 254 and 255: the second or the first player had no lives left. The scripts of the levels set it too.
    if ((menu->level >= LEVEL_NUMBER_E_01_LUKE && menu->level <= LEVEL_NUMBER_W_05_FONDOR_SHIPYARDS) || (menu->level >= LEVEL_NUMBER_B_01_DEATH_STAR_ESCAPE && menu->level <= LEVEL_NUMBER_B_07_ENDURANCE) || menu->level == LEVEL_NUMBER_TRAINING)
        versus.type = VERSUS_TYPE_CAMPAIGN;
    else if (menu->level >= LEVEL_NUMBER_COOP_01_DS1 && menu->level <= LEVEL_NUMBER_COOP_15_ENDURANCE)
        versus.type = VERSUS_TYPE_COOP;
    else if (menu->level >= LEVEL_NUMBER_VS_RAC_F_DEATH_STAR_TRENCH && menu->level <= LEVEL_NUMBER_VS_RAC_S_TATOOINE)
        versus.type = VERSUS_TYPE_RACE;
    else if (menu->level >= LEVEL_NUMBER_VS_DOG_F_DEATH_STAR2 && menu->level <= LEVEL_NUMBER_VS_TAG_F_TATOOINE)
        versus.type = VERSUS_TYPE_VERSUS;

    if (returns_to_features) {
        returns_to_features = 0;
        RS_startPage(PAGE_SPECIAL_FEATURES, 0);
    } else if (versus.type == VERSUS_TYPE_CAMPAIGN) {
        if (menu->level == LEVEL_NUMBER_FRONTEND)
            RS_startPage(PAGE_SELECT_GAME, 0);
        else if (menu->level == LEVEL_NUMBER_TRAINING)
            RS_startPage(PAGE_TRAINING, 0);
        else if (versus.result == VERSUS_GIVEN_UP)
            RS_startPage(PAGE_LOST, 0);
        else if (core->flags & FRONTEND_LEVEL_WON)
            RS_startPage(PAGE_WON, 0);
        else if (versus.result == VERSUS_FIRST_OUT && menu->level != LEVEL_NUMBER_B_07_ENDURANCE)
            RS_startPage(PAGE_GAME_OVER, 0);
        else
            RS_startPage(PAGE_LOST, 0);
    } else if (versus.type == VERSUS_TYPE_VERSUS) {
        if (versus.result == VERSUS_GIVEN_UP)
            RS_startPage(PAGE_VERSUS_LEVELS, 0);
        else
            RS_startPage(PAGE_VERSUS_SCORES, 0);
    } else if (versus.type == VERSUS_TYPE_RACE) {
        if (versus.result == VERSUS_GIVEN_UP)
            RS_startPage(PAGE_VERSUS_LEVELS, 0);
        else
            RS_startPage(PAGE_VERSUS_RACE_RESULT, 0);
    } else if (versus.type == VERSUS_TYPE_COOP) {
        if (menu->level == LEVEL_NUMBER_FRONTEND)
            RS_setPage(PAGE_SELECT_GAME, 0);
        else if (versus.result == VERSUS_GIVEN_UP)
            RS_startPage(PAGE_LOST, 0);
        else if (core->flags & FRONTEND_LEVEL_WON)
            RS_startPage(PAGE_WON, 0);
        else if (versus.result == VERSUS_SECOND_OUT || versus.result == VERSUS_FIRST_OUT)
            RS_startPage(PAGE_GAME_OVER, 0);
        else
            RS_startPage(PAGE_LOST, 0);
    } else {
        RS_startPage(PAGE_CANT_SAVE, 0);
    }
    core->flags &= FRONTEND_LEVEL_WON;
    return 0;
}

// Main menu: it ends. Frees its memory, its fonts and its lights.
int FrontendCoreImpl::OrthoStateManager::RS_end()
{
    int i;

    RS_frontendFreePageMethods(this);
    if (menu) {
        for (i = 0; i < LETTER_PICTURE_COUNT; i++)
            RS_fontRemoveLetterPicture(menu->font, i + FIRST_LETTER_PICTURE);
        RS_fontRelease(menu->franklin_font);
        RS_fontRelease(menu->small_franklin_font);
        RS_fontRelease(menu->starwars_font);
        RS_lightSetFree(menu->light_sets[0]);
        RS_lightSetFree(menu->light_sets[1]);
        for (i = 0; i < 2; i++) {
            if (menu->overlay_viewports[i]) {
                delete menu->overlay_viewports[i];
                menu->overlay_viewports[i] = 0;
            }
        }
        delete menu;
        menu = 0;
        RS_frontendFreeSidePictures();
    }
    RS_frontendCoreFreeTexts(core);
    return 0;
}

// Main menu: which method starts each page, and which one it has each frame. PAGE_NONE has none.
void FrontendCoreImpl::OrthoStateManager::RS_setPageMethods()
{
    start_methods = new PageMethod[PAGE_COUNT];
    start_methods[PAGE_UNK_0] = &OrthoStateManager::RS_startPage0;
    start_methods[PAGE_UNK_1] = &OrthoStateManager::RS_startPage1;
    start_methods[PAGE_UNK_2] = &OrthoStateManager::RS_startPage2;
    start_methods[PAGE_MAIN] = &OrthoStateManager::RS_startMain;
    start_methods[PAGE_LEVEL] = &OrthoStateManager::RS_startLevelPage;
    start_methods[PAGE_MENU] = &OrthoStateManager::RS_startMenuPage;
    start_methods[PAGE_VERSUS_MENU] = &OrthoStateManager::RS_startVersusKinds;
    start_methods[PAGE_VERSUS_LEVELS] = &OrthoStateManager::RS_startVersusRules;
    start_methods[PAGE_RESET_VERSUS_RULES] = &OrthoStateManager::RS_startResetVersusRules;
    start_methods[PAGE_VERSUS_CRAFTS] = &OrthoStateManager::RS_startVersusCrafts;
    start_methods[PAGE_VERSUS_SCORES] = &OrthoStateManager::RS_startVersusScores;
    start_methods[PAGE_VERSUS_RACE_RESULT] = &OrthoStateManager::RS_startVersusRaceResult;
    start_methods[PAGE_OPTIONS] = &OrthoStateManager::RS_startOptions;
    start_methods[PAGE_LEADERS] = &OrthoStateManager::RS_startLeaders;
    start_methods[PAGE_PASSCODES] = &OrthoStateManager::RS_startPasscodes;
    start_methods[PAGE_GAME_SETTINGS] = &OrthoStateManager::RS_startGameSettings;
    start_methods[PAGE_VIDEO_SETTINGS] = &OrthoStateManager::RS_startVideoSettings;
    start_methods[PAGE_SOUND_SETTINGS] = &OrthoStateManager::RS_startSoundSettings;
    start_methods[PAGE_LANGUAGES] = &OrthoStateManager::RS_startLanguages;
    start_methods[PAGE_SPECIAL_FEATURES] = &OrthoStateManager::RS_startSpecialFeatures;
    start_methods[PAGE_RESET_GAME_SETTINGS] = &OrthoStateManager::RS_startResetGameSettings;
    start_methods[PAGE_VOLUME] = &OrthoStateManager::RS_startVolume;
    start_methods[PAGE_RESET_SOUND_SETTINGS] = &OrthoStateManager::RS_startResetSoundSettings;
    start_methods[PAGE_PROGRESSIVE] = &OrthoStateManager::RS_startProgressive;
    start_methods[PAGE_INTERLACE] = &OrthoStateManager::RS_startInterlace;
    start_methods[PAGE_RESET_VIDEO_SETTINGS] = &OrthoStateManager::RS_startResetVideoSettings;
    start_methods[PAGE_MOVIE] = &OrthoStateManager::RS_startMovie;
    start_methods[PAGE_GALLERY] = &OrthoStateManager::RS_startGallery;
    start_methods[PAGE_CANT_SAVE] = &OrthoStateManager::RS_startCantSave;
    start_methods[PAGE_SAVE] = &OrthoStateManager::RS_startSave;
    start_methods[PAGE_SELECT_GAME] = &OrthoStateManager::RS_startSelectGame;
    start_methods[PAGE_NAMES] = &OrthoStateManager::RS_startNames;
    start_methods[PAGE_CONFIRM_NAMES] = &OrthoStateManager::RS_startConfirmNames;
    start_methods[PAGE_ERASE_GAME] = &OrthoStateManager::RS_startEraseGame;
    start_methods[PAGE_WON] = &OrthoStateManager::RS_startWon;
    start_methods[PAGE_LOST] = &OrthoStateManager::RS_startLost;
    start_methods[PAGE_RESULTS] = &OrthoStateManager::RS_missionEndScreen;
    start_methods[PAGE_GAME_OVER] = &OrthoStateManager::RS_startGameOver;
    start_methods[PAGE_TRAINING] = &OrthoStateManager::RS_startTraining;

    update_methods = new PageMethod[PAGE_COUNT];
    update_methods[PAGE_UNK_0] = &OrthoStateManager::RS_updatePage0;
    update_methods[PAGE_UNK_1] = &OrthoStateManager::RS_updatePage1;
    update_methods[PAGE_UNK_2] = &OrthoStateManager::RS_updatePage2;
    update_methods[PAGE_MAIN] = &OrthoStateManager::RS_updateMain;
    update_methods[PAGE_LEVEL] = &OrthoStateManager::RS_updateLevelPage;
    update_methods[PAGE_MENU] = &OrthoStateManager::RS_updateMenuPage;
    update_methods[PAGE_VERSUS_MENU] = &OrthoStateManager::RS_updateVersusKinds;
    update_methods[PAGE_VERSUS_LEVELS] = &OrthoStateManager::RS_updateVersusRules;
    update_methods[PAGE_RESET_VERSUS_RULES] = &OrthoStateManager::RS_updateResetVersusRules;
    update_methods[PAGE_VERSUS_CRAFTS] = &OrthoStateManager::RS_updateVersusCrafts;
    update_methods[PAGE_VERSUS_SCORES] = &OrthoStateManager::RS_updateVersusScores;
    update_methods[PAGE_VERSUS_RACE_RESULT] = &OrthoStateManager::RS_updateVersusRaceResult;
    update_methods[PAGE_OPTIONS] = &OrthoStateManager::RS_updateOptions;
    update_methods[PAGE_LEADERS] = &OrthoStateManager::RS_updateLeaders;
    update_methods[PAGE_PASSCODES] = &OrthoStateManager::RS_updatePasscodes;
    update_methods[PAGE_GAME_SETTINGS] = &OrthoStateManager::RS_updateGameSettings;
    update_methods[PAGE_VIDEO_SETTINGS] = &OrthoStateManager::RS_updateVideoSettings;
    update_methods[PAGE_SOUND_SETTINGS] = &OrthoStateManager::RS_updateSoundSettings;
    update_methods[PAGE_LANGUAGES] = &OrthoStateManager::RS_updateLanguages;
    update_methods[PAGE_SPECIAL_FEATURES] = &OrthoStateManager::RS_updateSpecialFeatures;
    update_methods[PAGE_RESET_GAME_SETTINGS] = &OrthoStateManager::RS_updateResetGameSettings;
    update_methods[PAGE_VOLUME] = &OrthoStateManager::RS_updateVolume;
    update_methods[PAGE_RESET_SOUND_SETTINGS] = &OrthoStateManager::RS_updateResetSoundSettings;
    update_methods[PAGE_PROGRESSIVE] = &OrthoStateManager::RS_updateProgressive;
    update_methods[PAGE_INTERLACE] = 0;
    update_methods[PAGE_RESET_VIDEO_SETTINGS] = &OrthoStateManager::RS_updateResetVideoSettings;
    update_methods[PAGE_MOVIE] = &OrthoStateManager::RS_updateMovie;
    update_methods[PAGE_GALLERY] = &OrthoStateManager::RS_updateGallery;
    update_methods[PAGE_CANT_SAVE] = &OrthoStateManager::RS_updateCantSave;
    update_methods[PAGE_SAVE] = &OrthoStateManager::RS_updateSave;
    update_methods[PAGE_SELECT_GAME] = &OrthoStateManager::RS_updateSelectGame;
    update_methods[PAGE_NAMES] = &OrthoStateManager::RS_updateNames;
    update_methods[PAGE_CONFIRM_NAMES] = &OrthoStateManager::RS_updateConfirmNames;
    update_methods[PAGE_ERASE_GAME] = &OrthoStateManager::RS_updateEraseGame;
    update_methods[PAGE_WON] = &OrthoStateManager::RS_updateWon;
    update_methods[PAGE_LOST] = &OrthoStateManager::RS_updateLost;
    update_methods[PAGE_RESULTS] = &OrthoStateManager::RS_updateResults;
    update_methods[PAGE_GAME_OVER] = &OrthoStateManager::RS_updateGameOver;
    update_methods[PAGE_TRAINING] = &OrthoStateManager::RS_updateTraining;
}

// Main menu: goes to another page, to a line there. The page that is on ends: what it shows in the background goes away.
void FrontendCoreImpl::OrthoStateManager::RS_setPage(unsigned char new_page, unsigned char selection)
{
    int i;

    menu->next_page = new_page;
    menu->page_delay = 0.0f;
    menu->next_selection = selection;
    menu->waits_for_model = 1;
    // On the way to these pages, and from the options to any page, the models leave first, and the pages change with a transition.
    if (new_page == PAGE_OPTIONS || new_page == PAGE_MAIN || new_page == PAGE_LEVEL || new_page == PAGE_MENU || new_page == PAGE_VERSUS_MENU
        || (new_page == PAGE_VERSUS_LEVELS && page != PAGE_RESET_VERSUS_RULES) || new_page == PAGE_VERSUS_CRAFTS || page == PAGE_OPTIONS) {
        menu->models_leave_first = 1;
        menu->next_wipe = 0;
    }
    if (menu->models_leave_first) {
        menu->old_background_model = menu->background_model;
        RS_setModels(MODEL_NONE, BACKGROUND_MODEL_NONE, CRAFT_MODEL_NONE, 0);
    }
    // The next page is set up in the other set of texts and models, while the old one is still seen.
    if (menu->next_wipe != WIPE_DONE) {
        RS_useSet(menu->set ^ 1);
        menu->transition.RS_startAny();
        menu->next_wipe = WIPE_DONE;
        menu->arcs.RS_hide();
    }
    if (menu->has_medals) {
        for (i = 0; i < MEDAL_MODEL_COUNT; i++)
            RS_frontendMedalHide(menu->medals[i]);
        menu->has_medals = 0;
    }
    for (i = 0; i < 2; i++) {
        RS_frontendWireframeStartHiding(menu->versus_crafts[i]);
        menu->strips[i].RS_stop();
    }
    menu->icons.RS_clear();
}

// Main menu: a page starts. Everything gets its first values again, then the method of the page sets up its texts and pictures.
void FrontendCoreImpl::OrthoStateManager::RS_startPage(unsigned char new_page, unsigned char selection)
{
    int i;
    int j;

    page = new_page;
    for (i = 0; i < FRONTEND_TEXT_COUNT; i++) {
        RS_textImageSetOpacity(&core->texts[i], 1.0f);
        RS_textImageSetSpacing(&core->texts[i], 0.0f, 0.0f);
        RS_textImageSetColor(&core->texts[i], 0, 255, 255, 255, 255);
        RS_textImageSetColor(&core->texts[i], TEXT_COLOR_COUNT - 1, 255, 255, 255, 255);
        RS_textImageSetVisible(&core->texts[i], 0);
        RS_textImageSetMatrix(&core->texts[i], 0);
        RS_textImageSetAlignment(&core->texts[i], TEXT_IMAGE_LEFT);
        RS_textImageSetStretch(&core->texts[i], 1.0f);
        RS_textImageSetSize(&core->texts[i], 1.0f);
        RS_textImageSetFont(&core->texts[i], menu->font);
        menu->text_opacities[i] = 1.0f;
        menu->text_lights[i] = 0.0f;
        menu->text_leaders[i] = -1;
        menu->text_parts[i] = 255;
        menu->text_columns[i] = 0;
    }

    for (i = 0; i < 2; i++) {
        menu->first_lines[i] = -1;
        menu->unk_90[i] = 0.0f;
        for (j = 0; j < FRONTEND_TEXT_COUNT; j++)
            menu->text_x[i][j] = -1.0f;
        menu->selections[i] = -1;
        for (j = 0; j < 26; j++) {
            if (menu->blinks[i][j]) {
                RS_textAnimationStopById(menu->blinks[i][j], 0);
                menu->blinks[i][j] = 0;
            }
        }
    }

    for (j = 0; j < 40; j++)
        menu->is_locked[j] = 0;
    menu->first_lines[0] = 0;
    menu->last_lines[0] = 0;
    menu->text_count = 0;
    menu->next_page = PAGE_NONE;
    menu->selection = selection;
    menu->unk_c = 0;
    menu->texts_fade_first = 0;
    menu->models_leave_first = 0;
    menu->has_medals = 0;
    menu->is_sideways = 0;
    menu->text_align_mode = 0;
    menu->next_wipe = WIPE_DONE;
    if (start_methods[page])
        (this->*start_methods[page])();
    RS_showSelection();
}

// Main menu: one frame. Reads the buttons, goes to the next page once the old one has faded out, moves the line that is chosen, calls the
// method of the page, and moves the texts with the background.
int FrontendCoreImpl::OrthoStateManager::RS_update(float seconds)
{
    int i;

    menu->seconds = seconds;
    menu->time += seconds;
    menu->pressed = 0;
    menu->held = 0;
    for (i = 0; i < 2; i++) {
        menu->player_pressed[i] = 0;
        menu->player_held[i] = 0;
    }

    if (!menu->waits_for_model) {
        if (menu->opacity == 255.0 && !menu->transition.RS_isRunning()) {
            for (i = 0; i <= 1; i++) {
                menu->player_pressed[i] = RS_padGet(i)->new_buttons;
                if (menu->player_pressed[i] & PAD_STICK_LEFT)
                    menu->player_pressed[i] |= PAD_BUTTON_LEFT;
                if (menu->player_pressed[i] & PAD_STICK_RIGHT)
                    menu->player_pressed[i] |= PAD_BUTTON_RIGHT;
                if (menu->player_pressed[i] & PAD_STICK_UP)
                    menu->player_pressed[i] |= PAD_BUTTON_UP;
                if (menu->player_pressed[i] & PAD_STICK_DOWN)
                    menu->player_pressed[i] |= PAD_BUTTON_DOWN;
            }
            for (i = 0; i <= 1; i++) {
                menu->player_held[i] = RS_padGet(i)->buttons;
                if (menu->player_held[i] & PAD_STICK_LEFT)
                    menu->player_held[i] |= PAD_BUTTON_LEFT;
                if (menu->player_held[i] & PAD_STICK_RIGHT)
                    menu->player_held[i] |= PAD_BUTTON_RIGHT;
                if (menu->player_held[i] & PAD_STICK_UP)
                    menu->player_held[i] |= PAD_BUTTON_UP;
                if (menu->player_held[i] & PAD_STICK_DOWN)
                    menu->player_held[i] |= PAD_BUTTON_DOWN;
                menu->held |= menu->player_held[i];

                // A direction that is held counts again after 0.4 seconds, and from then on ten times in a second.
                if (menu->player_held[i] & PAD_BUTTON_UP) {
                    menu->repeat_times[i].up += seconds;
                    if (menu->repeat_times[i].up >= 0.4f) {
                        menu->repeat_times[i].up = 0.3f;
                        menu->player_pressed[i] |= PAD_BUTTON_UP;
                    }
                } else {
                    menu->repeat_times[i].up = 0.0f;
                }
                if (menu->player_held[i] & PAD_BUTTON_DOWN) {
                    menu->repeat_times[i].down += seconds;
                    if (menu->repeat_times[i].down >= 0.4f) {
                        menu->repeat_times[i].down = 0.3f;
                        menu->player_pressed[i] |= PAD_BUTTON_DOWN;
                    }
                } else {
                    menu->repeat_times[i].down = 0.0f;
                }
                if (menu->player_held[i] & PAD_BUTTON_LEFT) {
                    menu->repeat_times[i].left += seconds;
                    if (menu->repeat_times[i].left >= 0.4f) {
                        menu->repeat_times[i].left = 0.3f;
                        menu->player_pressed[i] |= PAD_BUTTON_LEFT;
                    }
                } else {
                    menu->repeat_times[i].left = 0.0f;
                }
                if (menu->player_held[i] & PAD_BUTTON_RIGHT) {
                    menu->repeat_times[i].right += seconds;
                    if (menu->repeat_times[i].right >= 0.4f) {
                        menu->repeat_times[i].right = 0.3f;
                        menu->player_pressed[i] |= PAD_BUTTON_RIGHT;
                    }
                } else {
                    menu->repeat_times[i].right = 0.0f;
                }
                menu->pressed |= menu->player_pressed[i];
            }
        }
    } else if (menu->model_numbers[menu->set] == MODEL_NONE
        || menu->models[menu->model_numbers[menu->set]]->RS_getTime() == RS_frontendAnimGetLastFrame(menu->models[menu->model_numbers[menu->set]])) {
        menu->waits_for_model = 0;
    }

    // The next page starts when nothing of the old one that has to leave first is there any more.
    if (menu->next_page != PAGE_NONE) {
        if (menu->page_delay > 0.0f) {
            menu->page_delay -= seconds;
            if (menu->page_delay < 0.0f)
                menu->page_delay = 0.0f;
        } else if (!menu->unk_c && (!menu->texts_fade_first || menu->opacity == 0.0f)
            && (!menu->models_leave_first
                || (menu->background_model == BACKGROUND_MODEL_NONE && menu->craft_model == CRAFT_MODEL_NONE
                    && menu->model_numbers[menu->set] == MODEL_NONE))) {
            RS_startPage(menu->next_page, menu->next_selection);
        } else {
            menu->opacity -= seconds * game_frame_rate * 8.0f;
            if (menu->opacity <= 0.0f)
                menu->opacity = 0.0f;
        }
    }

    // The line that is chosen moves, past those that are locked. With one column both players move it, else each has his own.
    int has_moved = 0;

    for (i = 0; i <= 1; i++) {
        if (menu->first_lines[i] == -1)
            break;
        if (!menu->last_lines[i])
            continue;

        int pressed;

        if (i == 0 && menu->first_lines[1] == -1)
            pressed = menu->pressed;
        else
            pressed = menu->player_pressed[i];
        if ((menu->is_sideways == 0 && pressed & PAD_BUTTON_DOWN) || (menu->is_sideways == 1 && pressed & PAD_BUTTON_RIGHT)) {
            menu->selections[i]++;
            if (menu->selections[i] >= menu->last_lines[i]) {
                menu->selections[i] = menu->last_lines[i] - 1;
            } else {
                has_moved = 1;
                while (menu->is_locked[menu->selections[i]]) {
                    if (menu->selections[i] == menu->last_lines[i] - 1) {
                        menu->selections[i]--;
                        has_moved = 0;
                    } else {
                        menu->selections[i]++;
                    }
                }
            }
            RS_eventPlay("frontend_move");
        }
        if ((menu->is_sideways == 0 && pressed & PAD_BUTTON_UP) || (menu->is_sideways == 1 && pressed & PAD_BUTTON_LEFT)) {
            menu->selections[i]--;
            if (menu->selections[i] < menu->first_lines[i]) {
                menu->selections[i] = menu->first_lines[i];
            } else {
                has_moved = 1;
                while (menu->is_locked[menu->selections[i]]) {
                    if (menu->selections[i] == menu->first_lines[i]) {
                        menu->selections[i]++;
                        has_moved = 0;
                    } else {
                        menu->selections[i]--;
                    }
                }
            }
            RS_eventPlay("frontend_move");
        }
    }
    if (has_moved)
        RS_showSelection();
    menu->games.RS_update();
    if (update_methods[page])
        (this->*update_methods[page])();

    // The models that RS_setModels has chosen come: their animations go to the end.
    if (menu->next_model != MODEL_KEEP) {
        menu->model_numbers[menu->set] = menu->next_model;
        menu->next_model = MODEL_KEEP;
        if (menu->model_numbers[menu->set] != MODEL_NONE) {
            RS_modelToEnd(menu->models, menu->model_numbers[menu->set]);
            for (i = 0; i <= 1; i++) {
                if (menu->first_lines[i] != -1)
                    menu->bars[i].RS_setModel(menu->models[menu->model_numbers[menu->set]]);
            }
        }
    }
    if (menu->next_background_model != BACKGROUND_MODEL_KEEP) {
        menu->background_model = menu->next_background_model;
        menu->next_background_model = BACKGROUND_MODEL_KEEP;
        if (menu->background_model != BACKGROUND_MODEL_NONE) {
            RS_modelToEnd(menu->models, menu->background_model);
            if (page == PAGE_LEVEL || page == PAGE_MENU)
                RS_modelInstanceSetColor(menu->models[menu->background_model]->model_handle, 220, 220, 220, 255);
        }
    }
    if (menu->next_craft_model != CRAFT_MODEL_KEEP) {
        menu->craft_model = menu->next_craft_model;
        menu->next_craft_model = CRAFT_MODEL_KEEP;
        if (menu->craft_model != CRAFT_MODEL_NONE)
            RS_modelToEnd(menu->models, menu->craft_model);
    }

    if (menu->next_page == PAGE_NONE || menu->page_delay > 0.0f) {
        if (menu->opacity < 255.0f) {
            menu->opacity += seconds * game_frame_rate * 8.0f;
            if (menu->opacity > 255.0f)
                menu->opacity = 255.0f;
        }
    }

    for (i = 0; i < menu->text_count; i++) {
        if (menu->text_leaders[i] != -1) {
            menu->text_lights[i] = menu->text_lights[menu->text_leaders[i]];
        } else {
            int is_selected = 0;

            // BUG: i is the number of the text here, but the three lists are for the columns.
            for (int j = 0; j <= 1 && menu->first_lines[i] != -1; j++) {
                if (menu->last_lines[i] && i == menu->selections[i]) {
                    is_selected = 1;
                    break;
                }
            }
            if (is_selected) {
                if (menu->text_lights[i] < 1.0f) {
                    menu->text_lights[i] += seconds * 4.0f;
                    if (menu->text_lights[i] > 1.0f)
                        menu->text_lights[i] = 1.0f;
                }
            } else {
                if (menu->text_lights[i] > 0.0f) {
                    menu->text_lights[i] -= seconds * 4.0f;
                    if (menu->text_lights[i] < 0.0f)
                        menu->text_lights[i] = 0.0f;
                }
            }
        }
        RS_textImageSetOpacity(&core->texts[i], menu->text_opacities[i] * menu->opacity * (1.0f / 255.0f));

        // The line that is chosen slides to its place in text_x, once the model behind it stands still; the others slide back.
        int j;

        for (j = 0; j <= 1; j++) {
            if (menu->text_x[j][i] != -1.0f && i == menu->selections[j])
                break;
        }
        if (j == 2
            || (menu->model_numbers[menu->set] != MODEL_NONE
                && menu->models[menu->model_numbers[menu->set]]->RS_getTime() != RS_frontendAnimGetLastFrame(menu->models[menu->model_numbers[menu->set]]))) {
            if (menu->text_slides[i] != 0.0f)
                menu->text_slides[i] *= 0.8f;
        } else {
            menu->text_slides[i] = 1.0f - (1.0f - menu->text_slides[i]) * 0.8f;
        }
    }

    // The texts of both pages move with the parts of their models. A text that has slid to its place has its left edge there, with text_align_mode 1 its middle.
    // Mode 2 is for pages with centered texts, whose left edge has to be measured.
    int set = menu->set;

    for (i = 0; i <= 1; i++) {
        RS_useSet(i);
        if (menu->model_numbers[menu->set] == MODEL_NONE)
            continue;
        for (int j = 0; j < menu->text_count; j++) {
            if (menu->text_parts[j] == 255)
                continue;
            RS_frontendAnimGetPartMatrix(menu->models[menu->model_numbers[menu->set]], menu->text_parts[j], menu->text_matrices[j]);

            float slide = menu->text_slides[menu->RS_getTextLeader(j)];
            float x = menu->text_x[menu->text_columns[j]][j];

            if (menu->text_align_mode == 1) {
                float low_x, high_x, low_y, high_y;

                RS_textImageMeasure(&core->texts[j], &low_x, &high_x, &low_y, &high_y);
                x += (high_x + low_x) * -320.0f;
            } else {
                x -= (1.0f - core->texts[j].size) * 40.0f;
                if (menu->text_align_mode == 2 && RS_textImageGetAlignment(&core->texts[j]) != TEXT_IMAGE_LEFT) {
                    float low_x, high_x, low_y, high_y;

                    RS_textImageMeasure(&core->texts[j], &low_x, &high_x, &low_y, &high_y);
                    if (RS_textImageGetAlignment(&core->texts[j]) == TEXT_IMAGE_CENTER)
                        x += low_x * -640.0f;
                }
            }
            menu->text_matrices[j][0][3] += (x - menu->text_matrices[j][0][3]) * slide;
            RS_textImageSetMatrix(&core->texts[j], &menu->text_matrices[j]);
        }
    }
    RS_useSet(set);

    if (menu->is_slider_on) {
        if (menu->slider_opacity < 1.0f) {
            menu->slider_opacity += seconds * 2.0f;
            if (menu->slider_opacity > 1.0f)
                menu->slider_opacity = 1.0f;
        }
    } else {
        if (menu->slider_opacity > 0.0f) {
            menu->slider_opacity -= seconds * 2.0f;
            if (menu->slider_opacity < 0.0f)
                menu->slider_opacity = 0.0f;
        }
    }

    menu->streak.RS_update();
    for (i = 0; i < 2; i++) {
        menu->bars[i].RS_update();
        menu->overlays[i].RS_update(menu->player_held[i]);

        int direction;

        if (menu->player_held[i] & PAD_BUTTON_UP)
            direction = STRIP_UP;
        else if (menu->player_held[i] & PAD_BUTTON_DOWN)
            direction = STRIP_DOWN;
        else
            direction = 0;
        menu->strips[i].RS_update(direction);
    }
    menu->arcs.RS_update();
    menu->pictures.RS_update(seconds);

    // The movie behind the pages fades out, then the next one starts and fades in.
    if (menu->next_background_movie != BACKGROUND_MOVIE_KEEP) {
        if (menu->background_movie_delay <= 0.0f) {
            menu->background_movie_opacity -= seconds * 1600.0f;
            if (menu->background_movie_opacity <= 0.0f) {
                menu->background_movie_opacity = 0.0f;
                menu->background_movie = menu->next_background_movie;
                menu->next_background_movie = BACKGROUND_MOVIE_KEEP;
                if (page != PAGE_LEVEL && page != PAGE_MENU && !menu->is_movie_on) {
                    char name[128];

                    RS_gsysStrcpy(name, "/Rogue3/");
                    switch (menu->background_movie) {
                    case BACKGROUND_MOVIE_COOP:
                        RS_gsysStrcat(name, "coopLevel.vid");
                        break;
                    case BACKGROUND_MOVIE_VIDEOS:
                        RS_gsysStrcat(name, "RSFrontendVideos.vid");
                        break;
                    case BACKGROUND_MOVIE_ANY:
                        RS_gsysStrcat(name, RS_gamehubNextMovieFile());
                        break;
                    }
                    RS_movieShadersStartMovie(name, MOVIE_LOOPED | MOVIE_WITHOUT_PICTURE_POOL);
                }
            }
            current_movie_screen->opacity = menu->background_movie_opacity;
        } else {
            menu->background_movie_delay -= seconds;
            if (menu->background_movie_delay <= 0.0f)
                menu->background_movie_delay = 0.0f;
        }
    } else if (menu->background_movie_opacity < 255.0f) {
        menu->background_movie_opacity += seconds * 1600.0f;
        if (menu->background_movie_opacity > 255.0f)
            menu->background_movie_opacity = 255.0f;
        current_movie_screen->opacity = menu->background_movie_opacity;
    }

    menu->leaders.RS_update(core->texts);

    // Once the old page is gone, what belongs to its crafts goes too.
    int was_running = menu->transition.RS_isRunning();

    menu->transition.RS_update();
    if (!menu->transition.RS_isRunning() && was_running) {
        for (i = 0; i < 2; i++) {
            RS_frontendWireframeFinishHiding(menu->versus_crafts[i]);
            menu->strips[i].RS_freeWhenStopped();
        }
    }
    return 0;
}

// Main menu: shows which line of each column is chosen. It blinks, and so does the text that goes with it; the others are white, or gray if
// they can't be chosen.
void FrontendCoreImpl::OrthoStateManager::RS_showSelection()
{
    int i;
    int j;

    for (i = 0; i < 2 && menu->first_lines[i] != -1; i++) {
        for (j = 0; j < 2; j++) {
            if (menu->blinks[i][j]) {
                RS_textAnimationStopById(menu->blinks[i][j], 0);
                menu->blinks[i][j] = 0;
            }
        }

        if (menu->last_lines[i] == 0) {
            menu->selections[i] = -1;
        } else if (menu->selections[i] < menu->first_lines[i]) {
            if (menu->selections[i] >= 0)
                RS_textImageSetColor(&core->texts[menu->selections[i]], 0, 255, 255, 255, 255);
            menu->selections[i] = menu->first_lines[i];
        } else if (menu->selections[i] > menu->last_lines[i] - 1) {
            menu->selections[i] = menu->last_lines[i] - 1;
        }

        for (j = menu->first_lines[i]; j < menu->last_lines[i]; j++) {
            if (j == menu->selections[i])
                menu->blinks[i][0] = RS_textImageStartColorAnimation(&core->texts[j], 0, &selection_blink_yellow, &selection_blink_white,
                                                                     TEXT_ANIMATION_REPEATS, 1.0f / 3.0f);
            else if (!menu->is_locked[j])
                RS_textImageSetColor(&core->texts[j], 0, 255, 255, 255, 255);
            else
                RS_textImageSetColor(&core->texts[j], 0, 101, 101, 101, 255);
        }
    }

    for (j = 0; j < menu->text_count; j++) {
        if (menu->text_leaders[j] != -1) {
            int column = -1;

            for (i = 0; i < 2 && menu->first_lines[i] != -1; i++) {
                if (menu->text_leaders[j] == menu->selections[i]) {
                    column = i;
                    break;
                }
            }
            if (column != -1)
                menu->blinks[i][1] = RS_textImageStartColorAnimation(&core->texts[j], 0, &selection_blink_yellow, &selection_blink_white,
                                                                     TEXT_ANIMATION_REPEATS, 1.0f / 3.0f);
            else
                RS_textImageSetColor(&core->texts[j], 0, 255, 255, 255, 255);
        }
    }

    for (j = 0; j < 2; j++) {
        if (menu->first_lines[j] == -1)
            break;
        if (menu->last_lines[j] && menu->first_lines[j] != -1)
            menu->bars[j].RS_setText(&core->texts[menu->selections[j]]);
        else
            menu->bars[j].RS_setText(0);
    }
}

// Main menu: chooses the models of a page: the one whose parts the texts move with, one more for the background, and a craft. Those that are there now go back to
// the start of their animation, where they are hidden. Without is_forced nothing happens if the page has the first one already.
// BACKGROUND_MODEL_ANY doesn't give the same one again.
void FrontendCoreImpl::OrthoStateManager::RS_setModels(int model, int background_model, int craft_model, int is_forced)
{
    if (model == menu->model_numbers[menu->set] && is_forced == 0 && model != MODEL_NONE)
        return;

    menu->next_model = model;
    if (menu->model_numbers[menu->set] != MODEL_NONE)
        menu->models[menu->model_numbers[menu->set]]->target_frame = 0.0f;
    if (background_model == BACKGROUND_MODEL_ANY) {
        menu->next_background_model = RS_randIntRange(0, FRONTEND_MODEL_LAST_BACKGROUND);
        if (menu->next_background_model == menu->background_model) {
            menu->next_background_model++;
            if (menu->next_background_model == FRONTEND_MODEL_LAST_BACKGROUND + 1)
                menu->next_background_model = 0;
        }
    } else {
        menu->next_background_model = background_model;
    }
    if (menu->background_model != BACKGROUND_MODEL_NONE)
        menu->models[menu->background_model]->target_frame = 0.0f;
    if (craft_model == CRAFT_MODEL_B_WING_LEFT)
        menu->next_craft_model = FRONTEND_MODEL_B_WING_LEFT + RS_randIntMax(1);
    else if (craft_model == CRAFT_MODEL_B_WING_RIGHT)
        menu->next_craft_model = FRONTEND_MODEL_B_WING_RIGHT + RS_randIntMax(1);
    else if (craft_model == CRAFT_MODEL_X_WING_LEFT)
        menu->next_craft_model = FRONTEND_MODEL_X_WING_LEFT + RS_randIntMax(1);
    else if (craft_model == CRAFT_MODEL_X_WING_RIGHT)
        menu->next_craft_model = FRONTEND_MODEL_X_WING_RIGHT + RS_randIntMax(1);
    else
        menu->next_craft_model = craft_model;
    if (menu->craft_model != CRAFT_MODEL_NONE)
        menu->models[menu->craft_model]->target_frame = 0.0f;
}

// Main menu: the first page starts. With one controller only the parts for one player can be chosen. page_state[0]: whether there is a second one.
void FrontendCoreImpl::OrthoStateManager::RS_startMain()
{
    TextImage *image;

    RS_musicSetFrontendState(FRONTEND_MUSIC_TITLE);
    menu->models_leave_first = 1;
    menu->next_wipe = 0;
    menu->page_time = 35.0f;

    menu->text_parts[menu->text_count] = 2;
    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_StartScrn_singlePlayer"), 0.0f, 0.0f, image, 0, 1);

    menu->text_parts[menu->text_count] = 3;
    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_StartScrn_coop"), 0.0f, 0.0f, image, 0, 1);

    menu->text_parts[menu->text_count] = 0;
    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_StartScrn_versus"), 0.0f, 0.0f, image, 0, 1);

    menu->text_parts[menu->text_count] = 1;
    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_StartScrn_options"), 0.0f, 0.0f, image, 0, 1);
    menu->line_count = menu->text_count;

    for (int i = 0; i < menu->text_count; i++) {
        image = &core->texts[i];
        RS_textImageSetVisible(image, 1);
        RS_textImageSetOpacity(image, 1.0f);
        menu->text_x[0][i] = 585.0f;
    }

    RS_setModels(FRONTEND_MODEL_TITLE, 4, CRAFT_MODEL_NONE, 0);
    RS_setBackgroundMovie(BACKGROUND_MOVIE_ANY);
    menu->arcs.RS_start();
    menu->arcs.RS_setTexture(menu->set, 2, ARC_PICTURE_TITLE_1);
    menu->arcs.RS_setTexture(menu->set, 3, ARC_PICTURE_TITLE_2);
    menu->arcs.RS_setModel(menu->set, 2, menu->models[menu->next_model], 4);
    menu->arcs.RS_setModel(menu->set, 3, menu->models[menu->next_model], 5);
    menu->bars[0].RS_setEdges(320.0f, 100.0f, -100.0f, 25.0f);
    if (RS_padGet(1)->is_connected) {
        menu->page_state[0] = 1;
    } else {
        menu->page_state[0] = 0;
        menu->is_locked[1] = 1;
        menu->is_locked[2] = 1;
    }
}

// Main menu: the first page, each frame. The parts for two players can only be chosen while there is a second controller. When nobody presses
// a button for 35 seconds, a movie with one of the scenes of the game comes.
void FrontendCoreImpl::OrthoStateManager::RS_updateMain()
{
    if (RS_padGet(1)->is_connected) {
        if (!menu->page_state[0]) {
            menu->page_state[0] = 1;
            menu->is_locked[1] = 0;
            menu->is_locked[2] = 0;
            RS_showSelection();
        }
    } else if (menu->page_state[0] == 1) {
        menu->page_state[0] = 0;
        menu->is_locked[1] = 1;
        menu->is_locked[2] = 1;
        if (menu->selection == 1 || menu->selection == 2)
            menu->selection = 0;
        RS_showSelection();
    }

    if (!menu->pressed) {
        menu->page_time -= frame_seconds;
        if (menu->page_time <= 0.0f) {
            menu->page_state[MOVIE_PAGE_KIND] = MOVIE_KIND_DEMO;
            menu->next_wipe = 0;
            menu->models_leave_first = 1;
            RS_setPage(PAGE_MOVIE, 0);
            return;
        }
    } else {
        menu->page_time = 35.0f;
    }

    if (menu->pressed & PAD_BUTTON_A) {
        int is_chosen = 1;

        RS_eventPlay("frontend_select");
        switch (menu->selection) {
        case 0:
            if (menu->player_pressed[0] & PAD_BUTTON_A) {
                versus.type = VERSUS_TYPE_CAMPAIGN;
                versus.player_count = 1;
                RS_setPage(PAGE_SELECT_GAME, 0);
            } else {
                is_chosen = 0;
            }
            break;
        case 1:
            versus.type = VERSUS_TYPE_COOP;
            versus.player_count = 2;
            RS_setPage(PAGE_SELECT_GAME, 0);
            break;
        case 2:
            RS_setPage(PAGE_VERSUS_MENU, 0);
            break;
        case 3:
            RS_setPage(PAGE_OPTIONS, 0);
            break;
        }
        if (is_chosen)
            RS_startStreak(menu->selection);
        menu->models[FRONTEND_MODEL_TITLE_MOVIE]->target_frame = 0.0f;
    }
}

// Main menu: the page starts on which the players choose a kind of level against each other. Its second half has their names and records. page_state[0]: 0 while
// the kinds are chosen, 1 while the names are.
void FrontendCoreImpl::OrthoStateManager::RS_startVersusKinds()
{
    TextImage *image;

    RS_musicSetFrontendState(FRONTEND_MUSIC_TITLE);
    menu->text_parts[menu->text_count] = 1;
    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_versus_craftType_dogfight"), 0.0f, 0.0f, image, 0, 0);
    menu->text_parts[menu->text_count] = 2;
    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_versus_craftType_rampage"), 0.0f, 0.0f, image, 0, 0);
    menu->text_parts[menu->text_count] = 3;
    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_versus_craftType_tagAndDefend"), 0.0f, 0.0f, image, 0, 0);
    menu->text_parts[menu->text_count] = 4;
    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_versus_craftType_special"), 0.0f, 0.0f, image, 0, 0);
    menu->text_parts[menu->text_count] = 5;
    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_versus_craftType_changePilots"), 0.0f, 0.0f, image, 0, 0);
    menu->text_parts[menu->text_count] = 6;
    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_versus_craftType_back"), 0.0f, 0.0f, image, 0, 0);
    menu->line_count = menu->text_count;
    menu->text_parts[menu->text_count] = 0;
    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_versus_craftType_gameSelect"), 0.0f, 0.0f, image, 0, 0);
    RS_textImageSetColor(image, 0, 235, 215, 125, 255);
    menu->text_parts[menu->text_count] = 8;
    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_versus_pilotSelect_pilotSelect"), 0.0f, 0.0f, image, 0, 0);
    RS_textImageSetColor(image, 0, 235, 215, 125, 255);
    menu->text_parts[menu->text_count] = 9;
    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_versus_pilotSelect_dogfightP1"), 0.0f, 0.0f, image, 0, 0);
    menu->text_parts[menu->text_count] = 10;
    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_versus_pilotSelect_rampageP1"), 0.0f, 0.0f, image, 0, 0);
    menu->text_parts[menu->text_count] = 11;
    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_versus_pilotSelect_tagP1"), 0.0f, 0.0f, image, 0, 0);
    menu->text_parts[menu->text_count] = 12;
    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_versus_pilotSelect_endorRaceP1"), 0.0f, 0.0f, image, 0, 0);
    menu->text_parts[menu->text_count] = 13;
    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_versus_pilotSelect_deathStarRaceP1"), 0.0f, 0.0f, image, 0, 0);
    menu->text_parts[menu->text_count] = 14;
    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_versus_pilotSelect_tatooineRaceP1"), 0.0f, 0.0f, image, 0, 0);
    menu->text_parts[menu->text_count] = 15;
    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_versus_pilotSelect_dogfightP2"), 0.0f, 0.0f, image, 0, 0);
    menu->text_parts[menu->text_count] = 16;
    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_versus_pilotSelect_rampageP2"), 0.0f, 0.0f, image, 0, 0);
    menu->text_parts[menu->text_count] = 17;
    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_versus_pilotSelect_tagP2"), 0.0f, 0.0f, image, 0, 0);
    menu->text_parts[menu->text_count] = 18;
    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_versus_pilotSelect_endorRaceP2"), 0.0f, 0.0f, image, 0, 0);
    menu->text_parts[menu->text_count] = 19;
    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_versus_pilotSelect_deathStarRaceP2"), 0.0f, 0.0f, image, 0, 0);
    menu->text_parts[menu->text_count] = 20;
    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_versus_pilotSelect_tatooineRaceP2"), 0.0f, 0.0f, image, 0, 0);
    menu->text_parts[menu->text_count] = 21;
    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_versus_pilotSelect_wins"), 0.0f, 0.0f, image, 0, 0);
    menu->text_parts[menu->text_count] = 22;
    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_versus_pilotSelect_losses"), 0.0f, 0.0f, image, 0, 0);
    menu->text_parts[menu->text_count] = 23;
    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_versus_pilotSelect_draws"), 0.0f, 0.0f, image, 0, 0);
    menu->text_parts[menu->text_count] = 24;
    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_versus_pilotSelect_best"), 0.0f, 0.0f, image, 0, 0);
    menu->text_parts[menu->text_count] = 25;
    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_versus_pilotSelect_redLeader"), 0.0f, 0.0f, image, 0, 0);
    menu->text_parts[menu->text_count] = 27;
    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_versus_pilotSelect_goldLeader"), 0.0f, 0.0f, image, 0, 0);
    menu->page_state[CRAFT_TYPE_NAME_TEXT] = menu->text_count;
    menu->text_parts[menu->text_count] = 26;
    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_versus_pilotSelect_redLeaderName"), 0.0f, 0.0f, image, 0, 0);
    menu->text_parts[menu->text_count] = 26;
    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_versus_pilotSelect_eraseGameP1"), 0.13125001f, 0.0f, image, 0, 0);
    menu->text_parts[menu->text_count] = 28;
    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_versus_pilotSelect_eraseGameP2"), -85.0f / 640.0f, 0.0f, image, 0, 0);
    menu->text_parts[menu->text_count] = 28;
    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_versus_pilotSelect_goldLeaderName"), 0.0f, 0.0f, image, 0, 0);
    menu->page_state[CRAFT_TYPE_FIRST_QUESTION_TEXT] = menu->text_count;
    menu->text_parts[menu->text_count] = 26;
    menu->text_x[0][menu->text_count] = 115.0f;
    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_versus_pilotSelect_yesP1"), 51.0f / 640.0f, 18.0f / 480.0f, image, 0, 0);
    menu->text_parts[menu->text_count] = 26;
    menu->text_x[0][menu->text_count] = 83.0f;
    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_versus_pilotSelect_noP1"), 113.0f / 640.0f, 18.0f / 480.0f, image, 0, 0);
    menu->text_parts[menu->text_count] = 26;
    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_versus_pilotSelect_areYouSureP1"), 95.0f / 640.0f, -20.0f / 480.0f, image, 0, 0);
    menu->text_parts[menu->text_count] = 28;
    menu->text_x[1][menu->text_count] = 590.0f;
    menu->text_columns[menu->text_count] = 1;
    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_versus_pilotSelect_yesP2"), -113.0f / 640.0f, 0.043750003f, image, 0, 0);
    menu->text_parts[menu->text_count] = 28;
    menu->text_x[1][menu->text_count] = 560.0f;
    menu->text_columns[menu->text_count] = 1;
    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_versus_pilotSelect_noP2"), -50.0f / 640.0f, 0.043750003f, image, 0, 0);
    menu->text_parts[menu->text_count] = 28;
    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_versus_pilotSelect_areYouSureP2"), -0.14687501f, -20.0f / 480.0f, image, 0, 0);
    menu->page_state[CRAFT_TYPE_QUESTION_END] = menu->text_count;

    // The records of both players, in the colors of the two teams: eight texts for each kind of level.
    const char *names[] = {
        "FrntEnd_versus_pilotSelect_dogfightWinsP1",
        "FrntEnd_versus_pilotSelect_dogfightLossesP1",
        "FrntEnd_versus_pilotSelect_dogfightDrawsP1",
        "FrntEnd_versus_pilotSelect_dogfightBestP1",
        "FrntEnd_versus_pilotSelect_dogfightWinsP2",
        "FrntEnd_versus_pilotSelect_dogfightLossesP2",
        "FrntEnd_versus_pilotSelect_dogfightDrawsP2",
        "FrntEnd_versus_pilotSelect_dogfightBestP2",
        "FrntEnd_versus_pilotSelect_rampageWinsP1",
        "FrntEnd_versus_pilotSelect_rampageLossesP1",
        "FrntEnd_versus_pilotSelect_rampageDrawsP1",
        "FrntEnd_versus_pilotSelect_rampageBestP1",
        "FrntEnd_versus_pilotSelect_rampageWinsP2",
        "FrntEnd_versus_pilotSelect_rampageLossesP2",
        "FrntEnd_versus_pilotSelect_rampageDrawsP2",
        "FrntEnd_versus_pilotSelect_rampageBestP2",
        "FrntEnd_versus_pilotSelect_tagWinsP1",
        "FrntEnd_versus_pilotSelect_tagLossesP1",
        "FrntEnd_versus_pilotSelect_tagDrawsP1",
        "FrntEnd_versus_pilotSelect_tagBestP1",
        "FrntEnd_versus_pilotSelect_tagWinsP2",
        "FrntEnd_versus_pilotSelect_tagLossesP2",
        "FrntEnd_versus_pilotSelect_tagDrawsP2",
        "FrntEnd_versus_pilotSelect_tagBestP2",
        "FrntEnd_versus_pilotSelect_endorRaceWinsP1",
        "FrntEnd_versus_pilotSelect_endorRaceLossesP1",
        "FrntEnd_versus_pilotSelect_endorRaceDrawsP1",
        "FrntEnd_versus_pilotSelect_endorRacesBestP1",
        "FrntEnd_versus_pilotSelect_endorRaceWinsP2",
        "FrntEnd_versus_pilotSelect_endorRaceLossesP2",
        "FrntEnd_versus_pilotSelect_endorRaceDrawsP2",
        "FrntEnd_versus_pilotSelect_endorRacesBestP2",
        "FrntEnd_versus_pilotSelect_deathStarRaceWinsP1",
        "FrntEnd_versus_pilotSelect_deathStarRaceLossesP1",
        "FrntEnd_versus_pilotSelect_deathStarRaceDrawsP1",
        "FrntEnd_versus_pilotSelect_deathStarRaceBestP1",
        "FrntEnd_versus_pilotSelect_deathStarRaceWinsP2",
        "FrntEnd_versus_pilotSelect_deathStarRaceLossesP2",
        "FrntEnd_versus_pilotSelect_deathStarRaceDrawsP2",
        "FrntEnd_versus_pilotSelect_deathStarRaceBestP2",
        "FrntEnd_versus_pilotSelect_tatooineRaceWinsP1",
        "FrntEnd_versus_pilotSelect_tatooineRaceLossesP1",
        "FrntEnd_versus_pilotSelect_tatooineRaceDrawsP1",
        "FrntEnd_versus_pilotSelect_tatooineRaceBestP1",
        "FrntEnd_versus_pilotSelect_tatooineRaceWinsP2",
        "FrntEnd_versus_pilotSelect_tatooineRaceLossesP2",
        "FrntEnd_versus_pilotSelect_tatooineRaceDrawsP2",
        "FrntEnd_versus_pilotSelect_tatooineRaceBestP2",
    };
    float y = 0.0f;

    for (int i = 0; i < RECORD_KIND_COUNT * 8; i++) {
        menu->text_parts[menu->text_count] = (i & 7) + 29;
        image = &core->texts[menu->text_count++];
        RS_textShowInImage(RS_textFind(names[i]), 0.0f, y, image, 0, 0);
        if (i & 4)
            RS_textImageSetColor(image, 0, 255, 255, 0, 255);
        else
            RS_textImageSetColor(image, 0, 255, 80, 80, 255);
        if (i != 0 && (i & 7) == 7)
            y += 0.076f;
    }
    for (int i = 0; i < menu->text_count; i++) {
        image = &core->texts[i];
        if (i < menu->page_state[CRAFT_TYPE_FIRST_QUESTION_TEXT] || i >= menu->page_state[CRAFT_TYPE_QUESTION_END])
            RS_textImageSetVisible(image, 1);
        if (i <= 5)
            menu->text_x[0][i] = 285.0f;
    }

    RS_setModels(FRONTEND_MODEL_VERSUS_KINDS, BACKGROUND_MODEL_ANY, CRAFT_MODEL_NONE, 0);
    RS_setBackgroundMovie(BACKGROUND_MOVIE_ANY);
    menu->arcs.RS_start();
    menu->arcs.RS_setTexture(menu->set, 2, ARC_PICTURE_VERSUS_KINDS);
    menu->arcs.RS_setModel(menu->set, 2, menu->models[menu->next_model], 7);
    menu->icons.RS_setPicture(0, 0);
    menu->icons.RS_setPicture(1, 1);
    menu->icons.RS_setPicture(2, 0);
    menu->icons.RS_setPicture(3, 1);
    menu->icons.RS_setColor(0, 144, 39, 63);
    menu->icons.RS_setColor(1, 144, 39, 63);
    menu->icons.RS_setColor(2, 176, 139, 51);
    menu->icons.RS_setColor(3, 176, 139, 51);
    menu->icons.RS_setOpacity(0, 60.0f);
    menu->icons.RS_setOpacity(1, 60.0f);
    menu->icons.RS_setOpacity(2, 60.0f);
    menu->icons.RS_setOpacity(3, 60.0f);
    menu->icons.RS_setPart(0, 40);
    menu->icons.RS_setPart(1, 41);
    menu->icons.RS_setPart(2, 42);
    menu->icons.RS_setPart(3, 43);
    menu->page_state[CRAFT_TYPE_PILOT_1] = PILOT_CHOOSES;
    menu->page_state[CRAFT_TYPE_PILOT_2] = PILOT_CHOOSES;
    RS_showVersusKinds();
    menu->selection = 0;
    RS_showVersusNames();
}

// Main menu: the page with the names for several players shows them and what each of them has reached: how often he has won, lost and drawn in each kind of level,
// and his record there. For the races that is a time.
void FrontendCoreImpl::OrthoStateManager::RS_showVersusNames()
{
    if (menu->page_state[0] != 1)
        return; // the names and records are not shown now

    u16 wide_text[256];
    char text[256];

    int side = 0; // where the player's name is: on the left or on the right

    for (int i = 0; i < 2; i++) {
        int number = current_saved_game.versus_profile[i];
        const char *name;

        if (menu->page_state[0] == 0 || menu->page_state[CRAFT_TYPE_PILOT_1 + i] != PILOT_TYPES)
            name = current_saved_game.RS_versusNameAt(number);
        else
            name = menu->names[i];
        sprintf(text, "%c%c%c", name[0], name[1], name[2]);
        RS_textToWide(wide_text, text);
        RS_textImageSetText(&core->texts[menu->page_state[CRAFT_TYPE_NAME_TEXT] + side * 3], wide_text);

        // The text beside the name: it erases the name, or it says that the player is ready.
        int is_used = current_saved_game.RS_versusIsUsed(number);
        int is_empty = !is_used;
        int next = i + 1;
        int line = menu->page_state[CRAFT_TYPE_NAME_TEXT] + next;
        TextImage *image = &core->texts[line];

        if (menu->page_state[CRAFT_TYPE_PILOT_1 + i] == PILOT_READY) {
            RS_textImageSetText(image, RS_textFind("FrntEnd_versus_craftSelect_goPlayer1")->text);
            menu->is_locked[line] = 0;
        } else {
            RS_textImageSetText(image, RS_textFind("FrntEnd_versus_pilotSelect_eraseGameP1")->text);
            menu->is_locked[line] = is_empty;
        }

        for (int kind = 0; kind < RECORD_KIND_COUNT; kind++) {
            sprintf(text, "%d", current_saved_game.versus_profiles[current_saved_game.versus_profile[i]].wins[kind]);
            RS_textToWide(wide_text, text);
            RS_textImageSetText(&core->texts[menu->page_state[CRAFT_TYPE_QUESTION_END] + i * 4 + kind * 8], wide_text);
            sprintf(text, "%d", current_saved_game.versus_profiles[current_saved_game.versus_profile[i]].losses[kind]);
            RS_textToWide(wide_text, text);
            RS_textImageSetText(&core->texts[menu->page_state[CRAFT_TYPE_QUESTION_END] + i * 4 + kind * 8 + 1], wide_text);
            sprintf(text, "%d", current_saved_game.versus_profiles[current_saved_game.versus_profile[i]].draws[kind]);
            RS_textToWide(wide_text, text);
            RS_textImageSetText(&core->texts[menu->page_state[CRAFT_TYPE_QUESTION_END] + i * 4 + kind * 8 + 2], wide_text);
            if (kind <= VERSUS_TAG) {
                sprintf(text, "%d", (int)current_saved_game.versus_profiles[current_saved_game.versus_profile[i]].records[kind]);
            } else if (current_saved_game.versus_profiles[current_saved_game.versus_profile[i]].records[kind] == 0.0f) {
                sprintf(text, "-:--");
            } else {
                sprintf(text, "%d:%02d.%03d",
                            (unsigned int)current_saved_game.versus_profiles[current_saved_game.versus_profile[i]].records[kind] / 60, (unsigned int)current_saved_game.versus_profiles[current_saved_game.versus_profile[i]].records[kind] % 60, (int)((current_saved_game.versus_profiles[current_saved_game.versus_profile[i]].records[kind] - (int)current_saved_game.versus_profiles[current_saved_game.versus_profile[i]].records[kind]) * 1000.0f));
            }
            RS_textToWide(wide_text, text);
            RS_textImageSetText(&core->texts[menu->page_state[CRAFT_TYPE_QUESTION_END] + i * 4 + kind * 8 + 3], wide_text);
        }
        side = 1;
    }
}

// Main menu: the page with the kinds of level against each other, each frame. In its second half each player chooses the name that he uses,
// types a new one or erases one.
void FrontendCoreImpl::OrthoStateManager::RS_updateVersusKinds()
{
    int has_changed = 0;
    int has_other_name = 0;
    int has_other_lines = 0;

    if (!menu->page_state[0]) {
        // The first four lines are the kinds, then come the one for the names and the way back.
        if (menu->pressed & PAD_BUTTON_B || (menu->selection == 5 && menu->pressed & PAD_BUTTON_A)) {
            RS_eventPlay("frontend_back");
            menu->models[FRONTEND_MODEL_VERSUS_MOVIE]->target_frame = 0.0f;
            RS_setPage(PAGE_MAIN, 2);
        } else if (menu->pressed & PAD_BUTTON_A) {
            if (menu->selection == 4) {
                RS_eventPlay("frontend_select");
                RS_showVersusPilots();
            } else {
                if (current_saved_game.is_changed && can_save)
                    RS_saveWrite(&current_saved_game);
                versus.kind = menu->selection;
                versus.player_count = 2;
                versus.number = 0;
                RS_eventPlay("frontend_select");
                menu->models[FRONTEND_MODEL_VERSUS_MOVIE]->target_frame = 0.0f;
                RS_setPage(PAGE_VERSUS_LEVELS, 0);
            }
        }
    } else {
        for (int i = 0; i <= 1; i++) {
            if (menu->page_state[CRAFT_TYPE_PILOT_1 + i] == PILOT_ERASES) {
                float x;

                if (i == 0) {
                    x = menu->selections[i] == menu->page_state[CRAFT_TYPE_FIRST_QUESTION_TEXT] + i * 3 ? 133.0f : 205.0f;
                    menu->bars[i].RS_setEdges(-320.0f, 0.0f, 200.0f, x);
                } else {
                    x = menu->selections[i] == menu->page_state[CRAFT_TYPE_FIRST_QUESTION_TEXT] + i * 3 ? 178.0f : 103.0f;
                    menu->bars[i].RS_setEdges(320.0f, 0.0f, -200.0f, x);
                }
            } else if (i == 0) {
                if (menu->selections[i] == menu->first_lines[i])
                    menu->bars[0].RS_setEdges(-320.0f, 0.0f, 200.0f, 40.0f);
                else
                    menu->bars[0].RS_setEdges(-320.0f, 0.0f, 200.0f, 225.0f);
            } else {
                if (menu->selections[i] == menu->first_lines[i])
                    menu->bars[1].RS_setEdges(320.0f, 0.0f, -200.0f, 198.0f);
                else
                    menu->bars[1].RS_setEdges(320.0f, 0.0f, -200.0f, 0.0f);
            }

            int number = current_saved_game.versus_profile[i];

            if (menu->player_pressed[i] & PAD_BUTTON_B) {
                RS_eventPlay("frontend_back");
                switch (menu->page_state[CRAFT_TYPE_PILOT_1 + i]) {
                case PILOT_CHOOSES:
                    if (menu->page_state[CRAFT_TYPE_PILOT_1 + (i ^ 1)] == PILOT_CHOOSES
                        || menu->page_state[CRAFT_TYPE_PILOT_1 + (i ^ 1)] == PILOT_READY) {
                        RS_showVersusKinds();
                        return;
                    }
                    break;
                case PILOT_TYPES:
                    if (menu->page_state[CRAFT_TYPE_LETTERS + i] == 0) {
                        menu->page_state[CRAFT_TYPE_PILOT_1 + i] = PILOT_CHOOSES;
                        menu->overlays[i].RS_stop();
                    } else {
                        menu->page_state[CRAFT_TYPE_LETTERS + i]--;
                        menu->names[i][menu->page_state[CRAFT_TYPE_LETTERS + i]] = '-';
                        has_changed = 1;
                    }
                    break;
                case PILOT_READY:
                    menu->page_state[CRAFT_TYPE_PILOT_1 + i] = PILOT_CHOOSES;
                    has_changed = 1;
                    if (i == 0)
                        menu->last_lines[i] = menu->first_lines[i] + 2;
                    else
                        menu->first_lines[i] = menu->last_lines[i] - 2;
                    break;
                }
            } else if (menu->player_pressed[i] & PAD_BUTTON_A) {
                RS_eventPlay("frontend_select");
                switch (menu->page_state[CRAFT_TYPE_PILOT_1 + i]) {
                case PILOT_CHOOSES:
                    if (current_saved_game.RS_versusIsUsed(number)) {
                        if (menu->selections[i] == menu->first_lines[i] + (i ^ 1)) {
                            menu->page_state[CRAFT_TYPE_PILOT_1 + i] = PILOT_ERASES;
                            menu->page_state[CRAFT_TYPE_LETTERS + i] = 1;
                            RS_textImageSetVisible(&core->texts[menu->page_state[CRAFT_TYPE_FIRST_QUESTION_TEXT] + i * 3], 1);
                            RS_textImageSetVisible(&core->texts[menu->page_state[CRAFT_TYPE_FIRST_QUESTION_TEXT] + i * 3 + 1], 1);
                            RS_textImageSetVisible(&core->texts[menu->page_state[CRAFT_TYPE_FIRST_QUESTION_TEXT] + i * 3 + 2], 1);
                            menu->first_lines[i] = menu->page_state[CRAFT_TYPE_FIRST_QUESTION_TEXT] + i * 3;
                            menu->last_lines[i] = menu->page_state[CRAFT_TYPE_FIRST_QUESTION_TEXT] + i * 3 + 2;
                            menu->selections[i] = menu->page_state[CRAFT_TYPE_FIRST_QUESTION_TEXT] + i * 3 + 1;
                            has_other_lines = 1;
                        } else {
                            menu->page_state[CRAFT_TYPE_PILOT_1 + i] = PILOT_READY;
                            if (menu->page_state[CRAFT_TYPE_PILOT_1 + (i ^ 1)] == PILOT_READY) {
                                RS_showVersusKinds();
                                return;
                            }
                            has_changed = 1;
                            if (i == 0)
                                menu->last_lines[i] = menu->first_lines[i] + 1;
                            else
                                menu->first_lines[i] = menu->last_lines[i] - 1;
                        }
                    } else if (menu->selections[i] == menu->first_lines[i] + i) {
                        menu->page_state[CRAFT_TYPE_PILOT_1 + i] = PILOT_TYPES;
                        menu->page_state[CRAFT_TYPE_LETTERS + i] = 0;
                        menu->names[i][0] = '-';
                        menu->names[i][1] = '-';
                        menu->names[i][2] = '-';
                        menu->names[i][3] = 0;
                        menu->overlays[i].RS_start(menu->set, i + 3);
                        menu->overlays[i].RS_setReady(1);
                    }
                    break;
                case PILOT_TYPES:
                    has_changed = 1;
                    menu->names[i][menu->page_state[CRAFT_TYPE_LETTERS + i]] = menu->overlays[i].RS_getLetter();
                    menu->page_state[CRAFT_TYPE_LETTERS + i]++;
                    if (menu->page_state[CRAFT_TYPE_LETTERS + i] == NAME_LENGTH) {
                        menu->page_state[CRAFT_TYPE_PILOT_1 + i] = PILOT_CHOOSES;
                        has_other_lines = 1;
                        RS_saveSetVersusName(&current_saved_game, number, menu->names[i]);
                        menu->overlays[i].RS_stop();
                    }
                    break;
                case PILOT_ERASES:
                    if (menu->selections[i] == menu->page_state[CRAFT_TYPE_FIRST_QUESTION_TEXT] + i * 3)
                        RS_saveResetVersusProfile(&current_saved_game, number);
                    menu->page_state[CRAFT_TYPE_PILOT_1 + i] = PILOT_CHOOSES;
                    has_changed = 1;
                    has_other_lines = 1;
                    RS_textImageSetVisible(&core->texts[menu->page_state[CRAFT_TYPE_FIRST_QUESTION_TEXT] + i * 3], 0);
                    RS_textImageSetVisible(&core->texts[menu->page_state[CRAFT_TYPE_FIRST_QUESTION_TEXT] + i * 3 + 1], 0);
                    RS_textImageSetVisible(&core->texts[menu->page_state[CRAFT_TYPE_FIRST_QUESTION_TEXT] + i * 3 + 2], 0);
                    menu->first_lines[i] = menu->page_state[CRAFT_TYPE_NAME_TEXT] + i * 2;
                    menu->last_lines[i] = menu->first_lines[i] + 2;
                    menu->selections[i] = menu->first_lines[i] + i;
                    break;
                }
            } else if (menu->player_pressed[i] & PAD_BUTTON_UP) {
                if (menu->page_state[CRAFT_TYPE_PILOT_1 + i] == PILOT_CHOOSES && menu->selections[i] == menu->first_lines[i] + i) {
                    RS_eventPlay("frontend_move");
                    number--;
                    if (number == current_saved_game.versus_profile[i ^ 1])
                        number--;
                    if (number < 0)
                        number += VERSUS_PROFILE_COUNT;
                    current_saved_game.versus_profile[i] = number;
                    has_changed = 1;
                    has_other_name = 1;
                }
            } else if (menu->player_pressed[i] & PAD_BUTTON_DOWN) {
                if (menu->page_state[CRAFT_TYPE_PILOT_1 + i] == PILOT_CHOOSES && menu->selections[i] == menu->first_lines[i] + i) {
                    RS_eventPlay("frontend_move");
                    number++;
                    if (number == current_saved_game.versus_profile[i ^ 1])
                        number++;
                    if (number >= VERSUS_PROFILE_COUNT)
                        number -= VERSUS_PROFILE_COUNT;
                    current_saved_game.versus_profile[i] = number;
                    has_changed = 1;
                    has_other_name = 1;
                }
            }

            int j;

            // The two arrows next to the name blink while he can change it.
            if (menu->page_state[CRAFT_TYPE_PILOT_1 + i] == PILOT_CHOOSES && menu->selections[i] == menu->first_lines[i] + i) {
                for (j = 0; j <= 1; j++) {
                    float opacity = menu->icons.RS_getOpacity(i * 2 + j);

                    opacity += frame_seconds * 250.0f;
                    if (opacity > 255.0f)
                        opacity -= 255.0f;
                    menu->icons.RS_setOpacity(i * 2 + j, opacity);
                }
            } else {
                for (j = 0; j <= 1; j++)
                    menu->icons.RS_setOpacity(i * 2 + j, 60.0f);
            }
        }
    }
    if (has_changed)
        RS_showVersusNames();
    if (has_other_lines)
        RS_showSelection();
    if (has_other_name) {
        for (int i = 0; i <= 1; i++) {
            for (int j = menu->first_lines[i]; j < menu->last_lines[i]; j++) {
                if (j == -1)
                    break;
                if (j != menu->selections[i]) {
                    if (!menu->is_locked[j])
                        RS_textImageSetColor(&core->texts[j], 0, 255, 255, 255, 255);
                    else
                        RS_textImageSetColor(&core->texts[j], 0, 101, 101, 101, 255);
                }
            }
        }
    }
}

// Main menu: the page with the kinds of level for two players: the kinds are shown and one of them can be chosen.
void FrontendCoreImpl::OrthoStateManager::RS_showVersusKinds()
{
    menu->page_state[0] = 0;
    menu->bars[0].RS_setEdges(-320.0f, 0.0f, 200.0f, 265.0f);
    menu->models[FRONTEND_MODEL_VERSUS_KINDS]->plays_whole = 0;
    RS_modelToEnd(menu->models, FRONTEND_MODEL_VERSUS_KINDS);
    menu->overlays[0].RS_stop();
    menu->overlays[1].RS_stop();
    menu->is_sideways = 0;
    menu->first_lines[0] = 0;
    menu->last_lines[0] = 6;
    menu->selections[0] = 4;
    menu->first_lines[1] = -1;
    menu->last_lines[1] = 0;
    menu->selections[1] = 4;
    menu->bars[1].RS_hide();
    RS_showSelection();
    menu->models[FRONTEND_MODEL_VERSUS_MOVIE]->target_frame = 14.0f;
}

// Main menu: the page with the kinds of level for two players: the names of the players are shown, and each of them can choose his own.
void FrontendCoreImpl::OrthoStateManager::RS_showVersusPilots()
{
    menu->page_state[0] = 1;
    menu->page_state[CRAFT_TYPE_PILOT_1] = PILOT_CHOOSES;
    menu->page_state[CRAFT_TYPE_PILOT_2] = PILOT_CHOOSES;
    menu->models[FRONTEND_MODEL_VERSUS_KINDS]->plays_whole = 1;
    RS_modelToEnd(menu->models, FRONTEND_MODEL_VERSUS_KINDS);
    menu->is_sideways = 1;
    menu->first_lines[0] = menu->page_state[CRAFT_TYPE_NAME_TEXT];
    menu->last_lines[0] = menu->first_lines[0] + 2;
    menu->selections[0] = menu->first_lines[0];
    menu->first_lines[1] = menu->page_state[CRAFT_TYPE_NAME_TEXT] + 2;
    menu->last_lines[1] = menu->first_lines[1] + 2;
    menu->selections[1] = menu->first_lines[1] + 1;
    menu->bars[1].RS_setModel(menu->models[FRONTEND_MODEL_VERSUS_KINDS]);
    RS_showVersusNames();
    RS_showSelection();
    RS_modelToEnd(menu->models, 18);
}

// Main menu: the page starts on which the players choose a level against each other and its rules. page_time is how bright the two arrows beside the name of the
// level are, and page_state[1] whether they get brighter.
void FrontendCoreImpl::OrthoStateManager::RS_startVersusRules()
{
    TextImage *image;

    RS_musicSetFrontendState(FRONTEND_MUSIC_TITLE);
    menu->page_time = 1.0f;
    menu->page_state[1] = 0;
    versus.type = versus_levels[versus.kind][versus.number].type;
    menu->page_state[0] = menu->text_count;
    menu->text_parts[menu->text_count] = 9;
    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_versus_levelselect_leveldescriptions_assassin_bat_f_endorspace"), -0.025f, -0.12f, image, 0, 1);
    RS_textImageSetSize(image, 0.45f);
    menu->first_lines[0] = menu->text_count;
    menu->text_parts[menu->text_count] = 0;
    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_versus_levelselect_levelNames_bat_f_endorspace"), 0.0f, 0.0f, image, 0, 1);
    RS_setModels(FRONTEND_MODEL_VERSUS_RULES, BACKGROUND_MODEL_ANY, CRAFT_MODEL_NONE, 0);
    menu->arcs.RS_start();
    menu->bars[0].RS_setEdges(-320.0f, 0.0f, 200.0f, 40.0f);
    menu->icons.RS_setPicture(0, 4);
    menu->icons.RS_setPlace(0, -157.0f, 97.0f);
    menu->icons.RS_setPicture(1, 3);
    menu->icons.RS_setColor(1, 235, 215, 125);
    menu->icons.RS_setPicture(2, 3);
    menu->icons.RS_setMirrored(2, 1);
    menu->icons.RS_setColor(2, 235, 215, 125);
    RS_setBackgroundMovie(BACKGROUND_MOVIE_ANY);
    RS_showVersusRules();
}

// Main menu: shows the picture, the name and the rules of the level for several players that is chosen.
void FrontendCoreImpl::OrthoStateManager::RS_showVersusRules()
{
    versus.type = versus_levels[versus.kind][versus.number].type;

    int index = versus_levels[versus.kind][versus.number].index;
    int level = versus_level_numbers[index];

    versus.type = versus_levels[versus.kind][versus.number].type;

    int picture;

    switch (level) {
    case LEVEL_NUMBER_VS_DOG_F_ASTEROIDS:
        picture = 4;
        break;
    case LEVEL_NUMBER_VS_DOG_F_BESPIN:
        picture = 5;
        break;
    case LEVEL_NUMBER_VS_DOG_F_DEATH_STAR2:
        picture = 6;
        break;
    case LEVEL_NUMBER_VS_DOG_F_HOTH:
        picture = 8;
        break;
    case LEVEL_NUMBER_VS_DOG_F_ISON:
        picture = 9;
        break;
    case LEVEL_NUMBER_VS_DOG_F_ENDOR_SPACE:
        picture = 7;
        break;
    case LEVEL_NUMBER_VS_RAC_F_DEATH_STAR_TRENCH:
        picture = 10;
        break;
    case LEVEL_NUMBER_VS_RAC_S_ENDOR_SURFACE:
        picture = 11;
        break;
    case LEVEL_NUMBER_VS_RAC_S_TATOOINE:
        picture = 12;
        break;
    case LEVEL_NUMBER_VS_RAM_F_ASTEROIDS:
        picture = 13;
        break;
    case LEVEL_NUMBER_VS_RAM_F_GAS_PLATFORM:
        picture = 15;
        break;
    case LEVEL_NUMBER_VS_RAM_F_DEATH_STAR:
        picture = 14;
        break;
    case LEVEL_NUMBER_VS_RAM_F_HOTH:
        picture = 16;
        break;
    case LEVEL_NUMBER_VS_RAM_F_KOTHLIS:
        picture = 17;
        break;
    case LEVEL_NUMBER_VS_RAM_S_HOTH:
        picture = 18;
        break;
    case LEVEL_NUMBER_VS_RAM_W_ENDOR:
        picture = 19;
        break;
    case LEVEL_NUMBER_VS_RAM_W_TATOOINE:
        picture = 20;
        break;
    case LEVEL_NUMBER_VS_TAG_S_HOTH:
        picture = 26;
        break;
    case LEVEL_NUMBER_VS_TAG_F_ASTEROIDS:
        picture = 22;
        break;
    case LEVEL_NUMBER_VS_TAG_F_TATOOINE:
        picture = 25;
        break;
    case LEVEL_NUMBER_VS_TAG_F_ACADEMY:
        picture = 21;
        break;
    case LEVEL_NUMBER_VS_TAG_F_KOTHLIS:
        picture = 23;
        break;
    case LEVEL_NUMBER_VS_TAG_F_MAW:
        picture = 24;
        break;
    default:
        picture = 0;
        break;
    }

    menu->icons.RS_setPicture(0, picture);
    menu->icons.RS_setHasMask(0);
    menu->icons.RS_setOpacity(0, 191.0f);

    TextImage *image;

    menu->text_count = 2; // the description and the name of the level, from RS_startVersusRules, stay
    if (versus.type != VERSUS_TYPE_RACE) {
        menu->text_parts[menu->text_count] = 1;
        image = &core->texts[menu->text_count++];
        RS_textShowInImage(RS_textFind("FrntEnd_versus_rules_timeLimit"), 0.0f, 0.0f, image, 0, 1);

        menu->text_parts[menu->text_count] = 2;
        image = &core->texts[menu->text_count++];
        RS_textShowInImage(RS_textFind("FrntEnd_versus_rules_targetScore"), 0.0f, 0.0f, image, 0, 1);
    }

    menu->text_parts[menu->text_count] = 3;
    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_versus_rules_numberOfLives"), 0.0f, 0.0f, image, 0, 1);

    if (versus.type != VERSUS_TYPE_RACE) {
        menu->text_parts[menu->text_count] = 4;
        image = &core->texts[menu->text_count++];
        RS_textShowInImage(RS_textFind("FrntEnd_versus_rules_wingmenOn"), 0.0f, 0.0f, image, 0, 1);

        menu->text_parts[menu->text_count] = 5;
        image = &core->texts[menu->text_count++];
        RS_textShowInImage(RS_textFind("FrntEnd_versus_rules_powerUpsOn"), 0.0f, 0.0f, image, 0, 1);

        if (versus.kind == VERSUS_DOGFIGHT || versus.kind == VERSUS_TAG) {
            menu->text_parts[menu->text_count] = 6;
            image = &core->texts[menu->text_count++];
            RS_textShowInImage(RS_textFind("FrntEnd_versus_rules_wingmenKillsAddedToPlayerTotalOn"), 0.0f, 0.0f, image, 0, 1);
        }
    }

    menu->text_parts[menu->text_count] = 7;
    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_versus_levelselect_restoreDefaultSettings"), 0.0f, -40.0f / 480.0f, image, 0, 1);

    menu->text_parts[menu->text_count] = 7;
    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_versus_levelselect_back"), 0.0f, 0.0f, image, 0, 1);
    menu->line_count = menu->text_count;

    menu->text_parts[menu->text_count] = 8;
    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_versus_levelselect_selectscenario"), 0.0f, 0.0f, image, 0, 1);
    RS_textImageSetColor(image, 0, 235, 215, 125, 255);

    int i;

    for (i = 0; i < menu->text_count; i++) {
        RS_textImageSetVisible(&core->texts[i], 1);
        if (i == menu->first_lines[0])
            menu->text_x[0][i] = 80.0f;
        else
            menu->text_x[0][i] = 60.0f;
    }
    for (; i < FRONTEND_TEXT_COUNT; i++)
        RS_textImageSetVisible(&core->texts[i], 0);

    const VersusSettings *settings = RS_saveGetVersusRules(&current_saved_game, level);

    image = &core->texts[RULE_LEVEL];
    RS_textShowInImage(RS_textFind(versus_level_name_texts[index]), 0.0f, 0.0f, image, 0, 1);

    u16 text[256];
    u16 line[256];

    if (versus.type != VERSUS_TYPE_RACE) {
        const u16 *value;

        if (settings->time_limit == 1) {
            value = RS_textFind("FrntEnd_versus_rules_minute")->text;
        } else if (settings->time_limit != 255) {
            RS_textFormat(text, RS_textFind("FrntEnd_versus_rules_minutes")->text, settings->time_limit);
            value = text;
        } else {
            value = RS_textFind("FrntEnd_versus_rules_infinite")->text;
        }
        RS_textFormat(line, RS_textFind("FrntEnd_versus_rules_timeLimit")->text, value);
        RS_textImageSetText(&core->texts[RULE_TIME_LIMIT], line);
        if (settings->target_score != 0) {
            RS_textToWide(text, "%d");
            RS_textFormat(line, text, settings->target_score);
            value = line;
        } else {
            value = RS_textFind("FrntEnd_versus_rules_targetScoreNone")->text;
        }
        RS_textFormat(text, RS_textFind("FrntEnd_versus_rules_targetScore")->text, value);
        RS_textImageSetText(&core->texts[RULE_TARGET_SCORE], text);
        image = &core->texts[RULE_LIVES];
    } else {
        image = &core->texts[2];
    }
    if (settings->lives == 255)
        RS_textFormat(text, RS_textFind("FrntEnd_versus_rules_numberOfLivesInfinite")->text);
    else
        RS_textFormat(text, RS_textFind("FrntEnd_versus_rules_numberOfLives")->text, settings->lives + 1);
    RS_textImageSetText(image, text);
    if (versus.type != VERSUS_TYPE_RACE) {
        image = &core->texts[RULE_WINGMEN];
        if (settings->flags & VERSUS_FLAG_WINGMEN)
            RS_textImageSetText(image, RS_textFind("FrntEnd_versus_rules_wingmenOn")->text);
        else
            RS_textImageSetText(image, RS_textFind("FrntEnd_versus_rules_wingmenOff")->text);
        // The two levels with walkers, LEVEL_NUMBER_VS_RAM_W_ENDOR and LEVEL_NUMBER_VS_RAM_W_TATOOINE: their wingmen and power-ups can't be changed.
        if (index == 15 || index == 16) {
            menu->is_locked[RULE_WINGMEN] = 1;
            menu->is_locked[RULE_POWER_UPS] = 1;
        } else {
            menu->is_locked[RULE_WINGMEN] = 0;
            menu->is_locked[RULE_POWER_UPS] = 0;
        }
        image = &core->texts[RULE_POWER_UPS];
        if (settings->flags & VERSUS_FLAG_POWER_UPS)
            RS_textImageSetText(image, RS_textFind("FrntEnd_versus_rules_powerUpsOn")->text);
        else
            RS_textImageSetText(image, RS_textFind("FrntEnd_versus_rules_powerUpsOff")->text);
        if (versus.kind == VERSUS_DOGFIGHT || versus.kind == VERSUS_TAG) {
            image = &core->texts[RULE_WINGMEN_KILLS];
            if (settings->flags & VERSUS_FLAG_WINGMEN_KILLS)
                RS_textImageSetText(image, RS_textFind("FrntEnd_versus_rules_wingmenKillsAddedToPlayerTotalOn")->text);
            else
                RS_textImageSetText(image, RS_textFind("FrntEnd_versus_rules_wingmenKillsAddedToPlayerTotalOff")->text);
        }
    } else {
        menu->is_locked[RULE_WINGMEN] = 0;
        menu->is_locked[RULE_POWER_UPS] = 0;
    }
    image = &core->texts[0];
    RS_textImageSetText(image, RS_textFind(versus_level_description_texts[index])->text);
}

// Main menu: the page where the players choose a level against each other and its rules, each frame.
void FrontendCoreImpl::OrthoStateManager::RS_updateVersusRules()
{
    float low_x, high_x, low_y, high_y;

    // The two arrows stand on both sides of the name of the level and blink.
    RS_textImageMeasure(&core->texts[1], &low_x, &high_x, &low_y, &high_y);

    float x = -297.0f + menu->text_slides[1] * 30.0f;

    menu->icons.RS_setPlace(1, x, 38.0f);
    menu->icons.RS_setPlace(2, (high_x - low_x) * 640.0f + x + 28.0f, 38.0f);
    if (menu->selection == RULE_LEVEL) {
        if (menu->page_state[1] == 0) {
            menu->page_time -= frame_seconds * 510.0f;
            if (menu->page_time <= 0.0f) {
                menu->page_time = 0.0f;
                menu->page_state[1] = 1;
            }
        } else {
            menu->page_time += frame_seconds * 510.0f;
            if (menu->page_time >= 255.0f) {
                menu->page_time = 255.0f;
                menu->page_state[1] = 0;
            }
        }
        menu->icons.RS_setOpacity(1, versus.number != 0 ? menu->page_time : 0.0f);
        menu->icons.RS_setOpacity(2, versus.number != versus_level_counts[versus.kind] - 1 ? menu->page_time : 0.0f);
    } else {
        menu->icons.RS_setOpacity(1, 0.0f);
        menu->icons.RS_setOpacity(2, 0.0f);
    }

    int has_changed = 0;
    int has_moved = 0;
    int back_line = 4; // the last line; the one before it gives the rules their first values again

    if (versus.type != VERSUS_TYPE_RACE) {
        back_line = 9;
        if (versus.kind != VERSUS_DOGFIGHT && versus.kind != VERSUS_TAG)
            back_line = 8;
    }

    if (menu->pressed & PAD_BUTTON_B || (menu->selection == back_line && menu->pressed & PAD_BUTTON_A)) {
        RS_eventPlay("frontend_back");
        RS_setPage(PAGE_VERSUS_MENU, versus.kind);
    } else if (menu->pressed & PAD_BUTTON_A) {
        if (menu->selection == back_line - 1) {
            menu->texts_fade_first = 1;
            RS_setPage(PAGE_RESET_VERSUS_RULES, 0);
            return;
        }
        RS_eventPlay("frontend_select");
        if (menu->selection == RULE_LEVEL) {
            RS_setPage(PAGE_VERSUS_CRAFTS, 0);
        } else {
            menu->selection = RULE_LEVEL;
            RS_showSelection();
        }
    } else if (menu->pressed & (PAD_BUTTON_LEFT | PAD_BUTTON_RIGHT)) {
        has_changed = 1;

        int level = versus_level_numbers[versus_levels[versus.kind][versus.number].index];
        const VersusSettings *settings = RS_saveGetVersusRules(&current_saved_game, level);
        int rule;

        if (versus.type != VERSUS_TYPE_RACE) {
            rule = menu->selection;
        } else {
            switch (menu->selection) {
            case 1:
                rule = RULE_LEVEL;
                break;
            case 2:
                rule = RULE_LIVES;
                break;
            default:
                rule = RULE_NONE;
                break;
            }
        }

        int step; // by which a number changes

        switch (rule) {
        case RULE_LEVEL:
            if (menu->pressed & PAD_BUTTON_LEFT) {
                if (versus.number != 0) {
                    versus.number--;
                    RS_eventPlay("frontend_move");
                    has_moved = 1;
                } else {
                    versus.number = 0;
                    RS_eventPlay("frontend_no");
                }
            } else {
                int count = versus_level_counts[versus.kind];

                if (versus.kind == VERSUS_SPECIAL && !RS_saveIsFlagOn(&current_saved_game, PROFILE_VERSUS_SPECIAL))
                    count--;
                if (versus.number != count - 1) {
                    versus.number++;
                    RS_eventPlay("frontend_move");
                    has_moved = 1;
                } else {
                    versus.number = count - 1;
                    RS_eventPlay("frontend_no");
                }
            }
            break;
        case RULE_TIME_LIMIT: {
            RS_eventPlay("frontend_select");

            int minutes;

            if (menu->pressed & PAD_BUTTON_LEFT) {
                if (settings->time_limit == 255) {
                    minutes = 20;
                } else {
                    minutes = settings->time_limit - 1;
                    if (minutes <= 0)
                        minutes = 20;
                }
            } else {
                if (settings->time_limit == 255) {
                    minutes = 1;
                } else {
                    minutes = settings->time_limit + 1;
                    if (minutes > 20)
                        minutes = 1;
                }
            }
            RS_saveSetTimeLimit(&current_saved_game, level, minutes);
            break;
        }
        case RULE_TARGET_SCORE: {
            RS_eventPlay("frontend_select");

            int highest;
            int score;

            if (versus.kind == VERSUS_DOGFIGHT) {
                step = settings->target_score < 20 ? 1 : 5;
                highest = 100;
            } else {
                step = 1000;
                highest = 20000;
            }
            if (menu->pressed & PAD_BUTTON_LEFT) {
                score = settings->target_score - step;
                if (score < 0)
                    score = highest;
            } else {
                score = settings->target_score + step;
                if (score > highest)
                    score = 0;
            }
            RS_saveSetTargetScore(&current_saved_game, level, score);
            break;
        }
        case RULE_LIVES: {
            RS_eventPlay("frontend_select");

            int lives;

            step = settings->lives < 19 ? 1 : 5;
            if (menu->pressed & PAD_BUTTON_LEFT) {
                if (settings->lives == 255) {
                    lives = 94;
                } else {
                    lives = settings->lives - step;
                    if (lives < 0)
                        lives = 255;
                }
            } else {
                if (settings->lives == 255) {
                    lives = 0;
                } else {
                    lives = settings->lives + step;
                    if (lives > 94)
                        lives = 255;
                }
            }
            RS_saveSetLives(&current_saved_game, level, lives);
            break;
        }
        case RULE_WINGMEN:
            RS_eventPlay("frontend_select");
            if (settings->flags & VERSUS_FLAG_WINGMEN)
                RS_saveClearVersusFlag(&current_saved_game, level, VERSUS_FLAG_WINGMEN);
            else
                RS_saveSetVersusFlag(&current_saved_game, level, VERSUS_FLAG_WINGMEN);
            break;
        case RULE_POWER_UPS:
            RS_eventPlay("frontend_select");
            if (settings->flags & VERSUS_FLAG_POWER_UPS)
                RS_saveClearVersusFlag(&current_saved_game, level, VERSUS_FLAG_POWER_UPS);
            else
                RS_saveSetVersusFlag(&current_saved_game, level, VERSUS_FLAG_POWER_UPS);
            break;
        case RULE_WINGMEN_KILLS:
            RS_eventPlay("frontend_select");
            if (settings->flags & VERSUS_FLAG_WINGMEN_KILLS)
                RS_saveClearVersusFlag(&current_saved_game, level, VERSUS_FLAG_WINGMEN_KILLS);
            else
                RS_saveSetVersusFlag(&current_saved_game, level, VERSUS_FLAG_WINGMEN_KILLS);
            break;
        default:
            has_changed = 0;
            break;
        }
    }

    if (has_changed)
        RS_showVersusRules();
    if (has_moved) {
        for (int i = 0; i <= 1; i++) {
            for (int j = menu->first_lines[i]; j < menu->last_lines[i]; j++) {
                if (j == -1)
                    break;
                if (j != menu->selections[i]) {
                    if (!menu->is_locked[j])
                        RS_textImageSetColor(&core->texts[j], 0, 255, 255, 255, 255);
                    else
                        RS_textImageSetColor(&core->texts[j], 0, 101, 101, 101, 255);
                }
            }
        }
    }
}

// Main menu: the page that asks whether the rules of a level for several players should get their first values again.
void FrontendCoreImpl::OrthoStateManager::RS_startResetVersusRules()
{
    RS_startResetSettings("FrntEnd_opts_gameSettings_gameSettings");
    RS_textImageSetPosition(&core->texts[0], 300.0f / 640.0f, 260.0f / 480.0f);
    RS_textImageSetPosition(&core->texts[1], 460.0f / 640.0f, 260.0f / 480.0f);
    RS_textImageSetPosition(&core->texts[2], 410.0f / 640.0f, 210.0f / 480.0f);
    RS_textShowInImage(RS_textFind("FrntEnd_opts_gameSettings_restoreDefault"), 0.0f, 0.0f, &core->texts[3], 1, 0);
    RS_textShowInImage(RS_textFind("FrntEnd_opts_gameSettings_gameSettings"), 0.0f, 0.0f, &core->texts[4], 1, 0);
    RS_textImageSetColor(&core->texts[4], 0, 235, 215, 125, 255);
    menu->texts_fade_first = 1;
}

// Main menu: the page where several players choose their crafts starts. Each player has a text with his leader's name, the lines with what he starts with, one that
// says that he is ready, and the name of his craft. The one that he is ready with is above those lines for the first player, and below them for the second one.
void FrontendCoreImpl::OrthoStateManager::RS_startVersusCrafts()
{
    TextImage *image;
    int i;

    RS_musicSetFrontendState(FRONTEND_MUSIC_TITLE);
    for (i = 0; i < versus.player_count; i++) {
        menu->page_state[CRAFTS_FIRST_TEXT + i] = menu->text_count;
        menu->page_state[i] = 0;

        {
            unsigned char name_parts[2] = {0, 1};
            const char *names[2] = {"FrntEnd_versus_craftSelect_redLeader", "FrntEnd_versus_craftSelect_goldLeader"};

            menu->text_parts[menu->text_count] = name_parts[i];
            image = &core->texts[menu->text_count++];
            RS_textShowInImage(RS_textFind(names[i]), 0.0f, 0.0f, image, 1, 0);
        }
        menu->last_lines[i] = menu->text_count;
        if (i == 0) {
            menu->page_state[CRAFTS_READY_TEXT] = menu->text_count;
            menu->text_parts[menu->text_count] = 4;
            image = &core->texts[menu->text_count++];
            RS_textShowInImage(RS_textFind(craft_select_text_names[0]), 0.0f, 0.0f, image, 1, 0);
        }

        unsigned char rule_parts[CRAFT_RULE_COUNT] = {6, 12, 8, 10, 14, 16};
        char name[256];

        menu->page_state[CRAFTS_FIRST_RULE_TEXT + i] = menu->text_count;
        for (int j = 0; j < CRAFT_RULE_COUNT; j++) {
            sprintf(name, craft_select_rule_text_names[j], i + 1);
            menu->text_parts[menu->text_count] = rule_parts[j] + i;
            menu->text_columns[menu->text_count] = i;
            if (i == 0)
                menu->text_x[0][menu->text_count] = 53.0f;
            else
                menu->text_x[i][menu->text_count] = 416.0f;
            image = &core->texts[menu->text_count++];
            RS_textShowInImage(RS_textFind(name), 0.0f, 0.0f, image, 1, 0);
            RS_textImageSetSize(image, 0.56f);
        }
        menu->page_state[CRAFTS_LAST_RULE_TEXT + i] = menu->text_count;
        if (i == 1) {
            menu->page_state[CRAFTS_READY_TEXT + 1] = menu->text_count;
            menu->text_parts[menu->text_count] = 5;
            image = &core->texts[menu->text_count++];
            RS_textShowInImage(RS_textFind(craft_select_text_names[1]), 0.0f, 0.0f, image, 1, 0);
        }
        menu->page_state[CRAFTS_NAME_TEXT + i] = menu->text_count;
        menu->text_parts[menu->text_count] = 26 + i;
        image = &core->texts[menu->text_count++];
        RS_textShowInImage(RS_textFind(craft_select_text_names[8 + i]), 0.0f, 0.0f, image, 1, 0);
        RS_textImageSetSize(image, 0.43f);
    }

    int index = versus_levels[versus.kind][versus.number].index; // UNUSED: read again below

    menu->text_parts[menu->text_count] = 19;
    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("frntend_versus_craftselect_selectcraft"), 0.0f, 0.0f, image, 1, 0);
    RS_textImageSetColor(image, 0, 235, 215, 125, 255);

    Vec3 position;

    position.u.values[2] = -100.0f;

    const VersusSettings *settings = RS_saveGetVersusRules(&current_saved_game,
                                                           versus_level_numbers[versus_levels[versus.kind][versus.number].index]);

    for (i = 0; i < menu->text_count; i++)
        RS_textImageSetVisible(&core->texts[i], 1);

    menu->bars[0].RS_setEdges(-320.0f, 0.0f, 200.0f, 40.0f);
    menu->bars[1].RS_setEdges(320.0f, 0.0f, -200.0f, 220.0f);
    RS_showVersusCrafts();
    for (i = 0; i < versus.player_count; i++) {
        if (i == 0) {
            position.u.values[0] = -18.0f;
            position.u.values[1] = 5.0f;
        } else {
            position.u.values[0] = 18.0f;
            position.u.values[1] = -5.0f;
        }
        RS_frontendWireframeShow(menu->versus_crafts[i]);
        RS_frontendWireframeSetPosition(menu->versus_crafts[i], &position);
        menu->versus_crafts[i]->set = menu->set;
        menu->strips[i].RS_start(i, versus.player_count, versus_levels[versus.kind][versus.number].crafts[i], settings->player_types[i], menu->set);
    }

    RS_setModels(FRONTEND_MODEL_VERSUS, BACKGROUND_MODEL_ANY, CRAFT_MODEL_NONE, 0);
    menu->arcs.RS_setTexture(menu->set, 2, ARC_PICTURE_VERSUS_CRAFTS_RED);
    menu->arcs.RS_setTexture(menu->set, 3, ARC_PICTURE_VERSUS_CRAFTS_GOLD);
    menu->arcs.RS_setModel(menu->set, 2, menu->models[menu->next_model], 24);
    menu->arcs.RS_setModel(menu->set, 3, menu->models[menu->next_model], 25);
    menu->icons.RS_setPicture(0, 0);
    menu->icons.RS_setPicture(1, 1);
    menu->icons.RS_setPicture(2, 0);
    menu->icons.RS_setPicture(3, 1);
    menu->icons.RS_setColor(0, 144, 39, 63);
    menu->icons.RS_setColor(1, 144, 39, 63);
    menu->icons.RS_setColor(2, 176, 139, 51);
    menu->icons.RS_setColor(3, 176, 139, 51);
    menu->icons.RS_setOpacity(0, 60.0f);
    menu->icons.RS_setOpacity(1, 60.0f);
    menu->icons.RS_setOpacity(2, 60.0f);
    menu->icons.RS_setOpacity(3, 60.0f);
    menu->icons.RS_setPart(0, 22);
    menu->icons.RS_setPart(1, 23);
    menu->icons.RS_setPart(2, 20);
    menu->icons.RS_setPart(3, 21);
    menu->icons.RS_setPicture(4, 2);
    menu->icons.RS_setPlace(4, -183.0f, 5.0f);
    menu->icons.RS_setColor(4, 144, 39, 63);
    menu->icons.RS_setOpacity(4, 128.0f);
    menu->icons.RS_setPicture(5, 2);
    menu->icons.RS_setPlace(5, 181.0f, 5.0f);
    menu->icons.RS_setColor(5, 176, 139, 51);
    menu->icons.RS_setOpacity(5, 128.0f);
    RS_setBackgroundMovie(BACKGROUND_MOVIE_ANY);
    menu->text_align_mode = 2;
}

// Whether a craft is among some, that have a bit each.
inline int RS_craftIsAmong(int crafts, int craft)
{
    return crafts & (1 << craft);
}

// craft: 1 << a PLAYER::PLAYER_TYPE.
inline int RS_craftHasR2Unit(int craft)
{
    if (craft == 1 << PLAYER::PLAYER_TYPE_XWING || craft == 1 << PLAYER::PLAYER_TYPE_YWING || craft == 1 << PLAYER::PLAYER_TYPE_JSF
        || craft == 1 << PLAYER::PLAYER_TYPE_NSF)
        return 1;
    return 0;
}

// Main menu: the page where two players choose their crafts: shows the craft of each and what it has in this level.
void FrontendCoreImpl::OrthoStateManager::RS_showVersusCrafts()
{
    int i;
    TextImage *image;
    int level = versus_level_numbers[versus_levels[versus.kind][versus.number].index];

    versus.type = versus_levels[versus.kind][versus.number].type;

    const VersusSettings *settings = RS_saveGetVersusRules(&current_saved_game, level);

    for (i = 0; i < versus.player_count; i++) {
        if (settings->player_types[i] == PLAYER::PLAYER_TYPE_SLAVE_EP2)
            RS_saveSetVersusPlayerType(&current_saved_game, level, PLAYER::PLAYER_TYPE_SLAVE, i, 0);

        int crafts = versus_levels[versus.kind][versus.number].crafts[i];

        crafts &= RS_frontendGetUnlockedCrafts();
        if (!RS_craftIsAmong(crafts, settings->player_types[i])) {
            int craft = 0;

            while (!RS_craftIsAmong(crafts, craft))
                craft++;
            RS_saveSetVersusPlayerType(&current_saved_game, level, craft, i, 1);
        }
        if (menu->page_state[i] == CRAFTS_CHOOSES)
            (menu->strips + i)->can_turn = 1;
        else
            (menu->strips + i)->can_turn = 0;
    }

    for (i = 0; i < versus.player_count; i++) {
        int shown;

        RS_frontendWireframeSetCraft(menu->versus_crafts[i], settings->player_types[i]);

        int craft = 1 << settings->player_types[i];

        if (menu->page_state[i] == CRAFTS_READY) {
            shown = i + 6;
            menu->last_lines[i] = 0;
        } else if (menu->page_state[i] == CRAFTS_CHOOSES) {
            shown = i;
            menu->first_lines[i] = menu->page_state[CRAFTS_FIRST_TEXT + i];
            menu->last_lines[i] = menu->first_lines[i] + 1;
        } else {
            int skipped = i - 1; // the first player has one line more above his rules, the second one below them

            menu->first_lines[i] = menu->page_state[CRAFTS_FIRST_RULE_TEXT + i] + skipped;
            menu->last_lines[i] = menu->page_state[CRAFTS_LAST_RULE_TEXT + i] + i;
            shown = i + 4;
        }
        if (shown <= 1) {
            RS_textImageSetVisible(&core->texts[menu->page_state[CRAFTS_READY_TEXT + i]], 0);
        } else {
            RS_textImageSetVisible(&core->texts[menu->page_state[CRAFTS_READY_TEXT + i]], 1);
            RS_textImageSetText(&core->texts[menu->page_state[CRAFTS_READY_TEXT + i]], RS_textFind(craft_select_text_names[shown])->text);
        }

        const char *craft_names[] = { "FrntEnd_versus_craftSelect_craftNames_xwing", "FrntEnd_versus_craftSelect_craftNames_bwing",
            "FrntEnd_versus_craftSelect_craftNames_awing", "FrntEnd_versus_craftSelect_craftNames_cloudcar",
            "FrntEnd_versus_craftSelect_craftNames_snowspeeder", "FrntEnd_versus_craftSelect_craftNames_ywing",
            "FrntEnd_versus_craftSelect_craftNames_falcon", "FrntEnd_versus_craftSelect_craftNames_falcon",
            "FrntEnd_versus_craftSelect_craftNames_falcon", "FrntEnd_versus_craftSelect_craftNames_falcon",
            "FrntEnd_versus_craftSelect_craftNames_tiefighter", "FrntEnd_versus_craftSelect_craftNames_tieinterceptor",
            "FrntEnd_versus_craftSelect_craftNames_tiebomber", "FrntEnd_versus_craftSelect_craftNames_tiehunter",
            "FrntEnd_versus_craftSelect_craftNames_tievader", "FrntEnd_versus_craftSelect_craftNames_t16",
            "FrntEnd_versus_craftSelect_craftNames_shuttle", "FrntEnd_versus_craftSelect_craftNames_shuttle",
            "FrntEnd_versus_craftSelect_craftNames_slave1", "FrntEnd_versus_craftSelect_craftNames_slave1",
            "FrntEnd_versus_craftSelect_craftNames_nsf", "FrntEnd_versus_craftSelect_craftNames_nsf",
            "FrntEnd_versus_craftSelect_craftNames_speederbike", "FrntEnd_versus_craftSelect_craftNames_speederbike",
            "FrntEnd_versus_craftSelect_craftNames_swoopbike", "FrntEnd_versus_craftSelect_craftNames_atst",
            "FrntEnd_versus_craftSelect_craftNames_atst", "FrntEnd_versus_craftSelect_craftNames_atpt",
            "FrntEnd_versus_craftSelect_craftNames_jsf" };

        RS_textImageSetText(&core->texts[menu->page_state[CRAFTS_NAME_TEXT + i]], RS_textFind(craft_names[settings->player_types[i]])->text);

        u16 text[256];
        char name[256];
        const char *rocket_names[] = { "FrntEnd_versus_rules_weapons_concussionMissiles", "FrntEnd_versus_rules_weapons_clusterMissiles",
            "FrntEnd_versus_rules_weapons_protonTorps", "FrntEnd_versus_rules_weapons_protonBombs", "FrntEnd_versus_rules_weapons_sonicMine",
            "FrntEnd_versus_rules_weapons_none" };
        const char *upgrade_names[] = { "FrntEnd_versus_rules_weapons_standard", "FrntEnd_versus_rules_weapons_adv", "FrntEnd_versus_rules_weapons_homing",
            "FrntEnd_versus_rules_weapons_advHoming", "FrntEnd_versus_rules_weapons_spread", "FrntEnd_versus_rules_weapons_advSpread" };
        const char *titles[] = { "FrntEnd_versus_rules_player1PrimaryWeapons", "FrntEnd_versus_rules_player2PrimaryWeapons" };
        // four levels of each kind of rocket, for the TIE bomber
        const char *first_rocket_names[] = { "FrntEnd_versus_rules_weapons_concussionMissiles", "FrntEnd_versus_rules_weapons_advConcussionMissiles",
            "FrntEnd_versus_rules_weapons_homingConcussionMissiles", "FrntEnd_versus_rules_weapons_advHomingConcussionMissiles",
            "FrntEnd_versus_rules_weapons_clusterMissiles", "FrntEnd_versus_rules_weapons_advClusterMissiles",
            "FrntEnd_versus_rules_weapons_homingClusterMissiles", "FrntEnd_versus_rules_weapons_advHomingClusterMissiles",
            "FrntEnd_versus_rules_weapons_protonTorps", "FrntEnd_versus_rules_weapons_advProtonTorpedoes",
            "FrntEnd_versus_rules_weapons_homingProtonTorpedoes", "FrntEnd_versus_rules_weapons_advHomingProtonTorpedoes" };

        image = &core->texts[menu->page_state[CRAFTS_FIRST_RULE_TEXT + i]];
        if (settings->player_types[i] != PLAYER::PLAYER_TYPE_TIE_BOMBER) {
            RS_textFormat(text, RS_textFind(titles[i])->text, RS_textFind(upgrade_names[settings->first_upgrades[i]])->text);
        } else {
            int kind = settings->first_upgrades[i];
            int upgrade = settings->first_upgrades[i] >> 4;

            kind &= 15;

            int number = kind * 4 + upgrade;

            RS_textFormat(text, RS_textFind(titles[i])->text, RS_textFind(first_rocket_names[number])->text);
        }
        RS_textImageSetText(image, text);

        int line = menu->page_state[CRAFTS_FIRST_RULE_TEXT + i] + CRAFT_RULE_R2_UNIT;

        image = &core->texts[line];

        int has_r2_unit = RS_craftHasR2Unit(craft);

        if (has_r2_unit && settings->has_droid[i]) {
            sprintf(name, craft_select_rule_text_names[CRAFT_RULE_R2_UNIT], i + 1);
            menu->is_locked[line] = 0;
        } else {
            sprintf(name, craft_select_rule_text_names[6], i + 1);
            if (!has_r2_unit)
                menu->is_locked[line] = 1;
        }
        RS_textImageSetText(image, RS_textFind(name)->text);

        line = menu->page_state[CRAFTS_FIRST_RULE_TEXT + i] + CRAFT_RULE_SECOND_WEAPON;
        if (craft == 1 << PLAYER::PLAYER_TYPE_SNOW_SPEEDER || craft == 1 << PLAYER::PLAYER_TYPE_TIE_FIGHTER || craft == 1 << PLAYER::PLAYER_TYPE_TIE_INTERCEPTOR
            || craft == 1 << PLAYER::PLAYER_TYPE_IMPERIAL_SHUTTLE || craft == 1 << PLAYER::PLAYER_TYPE_SPEEDER_BIKE || craft == 1 << PLAYER::PLAYER_TYPE_ATPT
            || craft == 1 << PLAYER::PLAYER_TYPE_ATST || craft == 1 << PLAYER::PLAYER_TYPE_SWOOP_BIKE)
            menu->is_locked[line] = 1;
        else
            menu->is_locked[line] = 0;
        image = &core->texts[line];

        int kind = settings->second_kinds[i];

        if (kind == UPGRADE_NONE)
            kind = 5; // the last one of rocket_names
        sprintf(name, craft_select_rule_text_names[CRAFT_RULE_SECOND_WEAPON], i + 1);
        RS_textFormat(text, RS_textFind(name)->text, RS_textFind(rocket_names[kind])->text);
        RS_textImageSetText(image, text);

        int upgrade = settings->second_levels[i];

        // Bombs spread where rockets are homing.
        if (settings->second_kinds[i] == UPGRADE_BOMBS && settings->second_levels[i] & 2)
            upgrade += 2;

        int upgrade_line = menu->page_state[CRAFTS_FIRST_RULE_TEXT + i] + CRAFT_RULE_SECOND_LEVEL;
        if (craft == 1 << PLAYER::PLAYER_TYPE_SNOW_SPEEDER || craft == 1 << PLAYER::PLAYER_TYPE_TIE_FIGHTER || craft == 1 << PLAYER::PLAYER_TYPE_TIE_INTERCEPTOR
            || craft == 1 << PLAYER::PLAYER_TYPE_IMPERIAL_SHUTTLE || craft == 1 << PLAYER::PLAYER_TYPE_SPEEDER_BIKE || craft == 1 << PLAYER::PLAYER_TYPE_ATPT
            || craft == 1 << PLAYER::PLAYER_TYPE_ATST || craft == 1 << PLAYER::PLAYER_TYPE_SWOOP_BIKE)
            menu->is_locked[upgrade_line] = 1;
        else
            menu->is_locked[upgrade_line] = 0;
        image = &core->texts[upgrade_line];
        sprintf(name, craft_select_rule_text_names[CRAFT_RULE_SECOND_LEVEL], i + 1);
        RS_textFormat(text, RS_textFind(name)->text, RS_textFind(upgrade_names[upgrade])->text);
        RS_textImageSetText(image, text);
        RS_textFormat(text, RS_textFind(craft_select_rule_text_names[CRAFT_RULE_HEALTH])->text, settings->health[i]);
        RS_textImageSetText(&core->texts[menu->page_state[CRAFTS_FIRST_RULE_TEXT + i] + CRAFT_RULE_HEALTH], text);
    }

    int number;

    image = &core->texts[menu->page_state[CRAFTS_FIRST_RULE_TEXT] + CRAFT_RULE_TARGETING];
    if (settings->flags & VERSUS_FLAG_ADVANCED_TARGETING_1)
        number = 5;
    else if (settings->flags & VERSUS_FLAG_TARGETING_1)
        number = 7;
    else
        number = 8;
    RS_textImageSetText(image, RS_textFind(craft_select_rule_text_names[number])->text);
    image = &core->texts[menu->page_state[CRAFTS_FIRST_RULE_TEXT + 1] + CRAFT_RULE_TARGETING];
    if (settings->flags & VERSUS_FLAG_ADVANCED_TARGETING_2)
        number = 5;
    else if (settings->flags & VERSUS_FLAG_TARGETING_2)
        number = 7;
    else
        number = 8;
    RS_textImageSetText(image, RS_textFind(craft_select_rule_text_names[number])->text);

    RS_showSelection();
    for (i = 0; i < versus.player_count; i++) {
        if (menu->page_state[i] != CRAFTS_SETS_RULES) {
            for (int j = 0; j < CRAFT_RULE_COUNT; j++)
                RS_textImageSetColor(&core->texts[menu->page_state[CRAFTS_FIRST_RULE_TEXT + i] + j], 0, 101, 101, 101, 255);
        }
    }
}

// Main menu: the page where two players choose their crafts, each frame: what each player presses changes his craft and weapons, and the
// craft turns with the C-stick.
void FrontendCoreImpl::OrthoStateManager::RS_updateVersusCrafts()
{
    int i;
    int has_changed = 0;
    int old_line = -1; // of the second player
    int level = versus_level_numbers[versus_levels[versus.kind][versus.number].index];
    const VersusSettings *settings = RS_saveGetVersusRules(&current_saved_game, level);

    if (menu->pressed & PAD_BUTTON_B) {
        for (i = 0; i < versus.player_count; i++) {
            if (menu->player_pressed[i] & PAD_BUTTON_B) {
                if (menu->page_state[i] == CRAFTS_CHOOSES) {
                    RS_eventPlay("frontend_back");
                    RS_setPage(PAGE_VERSUS_LEVELS, 0);
                    return;
                }
                RS_eventPlay("frontend_back");
                menu->page_state[i]--;
                if (i == 1 && menu->page_state[1] == CRAFTS_SETS_RULES) {
                    old_line = menu->selections[i];
                    menu->selections[i] = menu->page_state[CRAFTS_READY_TEXT + i];
                }
                has_changed = 1;
            }
        }
    } else if (menu->pressed & PAD_BUTTON_A) {
        int ready_count = 0;

        for (i = 0; i < versus.player_count; i++) {
            if (menu->player_pressed[i] & PAD_BUTTON_A) {
                RS_eventPlay("frontend_select");
                if (menu->page_state[i] == CRAFTS_CHOOSES
                    || (menu->page_state[i] == CRAFTS_SETS_RULES && menu->selections[i] == menu->page_state[CRAFTS_READY_TEXT + i])) {
                    if (i == 1 && menu->page_state[i] == CRAFTS_CHOOSES) {
                        old_line = menu->selections[i];
                        menu->selections[i] = menu->page_state[CRAFTS_READY_TEXT + i];
                    } else if (menu->page_state[i] == CRAFTS_SETS_RULES) {
                        old_line = menu->selections[i];
                    }
                    menu->page_state[i]++;
                    has_changed = 1;
                } else if (menu->page_state[i] == CRAFTS_SETS_RULES) {
                    menu->selections[i] = menu->page_state[CRAFTS_READY_TEXT + i];
                    has_changed = 1;
                }
            }
            if (menu->page_state[i] == CRAFTS_READY)
                ready_count++;
        }
        if (ready_count == versus.player_count) {
            core->level = versus_level_numbers[versus_levels[versus.kind][versus.number].index];
            core->level_part = 0;
            RS_eventPlay("frontend_yes");
            RS_musicInterludeStop();
            RS_musicThemeStop(0);
            RS_musicKeepZone();
            if (current_saved_game.is_changed && can_save)
                RS_saveWrite(&current_saved_game);

            int index = versus_levels[versus.kind][versus.number].index;

            // In the three levels among asteroids the players get the Slave I of Episode II if one of them flies it against the Jedi starfighter of the other.
            if (index == 0 || index == 9 || index == 18) {
                if (settings->player_types[0] == PLAYER::PLAYER_TYPE_SLAVE && settings->player_types[1] == PLAYER::PLAYER_TYPE_JSF)
                    RS_saveSetVersusPlayerType(&current_saved_game, level, PLAYER::PLAYER_TYPE_SLAVE_EP2, 0, 0);
                else if (settings->player_types[0] == PLAYER::PLAYER_TYPE_JSF && settings->player_types[1] == PLAYER::PLAYER_TYPE_SLAVE)
                    RS_saveSetVersusPlayerType(&current_saved_game, level, PLAYER::PLAYER_TYPE_SLAVE_EP2, 1, 0);
            }
            RS_setPage(PAGE_LEVEL, 0);
            return;
        }
    } else if (menu->pressed & (PAD_BUTTON_LEFT | PAD_BUTTON_RIGHT)) {
        for (i = 0; i < versus.player_count; i++) {
            if (menu->page_state[i] == CRAFTS_SETS_RULES && menu->player_pressed[i] & (PAD_BUTTON_LEFT | PAD_BUTTON_RIGHT)) {
                has_changed = 1;
                RS_eventPlay("frontend_select");
                switch (menu->selections[i] - menu->page_state[CRAFTS_FIRST_RULE_TEXT + i]) {
                case CRAFT_RULE_FIRST_WEAPON: {
                    int upgrade;

                    if (settings->player_types[i] != PLAYER::PLAYER_TYPE_TIE_BOMBER) {
                        if (menu->player_pressed[i] & PAD_BUTTON_LEFT)
                            upgrade = 0;
                        else
                            upgrade = 1;
                    } else {
                        // The rockets of the bomber: their kind, and four levels of each.
                        upgrade = settings->first_upgrades[i];

                        int kind_level = upgrade >> 4;
                        int kind = upgrade & 15;

                        if (menu->player_pressed[i] & PAD_BUTTON_LEFT) {
                            if (kind_level != 0) {
                                kind_level--;
                            } else if (kind > 0) {
                                kind--;
                                kind_level = 3;
                            }
                        } else {
                            if (kind_level != 3) {
                                kind_level++;
                            } else if (kind != 2) {
                                kind++;
                                kind_level = 0;
                            }
                        }
                        upgrade = kind | kind_level << 4;
                    }
                    RS_saveSetVersusFirstUpgrade(&current_saved_game, level, upgrade, i);
                    break;
                }
                case CRAFT_RULE_R2_UNIT:
                    if (settings->has_droid[i])
                        RS_saveSetVersusDroid(&current_saved_game, level, 0, i);
                    else
                        RS_saveSetVersusDroid(&current_saved_game, level, 1, i);
                    break;
                case CRAFT_RULE_SECOND_WEAPON: {
                    int type = settings->player_types[i];

                    if (type != PLAYER::PLAYER_TYPE_TIE_BOMBER && type != PLAYER::PLAYER_TYPE_CLOUD_CAR && type != PLAYER::PLAYER_TYPE_TIE_FIGHTER
                        && type != PLAYER::PLAYER_TYPE_TIE_INTERCEPTOR && type != PLAYER::PLAYER_TYPE_SNOW_SPEEDER && type != PLAYER::PLAYER_TYPE_LAND_SPEEDER
                        && type != PLAYER::PLAYER_TYPE_IMPERIAL_SHUTTLE) {
                        // Only whether these are 0 counts.
                        int has_bombs = type == PLAYER::PLAYER_TYPE_YWING ? 2 : 0;
                        int has_mines = type == PLAYER::PLAYER_TYPE_JSF || type == PLAYER::PLAYER_TYPE_SLAVE ? 1 : 0;
                        int kind = settings->second_kinds[i];

                        if (menu->player_pressed[i] & PAD_BUTTON_LEFT) {
                            if (kind != UPGRADE_NONE) {
                                kind--;
                                if (kind < 0)
                                    kind = UPGRADE_NONE;
                                else if (has_mines && kind == UPGRADE_BOMBS)
                                    kind = UPGRADE_PROTON_TORPEDOES;
                            }
                        } else {
                            if (kind == UPGRADE_NONE)
                                kind = 0;
                            else
                                kind++;
                            if (has_mines) {
                                if (kind > 2)
                                    kind = UPGRADE_MINES;
                            } else if (!has_bombs) {
                                if (kind > 1)
                                    kind = UPGRADE_PROTON_TORPEDOES;
                            } else {
                                if (kind > 2)
                                    kind = UPGRADE_BOMBS;
                            }
                        }
                        RS_saveSetVersusSecondKind(&current_saved_game, level, kind, i);
                        if (kind == UPGRADE_MINES)
                            RS_saveSetVersusSecondLevel(&current_saved_game, level, 0, i);
                    }
                    break;
                }
                case CRAFT_RULE_SECOND_LEVEL: {
                    int upgrade = settings->second_levels[i];

                    // BUG: the buttons of both players count here, not only his own.
                    if (menu->pressed & PAD_BUTTON_LEFT)
                        upgrade--;
                    else
                        upgrade++;
                    if (settings->second_kinds[i] == UPGRADE_MINES)
                        upgrade = 0;
                    if (upgrade < 0)
                        upgrade = 0;
                    else if (upgrade > 3)
                        upgrade = 3;
                    RS_saveSetVersusSecondLevel(&current_saved_game, level, upgrade, i);
                    break;
                }
                case CRAFT_RULE_HEALTH: {
                    int percent = settings->health[i];

                    if (menu->player_pressed[i] & PAD_BUTTON_LEFT) {
                        percent -= 25;
                        if (percent < 25)
                            percent = 25;
                    } else {
                        percent += 25;
                        if (percent > 100)
                            percent = 100;
                    }
                    RS_saveSetVersusHealth(&current_saved_game, level, percent, i);
                    break;
                }
                case CRAFT_RULE_TARGETING:
                    if (i == 0) {
                        if (menu->player_pressed[i] & PAD_BUTTON_LEFT) {
                            if (settings->flags & VERSUS_FLAG_ADVANCED_TARGETING_1)
                                RS_saveClearVersusFlag(&current_saved_game, level, VERSUS_FLAG_ADVANCED_TARGETING_1);
                            else if (settings->flags & VERSUS_FLAG_TARGETING_1)
                                RS_saveClearVersusFlag(&current_saved_game, level, VERSUS_FLAG_TARGETING_1);
                        } else {
                            if (!(settings->flags & VERSUS_FLAG_TARGETING_1))
                                RS_saveSetVersusFlag(&current_saved_game, level, VERSUS_FLAG_TARGETING_1);
                            else if (!(settings->flags & VERSUS_FLAG_ADVANCED_TARGETING_1))
                                RS_saveSetVersusFlag(&current_saved_game, level, VERSUS_FLAG_ADVANCED_TARGETING_1);
                        }
                    } else {
                        if (menu->player_pressed[i] & PAD_BUTTON_LEFT) {
                            if (settings->flags & VERSUS_FLAG_ADVANCED_TARGETING_2)
                                RS_saveClearVersusFlag(&current_saved_game, level, VERSUS_FLAG_ADVANCED_TARGETING_2);
                            else if (settings->flags & VERSUS_FLAG_TARGETING_2)
                                RS_saveClearVersusFlag(&current_saved_game, level, VERSUS_FLAG_TARGETING_2);
                        } else {
                            if (!(settings->flags & VERSUS_FLAG_TARGETING_2))
                                RS_saveSetVersusFlag(&current_saved_game, level, VERSUS_FLAG_TARGETING_2);
                            else if (!(settings->flags & VERSUS_FLAG_ADVANCED_TARGETING_2))
                                RS_saveSetVersusFlag(&current_saved_game, level, VERSUS_FLAG_ADVANCED_TARGETING_2);
                        }
                    }
                    break;
                }
            }
        }
    }

    for (i = 0; i < versus.player_count; i++) {
        int j;

        // The two arrows next to the craft blink while he can change it.
        if (menu->page_state[i] == CRAFTS_CHOOSES) {
            for (j = 0; j <= 1; j++) {
                float opacity = menu->icons.RS_getOpacity(i * 2 + j);

                opacity += frame_seconds * 250.0f;
                if (opacity > 255.0f)
                    opacity -= 255.0f;
                menu->icons.RS_setOpacity(i * 2 + j, opacity);
            }
        } else {
            for (j = 0; j <= 1; j++)
                menu->icons.RS_setOpacity(i * 2 + j, 60.0f);
        }

        int type = (menu->strips + i)->RS_getCraft();

        if (type != settings->player_types[i]) {
            RS_saveSetVersusPlayerType(&current_saved_game, level, type, i, 1);
            has_changed = 1;
        }

        float x;
        float y;

        RS_padGetAxis(i, &x, PAD_C_STICK_X);
        RS_padGetAxis(i, &y, PAD_C_STICK_Y);
        x *= 250.0f;
        y *= 250.0f;
        x *= frame_seconds;
        y *= frame_seconds;
        menu->versus_crafts[i]->y_turn_speed += x;
        if (menu->versus_crafts[i]->y_turn_speed > 200.0f)
            menu->versus_crafts[i]->y_turn_speed = 200.0f;
        else if (menu->versus_crafts[i]->y_turn_speed < -200.0f)
            menu->versus_crafts[i]->y_turn_speed = -200.0f;
        menu->versus_crafts[i]->x_turn_speed += y;
        if (menu->versus_crafts[i]->x_turn_speed > 200.0f)
            menu->versus_crafts[i]->x_turn_speed = 200.0f;
        else if (menu->versus_crafts[i]->x_turn_speed < -200.0f)
            menu->versus_crafts[i]->x_turn_speed = -200.0f;
        menu->versus_crafts[i]->size = 1.0f;
    }
    if (has_changed)
        RS_showVersusCrafts();
    if (old_line != -1)
        RS_textImageSetColor(&core->texts[old_line], 0, 255, 255, 255, 255);
}

// Main menu: the page starts that shows the scores after a level for several players. Who has no lives left has lost, whatever his points are.
void FrontendCoreImpl::OrthoStateManager::RS_startVersusScores()
{
    RS_musicSetFrontendState(FRONTEND_MUSIC_MISSION_COMPLETE);

    int winner;

    if (RS_livesGet(&player_lives, 0) == 0 || RS_livesGet(&player_lives, 1) == 0) {
        if (RS_livesGet(&player_lives, 0) == 0 && RS_livesGet(&player_lives, 1) == 0) {
            winner = 0;
        } else {
            winner = RS_livesGet(&player_lives, 0) == 0 ? 2 : 1;
        }
    } else {
        if (versus.points[0] > versus.points[1])
            winner = 1;
        else
            winner = versus.points[0] < versus.points[1] ? 2 : 0;
    }

    TextImage *image = &core->texts[menu->text_count++];
    u16 text[256];

    if (winner != 0)
        RS_textFormat(text, RS_textFind("FrntEnd_versus_statScreen_playerWins")->text, winner);
    else
        RS_textFormat(text, RS_textFind("FrntEnd_versus_statScreen_draw")->text);
    RS_textImageSetText(image, text);
    RS_textImageSetPosition(image, 0.5f, 0.4f);
    RS_textImageSetAlignment(image, TEXT_IMAGE_CENTER);
    RS_textImageSetColor(image, 0, 235, 215, 125, 255);

    float width = 1.0f / (versus.player_count + 1);
    float x = width;

    int i;

    for (i = 0; i < versus.player_count; i++) {
        image = &core->texts[menu->text_count++];
        RS_textFormat(text, RS_textFind("FrntEnd_versus_statScreen_player")->text, i + 1);
        RS_textImageSetText(image, text);
        RS_textImageSetPosition(image, x, 0.6f);
        RS_textImageSetSize(image, 0.6f);
        RS_textImageSetAlignment(image, TEXT_IMAGE_CENTER);
        if (current_saved_game.RS_hasVersusName(i)) {
            char name_text[256];
            const char *name = current_saved_game.RS_getVersusName(i);

            image = &core->texts[menu->text_count++];
            sprintf(name_text, "%c%c%c", name[0], name[1], name[2]);
            RS_textToWide(text, name_text);
            RS_textImageSetText(image, text);
            RS_textImageSetPosition(image, x, 0.65f);
            RS_textImageSetSize(image, 0.5f);
            RS_textImageSetAlignment(image, TEXT_IMAGE_CENTER);
        }

        float y = 0.7f;
        char points[256];

        image = &core->texts[menu->text_count++];
        RS_textFormat(text, RS_textFind("FrntEnd_versus_statScreen_score")->text, i);
        RS_textImageSetText(image, text);
        RS_textImageSetPosition(image, x - 0.1f, y);
        RS_textImageSetSize(image, 0.5f);
        RS_textImageSetAlignment(image, TEXT_IMAGE_LEFT);
        image = &core->texts[menu->text_count++];
        sprintf(points, "%d", versus.points[i]);
        RS_textImageSetNarrowText(image, points);
        RS_textImageSetPosition(image, x + 0.1f, y);
        RS_textImageSetSize(image, 0.5f);
        RS_textImageSetAlignment(image, TEXT_IMAGE_RIGHT);
        y += 0.05f; // UNUSED: only the page after a race has another line
        x += width;
    }
    for (i = 0; i < menu->text_count; i++) {
        image = &core->texts[i];
        RS_textImageSetVisible(image, 1);
    }

    RS_setModels(MODEL_NONE, BACKGROUND_MODEL_ANY, CRAFT_MODEL_NONE, 0);
    RS_frontendMedalShow(menu->medals[MEDAL_MODEL_NONE]);
    menu->has_medals = 1;
    menu->arcs.RS_start();
    RS_setBackgroundMovie(BACKGROUND_MOVIE_ANY);
    menu->has_medals = 1;
    RS_countVersusResult(winner);
}

// These five are for the name that a player uses against others. kind: RECORD_...; a record is only kept if it is better than the last one.
inline void SavedGame::RS_countWin(int player, int kind)
{
    versus_profiles[versus_profile[player]].wins[kind]++;
    is_changed = 1;
}

inline void SavedGame::RS_countDraw(int player, int kind)
{
    versus_profiles[versus_profile[player]].draws[kind]++;
    is_changed = 1;
}

inline void SavedGame::RS_countLoss(int player, int kind)
{
    versus_profiles[versus_profile[player]].losses[kind]++;
    is_changed = 1;
}

inline void SavedGame::RS_setMostPoints(int player, int kind, float points)
{
    if (points > versus_profiles[versus_profile[player]].records[kind]) {
        versus_profiles[versus_profile[player]].records[kind] = points;
        is_changed = 1;
    }
}

inline void SavedGame::RS_setBestTime(int player, int kind, float time)
{
    if (time < versus_profiles[versus_profile[player]].records[kind] || versus_profiles[versus_profile[player]].records[kind] == 0.0f) {
        versus_profiles[versus_profile[player]].records[kind] = time;
        is_changed = 1;
    }
}

// Main menu: counts how a level for several players ended, for the names that the players use, and saves it.
void FrontendCoreImpl::OrthoStateManager::RS_countVersusResult(int winner)
{
    int kind = versus.kind;

    // BUG: the two levels with walkers are of the kind VERSUS_SPECIAL as well, so they count as the race on Tatooine.
    if (versus.kind > VERSUS_TAG) {
        switch (menu->level) {
        case LEVEL_NUMBER_VS_RAC_S_ENDOR_SURFACE:
            kind = RECORD_ENDOR_RACE;
            break;
        case LEVEL_NUMBER_VS_RAC_F_DEATH_STAR_TRENCH:
            kind = RECORD_DEATH_STAR_RACE;
            break;
        default:
            kind = RECORD_TATOOINE_RACE;
            break;
        }
    }

    for (int i = 0; i < 2; i++) {
        if (current_saved_game.RS_hasVersusName(i)) {
            if (winner == i + 1)
                current_saved_game.RS_countWin(i, kind);
            else if (winner == 0)
                current_saved_game.RS_countDraw(i, kind);
            else
                current_saved_game.RS_countLoss(i, kind);
            if (versus.kind <= VERSUS_TAG)
                current_saved_game.RS_setMostPoints(i, versus.kind, RS_getPoints(i));
            else
                current_saved_game.RS_setBestTime(i, kind, versus.times[i]);
        }
    }
    if (current_saved_game.is_changed && can_save)
        RS_saveWrite(&current_saved_game);
}

// Main menu: the page starts that shows the places and times after a race of several players.
void FrontendCoreImpl::OrthoStateManager::RS_startVersusRaceResult()
{
    RS_musicSetFrontendState(FRONTEND_MUSIC_MISSION_COMPLETE);

    int is_race = 1;
    int winner;

    // One of them had no lives left: 255 the first one, 254 the second one. So nobody has a time.
    if (versus.result == VERSUS_FIRST_OUT) {
        winner = 2;
        is_race = 0;
    } else if (versus.result == VERSUS_SECOND_OUT) {
        winner = 1;
        is_race = 0;
    } else {
        if (versus.points[0] > versus.points[1])
            winner = 1;
        else
            winner = versus.points[0] < versus.points[1] ? 2 : 0;
    }

    TextImage *image = &core->texts[menu->text_count++];
    u16 text[256];
    char name_text[256];
    char time_text[256];

    if (winner != 0)
        RS_textFormat(text, RS_textFind("FrntEnd_versus_statScreen_playerWins")->text, winner);
    else
        RS_textFormat(text, RS_textFind("FrntEnd_versus_statScreen_draw")->text);
    RS_textImageSetText(image, text);
    RS_textImageSetPosition(image, 0.5f, 0.4f);
    RS_textImageSetAlignment(image, TEXT_IMAGE_CENTER);
    RS_textImageSetColor(image, 0, 235, 215, 125, 255);

    float width = 1.0f / (versus.player_count + 1);
    float x = width;

    int i;

    for (i = 0; i < versus.player_count; i++) {
        image = &core->texts[menu->text_count++];
        RS_textFormat(text, RS_textFind("FrntEnd_versus_statScreen_player")->text, i + 1);
        RS_textImageSetText(image, text);
        RS_textImageSetPosition(image, x, 0.6f);
        RS_textImageSetSize(image, 0.6f);
        RS_textImageSetAlignment(image, TEXT_IMAGE_CENTER);
        if (current_saved_game.RS_hasVersusName(i)) {
            const char *name = current_saved_game.RS_getVersusName(i);

            image = &core->texts[menu->text_count++];
            sprintf(name_text, "%c%c%c", name[0], name[1], name[2]);
            RS_textToWide(text, name_text);
            RS_textImageSetText(image, text);
            RS_textImageSetPosition(image, x, 0.65f);
            RS_textImageSetSize(image, 0.5f);
            RS_textImageSetAlignment(image, TEXT_IMAGE_CENTER);
        }

        float y = 0.7f;

        image = &core->texts[menu->text_count++];
        RS_textShowInImage(RS_textFind("FrntEnd_versus_statScreen_position"), 0.0f, 0.0f, image, 0, 1);
        RS_textImageSetPosition(image, x - 0.1f, y);
        RS_textImageSetSize(image, 0.5f);
        image = &core->texts[menu->text_count++];
        if (winner == i + 1 || winner == 0)
            RS_textShowInImage(RS_textFind("FrntEnd_versus_statScreen_1st"), 0.0f, 0.0f, image, 0, 1);
        else
            RS_textShowInImage(RS_textFind("FrntEnd_versus_statScreen_2nd"), 0.0f, 0.0f, image, 0, 1);
        RS_textImageSetPosition(image, x + 0.1f, y);
        RS_textImageSetSize(image, 0.5f);
        RS_textImageSetAlignment(image, TEXT_IMAGE_RIGHT);
        y += 0.05f;
        if (is_race) {
            image = &core->texts[menu->text_count++];
            RS_textShowInImage(RS_textFind("FrntEnd_versus_statScreen_time"), 0.0f, 0.0f, image, 0, 1);
            RS_textImageSetPosition(image, x - 0.1f, y);
            RS_textImageSetSize(image, 0.5f);
            if (versus.times[i] != 0.0f)
                sprintf(time_text, "%d:%02d.%03d", (unsigned int)versus.times[i] / 60, (unsigned int)versus.times[i] % 60,
                            (int)((versus.times[i] - (int)versus.times[i]) * 1000.0f));
            else
                sprintf(time_text, "-:--.---");
            image = &core->texts[menu->text_count++];
            RS_textImageSetNarrowText(image, time_text);
            RS_textImageSetPosition(image, x + 0.1f, y);
            RS_textImageSetSize(image, 0.5f);
            RS_textImageSetAlignment(image, TEXT_IMAGE_RIGHT);
        }
        x += width;
    }
    for (i = 0; i < menu->text_count; i++) {
        image = &core->texts[i];
        RS_textImageSetVisible(image, 1);
    }

    RS_setModels(MODEL_NONE, BACKGROUND_MODEL_ANY, CRAFT_MODEL_NONE, 0);
    RS_frontendMedalShow(menu->medals[MEDAL_MODEL_NONE]);
    menu->arcs.RS_start();
    RS_setBackgroundMovie(BACKGROUND_MOVIE_ANY);
    menu->has_medals = 1;
    RS_countVersusResult(winner);
}

// Main menu: the page with the options starts.
void FrontendCoreImpl::OrthoStateManager::RS_startOptions()
{
    TextImage *image;

    RS_musicSetFrontendState(FRONTEND_MUSIC_TITLE);
    menu->models_leave_first = 1;
    menu->text_parts[menu->text_count] = 0;
    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_opts_main_rogueLeaders"), 0.0f, 0.0f, image, 1, 0);

    menu->text_parts[menu->text_count] = 1;
    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_opts_main_passcodes"), 0.0f, 0.0f, image, 1, 0);

    menu->text_parts[menu->text_count] = 2;
    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_opts_main_gameSettings"), 0.0f, 0.0f, image, 1, 0);

    menu->text_parts[menu->text_count] = 3;
    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_opts_main_videoSettings"), 0.0f, 0.0f, image, 1, 0);

    menu->text_parts[menu->text_count] = 4;
    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_opts_main_soundSettings"), 0.0f, 0.0f, image, 1, 0);

    menu->text_parts[menu->text_count] = 5;
    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_opts_main_languageSettings"), 0.0f, 0.0f, image, 1, 0);

    menu->text_parts[menu->text_count] = 6;
    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_opts_main_specialFeatures"), 0.0f, 0.0f, image, 1, 0);

    menu->text_parts[menu->text_count] = 7;
    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_opts_main_back"), 0.0f, 0.0f, image, 1, 0);
    menu->line_count = menu->text_count;

    menu->text_parts[menu->text_count] = 8;
    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_opts_main_options"), 0.0f, 0.0f, image, 1, 0);
    RS_textImageSetColor(image, 0, 235, 215, 125, 255);

    for (int i = 0; i < menu->text_count; i++) {
        image = &core->texts[i];
        RS_textImageSetVisible(image, 1);
        RS_textImageSetOpacity(image, 1.0f);
        menu->text_x[0][i] = 187.0f;
    }

    RS_setModels(FRONTEND_MODEL_OPTIONS, BACKGROUND_MODEL_ANY, CRAFT_MODEL_B_WING_LEFT, 0);
    menu->arcs.RS_start();
    menu->arcs.RS_setTexture(menu->set, 2, ARC_PICTURE_OPTIONS);
    menu->arcs.RS_setModel(menu->set, 2, menu->models[menu->next_model], 9);
    RS_setBackgroundMovie(BACKGROUND_MOVIE_ANY);
    menu->bars[0].RS_setEdges(-320.0f, 0.0f, 200.0f, 168.0f);
}

// Main menu: the page with the best players starts.
void FrontendCoreImpl::OrthoStateManager::RS_startLeaders()
{
    TextImage *image;
    int i;

    RS_musicSetFrontendState(FRONTEND_MUSIC_TITLE);
    menu->text_parts[menu->text_count] = 0;
    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_opts_leaders_back"), 0.0f, 55.0f / 480.0f, image, 1, 0);
    menu->line_count = menu->text_count;

    menu->text_parts[menu->text_count] = 1;
    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_opts_leaders_rogueLeaders"), 0.0f, 0.0f, image, 1, 0);
    RS_textImageSetColor(image, 0, 235, 215, 125, 255);

    // This one gets its text from FrontendLeaders::RS_show, probably the places of the five, one below the other. After it come LEADER_TEXT_COUNT texts for each
    // of them.
    image = &core->texts[menu->text_count++];
    RS_textImageSetAlignment(image, TEXT_IMAGE_RIGHT);
    RS_textImageSetSpacing(image, 0.0f, 25.0f / 480.0f);
    RS_textImageSetSize(image, 0.7f);

    for (i = 0; i < 5; i++) {
        image = &core->texts[menu->text_count++];
        RS_textImageSetAlignment(image, TEXT_IMAGE_CENTER);
        RS_textImageSetSize(image, 0.7f);

        image = &core->texts[menu->text_count++];

        // The pictures of the medals (FIRST_LETTER_PICTURE), with less space between them in Japan. The last one is that of the ace mode.
        int is_japan = RS_gamehubGetRegion() == REGION_JAPAN;
        const char *few_medals[2] = {"\x04\x10      \x11      \x12", "\x04\x10   \x11   \x12"};
        const char *all_medals[2] = {"\x04\x10      \x11      \x12      \x18", "\x04\x10   \x11   \x12   \x18"};

        if (RS_profileCountAceMedals(&current_saved_game, current_saved_game.profile))
            RS_textImageSetNarrowText(image, all_medals[is_japan]);
        else
            RS_textImageSetNarrowText(image, few_medals[is_japan]);
        RS_textImageSetAlignment(image, TEXT_IMAGE_LEFT);
        RS_textImageSetSize(image, 0.8f);
        image = &core->texts[menu->text_count++];
        RS_textImageSetAlignment(image, TEXT_IMAGE_LEFT);
        RS_textImageSetSize(image, 0.5f);
        RS_textImageSetColor(image, 0, 255, 255, 255, 255);
        RS_textImageSetSpacing(image, 0.0f, -12.0f / 480.0f);
        image = &core->texts[menu->text_count++];
        RS_textImageSetAlignment(image, TEXT_IMAGE_CENTER);
        RS_textImageSetSize(image, 0.5f);
        image = &core->texts[menu->text_count++];
        RS_textImageSetAlignment(image, TEXT_IMAGE_CENTER);
        RS_textImageSetSize(image, 0.5f);
        image = &core->texts[menu->text_count++];
        RS_textImageSetAlignment(image, TEXT_IMAGE_CENTER);
        RS_textImageSetSize(image, 0.5f);
        image = &core->texts[menu->text_count++];
        RS_textImageSetAlignment(image, TEXT_IMAGE_CENTER);
        RS_textImageSetSize(image, 0.5f);
    }

    for (i = 0; i < menu->text_count; i++) {
        image = &core->texts[i];
        RS_textImageSetVisible(image, 1);
        RS_textImageSetOpacity(image, 1.0f);
    }

    menu->leaders.RS_start(core->texts, high_score_place);
    RS_setModels(FRONTEND_MODEL_LEADERS, BACKGROUND_MODEL_ANY, CRAFT_MODEL_NONE, 0);
    menu->arcs.RS_start();
    menu->arcs.RS_setTexture(menu->set, 2, ARC_PICTURE_LEADERS);

    int model = menu->next_model == MODEL_KEEP ? menu->model_numbers[menu->set] : menu->next_model;

    menu->arcs.RS_setModel(menu->set, 2, menu->models[model], 2);
    RS_setBackgroundMovie(BACKGROUND_MOVIE_ANY);
    menu->bars[0].RS_setEdges(-320.0f, 0.0f, 200.0f, 285.0f);
}

// Main menu: the page with the best players, each frame. A and B leave it; up and down make the list go on at once.
void FrontendCoreImpl::OrthoStateManager::RS_updateLeaders()
{
    if (menu->pressed & (PAD_BUTTON_A | PAD_BUTTON_B)) {
        if (menu->pressed & PAD_BUTTON_B)
            RS_eventPlay("frontend_back");
        else
            RS_eventPlay("frontend_select");
        RS_startStreak(0);
        if (menu->returns_to_main) {
            menu->returns_to_main = 0;
            RS_setPage(PAGE_MAIN, 0);
        } else {
            RS_setPage(PAGE_OPTIONS, 0);
        }
        menu->leaders.state = LEADERS_NONE;
    } else if (menu->pressed & (PAD_BUTTON_DOWN | PAD_BUTTON_UP | PAD_STICK_DOWN | PAD_STICK_UP)) {
        RS_eventPlay("frontend_step");
        if (menu->leaders.state == LEADERS_FIRST_STAY || menu->leaders.state == LEADERS_SECOND_STAY)
            menu->leaders.time = 5.0f; // so long it stays
    }
}

// Main menu: the page where passcodes are typed starts.
void FrontendCoreImpl::OrthoStateManager::RS_startPasscodes()
{
    TextImage *image;
    int i;

    RS_musicSetFrontendState(FRONTEND_MUSIC_TITLE);
    menu->page_state[PASSCODES_LENGTH] = 0;
    menu->page_state[PASSCODES_LAST] = NO_PASSCODE;
    menu->names[0][0] = TEXT_FIRST_COLOR; // the letters of the code come after it
    for (i = 1; i <= PASSCODE_LENGTH; i++)
        menu->names[0][i] = '-';
    menu->names[0][i] = 0;
    image = &core->texts[menu->text_count++];
    RS_textImageSetNarrowText(image, menu->names[0]);
    RS_textImageSetPosition(image, 0.7f, 0.35f);
    RS_textImageSetAlignment(image, TEXT_IMAGE_CENTER);
    RS_textImageSetSize(image, 0.68f);
    RS_textImageSetSpacing(image, 10.0f / 640.0f, 0.0f);
    menu->text_parts[menu->text_count] = 0;
    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_opts_passcodes_enterCode"), 0.0f, 0.0f, image, 0, 1);

    menu->text_parts[menu->text_count] = 1;
    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_opts_passcodes_back"), 0.0f, 0.0f, image, 0, 1);
    menu->line_count = menu->text_count;

    menu->text_parts[menu->text_count] = 2;
    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_opts_passcodes_passcodes"), 0.0f, 0.0f, image, 0, 1);
    RS_textImageSetColor(image, 0, 235, 215, 125, 255);

    for (i = 0; i < menu->text_count; i++) {
        image = &core->texts[i];
        RS_textImageSetVisible(image, 1);
        RS_textImageSetOpacity(image, 1.0f);
        if (i != 0)
            menu->text_x[0][i] = 575.0f;
    }

    RS_setModels(FRONTEND_MODEL_PASSCODES, BACKGROUND_MODEL_ANY, CRAFT_MODEL_X_WING_LEFT, 0);
    menu->overlays[0].RS_start(0, 2);
    menu->arcs.RS_start();
    menu->arcs.RS_setTexture(menu->set, 2, ARC_PICTURE_PASSCODES_1);
    menu->arcs.RS_setTexture(menu->set, 3, ARC_PICTURE_PASSCODES_2);
    menu->arcs.RS_setModel(menu->set, 2, menu->models[menu->next_model], 3);
    menu->arcs.RS_setModel(menu->set, 3, menu->models[menu->next_model], 4);
    RS_setBackgroundMovie(BACKGROUND_MOVIE_ANY);
    menu->bars[0].RS_setEdges(320.0f, 100.0f, -100.0f, 32.0f);
    RS_frontendHelmetShow(menu->helmet);
}

// Main menu: the page with the passcodes, each frame. On the first line A adds the letter that the wheel shows, and B takes the last one away. On the second
// one the code is compared; the game holds only the digests of the codes. Most features need two codes, one after the other: the number of the first one is
// kept in page_state, and the one with the next number unlocks the feature.
void FrontendCoreImpl::OrthoStateManager::RS_updatePasscodes()
{
    if (menu->selection == 0)
        menu->overlays[0].RS_setReady(1);
    else
        menu->overlays[0].RS_setReady(0);

    if (menu->pressed & PAD_BUTTON_B && menu->selection == 0) {
            RS_eventPlay("frontend_back");
            if (menu->page_state[PASSCODES_LENGTH] != 0) {
                menu->page_state[PASSCODES_LENGTH]--;
                menu->names[0][menu->page_state[PASSCODES_LENGTH] + 1] = '-';
                RS_textImageSetNarrowText(&core->texts[0], menu->names[0]);
            } else {
                menu->overlays[0].RS_stop();
                RS_startStreak(1);
                RS_frontendHelmetHide(menu->helmet);
                RS_setPage(PAGE_OPTIONS, 1);
            }
    } else if (menu->pressed & PAD_BUTTON_B || (menu->pressed & PAD_BUTTON_A && menu->selection == 2)) {
            menu->overlays[0].RS_stop();
            RS_startStreak(1);
            RS_frontendHelmetHide(menu->helmet);
            RS_setPage(PAGE_OPTIONS, 1);
            RS_eventPlay("frontend_back");
    } else if (menu->pressed & PAD_BUTTON_A) {
        RS_eventPlay("frontend_select");
        if (menu->selection == 0) {
            if (menu->page_state[PASSCODES_LENGTH] < PASSCODE_LENGTH) {
                menu->names[0][menu->page_state[PASSCODES_LENGTH] + 1] = menu->overlays[0].RS_getLetter();
                menu->page_state[PASSCODES_LENGTH]++;
                RS_textImageSetNarrowText(&core->texts[0], menu->names[0]);
            }
        } else if (menu->selection == 1) {
            char code[PASSCODE_LENGTH + 1];
            int length;

            for (length = 0; length < PASSCODE_LENGTH && menu->names[0][length + 1] != '-'; length++)
                code[length] = menu->names[0][length + 1];
            for (; length <= PASSCODE_LENGTH; length++)
                code[length] = 0;

            const unsigned char *digest = RS_hashPassword(code, RS_gsysStrlen(code));
            int i;

            for (i = 0; i < PASSCODE_COUNT; i++) {
                if (RS_memCompare(digest, passcode_digests[i], SHA1_DIGEST_SIZE) == 0)
                    break;
            }
            if (i == PASSCODE_COUNT) {
                RS_eventPlay("frontend_no");
                for (i = 1; i <= PASSCODE_LENGTH; i++)
                    menu->names[0][i] = '-';
                RS_textImageSetNarrowText(&core->texts[0], menu->names[0]);
                menu->page_state[PASSCODES_LENGTH] = 0;
                menu->page_state[PASSCODES_LAST] = NO_PASSCODE;
                return;
            }

            int is_first = 0; // whether another code has to follow: then the letters are empty again

            RS_eventPlay("frontend_yes");
            switch (i) {
            case 1:
                if (menu->page_state[PASSCODES_LAST] == 0) {
                    RS_saveSetFlag(&current_saved_game, PROFILE_ARCADE_1, 1);
                    menu->page_state[PASSCODES_LAST] = NO_PASSCODE;
                } else {
                    is_first = 1;
                }
                break;
            case 3:
                if (menu->page_state[PASSCODES_LAST] == 2) {
                    RS_saveSetFlag(&current_saved_game, PROFILE_ARCADE_2, 1);
                    menu->page_state[PASSCODES_LAST] = NO_PASSCODE;
                } else {
                    is_first = 1;
                }
                break;
            case 5:
                if (menu->page_state[PASSCODES_LAST] == 4) {
                    RS_saveSetFlag(&current_saved_game, PROFILE_ARCADE_3, 1);
                    menu->page_state[PASSCODES_LAST] = NO_PASSCODE;
                } else {
                    is_first = 1;
                }
                break;
            case 6:
                RS_saveSetFlag(&current_saved_game, PROFILE_MAKING_OF, 1);
                break;
            case 7:
                RS_saveSetFlag(&current_saved_game, PROFILE_COMMENTARY, 1);
                break;
            case 9:
                if (menu->page_state[PASSCODES_LAST] == 8) {
                    RS_saveSetFlag(&current_saved_game, PROFILE_COMMENTARY_TRAINING_2, 1);
                    menu->page_state[PASSCODES_LAST] = NO_PASSCODE;
                } else {
                    is_first = 1;
                }
                break;
            case 11:
                if (menu->page_state[PASSCODES_LAST] == 10) {
                    RS_saveSetFlag(&current_saved_game, PROFILE_ACE_MODE, 1);
                    menu->page_state[PASSCODES_LAST] = NO_PASSCODE;
                } else {
                    is_first = 1;
                }
                break;
            case 12:
                RS_saveSetFlag(&current_saved_game, PROFILE_MUSIC_MENU, 1);
                break;
            case 13:
                RS_saveSetFlag(&current_saved_game, PROFILE_ART_GALLERY, 1);
                break;
            case 14:
                RS_saveSetFlag(&current_saved_game, PROFILE_CREDITS, 1);
                break;
            case 15:
                RS_saveSetFlag(&current_saved_game, PROFILE_BLACK_AND_WHITE, 1);
                break;
            case 17:
                if (menu->page_state[PASSCODES_LAST] == 16) {
                    RS_saveSetFlag(&current_saved_game, PROFILE_KEEPS_LIVES, 1);
                    menu->page_state[PASSCODES_LAST] = NO_PASSCODE;
                } else {
                    is_first = 1;
                }
                break;
            case 19:
                if (menu->page_state[PASSCODES_LAST] == 18) {
                    RS_saveSetFlag(&current_saved_game, PROFILE_SOLO_MISSIONS, 1);
                    menu->page_state[PASSCODES_LAST] = NO_PASSCODE;
                } else {
                    is_first = 1;
                }
                break;
            case 21:
                if (menu->page_state[PASSCODES_LAST] == 20) {
                    RS_saveSetFlag(&current_saved_game, PROFILE_SOLO_ALL, 1);
                    menu->page_state[PASSCODES_LAST] = NO_PASSCODE;
                } else {
                    is_first = 1;
                }
                break;
            case 22:
                menu->page_state[PASSCODES_LAST] = 22;
                is_first = 1;
                break;
            case 23:
                if (menu->page_state[PASSCODES_LAST] == 22) {
                    RS_saveSetFlag(&current_saved_game, PROFILE_VERSUS_SPECIAL, 1);
                    menu->page_state[PASSCODES_LAST] = NO_PASSCODE;
                } else {
                    is_first = 1;
                }
                break;
            case 24:
                menu->page_state[PASSCODES_LAST] = 24;
                is_first = 1;
                break;
            case 25:
                if (menu->page_state[PASSCODES_LAST] == 24) {
                    RS_saveSetFlag(&current_saved_game, PROFILE_CRAFT_NSF, 1);
                    menu->page_state[PASSCODES_LAST] = NO_PASSCODE;
                } else {
                    is_first = 1;
                }
                break;
            case 27:
                if (menu->page_state[PASSCODES_LAST] == 26) {
                    RS_saveSetFlag(&current_saved_game, PROFILE_CRAFT_SLAVE, 1);
                    menu->page_state[PASSCODES_LAST] = NO_PASSCODE;
                } else {
                    is_first = 1;
                }
                break;
            case 29:
                if (menu->page_state[PASSCODES_LAST] == 28) {
                    RS_saveSetFlag(&current_saved_game, PROFILE_CRAFT_FALCON, 1);
                    menu->page_state[PASSCODES_LAST] = NO_PASSCODE;
                } else {
                    is_first = 1;
                }
                break;
            case 31:
                if (menu->page_state[PASSCODES_LAST] == 30) {
                    RS_saveSetFlag(&current_saved_game, PROFILE_CRAFT_JSF, 1);
                    menu->page_state[PASSCODES_LAST] = NO_PASSCODE;
                } else {
                    is_first = 1;
                }
                break;
            case 33:
                if (menu->page_state[PASSCODES_LAST] == 32) {
                    RS_saveSetFlag(&current_saved_game, PROFILE_CRAFT_TIE_HUNTER, 1);
                    menu->page_state[PASSCODES_LAST] = NO_PASSCODE;
                } else {
                    is_first = 1;
                }
                break;
            case 35:
                if (menu->page_state[PASSCODES_LAST] == 34) {
                    RS_saveSetFlag(&current_saved_game, PROFILE_CRAFT_TIE_BOMBER, 1);
                    menu->page_state[PASSCODES_LAST] = NO_PASSCODE;
                } else {
                    is_first = 1;
                }
                break;
            case 37:
                if (menu->page_state[PASSCODES_LAST] == 36) {
                    RS_saveSetFlag(&current_saved_game, PROFILE_CRAFT_TIE_VADER, 1);
                    menu->page_state[PASSCODES_LAST] = NO_PASSCODE;
                } else {
                    is_first = 1;
                }
                break;
            case 39:
                if (menu->page_state[PASSCODES_LAST] == 38) {
                    RS_saveSetFlag(&current_saved_game, PROFILE_CRAFT_TIE_FIGHTER, 1);
                    menu->page_state[PASSCODES_LAST] = NO_PASSCODE;
                } else {
                    is_first = 1;
                }
                break;
            case 41:
                if (menu->page_state[PASSCODES_LAST] == 40) {
                    RS_saveSetFlag(&current_saved_game, PROFILE_CRAFT_RUDI, 1);
                    menu->page_state[PASSCODES_LAST] = NO_PASSCODE;
                } else {
                    is_first = 1;
                }
                break;
            case 42:
                menu->page_state[PASSCODES_LAST] = 42;
                is_first = 1;
                break;
            case 43:
                if (menu->page_state[PASSCODES_LAST] == 42) {
                    RS_saveSetFlag(&current_saved_game, PROFILE_COOP_MISSIONS, 1);
                    menu->page_state[PASSCODES_LAST] = NO_PASSCODE;
                } else {
                    is_first = 1;
                }
                break;
            case 44:
                menu->page_state[PASSCODES_LAST] = 44;
                is_first = 1;
                break;
            case 45:
                if (menu->page_state[PASSCODES_LAST] == 44) {
                    RS_saveSetFlag(&current_saved_game, PROFILE_LEVEL_FALCON_GUNNER, 1);
                    menu->page_state[PASSCODES_LAST] = NO_PASSCODE;
                } else {
                    is_first = 1;
                }
                break;
            case 47:
                if (menu->page_state[PASSCODES_LAST] == 46) {
                    RS_saveSetFlag(&current_saved_game, PROFILE_LEVEL_ASTEROIDS, 1);
                    menu->page_state[PASSCODES_LAST] = NO_PASSCODE;
                } else {
                    is_first = 1;
                }
                break;
            case 49:
                if (menu->page_state[PASSCODES_LAST] == 48) {
                    RS_saveSetFlag(&current_saved_game, PROFILE_LEVEL_COOP_ENDURANCE, 1);
                    menu->page_state[PASSCODES_LAST] = NO_PASSCODE;
                } else {
                    is_first = 1;
                }
                break;
            case 0:
            case 2:
            case 4:
            case 8:
            case 10:
            case 16:
            case 18:
            case 20:
            case 26:
            case 28:
            case 30:
            case 32:
            case 34:
            case 36:
            case 38:
            case 40:
            case 46:
            case 48:
            case 50:
                menu->page_state[PASSCODES_LAST] = i;
                is_first = 1;
                break;
            case 51:
                if (menu->page_state[PASSCODES_LAST] == 50) {
                    RS_saveSetFlag(&current_saved_game, 21, 1); // nothing asks for this one
                    menu->page_state[PASSCODES_LAST] = NO_PASSCODE;
                } else {
                    is_first = 1;
                }
                break;
            }
            if (is_first) {
                for (i = 1; i <= PASSCODE_LENGTH; i++)
                    menu->names[0][i] = '-';
                RS_textImageSetNarrowText(&core->texts[0], menu->names[0]);
                menu->page_state[PASSCODES_LENGTH] = 0;
            }
        }
    }
}

// Main menu: the page with the settings of the game starts. Each of the first six lines has a second text, with "off", at the same place; its movement and
// light are those of the line.
void FrontendCoreImpl::OrthoStateManager::RS_startGameSettings()
{
    TextImage *image;

    RS_musicSetFrontendState(FRONTEND_MUSIC_TITLE);
    menu->text_parts[menu->text_count] = 0;
    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_opts_gameSettings_cockpitOn"), 0.0f, 0.0f, image, 1, 0);

    menu->text_parts[menu->text_count] = 1;
    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_opts_gameSettings_enemyCamOn"), 0.0f, 0.0f, image, 1, 0);

    menu->text_parts[menu->text_count] = 2;
    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_opts_gameSettings_rollOn"), 0.0f, 0.0f, image, 1, 0);

    menu->text_parts[menu->text_count] = 3;
    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_opts_gameSettings_levelOn"), 0.0f, 0.0f, image, 1, 0);

    menu->text_parts[menu->text_count] = 4;
    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_opts_gameSettings_crosshairOn"), 0.0f, 0.0f, image, 1, 0);

    menu->text_parts[menu->text_count] = 5;
    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_opts_gameSettings_rumbleOn"), 0.0f, 0.0f, image, 1, 0);

    menu->text_parts[menu->text_count] = 6;
    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_opts_gameSettings_restoreDefault"), 0.0f, 0.0f, image, 1, 0);

    menu->text_parts[menu->text_count] = 7;
    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_opts_gameSettings_back"), 0.0f, 0.0f, image, 1, 0);
    menu->line_count = menu->text_count;

    menu->text_parts[menu->text_count] = 8;
    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_opts_gameSettings_gameSettings"), 0.0f, 0.0f, image, 1, 0);
    RS_textImageSetColor(image, 0, 235, 215, 125, 255);

    menu->text_leaders[menu->text_count] = 0;
    menu->text_parts[menu->text_count] = 0;
    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_opts_gameSettings_cockpitOff"), 0.0f, 0.0f, image, 1, 0);

    menu->text_leaders[menu->text_count] = 1;
    menu->text_parts[menu->text_count] = 1;
    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_opts_gameSettings_enemyCamOff"), 0.0f, 0.0f, image, 1, 0);

    menu->text_leaders[menu->text_count] = 2;
    menu->text_parts[menu->text_count] = 2;
    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_opts_gameSettings_rollOff"), 0.0f, 0.0f, image, 1, 0);

    menu->text_leaders[menu->text_count] = 3;
    menu->text_parts[menu->text_count] = 3;
    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_opts_gameSettings_levelOff"), 0.0f, 0.0f, image, 1, 0);

    menu->text_leaders[menu->text_count] = 4;
    menu->text_parts[menu->text_count] = 4;
    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_opts_gameSettings_crosshairOff"), 0.0f, 0.0f, image, 1, 0);

    menu->text_leaders[menu->text_count] = 5;
    menu->text_parts[menu->text_count] = 5;
    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_opts_gameSettings_rumbleOff"), 0.0f, 0.0f, image, 1, 0);

    for (int i = 0; i < menu->text_count; i++) {
        image = &core->texts[i];
        RS_textImageSetVisible(image, 1);
        RS_textImageSetOpacity(image, 1.0f);
        menu->text_x[0][i] = 538.0f;
    }
    RS_showGameSettings();

    RS_setModels(FRONTEND_MODEL_GAME_SETTINGS, BACKGROUND_MODEL_ANY, CRAFT_MODEL_B_WING_RIGHT, 0);
    menu->arcs.RS_start();
    menu->arcs.RS_setTexture(menu->set, 2, ARC_PICTURE_GAME_SETTINGS);

    int model = menu->next_model == MODEL_KEEP ? menu->model_numbers[menu->set] : menu->next_model;

    menu->arcs.RS_setModel(menu->set, 2, menu->models[model], 9);
    RS_setBackgroundMovie(BACKGROUND_MOVIE_ANY);
    menu->bars[0].RS_setEdges(320.0f, 100.0f, -100.0f, 68.0f);
}

// Main menu: shows which of the settings of the game are on: either the line itself or its second text, 9 to 14, is visible.
void FrontendCoreImpl::OrthoStateManager::RS_showGameSettings()
{
    if (current_saved_game.settings & GAME_SETTING_COCKPIT) {
        RS_textImageSetVisible(&core->texts[0], 1);
        RS_textImageSetVisible(&core->texts[9], 0);
    } else {
        RS_textImageSetVisible(&core->texts[0], 0);
        RS_textImageSetVisible(&core->texts[9], 1);
    }
    if (current_saved_game.settings & GAME_SETTING_ENEMY_CAMERA) {
        RS_textImageSetVisible(&core->texts[1], 1);
        RS_textImageSetVisible(&core->texts[10], 0);
    } else {
        RS_textImageSetVisible(&core->texts[1], 0);
        RS_textImageSetVisible(&core->texts[10], 1);
    }
    if (current_saved_game.settings & GAME_SETTING_AUTO_ROLL) {
        RS_textImageSetVisible(&core->texts[2], 1);
        RS_textImageSetVisible(&core->texts[11], 0);
    } else {
        RS_textImageSetVisible(&core->texts[2], 0);
        RS_textImageSetVisible(&core->texts[11], 1);
    }
    if (current_saved_game.settings & GAME_SETTING_AUTO_LEVEL) {
        RS_textImageSetVisible(&core->texts[3], 1);
        RS_textImageSetVisible(&core->texts[12], 0);
    } else {
        RS_textImageSetVisible(&core->texts[3], 0);
        RS_textImageSetVisible(&core->texts[12], 1);
    }
    if (current_saved_game.settings & GAME_SETTING_CROSSHAIR) {
        RS_textImageSetVisible(&core->texts[4], 1);
        RS_textImageSetVisible(&core->texts[13], 0);
    } else {
        RS_textImageSetVisible(&core->texts[4], 0);
        RS_textImageSetVisible(&core->texts[13], 1);
    }
    if (current_saved_game.settings & GAME_SETTING_RUMBLE) {
        RS_textImageSetVisible(&core->texts[5], 1);
        RS_textImageSetVisible(&core->texts[14], 0);
    } else {
        RS_textImageSetVisible(&core->texts[5], 0);
        RS_textImageSetVisible(&core->texts[14], 1);
    }
}

// Main menu: the game settings, each frame. The first six lines turn a setting on or off.
void FrontendCoreImpl::OrthoStateManager::RS_updateGameSettings()
{
    if (menu->pressed & PAD_BUTTON_B || (menu->pressed & PAD_BUTTON_A && menu->selection == 7)) {
        RS_eventPlay("frontend_back");
        RS_startStreak(7);
        RS_setPage(PAGE_OPTIONS, 2);
    } else if (menu->selection == 6) {
        if (menu->pressed & PAD_BUTTON_A) {
            menu->texts_fade_first = 1;
            RS_setPage(PAGE_RESET_GAME_SETTINGS, 6);
        }
    } else if (menu->selection <= 5 && menu->pressed & (PAD_BUTTON_LEFT | PAD_BUTTON_RIGHT | PAD_BUTTON_A)) {
        RS_eventPlay("frontend_select");
        switch (menu->selection) {
        case 0:
            RS_saveSetGameSetting(&current_saved_game, current_saved_game.RS_isSettingOff(GAME_SETTING_COCKPIT), GAME_SETTING_COCKPIT);
            break;
        case 1:
            RS_saveSetGameSetting(&current_saved_game, current_saved_game.RS_isSettingOff(GAME_SETTING_ENEMY_CAMERA), GAME_SETTING_ENEMY_CAMERA);
            break;
        case 2:
            RS_saveSetGameSetting(&current_saved_game, current_saved_game.RS_isSettingOff(GAME_SETTING_AUTO_ROLL), GAME_SETTING_AUTO_ROLL);
            break;
        case 3:
            RS_saveSetGameSetting(&current_saved_game, current_saved_game.RS_isSettingOff(GAME_SETTING_AUTO_LEVEL), GAME_SETTING_AUTO_LEVEL);
            break;
        case 4:
            RS_saveSetGameSetting(&current_saved_game, current_saved_game.RS_isSettingOff(GAME_SETTING_CROSSHAIR), GAME_SETTING_CROSSHAIR);
            break;
        case 5:
            RS_saveSetGameSetting(&current_saved_game, current_saved_game.RS_isSettingOff(GAME_SETTING_RUMBLE), GAME_SETTING_RUMBLE);
            break;
        }
        RS_showGameSettings();
    }
}

// Main menu: the page that asks whether the game settings should get their first values again.
void FrontendCoreImpl::OrthoStateManager::RS_startResetGameSettings()
{
    RS_startResetSettings("FrntEnd_opts_gameSettings_gameSettings");
    RS_textImageSetPosition(&core->texts[0], 300.0f / 640.0f, 260.0f / 480.0f);
    RS_textImageSetPosition(&core->texts[1], 460.0f / 640.0f, 260.0f / 480.0f);
    RS_textImageSetPosition(&core->texts[2], 410.0f / 640.0f, 210.0f / 480.0f);
    RS_textShowInImage(RS_textFind("FrntEnd_opts_gameSettings_restoreDefault"), 0.0f, 0.0f, &core->texts[3], 1, 0);
    RS_textShowInImage(RS_textFind("FrntEnd_opts_gameSettings_gameSettings"), 0.0f, 0.0f, &core->texts[4], 1, 0);
    RS_textImageSetColor(&core->texts[4], 0, 235, 215, 125, 255);
}

// Main menu: a page asks whether some settings should get their first values again: its texts. The callers place them elsewhere and
// replace the last two.
void FrontendCoreImpl::OrthoStateManager::RS_startResetSettings(const char *title)
{
    TextImage *image;

    menu->texts_fade_first = 1;

    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_opts_confirm_yes"), 0.3125f, 250.0f / 480.0f, image, 0, 1);
    RS_textImageSetAlignment(image, TEXT_IMAGE_RIGHT);

    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_opts_confirm_no"), 0.6875f, 250.0f / 480.0f, image, 0, 1);
    RS_textImageSetAlignment(image, TEXT_IMAGE_LEFT);

    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_opts_confirm_areYouSure"), 0.5f, 180.0f / 480.0f, image, 0, 1);
    RS_textImageSetAlignment(image, TEXT_IMAGE_CENTER);

    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_opts_confirm_restoreDefaultSettings"), 0.5f, 370.0f / 480.0f, image, 0, 1);
    RS_textImageSetAlignment(image, TEXT_IMAGE_CENTER);

    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind(title), 0.5f, 70.0f / 480.0f, image, 0, 1);
    RS_textImageSetColor(image, 0, 235, 215, 125, 255);
    RS_textImageSetAlignment(image, TEXT_IMAGE_CENTER);

    for (int i = 0; i < menu->text_count; i++)
        RS_textImageSetVisible(&core->texts[i], 1);
    menu->selection = 1;
    menu->line_count = 2;
    menu->is_sideways = 1;
}

// Main menu: the page with the settings for the picture starts. The first line is progressive mode, or 60 Hz on a European console. If the console can do
// neither, it is locked, and the only other line is the one that goes back.
void FrontendCoreImpl::OrthoStateManager::RS_startVideoSettings()
{
    TextImage *image;

    menu->text_parts[menu->text_count] = 0;
    image = &core->texts[menu->text_count++];
    if (RS_saveIsVideoOptionOn(&current_saved_game))
        RS_textShowInImage(RS_textFind("FrntEnd_opts_videoSettings_progressive"), 0.0f, 0.0f, image, 1, 0);
    else
        RS_textShowInImage(RS_textFind("FrntEnd_opts_videoSettings_interlace"), 0.0f, 0.0f, image, 1, 0);

    if (RS_videoIsEuropean() || VIGetDTVStatus()) {
        menu->text_parts[menu->text_count] = 1;
        image = &core->texts[menu->text_count++];
        RS_textShowInImage(RS_textFind("FrntEnd_opts_videoSettings_restoreDefault"), 0.0f, 0.0f, image, 1, 0);

        menu->text_parts[menu->text_count] = 2;
    } else {
        menu->is_locked[0] = 1;
        menu->selection = 1;
        menu->text_parts[menu->text_count] = 7;
    }
    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_opts_videoSettings_back"), 0.0f, 0.0f, image, 1, 0);
    menu->line_count = menu->text_count;

    menu->text_parts[menu->text_count] = 3;
    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_opts_videoSettings_videoSettings"), 0.0f, 0.0f, image, 1, 0);
    RS_textImageSetColor(image, 0, 235, 215, 125, 255);

    for (int i = 0; i < menu->text_count; i++) {
        image = &core->texts[i];
        RS_textImageSetVisible(image, 1);
        RS_textImageSetOpacity(image, 1.0f);
        menu->text_x[0][i] = 85.0f;
    }

    RS_setModels(FRONTEND_MODEL_VIDEO_SETTINGS, BACKGROUND_MODEL_ANY, CRAFT_MODEL_X_WING_RIGHT, 0);
    menu->arcs.RS_start();
    menu->arcs.RS_setTexture(menu->set, 2, ARC_PICTURE_VIDEO_SETTINGS_1);
    menu->arcs.RS_setTexture(menu->set, 3, ARC_PICTURE_VIDEO_SETTINGS_2);

    int model = menu->next_model == MODEL_KEEP ? menu->model_numbers[menu->set] : menu->next_model;

    menu->arcs.RS_setModel(menu->set, 2, menu->models[model], 5);
    menu->arcs.RS_setModel(menu->set, 3, menu->models[model], 6);
    RS_setBackgroundMovie(BACKGROUND_MOVIE_ANY);
    menu->bars[0].RS_setEdges(-320.0f, 0.0f, 200.0f, 65.0f);
}

// Main menu: the settings for the picture, each frame. Its three lines, counted from the end: progressive mode, the first values again, back. With only two
// lines the first one can't be chosen.
void FrontendCoreImpl::OrthoStateManager::RS_updateVideoSettings()
{
    if (menu->pressed & PAD_BUTTON_B || (menu->pressed & PAD_BUTTON_A && menu->selection == menu->last_lines[0] - 1)) {
        RS_eventPlay("frontend_back");
        RS_startStreak(1);
        RS_setPage(PAGE_OPTIONS, 3);
    } else if (menu->selection == menu->last_lines[0] - 3) {
        if (menu->pressed & (PAD_BUTTON_LEFT | PAD_BUTTON_RIGHT | PAD_BUTTON_A)) {
            RS_eventPlay("frontend_select");
            if (!RS_saveIsVideoOptionOn(&current_saved_game)) {
                menu->texts_fade_first = 1;
                RS_saveSetVideoOption(&current_saved_game, 1);
                RS_setPage(PAGE_PROGRESSIVE, 0);
            } else {
                RS_saveSetVideoOption(&current_saved_game, 0); // BUG? The line keeps its text, although progressive mode is off now.
            }
        }
    } else if (menu->selection == menu->last_lines[0] - 2) {
        if (menu->pressed & PAD_BUTTON_A) {
            RS_eventPlay("frontend_select");
            menu->texts_fade_first = 1;
            RS_setPage(PAGE_RESET_VIDEO_SETTINGS, 0);
        }
    }
}

// Main menu: the page that asks, for five seconds, whether the new picture can be seen.
void FrontendCoreImpl::OrthoStateManager::RS_startProgressive()
{
    TextImage *image;
    float answer_y = 30.0f; // these two: of the two answers and the question, in pixels
    float question_y = 73.0f;

    menu->text_parts[menu->text_count] = 3;
    menu->text_x[0][menu->text_count] = 84.0f;
    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_opts_videoSettings_confirm_yes"), 38.0f / 640.0f, answer_y / 480.0f, image, 0, 0);
    RS_textImageSetAlignment(image, TEXT_IMAGE_RIGHT);
    RS_textImageSetSize(image, 0.65f);

    menu->text_parts[menu->text_count] = 3;
    menu->text_x[0][menu->text_count] = 36.0f;
    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_opts_videoSettings_confirm_no"), 140.0f / 640.0f, answer_y / 480.0f, image, 0, 0);
    RS_textImageSetAlignment(image, TEXT_IMAGE_LEFT);
    RS_textImageSetSize(image, 0.65f);
    menu->line_count = menu->text_count;

    menu->text_parts[menu->text_count] = 3;
    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_opts_videoSettings_videoSettings"), 0.0f, 0.0f, image, 1, 0);
    RS_textImageSetColor(image, 0, 235, 215, 125, 255);

    menu->text_parts[menu->text_count] = 3;
    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_opts_videoSettings_confirm_confirmProgressive"), 0.0f, question_y / 480.0f, image, 1, 0);
    RS_textImageSetSize(image, 0.65f);

    for (int i = 0; i < menu->text_count; i++)
        RS_textImageSetVisible(&core->texts[i], 1);
    menu->selection = 1;
    menu->is_sideways = 1;
    menu->page_time = 5.0f;
}

// Main menu: whether the new picture can be seen, each frame. Without an answer the old one comes back.
void FrontendCoreImpl::OrthoStateManager::RS_updateProgressive()
{
    float highlight_x; // the light of the bar stands at the answer

    if (menu->selection == 0)
        highlight_x = 65.0f;
    else
        highlight_x = 212.0f;
    menu->bars[0].RS_setEdges(-320.0f, 0.0f, 200.0f, highlight_x);
    if (menu->pressed & PAD_BUTTON_B || (menu->pressed & PAD_BUTTON_A && menu->selection == 1) || menu->page_time <= 0.0f) {
        menu->texts_fade_first = 1;
        RS_setPage(PAGE_INTERLACE, 0);
    } else if (menu->pressed & PAD_BUTTON_A) {
        RS_saveSetVideoOption(&current_saved_game, 1);
        menu->texts_fade_first = 1;
        RS_setPage(PAGE_VIDEO_SETTINGS, 0);
    } else {
        menu->page_time -= frame_seconds;
    }
}

// Main menu: the page that asks whether the settings for the picture should get their first values again.
void FrontendCoreImpl::OrthoStateManager::RS_startResetVideoSettings()
{
    RS_startResetSettings("FrntEnd_opts_videoSettings_videoSettings");

    float answer_y = 73.0f; // these two: of the two answers and the question, in pixels
    float question_y = 37.0f;

    menu->text_parts[0] = 3;
    RS_textImageSetPosition(&core->texts[0], 38.0f / 640.0f, answer_y / 480.0f);
    menu->text_x[0][0] = 84.0f;
    menu->text_parts[1] = 3;
    RS_textImageSetPosition(&core->texts[1], 140.0f / 640.0f, answer_y / 480.0f);
    menu->text_x[0][1] = 36.0f;
    menu->text_parts[2] = 3;
    RS_textImageSetPosition(&core->texts[2], 81.0f / 640.0f, question_y / 480.0f);
    RS_textShowInImage(RS_textFind("FrntEnd_opts_videoSettings_restoreDefault"), 0.0f, 40.0f / 480.0f, &core->texts[3], 1, 0);
    menu->text_parts[3] = 1;
    RS_textShowInImage(RS_textFind("FrntEnd_opts_videoSettings_videoSettings"), 0.0f, 0.0f, &core->texts[4], 1, 0);
    menu->text_parts[4] = 3;
    RS_textImageSetColor(&core->texts[4], 0, 235, 215, 125, 255);
}

// Main menu: the page with the settings for sound starts. The texts "mono", 3, and "stereo", 7, share the fourth line.
void FrontendCoreImpl::OrthoStateManager::RS_startSoundSettings()
{
    TextImage *image;

    menu->text_parts[menu->text_count] = 0;
    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_opts_soundSettings_musicVolume"), 0.0f, 0.0f, image, 0, 1);

    menu->text_parts[menu->text_count] = 1;
    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_opts_soundSettings_fxVolume"), 0.0f, 0.0f, image, 0, 1);

    menu->text_parts[menu->text_count] = 2;
    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_opts_soundSettings_speechVolume"), 0.0f, 0.0f, image, 0, 1);

    menu->text_parts[menu->text_count] = 3;
    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_opts_soundSettings_mono"), 0.0f, 0.0f, image, 0, 1);

    menu->text_parts[menu->text_count] = 4;
    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_opts_soundSettings_restoreDefault"), 0.0f, 0.0f, image, 0, 1);

    menu->text_parts[menu->text_count] = 5;
    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_opts_soundSettings_back"), 0.0f, 0.0f, image, 0, 1);
    menu->line_count = menu->text_count;

    menu->text_parts[menu->text_count] = 6;
    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_opts_soundSettings_soundSettings"), 0.0f, 0.0f, image, 0, 1);
    RS_textImageSetColor(image, 0, 235, 215, 125, 255);

    menu->text_parts[menu->text_count] = 3;
    menu->text_leaders[menu->text_count] = 3;
    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_opts_soundSettings_stereo"), 0.0f, 0.0f, image, 0, 1);
    RS_textImageSetColor(image, 0, 255, 255, 255, 255);

    for (int i = 0; i < menu->text_count; i++) {
        image = &core->texts[i];
        RS_textImageSetVisible(image, 1);
        RS_textImageSetOpacity(image, 1.0f);
        menu->text_x[0][i] = 130.0f;
    }

    RS_setModels(FRONTEND_MODEL_SOUND_SETTINGS, BACKGROUND_MODEL_ANY, CRAFT_MODEL_B_WING_LEFT, 0);
    menu->arcs.RS_start();
    menu->arcs.RS_setTexture(menu->set, 2, ARC_PICTURE_SOUND_SETTINGS);

    int model = menu->next_model == MODEL_KEEP ? menu->model_numbers[menu->set] : menu->next_model;

    menu->arcs.RS_setModel(menu->set, 2, menu->models[model], 7);
    RS_showSoundMode();
    RS_setBackgroundMovie(BACKGROUND_MOVIE_ANY);
    menu->bars[0].RS_setEdges(-320.0f, 0.0f, 200.0f, 110.0f);
}

// What page_state holds while a volume is changed: which one, VOLUME_..., and its new value, up to 127.
enum { SLIDER_VOLUME_KIND, SLIDER_VOLUME };

// Main menu: the settings for sound, each frame.
void FrontendCoreImpl::OrthoStateManager::RS_updateSoundSettings()
{
    if (menu->pressed & PAD_BUTTON_B || (menu->pressed & PAD_BUTTON_A && menu->selection == 5)) {
        RS_eventPlay("frontend_back");
        RS_startStreak(5);
        RS_setPage(PAGE_OPTIONS, 4);
    } else if (menu->selection == 3) {
        if (menu->pressed & (PAD_BUTTON_LEFT | PAD_BUTTON_RIGHT | PAD_BUTTON_A)) {
            RS_eventPlay("frontend_select");
            RS_saveSetStereo(&current_saved_game, current_saved_game.sound.is_stereo ^ 1);
            if (current_saved_game.sound.is_stereo) { // the same as RS_showSoundMode
                RS_textImageSetVisible(&core->texts[3], 0);
                RS_textImageSetVisible(&core->texts[7], 1);
            } else {
                RS_textImageSetVisible(&core->texts[3], 1);
                RS_textImageSetVisible(&core->texts[7], 0);
            }
        }
    } else if (menu->pressed & PAD_BUTTON_A) {
        RS_eventPlay("frontend_select");
        if (menu->selection <= VOLUME_SPEECH) { // the first three lines are in the order of VOLUME_...
            menu->page_state[SLIDER_VOLUME_KIND] = menu->selection;
            menu->page_state[SLIDER_VOLUME] = current_saved_game.sound.volumes[menu->page_state[SLIDER_VOLUME_KIND]];
            menu->texts_fade_first = 0;
            RS_setPage(PAGE_VOLUME, 0);
        } else if (menu->selection == 4) {
            menu->texts_fade_first = 1;
            RS_setPage(PAGE_RESET_SOUND_SETTINGS, 5);
        } else if (menu->selection == 5) {
            RS_startStreak(menu->selection);
            RS_setPage(PAGE_OPTIONS, 4);
        }
    }
}

// Main menu: a volume is changed: shows the settings for sound again, with a slider instead of the chosen line.
void FrontendCoreImpl::OrthoStateManager::RS_startVolume()
{
    TextImage *image;

    menu->text_parts[menu->text_count] = 0;
    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_opts_soundSettings_musicVolume"), 0.0f, 0.0f, image, 0, 1);

    menu->text_parts[menu->text_count] = 1;
    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_opts_soundSettings_fxVolume"), 0.0f, 0.0f, image, 0, 1);

    menu->text_parts[menu->text_count] = 2;
    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_opts_soundSettings_speechVolume"), 0.0f, 0.0f, image, 0, 1);

    menu->text_parts[menu->text_count] = 3;
    image = &core->texts[menu->text_count++];
    if (current_saved_game.sound.is_stereo)
        RS_textShowInImage(RS_textFind("FrntEnd_opts_soundSettings_stereo"), 0.0f, 0.0f, image, 0, 1);
    else
        RS_textShowInImage(RS_textFind("FrntEnd_opts_soundSettings_mono"), 0.0f, 0.0f, image, 0, 1);

    menu->text_parts[menu->text_count] = 4;
    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_opts_soundSettings_restoreDefault"), 0.0f, 0.0f, image, 0, 1);

    menu->text_parts[menu->text_count] = 5;
    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_opts_soundSettings_back"), 0.0f, 0.0f, image, 0, 1);

    menu->text_parts[menu->text_count] = 6;
    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_opts_soundSettings_soundSettings"), 0.0f, 0.0f, image, 0, 1);
    RS_textImageSetColor(image, 0, 235, 215, 125, 255);

    for (int i = 0; i < menu->text_count; i++)
        RS_textImageSetVisible(&core->texts[i], 1);
    RS_textImageSetVisible(&core->texts[menu->page_state[SLIDER_VOLUME_KIND]], 0);
    menu->is_slider_on = 1;
    menu->slider_y = 106.0f - menu->page_state[SLIDER_VOLUME_KIND] * 27.0f - 15.0f + 23.0f; // the lines are 27 apart
    menu->is_slider_moving = 0;
}

// Main menu: the slider for a volume, each frame. The new volume is used at once, and a sound lets it be heard when the slider stops. A keeps it, B goes back
// to the old one.
void FrontendCoreImpl::OrthoStateManager::RS_updateVolume()
{
    unsigned char is_changed = 0;

    if (menu->pressed & (PAD_BUTTON_A | PAD_BUTTON_B)) {
        if (menu->pressed & PAD_BUTTON_A) {
            RS_saveSetVolume(&current_saved_game, menu->page_state[SLIDER_VOLUME_KIND], menu->page_state[SLIDER_VOLUME]);
            RS_eventPlay("frontend_select");
        } else {
            RS_saveApplyVolumes(&current_saved_game);
            RS_eventPlay("frontend_back");
        }
        RS_setPage(PAGE_SOUND_SETTINGS, menu->page_state[SLIDER_VOLUME_KIND]);
        menu->is_slider_on = 0;
    } else if (menu->held & PAD_BUTTON_LEFT) {
        menu->page_state[SLIDER_VOLUME] -= 2;
        if (menu->page_state[SLIDER_VOLUME] < 0)
            menu->page_state[SLIDER_VOLUME] = 0;
        is_changed = 1;
    } else if (menu->held & PAD_BUTTON_RIGHT) {
        menu->page_state[SLIDER_VOLUME] += 2;
        if (menu->page_state[SLIDER_VOLUME] > 127)
            menu->page_state[SLIDER_VOLUME] = 127;
        is_changed = 1;
    }

    menu->slider_level = menu->page_state[SLIDER_VOLUME] / 127.0f;
    if (is_changed) {
        float music = -1.0f;
        float effects = -1.0f;
        float speech = -1.0f;

        switch (menu->page_state[SLIDER_VOLUME_KIND]) {
        case VOLUME_MUSIC:
            music = menu->slider_level;
            break;
        case VOLUME_EFFECTS:
            effects = menu->slider_level;
            break;
        case VOLUME_SPEECH:
            speech = menu->slider_level;
            break;
        }
        RS_soundVolumesSetSettings(&sound_volumes, music, effects, speech);
    }
    if (!is_changed && menu->is_slider_moving) {
        switch (menu->page_state[SLIDER_VOLUME_KIND]) {
        case VOLUME_MUSIC:
            RS_audioTestMusicVolume(1);
            break;
        case VOLUME_EFFECTS:
            RS_audioTestEffectVolume(1);
            break;
        case VOLUME_SPEECH:
            RS_audioTestSpeechVolume(1);
            break;
        }
    }
    menu->is_slider_moving = is_changed;
}

// Main menu: the page that asks whether the settings for sound should get their first values again.
void FrontendCoreImpl::OrthoStateManager::RS_startResetSoundSettings()
{
    RS_startResetSettings("FrntEnd_opts_soundSettings_soundSettings");
    RS_textImageSetPosition(&core->texts[0], 190.0f / 640.0f, 260.0f / 480.0f);
    RS_textImageSetPosition(&core->texts[1], 350.0f / 640.0f, 260.0f / 480.0f);
    RS_textImageSetPosition(&core->texts[2], 235.0f / 640.0f, 210.0f / 480.0f);
    RS_textShowInImage(RS_textFind("FrntEnd_opts_soundSettings_restoreDefault"), 0.0f, 0.0f, &core->texts[3], 1, 0);
    RS_textImageSetPosition(&core->texts[3], 0.24f, 0.65f);
    RS_textImageSetAlignment(&core->texts[3], TEXT_IMAGE_LEFT);
    RS_textShowInImage(RS_textFind("FrntEnd_opts_soundSettings_soundSettings"), 0.0f, 0.0f, &core->texts[4], 1, 0);
    RS_textImageSetPosition(&core->texts[4], 0.25f, 0.2f);
    RS_textImageSetAlignment(&core->texts[4], TEXT_IMAGE_LEFT);
    RS_textImageSetColor(&core->texts[4], 0, 235, 215, 125, 255);
}

// What page_state holds on the page with the languages.
enum { LANGUAGES_BACK_LINE, LANGUAGES_ARE_CHANGED };

// Main menu: the page with the languages of the captions and the speech starts. In the version REGION_EUROPE the language of the speech can't be chosen, so the
// line for it is missing.
void FrontendCoreImpl::OrthoStateManager::RS_startLanguages()
{
    TextImage *image;
    int region = RS_gamehubGetRegion();

    menu->page_state[LANGUAGES_ARE_CHANGED] = 0;
    menu->text_parts[menu->text_count] = 1;
    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_opts_soundSettings_subtitleOff"), 0.0f, 0.0f, image, 1, 0);

    if (region != REGION_EUROPE) {
        menu->text_parts[menu->text_count] = 2;
        image = &core->texts[menu->text_count++];
        RS_textShowInImage(RS_textFind("FrntEnd_opts_languageSettings_voiceEnglish"), 0.0f, 0.0f, image, 1, 0);
    }

    menu->page_state[LANGUAGES_BACK_LINE] = menu->text_count;
    menu->text_parts[menu->text_count] = 3;
    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_opts_languageSettings_back"), 0.0f, 0.0f, image, 1, 0);
    menu->line_count = menu->text_count;

    menu->text_parts[menu->text_count] = 0;
    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_opts_languageSettings_languageSettings"), 0.0f, 0.0f, image, 1, 0);
    RS_textImageSetColor(image, 0, 235, 215, 125, 255);

    for (int i = 0; i < menu->text_count; i++) {
        image = &core->texts[i];
        RS_textImageSetVisible(image, 1);
        RS_textImageSetOpacity(image, 1.0f);
        menu->text_x[0][i] = 585.0f;
    }

    RS_showLanguages();
    RS_setModels(FRONTEND_MODEL_LANGUAGES, BACKGROUND_MODEL_ANY, CRAFT_MODEL_X_WING_LEFT, 0);
    menu->arcs.RS_start();
    RS_setBackgroundMovie(BACKGROUND_MOVIE_ANY);
    menu->arcs.RS_setTexture(menu->set, 2, ARC_PICTURE_LANGUAGES);
    menu->arcs.RS_setModel(menu->set, 2, menu->models[menu->next_model], 4);
    menu->bars[0].RS_setEdges(320.0f, 100.0f, -100.0f, 24.0f);
}

// Main menu: the languages of the captions and the speech, each frame. Left and right take the next one that this version of the game has.
void FrontendCoreImpl::OrthoStateManager::RS_updateLanguages()
{
    int is_changed = 0;
    int region = RS_gamehubGetRegion();

    if (menu->pressed & PAD_BUTTON_B || (menu->pressed & PAD_BUTTON_A && menu->selection == menu->page_state[LANGUAGES_BACK_LINE])) {
        if (menu->page_state[LANGUAGES_ARE_CHANGED]) {
            RS_saveApplyLanguages(&current_saved_game);
            RS_eventPlay("frontend_select");
        } else {
            RS_eventPlay("frontend_back");
        }
        RS_setPage(PAGE_OPTIONS, 5);
    } else if (menu->pressed & PAD_BUTTON_LEFT) {
        RS_eventPlay("frontend_move");
        switch (menu->selection) {
        case 0: {
            int captions = current_saved_game.settings & GAME_SETTING_CAPTIONS;

            if (region == REGION_JAPAN) {
                switch (captions) {
                case CAPTIONS_ENGLISH:
                    captions = CAPTIONS_JAPANESE;
                    break;
                case CAPTIONS_JAPANESE:
                    captions = CAPTIONS_OFF;
                    break;
                case CAPTIONS_OFF:
                default:
                    captions = CAPTIONS_ENGLISH;
                    break;
                }
            } else {
                captions -= CAPTIONS_ENGLISH; // the one before it
                if (captions < 0)
                    captions = CAPTIONS_SPANISH;
            }
            RS_saveSetCaptions(&current_saved_game, captions);
            is_changed = 1;
            break;
        }
        case 1:
            if (region != REGION_EUROPE) {
                int voice = current_saved_game.settings & GAME_SETTING_SPEECH;

                if (region == REGION_USA || region == REGION_FRANCE) {
                    voice = voice != SPEECH_ENGLISH ? SPEECH_ENGLISH : SPEECH_FRENCH;
                } else if (region == REGION_JAPAN) {
                    if (voice == SPEECH_ENGLISH)
                        voice = SPEECH_JAPANESE;
                    else
                        voice = SPEECH_ENGLISH;
                } else if (region == REGION_GERMANY) {
                    voice = voice != SPEECH_ENGLISH ? SPEECH_ENGLISH : SPEECH_GERMAN;
                }
                RS_saveSetSpeech(&current_saved_game, voice);
                is_changed = 1;
            }
            break;
        }
    } else if (menu->pressed & PAD_BUTTON_RIGHT) {
        RS_eventPlay("frontend_move");
        switch (menu->selection) {
        case 0: {
            int captions = current_saved_game.settings & GAME_SETTING_CAPTIONS;

            if (region == REGION_JAPAN) {
                switch (captions) {
                case CAPTIONS_ENGLISH:
                    captions = CAPTIONS_OFF;
                    break;
                case CAPTIONS_JAPANESE:
                    captions = CAPTIONS_ENGLISH;
                    break;
                case CAPTIONS_OFF:
                default:
                    captions = CAPTIONS_JAPANESE;
                    break;
                }
            } else {
                captions += CAPTIONS_ENGLISH; // the next one
                if (captions > CAPTIONS_SPANISH)
                    captions = CAPTIONS_OFF;
            }
            RS_saveSetCaptions(&current_saved_game, captions);
            is_changed = 1;
            break;
        }
        case 1:
            if (region != REGION_EUROPE) {
                int voice = current_saved_game.settings & GAME_SETTING_SPEECH;

                if (region == REGION_USA || region == REGION_FRANCE) {
                    voice = voice != SPEECH_ENGLISH ? SPEECH_ENGLISH : SPEECH_FRENCH;
                } else if (region == REGION_JAPAN) {
                    if (voice == SPEECH_ENGLISH)
                        voice = SPEECH_JAPANESE;
                    else
                        voice = SPEECH_ENGLISH;
                } else if (region == REGION_GERMANY) {
                    voice = voice != SPEECH_ENGLISH ? SPEECH_ENGLISH : SPEECH_GERMAN;
                }
                RS_saveSetSpeech(&current_saved_game, voice);
                is_changed = 1;
            }
            break;
        }
    }
    if (is_changed) {
        RS_showLanguages();
        menu->page_state[LANGUAGES_ARE_CHANGED] = 1;
    }
}

// Main menu: shows which languages are chosen for the captions and the speech.
void FrontendCoreImpl::OrthoStateManager::RS_showLanguages()
{
    char name[256];
    int region = RS_gamehubGetRegion();
    int number;
    TextImage *image;

    switch (current_saved_game.settings & GAME_SETTING_CAPTIONS) {
    case CAPTIONS_OFF:
        number = 0;
        break;
    case CAPTIONS_ENGLISH:
        number = 1;
        break;
    case CAPTIONS_FRENCH:
        number = 2;
        break;
    case CAPTIONS_GERMAN:
        number = 3;
        break;
    case CAPTIONS_ITALIAN:
        number = 4;
        break;
    case CAPTIONS_SPANISH:
        number = 5;
        break;
    case CAPTIONS_JAPANESE:
        number = 6;
        break;
    default:
        number = 0;
        break;
    }

    const char *captions[7] = {"Off", "English", "French", "German", "Italian", "Spanish", "Japanese"};

    sprintf(name, "FrntEnd_opts_soundSettings_subtitle%s", captions[number]);
    image = &core->texts[0];
    RS_textImageSetText(image, RS_textFind(name)->text);

    if (region != REGION_EUROPE) {
        switch (current_saved_game.settings & GAME_SETTING_SPEECH) {
        case SPEECH_ENGLISH:
            number = 0;
            break;
        case SPEECH_FRENCH:
            number = 1;
            break;
        case SPEECH_GERMAN:
            number = 2;
            break;
        case SPEECH_JAPANESE:
            number = 3;
            break;
        default:
            number = 0;
            break;
        }

        const char *voices[4] = {"English", "French", "German", "Japanese"};

        sprintf(name, "FrntEnd_opts_languageSettings_voice%s", voices[number]);
        image = &core->texts[1];
        RS_textImageSetText(image, RS_textFind(name)->text);
    }
}

// Main menu: the page with the special features starts. Some of them are locked at first.
void FrontendCoreImpl::OrthoStateManager::RS_startSpecialFeatures()
{
    TextImage *image;

    RS_musicSetFrontendState(FRONTEND_MUSIC_TITLE);
    menu->page_state[FEATURES_COMMENTARY_TEXT] = -1;
    menu->page_state[FEATURES_ACE_MODE_TEXT] = -1;

    float line_height = 0.056367f;
    float y = 0.0f;

    menu->text_parts[menu->text_count] = 1;
    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_opts_specialFeatures_audioTest"), 0.0f, y, image, 1, 0);
    y += line_height;
    if (RS_saveIsFlagOn(&current_saved_game, PROFILE_ARCADE_1) || RS_saveIsFlagOn(&current_saved_game, PROFILE_ARCADE_2)
        || RS_saveIsFlagOn(&current_saved_game, PROFILE_ARCADE_3)) {
        menu->text_parts[menu->text_count] = 1;
        image = &core->texts[menu->text_count++];
        RS_textShowInImage(RS_textFind("FrntEnd_opts_specialFeatures_arcade"), 0.0f, y, image, 1, 0);
        y += line_height;
        menu->page_state[FEATURES_HAS_ARCADE] = 1;
    } else {
        menu->page_state[FEATURES_HAS_ARCADE] = 0;
    }
    menu->text_parts[menu->text_count] = 1;
    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_opts_specialFeatures_teaserTrailer"), 0.0f, y, image, 1, 0);
    y += line_height;

    int extra_count = 0;

    if (RS_saveIsFlagOn(&current_saved_game, PROFILE_MAKING_OF)) {
        menu->text_parts[menu->text_count] = 1;
        image = &core->texts[menu->text_count++];
        RS_textShowInImage(RS_textFind("FrntEnd_opts_specialFeatures_makingOf"), 0.0f, y, image, 1, 0);
        y += line_height;
        extra_count++;
    }
    if (RS_saveIsFlagOn(&current_saved_game, PROFILE_COMMENTARY)) {
        menu->text_parts[menu->text_count] = 1;
        menu->page_state[FEATURES_COMMENTARY_TEXT] = menu->text_count;
        image = &core->texts[menu->text_count++];
        RS_textShowInImage(RS_textFind("FrntEnd_opts_specialFeatures_developerCommentaryOff"), 0.0f, y, image, 1, 0);
        y += line_height;
        extra_count++;
    }
    if (RS_saveIsFlagOn(&current_saved_game, PROFILE_MUSIC_MENU)) {
        menu->text_parts[menu->text_count] = 1;
        image = &core->texts[menu->text_count++];
        RS_textShowInImage(RS_textFind("FrntEnd_opts_specialFeatures_musicMenu"), 0.0f, y, image, 1, 0);
        y += line_height;
    }
    if (RS_saveIsFlagOn(&current_saved_game, PROFILE_ART_GALLERY)) {
        menu->text_parts[menu->text_count] = 1;
        image = &core->texts[menu->text_count++];
        RS_textShowInImage(RS_textFind("FrntEnd_opts_specialFeatures_artGallery"), 0.0f, y, image, 1, 0);
        y += line_height;
    }
    if (RS_saveIsFlagOn(&current_saved_game, PROFILE_CREDITS)) {
        menu->text_parts[menu->text_count] = 1;
        image = &core->texts[menu->text_count++];
        RS_textShowInImage(RS_textFind("FrntEnd_opts_specialFeatures_playCredits"), 0.0f, y, image, 1, 0);
        y += line_height;
    }
    if (RS_saveIsFlagOn(&current_saved_game, PROFILE_ACE_MODE)) {
        menu->page_state[FEATURES_ACE_MODE_TEXT] = menu->text_count;
        menu->text_parts[menu->text_count] = 1;
        image = &core->texts[menu->text_count++];
        RS_textShowInImage(RS_textFind("FrntEnd_opts_specialFeatures_aceModeOff"), 0.0f, y, image, 1, 0);
        y += line_height;
        extra_count++;
    }

    float back_y = y + line_height; // below those that are still locked, which are shown darker

    if (!menu->page_state[FEATURES_HAS_ARCADE])
        back_y += line_height;
    if (extra_count <= 2)
        back_y += line_height;
    menu->text_parts[menu->text_count] = 1;
    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_opts_specialFeatures_back"), 0.0f, back_y, image, 1, 0);
    menu->line_count = menu->text_count;

    menu->text_parts[menu->text_count] = 0;
    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_opts_specialFeatures_specialFeatures"), 0.0f, 0.0f, image, 1, 0);
    RS_textImageSetColor(image, 0, 235, 215, 125, 255);

    if (!menu->page_state[FEATURES_HAS_ARCADE]) {
        menu->text_parts[menu->text_count] = 1;
        image = &core->texts[menu->text_count++];
        RS_textShowInImage(RS_textFind("FrntEnd_opts_specialFeatures_arcade"), 0.0f, y, image, 1, 0);
        RS_textImageSetColor(image, 0, 101, 101, 101, 255);
        y += line_height;
    }
    if (!RS_saveIsFlagOn(&current_saved_game, PROFILE_MAKING_OF)) {
        menu->text_parts[menu->text_count] = 1;
        image = &core->texts[menu->text_count++];
        RS_textShowInImage(RS_textFind("FrntEnd_opts_specialFeatures_makingOf"), 0.0f, y, image, 1, 0);
        RS_textImageSetColor(image, 0, 101, 101, 101, 255);
    } else if (!RS_saveIsFlagOn(&current_saved_game, PROFILE_COMMENTARY)) {
        menu->text_parts[menu->text_count] = 1;
        image = &core->texts[menu->text_count++];
        RS_textShowInImage(RS_textFind("FrntEnd_opts_specialFeatures_developerCommentaryOff"), 0.0f, y, image, 1, 0);
        RS_textImageSetColor(image, 0, 101, 101, 101, 255);
    } else if (!RS_saveIsFlagOn(&current_saved_game, PROFILE_ACE_MODE)) {
        menu->text_parts[menu->text_count] = 1;
        image = &core->texts[menu->text_count++];
        RS_textShowInImage(RS_textFind("FrntEnd_opts_specialFeatures_aceModeOff"), 0.0f, y, image, 1, 0);
        RS_textImageSetColor(image, 0, 101, 101, 101, 255);
    }

    for (int i = 0; i < menu->text_count; i++) {
        image = &core->texts[i];
        RS_textImageSetVisible(image, 1);
        RS_textImageSetOpacity(image, 1.0f);
        menu->text_x[0][i] = 537.0f;
    }

    RS_setModels(FRONTEND_MODEL_SPECIAL_FEATURES, BACKGROUND_MODEL_ANY, CRAFT_MODEL_B_WING_RIGHT, 0);
    menu->arcs.RS_start();
    menu->arcs.RS_setTexture(menu->set, 2, ARC_PICTURE_SPECIAL_FEATURES);

    int model = menu->next_model == MODEL_KEEP ? menu->model_numbers[menu->set] : menu->next_model;

    menu->arcs.RS_setModel(menu->set, 2, menu->models[model], 3);
    RS_setBackgroundMovie(BACKGROUND_MOVIE_ANY);
    menu->bars[0].RS_setEdges(320.0f, 100.0f, -100.0f, 70.0f);
    RS_showSpecialFeatures();
}

// The special features in the order of their lines, also those that are locked.
enum {
    FEATURE_AUDIO_TEST,
    FEATURE_ARCADE,
    FEATURE_TRAILER,
    FEATURE_MAKING_OF,
    FEATURE_COMMENTARY,
    FEATURE_MUSIC_HALL,
    FEATURE_ART_GALLERY,
    FEATURE_CREDITS,
    FEATURE_ACE_MODE
};

// What it holds in the music hall and the art gallery: which of them it is, the song or picture that is chosen, and whether the arrows get darker now.
enum { GALLERY_PAGE_KIND, GALLERY_PAGE_CHOICE, GALLERY_PAGE_IS_FADING };
enum { GALLERY_KIND_MUSIC, GALLERY_KIND_ART };

// Main menu: the special features, each frame. Two of them are switches, all others lead somewhere else.
void FrontendCoreImpl::OrthoStateManager::RS_updateSpecialFeatures()
{
    if (menu->pressed & PAD_BUTTON_B || (menu->pressed & PAD_BUTTON_A && menu->selection == menu->last_lines[0] - 1)) {
        RS_eventPlay("frontend_back");
        RS_startStreak(0);
        RS_setPage(PAGE_OPTIONS, 6);
        return;
    }

    // Which feature the line is: those that are still locked have no line, but count as well.
    int feature = menu->selection;

    if (feature > FEATURE_AUDIO_TEST && !menu->page_state[FEATURES_HAS_ARCADE])
        feature++;
    if (feature > FEATURE_TRAILER && !RS_saveIsFlagOn(&current_saved_game, PROFILE_MAKING_OF))
        feature++;
    if (feature > FEATURE_MAKING_OF && !RS_saveIsFlagOn(&current_saved_game, PROFILE_COMMENTARY))
        feature++;
    if (feature > FEATURE_COMMENTARY && !RS_saveIsFlagOn(&current_saved_game, PROFILE_MUSIC_MENU))
        feature++;
    if (feature > FEATURE_MUSIC_HALL && !RS_saveIsFlagOn(&current_saved_game, PROFILE_ART_GALLERY))
        feature++;
    if (feature > FEATURE_ART_GALLERY && !RS_saveIsFlagOn(&current_saved_game, PROFILE_CREDITS))
        feature++;
    if (feature > FEATURE_CREDITS && !RS_saveIsFlagOn(&current_saved_game, PROFILE_ACE_MODE))
        feature++;

    if (menu->pressed & (PAD_BUTTON_A | PAD_BUTTON_RIGHT | PAD_BUTTON_LEFT)) {
        if (feature == FEATURE_COMMENTARY) {
            RS_eventPlay("frontend_select");
            RS_saveSetFlag(&current_saved_game, PROFILE_COMMENTARY_ON, RS_saveIsFlagOn(&current_saved_game, PROFILE_COMMENTARY_ON) ^ 1);
            RS_showSpecialFeatures();
        } else if (feature == FEATURE_ACE_MODE) {
            RS_eventPlay("frontend_select");
            RS_saveSetFlag(&current_saved_game, PROFILE_ACE_MODE_ON, RS_saveIsFlagOn(&current_saved_game, PROFILE_ACE_MODE_ON) ^ 1);
            RS_showSpecialFeatures();
        }
    }
    if (menu->pressed & PAD_BUTTON_A) {
        if (feature == FEATURE_CREDITS) {
            RS_musicStopAll();
            RS_musicSetFrontendState(FRONTEND_MUSIC_NONE);
            RS_eventPlay("frontend_select");
            returns_to_features = 1;
            core->next_menu = MENU_CREDITS;
            RS_setPage(PAGE_MENU, 0);
        } else if (feature == FEATURE_ARCADE) {
            int hangar;

            RS_eventPlay("frontend_select");
            returns_to_features = 1;
            core->level = LEVEL_NUMBER_HANGAR_IMPERIAL;
            core->level_part = 0;
            RS_buildHangar(LEVEL_NUMBER_ARCADE, &hangar, 0);
            RS_levelSetNext(hangar, 0);
            RS_setPage(PAGE_LEVEL, 0);
        } else if (feature == FEATURE_AUDIO_TEST) {
            RS_musicStopAll();
            RS_musicSetFrontendState(FRONTEND_MUSIC_NONE);
            RS_eventPlay("frontend_select");
            returns_to_features = 1;
            RS_frontendSetIntroMovie(INTRO_SECOND);
            core->next_menu = MENU_INTRO;
            RS_setPage(PAGE_MENU, 0);
        } else if (feature == FEATURE_TRAILER || feature == FEATURE_MAKING_OF) {
            RS_eventPlay("frontend_select");
            if (feature == FEATURE_TRAILER)
                menu->page_state[MOVIE_PAGE_KIND] = MOVIE_KIND_TRAILER;
            else
                menu->page_state[MOVIE_PAGE_KIND] = MOVIE_KIND_MAKING_OF;
            menu->next_wipe = 0;
            menu->models_leave_first = 1;
            RS_setPage(PAGE_MOVIE, 0);
        } else if (feature == FEATURE_MUSIC_HALL || feature == FEATURE_ART_GALLERY) {
            if (feature == FEATURE_MUSIC_HALL)
                menu->page_state[GALLERY_PAGE_KIND] = GALLERY_KIND_MUSIC;
            else
                menu->page_state[GALLERY_PAGE_KIND] = GALLERY_KIND_ART;
            RS_eventPlay("frontend_select");
            menu->models_leave_first = 1;
            menu->next_wipe = 0;
            RS_setPage(PAGE_GALLERY, 0);
        }
    }
}

// Main menu: shows whether the developers' commentary and the ace mode are on, if they have a line.
void FrontendCoreImpl::OrthoStateManager::RS_showSpecialFeatures()
{
    if (menu->page_state[FEATURES_COMMENTARY_TEXT] != -1) {
        TextImage *image = &core->texts[menu->page_state[FEATURES_COMMENTARY_TEXT]];

        if (RS_saveIsFlagOn(&current_saved_game, PROFILE_COMMENTARY_ON))
            RS_textImageSetText(image, RS_textFind("FrntEnd_opts_specialFeatures_developerCommentaryOn")->text);
        else
            RS_textImageSetText(image, RS_textFind("FrntEnd_opts_specialFeatures_developerCommentaryOff")->text);
    }
    if (menu->page_state[FEATURES_ACE_MODE_TEXT] != -1) {
        TextImage *image = &core->texts[menu->page_state[FEATURES_ACE_MODE_TEXT]];

        if (RS_saveIsFlagOn(&current_saved_game, PROFILE_ACE_MODE_ON))
            RS_textImageSetText(image, RS_textFind("FrntEnd_opts_specialFeatures_aceModeOn")->text);
        else
            RS_textImageSetText(image, RS_textFind("FrntEnd_opts_specialFeatures_aceModeOff")->text);
    }
}

// Main menu: the page that shows a movie, each frame: the trailer, the one about how the game was made, or one of the scenes that come when nobody presses a
// button. It starts when the old page is gone; A or B stop it. When it is closed, the page that it was started from comes back.
void FrontendCoreImpl::OrthoStateManager::RS_updateMovie()
{
    if (!menu->transition.RS_isRunning()) {
        if (!menu->page_state[MOVIE_PAGE_IS_STARTED]) {
            menu->page_state[MOVIE_PAGE_IS_STARTED] = 1;
            if (menu->page_state[MOVIE_PAGE_KIND] != MOVIE_KIND_DEMO) {
                RS_musicStopAll();
                RS_musicSetFrontendState(FRONTEND_MUSIC_NONE);
            }
            if (menu->page_state[MOVIE_PAGE_KIND] == MOVIE_KIND_TRAILER) {
                RS_movieShadersStartMovie("/Rogue3/RSE3_2003Trailer.vid", MOVIE_WITHOUT_PICTURE_POOL);
            } else if (menu->page_state[MOVIE_PAGE_KIND] == MOVIE_KIND_MAKING_OF) {
                RS_movieShadersStartMovie("/Rogue3/MakingOfRS.vid", MOVIE_WITHOUT_PICTURE_POOL);
            } else {
                const char *names[DEMO_MOVIE_COUNT] = {
                    "/Rogue3/Hoth_Intro.vid", "/Rogue3/SbikeIntro.vid", "/Rogue3/BespinMid1Pt2.vid", "/Rogue3/EndorMedscene.vid",
                    "/Rogue3/Sarlac_Intro.vid", "/Rogue3/HothInt_mid1.vid", "/Rogue3/Dagobar_Intro.vid"
                };

                RS_movieShadersStartMovie(names[menu->demo_movie], MOVIE_WITHOUT_PICTURE_POOL);
                RS_audioSetOnlyMusic(1);
            }
            menu->is_movie_closing = 0;
        } else if (menu->is_movie_closing || current_movie_screen->is_paused) {
            if (RS_movieShadersShutdownComplete()) {
                if (menu->page_state[MOVIE_PAGE_KIND] <= MOVIE_KIND_MAKING_OF) {
                    RS_setPage(PAGE_SPECIAL_FEATURES, 0);
                    RS_musicSetFrontendState(FRONTEND_MUSIC_TITLE);
                    menu->is_movie_on = 0;
                } else {
                    RS_audioSetOnlyMusic(0);
                    RS_setPage(PAGE_MAIN, 0);
                    menu->is_movie_on = 0;
                    menu->demo_movie++;
                    if (menu->demo_movie == DEMO_MOVIE_COUNT)
                        menu->demo_movie = 0;
                }
            } else {
                RS_movieShadersStopMovie();
            }
        } else if (menu->pressed & (PAD_BUTTON_A | PAD_BUTTON_B) || current_movie_screen->is_over) {
            menu->is_movie_closing = 1;
            RS_movieShadersStopMovie();
            if (!current_movie_screen->is_over)
                menu->page_state[MOVIE_PAGE_WAS_STOPPED] = 1;
        } else {
            menu->is_movie_on = 1;
        }
    }
}

// Main menu: the music hall or the art gallery starts. The music hall begins with the first song and shows one of the pictures too, at random.
void FrontendCoreImpl::OrthoStateManager::RS_startGallery()
{
    RS_musicSetFrontendState(FRONTEND_MUSIC_NONE);
    audio_gallery.RS_init(0);

    TextImage *image;
    const char *titles[2] = {"FrntEnd_opts_musicHall_musicHall", "FrntEnd_opts_artGallery_artGallery"};

    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind(titles[menu->page_state[GALLERY_PAGE_KIND]]), 0.5f, 40.0f / 480.0f, image, 0, 0);
    RS_textImageSetColor(image, 0, 235, 215, 125, 255);
    RS_textImageSetSize(image, 0.72f);
    if (menu->page_state[GALLERY_PAGE_KIND] == GALLERY_KIND_MUSIC) {
        image = &core->texts[menu->text_count++];
        RS_textImageSetNarrowText(image, ".....");
        RS_textImageSetPosition(image, 0.5f, 400.0f / 480.0f);
        RS_textImageSetSize(image, 0.8f * 0.8f);
        RS_textImageSetAlignment(image, TEXT_IMAGE_CENTER);
        RS_textImageSetColor(image, 0, 235, 215, 125, 255);

        image = &core->texts[menu->text_count++];
        RS_textImageSetNarrowText(image, "<");
        RS_textImageSetPosition(image, 200.0f / 640.0f, 400.0f / 480.0f);
        RS_textImageSetSize(image, 0.8f * 0.8f);
        RS_textImageSetAlignment(image, TEXT_IMAGE_CENTER);
        RS_textImageSetColor(image, 0, 235, 215, 125, 255);

        image = &core->texts[menu->text_count++];
        RS_textImageSetNarrowText(image, ">");
        RS_textImageSetPosition(image, 440.0f / 640.0f, 400.0f / 480.0f);
        RS_textImageSetSize(image, 0.8f * 0.8f);
        RS_textImageSetAlignment(image, TEXT_IMAGE_CENTER);
        RS_textImageSetColor(image, 0, 235, 215, 125, 255);
    }

    for (int i = 0; i < menu->text_count; i++) {
        image = &core->texts[i];
        RS_textImageSetVisible(image, 1);
        RS_textImageSetOpacity(image, 1.0f);
    }

    RS_setModels(MODEL_NONE, BACKGROUND_MODEL_ANY, CRAFT_MODEL_NONE, 0);

    unsigned char picture;

    if (menu->page_state[GALLERY_PAGE_KIND] == GALLERY_KIND_MUSIC) {
        picture = RS_randIntRange(ICON_PICTURE_GALLERY, ICON_PICTURE_MASK - 1); // the mask comes behind the last one
        menu->page_state[GALLERY_PAGE_CHOICE] = 0;
        audio_gallery.RS_loadSong(0);
    } else {
        picture = ICON_PICTURE_GALLERY;
        menu->page_state[GALLERY_PAGE_CHOICE] = picture;
        RS_eventTurnOn("mus_art_gallery");
    }
    menu->icons.RS_setPicture(0, picture);
    menu->icons.RS_setPlace(0, 0.0f, 0.0f);
    menu->icons.RS_setHasMask(0);
    menu->page_state[GALLERY_PAGE_IS_FADING] = 0;
    menu->page_time = 1.0f;
    RS_showSong();
}

// Main menu: the music hall or the art gallery for each frame. Left and right choose another song or picture, A plays the song that is chosen.
void FrontendCoreImpl::OrthoStateManager::RS_updateGallery()
{
    if (RS_dataManGetProgress()->is_done && audio_gallery.RS_getState() == GALLERY_LOADED)
        audio_gallery.RS_musicZonePlay();

    // In the music hall the arrows next to the song, the texts 2 and 3, get brighter and darker.
    if (menu->page_state[GALLERY_PAGE_KIND] == GALLERY_KIND_MUSIC) {
        if (menu->page_state[GALLERY_PAGE_IS_FADING] == 0) {
            menu->page_time += frame_seconds * 1.5f;
            if (menu->page_time >= 1.0f) {
                menu->page_time = 1.0f;
                menu->page_state[GALLERY_PAGE_IS_FADING] = 1;
            }
        } else {
            menu->page_time -= frame_seconds * 1.5f;
            if (menu->page_time <= 0.0f) {
                menu->page_time = 0.0f;
                menu->page_state[GALLERY_PAGE_IS_FADING] = 0;
            }
        }
        menu->text_opacities[2] = menu->page_time;
        menu->text_opacities[3] = menu->page_time;
    }

    if (menu->pressed & PAD_BUTTON_B) {
        if (menu->page_state[GALLERY_PAGE_KIND] == GALLERY_KIND_MUSIC) {
            audio_gallery.RS_stop();
            audio_gallery.RS_unload();
            audio_gallery.fn_7F5CD300();
        } else {
            RS_eventTurnOff("mus_art_gallery");
        }
        RS_setPage(PAGE_SPECIAL_FEATURES, 0);
    } else if (menu->pressed & PAD_BUTTON_A) {
        if (menu->page_state[GALLERY_PAGE_KIND] == GALLERY_KIND_MUSIC) {
            audio_gallery.RS_stop();
            audio_gallery.RS_unload();
            audio_gallery.RS_loadSong(menu->page_state[GALLERY_PAGE_CHOICE]);
        }
    } else if (menu->pressed & (PAD_BUTTON_LEFT | PAD_BUTTON_RIGHT)) {
        if (menu->page_state[GALLERY_PAGE_KIND] == GALLERY_KIND_MUSIC) {
            if (menu->pressed & PAD_BUTTON_LEFT) {
                if (menu->page_state[GALLERY_PAGE_CHOICE] != 0)
                    menu->page_state[GALLERY_PAGE_CHOICE]--;
                else
                    menu->page_state[GALLERY_PAGE_CHOICE] = audio_gallery.RS_getSongCount() - 1;
            } else {
                if (menu->page_state[GALLERY_PAGE_CHOICE] != audio_gallery.RS_getSongCount() - 1)
                    menu->page_state[GALLERY_PAGE_CHOICE]++;
                else
                    menu->page_state[GALLERY_PAGE_CHOICE] = 0;
            }
            RS_placeSongTitle();
        } else if (!menu->icons.RS_isLoading()) {
            if (menu->pressed & PAD_BUTTON_LEFT) {
                if (menu->page_state[GALLERY_PAGE_CHOICE] != ICON_PICTURE_GALLERY)
                    menu->page_state[GALLERY_PAGE_CHOICE]--;
                else
                    menu->page_state[GALLERY_PAGE_CHOICE] = ICON_PICTURE_MASK - 1;
            } else {
                if (menu->page_state[GALLERY_PAGE_CHOICE] != ICON_PICTURE_MASK - 1)
                    menu->page_state[GALLERY_PAGE_CHOICE]++;
                else
                    menu->page_state[GALLERY_PAGE_CHOICE] = ICON_PICTURE_GALLERY;
            }
            menu->icons.RS_setPicture(0, menu->page_state[GALLERY_PAGE_CHOICE]);
            menu->icons.RS_setHasMask(0);
        }
    }
}

// Main menu: the page with a warning when the game can not be saved, with the reason. Without a problem the main page comes at once, and that is always so:
// RS_saveHasCardProblem finds none.
void FrontendCoreImpl::OrthoStateManager::RS_startCantSave()
{
    TextImage *image;
    int problem = RS_saveHasCardProblem(&current_saved_game);
    int number;

    if (problem == 0) {
        can_save = 1;
        RS_setPage(PAGE_MAIN, 0);
        return;
    }

    can_save = 0;

    const char *names[5] = {
        "FrntEnd_loadGame_cardFull", "FrntEnd_loadGame_cardNeedsFormat", "FrntEnd_loadGame_cardUnsupported", "FrntEnd_loadGame_noMemoryCard",
        "FrntEnd_loadGame_errorWriting"
    };

    if (problem == 2) {
        number = 0;
    } else if (problem == 3) {
        number = 1;
    } else if (problem == 5) {
        number = 2;
    } else if (problem == 1) {
        number = 3;
    } else if (problem == 4) {
        number = 4;
    } else {
        RS_setPage(PAGE_MAIN, 0);
        return;
    }

    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind(names[number]), 0.5f, 330.0f / 480.0f, image, 0, 1);
    RS_textImageSetSize(image, 0.8f * 0.8f);

    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_loadGame_warningCantSave"), 0.5f, 180.0f / 480.0f, image, 0, 1);
    RS_textImageSetSize(image, 0.8f);

    for (int i = 0; i < menu->text_count; i++)
        RS_textImageSetVisible(&core->texts[i], 1);
}

// The texts of the page where a saved game is chosen, after its three lines, the names of the other four games and the title: the signs of the medals, how many
// of each the player has, and the same for the ace medals.
enum { SELECT_GAME_MEDALS_TEXT = 8, SELECT_GAME_MEDAL_COUNTS_TEXT, SELECT_GAME_ACE_TEXT, SELECT_GAME_ACE_COUNT_TEXT };

// The first number of page_state there: whether the page waits for a button, or the games move since left or right was pressed.
enum { SELECT_GAME_WAITS, SELECT_GAME_LEFT, SELECT_GAME_RIGHT };

// Main menu: the page where a saved game is chosen starts. The first five are for one player, the other five for two.
void FrontendCoreImpl::OrthoStateManager::RS_startSelectGame()
{
    TextImage *image;
    int i;
    int first_profile;
    int background_movie;

    RS_musicSetFrontendState(FRONTEND_MUSIC_TITLE);
    if (versus.type == VERSUS_TYPE_CAMPAIGN) {
        first_profile = 0;
        background_movie = BACKGROUND_MOVIE_VIDEOS;
    } else {
        first_profile = SHOWN_GAME_COUNT;
        background_movie = BACKGROUND_MOVIE_COOP;
    }
    if (current_saved_game.profile < first_profile || current_saved_game.profile >= first_profile + SHOWN_GAME_COUNT)
        RS_saveSetProfile(&current_saved_game, first_profile);

    menu->text_parts[menu->text_count] = 1;
    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_selectGame_playerName"), 0.0f, 0.0f, image, 0, 1);

    menu->text_parts[menu->text_count] = 2;
    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_selectGame_eraseGame"), 0.0f, 0.0f, image, 0, 1);

    menu->text_parts[menu->text_count] = 3;
    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_selectGame_back"), 0.0f, 0.0f, image, 0, 1);
    menu->line_count = menu->text_count;

    for (i = 1; i < SHOWN_GAME_COUNT; i++) {
        image = &core->texts[menu->text_count++];
        RS_textImageSetPosition(image, (i * 153.0f + -60.0f) / 640.0f, 135.0f / 480.0f);
        RS_textImageSetSize(image, 0.4f);
        RS_textImageSetAlignment(image, TEXT_IMAGE_CENTER);
    }

    menu->text_parts[menu->text_count] = 0;
    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_selectGame_selectGame"), 0.0f, 0.0f, image, 0, 1);
    RS_textImageSetColor(image, 0, 235, 215, 125, 255);
    image = &core->texts[menu->text_count++];
    RS_textImageSetNarrowText(image, "\x12\n\x11\n\x10"); // gold, silver and bronze
    RS_textImageSetPosition(image, 300.0f / 640.0f, 200.0f / 480.0f);
    RS_textImageSetAlignment(image, TEXT_IMAGE_LEFT);
    RS_textImageSetSpacing(image, 0.0f, 10.0f / 480.0f);
    RS_textImageSetSize(image, 0.8f);
    image = &core->texts[menu->text_count++];
    RS_textImageSetPosition(image, 307.0f / 640.0f, 200.0f / 480.0f);
    RS_textImageSetAlignment(image, TEXT_IMAGE_CENTER);
    RS_textImageSetSpacing(image, 0.0f, 43.0f / 480.0f);
    RS_textImageSetSize(image, 0.5f);
    image = &core->texts[menu->text_count++];
    RS_textImageSetNarrowText(image, "\x18"); // the ace medal
    RS_textImageSetPosition(image, 343.0f / 640.0f, 245.0f / 480.0f);
    RS_textImageSetAlignment(image, TEXT_IMAGE_CENTER);
    RS_textImageSetSize(image, 0.8f);
    image = &core->texts[menu->text_count++];
    RS_textImageSetPosition(image, 350.0f / 640.0f, 245.0f / 480.0f);
    RS_textImageSetAlignment(image, TEXT_IMAGE_CENTER);
    RS_textImageSetSize(image, 0.5f);
    RS_showGames();

    for (i = 0; i < menu->text_count; i++) {
        image = &core->texts[i];
        RS_textImageSetVisible(image, 1);
        RS_textImageSetOpacity(image, 1.0f);
        menu->text_x[0][i] = 80.0f;
    }
    if (RS_profileCountAceMedals(&current_saved_game, current_saved_game.profile) == 0) {
        menu->text_opacities[SELECT_GAME_ACE_TEXT] = 0.0f;
        menu->text_opacities[SELECT_GAME_ACE_COUNT_TEXT] = 0.0f;
    }

    RS_setModels(FRONTEND_MODEL_LEVEL_SELECT, BACKGROUND_MODEL_ANY, CRAFT_MODEL_X_WING_RIGHT, 0);
    menu->arcs.RS_start();
    menu->page_state[0] = SELECT_GAME_WAITS;
    menu->games.RS_start(first_profile, versus.type == VERSUS_TYPE_CAMPAIGN, 0);
    menu->bars[0].RS_setEdges(-320.0f, 0.0f, 200.0f, 60.0f);
    menu->arcs.RS_setTexture(menu->set, 2, ARC_PICTURE_SELECT_GAME);
    RS_setBackgroundMovie(background_movie);
}

// Main menu: the page where a saved game is chosen, each frame. Left and right go to another of the five games: the texts disappear while the games move, then
// those for the new one appear. A game that wasn't started yet needs names first; one that two players haven't used yet needs only the second name.
void FrontendCoreImpl::OrthoStateManager::RS_updateSelectGame()
{
    if (menu->page_state[0] == SELECT_GAME_WAITS) {
        if (menu->text_opacities[0] != 1.0f) {
            menu->text_opacities[0] += frame_seconds * 4.0f;
            if (menu->text_opacities[0] > 1.0f)
                menu->text_opacities[0] = 1.0f;
            RS_setGameTextOpacity();
        }
        if (menu->pressed & PAD_BUTTON_B || (menu->pressed & PAD_BUTTON_A && menu->selection == 2)) {
            RS_startStreak(2);
            menu->games.state = GAMES_LEAVE;
            if (versus.type == VERSUS_TYPE_CAMPAIGN) {
                RS_eventPlay("frontend_back");
                RS_setPage(PAGE_MAIN, 0);
            } else {
                RS_eventPlay("frontend_back");
                RS_setPage(PAGE_MAIN, 1);
            }
        } else if (menu->pressed & PAD_BUTTON_A) {
            if (menu->selection == 0) {
                RS_startStreak(menu->selection);
                if (current_saved_game.profiles[current_saved_game.profile].is_used == 1) {
                    if (versus.type == VERSUS_TYPE_CAMPAIGN || current_saved_game.profiles[current_saved_game.profile].is_used_coop == 1) {
                        RS_saveCheckProfileChanged(&current_saved_game);
                        if (current_saved_game.is_changed && can_save)
                            RS_saveWrite(&current_saved_game);
                        if (versus.type == VERSUS_TYPE_CAMPAIGN)
                            core->next_menu = MENU_CAMPAIGN;
                        else
                            core->next_menu = MENU_COOP;
                        RS_eventPlay("frontend_yes");
                        RS_setPage(PAGE_MENU, 0);
                        menu->games.state = GAMES_LEAVE;
                    } else {
                        RS_eventPlay("frontend_select");
                        RS_setPage(PAGE_NAMES, 0);
                        menu->page_state[0] = 1; // RS_startNames: the first name stays
                    }
                } else {
                    RS_eventPlay("frontend_select");
                    RS_setPage(PAGE_NAMES, 0);
                    menu->page_state[0] = 0;
                }
            } else if (current_saved_game.profiles[current_saved_game.profile].is_used == 1) {
                RS_startStreak(menu->selection);
                RS_setPage(PAGE_ERASE_GAME, 1);
                RS_eventPlay("frontend_select");
            }
        } else if (menu->pressed & PAD_BUTTON_LEFT) {
            menu->page_state[0] = SELECT_GAME_LEFT;
            menu->games.RS_move(0);
        } else if (menu->pressed & PAD_BUTTON_RIGHT) {
            menu->page_state[0] = SELECT_GAME_RIGHT;
            menu->games.RS_move(1);
        }
    } else {
        if (menu->text_opacities[0] != 0.0f) {
            menu->text_opacities[0] -= frame_seconds * 4.0f;
            if (menu->text_opacities[0] < 0.0f)
                menu->text_opacities[0] = 0.0f;
            RS_setGameTextOpacity();
        }
        if (menu->games.state == GAMES_STILL) {
            int is_changed = 0;
            int first_profile = SHOWN_GAME_COUNT;

            if (versus.type == VERSUS_TYPE_CAMPAIGN)
                first_profile = 0;
            if (menu->page_state[0] == SELECT_GAME_RIGHT) {
                int number = current_saved_game.profile;

                if (number == first_profile)
                    number = first_profile + SHOWN_GAME_COUNT - 1;
                else
                    number--;
                RS_saveSetProfile(&current_saved_game, number);
                is_changed = 1;
            } else {
                int number = current_saved_game.profile;

                if (number == first_profile + SHOWN_GAME_COUNT - 1)
                    number = first_profile;
                else
                    number++;
                RS_saveSetProfile(&current_saved_game, number);
                is_changed = 1;
            }
            menu->games.RS_show();
            if (menu->selection == 1 && current_saved_game.profiles[current_saved_game.profile].is_used != 1) {
                menu->selection = 0;
                menu->bars[0].RS_setText(&core->texts[menu->selection]);
                RS_showSelection();
            }
            if (is_changed)
                RS_showGames();
            menu->page_state[0] = SELECT_GAME_WAITS;
        }
    }
}

// Three letters for the first player, then three for the second one.
static inline const char *RS_getNames(SavedGame *saved_game, int profile) { return saved_game->profiles[profile].name; }

static inline TextImage *RS_getText(FrontendCore *core, int number) { return &core->texts[number]; }

static inline int RS_hasOnePlayer(const VersusGame &versus) { return versus.type == VERSUS_TYPE_CAMPAIGN; }

static inline int RS_getLastProfile(int first_profile) { return first_profile + FrontendCoreImpl::SHOWN_GAME_COUNT - 1; }

// After the last one comes the first one again.
static inline int RS_getNextProfile(int profile, int first_profile)
{
    if (profile != RS_getLastProfile(first_profile))
        return profile + 1;
    return first_profile;
}

// The medals of the profile that is used.
static inline void RS_countMedals(SavedGame *saved_game, unsigned char *bronze, unsigned char *silver, unsigned char *gold)
{
    RS_profileCountMedals(saved_game, bronze, silver, gold, saved_game->profile);
}

// Main menu: shows the names of the saved games, and how far the player of the chosen one has come.
void FrontendCoreImpl::OrthoStateManager::RS_showGames()
{
    int profile = current_saved_game.profile;
    int first_profile = SHOWN_GAME_COUNT;
    char text[256];

    if (versus.type == VERSUS_TYPE_CAMPAIGN)
        first_profile = 0;

    int number = 0;

    for (int i = 0; i < SHOWN_GAME_COUNT; i++) {
        const char *names = RS_getNames(&current_saved_game, profile);

        text[0] = TEXT_FIRST_COLOR;
        text[1] = names[0];
        text[2] = names[1];
        text[3] = names[2];
        if (RS_hasOnePlayer(versus)) {
            text[4] = 0;
        } else {
            text[4] = ' ';
            text[5] = '&';
            text[6] = ' ';
            text[7] = names[3];
            text[8] = names[4];
            text[9] = names[5];
            text[10] = 0;
        }
        RS_textImageSetNarrowText(RS_getText(core, number), text);
        number++;
        if (i == 0)
            number += 2; // the other two lines are between the name of the chosen game and those of the others
        profile = RS_getNextProfile(profile, first_profile);
    }

    unsigned char bronze;
    unsigned char silver;
    unsigned char gold;

    RS_countMedals(&current_saved_game, &bronze, &silver, &gold);
    sprintf(text, "%s%d\n%d\n%d", "\x01", gold, silver, bronze);
    RS_textImageSetNarrowText(&core->texts[SELECT_GAME_MEDAL_COUNTS_TEXT], text);
    if (RS_profileCountAceMedals(&current_saved_game, current_saved_game.profile) != 0) {
        sprintf(text, "%s%d", "\x01", RS_profileCountAceMedals(&current_saved_game, current_saved_game.profile));
        RS_textImageSetNarrowText(&core->texts[SELECT_GAME_ACE_COUNT_TEXT], text);
    }
    if (current_saved_game.profiles[current_saved_game.profile].is_used == 1)
        menu->is_locked[1] = 0;
    else
        menu->is_locked[1] = 1;

    // The lines that aren't chosen are white, or gray if they are locked.
    for (int column = 0; column < 2; column++) {
        for (int line = menu->first_lines[column]; line < menu->last_lines[column]; line++) {
            if (line == -1)
                break;
            if (line != menu->selections[column]) {
                if (!menu->is_locked[line])
                    RS_textImageSetColor(&core->texts[line], 0, 255, 255, 255, 255);
                else
                    RS_textImageSetColor(&core->texts[line], 0, 101, 101, 101, 255);
            }
        }
    }
}

// Main menu: the page starts on which the players type their names. page_state[0] isn't 0 if the game has the name of the first one already: he keeps it, and
// only the second one types. From now on it is the number of those who are ready.
void FrontendCoreImpl::OrthoStateManager::RS_startNames()
{
    TextImage *image;
    int i;
    int keeps_name;

    if (menu->page_state[0]) {
        keeps_name = 1;
        menu->page_state[0] = 1;
    } else {
        keeps_name = 0;
        menu->page_state[0] = 0;
    }
    menu->texts_fade_first = 1;
    for (i = 0; i < 2; i++) {
        if (i == 0 && keeps_name) {
            const char *name = current_saved_game.RS_getProfile().name;

            menu->names[i][0] = name[0];
            menu->names[i][1] = name[1];
            menu->names[i][2] = name[2];
            menu->page_state[i + 1] = NAME_LENGTH;
        } else {
            menu->page_state[i + 1] = 0;
            menu->names[i][0] = '-';
            menu->names[i][1] = '-';
            menu->names[i][2] = '-';
        }
        menu->names[i][3] = 0;
    }
    RS_showNames();

    RS_textImageSetPosition(&core->texts[menu->text_count++], 73.0f / 640.0f, 315.0f / 480.0f);
    menu->text_parts[menu->text_count] = 0;
    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_selectGame_selectGame"), 0.0f, 0.0f, image, 0, 1);
    RS_textImageSetColor(image, 0, 235, 215, 125, 255);
    for (i = 0; i < menu->text_count; i++) {
        image = &core->texts[i];
        RS_textImageSetVisible(image, 1);
        if (i != 1) {
            RS_textImageSetAlignment(image, TEXT_IMAGE_LEFT);
            RS_textImageSetSize(image, 0.68f);
        }
    }
    RS_textImageSetSpacing(&core->texts[0], 10.0f / 640.0f, 0.0f);
    menu->line_count = 1;
    for (i = 0; i < versus.player_count; i++) {
        if (i != 0 || !keeps_name) {
            menu->overlays[i].RS_start(0, i);
            menu->overlays[i].RS_setReady(1);
        }
    }
}

// Main menu: the page where the players type their names, each frame. page_state holds how many of them are ready, then the number of
// letters that each has typed.
void FrontendCoreImpl::OrthoStateManager::RS_updateNames()
{
    for (int i = 0; i < versus.player_count; i++) {
        if (menu->page_state[i + 1] != NAME_LENGTH) {
            if (menu->player_pressed[i] & PAD_BUTTON_A) {
                RS_eventPlay("frontend_select");
                menu->names[i][menu->page_state[i + 1]] = menu->overlays[i].RS_getLetter();
                menu->page_state[i + 1]++;
                RS_showNames();
                if (menu->page_state[i + 1] == NAME_LENGTH) {
                    menu->overlays[i].RS_stop();
                    menu->page_state[0]++;
                    if (menu->page_state[0] == versus.player_count)
                        RS_setPage(PAGE_CONFIRM_NAMES, 0);
                    return;
                }
            } else if (menu->player_pressed[i] & PAD_BUTTON_B) {
                if (menu->page_state[i + 1] != 0) {
                    RS_eventPlay("frontend_back");
                    menu->page_state[i + 1]--;
                    menu->names[i][menu->page_state[i + 1]] = '-';
                    RS_showNames();
                } else {
                    int has_letters = 0; // whether any player has some letters. A name that was kept counts too, so then B never goes back
                    int j;

                    for (j = 0; j < versus.player_count; j++) {
                        if (menu->page_state[j + 1] != 0) {
                            has_letters = 1;
                            break;
                        }
                    }
                    if (!has_letters) {
                        for (j = 0; j < versus.player_count; j++)
                            menu->overlays[j].RS_stop();
                        RS_setPage(PAGE_SELECT_GAME, 0);
                    } else {
                        RS_eventPlay("frontend_no");
                    }
                }
            }
        }
    }
}

// Main menu: the page that asks whether the names are right.
void FrontendCoreImpl::OrthoStateManager::RS_startConfirmNames()
{
    TextImage *image;

    menu->texts_fade_first = 1;

    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_selectGame_yes"), 110.0f / 640.0f, 250.0f / 480.0f, image, 0, 1);
    RS_textImageSetAlignment(image, TEXT_IMAGE_RIGHT);

    image = &core->texts[menu->text_count++];
    // BUG? This x is divided by the height, all others by the width.
    RS_textShowInImage(RS_textFind("FrntEnd_selectGame_no"), 200.0f / 480.0f, 250.0f / 480.0f, image, 0, 1);
    RS_textImageSetAlignment(image, TEXT_IMAGE_LEFT);

    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_selectGame_areYouSure"), 73.0f / 640.0f, 190.0f / 480.0f, image, 0, 1);
    RS_textImageSetAlignment(image, TEXT_IMAGE_LEFT);

    image = &core->texts[menu->text_count++];
    if (versus.type == VERSUS_TYPE_CAMPAIGN) {
        RS_textImageSetNarrowText(image, menu->names[0]);
    } else {
        char text[256];

        sprintf(text, "%s & %s", menu->names[0], menu->names[1]);
        RS_textImageSetNarrowText(image, text);
    }
    RS_textImageSetPosition(image, 73.0f / 640.0f, 315.0f / 480.0f);
    RS_textImageSetAlignment(image, TEXT_IMAGE_LEFT);

    for (int i = 0; i < menu->text_count; i++) {
        image = &core->texts[i];
        RS_textImageSetVisible(image, 1);
        RS_textImageSetSize(image, 0.8f * 0.8f);
    }
    RS_textImageSetSpacing(&core->texts[3], 10.0f / 640.0f, 0.0f);
    menu->is_sideways = 1;
    menu->line_count = 2;
}

// Main menu: whether the names are right, each frame. Then a new game starts, and the menu with the levels comes.
void FrontendCoreImpl::OrthoStateManager::RS_updateConfirmNames()
{
    if (menu->pressed & PAD_BUTTON_A) {
        RS_startStreak(menu->selection);
        if (menu->selection == 0) {
            RS_eventPlay("frontend_yes");
            // the six letters stand together in the saved game
            menu->names[0][3] = menu->names[1][0];
            menu->names[0][4] = menu->names[1][1];
            menu->names[0][5] = menu->names[1][2];
            RS_saveCreateProfile(&current_saved_game, menu->names[0]);
            if (versus.type == VERSUS_TYPE_CAMPAIGN)
                current_saved_game.profiles[current_saved_game.profile].is_used_coop = 0;
            else
                current_saved_game.profiles[current_saved_game.profile].is_used_coop = 1;
            if (current_saved_game.is_changed && can_save)
                RS_saveWrite(&current_saved_game);
            menu->texts_fade_first = 0;
            menu->games.state = GAMES_LEAVE;
            if (versus.type == VERSUS_TYPE_CAMPAIGN)
                core->next_menu = MENU_CAMPAIGN;
            else
                core->next_menu = MENU_COOP;
            RS_setPage(PAGE_MENU, 0);
        } else {
            RS_eventPlay("frontend_no");
            RS_setPage(PAGE_SELECT_GAME, 0);
        }
    } else if (menu->pressed & PAD_BUTTON_B) {
        RS_eventPlay("frontend_back");
        RS_startStreak(menu->selection);
        RS_setPage(PAGE_SELECT_GAME, 0);
    }
}

// Main menu: the page that asks whether a saved game should be erased.
void FrontendCoreImpl::OrthoStateManager::RS_startEraseGame()
{
    TextImage *image;

    menu->texts_fade_first = 1;

    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_selectGame_yes"), 110.0f / 640.0f, 250.0f / 480.0f, image, 0, 1);
    RS_textImageSetAlignment(image, TEXT_IMAGE_RIGHT);

    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_selectGame_no"), 200.0f / 640.0f, 250.0f / 480.0f, image, 0, 1);
    RS_textImageSetAlignment(image, TEXT_IMAGE_LEFT);

    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_selectGame_areYouSure"), 53.0f / 640.0f, 190.0f / 480.0f, image, 0, 1);
    RS_textImageSetAlignment(image, TEXT_IMAGE_LEFT);

    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_selectGame_eraseGame"), 53.0f / 640.0f, 360.0f / 480.0f, image, 0, 1);
    RS_textImageSetColor(image, 0, 235, 215, 125, 255);
    RS_textImageSetAlignment(image, TEXT_IMAGE_LEFT);

    const char *names = current_saved_game.RS_getProfile().name;
    char text[256];

    text[0] = TEXT_FIRST_COLOR;
    text[1] = names[0];
    text[2] = names[1];
    text[3] = names[2];
    if (versus.type == VERSUS_TYPE_CAMPAIGN) {
        text[4] = 0;
    } else {
        text[4] = ' ';
        text[5] = '&';
        text[6] = ' ';
        text[7] = names[3];
        text[8] = names[4];
        text[9] = names[5];
        text[10] = 0;
    }

    image = &core->texts[menu->text_count++];
    RS_textImageSetNarrowText(image, text);
    RS_textImageSetPosition(image, 53.0f / 640.0f, 315.0f / 480.0f);
    RS_textImageSetAlignment(image, TEXT_IMAGE_LEFT);

    for (int i = 0; i < menu->text_count; i++) {
        image = &core->texts[i];
        RS_textImageSetVisible(image, 1);
        RS_textImageSetSize(image, 0.8f * 0.8f);
    }
    RS_textImageSetSpacing(&core->texts[4], 10.0f / 640.0f, 0.0f);
    menu->is_sideways = 1;
    menu->line_count = 2;
}

// What page_state holds on the pages after a level: the page that came first (PAGE_WON, PAGE_LOST or PAGE_GAME_OVER), the medal (what RS_findMedal returned),
// whether the player has his first ace medal of this level now, and whether he gets points for it.
enum { RESULTS_FIRST_PAGE, RESULTS_MEDAL, RESULTS_HAS_NEW_ACE, RESULTS_HAS_ACE_POINTS };

enum { REQUIREMENTS_COUNT = 4, REQUIREMENTS_ACE = 3 }; // FrontendMenu::requirements

// The commentary of the developers is a language of the speech, but only during a level: the one from before comes back.
static inline void RS_endCommentary()
{
    if (RS_gamehubGetLanguage(SETTING_SPEECH) == LANGUAGE_COMMENTARY)
        RS_gamehubSetLanguage(RS_commentaryGetOldLanguage(), SETTING_SPEECH);
}

// Main menu: a level was won. This page is there for four seconds, then the page with the results comes. The player gets his medal here.
void FrontendCoreImpl::OrthoStateManager::RS_startWon()
{
    TextImage *image;

    RS_endCommentary();
    for (int i = 0; i < REQUIREMENTS_COUNT; i++)
        RS_medalLoadRequirements(&menu->requirements[i], menu->level, i, 0);
    if (menu->level >= LEVEL_NUMBER_COOP_01_DS1 && menu->level <= LEVEL_NUMBER_COOP_15_ENDURANCE)
        RS_musicSetFrontendState(FRONTEND_MUSIC_MISSION_COMPLETE_COOP);
    else
        RS_musicSetFrontendState(FRONTEND_MUSIC_MISSION_COMPLETE);

    image = &core->texts[menu->text_count++];
    RS_textImageSetNarrowText(image, "\x16\n\x13"); // the pictures "mission" and "complete"
    RS_textImageSetPosition(image, 0.5f, 170.0f / 480.0f);
    RS_textImageSetSpacing(image, 0.0f, 40.0f / 480.0f);
    RS_textImageSetAlignment(image, TEXT_IMAGE_CENTER);
    RS_textImageSetSize(image, 0.8f);
    RS_textImageSetVisible(image, 1);
    RS_textImageSetColor(image, 0, 235, 215, 125, 255);
    RS_setModels(MODEL_NONE, BACKGROUND_MODEL_ANY, CRAFT_MODEL_NONE, 0);
    menu->page_delay = 4.0f;
    menu->next_selection = 0;
    menu->next_page = PAGE_RESULTS;
    menu->page_state[RESULTS_FIRST_PAGE] = PAGE_WON;
    menu->texts_fade_first = 1;
    RS_countResult();
    RS_setBackgroundMovie(BACKGROUND_MOVIE_ANY);
    menu->arcs.RS_start();
}

// Main menu: a level was lost. This page is there for four seconds, then the page with the results comes. In the two endurance levels the player can get a
// medal, too.
void FrontendCoreImpl::OrthoStateManager::RS_startLost()
{
    TextImage *image;

    RS_endCommentary();
    for (int i = 0; i < REQUIREMENTS_COUNT; i++)
        RS_medalLoadRequirements(&menu->requirements[i], menu->level, i, 0);

    image = &core->texts[menu->text_count++];
    RS_textImageSetNarrowText(image, "\x16\n\x14"); // "mission" and "failed"
    RS_textImageSetPosition(image, 0.5f, 170.0f / 480.0f);
    RS_textImageSetSpacing(image, 0.0f, 40.0f / 480.0f);
    RS_textImageSetAlignment(image, TEXT_IMAGE_CENTER);
    RS_textImageSetSize(image, 0.8f);
    RS_textImageSetVisible(image, 1);
    RS_textImageSetColor(image, 0, 235, 215, 125, 255);
    RS_setModels(MODEL_NONE, BACKGROUND_MODEL_ANY, CRAFT_MODEL_NONE, 0);
    menu->page_delay = 4.0f;
    menu->next_selection = 0;
    menu->next_page = PAGE_RESULTS;
    menu->page_state[RESULTS_FIRST_PAGE] = PAGE_LOST;
    menu->page_state[RESULTS_MEDAL] = MEDAL_NOTHING_NEW;
    menu->texts_fade_first = 1;

    unsigned char level = menu->level;

    if (level >= LEVEL_NUMBER_COOP_01_DS1 && level <= LEVEL_NUMBER_COOP_15_ENDURANCE)
        RS_musicSetFrontendState(FRONTEND_MUSIC_MISSION_FAILED_COOP);
    else
        RS_musicSetFrontendState(FRONTEND_MUSIC_MISSION_FAILED);
    if (level != LEVEL_NUMBER_COOP_15_ENDURANCE && level != LEVEL_NUMBER_B_07_ENDURANCE)
        RS_frontendMedalShow(menu->medals[MEDAL_MODEL_NONE]);
    else
        RS_countResult();
    RS_setBackgroundMovie(BACKGROUND_MOVIE_ANY);
    menu->arcs.RS_start();
}

// Main menu: the page with the results of a level: whether it was won, what the players did (together and each for himself), what the next medal needs, the
// medal, its points, and the upgrade that was found. After a level that was lost it says why instead, unless the player has left it. In the two endurance
// levels everything is shown, also when they are lost.
void FrontendCoreImpl::OrthoStateManager::RS_missionEndScreen()
{
    RS_endCommentary();

    int level = menu->level;
    TextImage *image;
    int i;
    float medal_y; // these two: how far the texts of the medal and the two lines stand below their usual place. In the endurance levels both can be there
    float lines_y;

    menu->has_medals = 1;
    if (level == LEVEL_NUMBER_COOP_15_ENDURANCE || level == LEVEL_NUMBER_B_07_ENDURANCE) {
        medal_y = -40.0f * (1.0f / 480.0f);
        lines_y = 40.0f * (1.0f / 480.0f);
    } else {
        medal_y = 0.0f;
        lines_y = 0.0f;
    }

    if (menu->page_state[RESULTS_FIRST_PAGE] == PAGE_LOST) {
        RS_textShowInImage(RS_textFind("FrntEnd_missionFailed_replayLevel"), 0.3125f, lines_y + 360.0f * (1.0f / 480.0f),
                           &core->texts[menu->text_count++], 0, 1);
        RS_textShowInImage(RS_textFind("FrntEnd_missionFailed_backToLevelSelect"), 0.3125f, lines_y + 385.0f * (1.0f / 480.0f),
                           &core->texts[menu->text_count++], 0, 1);
        for (i = 0; i < menu->text_count; i++) {
            image = &core->texts[i];
            RS_textImageSetVisible(image, 1);
            RS_textImageSetSize(image, 0.8f * 0.8f);
        }
        menu->line_count = 2;
        RS_showSelection();
    }

    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind(level_name_texts[level]), 0.5f, 400.0f * (1.0f / 480.0f), image, 0, 1);
    RS_textImageSetFont(image, RS_textGetFont(level_name_texts[level]));
    RS_textImageSetVisible(image, 1);
    RS_textImageSetSize(image, 0.8f);
    RS_textImageSetPosition(image, 0.5f, 80.0f * (1.0f / 480.0f));
    RS_textImageSetColor(image, 0, 235, 215, 125, 255);
    RS_textImageSetAlignment(image, TEXT_IMAGE_CENTER);

    image = &core->texts[menu->text_count++];
    if (menu->page_state[RESULTS_FIRST_PAGE] == PAGE_WON)
        RS_textShowInImage(RS_textFind("FrntEnd_missionSuccessful_missionSuccessful"), 0.5f, 400.0f * (1.0f / 480.0f), image, 0, 1);
    else if (menu->page_state[RESULTS_FIRST_PAGE] == PAGE_GAME_OVER)
        RS_textShowInImage(RS_textFind("FrntEnd_gameOver_gameOver"), 0.5f, 400.0f * (1.0f / 480.0f), image, 0, 1);
    else
        RS_textShowInImage(RS_textFind("FrntEnd_missionFailed_missionFailed"), 0.5f, 400.0f * (1.0f / 480.0f), image, 0, 1);
    RS_textImageSetFont(image, RS_textGetFont(level_name_texts[level]));
    RS_textImageSetVisible(image, 1);
    RS_textImageSetSize(image, 0.6f);
    RS_textImageSetPosition(image, 0.5f, 110.0f * (1.0f / 480.0f));
    RS_textImageSetAlignment(image, TEXT_IMAGE_CENTER);

    char text[256];
    MedalRequirements results;
    MedalRequirements player_results[2];

    RS_resultsGetMedalStats(&results, 0, 0);
    if (versus.type == VERSUS_TYPE_COOP) {
        RS_resultsGetMedalStats(&player_results[0], 0, 1);
        RS_resultsGetMedalStats(&player_results[1], 1, 1);
    }

    if (menu->page_state[RESULTS_FIRST_PAGE] != PAGE_LOST || versus.result == VERSUS_GIVEN_UP || level == LEVEL_NUMBER_COOP_15_ENDURANCE
        || level == LEVEL_NUMBER_B_07_ENDURANCE) {
        float x;

        image = &core->texts[menu->text_count++];
        if (versus.type == VERSUS_TYPE_COOP)
            x = 0.03125f;
        else
            x = 0.171875f;
        if (level == LEVEL_NUMBER_COOP_15_ENDURANCE)
            RS_textShowInImage(RS_textFind("FrntEnd_missionSuccessful_paramtersDS2"), x, 180.0f * (1.0f / 480.0f), image, 0, 1);
        else if (level == LEVEL_NUMBER_B_07_ENDURANCE)
            RS_textShowInImage(RS_textFind("FrntEnd_missionSuccessful_paramtersDS2"), x, 180.0f * (1.0f / 480.0f), image, 0, 1);
        else if (level == LEVEL_NUMBER_W_01_BAKURA)
            RS_textShowInImage(RS_textFind("FrntEnd_missionSuccessful_parametersW1Bakura"), x, 180.0f * (1.0f / 480.0f), image, 0, 1);
        else
            RS_textShowInImage(RS_textFind("FrntEnd_missionSuccessful_parameters"), x, 180.0f * (1.0f / 480.0f), image, 0, 1);
        RS_textImageSetVisible(image, 1);
        RS_textImageSetSize(image, 0.5f);
        RS_textImageSetPosition(image, x, 180.0f * (1.0f / 480.0f));
        RS_textImageSetAlignment(image, TEXT_IMAGE_LEFT);
    }

    // The medal that was won now, and the next one that he hasn't got; both as MEDAL_MODEL_...
    int medal = RS_profileGetMedal(&current_saved_game, current_saved_game.profile, level); // not used
    int model;
    int next;

    medal = menu->page_state[RESULTS_MEDAL];
    if (medal == SAVED_MEDAL_NONE)
        medal = MEDAL_NOTHING_NEW;
    model = MEDAL_MODEL_ACE;
    if (!menu->page_state[RESULTS_HAS_NEW_ACE])
        model = medal - SAVED_MEDAL_BRONZE; // MEDAL_NOTHING_NEW becomes MEDAL_MODEL_NONE
    if (medal != MEDAL_NOTHING_NEW) {
        next = model + 1;
        if (medal == SAVED_MEDAL_GOLD)
            next = MEDAL_MODEL_ACE;
    } else {
        next = RS_profileGetMedal(&current_saved_game, current_saved_game.profile, level);
        if (next <= SAVED_MEDAL_NONE)
            next = MEDAL_MODEL_BRONZE;
        else if (next > SAVED_MEDAL_SILVER)
            next = MEDAL_MODEL_ACE;
        else
            next--; // from SAVED_MEDAL_... to the model of the medal after it
    }

    const MedalRequirements *needed;

    if (next == MEDAL_MODEL_ACE)
        needed = &menu->requirements[REQUIREMENTS_ACE];
    else
        needed = &menu->requirements[next];

    // The characters that choose the color of each number: the second color, green, is for what is enough for the next medal, the third one, red, for the rest.
    // Number 4 is not used.
    enum { ENOUGH = TEXT_FIRST_COLOR + 1, NOT_ENOUGH = TEXT_FIRST_COLOR + 2 };
    unsigned char colors[7];

    if (results.seconds <= needed->seconds)
        colors[0] = ENOUGH;
    else
        colors[0] = NOT_ENOUGH;
    if (results.kills >= needed->kills)
        colors[1] = ENOUGH;
    else
        colors[1] = NOT_ENOUGH;
    if (results.accuracy >= needed->accuracy)
        colors[2] = ENOUGH;
    else
        colors[2] = NOT_ENOUGH;
    if ((level != LEVEL_NUMBER_COOP_15_ENDURANCE && level != LEVEL_NUMBER_B_07_ENDURANCE && results.saves <= needed->saves)
        || ((level == LEVEL_NUMBER_COOP_15_ENDURANCE || level == LEVEL_NUMBER_B_07_ENDURANCE) && results.saves >= needed->saves))
        colors[3] = ENOUGH;
    else
        colors[3] = NOT_ENOUGH;
    if (results.lives <= needed->lives)
        colors[5] = ENOUGH;
    else
        colors[5] = NOT_ENOUGH;
    if (results.tgt_comp >= needed->tgt_comp)
        colors[6] = ENOUGH;
    else
        colors[6] = NOT_ENOUGH;

    if (menu->page_state[RESULTS_FIRST_PAGE] != PAGE_LOST || versus.result == VERSUS_GIVEN_UP || level == LEVEL_NUMBER_COOP_15_ENDURANCE
        || level == LEVEL_NUMBER_B_07_ENDURANCE) {
        float moved_x = 0.0f;
        float x;

        if (versus.type != VERSUS_TYPE_COOP) {
            x = 0.65625f;
        } else {
            x = 0.78125f;
            if (RS_gamehubGetLanguage(SETTING_LANGUAGE) == LANGUAGE_ITALIAN)
                moved_x = 0.03125f;
        }

        // With two players there are three columns, each with a title: both together, then the first and the second one to the left of that.
        const MedalRequirements *shown = &results;

        i = 0;
        while (1) {
            x += moved_x;
            sprintf(text, "%c%d:%02d\n%c%d\n%c%d%%\n%c%d\n%c%d\n%c%d%%\n", colors[0], shown->seconds / 60, shown->seconds % 60, colors[1],
                        shown->kills, colors[2], shown->accuracy, colors[3], shown->saves, colors[5], shown->lives, colors[6], shown->tgt_comp);
            image = &core->texts[menu->text_count++];
            RS_textImageSetNarrowText(image, text);
            RS_textImageSetOpacity(image, 1.0f);
            RS_textImageSetVisible(image, 1);
            RS_textImageSetAlignment(image, TEXT_IMAGE_RIGHT);
            RS_textImageSetPosition(image, x, 180.0f * (1.0f / 480.0f));
            RS_textImageSetSize(image, 0.5f);
            RS_textImageSetColor(image, 1, 100, 255, 100, 255);
            RS_textImageSetColor(image, 2, 255, 100, 120, 255);
            if (versus.type != VERSUS_TYPE_COOP)
                break;

            const char *names[] = { "FrntEnd_missionSuccessful_P1+P2", "FrntEnd_missionSuccessful_P1", "FrntEnd_missionSuccessful_P2" };

            image = &core->texts[menu->text_count++];
            RS_textShowInImage(RS_textFind(names[i]), x, 140.0f * (1.0f / 480.0f), image, 0, 1);
            RS_textImageSetSize(image, 0.5f);
            RS_textImageSetVisible(image, 1);
            RS_textImageSetAlignment(image, TEXT_IMAGE_RIGHT);
            if (i == 0) {
                shown = &player_results[0];
                x = 0.484375f;
            } else if (i == 1) {
                shown = &player_results[1];
                x = 0.6328125f;
            } else {
                break;
            }
            i++;
        }

        if (menu->page_state[RESULTS_FIRST_PAGE] != PAGE_GAME_OVER) {
            sprintf(text, "\x02%d:%02d\n%d\n%d%%\n%d\n%d\n%d%%\n", needed->seconds / 60, needed->seconds % 60, needed->kills, needed->accuracy,
                needed->saves, needed->lives, needed->tgt_comp);
            image = &core->texts[menu->text_count++];
            RS_textImageSetNarrowText(image, text);
            RS_textImageSetOpacity(image, 1.0f);
            RS_textImageSetVisible(image, 1);
            RS_textImageSetAlignment(image, TEXT_IMAGE_RIGHT);
            if (versus.type != VERSUS_TYPE_COOP)
                x = 0.8359375f;
            else
                x = 0.9296875f;
            RS_textImageSetPosition(image, x + moved_x, 180.0f * (1.0f / 480.0f));
            RS_textImageSetSize(image, 0.5f);
            RS_textImageSetColor(image, 1, 100, 255, 100, 255);
            if (versus.type != VERSUS_TYPE_COOP)
                x = 0.7f;
            else
                x = 0.79375f;
            image = &core->texts[menu->text_count++];
            if (next <= MEDAL_MODEL_GOLD)
                RS_textShowInImage(RS_textFind("FrntEnd_missionSuccessful_forNextMedal"), x + moved_x, 140.0f * (1.0f / 480.0f), image, 0, 1);
            else
                RS_textShowInImage(RS_textFind("FrntEnd_missionSuccessful_bestEver"), x + moved_x + 0.046875f, 140.0f * (1.0f / 480.0f), image, 0, 1);
            RS_textImageSetSize(image, 0.5f);
            RS_textImageSetVisible(image, 1);
            RS_textImageSetSpacing(image, 0.0f, -10.0f * (1.0f / 480.0f));
        } else if (versus.type != VERSUS_TYPE_COOP) { // nothing stands beside the results, so they get more room
            RS_textImageSetPosition(&core->texts[menu->text_count - 1], 0.75f, 180.0f * (1.0f / 480.0f));
        }
    } else {
        // Each level has a text for each way to lose it. versus.result says which way it was.
        char name[256];

        if (versus.type != VERSUS_TYPE_COOP) {
            const char *names[] = { "b_01_deathstarescape", "b_02_hoth", "b_03_bespin", "b_04_dagobah", "b_05_sarlaccpit", "b_06_executor", "b_07_endurance",
                "l_01_yavin", "l_02_dantooine", "l_03_ralltiir", "l_04_ralltiir_part2", "l_06_hoth", "w_01_bakura", "w_02_ep2", "w_03_omega3and4",
                "w_04_omega4", "w_05_fondorshipyards", "e_01_luke", "e_02_han" };
            int number; // in names

            if (level >= LEVEL_NUMBER_B_01_DEATH_STAR_ESCAPE && level <= LEVEL_NUMBER_B_07_ENDURANCE)
                number = level - LEVEL_NUMBER_B_01_DEATH_STAR_ESCAPE;
            else if (level >= LEVEL_NUMBER_L_01_YAVIN && level <= LEVEL_NUMBER_L_06_HOTH)
                number = level - (LEVEL_NUMBER_L_01_YAVIN - 7);
            else if (level >= LEVEL_NUMBER_W_01_BAKURA && level <= LEVEL_NUMBER_W_05_FONDOR_SHIPYARDS)
                number = level - (LEVEL_NUMBER_W_01_BAKURA - 12);
            else if (level == LEVEL_NUMBER_E_01_LUKE)
                number = 17;
            else if (level == LEVEL_NUMBER_E_02_HAN)
                number = 18;
            else
                number = 0;
            sprintf(name, "FrntEnd_missionFailed_%s_%d", names[number], versus.result + 1);
        } else {
            const char *names[] = { "level", "bonus" };
            int kind;
            int number;

            if (level <= LEVEL_NUMBER_COOP_10_DS2) {
                number = level - (LEVEL_NUMBER_COOP_01_DS1 - 1);
                kind = 0;
            } else {
                kind = 1;
                if (level == LEVEL_NUMBER_COOP_11_FALCON_GUNNER)
                    number = 1;
                else if (level == LEVEL_NUMBER_COOP_12_ASTEROIDS)
                    number = 2;
                else
                    number = 5;
            }
            sprintf(name, "FrntEnd_missionFailed_%s%d_%d", names[kind], number, versus.result + 1);
        }
        image = &core->texts[menu->text_count++];
        RS_textShowInImage(RS_textFind(name), 0.5f, 0.5f, image, 0, 0);
        RS_textImageSetAlignment(image, TEXT_IMAGE_CENTER);
        RS_textImageSetVisible(image, 1);
        RS_textImageSetSize(image, 0.6f);
    }

    if (menu->page_state[RESULTS_FIRST_PAGE] == PAGE_WON || level == LEVEL_NUMBER_COOP_15_ENDURANCE || level == LEVEL_NUMBER_B_07_ENDURANCE) {
        u16 wide_text[256];

        {
            const char *awards[] = { "FrntEnd_missionSuccessful_bronzeMedalAwarded", "FrntEnd_missionSuccessful_silverMedalAwarded",
                "FrntEnd_missionSuccessful_goldMedalAwarded", "FrntEnd_missionSuccessful_noMedalAwarded", "FrntEnd_missionSuccessful_aceMedalAwarded" };

            image = &core->texts[menu->text_count++];
            RS_textShowInImage(RS_textFind(awards[model]), 0.5f, medal_y + 360.0f * (1.0f / 480.0f), image, 0, 1);
            RS_textImageSetAlignment(image, TEXT_IMAGE_CENTER);
            RS_textImageSetVisible(image, 1);
            RS_textImageSetSize(image, 0.5f);

            if (model <= MEDAL_MODEL_GOLD || menu->page_state[RESULTS_HAS_ACE_POINTS] == 1) {
                unsigned char points[] = { 3, 6, 10, 0, 10 }; // by the medal, as in RS_medalPoints; 10 also for an ace medal without the gold one before

                image = &core->texts[menu->text_count++];
                RS_textShowInImage(RS_textFind("FrntEnd_missionSuccessful_pointsEarned"), 0.5f, medal_y + 385.0f * (1.0f / 480.0f), image, 0, 1);
                RS_textFormat(wide_text, RS_textFind("FrntEnd_missionSuccessful_pointsEarned")->text, points[model]);
                RS_textImageSetText(image, wide_text);
                RS_textImageSetAlignment(image, TEXT_IMAGE_CENTER);
                RS_textImageSetVisible(image, 1);
                RS_textImageSetSize(image, 0.5f);
            }
        }

        image = &core->texts[menu->text_count++];
        RS_textShowInImage(RS_textFind("FrntEnd_missionSuccessful_youHavePoints"), 0.5f, medal_y + 410.0f * (1.0f / 480.0f), image, 0, 1);
        if (current_saved_game.profiles[current_saved_game.profile].medal_points != 1)
            RS_textFormat(wide_text, RS_textFind("FrntEnd_missionSuccessful_youHavePoints")->text,
                          current_saved_game.profiles[current_saved_game.profile].medal_points);
        else
            RS_textFormat(wide_text, RS_textFind("FrntEnd_missionSuccessful_youHavePoint")->text,
                          current_saved_game.profiles[current_saved_game.profile].medal_points);
        RS_textImageSetText(image, wide_text);
        RS_textImageSetAlignment(image, TEXT_IMAGE_CENTER);
        RS_textImageSetSize(image, 0.5f);
        RS_textImageSetVisible(image, 1);

        // The upgrade that was found in the level; if there are two, only the first one is shown.
        for (i = 0; i < UPGRADE_COUNT; i++) {
            int found_level = RS_saveGetFoundUpgradeLevel(&current_saved_game, i);

            if (found_level) {
                if (i >= UPGRADE_MINES && i <= UPGRADE_SHIELDS)
                    found_level = 1; // these have a text only for one level

                const char *level_names[] = { "", "Adv", "Seek", "AdvSeek" };
                const char *upgrade_names[] = { "conMissiles", "clustMissiles", "torps", "bombs", "bombs", "lasers", "shields", "targettingComputer" };

                sprintf(text, "FrntEnd_missionSuccessful_upgrades_%s%s", upgrade_names[i], level_names[found_level]);
                RS_debugPrint("%s\n", text);
                image = &core->texts[menu->text_count];
                RS_textShowInImage(RS_textFind(text), 0.5f, medal_y + 335.0f * (1.0f / 480.0f), image, 0, 1);
                RS_textImageSetVisible(image, 1);
                RS_textImageSetAlignment(image, TEXT_IMAGE_CENTER);
                RS_textImageSetSize(image, 0.5f);
                menu->text_count++;
                break;
            }
        }
    }

    menu->bars[0].RS_setEdges(320.0f, -150.0f, -200.0f, 420.0f);
    menu->bars[0].RS_show();
}

// Main menu: the page with the results, each frame: A goes back to the menu with the levels. After a level that was lost the player can also play it again;
// when the game is over, the page with the best players comes.
void FrontendCoreImpl::OrthoStateManager::RS_updateResults()
{
    if (menu->page_state[RESULTS_FIRST_PAGE] == PAGE_WON) {
        if (menu->pressed & PAD_BUTTON_A) {
            RS_eventPlay("frontend_select");
            if (versus.type == VERSUS_TYPE_COOP)
                core->next_menu = MENU_COOP;
            else
                core->next_menu = MENU_CAMPAIGN;
            RS_setPage(PAGE_MENU, 0);
        }
    } else if (menu->page_state[RESULTS_FIRST_PAGE] == PAGE_LOST) {
        if (menu->pressed & PAD_BUTTON_A) {
            RS_eventPlay("frontend_select");
            RS_startStreak(menu->selection);
            switch (menu->selection) {
            case 0:
                core->level = menu->level;
                core->level_part = 0;
                core->flags |= FRONTEND_REPLAYS_LEVEL;
                RS_setPage(PAGE_LEVEL, 0);
                RS_musicSetFrontendState(FRONTEND_MUSIC_NONE);
                break;
            default:
                if (versus.type == VERSUS_TYPE_COOP)
                    core->next_menu = MENU_COOP;
                else
                    core->next_menu = MENU_CAMPAIGN;
                RS_setPage(PAGE_MENU, 0);
            }
        }
    } else if (menu->page_state[RESULTS_FIRST_PAGE] == PAGE_GAME_OVER) {
        if (menu->pressed & PAD_BUTTON_A) {
            RS_eventPlay("frontend_select");
            RS_setPage(PAGE_LEADERS, 0);
            RS_musicSetFrontendState(FRONTEND_MUSIC_TITLE);
        }
    }
}

// Main menu: the game is over. This page is there for four seconds, then the page with the results comes.
void FrontendCoreImpl::OrthoStateManager::RS_startGameOver()
{
    TextImage *image;

    RS_endCommentary();
    for (int i = 0; i < REQUIREMENTS_COUNT; i++)
        RS_medalLoadRequirements(&menu->requirements[i], menu->level, i, 0);
    RS_eventPlay("mus_game_over");

    image = &core->texts[menu->text_count++];
    RS_textImageSetNarrowText(image, "\x15\n\x17"); // "game" and "over"
    RS_textImageSetPosition(image, 0.5f, 170.0f / 480.0f);
    RS_textImageSetSpacing(image, 0.0f, 40.0f / 480.0f);
    RS_textImageSetAlignment(image, TEXT_IMAGE_CENTER);
    RS_textImageSetSize(image, 0.8f);
    RS_textImageSetVisible(image, 1);
    RS_textImageSetColor(image, 0, 235, 215, 125, 255);
    RS_setModels(MODEL_NONE, BACKGROUND_MODEL_ANY, CRAFT_MODEL_NONE, 0);
    menu->texts_fade_first = 1;
    menu->page_state[RESULTS_FIRST_PAGE] = PAGE_GAME_OVER;
    menu->page_state[RESULTS_MEDAL] = MEDAL_NOTHING_NEW;
    RS_frontendMedalShow(menu->medals[MEDAL_MODEL_NONE]);
    RS_setBackgroundMovie(BACKGROUND_MOVIE_ANY);
    menu->arcs.RS_start();
    menu->returns_to_main = 1;
    menu->page_delay = 4.0f;
    menu->next_selection = 0;
    menu->next_page = PAGE_RESULTS;
}

// The numbers of the training level's script that are shown, as they are when all is done, and how many of its flags count.
enum { TRAINING_NUMBER_1_FULL = 29, TRAINING_NUMBER_3_FULL = 7, TRAINING_FLAG_COUNT = 9 };

// Main menu: the page with the results of a training level, from what its script has counted: the time, two numbers and how high they can get, six tasks that
// are completed or not, and how many of three others are done. If all is done, the area is complete: there is one for each time of the day.
void FrontendCoreImpl::OrthoStateManager::RS_startTraining()
{
    int level = menu->level;
    TextImage *image = &core->texts[menu->text_count++];

    RS_textShowInImage(RS_textFind("FrntEnd_training_restartTraining"), 0.3125f, 408.0f * (1.0f / 480.0f), image, 0, 1);
    RS_textImageSetSize(image, 0.8f * 0.8f);
    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_training_backToMissionSelect"), 0.3125f, 435.0f * (1.0f / 480.0f), image, 0, 1);
    RS_textImageSetSize(image, 0.8f * 0.8f);
    menu->line_count = 2;

    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind(level_name_texts[level]), 0.0f, 0.0f, image, 0, 1);
    RS_textImageSetFont(image, RS_textGetFont(level_name_texts[level]));
    RS_textImageSetSize(image, 0.8f);
    RS_textImageSetPosition(image, 0.5f, 50.0f * (1.0f / 480.0f));
    RS_textImageSetColor(image, 0, 235, 215, 125, 255);
    RS_textImageSetAlignment(image, TEXT_IMAGE_CENTER);

    image = &core->texts[menu->text_count++];
    RS_textShowInImage(RS_textFind("FrntEnd_training_parameters"), 0.0f, 0.0f, image, 0, 1);
    RS_textImageSetSize(image, 0.5f);
    RS_textImageSetPosition(image, 0.15625f, 110.0f * (1.0f / 480.0f));
    RS_textImageSetAlignment(image, TEXT_IMAGE_LEFT);

    image = &core->texts[menu->text_count++];

    u16 format[256];
    u16 results[256];
    char text[256];
    char *numbers = text; // the format begins with them; the rest of it is for the texts
    const u16 *states[] = { RS_textFind("FrntEnd_training_notCompleted")->text, RS_textFind("FrntEnd_training_Completed")->text };

    int minutes = (unsigned int)RS_statsGetScriptTime(&level_stats, 0) / 60;
    int seconds = (unsigned int)RS_statsGetScriptTime(&level_stats, 0) % 60;

    sprintf(numbers, "%d:%02d\n%d/%d\n%d/%d\n\n", minutes, seconds, RS_statsGetScriptNumber(&level_stats, 1), TRAINING_NUMBER_1_FULL,
                RS_statsGetScriptNumber(&level_stats, 3), TRAINING_NUMBER_3_FULL);
    RS_gsysStrcat(text, "%s\n%s\n%s\n\n%s\n%s\n%s\n%d/3");
    RS_textToWide(format, text);
    RS_textFormat(results, format, states[RS_statsGetScriptFlag(&level_stats, 0)], states[RS_statsGetScriptFlag(&level_stats, 1)],
        states[RS_statsGetScriptFlag(&level_stats, 2)], states[RS_statsGetScriptFlag(&level_stats, 3)], states[RS_statsGetScriptFlag(&level_stats, 4)],
        states[RS_statsGetScriptFlag(&level_stats, 5)],
        RS_statsGetScriptFlag(&level_stats, 6) + RS_statsGetScriptFlag(&level_stats, 7) + RS_statsGetScriptFlag(&level_stats, 8));
    RS_textImageSetText(image, results);
    RS_textImageSetSize(image, 0.5f);
    RS_textImageSetPosition(image, 0.65625f, 110.0f * (1.0f / 480.0f));
    RS_textImageSetAlignment(image, TEXT_IMAGE_LEFT);

    int is_complete = 0;

    if (RS_statsGetScriptNumber(&level_stats, 1) == TRAINING_NUMBER_1_FULL && RS_statsGetScriptNumber(&level_stats, 3) == TRAINING_NUMBER_3_FULL) {
        int i;

        for (i = 0; i < TRAINING_FLAG_COUNT; i++) {
            if (!RS_statsGetScriptFlag(&level_stats, i))
                break;
        }
        if (i == TRAINING_FLAG_COUNT)
            is_complete = 1;
    }
    if (is_complete) {
        unsigned short flag;

        image = &core->texts[menu->text_count++];
        RS_textShowInImage(RS_textFind("FrntEnd_training_areaComplete"), 0.5f, 80.0f * (1.0f / 480.0f), image, 0, 0);
        RS_textImageSetSize(image, 0.8f * 0.8f);
        switch (time_of_day) {
        case TIME_DAY:
            flag = SAVED_FLAG_TRAINING_1;
            break;
        case TIME_EVENING:
            flag = SAVED_FLAG_TRAINING_2;
            break;
        case TIME_NIGHT:
            flag = SAVED_FLAG_TRAINING_3;
            break;
        case TIME_MORNING:
            flag = SAVED_FLAG_TRAINING_4;
            break;
        default:
            flag = SAVED_FLAG_TRAINING_4;
            break;
        }
        RS_profileSetFlags(&current_saved_game, current_saved_game.profile, flag);
    }

    for (int i = 0; i < menu->text_count; i++)
        RS_textImageSetVisible(&core->texts[i], 1);
    RS_setModels(FRONTEND_MODEL_LEADERS, BACKGROUND_MODEL_ANY, CRAFT_MODEL_NONE, 0);
    RS_materialSetMovieBrightness(RS_modelInstanceFindMaterial(menu->models[FRONTEND_MODEL_LEADERS]->model_handle, "lambert_texture"), 0.0f);
    menu->bars[0].RS_setEdges(320.0f, -150.0f, -200.0f, 420.0f);
    menu->bars[0].RS_show();
    if (current_saved_game.is_changed && can_save)
        RS_saveWrite(&current_saved_game);
    menu->selection = 1;
    RS_setBackgroundMovie(BACKGROUND_MOVIE_ANY);
}

// Main menu: puts the camera where the background is seen from: it looks along the z axis from its origin.
void FrontendCoreImpl::OrthoStateManager::RS_placeCamera()
{
    Matrix34 matrix;
    const Vec3 from = (Vec3)VEC3(0.0f, 0.0f, 0.0f);
    const Vec3 up = (Vec3)VEC3(0.0f, 1.0f, 0.0f);
    const Vec3 to = (Vec3)VEC3(0.0f, 0.0f, 1.0f);

    RS_mtxLookAt(matrix, &from, &up, &to, 0);
    RS_cameraSetMatrix(RS_viewGet(0)->camera, matrix);
}

// Main menu: draws what glows on the page that is set up into the page's own texture, which RS_drawBehind then puts behind it: the drawings of the background,
// the crafts made of lines and the strips with crafts. If the screen is drawn in two halves, the first time is enough.
void FrontendCoreImpl::OrthoStateManager::RS_drawGlow(Viewport *viewport)
{
    if (menu && viewport->last_strip != 2) {
        float projection[4][4];
        TextureViewport *pictures;

        menu->is_drawing_picture = 1;
        pictures = &menu->pictures;
        RS_mtx44Ortho(projection, 240.0f, -240.0f, -320.0f, 320.0f, 0.0f, 100000.0f);
        RS_viewportPush(pictures, 0, 0);
        RS_viewportPushProjection(pictures, projection, 1, 1);
        menu->arcs.RS_drawGlow(menu->set);
        RS_viewportPopProjection(pictures, 1);
        RS_viewportPushProjection(pictures, current_view->camera->projection, 0, 1);
        RS_objectDrawAllOfType(GRP_TARGET_CLASS_REBEL_TROOPER, 2); // here the list of the OBJfrontendWireframeModels; the name is only right in a level
        for (int i = 0; i < 2; i++)
            menu->strips[i].RS_draw(menu->set);
        RS_viewportPopProjection(pictures, 1);
        RS_textureViewportStorePicture(&menu->pictures, menu->set);
        menu->is_drawing_picture = 0;
    }
}

// Main menu: draws the bar for a volume: its shadow, its back, and in front of that the part up to the level.
void FrontendCoreImpl::OrthoStateManager::RS_drawSlider()
{
    Color color;
    float width = 175.0f;
    float height = 14.0f;
    float x = -111.0f + width * -0.5f;
    float y = menu->slider_y;
    Color back = { 90, 90, 90, 255 };
    Color front = { 243, 103, 41, 255 };
    Color shadow = { 0, 0, 0, 128 };
    float level = menu->slider_level;

    RS_shadingResetMaterial(shading_state);
    GXSetCurrentMtx(TEXTURE_MATRIX_NONE);
    fn_7F63965C(CHANNEL_BOTH_0, 0, COLOR_OF_REGISTER, COLOR_OF_REGISTER, 0, DIFFUSE_CLAMPED, FALLOFF_SPOT);
    GXSetNumChans(1);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, LOGIC_BLACK);
    GXSetZMode(0, PASSES_ALWAYS, 0);
    GXSetZCompLoc(1);
    GXSetCullMode(HIDE_NO_SIDES);
    GXClearVtxDesc();
    GXSetVtxDesc(ATTRIBUTE_POSITION, STORED_DIRECTLY); // a place on the screen
    GXSetVtxAttrFmt(0, ATTRIBUTE_POSITION, POSITION_XY, NUMBER_F32, 0);
    fn_7F63B464(0, GX_CC_ZERO, GX_CC_RASC, GX_CC_KONST, GX_CC_ZERO);
    fn_7F63B4EC(0, GX_TEV_ADD, BIAS_NONE, SCALE_BY_1, 1, GX_TEVPREV);
    fn_7F63B4A8(0, GX_CA_ZERO, GX_CA_A0, GX_CA_KONST, GX_CA_ZERO);
    fn_7F63B554(0, GX_TEV_ADD, BIAS_NONE, SCALE_BY_1, 1, GX_TEVPREV);
    fn_7F63B978(0, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, CHANNEL_BOTH_0);
    GXSetNumTexGens(0);
    GXSetNumTevStages(1);
    GXSetLineWidth(6, LINE_TEXTURE_SAME);

    SET_SLIDER_COLOR(shadow);
    WRITE_RECTANGLE(x + 2.0f, y + 2.0f, x + 2.0f + width, y - 2.0f + height);

    SET_SLIDER_COLOR(back);
    WRITE_RECTANGLE(x, y, x + width, y + height);

    SET_SLIDER_COLOR(front);
    WRITE_RECTANGLE(x + 1.0f, y + 1.0f, x + 1.0f + (width - 2.0f) * level, y + 1.0f + height - 2.0f);
}

// Main menu: what a player has reached in the level that just ended, or two players together: then the kills and lost lives are added, and of the hits and the
// points for the targeting computer it is the average. In the two endurance levels a number of the level's script takes the place of the shared targets that
// were lost.
void FrontendCoreImpl::OrthoStateManager::RS_resultsGetMedalStats(MedalRequirements *result, int player, int is_single)
{
    int level = menu->level;

    if (versus.type == VERSUS_TYPE_COOP && !is_single) {
        unsigned int first;
        unsigned int second;

        result->seconds = (unsigned int)RS_statsGetPlayTime(&level_stats, 0);
        RS_statsGetKillPercent(&level_stats, 0, 0, (int *)&first);
        RS_statsGetKillPercent(&level_stats, 1, 0, (int *)&second);
        result->kills = first + second;
        first = (unsigned int)RS_statsGetHitPercent(&level_stats, 0, 0, 0);
        if (first > 100)
            first = 100;
        second = (unsigned int)RS_statsGetHitPercent(&level_stats, 1, 0, 0);
        if (second > 100)
            second = 100;
        result->accuracy = (first + second) / 2;
        if (level != LEVEL_NUMBER_COOP_15_ENDURANCE && level != LEVEL_NUMBER_B_07_ENDURANCE) {
            RS_statsGetSharedTargetsLeftPercent(&level_stats, 0, 0, (int *)&first);
            result->saves = first;
        } else {
            result->saves = (u16)RS_statsGetScriptNumber(&level_stats, 2);
        }
        result->lives = RS_statsGetLivesLost(&level_stats, 0) + RS_statsGetLivesLost(&level_stats, 1);

        float first_points = RS_statsGetTargetingScore(&level_stats, 0, 0, 0);
        float second_points = RS_statsGetTargetingScore(&level_stats, 1, 0, 0);

        result->tgt_comp = ((unsigned int)first_points + (unsigned int)second_points) / 2;
    } else {
        int count;

        result->seconds = (unsigned int)RS_statsGetPlayTime(&level_stats, player);
        RS_statsGetKillPercent(&level_stats, player, 0, &count);
        result->kills = count;
        result->accuracy = (unsigned int)RS_statsGetHitPercent(&level_stats, player, 0, 0);
        if (result->accuracy > 100)
            result->accuracy = 100;
        else if (result->accuracy == 0 && result->kills != 0)
            result->accuracy = 1;
        if (level != LEVEL_NUMBER_COOP_15_ENDURANCE && level != LEVEL_NUMBER_B_07_ENDURANCE) {
            RS_statsGetSharedTargetsLeftPercent(&level_stats, player, 0, &count);
            result->saves = count;
        } else {
            result->saves = (u16)RS_statsGetScriptNumber(&level_stats, 2);
        }
        result->lives = RS_statsGetLivesLost(&level_stats, player);
        result->tgt_comp = (unsigned int)RS_statsGetTargetingScore(&level_stats, player, 0, 0);
    }
}

// Which model shows a medal, SAVED_MEDAL_...
inline int RS_medalModel(int medal)
{
    int model = medal - SAVED_MEDAL_BRONZE;

    if (model < FrontendCoreImpl::MEDAL_MODEL_BRONZE || model > FrontendCoreImpl::MEDAL_MODEL_GOLD)
        return FrontendCoreImpl::MEDAL_MODEL_NONE;
    return model;
}

// How many points a medal is worth.
inline int RS_medalPoints(int model)
{
    if (model == FrontendCoreImpl::MEDAL_MODEL_BRONZE)
        return 3;
    if (model == FrontendCoreImpl::MEDAL_MODEL_SILVER)
        return 6;
    if (model == FrontendCoreImpl::MEDAL_MODEL_GOLD)
        return 10;
    return 0;
}

// Main menu: after a level: the player gets his medal and the points for it, less those that he had for a lower one, and what he has found. Then he goes into
// the list of the best players, and the game is saved.
void FrontendCoreImpl::OrthoStateManager::RS_countResult()
{
    MedalRequirements stats;
    int is_ace;

    menu->page_state[RESULTS_HAS_NEW_ACE] = 0;
    menu->page_state[RESULTS_HAS_ACE_POINTS] = 0;

    int level = menu->level;

    RS_resultsGetMedalStats(&stats, 0, 0);

    int old_medal = RS_profileGetMedal(&current_saved_game, current_saved_game.profile, level);

    RS_saveKeepFoundUpgrades(&current_saved_game);

    int medal = RS_findMedal(&stats, &is_ace);

    menu->page_state[RESULTS_MEDAL] = medal;
    if (medal != MEDAL_NOTHING_NEW) {
        RS_saveSetMedal(&current_saved_game, level, medal);
        RS_saveCheckRewards(&current_saved_game, level, medal);
    }
    if (is_ace) {
        if (!RS_profileHasAceMedal(&current_saved_game, current_saved_game.profile, level))
            menu->page_state[RESULTS_HAS_NEW_ACE] = 1;
        RS_profileSetAceMedal(&current_saved_game, current_saved_game.profile, level);
        RS_saveSetAceRequirements(&current_saved_game, 0, level, &stats); // from now on the ace medal needs at least this
        RS_medalLoadRequirements(&menu->requirements[REQUIREMENTS_ACE], level, REQUIREMENTS_ACE, 0);
        if (old_medal <= SAVED_MEDAL_SILVER)
            menu->page_state[RESULTS_HAS_ACE_POINTS] = 1; // those for gold, which he gets now, too
    }

    int model;

    if (RS_profileHasAceMedal(&current_saved_game, current_saved_game.profile, level)) {
        model = MEDAL_MODEL_ACE;
    } else {
        model = RS_medalModel(RS_profileGetMedal(&current_saved_game, current_saved_game.profile, level));
    }
    RS_frontendMedalShow(menu->medals[model]);

    int points = RS_medalPoints(medal - SAVED_MEDAL_BRONZE);

    if (points) {
        int old_points;

        if (old_medal == SAVED_MEDAL_BRONZE)
            old_points = 3;
        else if (old_medal == SAVED_MEDAL_SILVER)
            old_points = 6;
        else
            old_points = 0;
        current_saved_game.RS_addMedalPoints(points, old_points);
    }
    high_score_place = RS_saveAddHighScore(&current_saved_game);
    if (current_saved_game.is_changed && can_save)
        RS_saveWrite(&current_saved_game);
}

// Main menu: which medal a player gets for his results: the best one whose requirements he meets, SAVED_MEDAL_..., if it is better than the one he has, else
// MEDAL_NOTHING_NEW. If he has not won the level before, he gets at least SAVED_MEDAL_NONE. is_ace is set if he meets the requirements above those for gold;
// without a gold medal he gets that one as well.
int FrontendCoreImpl::OrthoStateManager::RS_findMedal(const MedalRequirements *stats, int *is_ace)
{
    if (is_ace)
        *is_ace = 0;

    int level = menu->level;
    int medal = RS_profileGetMedal(&current_saved_game, current_saved_game.profile, level);

    int next = medal + 1;

    int unused = next + 1;

    for (int i = SAVED_MEDAL_GOLD + 1; i >= next; i--) { // the ace medal comes after gold
        // BUG: without a medal, i goes down to 1, and this is the entry in front of the first one. It does no harm: the result is 1 either way.
        const MedalRequirements *needed = &menu->requirements[i - SAVED_MEDAL_BRONZE];

        // In two levels `saves` has to be at least as high as needed, in all others at most.
        if (stats->seconds <= needed->seconds && stats->kills >= needed->kills && stats->accuracy >= needed->accuracy
            && ((level != LEVEL_NUMBER_COOP_15_ENDURANCE && level != LEVEL_NUMBER_B_07_ENDURANCE && stats->saves <= needed->saves)
                || ((level == LEVEL_NUMBER_COOP_15_ENDURANCE || level == LEVEL_NUMBER_B_07_ENDURANCE) && stats->saves >= needed->saves))
            && stats->lives <= needed->lives && stats->tgt_comp >= needed->tgt_comp) {
            if (unused < i)
                unused = i;
            if (i == SAVED_MEDAL_GOLD + 1) {
                if (is_ace)
                    *is_ace = 1;
                if (medal != SAVED_MEDAL_GOLD)
                    i = SAVED_MEDAL_GOLD;
            }
            return i;
        }
    }
    if (medal == SAVED_MEDAL_NOT_WON)
        return SAVED_MEDAL_NONE;
    return MEDAL_NOTHING_NEW;
}

// The main menu is not needed any more: all its parts clean up after themselves.
FrontendCoreImpl::FrontendMenu::~FrontendMenu()
{
}

// Constructor of the main menu: only that of its parts.
FrontendCoreImpl::FrontendMenu::FrontendMenu()
{
}

// Always 0.
int FrontendCoreImpl::OrthoStateManager::unk_20()
{
    return 0;
}

// Main menu: gives the screen above a saved game its model and its first values.
void FrontendCoreImpl::OBJfrontendSelectGame::RS_init()
{
    model_handle = RS_modelInstanceCreate("frontendgenericvideo", 0, 1, 0);
    if (model_handle)
        RS_modelInstanceUpdatePose(model_handle);

    Transform &transform = RS_changeTransform();

    RS_transformReset(&transform);
    transform.position.u.values[2] = -147.0f;
    transform.scale = GAME_SCALE * 0.5f;
    RS_objectAddType(this, GRP_HARMLESS);
    RS_objectAddType(this, GRP_TARGET_CLASS_IMPERIAL_TROOPER); // here a list of the menu; the name is only right in a level
    hidden = -1;
    material = RS_modelInstanceFindMaterial(model_handle, "movieShader");
    RS_materialSetCoordMatrix(material, 0, TEXTURE_MATRIX_1);
    has_five_rows = 0;
    opacity = 0.0f;
    RS_applyTransform();
}

// Removes its model, then deletes the object.
void FrontendCoreImpl::OBJfrontendSelectGame::RS_delete()
{
    if (model_handle != 0) {
        RS_modelInstanceRemove(model_handle);
        model_handle = 0;
    }
    delete this;
}

// Nothing to do each frame: FrontendGames::RS_update moves it.
void FrontendCoreImpl::OBJfrontendSelectGame::RS_update()
{
}

// Main menu: gives the sign of the Rebels for a saved game its model and its first values.
void FrontendCoreImpl::OBJfrontendSelectGameRebelLogo::RS_init()
{
    RS_objectSetModelByName(this, "PauseRebelSymbol", 0, 1);
    if (model_handle)
        RS_modelInstanceUpdatePose(model_handle);

    Transform &transform = RS_changeTransform();

    RS_transformReset(&transform);
    transform.position.u.values[2] = -147.0f;
    transform.scale = GAME_SCALE * 0.5f * LOGO_SCALE;
    RS_applyTransform();
    RS_objectAddType(this, GRP_HARMLESS);
    RS_objectAddType(this, GRP_TARGET_CLASS_IMPERIAL_TROOPER); // here a list of the menu; the name is only right in a level
    hidden = -1;
    picture = RS_randIntMax(10);
    material = RS_modelInstanceFindMaterial(model_handle, "redmovie");
    RS_materialSetCoordMatrix(material, 0, TEXTURE_MATRIX_1);
}

// Removes its model, then deletes the object.
void FrontendCoreImpl::OBJfrontendSelectGameRebelLogo::RS_delete()
{
    if (model_handle != 0) {
        RS_modelInstanceRemove(model_handle);
        model_handle = 0;
    }
    delete this;
}

// Main menu: turns the sign of the Rebels above a saved game around its y axis, 60 degrees in a second.
void FrontendCoreImpl::OBJfrontendSelectGameRebelLogo::RS_update()
{
    Transform &transform = RS_changeTransform();

    RS_mtxRotateLocalAxisDeg(&transform, 1, frame_seconds * 60.0f);
    RS_transformStraighten(&transform);
    RS_applyTransform();
}

// Constructor of the main menu's state manager.
FrontendCoreImpl::OrthoStateManager::OrthoStateManager()
{
    core = 0;
    menu = 0;
    unk_56 = 1;
    versus.type = 0;
    can_save = 0;
    returns_to_features = 0;
}

FrontendCoreImpl::OrthoStateManager::~OrthoStateManager()
{
}

// Frees the tables with the methods that start and update the pages.
void RS_frontendFreePageMethods(FrontendCoreImpl::OrthoStateManager *manager)
{
    delete[] manager->start_methods;
    manager->start_methods = 0;
    delete[] manager->update_methods;
    manager->update_methods = 0;
}

void FrontendCoreImpl::OrthoStateManager::RS_startPage0()
{
}

void FrontendCoreImpl::OrthoStateManager::RS_updatePage0()
{
}

void FrontendCoreImpl::OrthoStateManager::RS_startPage1()
{
}

void FrontendCoreImpl::OrthoStateManager::RS_updatePage1()
{
}

void FrontendCoreImpl::OrthoStateManager::RS_startPage2()
{
}

void FrontendCoreImpl::OrthoStateManager::RS_updatePage2()
{
}

// Main menu: starts the page that ends it for another menu.
void FrontendCoreImpl::OrthoStateManager::RS_startMenuPage()
{
    RS_setModels(MODEL_NONE, BACKGROUND_MODEL_ANY, CRAFT_MODEL_NONE, 0);
}

// Main menu: the end for another menu, each frame. It ends when the transition is over.
void FrontendCoreImpl::OrthoStateManager::RS_updateMenuPage()
{
    if (!menu->transition.RS_isRunning()) {
        core->flags &= FRONTEND_LEVEL_WON;
        core->flags |= FRONTEND_DONE | FRONTEND_KEEPS_BRIGHTNESS;
        versus.result = 0;
    }
    if (menu->pressed & PAD_BUTTON_B)
        RS_eventPlay("frontend_back");
}

// Main menu: starts the page that ends it for the level that was chosen.
void FrontendCoreImpl::OrthoStateManager::RS_startLevelPage()
{
    RS_setModels(MODEL_NONE, BACKGROUND_MODEL_ANY, CRAFT_MODEL_NONE, 0);
}

// Main menu: the end for a level, each frame. It ends when the transition is over.
void FrontendCoreImpl::OrthoStateManager::RS_updateLevelPage()
{
    if (!menu->transition.RS_isRunning()) {
        core->flags &= FRONTEND_LEVEL_WON;
        core->flags |= FRONTEND_DONE | FRONTEND_KEEPS_BRIGHTNESS;
        core->flags |= FRONTEND_LEVEL_CHOSEN;
        versus.result = 0;
    }
    if (menu->pressed & PAD_BUTTON_B)
        RS_eventPlay("frontend_back");
}

// Main menu: whether the rules of a level for several players get their first values again, each frame.
void FrontendCoreImpl::OrthoStateManager::RS_updateResetVersusRules()
{
    if (menu->pressed & PAD_BUTTON_A) {
        if (menu->selection == 0) {
            RS_saveResetVersusRules(&current_saved_game, versus_level_numbers[versus_levels[versus.kind][versus.number].index]);
            RS_eventPlay("frontend_select");
        } else {
            RS_eventPlay("frontend_back");
        }
        RS_setPage(PAGE_VERSUS_LEVELS, 0);
    } else if (menu->pressed & PAD_BUTTON_B) {
        RS_setPage(PAGE_VERSUS_LEVELS, 0);
        RS_eventPlay("frontend_back");
    }
}

// Main menu: the results of a level for two players, each frame. Both buttons go back to the levels.
void FrontendCoreImpl::OrthoStateManager::RS_updateVersusScores()
{
    if (menu->pressed & (PAD_BUTTON_A | PAD_BUTTON_B))
        RS_setPage(PAGE_VERSUS_LEVELS, 0);
}

// Main menu: the results of a race of two players, each frame. Both buttons go back to the levels.
void FrontendCoreImpl::OrthoStateManager::RS_updateVersusRaceResult()
{
    if (menu->pressed & (PAD_BUTTON_A | PAD_BUTTON_B))
        RS_setPage(PAGE_VERSUS_LEVELS, 0);
}

// Main menu: the options, each frame. The last line goes back to the main page and saves the game if it has changed, the others open a page of their own; these
// come after PAGE_OPTIONS in the order of the lines.
void FrontendCoreImpl::OrthoStateManager::RS_updateOptions()
{
    if (menu->pressed & PAD_BUTTON_B || (menu->pressed & PAD_BUTTON_A && menu->selection == 7)) {
        RS_eventPlay("frontend_back");
        RS_startStreak(6); // BUG? the line "back" is number 7
        if (current_saved_game.is_changed && can_save)
            RS_saveWrite(&current_saved_game);
        RS_setPage(PAGE_MAIN, 3);
    } else if (menu->pressed & PAD_BUTTON_A) {
        RS_eventPlay("frontend_select");
        RS_startStreak(menu->selection);
        RS_setPage(PAGE_OPTIONS + 1 + menu->selection, 0);
    }
}

// Main menu: whether the game settings get their first values again, each frame.
void FrontendCoreImpl::OrthoStateManager::RS_updateResetGameSettings()
{
    if (menu->pressed & PAD_BUTTON_A) {
        if (menu->selection == 0) {
            RS_saveResetGameSettings(&current_saved_game);
            RS_eventPlay("frontend_yes");
        } else {
            RS_eventPlay("frontend_no");
        }
        RS_setPage(PAGE_GAME_SETTINGS, 6);
    } else if (menu->pressed & PAD_BUTTON_B) {
        RS_eventPlay("frontend_back");
        RS_setPage(PAGE_GAME_SETTINGS, 6);
    }
}

// Main menu: takes progressive mode or 60 Hz back and goes to the video settings again.
void FrontendCoreImpl::OrthoStateManager::RS_startInterlace()
{
    RS_saveSetVideoOption(&current_saved_game, 0);
    RS_setPage(PAGE_VIDEO_SETTINGS, 0);
}

// Main menu: whether the video settings get their first values again, each frame.
void FrontendCoreImpl::OrthoStateManager::RS_updateResetVideoSettings()
{
    float highlight_x; // the light of the bar stands at the answer

    if (menu->selection == 0)
        highlight_x = 65.0f;
    else
        highlight_x = 212.0f;
    menu->bars[0].RS_setEdges(-320.0f, 0.0f, 200.0f, highlight_x);
    if (menu->pressed & PAD_BUTTON_B || (menu->pressed & PAD_BUTTON_A && menu->selection == 1)) {
        menu->texts_fade_first = 1;
        RS_setPage(PAGE_VIDEO_SETTINGS, 1);
    } else if (menu->pressed & PAD_BUTTON_A) {
        menu->texts_fade_first = 1;
        RS_saveResetVideoSettings(&current_saved_game);
        RS_setPage(PAGE_VIDEO_SETTINGS, 1);
    }
}

// Main menu: shows "mono" or "stereo" among the sound settings.
void FrontendCoreImpl::OrthoStateManager::RS_showSoundMode()
{
    if (current_saved_game.sound.is_stereo) {
        RS_textImageSetVisible(&core->texts[3], 0);
        RS_textImageSetVisible(&core->texts[7], 1);
    } else {
        RS_textImageSetVisible(&core->texts[3], 1);
        RS_textImageSetVisible(&core->texts[7], 0);
    }
}

// Main menu: whether the sound settings get their first values again, each frame.
void FrontendCoreImpl::OrthoStateManager::RS_updateResetSoundSettings()
{
    if (menu->pressed & PAD_BUTTON_A) {
        if (menu->selection == 0) {
            RS_eventPlay("frontend_yes");
            RS_saveSetStereo(&current_saved_game, 1);
            RS_saveResetSoundSettings(&current_saved_game);
        } else {
            RS_eventPlay("frontend_no");
        }
        RS_setPage(PAGE_SOUND_SETTINGS, 4);
    } else if (menu->pressed & PAD_BUTTON_B) {
        RS_eventPlay("frontend_back");
        RS_setPage(PAGE_SOUND_SETTINGS, 4);
    }
}

// Main menu: starts the page on which a movie plays: nothing of the menu is left.
void FrontendCoreImpl::OrthoStateManager::RS_startMovie()
{
    RS_setModels(MODEL_NONE, BACKGROUND_MODEL_NONE, CRAFT_MODEL_NONE, 0);
    menu->arcs.RS_hide();
    menu->page_state[1] = 0; // this page doesn't use it
    menu->page_state[MOVIE_PAGE_WAS_STOPPED] = 0;
    menu->page_state[MOVIE_PAGE_IS_STARTED] = 0;
}

// Main menu: shows the name of the song in the music hall, between two arrows.
void FrontendCoreImpl::OrthoStateManager::RS_showSong()
{
    RS_placeSongTitle();
}

// Main menu: the warning that the game can not be saved, each frame.
void FrontendCoreImpl::OrthoStateManager::RS_updateCantSave()
{
    if (menu->pressed & PAD_BUTTON_A)
        RS_setPage(PAGE_MAIN, 0);
}

// Main menu: saves the game if it has changed, then goes on with the page that was asked for.
void FrontendCoreImpl::OrthoStateManager::RS_startSave()
{
    if (current_saved_game.is_changed && can_save)
        RS_saveWrite(&current_saved_game);
    RS_setPage(menu->page_state[0], menu->page_state[1]);
}

// The page with the saving has nothing to do each frame: the next one comes at once.
void FrontendCoreImpl::OrthoStateManager::RS_updateSave()
{
}

// Main menu: shows the names of the players while they type them.
void FrontendCoreImpl::OrthoStateManager::RS_showNames()
{
    char text[256];

    text[0] = TEXT_FIRST_COLOR;
    text[1] = menu->names[0][0];
    text[2] = menu->names[0][1];
    text[3] = menu->names[0][2];
    if (versus.player_count == 1) {
        text[4] = 0;
    } else {
        text[4] = ' ';
        text[5] = '&';
        text[6] = ' ';
        text[7] = menu->names[1][0];
        text[8] = menu->names[1][1];
        text[9] = menu->names[1][2];
        text[10] = 0;
    }
    RS_textImageSetNarrowText(&core->texts[0], text);
}

// Main menu: whether a saved game really should be erased, each frame.
void FrontendCoreImpl::OrthoStateManager::RS_updateEraseGame()
{
    if (menu->pressed & PAD_BUTTON_A) {
        RS_startStreak(menu->selection);
        if (menu->selection == 0) {
            RS_saveResetProfile(&current_saved_game);
            menu->page_state[0] = PAGE_SELECT_GAME;
            menu->page_state[1] = 0;
            RS_setPage(PAGE_SAVE, 0);
            RS_eventPlay("frontend_select");
        } else {
            RS_setPage(PAGE_SELECT_GAME, 1);
            RS_eventPlay("frontend_no");
        }
    } else if (menu->pressed & PAD_BUTTON_B) {
        RS_startStreak(menu->selection);
        RS_setPage(PAGE_SELECT_GAME, 1);
        RS_eventPlay("frontend_back");
    }
}

// Main menu: a level was won, each frame: nothing to do until the page with the results comes. The same after a level that was lost.
void FrontendCoreImpl::OrthoStateManager::RS_updateWon()
{
}

void FrontendCoreImpl::OrthoStateManager::RS_updateLost()
{
}

// Main menu: the page "game over", each frame. A goes on to the results at once.
void FrontendCoreImpl::OrthoStateManager::RS_updateGameOver()
{
    if (menu->pressed & PAD_BUTTON_A)
        RS_setPage(PAGE_RESULTS, 0);
}

// Main menu: the end of a training level, each frame. Plays it again or goes back to the levels.
void FrontendCoreImpl::OrthoStateManager::RS_updateTraining()
{
    if (menu->pressed & PAD_BUTTON_A) {
        if (menu->selection == 0) {
            core->level = menu->level;
            core->level_part = 0;
            core->flags |= FRONTEND_REPLAYS_LEVEL;
            RS_setPage(PAGE_LEVEL, 0);
            RS_eventPlay("frontend_select");
        } else {
            core->next_menu = MENU_CAMPAIGN;
            RS_setPage(PAGE_MENU, 0);
            RS_eventPlay("frontend_select");
        }
    }
}

// Main menu: draws the background of the page: its glow and its drawings.
void FrontendCoreImpl::OrthoStateManager::RS_drawBehind(Viewport *viewport)
{
    if (menu) {
        RS_textureViewportDrawGlow(&menu->pictures, viewport, menu->set);
        menu->arcs.RS_draw(menu->set);
    }
}

// Main menu: draws what lies flat in front of the background: the light along a line, the icons, the bars and the slider. While a movie is on, only that.
void FrontendCoreImpl::OrthoStateManager::RS_drawInFront(Viewport *viewport)
{
    if (menu) {
        if (!menu->is_movie_on) {
            RS_frontendPrepareFlatPictures();
            menu->streak.RS_draw();
            menu->icons.RS_draw(menu->models[menu->model_numbers[menu->set]], menu->set);
            for (int i = 0; i < 2; i++)
                menu->bars[i].RS_draw();
            if (menu->slider_opacity != 0.0f)
                RS_drawSlider();
        } else {
            RS_viewportUseFlatProjection(viewport);
            RS_movieShadersDraw(viewport);
            RS_viewportSetProjection(viewport);
        }
    }
}

// Main menu: draws the wheels with letters and the strips with crafts, one for each player.
void FrontendCoreImpl::OrthoStateManager::RS_drawOverTexts()
{
    if (menu) {
        for (int i = 0; i < 2; i++) {
            menu->overlays[i].RS_draw(0, core->texts, menu->overlay_viewports);
            menu->strips[i].RS_draw(menu->set);
        }
    }
}

// Main menu: remembers how many points a player has got, for the page after the level.
void FrontendCoreImpl::OrthoStateManager::RS_setPoints(int player, int points)
{
    versus.points[player] = points;
}

// Main menu: a light runs along the line that was chosen.
void FrontendCoreImpl::OrthoStateManager::RS_startStreak(unsigned char line)
{
    float x;
    float y;

    RS_textImageGetPosition(&core->texts[line], &x, &y);
    y *= 480.0f;
    menu->streak.RS_start(1, y, 0);
}

// Main menu: sets up one of its two pages, 0 or 1: the pointers lead to what belongs to it, and what is changed from now on is changed there.
void FrontendCoreImpl::OrthoStateManager::RS_useSet(int set)
{
    menu->set = set;
    menu->models = menu->model_sets[set];
    menu->text_parts = menu->text_part_sets[set];
    menu->text_leaders = menu->text_leader_sets[set];
    menu->text_matrices = menu->text_matrix_sets[set];
    menu->text_slides = menu->text_slide_sets[set];
    menu->text_x = menu->text_x_sets[set];
    menu->text_columns = menu->text_column_sets[set];
    menu->icons.set = set;
    RS_frontendCoreUseTextSet(core, set);
}

// Starts a timer of the level with the time limit of its rules. Without a limit it takes so long that it never ends.
void FrontendCoreImpl::OrthoStateManager::RS_startTimeLimit(int timer)
{
    if (timer < 64) {
        const VersusSettings *settings = RS_saveGetVersusRules(&current_saved_game, RS_levelHistoryGet(0, 0));

        versus.time_limit_timer = timer;
        if (settings->time_limit != 255) // in minutes; 255: none
            script_timers[timer] = settings->time_limit * 60;
        else
            script_timers[timer] = 1000000000.0f;
        running_script_timers |= 1ULL << timer;
        finished_script_timers &= ~(1ULL << timer);
    }
}

// Sets a number of the level to the target score of its rules.
void FrontendCoreImpl::OrthoStateManager::RS_startTargetScore(int counter)
{
    level_counters[counter & 127] = RS_saveGetVersusRules(&current_saved_game, RS_levelHistoryGet(0, 0))->target_score;
}

namespace FrontendCoreImpl {

// Returns what the light of the main menu's background turns with.
float OrthoStateManager::RS_getTime()
{
    return menu->time;
}

}

// Main menu: another movie comes behind the pages. BUG? What is compared with the movie that is on is the next one, not `movie`, so a movie that is on already
// starts again as well.
void FrontendCoreImpl::OrthoStateManager::RS_setBackgroundMovie(int movie)
{
    if (movie == BACKGROUND_MOVIE_ANY)
        menu->next_background_movie = movie;
    else if (menu->next_background_movie != menu->background_movie)
        menu->next_background_movie = movie;
    else
        return;
    if (menu->background_movie == 255)
        menu->background_movie_delay = 0.0f;
    else
        menu->background_movie_delay = 0.2f;
}
