#include "ai/homing.h"
#include "arcade/arcade.h"
#include "cutscene/cutscene.h"
#include "data/registry.h"
#include "globals.h"
#include "graphics/image.h"
#include "graphics/rendering.h"
#include "graphics/side_pictures.h"
#include "graphics/view.h"
#include "graphics_library.h"
#include "hud/pause.h"
#include "levels/level.h"
#include "main/main_loop.h"
#include "math/vector.h"
#include "models/model.h"
#include "movie/video.h"
#include "objects/object_table.h"
#include "physics/physics.h"
#include "shading/layered_fog.h"
#include "shading/tev.h"
#include "string.h"
#include "vegetation/veg_type.h"
#include "weapons/laser.h"
#include "graphics_numbers.h"

// Sizes for hash tables (RS_vegTypeInit). 0: the end.
static const unsigned short primes[] = {
    2, 3, 5, 7, 11, 13, 17, 19, 23, 29, 31, 37, 41, 43, 47, 53, 59, 61, 67, 71, 73, 79, 83, 89, 97, 101, 103, 107, 109, 113, 127, 131, 137, 139, 149, 151, 157, 163,
    167, 173, 179, 181, 191, 193, 197, 199, 211, 223, 227, 229, 233, 239, 241, 251, 0
};

// Takes some matrices from the memory for those of a kind of plants, which is allocated for the first one of a frame: as much as RS_vegTypeInit has worked out. If
// there is a bit less in one piece, up to a tenth, it takes that, so that it does not have to wait for the graphics chip.
MatrixValue *RS_vegTypeAllocMatrices(VEGTypeMatrices *matrices, unsigned short *index, unsigned int count)
{
    if (!matrices->next) {
        unsigned int size = matrices->size;
        unsigned int free_size = RS_frameMemoryGetFreeSize(frame_memory);
        unsigned int biggest_size = RS_frameMemoryGetLargestFree(frame_memory);
        unsigned int frame;

        if (free_size >= size * 0.9f && free_size < size)
            size = free_size;
        else if (size > biggest_size)
            size = biggest_size;
        RS_frameMemorySetMark(frame_memory, &matrices->mark);
        matrices->memory = (unsigned char *)RS_frameMemoryAlloc(frame_memory, size, &frame);
        if (!matrices->memory) {
            RS_frameMemoryRemoveMark(frame_memory, &matrices->mark);
            return 0;
        }
        matrices->next = matrices->memory;
        matrices->end = matrices->memory + size;
    }

    unsigned int needed = count * sizeof(MatrixValue);

    if (matrices->next > matrices->end - needed)
        return 0;
    *index = (unsigned int)(matrices->next - matrices->memory) / sizeof(MatrixValue);

    MatrixValue *result = (MatrixValue *)matrices->next;

    matrices->next += needed;
    return result;
}

// Constructor of a kind of small plants. The first one also sets up the material that all pictures are drawn with.
VEGType::VEGType()
{
    pos_manager = 0;
    models = 0;
    if (needs_veg_sprite_material) {
        RS_memClear(&veg_sprite_material, sizeof(Material));
        veg_sprite_material.color.r = 255;
        veg_sprite_material.color.g = 255;
        veg_sprite_material.color.b = 255;
        veg_sprite_material.color.a = 255;
        needs_veg_sprite_material = 0;
    }
}

// Destructor of a kind of small plants.
VEGType::~VEGType()
{
    RS_textureCacheRemoveAllTextures();
    if (models) {
        delete models;
        models = 0;
    }
    if (pos_manager) {
        delete pos_manager;
        pos_manager = 0;
    }
}

inline VEGPosManagerHMap::VEGPosManagerHMap(u16 cell_count, u16 bucket_count, u16 locations_per_tile, float tile_size, bool uses_rnd_rotations,
    bool needs_normal, unsigned short plants, VEGTypeModels *models)
    : VEGPosManager(cell_count, bucket_count, tile_size, locations_per_tile)
{
    this->uses_rnd_rotations = uses_rnd_rotations;
    this->needs_normal = needs_normal;
    this->locations_per_tile = locations_per_tile;
    this->tile_size = tile_size;
    this->plants = plants;
    this->models = models;
}

// Makes a kind of small plants: reads its settings, gives the materials of the ground that ask for it by name their number, loads its models and works out how much
// memory it needs, by how many plants there are at most within reach.
void RS_vegTypeInit(VEGType *type, const VEGTypeInfo *info, int keeps_settings)
{
    if (!keeps_settings) {
        if (info->model_names) {
            char path[256];

            RS_gsysStrcpy(path, "HMapVeg_");
            RS_gsysStrcat(path, info->name);

            VEGTypeSettings &settings = type->settings;

            RS_memSet(&settings, 0, sizeof(settings));

            RegistryKey *key = RS_regFind(level_registry, path);

            if (key) {
                RS_regGetFloat(key, "Max sprite distance", &settings.max_sprite_distance);
                RS_regGetFloat(key, "Max geometry distance", &type->settings.max_geometry_distance);
                RS_regGetFloat(key, "Geometry-Sprite fade width", &type->settings.geometry_sprite_fade_width);
                RS_regGetFloat(key, "Sprite fade out width", &type->settings.sprite_fade_out_width);
                RS_regGetFloat(key, "Tile size", &type->settings.tile_size);
                RS_regGetU16(key, "Locations per tile", &type->settings.locations_per_tile);
                if (!RS_regGetU8(key, "Use rnd rotations", &type->settings.uses_rnd_rotations))
                    type->settings.uses_rnd_rotations = 0;
                type->settings.uses_light_source = 0;
                type->settings.uses_surface_normal = 0;
                RS_regGetFloat(key, "Solid geom mem factor", &type->settings.solid_geom_mem_factor);
                RS_regGetFloat(key, "Alpha geom mem factor", &type->settings.alpha_geom_mem_factor);
                RS_regGetFloat(key, "Solid sprt mem factor", &type->settings.solid_sprt_mem_factor);
                RS_regGetFloat(key, "Alpha sprt mem factor", &type->settings.alpha_sprt_mem_factor);
            } else {
                type->settings.max_sprite_distance = 150.0f;
                type->settings.max_geometry_distance = 50.0f;
                type->settings.geometry_sprite_fade_width = 5.0f;
                type->settings.sprite_fade_out_width = 5.0f;
                type->settings.tile_size = 32.0f;
                type->settings.locations_per_tile = 80;
                type->settings.uses_rnd_rotations = 0;
                type->settings.uses_light_source = 0;
                type->settings.uses_surface_normal = 0;
                type->settings.solid_geom_mem_factor = 0.3f;
                type->settings.alpha_geom_mem_factor = 0.3f;
                type->settings.solid_sprt_mem_factor = 0.3f;
                type->settings.alpha_sprt_mem_factor = 0.3f;
            }
            type->is_sprite = 0;
        } else {
            char path[256];

            RS_gsysStrcpy(path, "HMapSpr_");
            RS_gsysStrcat(path, info->name);

            VEGTypeSettings &settings = type->settings;

            RS_memSet(&settings, 0, sizeof(settings));

            RegistryKey *key = RS_regFind(level_registry, path);

            if (key) {
                RS_regGetFloat(key, "Max sprite distance", &settings.max_sprite_distance);
                RS_regGetFloat(key, "Sprite fade out width", &type->settings.sprite_fade_out_width);
                RS_regGetFloat(key, "Tile size", &type->settings.tile_size);
                RS_regGetU16(key, "Locations per tile", &type->settings.locations_per_tile);
                type->settings.uses_rnd_rotations = 0;
                RS_regGetFloat(key, "Solid sprt mem factor", &type->settings.solid_sprt_mem_factor);
                RS_regGetFloat(key, "Alpha sprt mem factor", &type->settings.alpha_sprt_mem_factor);
                if (!RS_regGetU8(key, "Use light source", &type->settings.uses_light_source))
                    type->settings.uses_light_source = 0;
                // BUG: if this one is not there, it turns off the other one.
                if (!RS_regGetU8(key, "Use surface normal", &type->settings.uses_surface_normal))
                    type->settings.uses_light_source = 0;
            } else {
                type->settings.max_sprite_distance = 150.0f;
                type->settings.sprite_fade_out_width = 5.0f;
                type->settings.tile_size = 32.0f;
                type->settings.locations_per_tile = 80;
                type->settings.uses_rnd_rotations = 0;
                type->settings.uses_light_source = 0;
                type->settings.uses_surface_normal = 0;
                type->settings.solid_sprt_mem_factor = 0.3f;
                type->settings.alpha_sprt_mem_factor = 0.3f;
            }
            type->is_sprite = 1;
        }
    }

    int is_unused = 1; // no material of the ground asks for it

    for (unsigned int i = 0; i < current_landscape->data->material_count; i++) {
        if (current_landscape->data->materials[i].flags & LANDSCAPE_MATERIAL_SMALL_PLANTS
            && !RS_stringCompareNoCase(current_landscape->data->materials[i].plants_name, info->name)) {
            if (is_unused) {
                is_unused = 0;
                type->number = used_veg_type_count++;
            }
            current_landscape->data->materials[i].plants = type->number;
        }
    }
    // Such a kind grows on every material that has small plants.
    if (is_unused)
        type->number = ANY_LANDSCAPE_PLANTS;

    // How many squares there are from side to side within reach.
    unsigned int tile_count = fn_8003E6C4(type->settings.max_sprite_distance * 2.0f / type->settings.tile_size) + 1;

    tile_count *= tile_count;

    unsigned short cell_count = (unsigned short)(tile_count * 1.5f + 0.5f);

    cell_count *= RS_viewGetCount();
    if (cell_count < 8)
        cell_count = 8;

    // The size of the hash table: the last prime below half of that, 251 at most.
    unsigned short bucket_count = 0;

    for (unsigned int i = 1; primes[i]; i++) {
        if (primes[i] >= cell_count / 2) {
            bucket_count = primes[i - 1];
            break;
        }
    }
    if (!bucket_count)
        bucket_count = 251;

    if (!keeps_settings) {
        type->models = new VEGTypeModels;
        RS_vegTypeModelsInit(type->models, info);
    }
    if (info->uses_level_light && current_game->light_set)
        type->light_set = current_game->light_set;
    else
        type->light_set = 1;
    type->pos_manager = new VEGPosManagerHMap(cell_count, bucket_count, type->settings.locations_per_tile, type->settings.tile_size,
        type->settings.uses_rnd_rotations != 0,
        info->model_names || type->settings.uses_light_source && type->settings.uses_surface_normal, type->number, type->models);

    // How many plants there are at most: half of those that the squares have room for, and of these the ones in a circle.
    unsigned int plant_count = tile_count * type->settings.locations_per_tile / 2;

    plant_count = (unsigned int)(plant_count * (3.1415927f / 4.0f));

    // Which part of them is nearer than each distance.
    float fade_start = (type->settings.max_geometry_distance - type->settings.geometry_sprite_fade_width) / type->settings.max_sprite_distance;
    fade_start *= fade_start;
    float fade_out_start = (type->settings.max_sprite_distance - type->settings.sprite_fade_out_width) / type->settings.max_sprite_distance;
    fade_out_start *= fade_out_start;
    float fade_end = type->settings.max_geometry_distance / type->settings.max_sprite_distance;
    fade_end *= fade_end;
    float fade_start_2 = (type->settings.max_geometry_distance
                          - 2.0f * type->settings.geometry_sprite_fade_width) / type->settings.max_sprite_distance;
    fade_start_2 *= fade_start_2;
    float fade_out_end = 1.0f;

    unsigned int solid_geometry = (unsigned int)(plant_count * fade_start);
    unsigned int alpha_geometry = (unsigned int)(plant_count * fade_end) - solid_geometry;
    unsigned int solid_sprites = (unsigned int)(plant_count * fade_out_start) - (unsigned int)(plant_count * fade_start);
    unsigned int alpha_sprites = (unsigned int)(plant_count * fade_start) - (unsigned int)(plant_count * fade_start_2)
        + (unsigned int)(plant_count * fade_out_end) - (unsigned int)(plant_count * fade_out_start);

    solid_geometry = (unsigned int)(solid_geometry * type->settings.solid_geom_mem_factor);
    alpha_geometry = (unsigned int)(alpha_geometry * type->settings.alpha_geom_mem_factor);
    solid_sprites = (unsigned int)(solid_sprites * type->settings.solid_sprt_mem_factor);
    alpha_sprites = (unsigned int)(alpha_sprites * type->settings.alpha_sprt_mem_factor);
    if (solid_geometry == 0)
        solid_geometry = 1;
    if (solid_sprites == 0)
        solid_sprites = 1;
    if (alpha_geometry == 0)
        alpha_geometry = 1;
    if (alpha_sprites == 0)
        alpha_sprites = 1;

    // An entry for a model has 4 or 5 bytes, one for a picture up to 6 or 7. A picture with a normal has 8 or 9, but gets no more room.
    unsigned int solid_geometry_size = solid_geometry * 4;
    unsigned int alpha_geometry_size = alpha_geometry * 5;
    unsigned int solid_sprites_size = solid_sprites * 6;
    unsigned int alpha_sprites_size = alpha_sprites * 7;
    // A model has two matrices, but there is room for three.
    unsigned int matrices_size = ((solid_geometry + alpha_geometry) * 3 + (solid_sprites + alpha_sprites)) * sizeof(MatrixValue) + 31 & ~31;

    for (unsigned int i = 0; i < RS_viewGetCount(); i++) {
        if (info->model_names) {
            type->solid_geometry[i].RS_allocate(solid_geometry_size);
            type->alpha_geometry[i].RS_allocate(alpha_geometry_size);
        }
        type->solid_sprites[i].RS_allocate(solid_sprites_size);
        type->alpha_sprites[i].RS_allocate(alpha_sprites_size);
        type->matrices[i].RS_setSize(matrices_size);
    }
}

inline float RS_square(float value) { return value * value; }

// Makes the matrix of a picture that stands upright and turns to the eye. corners: VEGTypeModel::sprite_matrix.
inline void RS_makeUprightPicture(Matrix34 result, const Vec3 *place, const Vec3 *eye, Matrix34 view_matrix, Matrix34 corners)
{
    Vec3 direction;
    Vec3 across;
    Matrix34 facing;

    direction.u.values[0] = eye->u.values[0] - place->u.values[0];
    direction.u.values[1] = 0.0f;
    direction.u.values[2] = eye->u.values[2] - place->u.values[2];
    fn_8003EEF8(&direction);
    across.u.values[0] = direction.u.values[2];
    across.u.values[1] = 0.0f;
    across.u.values[2] = -direction.u.values[0];
    RS_mtxFromColumns(facing, &across, &y_vector, &direction, place);
    PSMTXConcat(result, facing, corners);
    PSMTXConcat(result, view_matrix, result);
}

// Finds the plants of a kind that the view that is drawn now sees, and writes down how each one is drawn: near ones as models, those further away as
// pictures. Between the two and at the end they fade.
void RS_vegTypeFindVisible(VEGType *type)
{
    ViewCamera *camera = current_view->camera;
    int view = current_view_number;
    const Vec3 *eye = &camera->position;
    float (*view_matrix)[4] = camera->view_matrix[0];
    float model_fade_start;
    float model_end;
    float picture_start;
    float picture_solid_start;
    float picture_fade_start;
    float picture_end;

    // The squares of the distances where models start to fade and are gone, the same for pictures, which are there from some distance on. While a model is still
    // solid, its picture appears; then the model fades.
    if (!type->is_sprite) {
        model_end = RS_square(type->settings.max_geometry_distance);
        picture_start = RS_square(type->settings.max_geometry_distance - 2.0f * type->settings.geometry_sprite_fade_width);
        picture_solid_start = RS_square(type->settings.max_geometry_distance - type->settings.geometry_sprite_fade_width);
        model_fade_start = picture_solid_start;
        picture_fade_start = RS_square(type->settings.max_sprite_distance - type->settings.sprite_fade_out_width);
        picture_end = RS_square(type->settings.max_sprite_distance);
    } else {
        picture_fade_start = RS_square(type->settings.max_sprite_distance - type->settings.sprite_fade_out_width);
        picture_start = 0.0f;
        model_fade_start = -9.9999999e36f;
        picture_solid_start = picture_start;
        picture_end = RS_square(type->settings.max_sprite_distance);
        model_end = model_fade_start;
    }

    bool needs_normal = type->settings.uses_light_source && type->settings.uses_surface_normal;
    Vec3 corner;
    unsigned int count;
    Sphere sphere;

    for (Plant *plants = RS_plantCellFindFirstNear(type->pos_manager, eye, type->settings.max_sprite_distance, &corner, &count, &sphere); plants;
         plants = RS_plantCellFindNextNear(type->pos_manager, &corner, &count, &sphere)) {
        if (count == 0 || !RS_sphereInView(&sphere.center, sphere.radius, &camera->planes))
            continue;
        for (unsigned int i = 0; i < count; i++) {
            Vec3 place;

            place.u.values[0] = RS_loadShortAt(&plants[i].x);
            place.u.values[1] = plants[i].y;
            place.u.values[2] = RS_loadShortAt(&plants[i].z);
            place.RS_add(corner);

            float distance = RS_vec3DistanceSquared(eye, &place);

            if (distance > picture_end)
                continue;

            unsigned int kind = plants[i].type;
            VEGTypeModel *model = &type->models->models[kind];
            Vec3 center;

            center.RS_setSum(place, model->sphere.center);
            if (!RS_sphereInView(&center, model->sphere.radius, &camera->planes))
                continue;

            if (distance <= model_end) {
                unsigned short index;
                MatrixValue *matrices = RS_vegTypeAllocMatrices(&type->matrices[view], &index, 2);

                if (matrices) {
                    Quaternion rotation;
                    Vec3 normal;

                    plants[i].RS_getNormal(normal);
                    if (normal.u.values[1] < 0.0f) {
                        // The ground is above it, so it hangs: first as if it stood on the other side of that ground, then turned upside down
                        Vec3 up;

                        up.RS_setNegative(normal);
                        RS_quatFromUnitAxisDeg(&rotation, &up, (float)plants[i].variation * (360.0f / 256.0f));
                        PSMTXQuat(matrices[0].matrix, &rotation);
                        matrices[0].matrix[0][0] = -matrices[0].matrix[0][0];
                        matrices[0].matrix[1][0] = -matrices[0].matrix[1][0];
                        matrices[0].matrix[2][0] = -matrices[0].matrix[2][0];
                        matrices[0].matrix[0][1] = -matrices[0].matrix[0][1];
                        matrices[0].matrix[1][1] = -matrices[0].matrix[1][1];
                        matrices[0].matrix[2][1] = -matrices[0].matrix[2][1];
                        RS_mtxTranslate(matrices[0].matrix, &place);
                    } else {
                        RS_quatFromUnitAxisDeg(&rotation, &normal, (float)plants[i].variation * (360.0f / 256.0f));
                        PSMTXQuat(matrices[0].matrix, &rotation);
                        RS_mtxTranslate(matrices[0].matrix, &place);
                    }
                    PSMTXConcat(matrices[0].matrix, camera->view_matrix[0], matrices[0].matrix);

                    MatrixValue *turn_only = matrices + 1; // becomes TEXTURE_MATRIX_0, probably for texture coordinates that are made from the normals

                    for (unsigned int row = 0; row < 3; row++) {
                        turn_only->matrix[row][0] = matrices[0].matrix[row][0];
                        turn_only->matrix[row][1] = matrices[0].matrix[row][1];
                        turn_only->matrix[row][2] = matrices[0].matrix[row][2];
                        turn_only->matrix[row][3] = 0.0f;
                    }
                    if (distance <= model_fade_start)
                        type->solid_geometry[view].RS_addModel(index, kind);
                    else
                        type->alpha_geometry[view].RS_addModel(
                            index, kind, (unsigned char)((1.0f - (distance - model_fade_start) / (model_end - model_fade_start)) * 255.0f));
                }
            }

            if (distance < picture_start)
                continue;

            unsigned short index;
            MatrixValue *matrix = RS_vegTypeAllocMatrices(&type->matrices[view], &index, 1);

            if (!matrix)
                continue;

            Vec3 normal;

            plants[i].RS_getNormal(normal);

            unsigned char side; // which picture
            unsigned char blend; // how much of the next one is over it

            if (!type->is_sprite) {
                Vec3 to_eye;
                Vec3 forward; // the z axis without its part along the normal
                Vec3 cross;

                fn_800411C8(matrix->matrix, &to_eye, &place, &normal, eye, view_matrix, model->sprite_matrix);
                forward.u.values[0] = -(normal.u.values[0] * normal.u.values[2]);
                forward.u.values[1] = -(normal.u.values[1] * normal.u.values[2]);
                forward.u.values[2] = 1.0f - normal.u.values[2] * normal.u.values[2];
                RS_vec3Normalize(&forward);

                float cosine = forward.RS_dot(to_eye);

                RS_vec3Cross(&cross, &forward, &to_eye);

                float angle = RS_acos(cosine);

                if (cross.RS_dot(normal) < 0.0f)
                    angle = 6.2831853f - angle;

                // From here on 256 are a full turn: from which side the eye sees the plant, which is turned itself
                unsigned char turn = (unsigned char)(angle * (255.0f / 6.2831853f));

                turn = plants[i].variation - turn;

                unsigned char side_count = type->models->sprite_rotation_count;
                float position = (float)side_count * (float)turn * (1.0f / 256.0f) + 0.5f;
                int whole = (unsigned short)position;

                // Near the border between two sides the earlier one is taken, and the next one lies over it: from 1 to 255 on the way across, half at the border.
                side = whole % side_count;
                position -= whole;
                if (position < 0.1f) {
                    side = side == 0 ? side_count - 1 : side - 1;
                    blend = (unsigned char)(position * 1270.0f) + 128;
                } else if (position > 0.9f)
                    blend = (unsigned char)((position - 0.9f) * 1270.0f) + 1;
                else
                    blend = 0;
            } else {
                RS_makeUprightPicture(matrix->matrix, &place, eye, view_matrix, model->sprite_matrix);
                side = 0;
                blend = 0;
            }

            if (distance <= picture_fade_start) {
                if (distance <= picture_solid_start) {
                    unsigned char alpha = (unsigned char)((distance - picture_start) * 255.0f / (picture_solid_start - picture_start));

                    if (blend == 0) {
                        if (!needs_normal)
                            type->alpha_sprites[view].RS_addPictureAlpha(index, kind, side, alpha);
                        else
                            type->alpha_sprites[view].RS_addPictureAlpha(index, kind, side, alpha, plants[i].normal);
                    } else
                        type->alpha_sprites[view].RS_addBlendAlpha(index, kind, side, blend, alpha);
                } else {
                    if (blend == 0) {
                        if (!needs_normal)
                            type->solid_sprites[view].RS_addPicture(index, kind, side);
                        else
                            type->solid_sprites[view].RS_addPicture(index, kind, side, plants[i].normal);
                    } else
                        type->solid_sprites[view].RS_addBlend(index, kind, side, blend);
                }
            } else {
                unsigned char alpha = (unsigned char)((1.0f - (distance - picture_fade_start) / (picture_end - picture_fade_start)) * 255.0f);

                if (blend == 0) {
                    if (!needs_normal)
                        type->alpha_sprites[view].RS_addPictureAlpha(index, kind, side, alpha);
                    else
                        type->alpha_sprites[view].RS_addPictureAlpha(index, kind, side, alpha, plants[i].normal);
                } else
                    type->alpha_sprites[view].RS_addBlendAlpha(index, kind, side, blend, alpha);
            }
        }
    }
    type->matrices[view].RS_finish();
}

// Draws the plants of a kind that one view sees as models, all with one display list each and matrices from an array.
void RS_vegTypeDrawModels(VEGType *type, int is_alpha)
{
    if (type->is_sprite)
        return;

    int view = current_view_number;

    if (!type->matrices[view].RS_getMemory())
        return;

    const unsigned char *item = is_alpha ? type->alpha_geometry[view].RS_getMemory() : type->solid_geometry[view].RS_getMemory();
    const unsigned char *end = is_alpha ? type->alpha_geometry[view].RS_getFront() : type->solid_geometry[view].RS_getFront();

    if (item >= end)
        return;

    VegetationBundle *bundle = type->models->bundle;

    RS_materialPrepareDraw(bundle->material_flags);
    RS_lightsUseGlobal();
    if (type->light_set != 1)
        RS_lightSetUse(type->light_set);
    RS_vertexFormatsSet(&drawn_vertex_formats, bundle->vertex_formats, bundle->vertex_format_count, 0);
    RS_vertexFormatsSetAttributes(&drawn_vertex_formats, bundle->parts[0].batch->attributes, 1);
    RS_vertexFormatsSetArrays(&drawn_vertex_formats, bundle->parts[0].batch);
    fn_7F637410(ARRAY_POSITION_MATRICES, type->matrices[view].RS_getMemory(), sizeof(MatrixValue));
    fn_7F637410(ARRAY_NORMAL_MATRICES, type->matrices[view].RS_getMemory(), sizeof(float[4]));
    fn_7F637410(ARRAY_TEXTURE_MATRICES, type->matrices[view].RS_getMemory() + sizeof(MatrixValue), sizeof(MatrixValue));
    GXSetCurrentMtx(POSITION_MATRIX_0);

    int fog = RS_layeredFogObjectMask(0, 0.0f, 100000.0f);
    Material *material = bundle->shaders[bundle->parts[0].shader];

    if (is_alpha) {
        if (material->flags & MATERIAL_ALPHA_TESTED) {
            material->flags |= MATERIAL_BLENDED_ALPHA_TESTED;
            RS_materialSetupDraw(material, &veg_type_color, 0, 0, DRAW_WITHOUT_NORMAL_LIGHTS, 0, 0.0f, fog);
            material->flags &= ~MATERIAL_BLENDED_ALPHA_TESTED;
        } else
            RS_materialSetupDraw(material, &veg_type_color, 0, 0, DRAW_WITHOUT_NORMAL_LIGHTS, 0, 0.0f, fog);
    } else
        RS_materialSetupDraw(material, &veg_type_color, 0, 0, DRAW_WITHOUT_NORMAL_LIGHTS, 0, 0.0f, fog);
    fn_7F6377FC();

    while (item < end) {
        unsigned short matrix = *(const unsigned short *)item;

        item += sizeof(unsigned short);
        if (is_alpha)
            RS_constantColorSetAlpha(0, *item++);

        unsigned short model = *(const unsigned short *)item;

        item += sizeof(unsigned short);
        loadPositionMatrix(matrix, 0);
        loadNormalMatrixRow(matrix * 3, 0);
        loadNormalMatrixRow(matrix * 3 + 1, 1);
        loadNormalMatrixRow(matrix * 3 + 2, 2);
        fn_7F63C6AC(matrix, TEXTURE_MATRIX_0, MATRIX_IS_3X4);

        ModelMeshBatch *batch = bundle->parts[bundle->first_parts[model]].batch;

        RS_callDisplayList(batch->display_list.commands, batch->display_list.size);
    }

    if (type->light_set != 1)
        RS_lightSetUse(1);
}

// Draws the plants of a kind that one view sees as pictures: those of the sides of a model, or those of a kind that has no models. In the second pass come
// the ones that are changing into the picture of the next side: their material mixes two textures with the green of the constant color 3.
void RS_vegTypeDrawSprites(VEGType *type, int is_alpha)
{
    int view = current_view_number;

    if (!type->matrices[view].RS_getMemory())
        return;

    const unsigned char *starts[2];
    const unsigned char *ends[2];

    starts[0] = is_alpha ? type->alpha_sprites[view].RS_getMemory() : type->solid_sprites[view].RS_getMemory();
    ends[0] = is_alpha ? type->alpha_sprites[view].RS_getFront() : type->solid_sprites[view].RS_getFront();
    starts[1] = is_alpha ? type->alpha_sprites[view].RS_getBack() : type->solid_sprites[view].RS_getBack();
    ends[1] = is_alpha ? type->alpha_sprites[view].RS_getEnd() : type->solid_sprites[view].RS_getEnd();

    SidePictureList *pictures = type->models->pictures;

    RS_materialPrepareDraw(0);
    if (type->is_sprite && type->settings.uses_light_source)
        RS_lightsUseGlobal();
    else
        RS_lightsUseNone();
    if (!type->is_sprite) {
        fn_7F63A210(pictures->pictures[0]->textures, 0);
        fn_7F63A210(pictures->pictures[0]->textures, 1);
        GXClearVtxDesc();
        GXSetVtxDesc(ATTRIBUTE_POSITION, STORED_AS_INDEX_16);
        GXSetVtxDesc(ATTRIBUTE_TEXTURE_0, STORED_AS_INDEX_16);
    } else {
        fn_7F63A210(&type->models->texture, 0);
        GXSetVtxAttrFmt(0, ATTRIBUTE_POSITION, POSITION_XY, NUMBER_U8, 0);
        GXSetVtxAttrFmt(0, ATTRIBUTE_NORMAL, NORMAL_ALONE, NUMBER_S8, 7);
        GXSetVtxAttrFmt(0, ATTRIBUTE_TEXTURE_0, TEXTURE_ST, NUMBER_U8, 0);
    }
    GXSetCurrentMtx(POSITION_MATRIX_0);
    fn_7F637410(ARRAY_POSITION_MATRICES, type->matrices[view].RS_getMemory(), sizeof(MatrixValue));

    const VEGTypeModel *models = type->models->models;

    for (unsigned int pass = 0; pass < (type->is_sprite ? 1 : 2); pass++) {
        if (starts[pass] >= ends[pass])
            continue;

        if (!type->is_sprite) {
            switch (pass) {
            case 0:
                veg_sprite_material.kind = MATERIAL_KIND_TEXTURE;
                if (!type->is_sprite)
                    RS_materialSetTexture(&veg_sprite_material, 0, 0, pictures->pictures[0]->textures);
                else
                    RS_materialSetTexture(&veg_sprite_material, 0, 0, &type->models->texture);
                RS_materialSetTextureCount(&veg_sprite_material, 1);
                break;
            case 1:
                veg_sprite_material.kind = MATERIAL_KIND_TWO_TEXTURES;
                RS_materialSetTexture(&veg_sprite_material, 0, 0, pictures->pictures[0]->textures);
                RS_materialSetTexture(&veg_sprite_material, 1, 1, pictures->pictures[0]->textures);
                RS_materialSetTextureCount(&veg_sprite_material, 2);
                break;
            }
            veg_sprite_material.flags = (!is_alpha ? MATERIAL_KEEPS_LIGHTS : MATERIAL_KEEPS_LIGHTS | MATERIAL_BLENDED_ALPHA_TESTED) | MATERIAL_UNLIT | MATERIAL_ALPHA_TESTED;
        } else if (!type->settings.uses_light_source) {
            veg_sprite_material.kind = MATERIAL_KIND_TEXTURE;
            if (!type->is_sprite)
                RS_materialSetTexture(&veg_sprite_material, 0, 0, pictures->pictures[0]->textures);
            else
                RS_materialSetTexture(&veg_sprite_material, 0, 0, &type->models->texture);
            RS_materialSetTextureCount(&veg_sprite_material, 1);
            veg_sprite_material.flags = !is_alpha ? MATERIAL_KEEPS_LIGHTS | MATERIAL_UNLIT | MATERIAL_ALPHA_TESTED
                                                  : MATERIAL_KEEPS_LIGHTS | MATERIAL_UNLIT | MATERIAL_ALPHA_TESTED | MATERIAL_BLENDED_ALPHA_TESTED;
        } else {
            veg_sprite_material.kind = MATERIAL_KIND_TEXTURE;
            if (!type->is_sprite)
                RS_materialSetTexture(&veg_sprite_material, 0, 0, pictures->pictures[0]->textures);
            else
                RS_materialSetTexture(&veg_sprite_material, 0, 0, &type->models->texture);
            RS_materialSetTextureCount(&veg_sprite_material, 1);
            veg_sprite_material.flags = !is_alpha ? MATERIAL_ALPHA_TESTED : MATERIAL_ALPHA_TESTED | MATERIAL_BLENDED_ALPHA_TESTED;
        }

        int fog = RS_layeredFogObjectMask(0, 0.0f, 100000.0f);

        RS_renderStateForgetMaterial(&veg_sprite_material);
        RS_materialSetupDraw(&veg_sprite_material, &veg_type_color, 0, 0, 0, 0, 0.0f, fog);
        if (!type->is_sprite) {
            RS_gfxSetCullMode(HIDE_NO_SIDES);
            fn_7F6377FC();
            for (const unsigned char *item = starts[pass]; item < ends[pass];) {
                unsigned short matrix = *(const unsigned short *)item;

                item += sizeof(unsigned short);

                unsigned short model = *(const unsigned short *)item;

                item += sizeof(unsigned short);

                unsigned char side = *item++;

                if (pass == 1) {
                    RS_constantColorSetGreen(3, *item++);
                    GXWGFifo[0].as_u8 = DISPLAY_LIST_LOAD_BP;
                    GXWGFifo[0].as_u32 = models[model].next_texture_commands[side];
                }
                if (is_alpha)
                    RS_constantColorSetAlpha(0, *item++);

                const SidePictures *picture = pictures->pictures[model];

                loadPositionMatrix(matrix, 0);
                fn_7F637410(ATTRIBUTE_POSITION, picture->pieces, 2 * sizeof(short));
                fn_7F637410(ATTRIBUTE_TEXTURE_0, picture->pieces, 2 * sizeof(short));
                GXSetVtxAttrFmt(0, ATTRIBUTE_POSITION, POSITION_XY, NUMBER_S16, picture->height_shift);
                GXSetVtxAttrFmt(0, ATTRIBUTE_TEXTURE_0, TEXTURE_ST, NUMBER_S16, picture->height_shift);
                GXWGFifo[0].as_u8 = DISPLAY_LIST_LOAD_BP;
                GXWGFifo[0].as_u32 = models[model].texture_commands[side];

                // The pieces of the first strip of this side, each with four corners
                unsigned int count = picture->piece_counts[picture->strip_count * side];
                unsigned short corner = picture->corner_count * side;

                for (unsigned int i = 0; i < count; i++) {
                    GXBegin(PRIMITIVE_QUADS, 0, 4);
                    GXWGFifo[0].as_u16 = corner; // of the position, then the same one of the texture coordinates
                    GXWGFifo[0].as_u16 = corner++;
                    GXWGFifo[0].as_u16 = corner;
                    GXWGFifo[0].as_u16 = corner++;
                    GXWGFifo[0].as_u16 = corner;
                    GXWGFifo[0].as_u16 = corner++;
                    GXWGFifo[0].as_u16 = corner;
                    GXWGFifo[0].as_u16 = corner++;
                }
            }
        } else {
            if (type->settings.uses_light_source) {
                if (!type->settings.uses_surface_normal) {
                    // The normals below point to the eye
                    Matrix34 matrix;

                    RS_mtxIdentity(matrix);
                    GXLoadNrmMtxImm(matrix, POSITION_MATRIX_0);
                } else
                    GXLoadNrmMtxImm(current_view->camera->view_matrix[0], POSITION_MATRIX_0);
            }
            RS_gfxSetCullMode(HIDE_NO_SIDES);
            GXClearVtxDesc();
            GXSetVtxDesc(ATTRIBUTE_POSITION, STORED_DIRECTLY);
            if (type->settings.uses_light_source)
                GXSetVtxDesc(ATTRIBUTE_NORMAL, STORED_DIRECTLY);
            GXSetVtxDesc(ATTRIBUTE_TEXTURE_0, STORED_DIRECTLY);
            fn_7F6377FC();

            unsigned int current_model = 0xffff; // no texture is set yet

            for (const unsigned char *item = starts[0]; item < ends[0];) {
                loadPositionMatrix(*(const unsigned short *)item, 0);
                item += sizeof(unsigned short);

                unsigned short model = *(const unsigned short *)item;

                item += sizeof(unsigned short) + 1; // and the side, which is always 0
                if (is_alpha)
                    RS_constantColorSetAlpha(0, *item++);
                if (model != current_model) {
                    GXWGFifo[0].as_u8 = DISPLAY_LIST_LOAD_BP;
                    GXWGFifo[0].as_u32 = models[model].texture_commands[0];
                    current_model = model;
                }
                // A rectangle with the corners 0 0, 1 0, 1 1 and 0 1. Each has x and y in 8 bits, then the normal if it is lit, then the same two numbers as its
                // place in the texture.
                if (type->settings.uses_light_source && type->settings.uses_surface_normal) {
                    unsigned short normal_xy = *(const unsigned short *)item;
                    unsigned char normal_z = item[2];

                    item += 3;
                    GXWGFifo[0].as_u8 = DISPLAY_LIST_QUADS;
                    GXWGFifo[0].as_u16 = 4;
                    GXWGFifo[0].as_u16 = 0;
                    GXWGFifo[0].as_u16 = normal_xy;
                    GXWGFifo[0].as_u8 = normal_z;
                    GXWGFifo[0].as_u16 = 0;
                    GXWGFifo[0].as_u16 = 0x100;
                    GXWGFifo[0].as_u16 = normal_xy;
                    GXWGFifo[0].as_u8 = normal_z;
                    GXWGFifo[0].as_u16 = 0x100;
                    GXWGFifo[0].as_u16 = 0x101;
                    GXWGFifo[0].as_u16 = normal_xy;
                    GXWGFifo[0].as_u8 = normal_z;
                    GXWGFifo[0].as_u16 = 0x101;
                    GXWGFifo[0].as_u16 = 1;
                    GXWGFifo[0].as_u16 = normal_xy;
                    GXWGFifo[0].as_u8 = normal_z;
                    GXWGFifo[0].as_u16 = 1;
                } else {
                    GXWGFifo[0].as_u8 = DISPLAY_LIST_QUADS;
                    GXWGFifo[0].as_u16 = 4;
                    if (!type->settings.uses_light_source) {
                        GXWGFifo[0].as_u32 = 0;
                        GXWGFifo[0].as_u32 = 0x1000100;
                        GXWGFifo[0].as_u32 = 0x1010101;
                        GXWGFifo[0].as_u32 = 0x10001;
                    } else {
                        GXWGFifo[0].as_u32 = 0; // two bytes for the place, two for the normal, whose z is 1: 127
                        GXWGFifo[0].as_u8 = 127;
                        GXWGFifo[0].as_u16 = 0;
                        GXWGFifo[0].as_u32 = 0x1000000;
                        GXWGFifo[0].as_u8 = 127;
                        GXWGFifo[0].as_u16 = 0x100;
                        GXWGFifo[0].as_u32 = 0x1010000;
                        GXWGFifo[0].as_u8 = 127;
                        GXWGFifo[0].as_u16 = 0x101;
                        GXWGFifo[0].as_u32 = 0x10000;
                        GXWGFifo[0].as_u8 = 127;
                        GXWGFifo[0].as_u16 = 1;
                    }
                }
            }
        }
    }
}

// Whether a kind of plants without models is for this level at this time of the day. Only part 5 of the training level has some that change: "RockSprites" there
// has other pictures in the morning, in the evening and at night, and no other kind is taken. All other parts and levels take every kind.
int RS_vegTypeIsForTimeOfDay(const char *name)
{
    if (!dynamic_cast<LEVEL_Training *>(current_level) || RS_levelGetPart(current_level) != 5)
        return 1;
    switch (time_of_day) {
    case TIME_MORNING:
        return fn_80019A38("RockSprites_dawn", name) == 0;
    case TIME_DAY:
        return fn_80019A38("RockSprites", name) == 0;
    case TIME_EVENING:
        return fn_80019A38("RockSprites_dusk", name) == 0;
    case TIME_NIGHT:
        return fn_80019A38("RockSprites_night", name) == 0;
    }
    return 0;
}

// Makes an address from a distance from the start of a file.
template <class T> inline void RS_relocate(T *&pointer, const void *file)
{
    pointer = (T *)((int)pointer + (int)file);
}

// Makes the kinds of small plants of a level from its files: "veggrp" has those with models, "sprgrp" those that are only pictures.
void RS_vegTypesInit()
{
    used_veg_type_count = 0;
    are_veg_types_hidden = 0;
    if (current_level) {
        unsigned int count = 0;
        VEGGroupFile *groups = (VEGGroupFile *)RS_textureFind("veggrp", 0);
        SpriteGroupFile *sprites = (SpriteGroupFile *)RS_textureFind("sprgrp", 0);

        if (groups)
            count = groups->count;
        if (sprites) {
            for (unsigned int i = 0; i < sprites->count; i++) {
                if (RS_vegTypeIsForTimeOfDay(sprites->entries[i].name))
                    count++;
            }
        }
        if (count) {
            veg_types.types = new VEGType[count];
            veg_types.count = count;

            unsigned int first_sprite;

            if (groups) {
                for (unsigned int i = 0; i < groups->count; i++) {
                    VEGGroupEntry *entry = &groups->entries[i];

                    RS_relocate(entry->model_names, groups);
                    for (unsigned int j = 0; j < entry->model_count; j++)
                        RS_relocate(entry->model_names[j], groups);

                    VEGTypeInfo info;

                    info.name = entry->name;
                    info.model_count = entry->model_count;
                    info.model_names = entry->model_names;
                    info.texture_ids = 0;
                    info.width = entry->width;
                    info.height = entry->height;
                    info.level_count = entry->level_count;
                    info.sprite_rotation_count = entry->sprite_rotation_count;
                    info.strip_count = entry->strip_count;
                    info.max_pieces = entry->max_pieces;
                    info.world_width = entry->width_scale;
                    info.world_height = entry->pitch;
                    info.uses_level_light = entry->uses_level_light;
                    RS_vegTypeInit(&veg_types.types[i], &info, 0);
                }
                first_sprite = groups->count;
            } else {
                first_sprite = 0;
            }
            if (sprites) {
                unsigned int number = 0;

                for (unsigned int i = 0; i < sprites->count; i++) {
                    SpriteGroupEntry *entry = &sprites->entries[i];

                    if (RS_vegTypeIsForTimeOfDay(entry->name)) {
                        RS_relocate(entry->images, sprites);

                        VEGTypeInfo info;

                        info.name = entry->name;
                        info.model_count = entry->image_count;
                        info.model_names = 0;
                        info.texture_ids = new TextureChecksum[entry->image_count];
                        for (unsigned int j = 0; j < entry->image_count; j++)
                            info.texture_ids[j] = entry->images[j].id;
                        info.world_width = entry->width;
                        info.world_height = entry->height;
                        info.sprite_width = entry->images[0].width;
                        info.sprite_height = entry->images[0].height;
                        info.sprite_image_format = entry->images[0].format;
                        RS_vegTypeInit(&veg_types.types[first_sprite + number], &info, 0);
                        delete[] info.texture_ids;
                        number++;
                    }
                }
            }
            return;
        }
    }
    veg_types.count = 0;
}

// Draws all kinds of small plants, first everything that is solid and then what one can see through. Finds the plants in view before the first, and forgets
// them after the second.
void RS_vegTypesDraw(int is_alpha)
{
    if (veg_types.count) {
        if (!is_alpha) {
            for (unsigned int i = 0; i < veg_types.count; i++)
                RS_vegTypeFindVisible(&veg_types.types[i]);
        }
        if (!are_veg_types_hidden) {
            for (unsigned int i = 0; i < veg_types.count; i++) {
                RS_vegTypeDrawModels(&veg_types.types[i], is_alpha);
                RS_vegTypeDrawSprites(&veg_types.types[i], is_alpha);
            }
        }
        if (is_alpha) {
            for (unsigned int i = 0; i < veg_types.count; i++)
                veg_types.types[i].RS_forgetView(current_view_number);
        }
    }
}

// Empties a list of what is drawn of a kind of plants.
void VEGTypeItems::RS_reset()
{
    front = memory;
    back = end;
}

// Removes all kinds of small plants, when a level ends.
void RS_vegTypesFree()
{
    if (veg_types.count)
        delete[] veg_types.types;
}

// Does nothing. The main loop calls it in every frame.
void RS_vegTypesUpdate(float)
{
}

// Hides the small plants or shows them again. Cutscenes do that.
void RS_vegTypesSetHidden(int is_hidden)
{
    are_veg_types_hidden = is_hidden;
}
