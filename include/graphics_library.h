#ifndef GRAPHICS_LIBRARY_H
#define GRAPHICS_LIBRARY_H

// What the game calls in the console's graphics library, the types for it, and the port of the graphics chip. More of its functions are declared where they are used
// (tev.h, light_set.h, texture_cache.h, texture_priority.h).

#include "common.h"
#include "graphics_numbers.h"
#include "math/vector.h"

typedef struct SignedColor {
    s16 r;
    s16 g;
    s16 b;
    s16 a;
} SignedColor;

typedef union FifoPort {
    u8 as_u8;
    signed char as_s8;
    s16 as_s16;
    u16 as_u16;
    u32 as_u32;
    float as_f32;
    Pair as_pair;
} FifoPort;

// A picture as the graphics chip reads it
typedef struct TextureObject {
    u32 unk_0;
    u32 unk_4;
    u32 size;
    u32 address; // physical, in units of 32 bytes
    u32 unk_10;
    u32 unk_14;
    u32 unk_18;
    u16 unk_1c;
    u8 unk_1e;
    u8 unk_1f;
} TextureObject;

typedef struct PaletteObject {
    u32 unk_0;
    u32 unk_4;
    u16 unk_8;
} PaletteObject;

// A part of the chip's own memory for textures
typedef struct TextureRegion {
    u32 unk_0;
    u32 unk_4;
    u16 unk_8;
    u16 unk_a;
    u8 unk_c;
    u8 unk_d;
} TextureRegion;

typedef struct PaletteRegion {
    u32 unk_0;
    PaletteObject unk_4;
} PaletteRegion;

// They choose the region for a texture or a palette. The game has its own two (texture_cache.h).
typedef TextureRegion *(*TextureRegionCallback)(TextureObject *texture, s32 texture_map);
typedef PaletteRegion *(*PaletteRegionCallback)(u32 palette);

// A buffer for the commands of the graphics chip
typedef struct GXFifoObj {
    u32 unk_0[32];
} GXFifoObj;

// A light as the graphics chip gets it
typedef struct LightObject {
    u32 unk_0[3];
    struct Color unk_c;
    float unk_10[3];
    float unk_1c[3];
    float unk_28[3];
    float unk_34[3];
} LightObject;

// How the picture gets to the TV
struct GXRenderModeObj {
    int tv_mode;
    u16 frame_buffer_width;
    u16 picture_height; // of what is drawn
    u16 frame_buffer_height;
    u16 x;
    u16 y;
    u16 width; // these are in the units of the TV
    u16 height;
    int frame_buffer_mode;
    u8 has_field_rendering;
    u8 has_antialiasing;
    u8 sample_pattern[12][2];
    u8 filter[7];
};

// The kind of TV
enum { TV_FORMAT_PAL = 1, TV_FORMAT_EURGB60 = 5 };

// What the library remembers of the chip's registers, as far as the game changes it, too.
typedef struct GraphicsState {
    u16 unk_0;
    u16 bp_not_sent; // 0 after one of the registers for pixels or textures has been sent
    u32 unk_4[310];
    float projection[6];
    u32 unk_4f4[8];
    u32 image_0[8]; // for each texture map the size and format that the chip has, as in TextureObject::size
    u32 unk_534[30];
    u32 dirty_state; // what fn_7F638140 has to send before the next vertices
} GraphicsState;

extern "C" {

extern volatile FifoPort GXWGFifo[]; // the port through which the graphics chip gets its commands
extern GraphicsState *gx_state;

void fn_7F6358D4(GXFifoObj *fifo, u32 high, u32 low); // when the processor has to wait, and when it goes on
void fn_7F6358E0(GXFifoObj *fifo); // the processor writes its commands there from now on
void fn_7F635A08(GXFifoObj *fifo); // the graphics chip reads its commands from there
void fn_7F635B80(GXFifoObj *fifo); // notes how far the processor has written
GXFifoObj *fn_7F6360A0(void); // the buffer that the processor writes to
GXFifoObj *fn_7F6360A8(void); // the one that the chip reads
void fn_7F6377FC(void); // sends all commands that still wait in the processor
void fn_7F635CAC(GXFifoObj *fifo, void **read, void **write); // the places where the next command is read and written
void fn_7F635D98(void *position); // the chip stops when it gets there
void fn_7F635E24(void); // it does not stop there any more
void fn_7F637C1C(void); // a command that calls the function below when the chip gets to it
typedef void (*DrawDoneCallback)(void);
DrawDoneCallback fn_7F637EEC(DrawDoneCallback callback); // returns the one before
void fn_7F637B68(u16 token); // the callback below is called when the chip gets here
typedef void (*TokenCallback)(u16 token);
TokenCallback fn_7F637E20(TokenCallback callback); // returns the one before
void fn_7F638140(void); // sends what GraphicsState::dirty_state asks for
// Describes a picture without a palette.
void fn_7F63999C(TextureObject *texture, void *pixels, u16 width, u16 height, u32 format, s32 wrap_s, s32 wrap_t, u8 has_mipmaps);
void fn_7F63A094(TextureObject *texture, TextureRegion *region, s32 texture_map); // a texture map gets a picture whose region is known already
TextureRegionCallback fn_7F63A658(TextureRegionCallback callback); // returns the old one
PaletteRegionCallback fn_7F63A66C(PaletteRegionCallback callback); // returns the old one
void fn_7F63A334(TextureRegion *region, u8 has_32_bits, u32 even_address, s32 even_size, u32 odd_address, s32 odd_size); // a region that is used as a cache
void fn_7F63A4AC(PaletteRegion *region, u32 address, s32 size); // a place for a palette
void fn_7F63AE54(s32 stage, s32 indirect_stage, s32 format, s32 bias, s32 matrix, s32 wrap_s, s32 wrap_t, u8 add_previous, u8 unmodified_lod,
    s32 alpha); // how a stage moves its texture coordinates by one of these textures

void GXClearVtxDesc(void);
void GXSetVtxDesc(int attribute, int type);
void GXSetVtxAttrFmt(int format, int attribute, int count, int type, int fraction_bits);
void GXBegin(int primitive, int format, int count);
void GXSetLineWidth(int width, int texture_offset);
void GXSetPointSize(int size, int texture_offset);
void GXEnableTexOffsets(int texture_coord, int lines, int points);
void GXCallDisplayList(void *list, unsigned int size);
void GXLoadPosMtxImm(const float matrix[3][4], int id);
void GXLoadNrmMtxImm(const float matrix[3][4], int id);
void GXLoadTexMtxImm(const float matrix[3][4], unsigned int id, int type);
void GXSetCurrentMtx(int matrix);
void fn_7F63C510(int index, int id); // takes a matrix for positions from the array of ARRAY_POSITION_MATRICES
void fn_7F63C6AC(int index, int id, int type); // the same for texture coordinates

void GXSetNumTevStages(int stages);
void fn_7F63B464(int stage, int a, int b, int c, int d); // the four inputs for the color: GX_CC_
void fn_7F63B4A8(int stage, int a, int b, int c, int d); // and for the alpha: GX_CA_
void fn_7F63B4EC(int stage, int operation, int bias, int scale, int clamp, int result); // what the stage does with them; result: GX_TEV
void fn_7F63B554(int stage, int operation, int bias, int scale, int clamp, int result); // the same for the alpha
void fn_7F63B728(int stage, int constant); // COLOR_CONSTANT_
void fn_7F63B784(int stage, int constant); // ALPHA_CONSTANT_
void fn_7F63B978(int stage, int texture_coord, int texture_map, int color); // the texture and the color channel that a stage gets
void fn_7F63B828(int table, int red, int green, int blue, int alpha); // one of the tables that exchange the parts of a color: GX_CH_
void fn_7F63B638(int tev_register, SignedColor color); // a color register, also with parts below 0 or above 255
void RS_constantColorSetRgba(int constant, u8 r, u8 g, u8 b, u8 a); // one of the four constant colors, if it changes
void fn_7F637410(int attribute, const void *array, u8 stride); // where the chip finds what vertices or matrices have as numbers; ATTRIBUTE_ or ARRAY_
void fn_7F63749C(void); // the chip reads these arrays again
void GXSetNumTexGens(unsigned char texture_coords);
void GXSetTexCoordGen2(int coord, int function, int source, int matrix, int normalize, int post_matrix);
void GXSetBlendMode(int type, int source_factor, int destination_factor, int logic_op);
void GXSetZMode(int enable, int function, int update);
void GXSetAlphaCompare(int function_0, int reference_0, int operation, int function_1, int reference_1);
void GXSetZCompLoc(int before_texture);
void GXSetCullMode(int mode);
void GXSetTevColor(int tev_register, struct Color color);
void GXSetChanAmbColor(int channel, struct Color color);
void GXSetChanMatColor(int channel, struct Color color);
void GXSetNumChans(int channels);
void fn_7F63965C(int channel, int enable, int ambient_source, int material_source, int light_mask, int diffuse,
                 int attenuation); // how one of the CHANNEL_ gets its color, and by which lights
void fn_7F63B268(int stages); // how many textures are read only to move the coordinates of others
void fn_7F63B17C(int indirect_stage, int texture_coord, int texture_map); // the texture and the coordinates for one of them
void fn_7F63AEC0(int matrix, float offset_matrix[2][3], signed char scale_exponent); // one of the three matrices for such offsets
void fn_7F63B338(int stage); // the same as for the stage before
void fn_7F63B28C(int stage); // the stage does not move its texture coordinates
void fn_7F63B038(int indirect_stage, int scale_s, int scale_t); // divides the coordinates for such a texture by 2, 4 and so on
void fn_7F63B2D4(int stage, int indirect_stage, int is_signed, int replaces, int matrix); // the stage's coordinates are moved, or replaced, by the offsets
void GXSetScissor(unsigned int x, unsigned int y, unsigned int width, unsigned int height);
void GXSetClipMode(int clip_mode);
void fn_7F638424(int is_on); // for what lies flat on a surface: it takes its depth from that one
void fn_7F63C8C0(int x, int y); // moves the picture against the part that is drawn
void fn_7F63C390(const float matrix[4][4], int type); // type 0: with perspective, 1: without
void fn_7F63C794(float x, float y, float width, float height, float near, float far); // the part of the picture that is drawn to, and its range of depths
void fn_7F63C7DC(float scale, float offset); // changes the depth of everything that is drawn afterwards
void fn_7F63BB3C(int type, float start, float end, float near, float far, struct Color color); // type 0: no fog
void GXSetPixelFmt(int pixel_format, int z_format);
void fn_7F637768(int setting, u32 value); // a setting of the library itself
void fn_7F63C10C(u8 field_mode, u8 half_aspect_ratio); // for a picture that has only every second line
void fn_7F63C0D4(u8 odd_lines, u8 even_lines); // which lines are written
void fn_7F637D10(int mode); // what the processor gets as the alpha when it reads the picture
void fn_7F63A610(void); // the chip forgets all textures that it has in its caches
void fn_7F63A210(void *texture, int texture_map); // a texture map gets this picture
GXFifoObj *fn_7F6345FC(void *base, u32 size); // starts the chip with its first buffer for commands
void fn_7F63B384(int unk_r3); // sets one of the chip's registers for the stages (0x0f)
void fn_7F63BED8(u8 is_on); // whether the color of the picture is written
void fn_7F63BF04(u8 is_on); // whether its alpha is written
void fn_7F63C06C(u8 is_on); // for a picture with few bits for each color
void fn_7F63C098(u8 is_on, u8 alpha); // all pixels get this alpha

// The copy of the finished picture to the memory that the TV shows.
void fn_7F6384F8(u16 left, u16 top, u16 width, u16 height); // the part of the picture that is copied to a texture
void fn_7F6385A8(u16 width, u16 height, int format, u8 is_halved); // the size and format of that texture; GX_TF_ or GX_CTF_
void fn_7F638EE4(void *pixels, u8 clears); // copies it; clears: the picture is empty afterwards
void fn_7F637CB4(void); // waits until the pixels before are written
void fn_7F638B60(u8 has_antialiasing, const u8 sample_pattern[12][2], u8 has_filter, const u8 filter[7]); // how neighboring lines are mixed in a copy
float fn_7F6387E4(u16 height, u16 wanted_lines); // the factor that makes so many lines of a picture
u16 fn_7F638754(u16 height, float factor); // how many lines a factor makes
void fn_7F638A1C(float scale); // sets that factor
void fn_7F638574(u16 width, u16 height); // the size in memory
void fn_7F63847C(u16 x, u16 y, u16 width, u16 height); // the part of the picture that is copied
void fn_7F638D7C(void *frame, u8 clears); // copies it for the TV; clears: the picture is empty afterwards
void fn_7F6386FC(int clamp); // GX_CLAMP_
void fn_7F638D68(int gamma); // makes the copy brighter: 0: not at all
void fn_7F638AE8(struct Color color, u32 depth); // the color and depth of the empty picture

void fn_7F635C7C(GXFifoObj *fifo); // notes how far the chip has read
void fn_7F6357F8(GXFifoObj *fifo, void *base, u32 size); // the memory of a buffer for commands
void *fn_7F635D44(const GXFifoObj *fifo); // where that memory starts
u32 fn_7F635D4C(const GXFifoObj *fifo); // and how large it is
void fn_7F637858(void); // forgets what still waits in the processor
volatile void *fn_7F6360B0(void *memory); // what is written to the graphics chip goes to memory now; returns where to write
void fn_7F6361B8(); // it goes to the chip again
void fn_7F63C184(void *list, unsigned int size); // the commands go there from now on
unsigned int fn_7F63C24C(void); // returns how many bytes there are
void fn_7F6379F8(void); // stops the chip and throws its commands away
u32 fn_7F638024(u32 depth, s32 format); // makes 24 bits of a depth with 16 bits, as antialiased pictures have it
u32 RS_frameQueueWaitForIdle(void); // waits until the graphics chip has done all commands; returns how long that took, in ticks

// The output to the TV
int fn_8002D5EC(void); // TV_FORMAT_
typedef void (*VIRetraceCallback)(u32 count); // count: how many pictures the TV has shown
VIRetraceCallback VISetPreRetraceCallback(VIRetraceCallback callback); // called at the end of each picture; returns the one before
VIRetraceCallback VISetPostRetraceCallback(VIRetraceCallback callback); // the same, a little later

}

#endif
