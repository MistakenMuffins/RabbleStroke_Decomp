#ifndef DEPTH_PICTURE_H
#define DEPTH_PICTURE_H

// Pictures of the depth buffer with 16 bits for each pixel, which a thread of its own makes: it reads the depth buffer pixel by pixel while the graphics chip
// waits. Viewports with antialiasing get theirs like this.

#include "graphics/frame_queue.h"
#include "shading/texture_priority.h"
#include "system/thread.h"

enum { DEPTH_PICTURE_COUNT = 8 };

struct DepthPicture {
    volatile unsigned short width; // of the texture that it goes into
    volatile unsigned short height;
    unsigned short *volatile pixels;
    volatile int is_waiting; // for the thread
    unsigned int marker; // where the graphics chip stands until it is done
};

extern "C" {

extern DepthPicture depth_pictures[DEPTH_PICTURE_COUNT]; // used in turn
extern Thread *depth_picture_thread; // makes them
extern unsigned int next_depth_picture; // the next one to use
extern int current_depth_picture; // the one that the thread makes

void RS_depthPictureThread(void *argument); // the thread
int RS_depthPictureOnMarker(unsigned int marker, unsigned int user); // a MarkerFunction: wakes the thread. user: the number of the picture
// These change how much from 0x82000000 on can be reached through the cache: enough to have the graphics chip's own memory in it, and only the 32 MB again.
void RS_depthBufferMap();
void RS_depthBufferUnmap();

}

#endif
