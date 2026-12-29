#ifndef ARCADE_H
#define ARCADE_H

// The three old arcade games that can be played in this one: their pictures, sound, records and the controller, and the memory for a frame that their lines are in.

#include "math_asm.h"
#include "arcade_picture.h"
#include "common.h"
#include "graphics/display_list.h"
#include "console.h"
#include "main/saved_game.h"
#include "shading/texture_priority.h"
#include "system/thread.h"
#include "math/vector.h"
#include "graphics/viewport.h"

// The numbers of the games. The screens of the first two draw lines, that of the third one has pixels.
enum { ARCADE_STAR_WARS = 0, ARCADE_EMPIRE = 1, ARCADE_JEDI = 2, ARCADE_GAME_COUNT };

// Commands for the graphics chip.
struct DisplayList {
    void *data;
    unsigned int size; // in bytes, a multiple of 32
};

// The pictures of the third game, with two bytes for each pixel.
enum { ARCADE_BUFFER_COUNT = 4, ARCADE_WIDTH = 296, ARCADE_HEIGHT = 240, ARCADE_PICTURE_SIZE = ARCADE_WIDTH * ARCADE_HEIGHT * 2 };

// A place in a FrameMemory: what is given out behind it stays until the mark is removed. The memory has a list of them.
struct FrameMemoryMark {
    FrameMemoryMark *next;
    FrameMemoryMark *previous;
    unsigned char *position; // where the free memory started then
};

// What the arcade games show.
struct ArcadeScreen {
    DisplayList lines[2]; // of the first two games
    void *pixels[ARCADE_BUFFER_COUNT]; // of the third game, which writes to them in turn
    TextureObject textures[ARCADE_BUFFER_COUNT]; // made of them
    int has_new_pixels; // the third game has begun another picture since the last one was drawn
    Vec2 scales[ARCADE_GAME_COUNT]; // of the pictures; 1: as large as the screen
    Vec2 positions[ARCADE_GAME_COUNT]; // how far the pictures are moved from the middle of the screen, to the right and down, as a part of their size
    unsigned int frame_count; // how often RS_arcadeScreenNextPicture was called, for all games
    int next_buffer; // that the third game writes to next
    int shown_buffer; // that is drawn next
    unsigned char unk_e0[0xe8 - 0xe0]; // UNUSED
    FrameMemoryMark mark; // where the display lists begin in the memory for a frame
    TextureViewport *glow; // the lines are drawn into it first; blurred, it lies under the lines
    int has_glow; // always 1
};

// The state of the three games.
struct ArcadeGames {
    ArcadeMachine *machines[ARCADE_GAME_COUNT]; // of each game; 0: it is not on
    int is_ready; // RS_arcadeStart has made what the games share
    float score_delays[2]; // of the first two games, in seconds: when it is over they get the records that were saved
    float next_frame_time; // in seconds, counts down: at 0 the old game plays its next frame
    int frame_count; // how many frames the old games have played
    ArcadeRecords *saved_records; // a copy of the next ones, to see whether they have changed
    ArcadeRecords *records; // in the saved game; can be 0
    float save_delay; // in seconds, counts down after new records; then they are saved
    int is_silent; // the sound is off, because nothing goes on
    int is_paused; // see RS_arcadePause
    float brightness; // the colors of the lines are multiplied with it; always 1
    unsigned char offset; // and this is added to them; always 0
};

// Where the first two games keep their records in the memory of the old machine, which is the second piece that they ask for. The first one has a list of names with
// three letters and one of scores with four bytes; the second one has each name with its score behind it, and all of that twice.
enum { STAR_WARS_SCORES = 654, STAR_WARS_NAMES = 694, EMPIRE_FIRST_RECORDS = 831, EMPIRE_RECORDS = 1284, EMPIRE_RECORD_SIZE = 7 };

enum {
    ARCADE_SAMPLE_COUNT = 32000, // in a second; the ring for each side has as many
    ARCADE_SOUND_DISTANCE = 3200 // so many samples should wait at least, and at most twice as many
};

struct ArcadeSound;

// What the sound library gives back to RS_arcadeSoundStreamCallback for each side.
struct ArcadeSoundChannel {
    ArcadeSound *sound;
    u8 channel;
};

// The sound of the arcade games: a ring of samples for each side, one second long.
struct ArcadeSound {
    unsigned int buffer_size; // of one side, in bytes
    unsigned int sample_count; // how many samples that are
    s16 *buffers[2]; // the samples of the two sides
    volatile int stream_handle; // -1: none
    ArcadeSoundChannel channels[2];
    volatile int is_silent; // the games are paused
    volatile unsigned int read_position; // from here on the samples wait to be played. This and the rest is used by interrupts, too
    volatile unsigned int write_position; // where the next ones go
    volatile s16 last_samples[2]; // of the two sides; they fill the ring while the game is paused
    volatile float frequency; // how fast they are played: a little slower while too few wait, a little faster while there are too many

    void RS_setSilent(int is_silent) { this->is_silent = is_silent; }

    // How many samples wait to be played.
    unsigned int RS_getFilled()
    {
        if (read_position <= write_position)
            return write_position - read_position;
        return sample_count - read_position + write_position;
    }

    // For how many there is room; 0 if none wait and both positions are the same.
    unsigned int RS_getFree()
    {
        if (write_position <= read_position)
            return read_position - write_position;
        return sample_count - write_position + read_position;
    }
};

enum { ARCADE_BLOCK_COUNT = 32 }; // how many pieces of memory are remembered

// A piece of memory that one of the games has asked for.
struct ArcadeBlock {
    void *memory;
    unsigned int size;
};

enum { FRAME_MEMORY_FRAMES = 8 };
#define NO_FRAME_MEMORY 0xffffffff // as the number of a frame

// A ring of memory for what the graphics chip reads in this frame.
struct FrameMemory {
    OSMessageQueue queue; // gets a message when there is enough room again
    void *messages[1];
    volatile unsigned int wanted_size; // somebody waits for so many bytes, or 0
    volatile int needs_whole; // they have to be in one piece; always 1 while somebody waits
    unsigned char *last; // the last piece that was given away
    unsigned char *taken; // what RS_frameMemoryTakeEnd has taken for something else, or 0
    unsigned char *start;
    unsigned char *volatile free_end; // from here on the graphics chip still reads
    unsigned char *volatile free_start;
    unsigned int size; // without what is taken
    unsigned int whole_size;
    FrameMemoryMark *first_mark;
    FrameMemoryMark *last_mark;
    unsigned char *volatile frame_ends[FRAME_MEMORY_FRAMES]; // up to where each frame has used it, in turn
    volatile unsigned char first_frame; // the oldest one that the chip still draws
    volatile unsigned char next_frame;
    unsigned int frame; // what RS_frameMemoryAlloc gives with a piece of it now; memory from another frame isn't there any more

    unsigned char *RS_getEnd() const { return start + size; }

    // How many bytes are free from free_start on in one piece: up to what the chip still reads, or up to the end.
    unsigned int RS_getFree()
    {
        if (free_start >= free_end)
            return RS_getEnd() - free_start;
        return free_end - free_start;
    }

    // The same with the second piece, at the start of the memory, which RS_getFree leaves out.
    unsigned int RS_getAllFree()
    {
        if (free_start >= free_end)
            return RS_getEnd() - free_start + (free_end - start);
        return free_end - free_start;
    }

    // Whether a piece is still there that RS_frameMemoryAlloc gave out with this number.
    bool RS_isCurrent(unsigned int memory_frame) const { return frame == memory_frame; }
};

// For so many frames a shoulder button does not fire after its click (arcade_trigger_click_frames).
enum { TRIGGER_CLICK_FRAMES = 4 };

// A stick that is almost in the middle counts as if it were there.
inline void RS_removeStickDrift(float &value)
{
    if (value > -0.1f && value < 0.1f)
        value = 0.0f;
}

// How far the stick is moved along one axis, from -1 to 1, as an old game wants it: 1 to 255, and 128 is the middle.
inline u8 RS_getStickByte(float value) { return (u8)(RS_clamp(value * 127.0f, -127.0f, 127.0f) + 128.0f); }

extern "C" {

extern FrameMemory *frame_memory;

extern ArcadeGames arcade_games;
extern ArcadeBlock arcade_memory_blocks[ARCADE_BLOCK_COUNT];
extern unsigned int arcade_memory_block_count; // how many of them are used
extern ArcadeScreen arcade_screen;
// The sounds of each game, by their numbers; 0: it has none for this one.
extern const char *arcade_star_wars_sounds[];
extern const char *arcade_empire_sounds[];
extern const char *arcade_jedi_sounds[];
extern int arcade_game; // which of the games is played: ARCADE_...

void *RS_frameMemoryAlloc(FrameMemory *memory, unsigned int size, unsigned int *frame); // waits until there is room; 0 if that can't help
void *RS_frameMemoryTakeEnd(FrameMemory *memory, unsigned int size); // empties it and takes its last part for something else; 0 if it is not that large
void RS_frameMemoryGiveBackEnd(FrameMemory *memory, void *start); // gives that back
void RS_frameMemoryShrinkLast(FrameMemory *memory, const void *start, void *end); // gives back what is behind end of the piece that was allocated last
unsigned int RS_frameMemoryGetFreeSize(const FrameMemory *memory); // how much is free at once
void RS_frameMemorySetMark(FrameMemory *memory, FrameMemoryMark *mark); // sets the mark
void RS_frameMemoryRemoveMark(FrameMemory *memory, FrameMemoryMark *mark); // removes the mark
extern FrameMemoryMark landscape_memory_mark; // before the vertices of the ground
void RS_frameMemoryClear(FrameMemory *memory); // empties it
void RS_frameMemoryOnToken(u16 token); // called when the graphics chip has finished with a frame
unsigned int RS_frameMemoryGetLargestFree(FrameMemory *memory); // how big the biggest piece can be, if RS_frameMemoryAlloc waits for it
// Makes the display list for the lines of a picture.
void RS_arcadeMakeLineCommands(DisplayList *list, const ArcadeMachine *picture, float brightness, int offset);
// Draws the lines. scale can be 0, for 1. is_solid: all are white and cover what is behind them; the game never does that.
void RS_arcadeDrawLines(const DisplayList *list, const Vec2 *scale, const Vec2 *position, int is_solid);
void RS_arcadeDrawPixels(const Vec2 *scale, const Vec2 *position); // draws the picture of the third game

// Draws the picture of one of the three games with the projection of a viewport (0: the one that is set already), or only its lines into the glow.
void RS_arcadeDrawGame(int game, Viewport *viewport, int is_glow);
void RS_arcadePlaySound(int game, int number); // plays a sound of a game, by its number there
void RS_arcadePlayStarWarsSound(int number); // these three do that for one of the games
void RS_arcadePlayEmpireSound(int number);
void RS_arcadePlayJediSound(int number);
void *RS_arcadeAllocMemory(unsigned int size); // these two give a game memory and take it back
void RS_arcadeFreeMemory(void *memory);
void RS_arcadeDraw(Viewport *viewport, int is_glow); // draws the pictures of the games that are on, or only what their glow is made of
void RS_arcadeLoadDisplaySettings(); // where the pictures of the three games are on the screen, and how large
void RS_arcadeScreenInit(); // these two: what the pictures need is made and freed
void RS_arcadeScreenFree();
void RS_arcadeScreenFlushPixels(int game, ArcadeMachine *picture); // the pixels of the third game are written to memory
void RS_arcadeScreenUpdateGlow(float seconds, int is_paused); // the glow flickers
void RS_arcadeStickToSquare(float *x, float *y); // the stick's way, which has eight corners, becomes a square
// These two return whether the first or the second game has new records, which are in the saved game then.
int RS_arcadeUpdateStarWarsRecords();
int RS_arcadeUpdateEmpireRecords();
void RS_arcadeStart(int game, ArcadeRecords *records, int resets_records); // starts one of the games. records: can be 0
void RS_arcadeDrawGlowPass(int view, Viewport *viewport, ViewCamera *camera); // these three are passes of the renderer: first the glow is made,
void RS_arcadeDrawEffectsPass(int view, Viewport *viewport, ViewCamera *camera); // then the effects are drawn,
void RS_arcadeDrawPicturesPass(int view, Viewport *viewport, ViewCamera *camera); // and then the pictures, and the fade over them
int RS_arcadeEnd(); // ends the games; returns whether there are new records
void RS_arcadeCalibrateStick(); // shows the games that are on all positions of the stick, so that they know how far it goes
void RS_arcadeUpdate(float seconds, int is_paused); // the games go on by this time
// These three give the first controller to one of the games.
void RS_arcadeReadStarWarsPad(u8 *stick_y, u8 *stick_x, u8 *button_b, u8 *button_fire, u8 *button_y, u8 *button_x);
void RS_arcadeReadEmpirePad(u8 *stick_y, u8 *stick_x, u8 *button_fire, u8 *button_b, u8 *button_y, u8 *button_x);
void RS_arcadeReadJediPad(u8 *stick_y, u8 *stick_x, u8 *button_b, u8 *button_fire, u8 *button_y, u8 *button_x);

// Counts down after the left and the right shoulder button have clicked; until then they don't fire.
extern u8 arcade_trigger_click_frames[2];

extern ArcadeSound arcade_sound;
void RS_arcadeSoundInit(int game); // starts the sound of the games
void RS_arcadeSoundAddSamples(int game, int count, const s16 *left, const s16 *right); // adds samples to it
unsigned int RS_arcadeSoundStreamCallback(void *buffer_1, unsigned int count_1, void *buffer_2, unsigned int count_2, void *user); // the sound library asks for the next
void RS_arcadeSoundFree(); // ends it
void RS_arcadeSoundMute(); // these two: nothing is heard, and everything again
void RS_arcadeSoundUnmute();

void RS_arcadeScreenMarkFrameMemory(); // these two: before and after the pictures are drawn; about the memory of frame_memory
void RS_arcadeScreenFreeFrameMemory();
void RS_arcadeScreenNextPicture(int game, ArcadeMachine *picture, float brightness, int offset); // the lines of a picture are complete, or the third game begins the next one

}

// The piece of the old machine's memory that has the records of the first two games.
inline u8 *RS_getArcadeRecordMemory() { return (u8 *)arcade_memory_blocks[1].memory; }

#endif
