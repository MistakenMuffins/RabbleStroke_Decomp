// The movie that is shown on the whole screen or behind a menu.
#ifndef MOVIE_SCREEN_H
#define MOVIE_SCREEN_H

#include "cutscene/cutscene.h"
#include "shading/texture_priority.h"
#include "movie/video.h"

struct Material;
struct StageCounters;
struct Viewport;

enum {
    MOVIE_LOOPED = 1,
    MOVIE_PAUSED = 2, // it only shows its first picture for now
    MOVIE_OWN_MEMORY = 4, // uses the functions that RS_movieShadersSetMemoryFunctions was given
    MOVIE_RETURN = 8, // the movie that is shown now can be opened again afterwards, by RS_movieShadersResumePushedMovie
    MOVIE_WITHOUT_PICTURE_POOL = 16 // VIDEO_WITHOUT_PICTURE_POOL
};

struct MovieScreen {
    unsigned char is_paused;
    unsigned char is_over;
    unsigned char opacity; // 0 to 255; the menus fade the movie behind them with it
    unsigned char is_drawing; // only while RS_movieShadersDraw is at it
    void (*when_over)(); // called once
    unsigned char unk_8[0x48 - 0x8];
    char name[0x40];
    unsigned char has_picture;
    unsigned char is_closing;
    unsigned char is_next_waiting; // name is opened as soon as the one that is closing is gone
    unsigned char has_textures;
    int flags; // MOVIE_...
    int return_flags;
    int video; // the number of the player; -1: none
    TextureObject textures[3];
    Material *material;
    unsigned char has_return; // whether there is a movie to go back to, and its name
    char return_name[0x40];
    char shown_name[0x40]; // the same as name
    unsigned char chunk_count; // how many are read ahead
    void *(*allocate)(unsigned int size);
    void (*release)(void *memory);
    void *(*allocate_cache)(unsigned int size);
};

extern "C" {

extern MovieScreen *current_movie_screen;

void RS_movieShadersResumePushedMovie(); // goes back to the movie that was shown before
void RS_movieShadersDraw(Viewport *viewport);
void RS_movieShadersInit(); // makes the movie screen
void RS_movieShadersSetMemoryFunctions(void *(*allocate)(unsigned int size), void (*release)(void *memory), void *(*allocate_cache)(unsigned int size));
void RS_movieShadersStartMovie(const char *name, int flags); // opens a movie; if there is one, it is closed first
void RS_movieShadersStopMovie(); // closes it
void RS_movieShadersPrepareShutdown(); // the same, and nothing is opened after it
int RS_movieShadersShutdownComplete(); // whether there is no movie
void RS_movieShadersHandle(float seconds); // lets it go on
void RS_movieShadersUpdateTextures(); // takes over its new picture
void RS_movieShadersOpenVideo(MovieScreen *screen, int flags); // opens the movie that name says
int RS_movieShadersIsReady(); // whether nothing is to be waited for: there is no movie, or its picture is there

}

// Opens a movie, or remembers it if another one has to be closed first.
inline void RS_openMovie(const char *name, int flags)
{
    MovieScreen *screen = current_movie_screen;
    if (screen->is_next_waiting) {
        RS_gsysStrcpy(screen->name, name);
        RS_gsysStrcpy(screen->shown_name, name);
        screen->flags = flags;
    } else {
        if (flags & MOVIE_RETURN && screen->video != -1) {
            screen->has_return = true;
            RS_gsysStrcpy(screen->return_name, screen->shown_name);
            screen->return_flags = screen->flags;
        }
        RS_gsysStrcpy(screen->name, name);
        RS_gsysStrcpy(screen->shown_name, name);
        screen->flags = flags;
        if (screen->video == -1) {
            RS_movieShadersOpenVideo(screen, flags);
            screen->is_closing = false;
            screen->is_over = false;
            screen->is_paused = (flags & MOVIE_PAUSED) != 0;
        } else {
            RS_vidManagerClose(screen->video);
            screen->is_closing = true;
            screen->is_next_waiting = true;
        }
    }
}

#endif
