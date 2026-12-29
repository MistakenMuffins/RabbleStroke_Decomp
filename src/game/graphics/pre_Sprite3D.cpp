#include "arcade/arcade.h"
#include "cutscene/cutscene.h"
#include "console.h"
#include "graphics/image.h"
#include "graphics/impostors.h"
#include "graphics/side_pictures.h"
#include "graphics/view.h"
#include "graphics/viewport.h"
#include "graphics_library.h"
#include "levels/level.h"
#include "objects/object.h"
#include "objects/object_table.h"
#include "shading/chip_lights.h"
#include "shading/tev.h"

enum {
    LEAST_FREE_MEMORY = 0x200000, // 2 MB
    // What the model is drawn without, for RS_miniInstanceDraw and RS_animDraw.
    DRAW_FLAGS = DRAW_WITHOUT_FOG_LAYERS | DRAW_WITHOUT_LIGHTS | DRAW_WITHOUT_NORMAL_LIGHTS | DRAW_WITHOUT_HAZE,
    DRAW_FLAGS_WITHOUT_LIGHT_BUMPS = DRAW_FLAGS | DRAW_WITHOUT_LIGHT_MAPS | DRAW_WITHOUT_LIGHT_BUMPS
};

#define PICTURE_FOLDER "i:\\game\\images\\prerender"

enum {
    MAX_GAPS = 32, // between the pieces of a strip
    PICTURE_MEMORY_SIZE = 0x80000 // so much is flushed for a picture, whatever its size
};

// The pixels of a side picture: GX_TF_RGB5A3 has blocks of 4 x 4 of them, each with 16 bits.
enum {
    BLOCK_SIZE = 4,
    PIXEL_VISIBLE = 0xf000 // the bits of the alpha, and the one that says that a pixel has none and is seen in full
};

// Draws a model from many sides, each time into a texture of its own: the columns go around it, and each row shows it at another point of its animation. For what is
// far away: these pictures are drawn in its place.
SidePictures::SidePictures(SidePictureList *list, SidePictureMaker *maker, MiniInstance *model, const char *name)
{
    float projection[4][4];
    Sphere sphere;
    Vec3 eye;
    Vec3 target;
    Vec3 direction;
    Matrix34 model_matrix;
    Matrix34 view_matrix;
    Matrix34 matrix;
    Matrix34 turn;

    RS_memClear(this, sizeof(SidePictures));
    width_scale = maker->width_scale;
    column_count = maker->column_count;
    row_count = maker->row_count;
    span = maker->strip_count << 4 | maker->max_pieces;

    // For each strip its number of pieces, and the pieces. Twice (<< 1): for a picture alone, and with the next one
    unsigned int piece_size = maker->flags & SIDE_PICTURES_HAVE_PIECES ? (maker->max_pieces * sizeof(SidePicturePiece)
        + 1) * maker->strip_count << 1 : 0;
    unsigned int count = RS_getCount();
    unsigned int i;

    textures = (TextureObject *)RS_memAlloc(count * (piece_size + sizeof(TextureObject)), 256);

    unsigned int size = GXGetTexBufferSize(maker->width, maker->height, maker->texture_format, 1, maker->level_count);

    for (i = 0; i < count; i++) {
        void *pixels = RS_memAlloc(size, 270);
        TextureObject *texture = &textures[i];

        fn_7F63999C(texture, pixels, maker->width, maker->height, maker->texture_format, WRAP_CLAMP, WRAP_CLAMP, maker->level_count > 1);
        if (maker->level_count > 1)
            fn_7F639C30(texture, FILTER_LINEAR_BOTH_MIPMAPS, FILTER_LINEAR, 0.0f, maker->level_count - 1, 0.0f, 0, 0, ANISOTROPY_1);
    }
    RS_modelInstanceGetLocalSphere((int)model, &sphere);
    sphere.radius *= maker->radius_scale;
    RS_mtx44Ortho(projection, sphere.radius, -sphere.radius, -sphere.radius * maker->width_scale,
                  sphere.radius * maker->width_scale, -10000.0f, 10000.0f);

    Viewport *viewport = new Viewport;
    unsigned short width = maker->width;
    unsigned short height = maker->height;

    if (maker->is_super_sampled) {
        width *= 2;
        height *= 2;
    }
    RS_viewportSetRect(viewport, 0, 0, width, height, 0);

    int is_out_of_memory = 0;

    RS_viewportSetPixelFormat(viewport, PIXELS_RGBA6_DEPTH_24);
    RS_viewportSetWritesAlpha(viewport, true);
    is_drawing_side_pictures = 1;
    for (i = 0; i < count; i++) {
        Color background = {255, 0, 255, 0};

        RS_meshDrawStartFrame();

        unsigned int column = i % column_count;
        unsigned int row = i / column_count;

        RS_viewportPush(viewport, 0, 0);
        RS_viewportFill(viewport, &background, 1, 1, 0);
        RS_viewportPushProjection(viewport, projection, PROJECTION_ORTHOGRAPHIC, 1);

        if (!maker->turns_model) {
            RS_mtxFromRotX(turn, -maker->pitch);
            RS_mtxRotY(turn, (float)(column_count - column) * maker->angle / column_count);
            RS_mtxIdentity(model_matrix);
        } else {
            RS_mtxFromRotX(turn, -maker->pitch);
            RS_mtxFromRotY(model_matrix, (float)column * maker->angle / column_count);
        }

        PSMTXMultVec(&direction, turn, &z_vector);

        float distance = sphere.radius * 1.0001f;

        eye.RS_set(direction.u.values[0] * distance, direction.u.values[1] * distance + sphere.center.u.values[1], direction.u.values[2] * distance);
        target.RS_set(0.0f, sphere.center.u.values[1], 0.0f);
        RS_mtxLookAt(view_matrix, &eye, &y_vector, &target, 0);
        PSMTXConcat(matrix, view_matrix, model_matrix);
        if (maker->callback) {
            direction.u.values[0] = -direction.u.values[0];
            direction.u.values[1] = 0.0f;
            direction.u.values[2] = -direction.u.values[2];
            maker->callback(column, &direction, maker->light_directions, (float)row / row_count);
        }
        if (maker->alpha == 255) {
            RS_viewportSetFixedAlpha(viewport, true, 255);
        } else {
            RS_viewportSetFixedAlpha(viewport, true, 255 - maker->alpha);
            RS_gfxSetBlending(BLENDING_BEHIND);
            RS_gfxKeepStates(KEEPS_BLENDING);
        }

        int flags = DRAW_FLAGS;

        if (!maker->has_light_bumps)
            flags = DRAW_FLAGS_WITHOUT_LIGHT_BUMPS;
        if (RS_modelInstanceIsMini((int)model)) {
            MiniInstance *mini = RS_miniInstanceGet((int)model);

            RS_sidePicturesSetLights(mini->materials, view_matrix, &maker->ambient_color, maker->light_count, (const Color *)maker->light_colors,
                                     maker->light_directions);
            RS_miniInstanceDraw(mini, matrix, 0, IMPOSTOR_MODEL_FLAGS, flags, 0);
        } else {
            AnimState *animation = RS_modelInstanceGetAnimation((int)model);

            RS_sidePicturesSetLights(animation->materials, view_matrix, &maker->ambient_color, maker->light_count, (const Color *)maker->light_colors,
                                     maker->light_directions);
            RS_animDraw(animation, matrix, 0, 0.0f, IMPOSTOR_MODEL_FLAGS, 0, flags, 0.0f, RS_viewGet(0)->anim_views[ANIM_VIEW_MODEL], 0, 0);
        }
        RS_gfxReleaseStates(KEEPS_BLENDING);
        RS_sidePicturesRestoreLights();
        RS_frameMemoryEndFrame(frame_memory);

        TextureObject *texture = &textures[i];

        RS_sidePictureListWritePicture(list, viewport, name, i);
        // With too little memory left the pixels are given back, although the picture is still copied there, and no pieces are looked for.
        if (RS_memGetFreePhysical() < LEAST_FREE_MEMORY) {
            is_out_of_memory = 1;
            RS_memFree(OSPhysicalToCached(GXGetTexObjData(texture)));
        }
        RS_viewportSetFixedAlpha(viewport, false, 0);
        if (!maker->is_super_sampled)
            RS_viewportCopyToTexture(viewport, texture, COPY_CLEARS_ALL, COPY_FORMAT_OF_TEXTURE, 0);
        RS_viewportPopProjection(viewport, 1);
        RS_viewportPop(viewport);
        RS_frameMemoryOnFrameDone(frame_memory);
        RS_meshDrawEndFrame();
    }
    is_drawing_side_pictures = 0;
    delete viewport;
    if (!is_out_of_memory && maker->flags & SIDE_PICTURES_HAVE_PIECES)
        RS_sidePicturesFindPieces(this, maker->strip_count, maker->max_pieces);
    RS_sidePictureListAdd(list, this, maker->is_super_sampled ? 1 : 0);
}

// Cuts side pictures into upright strips, and finds the pieces of each strip that are not empty: for every picture alone, and for each two pictures that
// follow each other, as one is blended into the next.
void RS_sidePicturesFindPieces(SidePictures *pictures, unsigned int strip_count, unsigned int max_pieces)
{
    RS_frameQueueWaitForIdle();
    unsigned int width = fn_7F639E64(pictures->textures);
    unsigned int height = fn_7F639E74(pictures->textures);
    unsigned short strip_width = width / strip_count;
    unsigned int count = pictures->RS_getCount();

    pictures->height_shift = 31 - fn_800186E0(height);
    pictures->strip_count = strip_count;
    pictures->corner_count = strip_count * max_pieces * 4;

    // Behind the textures come the pieces, in two sets, and then how many of them each strip has.
    unsigned short *corners = (unsigned short *)&pictures->textures[count];
    unsigned int strip_size = max_pieces * 8; // each piece has the x and y of four corners
    SidePicturePiece *pieces = (SidePicturePiece *)corners;
    unsigned char *piece_count = (unsigned char *)&corners[strip_count * strip_size * 2 * count];

    pictures->pieces = pieces;
    pictures->piece_counts = piece_count;
    for (unsigned int i = 0; i < count; i++) {
        for (unsigned short strip = 0; strip < strip_count; strip++) {
            RS_sidePictureStripFindPieces(piece_count, pieces, max_pieces, strip_width * strip, strip_width, &pictures->textures[i], 0);
            piece_count++;
            pieces += max_pieces;
        }
    }
    for (unsigned int i = 0; i < count; i++) {
        unsigned int next = (i + 1) % count;

        for (unsigned short strip = 0; strip < strip_count; strip++) {
            RS_sidePictureStripFindPieces(piece_count, pieces, max_pieces, strip_width * strip, strip_width, &pictures->textures[i],
                                          &pictures->textures[next]);
            piece_count++;
            pieces += max_pieces;
        }
    }
}

// Frees the side pictures of several models.
SidePictureList::~SidePictureList()
{
    int i;

    for (i = 0; i < count; i++)
        pictures[i]->RS_forgetTextures();
    if (!is_from_file) {
        for (i = 0; i < count; i++)
            delete pictures[i];
    }
    RS_memFree(pictures);
    if (names) {
        for (i = 0; i < count; i++) {
            if (names[i])
                RS_memFree(names[i]);
        }
        RS_memFree(names);
        names = 0;
    }
}

// One of the pointers in a SidePictureFile, which are offsets at first.
static inline SidePictures *&RS_getPictures(SidePictures **all_pictures, int number)
{
    return all_pictures[number];
}

// Reads the side pictures of a list from its file, and makes pointers of the offsets in it. Returns 0 if there is no such file.
int RS_sidePictureListLoad(SidePictureList *list)
{
    SidePictureFile *file = (SidePictureFile *)RS_textureFind(list->file_name, 0);

    if (file) {
        int i;

        if (!file->is_ready) {
            for (i = 0; i < file->count; i++) {
                if (RS_getPictures(file->pictures, i))
                    RS_getPictures(file->pictures, i) = (SidePictures *)((int)RS_getPictures(file->pictures, i) + (int)file);
                SidePictures *pictures = RS_getPictures(file->pictures, i);

                if (pictures->piece_counts)
                    pictures->piece_counts = (unsigned char *)((int)pictures->piece_counts + (int)file);
                if (pictures->pieces)
                    pictures->pieces = (SidePicturePiece *)((int)pictures->pieces + (int)file);
                if (pictures->textures)
                    pictures->textures = (TextureObject *)((int)pictures->textures + (int)file);
                if (!pictures->row_count)
                    pictures->row_count = 1;
                for (int j = 0; j < pictures->RS_getCount(); j++) {
                    TextureObject *texture = &pictures->textures[j];
                    SidePictureFileTexture *file_texture = (SidePictureFileTexture *)texture;
                    unsigned short width = file_texture->width;
                    unsigned short height = file_texture->height;
                    unsigned short level_count = file_texture->level_count;
                    void *pixels = file_texture->pixels = (void *)((int)file + file_texture->pixel_offset);
                    float bias = RS_lodBiasesGet()->color_bias;

                    fn_7F63999C(texture, pixels, width, height, GX_TF_CMPR, WRAP_CLAMP, WRAP_CLAMP, 1);
                    fn_7F639C30(texture, FILTER_LINEAR_BOTH_MIPMAPS, FILTER_LINEAR, 0.0f, level_count - 1.0f, bias, 0, 0, ANISOTROPY_1);
                }
            }
            file->is_ready = 1;
        }
        for (i = 0; i < file->count; i++)
            list->pictures[i] = file->pictures[i];
        list->count = file->count;
        list->is_from_file = 1;
    } else {
        list->is_from_file = 0;
    }
    return list->is_from_file ? 1 : 0;
}

// Writes what the side pictures of a list are into a text file, from which a tool of the developers made the file that RS_sidePictureListLoad reads.
void RS_sidePictureListWriteConfig(SidePictureList *list)
{
    char file_name[256];
    char text[256];
    unsigned int i;

    sprintf(file_name, "%s\\%s\\spriteConv.cfg", PICTURE_FOLDER, list->file_name);
    int file = fn_80017B98(file_name, 0);
    sprintf(text, "SPRITECONV_CONFIG V1.0\n");
    fn_80017BB8(file, text, RS_gsysStrlen(text));
    sprintf(text, "workdir: %s\\%s\n", PICTURE_FOLDER, list->file_name);
    fn_80017BB8(file, text, RS_gsysStrlen(text));
    sprintf(text, "num: %d\n", list->count);
    fn_80017BB8(file, text, RS_gsysStrlen(text));
    for (i = 0; i < list->count; i++) {
        SidePictures *pictures = list->pictures[i];
        unsigned char level_count = (unsigned char)fn_7F639FF4(pictures->textures);

        sprintf(text, "%ld: aspect %f numRotations %d numAnimations %d span %d %d numLODs %d superSample %d %s\n", i, pictures->width_scale,
            pictures->column_count, pictures->row_count, pictures->span >> 4, pictures->span & 15, level_count + 1,
            list->super_sampled & (1 << i) ? 1 : 0, list->names[i]);
        fn_80017BB8(file, text, RS_gsysStrlen(text));
    }
    fn_80017BA8(file);
}

// Finds the pieces of a strip of a side picture that are not empty: what is left of it between the gaps. The very first line is never looked at.
void RS_sidePictureStripFindPieces(unsigned char *piece_count, SidePicturePiece *pieces, int max_pieces, unsigned short x, unsigned short width,
                                   TextureObject *texture, TextureObject *next)
{
    unsigned short picture_width = fn_7F639E64(texture);
    unsigned short height = fn_7F639E74(texture);
    unsigned short x_scale = height / picture_width;
    unsigned short *pixels = (unsigned short *)(GXGetTexObjData(texture) | OS_BASE_CACHED);
    unsigned short *next_pixels = next ? (unsigned short *)(GXGetTexObjData(next) | OS_BASE_CACHED) : pixels;

    DCFlushRange(pixels, PICTURE_MEMORY_SIZE);
    DCFlushRange(next_pixels, PICTURE_MEMORY_SIZE);

    short first_line;
    short last_line;

    for (first_line = 1; first_line < height && RS_sidePictureStripIsLineEmpty(pixels, next_pixels, picture_width, x, first_line,
        width); first_line++) {
    }
    for (last_line = height - 1; last_line >= 0 && RS_sidePictureStripIsLineEmpty(pixels, next_pixels, picture_width, x, last_line,
        width); last_line--) {
    }
    if (first_line == height) {
        *piece_count = 0;
    } else {
        short first_lines[MAX_GAPS]; // of the gaps between the pieces
        short last_lines[MAX_GAPS];
        unsigned int gap_count = RS_sidePictureStripFindGaps(first_lines, last_lines, first_line, last_line, pixels, next_pixels, max_pieces,
                                                             picture_width, x, width);

        for (unsigned short i = 0; i <= gap_count; i++) {
            unsigned short top = i ? last_lines[i - 1] + 1 : first_line;
            unsigned short bottom = i == gap_count ? last_line + 1 : first_lines[i];

            pieces[i].corners[0].x = x * x_scale;
            pieces[i].corners[0].y = top;
            pieces[i].corners[1].x = (x + width) * x_scale;
            pieces[i].corners[1].y = top;
            pieces[i].corners[2].x = (x + width) * x_scale;
            pieces[i].corners[2].y = bottom;
            pieces[i].corners[3].x = x * x_scale;
            pieces[i].corners[3].y = bottom;
        }
        *piece_count = gap_count + 1;
    }
}

// How many lines there are after one, up to the last one.
static inline int countLines(int last, int before)
{
    return last - before;
}

// Finds the gaps in a strip of a side picture: lines where nothing is drawn. If there are too many, the smallest ones are left out.
int RS_sidePictureStripFindGaps(short *first_lines, short *last_lines, short first_line, short last_line, const unsigned short *pixels,
                                const unsigned short *next_pixels, int max_pieces, unsigned short picture_width, unsigned short x, unsigned short width)
{
    unsigned short smallest = 0;
    short gap_start = 0;
    unsigned short count = 0;
    int is_in_gap = 0;

    for (short line = first_line; line <= last_line; line++) {
        if (!is_in_gap) {
            if (RS_sidePictureStripIsLineEmpty(pixels, next_pixels, picture_width, x, line, width)) {
                gap_start = line;
                is_in_gap = 1;
            }
        } else if (!RS_sidePictureStripIsLineEmpty(pixels, next_pixels, picture_width, x, line, width)) {
            short gap_end = line - 1;

            is_in_gap = 0;
            if (count < max_pieces - 1) {
                first_lines[count] = gap_start;
                last_lines[count++] = gap_end;
            } else {
                short smallest_length = 32767;
                unsigned short i;

                for (i = 0; i < max_pieces - 1; i++) {
                    if (countLines(last_lines[i], first_lines[i] - 1) < smallest_length) {
                        smallest = i;
                        smallest_length = last_lines[i] - (first_lines[i] - 1u);
                    }
                }
                if (countLines(gap_end, gap_start - 1) > smallest_length) {
                    // The smallest gap goes, and the new one comes last.
                    for (i = smallest; i + 2 < max_pieces; i++) {
                        first_lines[i] = first_lines[i + 1];
                        last_lines[i] = last_lines[i + 1];
                    }
                    first_lines[i] = gap_start;
                    last_lines[i] = gap_end;
                }
            }
        }
    }
    return count;
}

// How side pictures are made if nothing else is set: one picture of 64 x 64 pixels.
SidePictureMaker::SidePictureMaker()
{
    RS_memClear(this, sizeof(SidePictureMaker));
    width = height = 64;
    level_count = 1;
    texture_format = GX_TF_RGB5A3;
    width_scale = 1.0f;
    column_count = 1;
    light_count = 1;
    alpha = 255;
    light_directions[0] = x_vector;
    row_count = 1;
    strip_count = max_pieces = 1;
    turns_model = 0;
    radius_scale = 1.0f;
    has_light_bumps = 1;
    ambient_color.red = 32;
    ambient_color.green = 32;
    ambient_color.blue = 32;
    ambient_color.alpha = 255;
    light_colors[0].red = 120;
    light_colors[0].green = 120;
    light_colors[0].blue = 120;
    light_colors[0].alpha = 255;
}

// Sets the size and the format of the side pictures to make.
void RS_sidePictureMakerSetSize(SidePictureMaker *maker, int texture_format, unsigned short width, unsigned short height, unsigned char level_count,
                                float width_scale)
{
    maker->width = width;
    maker->height = height;
    maker->level_count = level_count;
    maker->texture_format = texture_format;
    maker->width_scale = width_scale;
}

// Sets from how many sides the pictures show the model.
void RS_sidePictureMakerSetColumns(SidePictureMaker *maker, unsigned short column_count, float angle)
{
    maker->column_count = column_count;
    maker->angle = angle;
}

// Sets the alpha that all drawn pixels of the side pictures get.
void RS_sidePictureMakerSetAlpha(SidePictureMaker *maker, unsigned char alpha)
{
    maker->alpha = alpha;
}

// Sets the light in which the side pictures are made: one light or two.
void RS_sidePictureMakerSetLights(SidePictureMaker *maker, const LightColor *ambient_color, const Vec3 *light_direction,
                                  const LightColor *light_color, const Vec3 *second_direction, const LightColor *second_color)
{
    maker->ambient_color = *ambient_color;
    maker->light_colors[0] = *light_color;
    maker->light_directions[0] = *light_direction;
    if (second_color && second_direction) {
        maker->light_colors[1] = *second_color;
        maker->light_directions[1] = *second_direction;
        maker->light_count = 2;
    } else {
        maker->light_count = 1;
    }
}

// Has the side pictures cut into pieces, so that their empty parts are not drawn.
void RS_sidePictureMakerSetPieces(SidePictureMaker *maker, unsigned short strip_count, unsigned short max_pieces)
{
    maker->flags |= SIDE_PICTURES_HAVE_PIECES;
    maker->max_pieces = max_pieces;
    maker->strip_count = strip_count;
}

extern "C" {

// Sets a function that is called before each side picture is drawn.
void RS_sidePictureMakerSetCallback(SidePictureMaker *maker, void (*callback)(int column, const Vec3 *view_direction, const Vec3 *light_directions,
    float phase))
{
    maker->callback = callback;
}

}

// Sets from how far above the side pictures show the model.
// UNUSED: nothing calls it.
void RS_sidePictureMakerSetPitch(SidePictureMaker *maker, float pitch)
{
    maker->pitch = pitch;
}

// Sets whether the side pictures are drawn twice as large.
void RS_sidePictureMakerSetSuperSampled(SidePictureMaker *maker, unsigned char is_super_sampled)
{
    maker->is_super_sampled = is_super_sampled;
}

// A list for the side pictures of several models.
SidePictureList::SidePictureList(const char *file_name, unsigned int count, int unk_18)
{
    this->file_name = file_name;
    added_count = super_sampled = 0;
    this->count = count;
    pictures = (SidePictures **)RS_memAlloc(this->count * sizeof(SidePictures *), 0);
    names = (char **)RS_memAlloc(this->count * sizeof(char *), 256);
    this->unk_18 = unk_18;
}

// Does nothing in the finished game. Its callers give it the name of the model and the number of a picture.
void RS_sidePictureListWritePicture(SidePictureList *, Viewport *, const char *, int)
{
    char text[768]; // UNUSED: never read or written
}

// Adds the side pictures of a model to a list.
void RS_sidePictureListAdd(SidePictureList *list, SidePictures *pictures, int is_super_sampled)
{
    if (is_super_sampled)
        list->super_sampled |= 1 << list->added_count;
    list->pictures[list->added_count++] = pictures;
}

// The pixel below another one, or itself. line: 0 to 3, in the same block.
static inline const unsigned short &RS_getPixelInLine(const unsigned short *column, int line)
{
    return column[line * BLOCK_SIZE];
}

// Whether a line of a strip is empty in two side pictures: whether no pixel is PIXEL_VISIBLE.
int RS_sidePictureStripIsLineEmpty(const unsigned short *pixels, const unsigned short *next_pixels, unsigned short picture_width, unsigned short x,
                                   unsigned short y, unsigned short width)
{
    for (unsigned short i = x; i < x + width; i++) {
        int block = i / BLOCK_SIZE + picture_width / BLOCK_SIZE * (y / BLOCK_SIZE);
        const unsigned short *column = &pixels[block * (BLOCK_SIZE * BLOCK_SIZE)] + i % BLOCK_SIZE;
        const unsigned short *next_column = &next_pixels[block * (BLOCK_SIZE * BLOCK_SIZE)] + i % BLOCK_SIZE;

        if ((RS_getPixelInLine(column, y % BLOCK_SIZE) | RS_getPixelInLine(next_column, y % BLOCK_SIZE)) & PIXEL_VISIBLE)
            return 0;
    }
    return 1;
}
