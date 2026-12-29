#ifndef SIDE_PICTURES_H
#define SIDE_PICTURES_H

// Pictures of a model from many sides. Far away, they are drawn in place of the model. They are made when a level starts and then kept in a file.
// The trees, ferns and other plants have them, and the small figures.

#include "common.h"
#include "levels/level.h"
#include "models/model.h"
#include "console.h"
#include "stdlib.h"
#include "shading/texture_priority.h"
#include "math/vector.h"

// How the pictures are made. The functions below set it up.
enum SidePictureMakerFlag { SIDE_PICTURES_HAVE_PIECES = 1 }; // RS_sidePictureMakerSetPieces was called

struct SidePictureMaker {
    unsigned char flags; // SIDE_PICTURES_...
    unsigned short width; // of one picture, in pixels
    unsigned short height;
    int texture_format; // GX_TF_...
    float width_scale; // how much of the model's radius the picture shows to each side
    float angle; // that all columns together turn, in degrees
    unsigned short column_count;
    unsigned short row_count;
    unsigned char level_count; // of a picture: smaller copies of it for further away
    unsigned char light_count;
    unsigned char alpha; // of every pixel that is drawn. 255: the alpha of the model is kept
    LightColor ambient_color;
    LightColor light_colors[2];
    unsigned char unk_27;
    Vec3 light_directions[2];
    // Called before the model is drawn. view_direction: from the model to the eye. phase: of the model's animation, from 0 (each row shows another one)
    void (*callback)(int column, const Vec3 *view_direction, const Vec3 *light_directions, float phase);
    int turns_model; // the model turns, so that the light comes from the same side in all pictures. 0: the eye goes around it
    float radius_scale; // the model's radius is taken to be this many times larger
    float pitch; // from how far above the model is seen, in degrees
    // The pictures are drawn twice as large, for the tool that made them smaller. They are not copied into textures then.
    unsigned char is_super_sampled;
    unsigned char has_light_bumps; // else the model is drawn without the bump maps that need the pictures of the light
    unsigned short strip_count; // a picture is cut into so many upright strips,
    unsigned short max_pieces; // each with at most so many pieces: see RS_sidePicturesFindPieces

    SidePictureMaker() NAMED(SidePictureMaker__ctor);
};

// A part of a picture that is not empty, in pixels: only these are drawn. x is multiplied by height / width, so that both go to the height.
struct SidePicturePiece {
    struct {
        unsigned short x;
        unsigned short y;
    } corners[4];
};

// The pictures of one model.
struct SidePictures {
    unsigned char row_count;
    unsigned char column_count;
    unsigned char height_shift; // the height of a picture is 1 << height_shift
    unsigned char span; // for the text of RS_sidePictureListWriteConfig, which has this word: SidePictureMaker::strip_count << 4 | max_pieces
    unsigned short strip_count; // a picture is cut into this many upright strips
    unsigned short corner_count; // of all pieces of a picture
    float width_scale;
    // First those of every picture alone, then those that fit both a picture and the next one. The pieces: max_pieces for each strip.
    unsigned char *piece_counts; // one for each strip
    SidePicturePiece *pieces;
    TextureObject *textures; // one for each picture

    TextureObject *RS_getTexture(unsigned int picture) { return &textures[picture]; }
    int RS_getCount() const { return column_count * row_count; }
    // The texture manager forgets the textures.
    void RS_forgetTextures()
    {
        for (int i = 0; i < RS_getCount(); i++)
            RS_textureCacheRemoveTexture(&textures[i]);
    }

    ~SidePictures()
    {
        RS_forgetTextures();
        RS_memFree(textures); // the pixels are not freed
    }

    SidePictures(struct SidePictureList *list, SidePictureMaker *maker, MiniInstance *model, const char *name) NAMED(SidePictures__ctor);
};

// What RS_sidePictureListLoad finds in the file. All pointers in it, those of the SidePictures too, are offsets from its start until it is read the first time.
struct SidePictureFile {
    unsigned short count;
    unsigned char is_ready; // the offsets are pointers now
    SidePictures *pictures[1]; // count of them
};

// A texture in the file, before it is turned into a TextureObject.
struct SidePictureFileTexture {
    unsigned int width;
    unsigned int height;
    unsigned int level_count;
    void *pixels; // not set in the file
    unsigned int unk_10[3];
    unsigned int pixel_offset; // from the start of the file
};

// The pictures of several models, which are in one file.
struct SidePictureList {
    unsigned short count;
    unsigned short added_count;
    unsigned char is_from_file; // the pictures are part of the file: nothing of them is freed
    SidePictures **pictures; // count of them
    char **names; // of the models
    unsigned int super_sampled; // a bit for each of the pictures: SidePictureMaker::is_super_sampled
    const char *file_name;
    int unk_18; // 8 for the characters, 4 for small plants, 2 for trees and ferns; never read

    SidePictureList(const char *file_name, unsigned int count, int unk_18) NAMED(SidePictureList__ctor);
    ~SidePictureList();
};

// OBJcharacter::RS_getPicture returns which pictures stand for a character's model from far away: which one, or CHARACTER_PICTURE_NONE for none.
enum {
    CHARACTER_PICTURE_SNOW_TROOPER = 0,
    CHARACTER_PICTURE_STORM_TROOPER = 1,
    CHARACTER_PICTURE_STORM_COMMANDO = 2,
    CHARACTER_PICTURE_REBEL_SNOW_TROOPER = 3,
    CHARACTER_PICTURE_EWOK = 4,
    CHARACTER_PICTURE_BATTLE_DROID = 5,
    CHARACTER_PICTURE_COUNT = 6,
    CHARACTER_PICTURE_NONE = 7
};

extern SidePictureList *frontend_side_pictures; // for the main menu; nothing makes it: only RS_frontendFreeSidePictures uses it, and removes it if it is there
extern SidePictureList *character_picture_lists[2][CHARACTER_PICTURE_COUNT]; // those of the characters, then those of dead ones

extern "C" {

extern int is_drawing_side_pictures; // side pictures are drawn now

// These say how the pictures are made, see the members of SidePictureMaker.
void RS_sidePictureMakerSetSize(SidePictureMaker *maker, int texture_format, unsigned short width, unsigned short height, unsigned char level_count, float width_scale);
void RS_sidePictureMakerSetColumns(SidePictureMaker *maker, unsigned short column_count, float angle);
void RS_sidePictureMakerSetAlpha(SidePictureMaker *maker, unsigned char alpha);
void RS_sidePictureMakerSetLights(SidePictureMaker *maker, const LightColor *ambient_color, const Vec3 *light_direction, const LightColor *light_color,
    const Vec3 *second_direction, const LightColor *second_color); // the last two can be 0
void RS_sidePictureMakerSetPieces(SidePictureMaker *maker, unsigned short strip_count, unsigned short max_pieces);
void RS_sidePictureMakerSetCallback(SidePictureMaker *maker, void (*callback)(int column, const Vec3 *view_direction, const Vec3 *light_directions, float phase));
void RS_sidePictureMakerSetSuperSampled(SidePictureMaker *maker, unsigned char is_super_sampled);
int RS_sidePictureListLoad(SidePictureList *list); // reads the file. Returns 0 if there is none
void RS_sidePictureListWriteConfig(SidePictureList *list); // writes it, on the developers' computer: a list of what the pictures are for the tool that made the files
void RS_sidePictureMakerSetPitch(SidePictureMaker *maker, float pitch);
void RS_sidePictureListWritePicture(SidePictureList *list, Viewport *viewport, const char *name, int picture); // empty in the finished game
void RS_sidePictureListAdd(SidePictureList *list, SidePictures *pictures, int is_super_sampled);

// Cuts the pictures into strips and finds the pieces of them that are not empty.
void RS_sidePicturesFindPieces(SidePictures *pictures, unsigned int strip_count, unsigned int max_pieces);
// Finds the pieces of one strip. next: 0, or a second picture: the pieces have to fit both.
void RS_sidePictureStripFindPieces(unsigned char *piece_count, SidePicturePiece *pieces, int max_pieces, unsigned short x, unsigned short width, TextureObject *texture,
    TextureObject *next);
// Finds up to max_pieces - 1 gaps, the largest ones, between two lines of a strip. Returns how many there are.
int RS_sidePictureStripFindGaps(short *first_lines, short *last_lines, short first_line, short last_line, const unsigned short *pixels, const unsigned short *next_pixels,
    int max_pieces, unsigned short picture_width, unsigned short x, unsigned short width);
// Whether a line of a strip is empty in both pictures.
int RS_sidePictureStripIsLineEmpty(const unsigned short *pixels, const unsigned short *next_pixels, unsigned short picture_width, unsigned short x, unsigned short y,
    unsigned short width);

void RS_meshDrawEndFrame(); // ends what RS_meshDrawStartFrame has started
// Both for the FrameMemory frame_memory.
void RS_frameMemoryEndFrame(struct FrameMemory *memory); // all commands for a picture are made
void RS_frameMemoryOnFrameDone(FrameMemory *memory); // the graphics chip has drawn it: what the commands have taken is free again

// Files on the developers' computer. They do nothing in the finished game.
int fn_80017B98(const char *name, int flags); // opens a file
void fn_80017BA8(int file); // closes it
void fn_80017BB8(int file, const void *data, int size); // writes into it

}

#endif
