#include "arcade/arcade.h"
#include "hud/pause.h"
#include "main/profile.h"
#include "main/saved_game.h"
#include "math/vector.h"
#include "math_asm.h"
#include "models/model.h"
#include "objects/object_table.h"
#include "stdlib.h"
#include "system/memory_heap.h"
#include "system/pad.h"
#include "weapons/laser.h"

enum {
    ARCADE_FRAME_SIZE = 16384, // in bytes: the room for the samples of a frame, for one side
    ARCADE_CORNER_CAPACITY = 5000, // so many corners the lines of a picture can have
    ARCADE_STICK_MIDDLE = 128
};

// Where the stick is after so many frames, with count of them for each position: in the middle, at one end, at the other end, and in the middle again.
#define SET_TEST_STICK(machine, frame, count) \
    if (frame < (count)) \
        machine->stick_x = machine->stick_y = ARCADE_STICK_MIDDLE; \
    else if (frame < (count) * 2) \
        machine->stick_x = machine->stick_y = 0; \
    else if (frame < (count) * 3) \
        machine->stick_x = machine->stick_y = 255; \
    else \
        machine->stick_x = machine->stick_y = ARCADE_STICK_MIDDLE

#define ARCADE_LINES_FRAME (33.34f * 0.001f) // a frame of the first two games, in seconds; the one of the third game is half as long
#define ARCADE_PIXELS_FRAME (16.67f * 0.001f)

// The hole around a controller's stick has eight corners, so the stick doesn't reach the corners of a square: on a diagonal it ends at 5/9.
// This pulls its position outwards, the more the further it is from the middle, so that an old game gets the whole square.
void RS_arcadeStickToSquare(float *x, float *y)
{
    float edge = 1.0f; // of the square

    if (*x == 0.0f || *y == 0.0f) {
        *x = RS_clamp(*x, -1.0f, edge);
        *y = RS_clamp(*y, -1.0f, edge);
        return;
    }
    int is_left = *x < 0.0f;
    int is_down = *y < 0.0f;
    *x = RS_abs(*x);
    *y = RS_abs(*y);
    int is_swapped = *y > *x;
    if (is_swapped) {
        float old_x = *x;
        *x = *y;
        *y = old_x;
    }
    // x is the longer one now. How far the edges of the hole and of the square are away in this direction:
    // (1 - 5/9 is a hair less than 4/9: the game has this one.)
    float edge_x = (5.0f / 9.0f) / (*y / *x * (1.0f - 5.0f / 9.0f) + 5.0f / 9.0f);
    float edge_y = (5.0f / 9.0f) / (*x / *y * (5.0f / 9.0f) + (1.0f - 5.0f / 9.0f));
    float hole = RS_sqrt(edge_x * edge_x + edge_y * edge_y);
    float shorter = *y;
    float longer = *x;
    float across = edge / (longer / shorter);
    float square = RS_sqrt(across * across + edge);
    float factor = (square / hole - edge) * powf(RS_sqrt(*x * *x + *y * *y) / hole, edge) + edge;
    *x *= factor;
    *y *= factor;
    if (*x > edge) {
        factor = square / RS_sqrt(*x * *x + *y * *y);
        *x *= factor;
        *y *= factor;
    }
    if (is_swapped) {
        float old_x = *x;
        *x = *y;
        *y = old_x;
    }
    if (is_down)
        *y = -*y;
    if (is_left)
        *x = -*x;
}

// The records of the first arcade game. Half a second after it has started it gets those that were saved. From then on this looks whether the
// game has new ones, and takes them into the saved game: then it returns 1.
int RS_arcadeUpdateStarWarsRecords()
{
    if (!arcade_games.machines[ARCADE_STAR_WARS])
        return 0;
    if (arcade_games.score_delays[ARCADE_STAR_WARS] > 0.0f) {
        arcade_games.score_delays[ARCADE_STAR_WARS] -= 1.0f / 60.0f;
        if (arcade_games.score_delays[ARCADE_STAR_WARS] <= 0.0f && arcade_games.records->has_star_wars) {
            for (int i = 0; i < ARCADE_RECORD_COUNT; i++) {
                RS_getArcadeRecordMemory()[STAR_WARS_NAMES + i * 3] = arcade_games.records->star_wars.names[i][0];
                RS_getArcadeRecordMemory()[STAR_WARS_NAMES + i * 3 + 1] = arcade_games.records->star_wars.names[i][1];
                RS_getArcadeRecordMemory()[STAR_WARS_NAMES + i * 3 + 2] = arcade_games.records->star_wars.names[i][2];
                RS_getArcadeRecordMemory()[STAR_WARS_SCORES + i * 4] = arcade_games.records->star_wars.scores[i][0];
                RS_getArcadeRecordMemory()[STAR_WARS_SCORES + i * 4 + 1] = arcade_games.records->star_wars.scores[i][1];
                RS_getArcadeRecordMemory()[STAR_WARS_SCORES + i * 4 + 2] = arcade_games.records->star_wars.scores[i][2];
                RS_getArcadeRecordMemory()[STAR_WARS_SCORES + i * 4 + 3] = arcade_games.records->star_wars.scores[i][3];
            }
        }
        return 0;
    }
    const u8 *memory = RS_getArcadeRecordMemory();
    ArcadeScores scores;
    for (int i = 0; i < ARCADE_RECORD_COUNT; i++) {
        scores.names[i][0] = memory[STAR_WARS_NAMES + i * 3];
        scores.names[i][1] = memory[STAR_WARS_NAMES + i * 3 + 1];
        scores.names[i][2] = memory[STAR_WARS_NAMES + i * 3 + 2];
        scores.scores[i][0] = memory[STAR_WARS_SCORES + i * 4];
        scores.scores[i][1] = memory[STAR_WARS_SCORES + i * 4 + 1];
        scores.scores[i][2] = memory[STAR_WARS_SCORES + i * 4 + 2];
        scores.scores[i][3] = memory[STAR_WARS_SCORES + i * 4 + 3];
    }
    if (RS_memCompare(&arcade_games.records->star_wars, &scores, sizeof(scores))) {
        RS_memCopy(&arcade_games.records->star_wars, &scores, sizeof(scores));
        arcade_games.records->has_star_wars = 1;
        return 1;
    }
    return 0;
}

// The records of the second arcade game, as RS_arcadeUpdateStarWarsRecords does it for the first one. This game has them twice, and both get those that were saved.
int RS_arcadeUpdateEmpireRecords()
{
    if (!arcade_games.machines[ARCADE_EMPIRE])
        return 0;
    if (arcade_games.score_delays[ARCADE_EMPIRE] > 0.0f) {
        arcade_games.score_delays[ARCADE_EMPIRE] -= 1.0f / 60.0f;
        if (arcade_games.score_delays[ARCADE_EMPIRE] <= 0.0f && arcade_games.records->has_empire) {
            for (int i = 0; i < ARCADE_RECORD_COUNT; i++) {
                RS_getArcadeRecordMemory()[EMPIRE_FIRST_RECORDS + i * EMPIRE_RECORD_SIZE] = arcade_games.records->empire.names[i][0];
                RS_getArcadeRecordMemory()[EMPIRE_FIRST_RECORDS + i * EMPIRE_RECORD_SIZE + 1] = arcade_games.records->empire.names[i][1];
                RS_getArcadeRecordMemory()[EMPIRE_FIRST_RECORDS + i * EMPIRE_RECORD_SIZE + 2] = arcade_games.records->empire.names[i][2];
                RS_getArcadeRecordMemory()[EMPIRE_FIRST_RECORDS + i * EMPIRE_RECORD_SIZE + 3] = arcade_games.records->empire.scores[i][0];
                RS_getArcadeRecordMemory()[EMPIRE_FIRST_RECORDS + i * EMPIRE_RECORD_SIZE + 4] = arcade_games.records->empire.scores[i][1];
                RS_getArcadeRecordMemory()[EMPIRE_FIRST_RECORDS + i * EMPIRE_RECORD_SIZE + 5] = arcade_games.records->empire.scores[i][2];
                RS_getArcadeRecordMemory()[EMPIRE_FIRST_RECORDS + i * EMPIRE_RECORD_SIZE + 6] = arcade_games.records->empire.scores[i][3];
                RS_getArcadeRecordMemory()[EMPIRE_RECORDS + i * EMPIRE_RECORD_SIZE] = arcade_games.records->empire.names[i][0];
                RS_getArcadeRecordMemory()[EMPIRE_RECORDS + i * EMPIRE_RECORD_SIZE + 1] = arcade_games.records->empire.names[i][1];
                RS_getArcadeRecordMemory()[EMPIRE_RECORDS + i * EMPIRE_RECORD_SIZE + 2] = arcade_games.records->empire.names[i][2];
                RS_getArcadeRecordMemory()[EMPIRE_RECORDS + i * EMPIRE_RECORD_SIZE + 3] = arcade_games.records->empire.scores[i][0];
                RS_getArcadeRecordMemory()[EMPIRE_RECORDS + i * EMPIRE_RECORD_SIZE + 4] = arcade_games.records->empire.scores[i][1];
                RS_getArcadeRecordMemory()[EMPIRE_RECORDS + i * EMPIRE_RECORD_SIZE + 5] = arcade_games.records->empire.scores[i][2];
                RS_getArcadeRecordMemory()[EMPIRE_RECORDS + i * EMPIRE_RECORD_SIZE + 6] = arcade_games.records->empire.scores[i][3];
            }
        }
        return 0;
    }
    const u8 *memory = RS_getArcadeRecordMemory();
    ArcadeScores scores;
    for (int i = 0; i < ARCADE_RECORD_COUNT; i++) {
        scores.names[i][0] = memory[EMPIRE_RECORDS + i * EMPIRE_RECORD_SIZE];
        scores.names[i][1] = memory[EMPIRE_RECORDS + i * EMPIRE_RECORD_SIZE + 1];
        scores.names[i][2] = memory[EMPIRE_RECORDS + i * EMPIRE_RECORD_SIZE + 2];
        scores.scores[i][0] = memory[EMPIRE_RECORDS + i * EMPIRE_RECORD_SIZE + 3];
        scores.scores[i][1] = memory[EMPIRE_RECORDS + i * EMPIRE_RECORD_SIZE + 4];
        scores.scores[i][2] = memory[EMPIRE_RECORDS + i * EMPIRE_RECORD_SIZE + 5];
        scores.scores[i][3] = memory[EMPIRE_RECORDS + i * EMPIRE_RECORD_SIZE + 6];
    }
    if (RS_memCompare(&arcade_games.records->empire, &scores, sizeof(scores))) {
        RS_memCopy(&arcade_games.records->empire, &scores, sizeof(scores));
        arcade_games.records->has_empire = 1;
        return 1;
    }
    return 0;
}

// Sets what only the two games need that draw lines: the corners of their pictures go from 0 to 1, and there is room for them.
inline void RS_prepareLines(ArcadeMachine *machine)
{
    machine->picture_width = 1.0f;
    machine->picture_height = 1.0f;
    machine->corner_capacity = ARCADE_CORNER_CAPACITY;
    machine->corners = (ArcadeCorner *)RS_memAlloc(ARCADE_CORNER_CAPACITY * sizeof(ArcadeCorner), 0);
}

// Sets what all three games need: memory, room for the samples of a frame, and the stick in the middle.
inline void RS_setUpMachine(ArcadeMachine *machine)
{
    arcade_memory_block_count = 0;
    RS_memClear(machine, sizeof(ArcadeMachine));
    machine->allocate = RS_arcadeAllocMemory;
    machine->release = RS_arcadeFreeMemory;
    machine->sample_rate = ARCADE_SAMPLE_COUNT;
    machine->left_samples = (s16 *)RS_memAlloc(ARCADE_FRAME_SIZE, 0);
    machine->right_samples = (s16 *)RS_memAlloc(ARCADE_FRAME_SIZE, 0);
    machine->stick_x = ARCADE_STICK_MIDDLE;
    machine->stick_y = ARCADE_STICK_MIDDLE;
}

// Starts one of the arcade games: makes what the library needs that plays the part of the old machine, finds the game's files, and lets it run a while.
// resets_records: those that were saved are deleted.
void RS_arcadeStart(int game, ArcadeRecords *records, int resets_records)
{
    char path[128];

    if (!arcade_games.is_ready) {
        RS_memClear(&arcade_games, sizeof(arcade_games));
        arcade_games.is_ready = 1;
        arcade_games.brightness = 1.0f;
        arcade_games.offset = 0;
        RS_padSetRaw(1);
        RS_arcadeScreenInit();
    }
    arcade_games.next_frame_time = 0.0f;
    arcade_games.score_delays[ARCADE_STAR_WARS] = 0.5f;
    arcade_games.score_delays[ARCADE_EMPIRE] = 0.5f;
    RS_arcadeSoundInit(game);
    arcade_games.records = records;
    if (records) {
        if (!arcade_games.saved_records)
            arcade_games.saved_records = (ArcadeRecords *)RS_memAlloc(sizeof(ArcadeRecords), 0);
        if (resets_records)
            RS_memClear(arcade_games.records, sizeof(ArcadeRecords));
        RS_memCopy(arcade_games.saved_records, arcade_games.records, sizeof(ArcadeRecords));
    }
    arcade_games.save_delay = 0.0f;
    switch (game) {
    case ARCADE_STAR_WARS: {
        ArcadeMachine *machine = (ArcadeMachine *)RS_memAlloc(sizeof(ArcadeMachine), 0);
        arcade_games.machines[ARCADE_STAR_WARS] = machine;
        RS_setUpMachine(machine);
        machine->play_sound = RS_arcadePlayStarWarsSound;
        RS_prepareLines(machine);
        machine->has_no_memory = 1;
        const char *folder = "arcadeSW";
        unsigned int size; // UNUSED: never read
        for (long i = 0; i < ARCADE_FILE_COUNT; i++) {
            sprintf(path, "extra/%s/%02ld", folder, i);
            machine->files[i] = RS_packagesFindFile(path, &size);
            if (!machine->files[i])
                break;
        }
        fn_7F61628C(arcade_games.machines[ARCADE_STAR_WARS]);
        break;
    }
    case ARCADE_EMPIRE: {
        ArcadeMachine *machine = (ArcadeMachine *)RS_memAlloc(sizeof(ArcadeMachine), 0);
        arcade_games.machines[ARCADE_EMPIRE] = machine;
        RS_setUpMachine(machine);
        machine->play_sound = RS_arcadePlayEmpireSound;
        RS_prepareLines(machine);
        machine->has_no_memory = 1;
        const char *folder = "arcadeESB";
        unsigned int size; // UNUSED: never read
        for (long i = 0; i < ARCADE_FILE_COUNT; i++) {
            sprintf(path, "extra/%s/%02ld", folder, i);
            machine->files[i] = RS_packagesFindFile(path, &size);
            if (!machine->files[i])
                break;
        }
        fn_7F6178AC(arcade_games.machines[ARCADE_EMPIRE]);
        break;
    }
    case ARCADE_JEDI: {
        ArcadeMachine *machine = (ArcadeMachine *)RS_memAlloc(sizeof(ArcadeMachine), 0);
        arcade_games.machines[ARCADE_JEDI] = machine;
        const ArcadeRecords *saved = arcade_games.records;
        RS_setUpMachine(machine);
        machine->play_sound = RS_arcadePlayJediSound;
        machine->row_size = ARCADE_WIDTH * 4;
        if (!saved || !saved->has_jedi) {
            machine->has_no_memory = 1;
        } else {
            RS_memCopy(machine->memory, saved->jedi_memory, sizeof(machine->memory));
            machine->has_no_memory = 0;
        }
        const char *folder = "arcadeJEDI";
        unsigned int size; // UNUSED: never read
        for (long i = 0; i < ARCADE_FILE_COUNT; i++) {
            sprintf(path, "extra/%s/%02ld", folder, i);
            machine->files[i] = RS_packagesFindFile(path, &size);
            if (!machine->files[i])
                break;
        }
        fn_7F619070(arcade_games.machines[ARCADE_JEDI]);
        break;
    }
    }
    RS_arcadeCalibrateStick();
}

// Frees the samples and the corners of a game.
inline void RS_freeArcadeMachine(ArcadeMachine *machine)
{
    RS_memFree(machine->left_samples);
    RS_memFree(machine->right_samples);
    RS_memFree(machine->corners);
}

// Ends the arcade games: frees what each of them has, and returns whether the records are others than at the start, so that they have to be saved.
int RS_arcadeEnd()
{
    int have_changed = 0;

    if (arcade_games.machines[ARCADE_STAR_WARS]) {
        fn_7F6167DC(arcade_games.machines[ARCADE_STAR_WARS]);
        RS_freeArcadeMachine(arcade_games.machines[ARCADE_STAR_WARS]);
        RS_memFree(arcade_games.machines[ARCADE_STAR_WARS]);
    }
    if (arcade_games.machines[ARCADE_EMPIRE]) {
        fn_7F617E24(arcade_games.machines[ARCADE_EMPIRE]);
        RS_freeArcadeMachine(arcade_games.machines[ARCADE_EMPIRE]);
        RS_memFree(arcade_games.machines[ARCADE_EMPIRE]);
    }
    if (arcade_games.machines[ARCADE_JEDI]) {
        fn_7F619620(arcade_games.machines[ARCADE_JEDI]);
        if (arcade_games.records) {
            RS_memCopy(arcade_games.records->jedi_memory, arcade_games.machines[ARCADE_JEDI]->memory, sizeof(arcade_games.machines[ARCADE_JEDI]->memory));
            arcade_games.records->has_jedi = 1;
        }
        RS_freeArcadeMachine(arcade_games.machines[ARCADE_JEDI]);
        RS_memFree(arcade_games.machines[ARCADE_JEDI]);
    }
    RS_arcadeSoundFree();
    RS_arcadeScreenFree();
    if (arcade_games.records && RS_memCompare(arcade_games.records, arcade_games.saved_records, sizeof(ArcadeRecords)))
        have_changed = 1;
    RS_memFree(arcade_games.saved_records);
    RS_memClear(&arcade_games, sizeof(arcade_games));
    RS_padSetRaw(0);
    return have_changed;
}

// Lets the arcade games that are on run for a while, silent and with nothing to draw, and moves the stick from the middle to one end and to the
// other: the old games find out by themselves how far their stick goes.
void RS_arcadeCalibrateStick()
{
    if (arcade_games.machines[ARCADE_STAR_WARS]) {
        ArcadeCorner *corners = arcade_games.machines[ARCADE_STAR_WARS]->corners;
        unsigned int capacity = arcade_games.machines[ARCADE_STAR_WARS]->corner_capacity;
        void (*play_sound)(int number) = arcade_games.machines[ARCADE_STAR_WARS]->play_sound;
        arcade_games.machines[ARCADE_STAR_WARS]->corners = 0;
        arcade_games.machines[ARCADE_STAR_WARS]->corner_capacity = 0;
        arcade_games.machines[ARCADE_STAR_WARS]->play_sound = 0;
        arcade_games.machines[ARCADE_STAR_WARS]->buttons[0] = arcade_games.machines[ARCADE_STAR_WARS]->buttons[1] = arcade_games.machines[ARCADE_STAR_WARS]->buttons[2]
            = arcade_games.machines[ARCADE_STAR_WARS]->buttons[3] = 0;
        for (unsigned int i = 0; i < 170 * 3; i++) {
            SET_TEST_STICK(arcade_games.machines[ARCADE_STAR_WARS], i, 170);
            fn_7F616498(arcade_games.machines[ARCADE_STAR_WARS]);
        }
        arcade_games.machines[ARCADE_STAR_WARS]->sample_count = 0;
        arcade_games.machines[ARCADE_STAR_WARS]->corner_count = 0;
        arcade_games.machines[ARCADE_STAR_WARS]->corners = corners;
        arcade_games.machines[ARCADE_STAR_WARS]->corner_capacity = capacity;
        arcade_games.machines[ARCADE_STAR_WARS]->play_sound = play_sound;
    }
    if (arcade_games.machines[ARCADE_EMPIRE]) {
        ArcadeCorner *corners = arcade_games.machines[ARCADE_EMPIRE]->corners;
        unsigned int capacity = arcade_games.machines[ARCADE_EMPIRE]->corner_capacity;
        void (*play_sound)(int number) = arcade_games.machines[ARCADE_EMPIRE]->play_sound;
        arcade_games.machines[ARCADE_EMPIRE]->corners = 0;
        arcade_games.machines[ARCADE_EMPIRE]->corner_capacity = 0;
        arcade_games.machines[ARCADE_EMPIRE]->play_sound = 0;
        arcade_games.machines[ARCADE_EMPIRE]->buttons[0] = arcade_games.machines[ARCADE_EMPIRE]->buttons[1] = arcade_games.machines[ARCADE_EMPIRE]->buttons[2]
            = arcade_games.machines[ARCADE_EMPIRE]->buttons[3] = 0;
        for (unsigned int i = 0; i < 170 * 3; i++) {
            SET_TEST_STICK(arcade_games.machines[ARCADE_EMPIRE], i, 170);
            fn_7F617AE0(arcade_games.machines[ARCADE_EMPIRE]);
        }
        arcade_games.machines[ARCADE_EMPIRE]->sample_count = 0;
        arcade_games.machines[ARCADE_EMPIRE]->corner_count = 0;
        arcade_games.machines[ARCADE_EMPIRE]->corners = corners;
        arcade_games.machines[ARCADE_EMPIRE]->corner_capacity = capacity;
        arcade_games.machines[ARCADE_EMPIRE]->play_sound = play_sound;
    }
    if (arcade_games.machines[ARCADE_JEDI]) {
        void *pixels = arcade_games.machines[ARCADE_JEDI]->pixels;
        void (*play_sound)(int number) = arcade_games.machines[ARCADE_JEDI]->play_sound;
        arcade_games.machines[ARCADE_JEDI]->pixels = 0;
        arcade_games.machines[ARCADE_JEDI]->play_sound = 0;
        arcade_games.machines[ARCADE_JEDI]->buttons[0] = arcade_games.machines[ARCADE_JEDI]->buttons[1] = arcade_games.machines[ARCADE_JEDI]->buttons[2]
            = arcade_games.machines[ARCADE_JEDI]->buttons[3] = 0;
        for (unsigned int i = 0; i < 2150; i++) { // so many rounds until the game itself begins
            SET_TEST_STICK(arcade_games.machines[ARCADE_JEDI], i, 160);
            fn_7F619378(arcade_games.machines[ARCADE_JEDI]);
        }
        arcade_games.machines[ARCADE_JEDI]->sample_count = 0;
        arcade_games.machines[ARCADE_JEDI]->pixels = pixels;
        arcade_games.machines[ARCADE_JEDI]->play_sound = play_sound;
    }
}

// The third game keeps its records by itself; they are new if anything of its memory has changed.
inline int RS_updateJediRecords()
{
    if (!arcade_games.machines[ARCADE_JEDI]
        || !RS_memCompare(arcade_games.records->jedi_memory, arcade_games.machines[ARCADE_JEDI]->memory, sizeof(arcade_games.machines[ARCADE_JEDI]->memory)))
        return 0;
    RS_memCopy(arcade_games.records->jedi_memory, arcade_games.machines[ARCADE_JEDI]->memory, sizeof(arcade_games.machines[ARCADE_JEDI]->memory));
    arcade_games.records->has_jedi = 1;
    return 1;
}

// What the arcade games do in each frame of this game: they get the controller, run as many of their own frames as belong to the time that has
// passed, and their sound goes on. New records are taken into the saved game, which is written to the memory card five seconds after the last one.
void RS_arcadeUpdate(float seconds, int is_paused)
{
    if (is_paused || seconds == 0.0f || arcade_games.is_paused) {
        if (!arcade_games.is_silent)
            RS_arcadeSoundMute();
        arcade_games.is_silent = 1;
    } else {
        if (arcade_games.is_silent) {
            RS_arcadeSoundUnmute();
            arcade_games.is_silent = 0;
        }
        if (arcade_games.machines[ARCADE_STAR_WARS]) {
            RS_arcadeReadStarWarsPad(&arcade_games.machines[ARCADE_STAR_WARS]->stick_y, &arcade_games.machines[ARCADE_STAR_WARS]->stick_x, &arcade_games.machines[ARCADE_STAR_WARS]->buttons[0],
                        &arcade_games.machines[ARCADE_STAR_WARS]->buttons[1], &arcade_games.machines[ARCADE_STAR_WARS]->buttons[2], &arcade_games.machines[ARCADE_STAR_WARS]->buttons[3]);
            while (arcade_games.next_frame_time <= 0.0f) {
                unsigned int old_count = arcade_games.machines[ARCADE_STAR_WARS]->corner_count;
                fn_7F616498(arcade_games.machines[ARCADE_STAR_WARS]);
                if (!arcade_games.machines[ARCADE_STAR_WARS]->corner_count) // nothing new: the last picture stays
                    arcade_games.machines[ARCADE_STAR_WARS]->corner_count = old_count;
                RS_arcadeSoundAddSamples(ARCADE_STAR_WARS, arcade_games.machines[ARCADE_STAR_WARS]->sample_count, arcade_games.machines[ARCADE_STAR_WARS]->left_samples,
                            arcade_games.machines[ARCADE_STAR_WARS]->right_samples);
                arcade_games.next_frame_time += ARCADE_LINES_FRAME;
                arcade_games.frame_count++;
            }
        }
        if (arcade_games.machines[ARCADE_EMPIRE]) {
            RS_arcadeReadEmpirePad(&arcade_games.machines[ARCADE_EMPIRE]->stick_y, &arcade_games.machines[ARCADE_EMPIRE]->stick_x, &arcade_games.machines[ARCADE_EMPIRE]->buttons[0],
                        &arcade_games.machines[ARCADE_EMPIRE]->buttons[1], &arcade_games.machines[ARCADE_EMPIRE]->buttons[2], &arcade_games.machines[ARCADE_EMPIRE]->buttons[3]);
            while (arcade_games.next_frame_time <= 0.0f) {
                unsigned int old_count = arcade_games.machines[ARCADE_EMPIRE]->corner_count;
                fn_7F617AE0(arcade_games.machines[ARCADE_EMPIRE]);
                if (!arcade_games.machines[ARCADE_EMPIRE]->corner_count)
                    arcade_games.machines[ARCADE_EMPIRE]->corner_count = old_count;
                RS_arcadeSoundAddSamples(ARCADE_EMPIRE, arcade_games.machines[ARCADE_EMPIRE]->sample_count, arcade_games.machines[ARCADE_EMPIRE]->left_samples,
                            arcade_games.machines[ARCADE_EMPIRE]->right_samples);
                arcade_games.next_frame_time += ARCADE_LINES_FRAME;
                arcade_games.frame_count++;
            }
        }
        if (arcade_games.machines[ARCADE_JEDI]) {
            RS_arcadeReadJediPad(&arcade_games.machines[ARCADE_JEDI]->stick_y, &arcade_games.machines[ARCADE_JEDI]->stick_x, &arcade_games.machines[ARCADE_JEDI]->buttons[0],
                        &arcade_games.machines[ARCADE_JEDI]->buttons[1], &arcade_games.machines[ARCADE_JEDI]->buttons[2], &arcade_games.machines[ARCADE_JEDI]->buttons[3]);
            while (arcade_games.next_frame_time <= 0.0f) {
                RS_arcadeScreenNextPicture(ARCADE_JEDI, arcade_games.machines[ARCADE_JEDI], arcade_games.brightness, arcade_games.offset);
                fn_7F619378(arcade_games.machines[ARCADE_JEDI]);
                RS_arcadeScreenFlushPixels(ARCADE_JEDI, arcade_games.machines[ARCADE_JEDI]);
                RS_arcadeSoundAddSamples(ARCADE_JEDI, arcade_games.machines[ARCADE_JEDI]->sample_count, arcade_games.machines[ARCADE_JEDI]->left_samples,
                            arcade_games.machines[ARCADE_JEDI]->right_samples);
                arcade_games.next_frame_time += ARCADE_PIXELS_FRAME;
                arcade_games.frame_count++;
            }
        }
        arcade_games.next_frame_time -= seconds;
        if (arcade_games.records) {
            int have_changed = 0;
            if (RS_arcadeUpdateStarWarsRecords())
                have_changed = 1;
            if (RS_arcadeUpdateEmpireRecords())
                have_changed = 1;
            if (RS_updateJediRecords())
                have_changed = 1;
            if (have_changed)
                arcade_games.save_delay = 5.0f;
            if (arcade_games.save_delay > 0.0f) {
                arcade_games.save_delay -= seconds;
                if (arcade_games.save_delay <= 0.0f) {
                    if (arcade_games.machines[ARCADE_JEDI]) {
                        RS_memCopy(arcade_games.records->jedi_memory, arcade_games.machines[ARCADE_JEDI]->memory,
                                    sizeof(arcade_games.machines[ARCADE_JEDI]->memory));
                        arcade_games.records->has_jedi = 1;
                    }
                    current_saved_game.is_changed = 1;
                    RS_saveWrite(&current_saved_game);
                }
            }
        }
    }
    RS_arcadeScreenUpdateGlow(seconds, is_paused);
}

// Whether A is down, or a shoulder button is pressed at least halfway and has not just clicked.
inline bool RS_isFireDown(const Pad *pad)
{
    return pad->buttons & PAD_BUTTON_A || (!arcade_trigger_click_frames[0] && pad->trigger_left > 0.5f)
        || (!arcade_trigger_click_frames[1] && pad->trigger_right > 0.5f);
}

// Makes a copy of a controller, whose stick reaches the corners of a square.
inline void RS_squareStick(Pad *corrected, const Pad *pad)
{
    *corrected = *pad;
    RS_removeStickDrift(corrected->stick_x);
    RS_removeStickDrift(corrected->stick_y);
    RS_arcadeStickToSquare(&corrected->stick_x, &corrected->stick_y);
}

// A shoulder button clicks at its end.
inline void RS_findClicks(const Pad *pad)
{
    if (pad->new_buttons & PAD_TRIGGER_L)
        arcade_trigger_click_frames[0] = TRIGGER_CLICK_FRAMES;
    if (pad->new_buttons & PAD_TRIGGER_R)
        arcade_trigger_click_frames[1] = TRIGGER_CLICK_FRAMES;
}

// Gives the first controller to the first arcade game: the stick as two numbers from 1 to 255, and which buttons are down. A shoulder button that is
// pressed halfway fires like A. When it clicks at its end this counts for nothing in the next few frames, so that the old game sees a new shot.
void RS_arcadeReadStarWarsPad(u8 *stick_y, u8 *stick_x, u8 *button_b, u8 *button_fire, u8 *button_y, u8 *button_x)
{
    const Pad *pad = RS_padGet(0);
    arcade_trigger_click_frames[0] = arcade_trigger_click_frames[0] ? arcade_trigger_click_frames[0] - 1 : 0;
    arcade_trigger_click_frames[1] = arcade_trigger_click_frames[1] ? arcade_trigger_click_frames[1] - 1 : 0;
    if (!pad->is_connected || !pad->is_status_valid)
        return;
    Pad copy;
    RS_squareStick(&copy, pad);
    pad = &copy;
    RS_findClicks(pad);
    *stick_y = RS_getStickByte(pad->stick_y);
    *stick_x = RS_getStickByte(copy.stick_x);
    *button_b = (pad->buttons & PAD_BUTTON_B) != 0;
    *button_fire = RS_isFireDown(pad);
    *button_y = (pad->buttons & PAD_BUTTON_Y) != 0;
    *button_x = (pad->buttons & PAD_BUTTON_X) != 0;
}

// RS_arcadeReadStarWarsPad for the second game, which takes the two main buttons the other way round.
void RS_arcadeReadEmpirePad(u8 *stick_y, u8 *stick_x, u8 *button_fire, u8 *button_b, u8 *button_y, u8 *button_x)
{
    const Pad *pad = RS_padGet(0);
    arcade_trigger_click_frames[0] = arcade_trigger_click_frames[0] ? arcade_trigger_click_frames[0] - 1 : 0;
    arcade_trigger_click_frames[1] = arcade_trigger_click_frames[1] ? arcade_trigger_click_frames[1] - 1 : 0;
    if (!pad->is_connected || !pad->is_status_valid)
        return;
    Pad copy;
    RS_squareStick(&copy, pad);
    pad = &copy;
    RS_findClicks(pad);
    *stick_y = RS_getStickByte(pad->stick_y);
    *stick_x = RS_getStickByte(copy.stick_x);
    *button_fire = RS_isFireDown(pad);
    *button_b = (pad->buttons & PAD_BUTTON_B) != 0;
    *button_y = (pad->buttons & PAD_BUTTON_Y) != 0;
    *button_x = (pad->buttons & PAD_BUTTON_X) != 0;
}

// RS_arcadeReadStarWarsPad for the third game, which takes the buttons in the same order.
void RS_arcadeReadJediPad(u8 *stick_y, u8 *stick_x, u8 *button_b, u8 *button_fire, u8 *button_y, u8 *button_x)
{
    const Pad *pad = RS_padGet(0);
    arcade_trigger_click_frames[0] = arcade_trigger_click_frames[0] ? arcade_trigger_click_frames[0] - 1 : 0;
    arcade_trigger_click_frames[1] = arcade_trigger_click_frames[1] ? arcade_trigger_click_frames[1] - 1 : 0;
    if (!pad->is_connected || !pad->is_status_valid)
        return;
    Pad copy;
    RS_squareStick(&copy, pad);
    pad = &copy;
    RS_findClicks(pad);
    *stick_y = RS_getStickByte(pad->stick_y);
    *stick_x = RS_getStickByte(copy.stick_x);
    *button_b = (pad->buttons & PAD_BUTTON_B) != 0;
    *button_fire = RS_isFireDown(pad);
    *button_y = (pad->buttons & PAD_BUTTON_Y) != 0;
    *button_x = (pad->buttons & PAD_BUTTON_X) != 0;
}

// Allocates memory for one of the arcade games, fills it with 255 and remembers it: RS_getArcadeRecordMemory finds the records in the second piece.
void *RS_arcadeAllocMemory(unsigned int size)
{
    void *memory = RS_memAlloc(size, MEMORY_FLAG_PHYSICAL | MEMORY_FLAG_UNUSED_4 | MEMORY_FLAG_FLUSH);

    RS_memSet(memory, 255, size);
    if (arcade_memory_block_count < ARCADE_BLOCK_COUNT) {
        arcade_memory_blocks[arcade_memory_block_count].memory = memory;
        arcade_memory_blocks[arcade_memory_block_count].size = size;
        arcade_memory_block_count++;
    }
    return memory;
}

// Frees memory of one of the arcade games and forgets it.
void RS_arcadeFreeMemory(void *memory)
{
    RS_memFree(memory);
    for (unsigned int i = 0; i < arcade_memory_block_count; i++) {
        if (arcade_memory_blocks[i].memory == memory) {
            for (; i < arcade_memory_block_count - 1; i++)
                arcade_memory_blocks[i] = arcade_memory_blocks[i + 1];
            arcade_memory_block_count--;
            break;
        }
    }
}

// Plays a sound of the first arcade game.
void RS_arcadePlayStarWarsSound(int number)
{
    RS_arcadePlaySound(ARCADE_STAR_WARS, number);
}

// Plays a sound of the second arcade game.
void RS_arcadePlayEmpireSound(int number)
{
    RS_arcadePlaySound(ARCADE_EMPIRE, number);
}

// Plays a sound of the third arcade game.
void RS_arcadePlayJediSound(int number)
{
    RS_arcadePlaySound(ARCADE_JEDI, number);
}

// The records of the arcade games get their first values: all are 0.
void RS_arcadeResetRecords(ArcadeRecords *records)
{
    RS_memClear(records, sizeof(*records));
}

// An arcade game stops, because the pause screen comes.
void RS_arcadePause()
{
    arcade_games.is_paused = 1;
}

// An arcade game goes on after the pause screen.
void RS_arcadeResume()
{
    arcade_games.is_paused = 0;
}

// Draws the pictures of the arcade games that are on. It is called with is_glow first: then the display lists of those with lines are made, too. The second call frees
// their memory.
void RS_arcadeDraw(Viewport *viewport, int is_glow)
{
    if (is_glow) {
        RS_arcadeScreenMarkFrameMemory();
        RS_arcadeScreenNextPicture(ARCADE_STAR_WARS, arcade_games.machines[ARCADE_STAR_WARS], arcade_games.brightness, arcade_games.offset);
        RS_arcadeScreenNextPicture(ARCADE_EMPIRE, arcade_games.machines[ARCADE_EMPIRE], arcade_games.brightness, arcade_games.offset);
    }
    if (arcade_games.machines[ARCADE_STAR_WARS])
        RS_arcadeDrawGame(ARCADE_STAR_WARS, viewport, is_glow);
    if (arcade_games.machines[ARCADE_EMPIRE])
        RS_arcadeDrawGame(ARCADE_EMPIRE, viewport, is_glow);
    if (!is_glow) {
        if (arcade_games.machines[ARCADE_JEDI])
            RS_arcadeDrawGame(ARCADE_JEDI, viewport, 0);
        RS_arcadeScreenFreeFrameMemory();
    }
}
