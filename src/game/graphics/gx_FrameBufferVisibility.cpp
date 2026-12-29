#include "effects/light_glow.h"
#include "graphics/view.h"
#include "graphics/viewport.h"
#include "graphics_library.h"
#include "math_asm.h"

#define DEPTH_BUFFER ((const volatile unsigned int *)0xc8400000)

enum { DEPTHS_ARE_PACKED = 0x20000000 }; // for RS_pointTestsCompareDepths: with antialiasing the depth buffer has 16 bits for each depth, not 24

extern "C" {

// Goes on with the tests whether a point can be seen, for one view that has just been drawn: finds out where each point is in the depth buffer, and asks the
// graphics chip to tell when it has got so far. A point that isn't between the near and the far end of the view is answered at once: it can't be seen.
void RS_pointTestsUpdateView(int view)
{
    PointTest *test = running_point_tests;
    int count = 0;
    ViewCamera *camera = RS_viewGet(view)->camera;
    Viewport *viewport = RS_viewGet(view)->viewport;
    unsigned short frame = shading_state->frame_count;
    int bit = 1 << view;

    while (test) {
        if (!(test->asked_views & bit) && (test->waiting_views & bit)) {
            Vec3 screen;

            RS_cameraProject(camera, &screen, test->position, 0, 0);
            if (screen.u.values[2] >= 0.0f || !(screen.u.values[2] > -1.0f)) {
                test->answered_views |= bit;
                test->waiting_views &= ~bit;
                if (!test->waiting_views) {
                    bool were_enabled = RS_disableInterrupts();
                    PointTest *next = test->next;

                    test->RS_stop();
                    test = next;
                    OSRestoreInterrupts(were_enabled);
                    continue;
                }
            } else {
                int x;
                int y;

                screen.u.values[0] = RS_clamp(screen.u.values[0], -1.0f, 1.0f);
                screen.u.values[1] = RS_clamp(screen.u.values[1], -1.0f, 1.0f);
                RS_viewportPlaceToPixels(viewport, &x, &y, &screen.u.parts.xy);
                y -= viewport->strip_top;
                test->depth_index[view] = (y << 10) + (x & ~1); // a line of the depth buffer has 1024 words
                test->depth[view] = (unsigned int)((screen.u.values[2] + 1.0f) * 16777215.0f); // the highest number with 24 bits
                count++;
                test->frame = frame;
            }
            test->asked_views |= bit;
        }
        test = test->next;
    }
    if (count > 0) {
        unsigned int user = view | frame << 8 | viewport->z_format << 30;
        FrameQueue *queue = tv_frame_queue;

        if (viewport->pixel_format == PIXELS_RGB565_DEPTH_16)
            user |= DEPTHS_ARE_PACKED;
        RS_commandMarkersAdd(queue->markers, RS_pointTestsCompareDepths, user, "vis");
    }
}

// The graphics chip has got to the place where the depth of points was asked for: compares them with the depth buffer. A test that has an answer for all views stops.
// user: the view, the frame << 8, DEPTHS_ARE_PACKED or not, the format of these depths << 30.
//
// The console's hardware lets the processor read the picture that the graphics chip is working on, which lies in the chip's own memory, as if it were normal
// memory. It starts at 0x08000000, and bit 22 (0x00400000) chooses the depths instead of the colors: 0x08400000. The processor sees every physical address past
// its cache at 0xC0000000 more: 0xC8400000. Past the cache, because the graphics chip changes the depths all the time and the newest one is asked for.
int RS_pointTestsCompareDepths(unsigned int, unsigned int user)
{
    PointTest *test = running_point_tests;
    int view = user & 0xff;
    int frame = user >> 8 & 0xffff;
    int is_packed = user >> 29 & 1;
    int format = user >> 30;
    int bit = 1 << view;
    const volatile unsigned int *depth_buffer = DEPTH_BUFFER;

    while (test) {
        if (test->frame + 1 < frame) {
            // It is too late for this one: it counts as hidden.
            test->waiting_views = 0;
            test->answered_views |= bit;
        } else {
            if (test->frame != frame || !(test->asked_views & test->waiting_views & bit))
                goto next;

            unsigned int depth = depth_buffer[test->depth_index[view]];

            if (is_packed)
                depth = fn_7F638024(depth, format);

            int visible_views = test->visible_views;

            if (test->depth[view] <= depth)
                visible_views |= bit;
            test->visible_views = visible_views;
            test->answered_views |= bit;
            test->waiting_views &= ~bit;
            if (test->waiting_views)
                goto next;
        }

        {
            PointTest *following = test->next;

            test->RS_stop();
            test = following;
        }
        continue;

next:
        test = test->next;
    }
    return 1;
}

// Prepares a test whether a point can be seen. The test keeps position, and so follows the point if that moves.
PointTest *RS_pointTestInit(PointTest *test, const Vec3 *position)
{
    test->waiting_views = 0;
    test->asked_views = 0;
    test->visible_views = 0;
    test->answered_views = 0;
    test->position = position;
    return test;
}

}

// Destructor of a test whether a point can be seen: takes it off the list of those that run.
PointTest::~PointTest()
{
    RS_pointTestStop(this);
}

extern "C" {

// Takes a test whether a point can be seen off the list of those that run.
void RS_pointTestStop(PointTest *test)
{
    test->RS_stop();
}

// Starts a test whether a point can be seen, for all views, if it is not running yet.
void RS_pointTestStart(PointTest *test)
{
    if (!test->waiting_views) {
        bool were_enabled = RS_disableInterrupts();

        test->asked_views = 0;
        test->answered_views = 0;
        test->visible_views = 0;
        test->waiting_views = (1 << RS_viewGetCount()) - 1;
        test->next = running_point_tests;
        running_point_tests = test;
        OSRestoreInterrupts(were_enabled);
    }
}

}
