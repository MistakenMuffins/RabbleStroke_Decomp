#ifndef LICENSE_SCREEN_H
#define LICENSE_SCREEN_H

// The screens that are shown while the game loads: the last picture, which fades out, and the one with the licenses before the game starts.

#include "common.h"
#include "animation/curve.h"
#include "graphics/image.h"
#include "shading/texture_priority.h"

enum { LICENSE_TEXT_COUNT = 9 };

enum { LICENSE_SCREEN_CLOSED = 0, LICENSE_SCREEN_APPEARS = 1, LICENSE_SCREEN_SHOWN = 2, LICENSE_SCREEN_DISAPPEARS = 3, LICENSE_SCREEN_OVER = 4 };

struct LicenseScreen {
    // While a level is loaded: the picture that was shown last, on its way to black (RS_loadingShowPicture).
    Curve picture_brightness; // 255 to 0
    unsigned char unk_20[0x24 - 0x20];
    float picture_fade_speed; // how much of the way in a second
    unsigned char unk_28[0x34 - 0x28];
    TextureObject picture;
    int has_picture;
    void *picture_pixels; // memory for it, or 0: then it is in a frame of the screen that was free

    // The licenses.
    TextImage *texts[LICENSE_TEXT_COUNT];
    ScreenImage logo; // of Dolby
    unsigned int state; // LICENSE_SCREEN_...
    float opacity;
    unsigned char unk_e4[0xe8 - 0xe4];
    u32 start; // in ticks; moves on while the game is paused
    u32 now;
    float time; // since start, in seconds
};

extern "C" {

extern LicenseScreen license_screen;

void RS_packageFree(const char *name); // frees a group of files that was loaded together, and the models and textures from it

struct Viewport;

int RS_loadingKeepPicture(); // keeps the picture that is shown now; returns whether there is one
void RS_loadingShowPicture(); // shows that until all files are read
void RS_loadingDrawPicture(Viewport *viewport);
void RS_licenseScreenWait(const int *left, const int *is_busy, int is_for_files); // like RS_loadingWait in audio.h, with the licenses on the screen
void *RS_frameQueueLendFrame(unsigned int *size); // a frame of the screen that is free, or 0; nothing is drawn into it until RS_frameQueueTakeBackFrame is called
void RS_frameQueueTakeBackFrame();
void RS_consoleResetUpdate(); // leaves the game if the reset button was pressed

void RS_licenseScreenCreate();
void RS_licenseScreenUpdate(int is_paused);
void RS_licenseScreenDraw(Viewport *viewport);
void RS_licenseScreenInit(); // sets its state to closed; when the game starts
void RS_licenseScreenRun(); // shows it until it is over, then removes it

}

#endif
