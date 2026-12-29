#ifndef FEEDBACK_TEXTURE_H
#define FEEDBACK_TEXTURE_H

// A texture that looks like moving gas. Each time it is drawn, two pictures are turned and moved over each other, then the texture itself, as it was the
// last time, is added a little larger and turned; the result becomes the texture.

#include "shading/texture_priority.h"
#include "graphics/viewport.h"

enum { FEEDBACK_TEXTURE_SOURCES = 2 };

// What it looks like: FeedbackTexture::kind.
enum { FEEDBACK_TEXTURE_KINDS = 4 };

struct FeedbackTexture {
    TextureObject texture;
    TextureObject sources[FEEDBACK_TEXTURE_SOURCES]; // the pictures that it is made of; both are used twice
    void *pixels;
    unsigned short width;
    unsigned short height;
    unsigned char is_grey; // it has no colors, only 4 or 8 bits for each pixel
    unsigned char unk_69;
    unsigned char has_second_source;
    unsigned char second_strength; // 0 to 255: how much of the second picture there is
    int is_turning_evenly; // else the two pictures turn forward and back
    float turn[2]; // of each of the two: degrees per second, or the most it turns to each side, in hundredths of a full turn
    float drift[2]; // how far each one moves, as a part of its size
    float flicker_speed; // of its brightness, which is 205 of 255 in the middle
    float flicker; // how much brighter and darker it gets
    int is_feedback_even; // else the feedback changes with the time
    float feedback_turn_speed;
    float feedback_turn; // in degrees
    float feedback_zoom_speed_x;
    float feedback_zoom_speed_y;
    float feedback_zoom_x; // so much is added to half of the size of what is seen of it: below 0 it is drawn larger
    float feedback_zoom_y;
    float feedback_offset_x;
    float feedback_offset_y;
    unsigned char feedback_brightness; // 255: as bright as it was
    unsigned char feedback_alpha; // only where the green is above this it is added
    unsigned char kind;
    unsigned char unk_af;

    FeedbackTexture(unsigned short width, unsigned short height, int format) NAMED(FeedbackTexture__ctor);
    ~FeedbackTexture();
    void RS_setSource(int index, const char *name) NAMED(FeedbackTexture__RS_setSource);
    void RS_setKind(int new_kind) NAMED(FeedbackTexture__RS_setKind); // sets all the numbers
    void RS_update() NAMED(FeedbackTexture__RS_update); // draws it again
};

extern "C" {

extern Viewport *feedback_texture_viewport; // for drawing into the texture
void RS_feedbackTexturesInit();
void RS_feedbackTextureDrawSquare(); // draws a square from -1 to 1 with the whole texture
void RS_feedbackTextureSetupDraw(); // sets up the graphics chip for that

}

#endif
