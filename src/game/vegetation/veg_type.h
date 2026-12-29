#ifndef VEG_TYPE_H
#define VEG_TYPE_H

// The small plants on the height landscape: grass and bushes that stand wherever a material of the ground asks for them by name. A kind is made of models, with
// pictures of them for far away, or of flat pictures only.

#include "arcade/arcade.h"
#include "graphics/side_pictures.h"
#include "shading/tev.h"
#include "vegetation/vegetation.h"

enum { VEG_HMAP_MAXSPRITEROTATIONS = 16 };

// What the level data says about a kind of plants.
struct VEGTypeInfo {
    const char *name; // of the materials of the ground that have it, too
    unsigned int model_count; // or how many pictures
    const char **model_names; // 0: it only has pictures
    TextureChecksum *texture_ids; // of those
    union {
        struct { // for the pictures of its models, see SidePictureMaker
            unsigned short width;
            unsigned short height;
            unsigned char level_count;
            unsigned char sprite_rotation_count; // from how many sides
            unsigned char strip_count; // these two: see SidePictureMaker
            unsigned char max_pieces;
        };
        struct { // without models
            int sprite_image_format; // nothing reads it: they are all taken for GX_TF_CMPR
            unsigned short sprite_width; // in pixels
            unsigned short sprite_height;
        };
    };
    float world_width; // of a picture in the world. For those of models: how much of the model's radius it shows to each side
    float world_height; // the same; for models it goes to SidePictureMaker::pitch
    unsigned char uses_level_light; // the light set of the level instead of number 1
};

// The settings of a kind, from the registry of the level: "HMapVeg_<name>", or "HMapSpr_<name>" for one without models.
struct VEGTypeSettings {
    float max_sprite_distance; // farther away nothing is drawn
    float max_geometry_distance; // farther away there are only pictures
    float geometry_sprite_fade_width; // on the last bit of the way before that, so long, the model disappears. The picture appears on a bit as long before this one
    float sprite_fade_out_width; // the same at the end of the pictures
    float tile_size; // of the squares that are planted together
    unsigned short locations_per_tile; // at so many places the ground is looked at: a plant stands there if it has any
    unsigned char uses_rnd_rotations;
    unsigned char uses_light_source; // these two are only for kinds without models: they are lit,
    unsigned char uses_surface_normal; // and as the ground below them is, not as something that is turned to the eye
    float solid_geom_mem_factor; // these four: how much of the memory that all plants in reach would need is taken
    float alpha_geom_mem_factor;
    float solid_sprt_mem_factor;
    float alpha_sprt_mem_factor;
};

// One of the models of a kind, or one of its pictures.
struct VEGTypeModel {
    MiniInstance *model;
    Sphere sphere;
    Matrix34 sprite_matrix; // from 0 and 1 to the corners of the picture
    // For each side: what makes the graphics chip use the picture of that side as its first texture and the next one as its second
    unsigned int texture_commands[VEG_HMAP_MAXSPRITEROTATIONS];
    unsigned int next_texture_commands[VEG_HMAP_MAXSPRITEROTATIONS];
};

struct VEGTypeModels {
    SidePictureList *pictures;
    const void **pixels; // of each picture of a kind without models
    TextureObject texture; // the first of those
    VegetationBundle *bundle;
    VEGTypeModel *models;
    unsigned int count; // of models
    unsigned char sprite_rotation_count; // how many sides each one has: 1 without models
    Vec3 minimum; // the box around the spheres of all models
    Vec3 maximum;

    VEGTypeModels() NAMED(VEGTypeModels__ctor);
    ~VEGTypeModels();
};

// What one view draws of a kind in this frame, one entry of a few bytes after another. Those of the pictures that change into the picture of the next side
// are written from the end on, backwards.
struct VEGTypeItems {
    unsigned char *memory;
    unsigned char *end; // of the memory
    unsigned char *front; // the end of those at the start
    unsigned char *back; // the start of those at the end

    VEGTypeItems() { memory = 0; }
    ~VEGTypeItems()
    {
        if (memory) {
            delete[] memory;
            memory = 0;
        }
    }

    void RS_reset() NAMED(VEGTypeItems__RS_reset); // without any entries
    // The same.
    void RS_clear()
    {
        front = memory;
        back = end;
    }

    void RS_init(unsigned char *bytes, unsigned int size)
    {
        memory = bytes;
        end = bytes + size;
        RS_reset();
    }
    void RS_allocate(unsigned int size) { RS_init(new unsigned char[size], size); }

    unsigned char *RS_getMemory() const { return memory; }
    unsigned char *RS_getEnd() const { return end; }
    unsigned char *RS_getFront() const { return front; }
    unsigned char *RS_getBack() const { return back; }
    unsigned int RS_getRoom() const { return back - front; }

    void RS_add(unsigned short value)
    {
        *(unsigned short *)front = value;
        front += sizeof(value);
    }
    void RS_add(unsigned char value)
    {
        *front = value;
        front += sizeof(value);
    }
    void RS_addNormal(const signed char *normal)
    {
        front[0] = normal[0];
        front[1] = normal[1];
        front[2] = normal[2];
        front += 3;
    }

    // The last part of an entry comes first here.
    void RS_addBack(unsigned short value)
    {
        back -= sizeof(value);
        *(unsigned short *)back = value;
    }
    void RS_addBack(unsigned char value)
    {
        back -= sizeof(value);
        *back = value;
    }

    // Entries for a model.
    void RS_addModel(unsigned short matrix, unsigned short model)
    {
        if (RS_getRoom() >= 4) {
            RS_add(matrix);
            RS_add(model);
        }
    }
    void RS_addModel(unsigned short matrix, unsigned short model, unsigned char alpha)
    {
        if (RS_getRoom() >= 5) {
            RS_add(matrix);
            RS_add(alpha);
            RS_add(model);
        }
    }

    // Entries for a picture. side: which one of the model's.
    void RS_addPicture(unsigned short matrix, unsigned short model, unsigned char side)
    {
        if (RS_getRoom() >= 5) {
            RS_add(matrix);
            RS_add(model);
            RS_add(side);
        }
    }
    void RS_addPicture(unsigned short matrix, unsigned short model, unsigned char side, const signed char *normal)
    {
        if (RS_getRoom() >= 8) {
            RS_add(matrix);
            RS_add(model);
            RS_add(side);
            RS_addNormal(normal);
        }
    }
    void RS_addPictureAlpha(unsigned short matrix, unsigned short model, unsigned char side, unsigned char alpha)
    {
        if (RS_getRoom() >= 6) {
            RS_add(matrix);
            RS_add(model);
            RS_add(side);
            RS_add(alpha);
        }
    }
    void RS_addPictureAlpha(unsigned short matrix, unsigned short model, unsigned char side, unsigned char alpha, const signed char *normal)
    {
        if (RS_getRoom() >= 9) {
            RS_add(matrix);
            RS_add(model);
            RS_add(side);
            RS_add(alpha);
            RS_addNormal(normal);
        }
    }

    // Those that change into the picture of the next side. blend: how far.
    void RS_addBlend(unsigned short matrix, unsigned short model, unsigned char side, unsigned char blend)
    {
        if (RS_getRoom() >= 6) {
            RS_addBack(blend);
            RS_addBack(side);
            RS_addBack(model);
            RS_addBack(matrix);
        }
    }
    void RS_addBlendAlpha(unsigned short matrix, unsigned short model, unsigned char side, unsigned char blend, unsigned char alpha)
    {
        if (RS_getRoom() >= 7) {
            RS_addBack(alpha);
            RS_addBack(blend);
            RS_addBack(side);
            RS_addBack(model);
            RS_addBack(matrix);
        }
    }
};

// The matrices of what one view draws of a kind in this frame.
struct VEGTypeMatrices {
    unsigned char *memory; // from the frame's memory
    unsigned char *end;
    unsigned char *next; // 0: there is no memory yet
    unsigned int size; // how much it should be
    FrameMemoryMark mark; // of the frame's memory before it was taken

    VEGTypeMatrices() { next = 0; }
    ~VEGTypeMatrices() {}

    void RS_setSize(unsigned int new_size)
    {
        size = new_size;
        memory = 0;
        end = 0;
        next = 0;
    }
    unsigned char *RS_getMemory() const { return next ? memory : 0; }
    // All matrices are there: they are written to the memory, and what is left goes back.
    void RS_finish()
    {
        if (next) {
            DCFlushRange(memory, next - memory);

            unsigned char *used_end = (unsigned char *)((unsigned int)(next + 31) & ~31);

            if (used_end < end)
                RS_frameMemoryShrinkLast(frame_memory, memory, used_end);
        }
    }
    void RS_giveBack()
    {
        if (next) {
            RS_frameMemoryRemoveMark(frame_memory, &mark);
            next = 0;
        }
    }
};

// A kind of small plants.
struct VEGType {
    VEGPosManager *pos_manager;
    VEGTypeModels *models;
    unsigned short number; // LandscapeMaterial::plants of the materials that have it, or ANY_LANDSCAPE_PLANTS if none does
    unsigned char is_sprite; // it has no models
    unsigned char light_set; // that its models are drawn with
    VEGTypeItems solid_geometry[2]; // for each view, like the next ones
    VEGTypeItems alpha_geometry[2]; // models that change into pictures
    VEGTypeItems solid_sprites[2];
    VEGTypeItems alpha_sprites[2]; // pictures that appear or disappear
    VEGTypeMatrices matrices[2];
    VEGTypeSettings settings;

    // After a view was drawn.
    void RS_forgetView(int view)
    {
        solid_geometry[view].RS_clear();
        alpha_geometry[view].RS_clear();
        solid_sprites[view].RS_clear();
        alpha_sprites[view].RS_clear();
        matrices[view].RS_giveBack();
    }

    VEGType() NAMED(VEGType__ctor);
    ~VEGType();
};

// All kinds of small plants.
struct VEGTypes {
    VEGType *types;
    unsigned int count;
};

// The files "veggrp" and "sprgrp" of a level. The offsets in them are made into addresses.
// All of an entry goes to a VEGTypeInfo.
struct VEGGroupEntry {
    char name[32];
    unsigned int model_count;
    const char **model_names;
    unsigned short width; // of the pictures, in pixels
    unsigned short height;
    unsigned char level_count;
    unsigned char sprite_rotation_count;
    unsigned char strip_count; // these four: see SidePictureMaker
    unsigned char max_pieces;
    float width_scale;
    float pitch;
    unsigned char uses_level_light;
};

struct VEGGroupFile {
    unsigned int count;
    VEGGroupEntry entries[1]; // count of them
};

struct SpriteGroupImage {
    unsigned short width; // in pixels
    unsigned short height;
    unsigned short format; // probably GX_TF_...
    TextureChecksum id;
};

struct SpriteGroupEntry {
    char name[32];
    unsigned int image_count;
    float height; // these two: in the world
    float width;
    SpriteGroupImage *images; // image_count of them
};

struct SpriteGroupFile {
    unsigned int count;
    SpriteGroupEntry entries[1]; // count of them
};

extern "C" {

extern unsigned short used_veg_type_count; // the number of the next kind
extern unsigned char are_veg_types_hidden; // 1: they are not drawn. Cutscenes set it with RS_vegTypesSetHidden
extern VEGTypes veg_types; // those of the level
extern int needs_veg_sprite_material; // veg_sprite_material is not set up yet
extern Material veg_sprite_material; // that the pictures are drawn with
extern Color veg_type_color; // white: the tint that all small plants are drawn with

// Makes the matrix of a picture that stands on the ground and turns to the eye. to_eye: gets the direction, at right angles to normal. corners: VEGTypeModel::sprite_matrix.
void fn_800411C8(Matrix34 result, Vec3 *to_eye, const Vec3 *place, const Vec3 *normal, const Vec3 *eye, const Matrix34 view, const Matrix34 corners);
// Takes count matrices. index: the number of the first one. Returns 0 if there is no room.
MatrixValue *RS_vegTypeAllocMatrices(VEGTypeMatrices *matrices, unsigned short *index, unsigned int count);
// Makes a kind. keeps_settings: its models and settings are there already.
void RS_vegTypeInit(VEGType *type, const VEGTypeInfo *info, int keeps_settings);
void RS_vegTypeFindVisible(VEGType *type); // finds the plants that the current view sees
void RS_vegTypeDrawModels(VEGType *type, int is_alpha); // draws the models
void RS_vegTypeDrawSprites(VEGType *type, int is_alpha); // draws the pictures
int RS_vegTypeIsForTimeOfDay(const char *name); // whether the level has a kind of pictures at this time of the day
void RS_vegTypeModelsInit(VEGTypeModels *models, const VEGTypeInfo *info); // loads the models and makes their pictures
}

#endif
