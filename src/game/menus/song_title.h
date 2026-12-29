#ifndef SONG_TITLE_H
#define SONG_TITLE_H

// The name of the song in the music hall, between two arrows. RS_showSong does only this; the page has it once more inside of itself.

#include "menus/frontend.h"
#include "graphics/image.h"
#include "shading/text_images.h"

inline void FrontendCoreImpl::OrthoStateManager::RS_placeSongTitle()
{
    if (menu->page_state[0] == 0) { // the music hall is open
        char name[56];
        float low_x;
        float high_x;
        float low_y;
        float high_y;
        TextImage *image = &core->texts[1];

        audio_gallery.RS_getSongName(menu->page_state[1], name);
        RS_textImageSetNarrowText(image, name);
        RS_textImageMeasure(image, &low_x, &high_x, &low_y, &high_y);
        RS_textImageSetPosition(&core->texts[2], low_x - 18.0f / 640.0f, 400.0f / 480.0f);
        RS_textImageSetPosition(&core->texts[3], high_x + 15.0f / 640.0f, 400.0f / 480.0f);
    }
}

#endif
