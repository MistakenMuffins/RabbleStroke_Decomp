#ifndef LIGHT_GLOW_H
#define LIGHT_GLOW_H

// The glow around a lamp: a flat picture that is drawn over everything else while the lamp can be seen.

#include "graphics/frame_queue.h"
#include "shading/texture_priority.h"
#include "math/vector.h"

struct ViewCamera;

// Asks the graphics chip whether a point is hidden behind something. The answer comes later, for all views at once.
struct PointTest {
    const Vec3 *position;
    unsigned char visible_views; // one bit for each view
    unsigned char answered_views; // likewise
    unsigned char waiting_views; // likewise
    unsigned char asked_views; // likewise: those whose depth buffer will be read
    unsigned short frame; // ShadingState::frame_count when that was asked for
    unsigned short unk_a;
    unsigned int depth_index[2]; // for each view: where the point is in the depth buffer
    unsigned int depth[2]; // for each view: how far away the point is, as the depth buffer has it
    PointTest *next; // the ones that run

    ~PointTest(); // takes it off the list of those that run

    // Takes it off the list of those that run.
    void RS_stop();

    bool RS_isAnswered(int view) const { return answered_views >> view & 1; }
    bool RS_isVisible(int view) const { return visible_views >> view & 1; }
};

enum { LIGHT_GLOW_TEXTURE_COUNT = 7, LIGHT_GLOW_PICTURE_COUNT = 256 };

struct LightGlowType {
    float offset; // from the lamp, in the direction in which it shines
    float size;
    float turn; // factor: the picture is rotated by where on the screen it stands
    float dazzle_range; // nearer than this the lamp can dazzle; 0: it never does
    unsigned char grows; // while it dazzles
    unsigned char alpha;
    int texture; // 0 to 6
    unsigned char unk_18[4];
    float test_offset; // from there to the point that is tested
};

struct LightGlow {
    float opacity[2]; // for each view
    unsigned char is_visible[2];
    unsigned char is_dazzling[2]; // the lamp shines right into the camera
    float scale[2];
    PointTest test;
    Vec3 test_position;
    unsigned char needs_test;

    LightGlow() NAMED(LightGlow__ctor);
    ~LightGlow() {}
};

// A glow that will be drawn in this frame.
struct LightGlowPicture {
    LightGlowPicture *next;
    float x; // on the screen, -1 to 1
    float y;
    float angle; // in radians
    float size;
    unsigned char alpha;
};

extern "C" {

extern LightGlowPicture *free_light_glow_pictures; // the first one that is not used
extern LoadedTexture light_glow_textures[LIGHT_GLOW_TEXTURE_COUNT];
extern LightGlowPicture light_glow_picture_pool[LIGHT_GLOW_PICTURE_COUNT];
extern const char *const light_glow_texture_names[LIGHT_GLOW_TEXTURE_COUNT]; // the names of the textures
extern LightGlowPicture *light_glow_pictures_to_draw[2][LIGHT_GLOW_TEXTURE_COUNT]; // the ones to draw: for each view and texture

extern PointTest *running_point_tests; // those that run

int RS_pointTestsCompareDepths(unsigned int marker, unsigned int user); // a MarkerFunction that reads the depth buffer
PointTest *RS_pointTestInit(PointTest *test, const Vec3 *position); // prepares it; returns it
void RS_pointTestStart(PointTest *test); // starts it, if it is not running
void RS_pointTestStop(PointTest *test); // takes it off the list of those that run
void RS_lightGlowUpdate(LightGlow *glow, const LightGlowType *type, float seconds); // fades it in or out
void RS_lightGlowsDraw(int view); // draws them
void RS_lightGlowAddPicture(LightGlow *glow, const Vec3 *position, const Vec3 *direction, ViewCamera *camera, int view,
    const LightGlowType *type);
void RS_lightGlowsClear(); // drops all glows that were to be drawn

}

inline void PointTest::RS_stop()
{
    if (running_point_tests) {
        bool were_enabled = RS_disableInterrupts();

        if (running_point_tests != this) {
            PointTest *previous = 0;

            for (PointTest *test = running_point_tests; test; previous = test, test = test->next) {
                if (test == this) {
                    previous->next = next;
                    break;
                }
            }
        } else {
            running_point_tests = next;
        }
        OSRestoreInterrupts(were_enabled);
    }
}

// Nothing is to be drawn, all pictures are free.
inline void RS_lightGlowFreeAll()
{
    unsigned int i;
    for (i = 1; i < LIGHT_GLOW_PICTURE_COUNT; i++)
        light_glow_picture_pool[i - 1].next = &light_glow_picture_pool[i];
    light_glow_picture_pool[i - 1].next = 0;
    free_light_glow_pictures = light_glow_picture_pool;

    for (unsigned int view = 0; view < 2; view++) {
        for (unsigned int texture = 0; texture < LIGHT_GLOW_TEXTURE_COUNT; texture++)
            light_glow_pictures_to_draw[view][texture] = 0;
    }
}

#endif
