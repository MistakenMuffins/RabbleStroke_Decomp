#ifndef DISPLAY_LIST_H
#define DISPLAY_LIST_H

#include "common.h"
#include "math/vector.h"

// The commands of the graphics chip that code of the game writes by itself, and the numbers of its registers.
enum {
    DISPLAY_LIST_NOP = 0, // nothing: fills up the list
    DISPLAY_LIST_LOAD_XF = 0x10, // a register of the part that transforms
    DISPLAY_LIST_LOAD_POSITION_MATRIX = 0x20, // these two from an array (fn_7F637410)
    DISPLAY_LIST_LOAD_NORMAL_MATRIX = 0x28,
    DISPLAY_LIST_CALL = 0x40, // the commands of another list
    DISPLAY_LIST_LOAD_BP = 0x61, // a register of the part that draws
    DISPLAY_LIST_QUADS = 0x80, // each with the first vertex format
    DISPLAY_LIST_TRIANGLES = 0x90,
    DISPLAY_LIST_TRIANGLE_STRIP = 0x98,
    DISPLAY_LIST_TRIANGLE_FAN = 0xa0,
    DISPLAY_LIST_LINES = 0xa8,
    DISPLAY_LIST_LINE_STRIP = 0xb0,
    DISPLAY_LIST_POINTS = 0xb8,
    CP_POSITION_ARRAY = 0x8a0, // 8: the next number is for the part that reads the vertices, a0: where its positions are
    XF_CLIP_DISABLE = 0x1005,
    XF_PROJECTION_LAST = 0x1025, // the last of the six numbers of the projection
    BP_TEXTURE_PIXELS = 0x94000000, // where the first texture is; the number of the register is in the upper 8 bits
    BP_NEXT_REGISTER = 0x01000000,
    BP_LINE_POINT_SIZE = 0x22000000 | 5 << 16 | 5 << 19, // the width of lines, and that of points << 8, in sixths of a pixel; pictures lie over all of it
    BP_STAGE_COLOR = 0xe0000000, // laid out as the constant colors
    BP_CONSTANT_COLOR = 0xe0800000, // the red and alpha of the first one; blue and green are in the next register
    CACHED_MEMORY = 0x80000000 // where the processor sees the memory that starts at 0 for the chip
};

// Writes the commands of a display list for the graphics chip.
struct DisplayListWriter {
    u8 *&cursor;
    unsigned char unk_4[3]; // UNUSED

    DisplayListWriter(u8 *&target) : cursor(target) {}

    void RS_write(u8 value) { *cursor++ = value; }

    void RS_write(u16 value)
    {
        *(u16 *)cursor = value;
        cursor += sizeof(u16);
    }

    void RS_write(u32 value)
    {
        *(u32 *)cursor = value;
        cursor += sizeof(u32);
    }

    void RS_write(float value)
    {
        union {
            float number;
            u32 bits;
        } word;

        word.number = value;
        *(u32 *)cursor = word.bits;
        cursor += sizeof(u32);
    }

    void RS_begin(u8 primitive, u16 count)
    {
        RS_write(primitive);
        RS_write(count);
    }

    void RS_write(float x, float y, float z)
    {
        RS_write(x);
        RS_write(y);
        RS_write(z);
    }

    void RS_write(u8 r, u8 g, u8 b, u8 a)
    {
        RS_write(r);
        RS_write(g);
        RS_write(b);
        RS_write(a);
    }

    void RS_writeShort(short value)
    {
        *(short *)cursor = value;
        cursor += sizeof(short);
    }

    // A place with 16 bits for each number.
    void RS_writePlace(short x, short y, short z)
    {
        RS_writeShort(x);
        RS_writeShort(y);
        RS_writeShort(z);
    }

    // A place in a picture, in the format with 8 bits for each.
    void RS_write(u8 s, u8 t)
    {
        RS_write(s);
        RS_write(t);
    }

    // Makes a texture, one of the first four, show other pixels.
    void RS_setPixels(u32 texture, const void *pixels)
    {
        RS_write((u8)DISPLAY_LIST_LOAD_BP);
        RS_write((u32)(BP_TEXTURE_PIXELS + (texture << 24) | ((u32)pixels - CACHED_MEMORY) >> 5));
    }

    void RS_loadDrawRegister(u32 value) // the number of the register is in the upper 8 bits
    {
        RS_write((u8)DISPLAY_LIST_LOAD_BP);
        RS_write(value);
    }

    // Sets one of the four constant colors of the texture stages.
    void RS_setConstantColor(u32 number, Color color)
    {
        RS_loadDrawRegister((BP_CONSTANT_COLOR + (number << 25)) | color.a << 12 | color.r);
        RS_loadDrawRegister((BP_CONSTANT_COLOR + BP_NEXT_REGISTER + (number << 25)) | color.g << 12 | color.b);
    }

    // Sets one of the color registers of the texture stages. The second half is loaded three times.
    void RS_setStageColor(u32 number, Color color)
    {
        u32 red_alpha = color.r | color.a << 12 | (BP_STAGE_COLOR + (number << 25));
        u32 blue_green = color.b | color.g << 12 | (BP_STAGE_COLOR + BP_NEXT_REGISTER + (number << 25));

        RS_loadDrawRegister(red_alpha);
        RS_loadDrawRegister(blue_green);
        RS_loadDrawRegister(blue_green);
        RS_loadDrawRegister(blue_green);
    }

    void RS_loadTransformRegister(u32 number, u32 value)
    {
        RS_write((u8)DISPLAY_LIST_LOAD_XF);
        RS_write(number);
        RS_write(value);
    }
};

#define RS_WRITE_VECTOR(writer, vector) (writer).RS_write((vector).u.values[0], (vector).u.values[1], (vector).u.values[2])

// Write a corner of a particle: its middle and a corner as seen from there.
#define RS_WRITE_SUM(writer, middle, corner) \
    (writer).RS_write((middle).u.values[0] + (corner).u.values[0], (middle).u.values[1] + (corner).u.values[1], \
                      (middle).u.values[2] + (corner).u.values[2])
#define RS_WRITE_DIFFERENCE(writer, middle, corner) \
    (writer).RS_write((middle).u.values[0] - (corner).u.values[0], (middle).u.values[1] - (corner).u.values[1], \
                      (middle).u.values[2] - (corner).u.values[2])

// Writes a whole square: all corners in one color, each with its corner of the picture. RS_WRITE_SQUARE_CORNERS leaves out the start of the command.
// corner_a and corner_b are two corners next to each other, as seen from the middle.
#define RS_WRITE_SQUARE_CORNERS(writer, middle, corner_a, corner_b, r, g, b, a) \
    { \
        RS_WRITE_SUM(writer, middle, corner_a); \
        (writer).RS_write(r, g, b, a); \
        (writer).RS_write((u8)0, (u8)0); \
        RS_WRITE_SUM(writer, middle, corner_b); \
        (writer).RS_write(r, g, b, a); \
        (writer).RS_write((u8)1, (u8)0); \
        RS_WRITE_DIFFERENCE(writer, middle, corner_a); \
        (writer).RS_write(r, g, b, a); \
        (writer).RS_write((u8)1, (u8)1); \
        RS_WRITE_DIFFERENCE(writer, middle, corner_b); \
        (writer).RS_write(r, g, b, a); \
        (writer).RS_write((u8)0, (u8)1); \
    }
#define RS_WRITE_SQUARE(writer, middle, corner_a, corner_b, r, g, b, a) \
    { \
        (writer).RS_begin(DISPLAY_LIST_QUADS, 4); \
        RS_WRITE_SQUARE_CORNERS(writer, middle, corner_a, corner_b, r, g, b, a); \
    }

// The same for smoke that is lit: each corner has the number of its normal as well.
#define RS_WRITE_LIT_SQUARE_CORNERS(writer, middle, normal, corner_a, corner_b, r, g, b, a) \
    { \
        RS_WRITE_SUM(writer, middle, corner_a); \
        (writer).RS_write((u16)(normal)); \
        (writer).RS_write(r, g, b, a); \
        (writer).RS_write((u8)0, (u8)0); \
        RS_WRITE_SUM(writer, middle, corner_b); \
        (writer).RS_write((u16)(normal)); \
        (writer).RS_write(r, g, b, a); \
        (writer).RS_write((u8)1, (u8)0); \
        RS_WRITE_DIFFERENCE(writer, middle, corner_a); \
        (writer).RS_write((u16)(normal)); \
        (writer).RS_write(r, g, b, a); \
        (writer).RS_write((u8)1, (u8)1); \
        RS_WRITE_DIFFERENCE(writer, middle, corner_b); \
        (writer).RS_write((u16)(normal)); \
        (writer).RS_write(r, g, b, a); \
        (writer).RS_write((u8)0, (u8)1); \
    }
#define RS_WRITE_LIT_SQUARE(writer, middle, normal, corner_a, corner_b, r, g, b, a) \
    { \
        (writer).RS_begin(DISPLAY_LIST_QUADS, 4); \
        RS_WRITE_LIT_SQUARE_CORNERS(writer, middle, normal, corner_a, corner_b, r, g, b, a); \
    }

// The same as RS_WRITE_SQUARE without a color.
#define RS_WRITE_PLAIN_SQUARE(writer, middle, corner_a, corner_b) \
    { \
        (writer).RS_begin(DISPLAY_LIST_QUADS, 4); \
        RS_WRITE_SUM(writer, middle, corner_a); \
        (writer).RS_write((u8)0, (u8)0); \
        RS_WRITE_SUM(writer, middle, corner_b); \
        (writer).RS_write((u8)1, (u8)0); \
        RS_WRITE_DIFFERENCE(writer, middle, corner_a); \
        (writer).RS_write((u8)1, (u8)1); \
        RS_WRITE_DIFFERENCE(writer, middle, corner_b); \
        (writer).RS_write((u8)0, (u8)1); \
    }

// Writes the rest of a corner that mixes two pictures, behind its place: two colors and its place in the pictures. The first color is black, and its alpha,
// blend, says how much there is of the first picture; the second one is the tint. With scattering the colors are left out. black has to be a variable that is 0.
#define RS_WRITE_BLENDED_CORNER(writer, scattering, black, blend, tint, alpha, s, t) \
    { \
        if (!(scattering)) { \
            (writer).RS_write(black, black, black, blend); \
            (writer).RS_write((tint).r, (tint).g, (tint).b, alpha); \
        } \
        (writer).RS_write(s, t); \
    }

// Works out the axes of a square that faces the camera. facing: from the camera to the world; sine and cosine: of the angle that it is
// turned by.
#define RS_SET_FACING_AXES(right, up, facing, sine, cosine) \
    { \
        (right).u.values[0] = (sine) * (facing)[0][0] + (cosine) * (facing)[0][1]; \
        (right).u.values[1] = (sine) * (facing)[1][0] + (cosine) * (facing)[1][1]; \
        (right).u.values[2] = (sine) * (facing)[2][0] + (cosine) * (facing)[2][1]; \
        (up).u.values[0] = (sine) * (facing)[0][1] - (cosine) * (facing)[0][0]; \
        (up).u.values[1] = (sine) * (facing)[1][1] - (cosine) * (facing)[1][0]; \
        (up).u.values[2] = (sine) * (facing)[2][1] - (cosine) * (facing)[2][0]; \
    }

// The same with a factor for the width.
#define RS_SET_SQUISHED_AXES(right, up, facing, sine, cosine, width) \
    { \
        (right).u.values[0] = (sine) * (facing)[0][0] * (width) + (cosine) * (facing)[0][1] * (width); \
        (right).u.values[1] = (sine) * (facing)[1][0] * (width) + (cosine) * (facing)[1][1] * (width); \
        (right).u.values[2] = (sine) * (facing)[2][0] * (width) + (cosine) * (facing)[2][1] * (width); \
        (up).u.values[0] = (sine) * (facing)[0][1] - (cosine) * (facing)[0][0]; \
        (up).u.values[1] = (sine) * (facing)[1][1] - (cosine) * (facing)[1][0]; \
        (up).u.values[2] = (sine) * (facing)[2][1] - (cosine) * (facing)[2][0]; \
    }

// Works out two corners of a square with these axes, as seen from its middle; the other two are opposite.
#define RS_SET_CORNERS(corner_a, corner_b, right, up, half_size) \
    { \
        (corner_b).u.values[0] = (half_size) * ((right).u.values[0] + (up).u.values[0]); \
        (corner_b).u.values[1] = (half_size) * ((right).u.values[1] + (up).u.values[1]); \
        (corner_b).u.values[2] = (half_size) * ((right).u.values[2] + (up).u.values[2]); \
        (corner_a).u.values[0] = (half_size) * ((up).u.values[0] - (right).u.values[0]); \
        (corner_a).u.values[1] = (half_size) * ((up).u.values[1] - (right).u.values[1]); \
        (corner_a).u.values[2] = (half_size) * ((up).u.values[2] - (right).u.values[2]); \
    }

#endif
