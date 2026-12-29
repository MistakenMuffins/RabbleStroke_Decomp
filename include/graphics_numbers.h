#ifndef GRAPHICS_NUMBERS_H
#define GRAPHICS_NUMBERS_H

// The numbers that the graphics chip and its library know, as far as the game uses them.

// What the corners make when something is drawn
enum {
    PRIMITIVE_QUADS = 0x80,
    PRIMITIVE_TRIANGLES = 0x90,
    PRIMITIVE_TRIANGLE_STRIP = 0x98,
    PRIMITIVE_TRIANGLE_FAN = 0xA0,
    PRIMITIVE_LINES = 0xA8,
    PRIMITIVE_LINE_STRIP = 0xB0,
    PRIMITIVE_POINTS = 0xB8
};

// How much wider the texture coordinates of a line get, so that a texture fits on its width
enum {
    LINE_TEXTURE_SAME = 0, // not at all
    LINE_TEXTURE_WHOLE = 5
};

// Which sides of a surface are not drawn
enum { HIDE_NO_SIDES = 0, HIDE_FRONT_SIDES = 1, HIDE_BACK_SIDES = 2, HIDE_ALL_SIDES = 3 };

// Whether what is outside of the view is cut off
enum { CLIPPING_ON = 0, CLIPPING_OFF = 1 };

// When a pixel passes the test of its depth or alpha
enum { PASSES_IF_LESS = 1, PASSES_IF_EQUAL = 2, PASSES_IF_LESS_OR_EQUAL = 3, PASSES_IF_GREATER = 4, PASSES_IF_GREATER_OR_EQUAL = 6, PASSES_ALWAYS = 7 };

// Two tests of the alpha: whether both have to be passed, or one of them
enum { ALPHA_TESTS_BOTH = 0, ALPHA_TESTS_ONE = 1 };

// What the picture keeps of each pixel: the bits of its color, and of its depth. The last one is for antialiasing.
enum { PIXELS_RGB8_DEPTH_24 = 0, PIXELS_RGBA6_DEPTH_24 = 1, PIXELS_RGB565_DEPTH_16 = 2 };

// How the depth is stored: in equal steps, or, if it has only 16 bits, in steps that are finer far away, with 3 more so than with 2
enum { DEPTH_LINEAR = 0, DEPTH_FINER_FAR_2 = 2, DEPTH_FINER_FAR_3 = 3 };

// How a new pixel goes together with the old one
enum { GX_BM_NONE = 0, GX_BM_BLEND = 1, GX_BM_LOGIC = 2, GX_BM_SUBTRACT = 3 };

// The factors for that, first for the new pixel, then for the old one
enum { GX_BL_ZERO = 0, GX_BL_ONE = 1, GX_BL_INVSRCCLR = 3, GX_BL_SRCALPHA = 4, GX_BL_INVSRCALPHA = 5, GX_BL_DSTALPHA = 6, GX_BL_INVDSTALPHA = 7 };

// The same with their bits: 0 everywhere, those that both have, or those of the old one
enum { LOGIC_BLACK = 0, LOGIC_BOTH = 1, LOGIC_OLD = 5 };

// The parts of a color, for the table that exchanges them
enum { GX_CH_RED = 0, GX_CH_GREEN = 1, GX_CH_BLUE = 2, GX_CH_ALPHA = 3 };

// The places for matrices in the chip, by the number of their first row: for positions, for texture coordinates, and for the step after these
enum { POSITION_MATRIX_0 = 0 };
enum {
    TEXTURE_MATRIX_0 = 30,
    TEXTURE_MATRIX_1 = 33,
    TEXTURE_MATRIX_2 = 36,
    TEXTURE_MATRIX_3 = 39,
    TEXTURE_MATRIX_4 = 42,
    TEXTURE_MATRIX_5 = 45,
    TEXTURE_MATRIX_9 = 57,
    TEXTURE_MATRIX_NONE = 60 // changes nothing
};
enum {
    SECOND_MATRIX_0 = 64,
    SECOND_MATRIX_1 = 67,
    SECOND_MATRIX_2 = 70,
    SECOND_MATRIX_3 = 73,
    SECOND_MATRIX_4 = 76,
    SECOND_MATRIX_5 = 79,
    SECOND_MATRIX_6 = 82,
    SECOND_MATRIX_7 = 85,
    SECOND_MATRIX_8 = 88,
    SECOND_MATRIX_9 = 91,
    SECOND_MATRIX_10 = 94,
    SECOND_MATRIX_11 = 97,
    SECOND_MATRIX_14 = 106,
    SECOND_MATRIX_15 = 109,
    SECOND_MATRIX_18 = 118,
    SECOND_MATRIX_19 = 121,
    SECOND_MATRIX_NONE = 125 // changes nothing
};

// How texture coordinates are made: by a matrix with three rows, by one with two, moved by the relief of a texture (one number for each light), or straight
// from the red and green of a color
enum { COORDS_BY_3X4 = 0, COORDS_BY_2X4 = 1, COORDS_BY_BUMP_0 = 2, COORDS_FROM_RED_GREEN = 10 };

// And what they are made of
enum {
    COORDS_OF_POSITION = 0,
    COORDS_OF_NORMAL = 1,
    COORDS_OF_BINORMAL = 2,
    COORDS_OF_TANGENT = 3,
    COORDS_OF_TEXTURE_0 = 4,
    COORDS_OF_TEXTURE_1 = 5,
    COORDS_OF_TEXTURE_2 = 6,
    COORDS_OF_COLOR_0 = 19
};

// How many rows a matrix for texture coordinates has
enum { MATRIX_IS_3X4 = 0, MATRIX_IS_2X4 = 1 };

// Where the color of a surface, or of the light around it, comes from
enum { COLOR_OF_REGISTER = 0, COLOR_OF_VERTEX = 1 };

// How much light a surface gets by its angle: always the same, or less the more it turns away, but never less than 0
enum { DIFFUSE_NONE = 0, DIFFUSE_CLAMPED = 2 };

// How a light gets weaker: like a highlight, by its angle and distance, or not at all
enum { FALLOFF_HIGHLIGHT = 0, FALLOFF_SPOT = 1, FALLOFF_NONE = 2 };

// The colors that come from the vertices and lights: the color alone, the alpha alone, both
enum {
    CHANNEL_COLOR_0 = 0,
    CHANNEL_COLOR_1 = 1,
    CHANNEL_ALPHA_0 = 2,
    CHANNEL_ALPHA_1 = 3,
    CHANNEL_BOTH_0 = 4,
    CHANNEL_BOTH_1 = 5,
    CHANNEL_BUMP_FULL = 8, // one part of an offset, from 0 to 1
    CHANNEL_NONE = 255 // no color
};

// How a spot light gets darker to its edge
enum { SPOT_OFF = 0, SPOT_COSINE = 2, SPOT_SHARP = 4 };

// How a light gets darker with the distance
enum { DISTANCE_OFF = 0 };

// How the pixels of a texture are stored: I is brightness, A is alpha, C is a number in a palette, CMPR is compressed
enum {
    GX_TF_I4 = 0,
    GX_TF_I8 = 1,
    GX_TF_IA4 = 2,
    GX_TF_IA8 = 3,
    GX_TF_RGB565 = 4,
    GX_TF_RGB5A3 = 5,
    GX_TF_RGBA8 = 6,
    GX_TF_C4 = 8,
    GX_TF_C8 = 9,
    GX_TF_C14X2 = 10,
    GX_TF_CMPR = 14,
    TEXTURE_DEPTH_8 = 17, // these two: the upper 8 or 16 bits of the depth
    TEXTURE_DEPTH_16 = 19
};

// How the colors of a palette are stored
enum { GX_TL_IA8 = 0, GX_TL_RGB5A3 = 2 };

// What is taken of the picture when it is copied to a texture
enum { GX_CTF_R4 = 0x20, GX_CTF_RA8 = 0x23, GX_CTF_A8 = 0x27, GX_CTF_R8 = 0x28 };

// What is outside of a texture: its edge, the texture again, or its mirror image
enum { WRAP_CLAMP = 0, WRAP_REPEAT = 1, WRAP_MIRROR = 2 };

// How the pixels of a texture are mixed, and which of its smaller versions are taken
enum { FILTER_NEAREST = 0, FILTER_LINEAR = 1, FILTER_LINEAR_NEAREST_MIPMAP = 3, FILTER_LINEAR_BOTH_MIPMAPS = 5 };

// From how many places a surface takes its texture if it is seen at a flat angle, at most
enum { ANISOTROPY_1 = 0, ANISOTROPY_4 = 2 };

// For a stage without texture coordinates or without a texture, and what is added to a texture that only moves the coordinates of others
enum { GX_TEXCOORD_NULL = 255, GX_TEXMAP_NULL = 255, GX_TEX_DISABLE = 0x100 };

// The inputs of a stage for the color, a to d: the result is d + a * (1 - c) + b * c
enum {
    GX_CC_CPREV = 0, // the color that the stage before gave
    GX_CC_APREV = 1, // and its alpha
    GX_CC_C0 = 2, // the color registers and their alphas
    GX_CC_A0 = 3,
    GX_CC_C1 = 4,
    GX_CC_A1 = 5,
    GX_CC_C2 = 6,
    GX_CC_A2 = 7,
    GX_CC_TEXC = 8, // the texture
    GX_CC_TEXA = 9,
    GX_CC_RASC = 10, // the color from the vertices and lights
    GX_CC_RASA = 11,
    GX_CC_ONE = 12,
    GX_CC_HALF = 13, // 0.5
    GX_CC_KONST = 14, // the constant that the stage has: COLOR_CONSTANT_
    GX_CC_ZERO = 15
};

// And those for the alpha
enum { GX_CA_APREV = 0, GX_CA_A0 = 1, GX_CA_A1 = 2, GX_CA_A2 = 3, GX_CA_TEXA = 4, GX_CA_RASA = 5, GX_CA_KONST = 6, GX_CA_ZERO = 7 };

// What a stage does with them, what it adds, and by how much it multiplies the result
enum { GX_TEV_ADD = 0, GX_TEV_SUB = 1, GX_TEV_COMP_A8_GT = 14 };
enum { BIAS_NONE = 0, BIAS_ADD_HALF = 1, BIAS_SUBTRACT_HALF = 2 };
enum { SCALE_BY_1 = 0, SCALE_BY_2 = 1, SCALE_BY_4 = 2, SCALE_BY_HALF = 3 };

// Where a stage puts its result: for the next stage, or in one of the three color registers
enum { GX_TEVPREV = 0, GX_TEVREG0 = 1, GX_TEVREG1 = 2, GX_TEVREG2 = 3 };

// Which parts a stage gets for red, green, blue and alpha: 1 has green as the alpha (RS_gfxSetSwapTables)
enum { GX_TEV_SWAP0 = 0, GX_TEV_SWAP1 = 1 };

// The constant that a stage uses for its color: a number of eighths, one of the four constant colors, or one part of it
enum {
    COLOR_CONSTANT_1 = 0,
    COLOR_CONSTANT_7_8 = 1,
    COLOR_CONSTANT_1_4 = 6,
    COLOR_CONSTANT_K0 = 12,
    COLOR_CONSTANT_K1 = 13,
    COLOR_CONSTANT_K2 = 14,
    COLOR_CONSTANT_K3 = 15,
    COLOR_CONSTANT_K3_R = 19,
    COLOR_CONSTANT_K3_G = 23,
    COLOR_CONSTANT_K1_A = 29,
    COLOR_CONSTANT_K3_A = 31
};

// The same for its alpha
enum {
    ALPHA_CONSTANT_1 = 0,
    ALPHA_CONSTANT_1_2 = 4,
    ALPHA_CONSTANT_1_4 = 6,
    ALPHA_CONSTANT_1_8 = 7,
    ALPHA_CONSTANT_K3_R = 19,
    ALPHA_CONSTANT_K3_G = 23,
    ALPHA_CONSTANT_K3_B = 27,
    ALPHA_CONSTANT_K0_A = 28,
    ALPHA_CONSTANT_K1_A = 29,
    ALPHA_CONSTANT_K2_A = 30,
    ALPHA_CONSTANT_K3_A = 31
};

// How a stage moves its texture coordinates by the colors of another texture: which of them are counted from the middle, by which matrix they are multiplied,
// and whether the coordinates begin again at 0
enum { GX_ITB_NONE = 0, GX_ITB_ST = 3, GX_ITB_STU = 7 };
enum { INDIRECT_MATRIX_OFF = 0, INDIRECT_MATRIX_0 = 1, INDIRECT_MATRIX_1 = 2, INDIRECT_MATRIX_2 = 3, INDIRECT_MATRIX_S1 = 6, INDIRECT_MATRIX_T1 = 10 };
enum { GX_ITW_OFF = 0, GX_ITW_0 = 6 };

// Whether the line above and the one below count at the edge when the picture is copied
enum { GX_CLAMP_TOP = 1, GX_CLAMP_BOTTOM = 2 };

// What a vertex can have, and the arrays that the chip can take matrices and lights from
enum {
    ATTRIBUTE_MATRIX_NUMBER = 0,
    ATTRIBUTE_POSITION = 9,
    ATTRIBUTE_NORMAL = 10,
    ATTRIBUTE_COLOR_0 = 11,
    ATTRIBUTE_COLOR_1 = 12,
    ATTRIBUTE_TEXTURE_0 = 13,
    ATTRIBUTE_TEXTURE_1 = 14,
    ATTRIBUTE_TEXTURE_2 = 15,
    ARRAY_POSITION_MATRICES = 21,
    ARRAY_NORMAL_MATRICES = 22,
    ARRAY_TEXTURE_MATRICES = 23,
    ARRAY_LIGHTS = 24,
    ATTRIBUTE_NORMAL_AND_TANGENTS = 25
};

// How a vertex has it: not at all, itself, or as a number in an array, with 8 or 16 bits
enum { STORED_NOT = 0, STORED_DIRECTLY = 1, STORED_AS_INDEX_8 = 2, STORED_AS_INDEX_16 = 3 };

// Which parts of it are there
enum { POSITION_XY = 0, POSITION_XYZ = 1 };
enum {
    NORMAL_ALONE = 0,
    NORMAL_AND_TANGENTS = 1, // one number for all three
    NORMAL_AND_TANGENTS_3 = 2 // a number for each
};
enum { COLOR_WITHOUT_ALPHA = 0, COLOR_WITH_ALPHA = 1 };
enum { TEXTURE_ST = 1 };

// And how each of them is stored
enum { NUMBER_U8 = 0, NUMBER_S8 = 1, NUMBER_U16 = 2, NUMBER_S16 = 3, NUMBER_F32 = 4 };
enum { COLOR_AS_RGB565 = 0, COLOR_AS_RGB8 = 1, COLOR_AS_RGBX8 = 2, COLOR_AS_RGBA4 = 3, COLOR_AS_RGBA8 = 5 };

#endif
