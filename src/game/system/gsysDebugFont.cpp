#include "graphics/view.h"
#include "models/model.h"
#include "movie/video.h"
#include "objects/object_table.h"
#include "stdarg.h"
#include "stdlib.h"
#include "system/debug_text.h"
#include "system/disc_file.h"

extern "C" {

// Gets the text for the developers ready: its settings and its font.
void RS_debugTextInit()
{
    RS_memClear(&debug_text, sizeof(debug_text));
    debug_text.scale = 1.0f;
    debug_text.char_width = 8;
    debug_text.char_height = 12;
    debug_text.cell_width = 10;
    debug_text.cell_height = 13;
    debug_text.left = 4;
    debug_text.top = 3;
    debug_text.x = debug_text.left;
    debug_text.y = debug_text.top;
    debug_text.near_scale = debug_text.far_scale = debug_text.scale;
    debug_text.near = debug_text.far = debug_text.farthest = 100000.0f;
    debug_text.newest_line = 0;
    debug_text.alpha = 255;
    for (int i = 0; i < DEBUG_LINE_COUNT; i++)
        debug_text.lines[i].time = -1.0f;
    debug_text.font = debug_font_pixels;
    DCFlushRange(debug_text.font, DEBUG_FONT_SIZE);
    fn_7F63999C(&debug_font, debug_text.font, debug_text.cell_width * DEBUG_FONT_COLUMNS, debug_text.cell_height * DEBUG_FONT_ROWS, GX_TF_I4, WRAP_CLAMP,
                WRAP_CLAMP, 0);
}

// Takes a message for the developers like printf, but does nothing and returns 0.
int RS_debugTextPrint(const char *format, ...)
{
    char text[512];
    va_list arguments;

    return 0;

    // UNUSED: never reached
    va_start(arguments, format);
    vsprintf(text, format, arguments);
    va_end(arguments);
}

// Takes a place in the level and a message, but does nothing and returns 0.
int RS_debugTextPrintAt(const Vec3 *position, int unk_r4, const char *format, ...)
{
    char text[512];
    va_list arguments;

    return 0;

    // UNUSED: never reached
    va_start(arguments, format);
    vsprintf(text, format, arguments);
    va_end(arguments);
}

// Starts the text for the developers again at the top of the screen, after a frame is drawn. A picture with more than 450 lines gets more room there.
void RS_debugTextStartFrame()
{
    debug_text.unk_cdb4 = 0;
    debug_text.count = 0;
    debug_text.x = debug_text.left;
    debug_text.y = debug_text.top;

    ScreenMode *mode = RS_screenGet();

    if (mode && mode->height > 450) {
        float height = debug_text.char_height * 1.5f;

        debug_text.y += (int)(debug_text.scale * height);
    }
}

// Sets whether the text for the developers is on. Nothing reads it.
void RS_debugTextSetOn(unsigned char is_on)
{
    debug_text.is_on = is_on;
}

// Sets how large the texts for the developers are that stand in the level, and up to where they are drawn.
void RS_debugTextSetDistances(float far_scale, float near_scale, float near, float far, float farthest)
{
    debug_text.near_scale = near_scale;
    debug_text.far_scale = far_scale;
    debug_text.near = near;
    debug_text.far = far;
    debug_text.farthest = farthest;
}

// Opens a file on the disc, for reading: mode is not used. Returns 0 if it is not there, or if too many are open.
//
// BUG: a file that is not there still counts as an open one in free_count. After DISC_FILE_COUNT of them no file can be opened any more.
DiscFile *RS_gsysFOpen(const char *name, const char *mode)
{
    if (disc_files.free_count) {
        disc_files.free_count--;
        for (int i = 0; i < DISC_FILE_COUNT; i++) {
            DiscFile *file = &disc_files.files[i];

            if (!file->is_used) {
                file->is_used = true;
                file->position = 0;
                file->is_borrowed = false;
                file->info = &file->own_info;
                if (DVDOpen(name, &file->own_info))
                    return file;
                file->is_used = false;
                return 0;
            }
        }
    }
    return 0;
}

// Makes a file of one that has been opened already with DVDOpen. Returns 0 if too many are open.
DiscFile *RS_gsysFOpenDvdFile(DVDFileInfo *info)
{
    if (disc_files.free_count) {
        disc_files.free_count--;
        for (int i = 0; i < DISC_FILE_COUNT; i++) {
            DiscFile *file = &disc_files.files[i];

            if (!file->is_used) {
                file->position = 0;
                file->is_used = true;
                file->is_borrowed = true;
                file->info = info;
                RS_memClear(&file->own_info, sizeof(file->own_info));
                return file;
            }
        }
    }
    return 0;
}

}
