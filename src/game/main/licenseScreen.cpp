#include "audio/audio.h"
#include "data/data_manager.h"
#include "graphics/view.h"
#include "graphics/viewport_effects.h"
#include "hud/hud.h"
#include "hud/pause.h"
#include "levels/level_numbers.h"
#include "main/game_state.h"
#include "main/license_screen.h"
#include "main/message_box.h"
#include "objects/object.h"
#include "console.h"
#include "shading/texts.h"

// The screen with the licenses at the start of the game. Only its logo has a constructor.
LicenseScreen license_screen;

// Keeps the picture that is shown now, for the time while a level is loaded: in a frame of the screen that is free, or in memory of its own.
int RS_loadingKeepPicture()
{
    ScreenMode *mode = RS_screenGet();
    int width = mode->width;
    int height = mode->frame_height;
    unsigned int size;

    license_screen.picture_pixels = 0;

    void *pixels = RS_frameQueueLendFrame(&size);
    if (!pixels) {
        // Drawn in two halves, the picture leaves room for this.
        if (RS_hasStrips(main_renderer)) {
            void *frame = RS_frameQueueGetShownFrame();

            if (frame) {
                pixels = license_screen.picture_pixels = RS_memAlloc(GXGetTexBufferSize(width, height, GX_TF_RGB565, 0, 0), 6);
                RS_frameCopierMakeTexture(frame_copier, pixels, frame, width, height, (height + 3) & ~3);
            }
        }
    } else {
        RS_frameCopierMakeTexture(frame_copier, pixels, RS_frameQueueGetShownFrame(), width, height, mode->aligned_height);
    }

    if (pixels) {
        fn_7F63999C(&license_screen.picture, pixels, width, height, GX_TF_RGB565, WRAP_CLAMP, WRAP_CLAMP, 0);
        license_screen.has_picture = 1;
        return 1;
    }
    license_screen.has_picture = 0;
    return 0;
}

// Shows the last picture, which fades to black, until all files of a level are read. It fades within 4.5 seconds.
void RS_loadingShowPicture()
{
    RS_loadingKeepPicture();
    RS_screenSetBrightness(RS_screenGet(), 1.0f);
    RS_curveStart(&license_screen.picture_brightness, 255.0f, 0.0f, 1.0f, CURVE_LINEAR, 0);
    license_screen.picture_fade_speed = 1.0f / 4.5f;
    if (RS_levelHistoryGet(0, 0) == LEVEL_NUMBER_B_02_HOTH) // it fades more slowly in front of this level
        license_screen.picture_fade_speed = 1.0f / 6.5f;

    int is_ready;
    do {
        is_ready = 0;
        if (!RS_gameFlagsTest(GAME_FLAG_MESSAGE_BOX))
            is_ready = RS_dataManGetProgress()->is_done != 0;

        float seconds = RS_frameCopierStartFrame(frame_copier);

        if (!RS_messageBoxUpdate(seconds))
            RS_curveStep(&license_screen.picture_brightness, seconds * license_screen.picture_fade_speed);
        RS_frameCopierDrawFrame(frame_copier, RS_loadingDrawPicture);
    } while (!is_ready);

    if (license_screen.has_picture) {
        RS_frameQueueWaitForLastPicture();
        RS_textureCacheRemoveTexture(&license_screen.picture);
        if (license_screen.picture_pixels)
            RS_memFree(license_screen.picture_pixels);
        else
            RS_frameQueueTakeBackFrame();
        license_screen.has_picture = 0;
    }
}

// Makes the screen with the licenses: the texts and the logo of Dolby.
void RS_licenseScreenCreate()
{
    RS_fontLoadByFamily("FranklinGothicNo2", 24, 400, 0, 0, 0);
    license_screen.logo.RS_init("dolby", 1);

    license_screen.texts[0] = RS_textImageCreate(RS_textFind("FrntEnd_License_License1a"), 174.0f / 640.0f, 68.5f / 480.0f);
    RS_textImageSetSize(license_screen.texts[0], 0.57f);
    RS_textImageSetStretch(license_screen.texts[0], 1.3f);
    license_screen.texts[1] = RS_textImageCreate(RS_textFind("FrntEnd_License_License1b"), 388.0f / 640.0f, 70.0f / 480.0f);
    license_screen.texts[2] = RS_textImageCreate(RS_textFind("FrntEnd_License_License1c"), 0.5f, 94.0f / 480.0f);
    license_screen.texts[3] = RS_textImageCreate(RS_textFind("FrntEnd_License_License2"), 0.5f, 150.0f / 480.0f);
    license_screen.texts[4] = RS_textImageCreate(RS_textFind("FrntEnd_License_License3"), 0.5f, 215.0f / 480.0f);
    license_screen.texts[5] = RS_textImageCreate(RS_textFind("FrntEnd_License_License4"), 0.5f, 270.0f / 480.0f);
    license_screen.texts[6] = RS_textImageCreate(RS_textFind("FrntEnd_License_License5"), 0.5f, 360.0f / 480.0f);
    RS_textImageSetColor(license_screen.texts[6], 1, 30, 60, 230, 255);
    RS_textImageSetColor(license_screen.texts[6], 2, 255, 54, 0, 255);
    license_screen.texts[7] = RS_textImageCreate(RS_textFind("FrntEnd_License_LicenseDivx"), 0.5f, 395.0f / 480.0f);
    license_screen.texts[8] = RS_textImageCreate(RS_textFind("FrntEnd_License_License6"), 0.5f, 420.0f / 480.0f);

    for (unsigned int i = 0; i < LICENSE_TEXT_COUNT; i++) {
        RS_textImageSetVisible(license_screen.texts[i], 1);
        RS_textImageSetOpacity(license_screen.texts[i], 1.0f);
    }

    u32 now = OSGetTick();
    license_screen.start = now;
    license_screen.state = LICENSE_SCREEN_APPEARS;
    license_screen.time = 0.0f;
    license_screen.now = now;
}

// Shows the screen with the licenses until it is over, then removes it.
void RS_licenseScreenRun()
{
    int is_over;

    do {
        is_over = 0;
        if (!RS_gameFlagsTest(GAME_FLAG_MESSAGE_BOX))
            is_over = license_screen.state > LICENSE_SCREEN_DISAPPEARS;

        float seconds = RS_frameCopierStartFrame(frame_copier);

        RS_licenseScreenUpdate(RS_gameFlagsTest(GAME_FLAGS_STOPPED));
        RS_messageBoxUpdate(seconds);
        RS_frameCopierDrawFrame(frame_copier, RS_licenseScreenDraw);
    } while (!is_over);
    RS_frameQueueWaitForLastPicture();
    for (unsigned int i = 0; i < LICENSE_TEXT_COUNT; i++)
        delete license_screen.texts[i];
    RS_imageFree(&license_screen.logo);
    RS_fontRelease(RS_fontFind("FranklinGothicNo2_24_400_N"));
    RS_packageFree("legal");
    license_screen.state = LICENSE_SCREEN_CLOSED;
}

// Updates the screen with the licenses: it appears within a second, stays, and disappears between 6.5 and 7.5 seconds.
void RS_licenseScreenUpdate(int is_paused)
{
    u32 now = OSGetTick();

    if (is_paused)
        license_screen.start += now - license_screen.now;
    license_screen.now = now;
    license_screen.time = OSTicksToMilliseconds(now - license_screen.start) * 0.001f;

    switch (license_screen.state) {
    case LICENSE_SCREEN_APPEARS:
        license_screen.opacity = license_screen.time;
        if (license_screen.opacity >= 1.0f) {
            license_screen.opacity = 1.0f;
            license_screen.state = LICENSE_SCREEN_SHOWN;
        }
        break;
    case LICENSE_SCREEN_SHOWN:
        if (license_screen.time >= 6.5f)
            license_screen.state = LICENSE_SCREEN_DISAPPEARS;
        break;
    case LICENSE_SCREEN_DISAPPEARS:
        license_screen.opacity = 7.5f - license_screen.time;
        if (license_screen.opacity <= 0.0f) {
            license_screen.opacity = 0.0f;
            license_screen.state = LICENSE_SCREEN_OVER;
        }
        break;
    }

    for (unsigned int i = 0; i < LICENSE_TEXT_COUNT; i++)
        RS_textImageSetOpacity(license_screen.texts[i], license_screen.opacity);
}

// Waits until *left and *is_busy are 0 (both pointers may be 0) and, if is_for_files is not 0, until all files are read. The picture stays as it is unless the
// box for messages opens: from then on it is drawn. While the licenses are shown, RS_licenseScreenWait does the waiting.
void RS_loadingWait(const int *left, const int *is_busy, int is_for_files)
{
    float seconds = 1.0f / 60.0f;
    int is_drawing = 0;

    if (license_screen.state != LICENSE_SCREEN_CLOSED) {
        RS_licenseScreenWait(left, is_busy, is_for_files);
        return;
    }

    int is_over;
    do {
        is_over = 0;
        if (!RS_gameFlagsTest(GAME_FLAG_MESSAGE_BOX)) {
            is_over = 1;
            if (left)
                is_over = *left == 0;
            if (is_busy && *is_busy)
                is_over = 0;
            if (is_for_files && !RS_dataManGetProgress()->is_done)
                is_over = 0;
        }

        if (RS_messageBoxUpdate(seconds) && !is_drawing)
            is_drawing = 1;
        if (is_drawing) {
            seconds = RS_frameCopierStartFrame(frame_copier);
            RS_frameCopierDrawFrame(frame_copier, RS_messageBoxDraw);
        } else {
            RS_consoleResetUpdate();
        }
    } while (!is_over);
}

// The screen with the licenses is not shown yet.
void RS_licenseScreenInit()
{
    license_screen.state = LICENSE_SCREEN_CLOSED;
}

// Draws the screen that is shown while a level is loaded: the last picture, and the box for messages if it is open.
void RS_loadingDrawPicture(Viewport *viewport)
{
    if (license_screen.has_picture)
        RS_viewportDrawTexture(viewport, &license_screen.picture, (unsigned char)license_screen.picture_brightness.value, 0);
    RS_messageBoxDraw(viewport);
}

// Waits, with the licenses on the screen, until *left and *is_busy are 0 (both pointers may be 0) and, if is_for_files is not 0, until all files are read.
void RS_licenseScreenWait(const int *left, const int *is_busy, int is_for_files)
{
    int is_over;

    do {
        is_over = 0;
        if (!RS_gameFlagsTest(GAME_FLAG_MESSAGE_BOX)) {
            is_over = 1;
            if (left)
                is_over = *left == 0;
            if (is_busy && *is_busy)
                is_over = 0;
            if (is_for_files && !RS_dataManGetProgress()->is_done)
                is_over = 0;
        }

        float seconds = RS_frameCopierStartFrame(frame_copier);

        RS_licenseScreenUpdate(RS_gameFlagsTest(GAME_FLAGS_STOPPED));
        RS_messageBoxUpdate(seconds);
        RS_frameCopierDrawFrame(frame_copier, RS_licenseScreenDraw);
    } while (!is_over);
}

// Draws the screen with the licenses: its texts, the logo of Dolby, and the box for messages if it is open.
void RS_licenseScreenDraw(Viewport *viewport)
{
    RS_textImagesDraw(viewport, -1, 0, 0, 0);

    Color color;
    color.r = color.g = color.b = 255;
    color.a = (u8)(license_screen.opacity * 255.0f);
    RS_imageDraw(&license_screen.logo, -0.14687501f, -0.18750001f, 0.29375002f, 0.20000002f, 0, &color, 0);
    RS_messageBoxDraw(viewport);
}
