#ifndef FRAME_QUEUE_H
#define FRAME_QUEUE_H

// The frames that wait to be shown on the TV, and the places in the graphics chip's commands that tell when it has got so far (main.dol).

#include "common.h"
#include "system/thread.h"

struct ScreenMode;
struct CommandMarkers;

extern "C" {

// Called when the graphics chip has got to a marker. marker: its number, user: what RS_commandMarkersAdd was given with it. Returns 0 if the chip has to wait there
// until RS_commandMarkersRelease.
typedef int (*MarkerFunction)(unsigned int marker, unsigned int user);

}

// QueuedFrame::state
enum {
    FRAME_FREE = 0,
    FRAME_IN_WORK = 1, // the chip may write the first half of a picture into it; only with has_strips
    FRAME_WAITS = 2, // to be shown
    FRAME_ON_SCREEN = 3
};

struct QueuedFrame {
    volatile int state; // FRAME_...
    void *volatile pixels;
};

// QueuedPicture::state
enum {
    PICTURE_HELD = 0, // drawn, but the chip has to wait before it copies it into its frame
    PICTURE_WAITS = 1, // the chip has its commands, but has not finished it
    PICTURE_DONE = 2 // its place in FrameQueue::pictures is free
};

// The commands for one picture. The chip copies it into one of the frames when they are done.
struct QueuedPicture {
    volatile int state; // PICTURE_...
    unsigned int marker; // behind its commands, but before the one that copies it (its second half, with has_strips)
    unsigned int time; // OSGetTick when the one before it was done
};

struct FrameQueue {
    unsigned int frame_count;
    unsigned int width;
    unsigned int height;
    unsigned char has_strips; // the picture is drawn in two halves; the chip copies the first one into the frame without asking
    QueuedFrame frames[2];
    QueuedPicture pictures[3]; // frame_count + 1 are used, in turn
    volatile signed char drawn_picture; // the one that the chip works on
    volatile signed char next_picture; // the one that the game makes commands for
    volatile unsigned char is_held; // the chip waits behind a picture until a frame is free, which is when the TV shows the next one
    volatile signed char shown_frame; // the one that is shown next
    volatile signed char drawn_frame; // the one that the next finished picture goes into
    volatile signed char last_shown; // the one before shown_frame, or -1
    volatile signed char waiting_count; // pictures that the chip has not finished
    volatile unsigned char is_stopped; // nothing is shown
    volatile unsigned char is_black; // the TV shows black, until some frames are ready
    unsigned char black_count; // how many frames there were since then
    volatile signed char current; // the one that is made now
    int skipped_count; // so many frames don't count for missed_rate yet
    unsigned int retrace; // the number of the retrace that showed the last frame
    unsigned int shown_time; // these: OSGetTick
    unsigned int missed_time; // when a retrace last found no new frame
    unsigned int end_time; // when the commands of the last picture were complete
    unsigned int wait_time; // how long RS_frameQueueWaitForRoom has waited, in ticks
    unsigned int draw_time; // how long the chip has drawn the last picture
    OSMessageQueue queue; // gets a message when the chip has finished a picture
    void *messages[1];
    volatile unsigned char is_waiting; // somebody waits for that message
    CommandMarkers *markers;
    float free_time; // which part of the time for one picture was left when the chip had finished it, 0 to 1
    float missed_rate; // how many retraces in a second found no new frame, by the time since the last one that did
    unsigned char unk_a0[0xa8 - 0xa0];
    float unk_a8; // UNUSED: always 1
    unsigned char unk_ac[0xb4 - 0xac];
    int color_count; // these: the average color of the last pictures, measured at random places
    float color_sums[3];
    unsigned char is_direct; // RS_frameQueueLendFrame has given a frame away: whoever has it decides what is shown
    signed char direct_frame; // that is shown meanwhile
    float direct_time; // how many seconds the last picture was shown then
    volatile unsigned char is_idle; // the chip has done all commands
    unsigned int idle_marker;
    ScreenMode *mode;

    // In bytes: two for each pixel.
    int RS_getFrameSize() const { return width * height << 1; }
};

extern "C" {

extern FrameQueue *tv_frame_queue; // there is only one

// Adds a marker behind the commands so far. name: only for debugging. Returns its number.
unsigned int RS_commandMarkersAdd(CommandMarkers *markers, MarkerFunction function, unsigned int user, const char *name);
void RS_commandMarkersRelease(CommandMarkers *markers, unsigned int marker); // lets the chip go on behind it

void RS_frameQueueOnRetrace(unsigned int retrace); // called at the start of each retrace of the TV: shows the next frame. retrace: how many there were
int RS_frameQueueOnPictureDrawn(unsigned int marker, unsigned int user); // a MarkerFunction: the chip has finished a picture
int RS_frameQueueOnIdle(unsigned int marker, unsigned int user); // a MarkerFunction: the chip has done all commands
void RS_frameQueueMeasureColor(FrameQueue *queue, const void *pixels); // measures the color of a frame
void RS_frameQueueShowFrame(FrameQueue *queue, void *pixels, unsigned int retrace); // shows a frame from this retrace on
void RS_frameQueueFinishPicture(FrameQueue *queue); // a picture is ready

void fn_8002D404(void *pixels); // the picture that the TV shows next
void fn_8002D470(int is_black); // whether it shows nothing but black

}

// Returns whether they were on before.
inline bool RS_disableInterrupts() { return OSDisableInterrupts() != 0; }

// Waits until the graphics chip has less than this many pictures to finish.
inline void RS_waitForPictures(FrameQueue *queue, int most)
{
    void *message;
    bool were_enabled = RS_disableInterrupts();

    while (queue->waiting_count >= most) {
        queue->is_waiting = 1;
        OSRestoreInterrupts(were_enabled);
        OSReceiveMessage(&queue->queue, &message, OS_MESSAGE_BLOCK);
        were_enabled = RS_disableInterrupts();
    }
    OSRestoreInterrupts(were_enabled);
}

#endif
