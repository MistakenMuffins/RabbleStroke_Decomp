#ifndef SCREEN_FLASH_H
#define SCREEN_FLASH_H

#include "common.h"

// Makes a whole view brighter for a moment, when something explodes close to the camera or a lamp dazzles.

struct ScreenFlash;
extern "C" void RS_screenFlashClear(ScreenFlash *flash); // none in any view

struct ScreenFlash {
    float brightness[2]; // for each view, 0 to 1
    float target[2]; // where it goes; set anew in each frame

    ScreenFlash() { RS_screenFlashClear(this); }

    void RS_clear()
    {
        for (unsigned int view = 0; view < 2; view++) {
            brightness[view] = 0.0f;
            target[view] = 0.0f;
        }
    }

    void RS_updateAndDraw() NAMED(ScreenFlash__RS_updateAndDraw); // moves and draws that of the view that is drawn now
};

extern "C" {

extern ScreenFlash view_flashes;

}

#endif
