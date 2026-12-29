#ifndef PAUSE_H
#define PAUSE_H

// The screen that is shown while the game is paused; it is also used for the movies that a level's script shows.

#include "data/data_manager.h"
#include "graphics/image.h"
#include "shading/movie_screen.h" // for the movies in the background
#include "shading/texture_priority.h"
#include "graphics/view.h"

// The lines of the menus. Their texts start with PauseMenu/.
enum {
    PAUSE_ITEM_OBJECTIVES = 0, // Main/Objectives
    PAUSE_ITEM_PAUSED = 1, // Main/Paused
    PAUSE_ITEM_CONTINUE = 2, // Main/Continue
    PAUSE_ITEM_ABORT = 3, // Main/Abort
    PAUSE_ITEM_ABORT_TRAINING = 4, // Main/AbortTraining
    PAUSE_ITEM_ARCADE_END = 5, // Arcade/endGame
    PAUSE_ITEM_GAME_SETTINGS = 6, // Main/gSettings
    PAUSE_ITEM_SOUND_SETTINGS = 7, // Main/sSettings
    PAUSE_ITEM_COCKPIT_ON = 8, // Game/ckpOn; after each of these comes the same for off
    PAUSE_ITEM_ENEMY_CAMERA_ON = 10, // Game/enCamOn
    PAUSE_ITEM_AUTO_ROLL_ON = 12, // Game/aRollOn
    PAUSE_ITEM_AUTO_LEVEL_ON = 14, // Game/aLevelOn
    PAUSE_ITEM_CROSSHAIR_ON = 16, // Game/crossOn
    PAUSE_ITEM_RUMBLE_ON = 18, // Game/rumbleOn
    PAUSE_ITEM_GAME_BACK = 20, // Game/Back
    PAUSE_ITEM_MUSIC_VOLUME = 21, // Sound/musVolume
    PAUSE_ITEM_EFFECT_VOLUME = 22, // Sound/sfxVolume
    PAUSE_ITEM_SPEECH_VOLUME = 23, // Sound/speechVolume
    PAUSE_ITEM_MONO = 24, // Sound/Mono; the next one is Sound/Stereo
    PAUSE_ITEM_SOUND_BACK = 26, // Sound/Back
    PAUSE_ITEM_ARCADE_VOLUME = 27, // Arcade/soundVolume; these belong to the menus of the arcade games
    PAUSE_ITEM_ARCADE_MONO = 28, // Sound/Mono
    PAUSE_ITEM_ARCADE_SOUND_BACK = 30, // Sound/Back
    PAUSE_ITEM_ARCADE_SOUND = 31, // Main/sSettings
    PAUSE_ITEM_SURE_ABORT = 32, // Abort/Abort; the question
    PAUSE_ITEM_SURE_ABORT_TRAINING = 33, // Abort/AbortTraining
    PAUSE_ITEM_SURE_ARCADE_END = 34, // Arcade/endGame
    PAUSE_ITEM_SURE = 35, // Abort/Sure
    PAUSE_ITEM_YES = 36, // Abort/yes
    PAUSE_ITEM_NO = 37, // Abort/no
    PAUSE_ITEM_COUNT = 38
};

// How a line looks.
struct PauseItem {
    float x; // from 0 to 1 over the whole screen
    float y;
    float size; // not read: that of the text itself is used
    int unk_c; // UNUSED: 2 in all of them
    const Color *color;
    const char *name; // of its text
    TextImage *image; // or 0 while it is not shown
};

// A line of a menu. It can have several texts, of which one is shown: see RS_pauseGetShownItem. PAUSE_ITEM_COUNT comes after the last line.
struct PauseMenuLine {
    int can_be_chosen;
    unsigned char last_item; // the number of the last one in items
    int items[3]; // PAUSE_ITEM_...
};

enum { PAUSE_OBJECTIVE_COUNT = 15, PAUSE_MOVIE_COUNT = 4 };

// A movie that a script shows on the whole screen. Several can wait for their turn.
struct PauseMovie {
    char name[0x40];
    void *start_script; // runs when the movies start; or 0
    void *end_script; // runs when the screen closes; or 0
};

struct PauseScreen {
    int is_forbidden; // it can't be opened while this is set
    int is_open;
    int is_opening;
    int has_picture; // while it opens: what is needed for it is there
    int wants_picture; // of the game, to be shown behind it: it is still to be made from the frame that is shown
    int is_leaving; // it was closed, and ends as soon as its movie is gone
    int is_closing; // the game appears again
    int unk_1c; // while this is set only the movie and the texts are drawn, as with is_script_movie; the game only sets it to 0
    float fade; // 0: only the game, 1: only the screen
    unsigned char is_fade_black; // the game fades completely: for the movies of a script
    unsigned char unk_25[0x28 - 0x25];
    int is_script_movie; // it shows the movies of a script, and no menu
    int is_next_waiting; // the next movie starts as soon as the last one is closed
    int wants_movie; // it is started when there is room for it
    int is_movie_new; // never seen before, so it can't be skipped; only for the movies of a script
    float movie_time; // in seconds
    int movie_count;
    PauseMovie movies[PAUSE_MOVIE_COUNT]; // the first one plays; the pause screen itself uses only its name
    const PauseMenuLine *menu; // that is open, or 0
    int line; // that the cursor is on
    int item; // the same: the first one of the line
    int cursor_blink; // from RS_textImageStartColorAnimation, or 0
    float volume_shown; // while a volume is changed its bar appears, 0 to 1; -1 to 0: it goes away again
    char objectives_name[0x40]; // of the level, in the names of the texts
    TextImage *objective_images[PAUSE_OBJECTIVE_COUNT]; // or 0
    float objective_heights[PAUSE_OBJECTIVE_COUNT]; // of the texts; from 0 to 1 over the whole screen, like the next ones
    float objective_tops[PAUSE_OBJECTIVE_COUNT]; // the upper edges when the text stands at 0
    unsigned char unk_268[0x26c - 0x268];
    float objectives_x;
    float objectives_y;
    ScreenImage done_mark; // imPCheck
    ScreenImage open_mark; // imPBullet
    unsigned int done_objectives; // a bit for each
    unsigned int hidden_objectives; // the same
    unsigned char light_set; // pause_light, for the model
    unsigned char unk_335[0x338 - 0x335];
    int model; // an instance that swings slowly behind the menu: RebelsymbolPausemenu, or see is_line_model
    float menu_shown; // 1 when it is there, -1 when it goes away
    float opacity; // of everything on it, from that
    int model_color; // 0 to 2, at random; for the lines
    int is_line_model; // for the arcade games that draw lines: the model is LandingSymbol and is drawn in lines
    float time; // since it was opened, in seconds
    void *picture_pixels;
    unsigned short picture_width;
    unsigned short picture_height;
    TextureObject picture;
    void *files; // the memory for the group of files pauseMenu
    Font *title_font; // FranklinGotCdITC_24_400_N
    Font *font; // FranklinGothicNo2_12_400_N
    unsigned char is_effect_volume_heard; // a sound plays while this volume is changed
    unsigned char is_speech_volume_heard; // the same for this one
    unsigned char unk_386[0x388 - 0x386];
    // These three are put back at the end:
    int saved_fog_flags; // the flags of the fog in layers (RS_layeredFogSetFlags)
    unsigned char was_scattering_on; // whether the scattering of the light was on (RS_scatteringSetOn)
    unsigned char unk_38d[0x390 - 0x38d];
    float saved_brightness; // how bright the game was; its picture behind the menu is as bright
    unsigned char has_movie; // the movie runs or was started

    int RS_isOpening() { return is_opening; }
};

// How a controller rumbles: its motor goes on and off, for times that change along the way.
struct RumbleEffect {
    float length; // in seconds
    unsigned short count; // of the times
    const float *on_times; // for how long the motor stays on, in seconds; spread evenly over the length
    const float *off_times; // and for how long it stays off then
};

enum {
    RUMBLE_CONTROLLER_COUNT = 4,
    RUMBLE_IS_NEW = 1, // flag of a RumbleController: the motor has not been switched for this effect yet
    RUMBLE_LOST_FRAMES = 4 // after more frames than this without a controller that can rumble, it stops
};

// How many ways to rumble a player has (RUMBLE_SHOT ...), and how many times one of them can have at most.
enum { RUMBLE_EFFECT_COUNT = 14, RUMBLE_STEP_COUNT = 20 };

struct RumbleController {
    int is_motor_on;
    int unk_4; // UNUSED
    int is_active; // an effect is on
    unsigned char flags;
    const RumbleEffect *effect;
    float time_left; // until the motor is switched again
    float on_time; // these two as they are now, from the tables of the effect
    float off_time;
    float time; // since the effect began
    int handle; // of the effect, or -1
    unsigned char lost_frames; // for how many frames the controller could not rumble

    void RS_reset()
    {
        is_motor_on = 0;
        is_active = 0;
        flags = 0;
        effect = 0;
        time_left = 0.0f;
        on_time = 0.0f;
        off_time = 0.0f;
        time = 0.0f;
        handle = -1;
    }

    // If the motor is on already, it stays on.
    void RS_start(const RumbleEffect *new_effect)
    {
        int was_active = is_active;
        int was_motor_on = is_motor_on;

        RS_reset();
        is_active = 1;
        if (was_active)
            is_motor_on = was_motor_on;
        effect = new_effect;
        flags |= RUMBLE_IS_NEW;
    }
};

// The rumble of the controllers (RS_rumbleStart uses it).
struct InputManager {
    int is_off;
    int is_paused; // nothing rumbles
    int is_waiting; // no rumble either, until a player has touched his controller
    RumbleController controllers[RUMBLE_CONTROLLER_COUNT];
    int next_handle; // for the next effect

    // RS_rumbleManagerInit sets everything up.
    InputManager() {}

    // Stops all rumble when it changes.
    inline void RS_setPaused(int new_is_paused);

    // Stops the rumble of all, until a player touches his controller.
    inline void RS_stopAll();

    // Only remembers that the motor runs, and for how long.
    void RS_setMotorOn(int index)
    {
        RumbleController *controller = &controllers[index];

        controller->is_motor_on = 1;
        controller->time_left = controller->on_time;
    }

    // The controller can't rumble in this frame.
    void RS_loseFrame(int index)
    {
        RumbleController *controller = &controllers[index];

        controller->lost_frames++;
    }

    // It can.
    void RS_findFrame(int index)
    {
        RumbleController *controller = &controllers[index];

        controller->lost_frames = 0;
    }

    unsigned int RS_getLostFrames(int index)
    {
        RumbleController *controller = &controllers[index];

        return controller->lost_frames;
    }

    int RS_isActive(int index)
    {
        RumbleController *controller = &controllers[index];

        return controller->is_active;
    }

    void RS_addTime(int index, float seconds)
    {
        RumbleController *controller = &controllers[index];

        controller->time += seconds;
    }

    void RS_takeTimeLeft(int index, float seconds)
    {
        RumbleController *controller = &controllers[index];

        controller->time_left -= seconds;
    }
};

// Starts and ends the frames of the loops of their own, a pause or a loading screen, and makes textures from what is on the screen.
struct FrameCopier {
    int unk_0; // UNUSED: cleared

    FrameCopier() NAMED(FrameCopier__ctor);
};

extern "C" {

extern PauseScreen pause_screen;
extern InputManager rumble_manager;
extern RumbleEffect rumble_effects[RUMBLE_EFFECT_COUNT]; // RS_rumbleInitEffects fills them
extern FrameCopier *frame_copier;

struct Viewport;
struct ViewCamera;

enum { OBJECTIVE_HIDDEN = 0, OBJECTIVE_OPEN = 1, OBJECTIVE_DONE = 2 };

// Start and end a frame of a loop of its own. frame_copier is given to both, but they don't use it.
float RS_frameCopierStartFrame(FrameCopier *copier); // returns how long the last one took, in seconds
void RS_frameCopierDrawFrame(FrameCopier *copier, void (*draw)(Viewport *viewport)); // calls draw, for each part of the screen if there are two

extern PauseItem pause_items[PAUSE_ITEM_COUNT];
extern const PauseMenuLine pause_main_menu[]; // the first menu
extern const PauseMenuLine pause_arcade_menu[]; // that for the arcade games
extern const PauseMenuLine pause_game_menu[]; // the settings of the game
extern const PauseMenuLine pause_sound_menu[]; // of the sound
extern const PauseMenuLine pause_arcade_sound_menu[]; // of the sound, for the arcade games
extern const PauseMenuLine pause_abort_menu[]; // whether to abort the mission
extern const Color pause_line_color; // of the lines
extern const Color pause_cursor_blink_end; // these two are for the one that the cursor is on
extern const Color pause_cursor_blink_start;
extern const Color done_objective_color; // of the objectives that are done
extern const Color objective_shadow_color; // black: the shadows of the marks next to them
extern const char *pause_reflection_names[6]; // the pictures that the model reflects: lft, frt, rgt, bck, top and bot
extern float pause_fade_opacity; // how dark the fade gets, unless it is for a movie: a half
// The bar for a volume (RS_pauseDrawVolumeBar).
extern const Color volume_bar_color; // of the part that shows the volume
extern const Color volume_bar_back_color; // of the whole bar behind it
extern const Color volume_bar_under_color; // drawn first, below the whole bar, as wide as the volume
extern float volume_bar_width; // its width, as a part of the screen like the next two
extern float volume_bar_height; // its height
extern float volume_bar_distance; // how far above its text it is
// Where the texts of the objectives and their marks are, as parts of the screen.
extern float objective_text_size; // the size of the texts
extern float objective_line_space; // their line space
extern float objective_gap; // the room between them
extern float objective_text_x; // where they start
extern float objective_line_width; // how long their lines can be
extern float objective_least_height; // their height at least
extern float objective_mark_gap; // added to the width of the marks and the texts together, which are in the middle of the screen; the texts begin right behind the marks
extern float objective_mark_scale; // the size of the marks, times the next two
extern float objective_mark_width;
extern float objective_mark_height;

TextImage *RS_pauseShowItem(int item); // shows a text of a menu
// Removes it.
inline void RS_hidePauseItem(int item)
{
    if (pause_items[item].image) {
        delete pause_items[item].image;
        pause_items[item].image = 0;
    }
}
int RS_pauseGetShownItem(int line); // the number of the choice that a line is set to
// Changes the setting of a line, if it is one that is on or off; returns whether it is. direction (-1 or 1) makes no difference.
int RS_pauseToggleSetting(int line, int direction);
void RS_pauseMoveCursor(int direction); // moves the cursor: -1 up, 1 down, 0: to PauseScreen::item
void RS_pauseOpenMenu(const PauseMenuLine *menu, int item); // opens a menu, with the cursor on an item, or closes the open one with 0

int RS_pauseScreenRun(); // opens and closes the screen; returns whether it is open
int RS_pauseIsForbiddenInMode(); // whether the display mode is one in which the game can't be paused
int RS_pauseIsStartPressed(float seconds); // whether START was pressed on one of the controllers in use, without Z; these three don't use seconds
int RS_pauseIsAPressed(float seconds); // the same for A
int RS_pauseIsBPressed(float seconds); // the same for B
float RS_pauseGetStickX(); // how far their sticks are to the right, all together
// Whether the cursor of a menu goes on, down, up, left or right, with the directional buttons or the sticks: at once, again after a second, then four
// times a second while it is held, or more slowly with a stick that is not pushed all the way. For each of these there is the time that is left on each
// controller, or -1 while it is let go.
int RS_pauseCursorGoesDown(float seconds);
int RS_pauseCursorGoesUp(float seconds);
int RS_pauseCursorGoesLeft(float seconds);
int RS_pauseCursorGoesRight(float seconds);
extern float pause_down_delays[4];
extern float pause_up_delays[4];
extern float pause_left_delays[4];
extern float pause_right_delays[4];
void RS_pauseCloseNow(); // ends the screen at once if it is open: when the level is over. The streaming of textures stays paused then
void RS_pauseEndScreen();
void RS_pauseStartOpening(); // starts to open the screen
void RS_pauseReset(); // resets it at the start of a level
// Shows a movie on the whole screen, or puts it behind those that wait. The scripts can be 0.
void RS_pauseShowMovie(const char *name, void *start_script, void *end_script);
void RS_pauseDrawFade(Viewport *viewport); // draws the fade over the game, and takes the picture when it is over
void RS_pauseSetObjectiveState(unsigned int objective, int state); // OBJECTIVE_...
void RS_pauseDrawVolumeBar(); // draws the bar for a volume
void RS_pauseShowObjectives(const char *name); // shows the texts of a level's objectives
void RS_pauseShowLevelObjectives(); // the same for this level
void RS_pauseDrawObjectiveMarks(); // draws the marks next to them
void RS_pausePoolsInit(); // makes room in memory
void RS_pauseLoad(); // loads what the screen needs
void RS_pauseFree();
void RS_pausePoolsFree(); // gives back the memory
void *RS_pAllocMalloc(unsigned int size); // these two use the memory of the screen
void RS_pAllocFree(void *memory);
void *RS_pauseMovieAlloc(unsigned int size); // both the same, for the movies
void RS_pauseMovieFree(void *memory);

// -1 and 0 keep what is used now.
void RS_renderPushDisplayMode(Renderer *renderer, const char *name, float far_distance, float height_angle, const FogSettings *fog,
    const CameraEffects *effects);
void RS_renderPopDisplayMode(Renderer *renderer);
void RS_renderRegisterPass(Renderer *renderer, int pass, int is_exclusive, RenderPassDraw draw); // draw can be 0
void RS_renderUnregisterPass(Renderer *renderer, int pass); // takes back one RS_renderRegisterPass
void RS_pauseDrawBackground(int view, Viewport *viewport, ViewCamera *camera); // draws the screen: the picture of the game and the model
void RS_pauseDrawForeground(int view, Viewport *viewport, ViewCamera *camera); // likewise, its last pass: movie, texts and marks

int RS_rumbleManagerIsWaiting(const InputManager *input); // gives is_waiting
inline int RS_isRumbleOff(const InputManager *input) { return input->is_off || RS_rumbleManagerIsWaiting(input); }
void RS_rumbleManagerStopAll(InputManager *input); // stops them all, and waits for a player
void RS_rumbleManagerCheckTouch(InputManager *input); // looks whether a player has touched his controller
int RS_rumbleManagerStart(InputManager *input, int index, const RumbleEffect *effect); // starts one; returns its handle, or -1
void RS_rumbleManagerStopEffect(InputManager *input, int index, int handle); // stops it, if the effect with this handle is still on
void RS_rumbleManagerStop(InputManager *input, int index);
void RS_inputClearPressed(InputManager *input); // stops the rumble of all controllers and forgets their effects, then waits for a player like RS_rumbleManagerStopAll
int RS_rumbleManagerInit(InputManager *input); // these two are for the start and the end of the players
void RS_rumbleManagerSwitchOff(InputManager *input);
void RS_rumbleManagerUpdate(InputManager *input, float seconds); // for one frame
int RS_gameFlagsTest(int flags); // whether any of these flags of the game is set: GAME_FLAG_...
void RS_gamehubSetStopped(int is_stopped); // stops the game or lets it go on
void RS_gameSetCutsceneBrightness(float brightness); // how bright a cutscene lets the picture be: 1 as usual, 0 black
int RS_gamehubIsStopped(); // whether RS_gamehubSetStopped has stopped the game: nothing moves then
int RS_gamehubWasEndRequested(); // whether the end of the level has been requested

void RS_gamehubApplyTimeScale(float *value); // times the time scale that RS_gamehubSetTimeScale sets
float RS_gamehubGetBrightness(); // how bright the picture is: 1 as usual, 0 black
void RS_gamehubSetMaxBrightness(float max_brightness); // how bright the picture may be at most
char *RS_gamehubNextMovieFile(); // the next of the movies for the background, in a random order

void *RS_frameQueueGetShownFrame(); // the frame that is shown, or 0
void RS_frameCopierMakeTexture(FrameCopier *copier, void *pixels, void *frame, int width, int height, int aligned_height);
void RS_vegTypesSetHidden(int is_hidden); // these four are for cutscenes: they hide the vegetation, the rooms and the rain, or show
                                          // them again
void RS_portalsSetEnabled(int is_visible);
void RS_rainTurnOn(); // on
void RS_rainTurnOff(); // off
void RS_textureStreamingGiveBackBuffer(); // the buffer that RS_pausePoolsAddTextureMemory has taken belongs to the streaming of textures again
void RS_arcadeResume(); // an arcade game goes on
void RS_arcadePause(); // an arcade game stops
void RS_pausableSoundsSetPaused(int is_paused); // all sounds of objects stop, or go on
void RS_musicSetPaused(int is_paused); // suspends the music of the level, or begins it again, see music.h
int RS_commentaryIsOn(); // whether the developers' commentary plays in this level
void RS_musicInterludeStop(); // these two stop the songs of the slots 2 and 0, see music.h
void RS_musicThemeStop(u16 time);
void RS_musicKeepPauseMenu(); // the next time that all music is stopped, the highest slot is left alone
void RS_audioTestMusicVolume(int is_heard); // the same as RS_audioTestEffectVolume for the music: does nothing
void RS_audioTestEffectVolume(int is_heard); // plays a sound with the new volume of the effects; the parameter is always 1
void RS_audioTestSpeechVolume(int is_heard); // the same for that of the speech
int RS_textureStreamingIsReading(); // whether a texture is read now
void RS_camerasUpdateAll(int is_paused);
int RS_gameIsCutsceneRequested(); // whether RS_gameSetCutsceneRequested was called with 1
void RS_gamehubSetBrightness(float brightness); // how bright the picture is: 1 while a movie plays, -1 (black, and the fade is over) after the last one of a level that ends
int RS_musicSetFrontendState(int state); // FRONTEND_MUSIC_... of audio.h; returns 0 if it plays already
int RS_pauseUpdate(float seconds); // runs the open screen; always returns 0

}

inline void InputManager::RS_stopAll()
{
    for (unsigned int i = 0; i < RUMBLE_CONTROLLER_COUNT; i++)
        RS_rumbleManagerStop(this, i);
    is_waiting = 1;
}

inline void InputManager::RS_setPaused(int new_is_paused)
{
    RS_inputClearPressed(this);
    is_paused = new_is_paused;
    if (new_is_paused)
        RS_inputClearPressed(this);
}

#endif
