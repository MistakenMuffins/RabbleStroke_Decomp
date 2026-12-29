#include "asteroids/asteroid_field.h"
#include "audio/atmosphere.h"
#include "effects/effect.h"
#include "globals.h"
#include "graphics/cache_stream.h"
#include "graphics/display_list.h"
#include "graphics/side_pictures.h"
#include "graphics/view.h"
#include "landscape/landscape.h"
#include "level_data/level_data.h"
#include "levels/level.h"
#include "math_asm.h"
#include "models/model.h"
#include "objects/object.h"
#include "objects/object_table.h"
#include "stdlib.h"
#include "system/memory_heap.h"
#include "system/random.h"
#include "vegetation/vegetation.h"
#include "weapons/laser.h"

#define PI 3.1415927f

enum { MAX_FLAT_PLANTS = 6 };

// The list of models with room for all of them.
struct FlatVegetationModels {
    VegetationModels models;
    const char *more_names[MAX_FLAT_PLANTS - 1];
    float shares[MAX_FLAT_PLANTS];
};

// What finds the material of the landscape and how plants stand on it: one for all plants.
LandscapeLookup vegetation_lookup;

// Releases everything that the vegetation of a level has: the models, the pictures and all memory.
void RS_vegetationDataFree()
{
    unsigned int i;

    for (i = 0; i < current_vegetation.view_count; i++) {
        if (!current_vegetation.disable_counts[i])
            RS_vegetationSetViewportVisible(i, 0);
    }
    if (!current_vegetation.settings->uses_sprites)
        RS_collideRemoveTest(RS_rayHitsTrees, RS_sweepHitsTrees);
    for (i = 0; i < current_vegetation.tree_count; i++)
        RS_modelInstanceRemove((int)current_vegetation.trees[i].model);
    for (i = 0; i < current_vegetation.fern_count; i++)
        RS_modelInstanceRemove((int)current_vegetation.ferns[i].model);
    delete current_vegetation.tree_pictures;
    delete current_vegetation.fern_pictures;
    current_vegetation.tree_pictures = 0;
    current_vegetation.fern_pictures = 0;
    delete current_vegetation.render_stream;
    for (i = 0; i < current_vegetation.view_count; i++)
        delete current_vegetation.fern_managers[i];
    if (current_vegetation.tree_bundle)
        RS_modelBundleFree(current_vegetation.tree_bundle);
    if (current_vegetation.fern_bundle)
        RS_modelBundleFree(current_vegetation.fern_bundle);
    RS_memFree(current_vegetation.visible_cells);
    RS_memFree(current_vegetation.materials);
    RS_memFree(current_vegetation.placed_plants);
    RS_memFree(current_vegetation.first_placed_plants);
    RS_memFree(placed_plant_models);
}

// Works out the squares of the distances between which trees and ferns fade from their models to flat pictures and to nothing, unless the settings make
// no sense.
void RS_vegetationSetFades()
{
    VegetationSettings *settings = current_vegetation.settings;
    float cell_radius = current_vegetation.cell_size * 0.70710677f; // from its middle to a corner

    if (current_vegetation.tree_count && settings->tree_to_sprite.end > settings->tree_to_sprite.start) {
        current_vegetation.tree_to_sprite.start = settings->tree_to_sprite.start * settings->tree_to_sprite.start;
        current_vegetation.tree_to_sprite.end = settings->tree_to_sprite.end * settings->tree_to_sprite.end;
        current_vegetation.tree_to_sprite.scale = 1.0f / (current_vegetation.tree_to_sprite.end - current_vegetation.tree_to_sprite.start);
    }
    if (current_vegetation.fern_count) {
        for (unsigned int i = 0; i < current_vegetation.fern_bundle->shader_count; i++) {
            if (settings->fern_to_sprite[i].end > settings->fern_to_sprite[i].start) {
                current_vegetation.fern_to_sprite_start[i] = settings->fern_to_sprite[i].start * settings->fern_to_sprite[i].start;
                current_vegetation.fern_to_sprite_end[i] = settings->fern_to_sprite[i].end * settings->fern_to_sprite[i].end;
                current_vegetation.fern_to_sprite_scale[i] = 1.0f / (current_vegetation.fern_to_sprite_end[i]
                                                                     - current_vegetation.fern_to_sprite_start[i]);
            }
            if (settings->fern_to_nothing[i].end > settings->fern_to_nothing[i].start) {
                current_vegetation.fern_to_nothing_start[i] = settings->fern_to_nothing[i].start * settings->fern_to_nothing[i].start;
                current_vegetation.fern_to_nothing_end[i] = settings->fern_to_nothing[i].end * settings->fern_to_nothing[i].end;
                current_vegetation.fern_to_nothing_scale[i] = 1.0f / (current_vegetation.fern_to_nothing_end[i]
                                                                      - current_vegetation.fern_to_nothing_start[i]);
                current_vegetation.fern_limit[i] = (settings->fern_to_nothing[i].end + cell_radius) * (settings->fern_to_nothing[i].end
                    + cell_radius);
            }
        }
        if (settings->fern_from_nothing.end > settings->fern_from_nothing.start) {
            current_vegetation.fern_from_nothing.start = settings->fern_from_nothing.start * settings->fern_from_nothing.start;
            current_vegetation.fern_from_nothing.end = settings->fern_from_nothing.end * settings->fern_from_nothing.end;
            current_vegetation.fern_from_nothing.scale = 1.0f / (current_vegetation.fern_from_nothing.end
                                                                 - current_vegetation.fern_from_nothing.start);
        }
    }
}

// Loads the models of all kinds of trees and ferns.
void RS_vegetationLoadModels(LevelDataTable *table)
{
    current_vegetation.tree_count = table->vegetation_models->tree_count;
    current_vegetation.fern_count = table->vegetation_models->fern_count;
    current_vegetation.materials = (Material *)RS_memAlloc(VEGETATION_MATERIAL_COUNT * sizeof(Material)
        + current_vegetation.tree_count * sizeof(VegetationTree) + current_vegetation.fern_count * sizeof(VegetationFern),
        MEMORY_FLAG_CLEAR | MEMORY_FLAG_PHYSICAL | MEMORY_FLAG_UNUSED_4);
    current_vegetation.trees = (VegetationTree *)&current_vegetation.materials[VEGETATION_MATERIAL_COUNT];
    current_vegetation.ferns = (VegetationFern *)&current_vegetation.trees[current_vegetation.tree_count];
    if (!current_vegetation.tree_count)
        current_vegetation.trees = 0;
    if (!current_vegetation.fern_count)
        current_vegetation.ferns = 0;
    for (unsigned int i = 0; i < current_vegetation.tree_count; i++) {
        VegetationTree *tree = &current_vegetation.trees[i];

        tree->model = RS_miniInstanceCreate(table->vegetation_models->names[i], 0);
        RS_modelInstanceGetLocalSphere((int)tree->model, &tree->sphere);
    }
    for (unsigned int j = 0; j < current_vegetation.fern_count; j++) {
        VegetationFern *fern = &current_vegetation.ferns[j];

        fern->model = RS_miniInstanceCreate(table->vegetation_models->names[current_vegetation.tree_count + j], 0);
        RS_modelInstanceGetLocalSphere((int)fern->model, &fern->sphere);
    }
}

// Puts the models of all trees together into one, and those of the ferns into another.
void RS_vegetationMakeBundles()
{
    unsigned int i;

    if (current_vegetation.tree_count) {
        RS_modelBundleStart();
        for (i = 0; i < current_vegetation.tree_count; i++)
            RS_modelBundleAddModel(current_vegetation.trees[i].model, 0);
        current_vegetation.tree_bundle = RS_modelBundleCreate(1, "forestTrees", 0.0f);
    }
    if (current_vegetation.fern_count) {
        int sways = current_vegetation.settings->fern_sway > 0.0f;

        RS_modelBundleStart();
        for (i = 0; i < current_vegetation.fern_count; i++)
            RS_modelBundleAddModel(current_vegetation.ferns[i].model, sways);
        current_vegetation.fern_bundle = RS_modelBundleCreate(1, "forestFerns", current_vegetation.settings->fern_sway);
        for (i = 0; i < current_vegetation.fern_count; i++)
            current_vegetation.ferns[i].shader = current_vegetation.fern_bundle->parts[current_vegetation.fern_bundle->first_parts[i]].shader;
    }
}

// Finds out which of the two materials of the trees is that of the trunks and which one that of the leaves, if all trees are drawn as models. If there are two,
// it also takes MATERIAL_WITHOUT_GLOW off both of them. The trunks are those with a bump map; if both have one, the material with the name "trunk" is theirs.
void RS_vegetationFindTreeShaders()
{
    if (!current_vegetation.settings->uses_sprites) {
        if (current_vegetation.tree_bundle->shader_count == 1) {
            current_vegetation.trunk_shader = 0;
            current_vegetation.leaves_shader = 255;
        } else {
            unsigned int found_count = 0;
            unsigned int i;

            for (i = 0; i < current_vegetation.tree_bundle->shader_count; i++) {
                if (current_vegetation.tree_bundle->shaders[i]->textures.uses[MATERIAL_USE_BUMP].texture != -1) {
                    current_vegetation.trunk_shader = i;
                    found_count++;
                }
                current_vegetation.tree_bundle->shaders[i]->flags &= ~MATERIAL_WITHOUT_GLOW;
            }
            if (found_count > 1) {
                for (i = 0; i < current_vegetation.tree_bundle->shader_count; i++) {
                    if (!RS_stringCompareNoCase(current_vegetation.tree_bundle->shaders[i]->name, "trunk")) {
                        current_vegetation.trunk_shader = i;
                        break;
                    }
                }
            }
            current_vegetation.leaves_shader = 1 - current_vegetation.trunk_shader;
        }
    }
}

// Makes the lists that the plants to be drawn go into each frame. The main list has their matrices.
void RS_vegetationInitDrawLists()
{
    current_vegetation.render_stream = new CacheStreams(sizeof(MatrixValue));
    if (current_vegetation.tree_count) {
        // An item ends with a bit for each part of the tree
        current_vegetation.geometry_trees = RS_cacheStreamsAdd(current_vegetation.render_stream,
            current_vegetation.tree_bundle->part_word_count * sizeof(unsigned int) + sizeof(VegetationGeometryItem),
            current_vegetation.settings->max_drawn_geometry_trees, 1);
        current_vegetation.sprite_trees = RS_cacheStreamsAdd(current_vegetation.render_stream, sizeof(VegetationSpriteItem),
                                                             current_vegetation.settings->max_drawn_sprite_trees, 1);
    }
    if (current_vegetation.fern_count) {
        current_vegetation.geometry_ferns = RS_cacheStreamsAdd(current_vegetation.render_stream, sizeof(VegetationGeometryItem),
                                                               current_vegetation.settings->max_drawn_geometry_ferns, 1);
        current_vegetation.sprite_ferns = RS_cacheStreamsAdd(current_vegetation.render_stream, sizeof(VegetationSpriteItem),
                                                             current_vegetation.settings->max_drawn_sprite_ferns, 1);
    }
    if (current_vegetation.settings->uses_sprites && current_vegetation.fern_picture_count)
        current_vegetation.fern_shadows = RS_cacheStreamsAdd(current_vegetation.render_stream, sizeof(VegetationLightItem),
            current_vegetation.settings->max_drawn_geometry_ferns + current_vegetation.settings->max_drawn_sprite_ferns, 0);
    RS_cacheStreamsAlloc(current_vegetation.render_stream);
}

// Makes the pictures of all kinds of trees and ferns, for those that are far away, or reads them from the files of an earlier time.
void RS_vegetationMakePictures(LevelDataTable *table, GAME *level)
{
    char file_name[128];
    Vec3 light_directions[2];
    unsigned int light_count = 1;

    if (current_vegetation.settings->pictures_have_two_lights)
        light_count = 2;
    for (unsigned int i = 0; i < light_count; i++)
        RS_lightAnglesToDirection(&light_directions[i], &level->light_angles[i]);
    current_vegetation.fern_pictures = current_vegetation.tree_pictures = 0;

    unsigned int i;
    int part = current_vegetation.settings->pictures_same_in_all_parts ? 0 : RS_levelGetPart((GAMElevel *)level);

    if (current_vegetation.tree_count) {
        sprintf(file_name, "%s_%02ld_%s", level->folder, part, "trees");
        current_vegetation.tree_pictures = new SidePictureList(file_name, current_vegetation.tree_count, 2);
        if (!RS_sidePictureListLoad(current_vegetation.tree_pictures)) {
            SidePictureMaker *maker = new SidePictureMaker;

            RS_sidePictureMakerSetColumns(maker, VEGETATION_COLUMN_COUNT, 360.0f);
            RS_sidePictureMakerSetLights(maker, &level->ambient_color, &light_directions[0], &level->light_colors[0],
                                         light_count == 2 ? &light_directions[1] : 0, &level->light_colors[1]);
            // 8 strips with room for 8 pieces each: RS_vegetationDrawTreeSprites counts on that, and VegetationSpriteItem::visible_strips has a bit for each strip
            RS_sidePictureMakerSetPieces(maker, 8, 8);
            if (current_vegetation.settings->dynamic_rim)
                RS_sidePictureMakerSetCallback(maker, RS_vegetationSetPictureRim);
            for (i = 0; i < current_vegetation.tree_count; i++) {
                RS_sidePictureMakerSetSize(maker, GX_TF_RGB5A3, 128, 512, 4, 0.35f);
                new SidePictures(current_vegetation.tree_pictures, maker, current_vegetation.trees[i].model, table->vegetation_models->names[i]);
            }
            delete maker;
            RS_sidePictureListWriteConfig(current_vegetation.tree_pictures);
        }
    }

    // With uses_sprites the last fern gets none: probably it is the one that lies on the ground, which is only ever drawn as a model
    unsigned int fern_count = current_vegetation.fern_count;

    if (current_vegetation.settings->uses_sprites)
        fern_count--;
    current_vegetation.fern_picture_count = fern_count;
    if (fern_count) {
        sprintf(file_name, "%s_%02ld_%s", level->folder, part, "ferns");
        current_vegetation.fern_pictures = new SidePictureList(file_name, current_vegetation.fern_picture_count, 2);
        if (!RS_sidePictureListLoad(current_vegetation.fern_pictures)) {
            SidePictureMaker *maker = new SidePictureMaker;
            int width = current_vegetation.settings->uses_sprites ? 128 : 64;
            int height = current_vegetation.settings->uses_sprites ? 128 : 64;

            RS_sidePictureMakerSetColumns(maker, VEGETATION_COLUMN_COUNT, 360.0f);
            RS_sidePictureMakerSetLights(maker, &level->ambient_color, &light_directions[0], &level->light_colors[0],
                                         light_count == 2 ? &light_directions[1] : 0, &level->light_colors[1]);
            RS_sidePictureMakerSetSize(maker, GX_TF_RGB5A3, width, height, 3, 1.0f);
            RS_sidePictureMakerSetSuperSampled(maker, 1);
            if (current_vegetation.settings->uses_sprites)
                RS_sidePictureMakerSetAlpha(maker, current_vegetation.settings->tree_geom_alpha);
            for (i = 0; i < current_vegetation.fern_picture_count; i++)
                new SidePictures(current_vegetation.fern_pictures, maker, current_vegetation.ferns[i].model,
                    table->vegetation_models->names[current_vegetation.tree_count + i]);
            delete maker;
            RS_sidePictureListWriteConfig(current_vegetation.fern_pictures);
        }
    }
}

// Prepares the pictures of the trees and ferns for drawing: the commands that choose them, and how large they are.
void RS_vegetationInitSprites()
{
    unsigned int i;
    SidePictures *pictures;
    float left, right, top, bottom; // the rectangle: as wide as the pictures are, and as high as the sphere around the plant
    int first_command = BP_TEXTURE_PIXELS >> 24; // the number of the register that has the address of the first texture

    for (i = 0; i < current_vegetation.tree_count; i++) {
        if (current_vegetation.tree_pictures && (pictures = current_vegetation.tree_pictures->pictures[i])) {
            VegetationTree *tree = &current_vegetation.trees[i];

            for (unsigned int column = 0; column < VEGETATION_COLUMN_COUNT; column++) {
                tree->sprite.texture_commands[0][column] = pictures->RS_getTexture(column)->address & 0xffffff | first_command << 24;
                tree->sprite.texture_commands[1][column] =
                    pictures->RS_getTexture((column + 1) % VEGETATION_COLUMN_COUNT)->address & 0xffffff | (first_command + 1) << 24;
            }
            top = tree->sphere.center.u.values[1] + tree->sphere.radius;
            right = pictures->width_scale * tree->sphere.radius;
            left = -right;
            bottom = tree->sphere.center.u.values[1] - tree->sphere.radius;
            RS_mtxIdentity(tree->sprite.corner_matrix);
            tree->sprite.corner_matrix[0][0] = right - left;
            tree->sprite.corner_matrix[0][3] = left;
            tree->sprite.corner_matrix[1][1] = bottom - top;
            tree->sprite.corner_matrix[1][3] = top;
        }
    }
    for (i = 0; i < current_vegetation.fern_picture_count; i++) {
        if (pictures = current_vegetation.fern_pictures->pictures[i]) {
            VegetationFern *fern = &current_vegetation.ferns[i];

            for (unsigned int column = 0; column < VEGETATION_COLUMN_COUNT; column++) {
                fern->sprite.texture_commands[0][column] = pictures->RS_getTexture(column)->address & 0xffffff | first_command << 24;
                fern->sprite.texture_commands[1][column] =
                    pictures->RS_getTexture((column + 1) % VEGETATION_COLUMN_COUNT)->address & 0xffffff | (first_command + 1) << 24;
            }
            top = fern->sphere.center.u.values[1] + fern->sphere.radius;
            right = pictures->width_scale * fern->sphere.radius;
            left = -right;
            bottom = fern->sphere.center.u.values[1] - fern->sphere.radius;
            RS_mtxIdentity(fern->sprite.corner_matrix);
            fern->sprite.corner_matrix[0][0] = right - left;
            fern->sprite.corner_matrix[0][3] = left;
            fern->sprite.corner_matrix[1][1] = bottom - top;
            fern->sprite.corner_matrix[1][3] = top;
        }
    }
}

// Measures the trees if all of them are drawn as models, and finds out which kinds are small ones.
void RS_vegetationMeasureTrees()
{
    if (!current_vegetation.settings->uses_sprites) {
        float largest = 0.0f;
        unsigned int i;

        for (i = 0; i < current_vegetation.tree_count; i++) {
            VegetationTree *tree = &current_vegetation.trees[i];

            RS_treeMeasure(&tree->trunk_radius, &tree->leaves_radius, &tree->size, i);
            largest = MAX(largest, tree->size);
        }
        for (i = 0; i < current_vegetation.tree_count; i++)
            current_vegetation.trees[i].is_small = current_vegetation.trees[i].size < largest * 0.5f;

        VegetationBundle *bundle = current_vegetation.tree_bundle;

        for (unsigned int j = 0; j < bundle->part_count; j++) {
            bundle->parts[j].sphere.radius = bundle->parts[j].batch->bounds->sphere.radius;
            bundle->parts[j].sphere.center = bundle->parts[j].batch->bounds->sphere.center;
        }
    }
}

// Measures a kind of tree: how far its trunk and its leaves reach from the middle, and its height. Without a file that has these numbers it goes through all
// vertices.
void RS_treeMeasure(float *trunk_radius, float *leaves_radius, float *height, unsigned int tree)
{
    VegetationBundle *bundle = current_vegetation.tree_bundle;
    float highest = current_vegetation.has_small_trees ? 15.0f : 40.0f; // point of the trunk that counts

    if (bundle->measures) {
        const float *measures = RS_modelBundleGetMeasures(bundle, tree);

        *trunk_radius = measures[0];
        *leaves_radius = measures[1];
        *height = measures[2];
    } else {
        Vec3 *points = (Vec3 *)RS_memAlloc(bundle->vertex_count * sizeof(Vec3), 0);
        unsigned int count = 0;
        unsigned int i;
        unsigned int vertex_count;
        unsigned short part = bundle->first_shader_parts[tree][current_vegetation.trunk_shader];
        unsigned short end = bundle->first_shader_parts[tree][current_vegetation.trunk_shader + 1];

        for (; part < end; part++) {
            vertex_count = RS_modelBundleGetVertexCount(bundle, part);

            for (i = 0; i < vertex_count; i++)
                RS_modelBundleGetVertex(&points[count + i], bundle, part, i);
            count += vertex_count;
        }
        *trunk_radius = RS_treeGetTrunkRadius(points, count, highest);
        *height = RS_treeGetHeight(points, count);
        *leaves_radius = *trunk_radius;
        if (current_vegetation.tree_bundle->shader_count > 1) {
            count = 0;
            part = bundle->first_shader_parts[tree][current_vegetation.leaves_shader];
            end = bundle->first_shader_parts[tree][current_vegetation.leaves_shader + 1];
            for (; part < end; part++) {
                vertex_count = RS_modelBundleGetVertexCount(bundle, part);

                for (i = 0; i < vertex_count; i++)
                    RS_modelBundleGetVertex(&points[count + i], bundle, part, i);
                count += vertex_count;
            }

            float largest = 0.0f;

            for (i = 0; i < count; i++) {
                float distance = points[i].u.values[0] * points[i].u.values[0] + points[i].u.values[2] * points[i].u.values[2];

                largest = MAX(largest, distance);
            }
            *leaves_radius = RS_sqrt(largest);
        }
        if (!bundle->measures) {
            float measures[3];

            measures[0] = *trunk_radius;
            measures[1] = *leaves_radius;
            measures[2] = *height;
            RS_modelBundleSaveMeasures(bundle, tree, measures, sizeof(measures));
        }
        RS_memFree(points);
    }
}

// Works out the cones that stand for the trees when something flies into them, if all trees are drawn as models, and adds the trees to the search for hits.
void RS_vegetationInitTreeCones()
{
    float heights[4] = {40.0f, 53.0f, 101.0f, 176.0f}; // of each kind of tree if they are small ones, else 3 times as much
    float angles[4] = {0.4f, 0.98f, 0.37f, 0.79f};     // between the axis of its cone and the side

    if (!current_vegetation.settings->uses_sprites) {
        float scale = current_vegetation.has_small_trees ? 1.0f : 3.0f;
        float largest_radius = -1.0f;

        for (unsigned int i = 0; i < current_vegetation.tree_count; i++) {
            VegetationTree *tree = &current_vegetation.trees[i];

            tree->cone_height = heights[i] * scale;

            // BUG: the angles look like radians (23, 56, 21 and 45 degrees), but they are turned from degrees into radians here.
            // That makes the cones as thin as needles: the largest one is 528 high, but less than 8 wide to each side, so that things fly
            // through most of a tree without hitting it.
            float angle = angles[i] * 0.017453292f;
            float radius = tree->cone_height * tanf(angle);

            largest_radius = MAX(radius, largest_radius);
            tree->cone_cosine_squared = cosf(angle) * cosf(angle);
            tree->cone_inverse_sine = 1.0f / sinf(angle);
        }
        current_vegetation.largest_cone_radius = largest_radius;
        RS_collideAddTest(RS_rayHitsTrees, RS_sweepHitsTrees);
    }
}

// Allocates the memory for what a view sees of the vegetation and for the tables that make each plant a bit different, and fills the tables.
void RS_vegetationInitTables(LevelDataTable *table, GAME *level)
{
    current_vegetation.visible_cell_limit = RS_viewCountSteps(16.0f, level->far_distance); // enough rows for squares that are 16 long or more
    current_vegetation.view_count = RS_viewGetCount();

    int cell_count = current_vegetation.visible_cell_limit;
    unsigned int first_size = cell_count * sizeof(VegetationSpan) + VISIBLE_TILE_COUNT * sizeof(VegetationVisibleTile);
    unsigned int size = current_vegetation.settings->random_scale_count * sizeof(float);

    size += first_size;
    size += RANDOM_TURN_COUNT * sizeof(Vec2) + 2 * RANDOM_KIND_COUNT + (BLEND_COUNT + 2) * sizeof(unsigned short)
        + BLEND_AXIS_COUNT * sizeof(Vec2);
    size += current_vegetation.view_count * 2 * NEAR_TREE_PLACES_SIZE;
    current_vegetation.visible_cells = (VegetationSpan *)RS_memAlloc(size, 0);
    current_vegetation.visible_tiles = (VegetationVisibleTile *)&current_vegetation.visible_cells[cell_count];
    current_vegetation.random_turns = (float *)&current_vegetation.visible_tiles[VISIBLE_TILE_COUNT];
    current_vegetation.random_scales = &current_vegetation.random_turns[RANDOM_TURN_COUNT * 2];
    current_vegetation.random_trees = (unsigned char *)&current_vegetation.random_scales[current_vegetation.settings->random_scale_count];
    current_vegetation.random_ferns = &current_vegetation.random_trees[RANDOM_KIND_COUNT];
    current_vegetation.blend_table = (unsigned short *)&current_vegetation.random_ferns[RANDOM_KIND_COUNT];
    current_vegetation.blend_axes = (Vec2 *)&current_vegetation.blend_table[BLEND_COUNT + 2];

    unsigned char *view_memory = (unsigned char *)&current_vegetation.blend_axes[BLEND_AXIS_COUNT];

    for (unsigned int i = 0; i < current_vegetation.view_count; i++) {
        current_vegetation.near_trees[i].places = (float *)view_memory;
        current_vegetation.near_trees[i].last_places = (float *)(&view_memory[NEAR_TREE_PLACES_SIZE]);
        view_memory += 2 * NEAR_TREE_PLACES_SIZE;
        current_vegetation.near_tree_counts[i].count = 0;
        current_vegetation.near_tree_counts[i].last_count = 0;
    }
    RS_vegetationSetCellMatrix();
    RS_vegetationFillRandomTables(table);
    RS_vegetationFillBlendTable();
}

// Works out how a place in the world becomes a column and a row of the squares that are planted together. They lie on the ground like the landscape's.
void RS_vegetationSetCellMatrix()
{
    LandscapeData *landscape = current_landscape->data;
    Matrix34 matrix;
    Matrix34 translation;
    Vec3 side;
    Vec3 forward;
    Vec3 up;
    Vec3 corner = landscape->corner;
    float height_step = landscape->height_range * (1.0f / 256.0f);

    fn_8003E8E0(&side, landscape->grids[1].map_to_world, &x_vector);
    fn_8003E8E0(&forward, landscape->grids[1].map_to_world, &z_vector);
    RS_vec3Normalize(&side);
    RS_vec3Normalize(&forward);
    RS_vec3Cross(&up, &forward, &side);
    RS_mtxFromRows(matrix, &side, &up, &forward);
    RS_mtxScaleAxes(matrix, 1.0f / current_vegetation.cell_size, 1.0f / height_step, 1.0f / current_vegetation.cell_size);
    RS_mtxFromTranslation(translation, -corner.u.values[0], -corner.u.values[1], -corner.u.values[2]);
    PSMTXConcat(current_vegetation.world_to_cells, matrix, translation);
}

// Fills the tables that make each plant a bit different: its kind, how far it is turned, and how high it is. The heights are not random: they go from the
// smallest to the largest one in equal steps.
void RS_vegetationFillRandomTables(LevelDataTable *table)
{
    unsigned int i;

    RS_randFillTable(current_vegetation.random_trees, current_vegetation.tree_count, table->vegetation_models->shares, RANDOM_KIND_COUNT, 4660, 9029);
    RS_randFillTable(current_vegetation.random_ferns, current_vegetation.fern_count, &table->vegetation_models->shares[current_vegetation.tree_count],
                     RANDOM_KIND_COUNT, 13398, 17767);

    unsigned int seed = 21845;
    unsigned int second_seed = 4660;

    for (i = 0; i < RANDOM_TURN_COUNT; i++) {
        RS_randMixSeeds(&seed, &second_seed);

        float angle = i ? (seed & 65535) * (1.0f / 65535.0f) * 2.0f * PI : 0.0f;
        float cosine = cosf(angle);
        float sine = sinf(angle);

        current_vegetation.random_turns[i * 2] = cosine;
        current_vegetation.random_turns[i * 2 + 1] = sine;
    }

    float smallest = current_vegetation.settings->min_rnd_y_scale;
    float largest = current_vegetation.settings->max_rnd_y_scale;

    for (i = 0; i < current_vegetation.settings->random_scale_count; i++) {
        RS_randMixSeeds(&seed, &second_seed); // UNUSED: nothing reads the seeds any more
        current_vegetation.random_scales[i] = (float)i / (current_vegetation.settings->random_scale_count - 1) * (largest - smallest) + smallest;
    }
}

// The two numbers of a place on a circle, for RS_vegetationFillBlendTable. The circle is so large that the sine of column_angle becomes BLEND_COUNT.
inline void RS_setCircleX(Vec2 *result, float column_angle, float angle)
{
    float radius = BLEND_COUNT / sinf(column_angle);

    result->values[0] = radius * cosf(angle);
}

inline void RS_setCircleY(Vec2 *result, float column_angle, float angle)
{
    float radius = BLEND_COUNT / sinf(column_angle);

    result->values[1] = radius * sinf(angle);
}

// Fills the table that says how far a plant's picture is blended with the next one, by the sine of the angle between the view and the first one: only
// the picture itself or the next one near them, and smoothly from one to the other in between. Also fills Vegetation::blend_axes.
void RS_vegetationFillBlendTable()
{
    float column_angle = 6.2831855f / VEGETATION_COLUMN_COUNT; // from one picture to the next one
    float step = sinf(column_angle) * (1.0f / BLEND_COUNT);
    float start = column_angle * 0.4f; // where the blending starts
    float start_sine = sinf(start);
    float end = column_angle - start;
    float end_sine = sinf(end);
    float sine = 0.0f;
    unsigned int i;
    float angle;

    for (i = 0; i < BLEND_COUNT; i++) {
        if (sine <= start_sine) {
            current_vegetation.blend_table[i] = 0;
        } else if (sine >= end_sine) {
            current_vegetation.blend_table[i] = 256; // the next picture alone: this is added to the number of the side << 8 (RS_vegetationAddTreeSprite)
        } else {
            angle = (fn_8003D55C(sine) - start) / (end - start); // 0 to 1
            angle = angle <= 0.5f ? 2.0f * angle * angle : 1.0f - 2.0f * (1.0f - angle) * (1.0f - angle);

            unsigned short blend = (unsigned short)(angle * 256.0f);
            int is_blended = (unsigned char)blend != 0; // then the highest bit is set, SPRITE_ITEM_BLENDS_SHIFT

            current_vegetation.blend_table[i] = blend | is_blended << 15;
        }
        sine += step;
    }
    // Two more, for places right behind the last one
    current_vegetation.blend_table[i] = current_vegetation.blend_table[i - 1];
    current_vegetation.blend_table[i + 1] = current_vegetation.blend_table[i - 1];
    // One for each of the four pictures in a quarter: the product of a direction and this gives the sine of the angle between that picture and the direction, as
    // an index into the table
    angle = 0.0f;
    for (i = 0; i < BLEND_AXIS_COUNT; i++) {
        RS_setCircleX(&current_vegetation.blend_axes[i], column_angle, -angle);
        RS_setCircleY(&current_vegetation.blend_axes[i], column_angle, -angle);
        angle += column_angle;
    }
}

// Constructor of the ferns on the ground.
inline VEGPosManagerFerns::VEGPosManagerFerns(u16 cell_count, u16 bucket_count, u16 plants_per_cell, float cell_size, float plant_radius,
    const unsigned char *kinds, const Vec3 *corner)
    : VEGPosManager(cell_count, bucket_count, cell_size, plants_per_cell)
{
    plant_count = plants_per_cell;
    cell_length = cell_size;
    this->plant_radius = plant_radius;
    this->kinds = kinds;
    this->corner = corner;
}

// Makes the managers of the ferns, one for each view, which put the plants down around the camera.
void RS_vegetationInitFernManagers()
{
    if (current_vegetation.fern_count && !current_vegetation.settings->uses_sprites) {
        Landscape *landscape = current_landscape;
        float largest_radius = -9.9999999e36f; // about how far a plant reaches from its place at most
        unsigned int i;

        for (i = 0; i < current_vegetation.fern_count; i++) {
            VegetationFern *fern = &current_vegetation.ferns[i];
            float radius = fern->sphere.radius + MAX(RS_abs(fern->sphere.center.u.values[0]), RS_abs(fern->sphere.center.u.values[2]));

            largest_radius = MAX(largest_radius, radius);
        }

        unsigned short plants_per_cell = current_vegetation.settings->max_ferns_in_a_meta_tile;
        float cells = 2.0f * current_vegetation.settings->fern_to_nothing[0].end / current_vegetation.cell_size + 2.0f;
        unsigned short cell_count = (unsigned short)(cells * cells); // enough for all squares within the distance where the ferns end
        float cell_size = current_vegetation.cell_size;
        unsigned char *kinds = current_vegetation.random_ferns;
        Vec3 *corner = &landscape->data->corner;

        for (i = 0; i < current_vegetation.view_count; i++)
            current_vegetation.fern_managers[i] = new VEGPosManagerFerns(cell_count, 53, plants_per_cell, cell_size, largest_radius, kinds, corner);
    }
}

// The name of one of the models.
inline const char *RS_getModelName(const VegetationModels *models, const unsigned int &number)
{
    return models->names[number];
}

// Adds a model at the end of the list. kind: L3Dplant::is_not_placed; for 1 it is always the same model, whatever name the level data gives.
inline void RS_addFlatPlant(VegetationModels *models, unsigned int number, const char *name, unsigned int kind)
{
    models->names[number] = name;
    models->fern_count++;
    if (kind == 1)
        models->names[number] = "kothlisshrub01_2";
}

// Makes the list of the plants' models for a level with uses_sprites: from the names that the plants in its level data have. All are ferns, up to
// six of them, and equally frequent.
void RS_placedPlantsListModels(LevelDataTable *table)
{
    FlatVegetationModels *list = (FlatVegetationModels *)RS_memAlloc(sizeof(FlatVegetationModels), MEMORY_FLAG_CLEAR);

    placed_plant_models = &list->models;
    placed_plant_models->shares = list->shares;
    for (int i = 0; i < MAX_FLAT_PLANTS; i++)
        placed_plant_models->shares[i] = 1.0f / MAX_FLAT_PLANTS;

    // First those that are put down, then the others, so that their model is the last one: RS_placedPlantsAddRandom takes that.
    for (unsigned int kind = 0; kind <= 1; kind++) {
        for (unsigned int handle = RS_l3dFindByClass(L3D_CLASS_PLANT, 0); handle != 0xffff; handle = RS_l3dFindByClass(L3D_CLASS_PLANT, handle)) {
            L3Dplant *plant = (L3Dplant *)RS_l3dFromHandle(handle);

            if (plant->is_not_placed != kind)
                continue;

            unsigned int i;

            for (i = 0; i < placed_plant_models->fern_count; i++) {
                if (fn_8003D4C8(RS_getModelName(placed_plant_models, i), plant->model_name) == 0)
                    break;
            }
            if (i == placed_plant_models->fern_count)
                RS_addFlatPlant(placed_plant_models, i, plant->model_name, kind);
        }
    }
    table->vegetation_models = placed_plant_models;
}

// Puts down all plants of a level with VegetationSettings::uses_sprites: those of the level data, and more at random places.
void RS_placedPlantsAddAll()
{
    LandscapeData *landscape = current_landscape->data;
    LandscapeCellHeights *heights = landscape->map->heights;
    Vec3 corner = landscape->corner;
    float cell_size = current_vegetation.cell_size;
    float height_step = landscape->height_range * (1.0f / 256.0f);
    int width = landscape->map->width;
    int height = landscape->map->height;

    current_vegetation.first_placed_plants = (unsigned short *)RS_memAlloc((width * height + 1) * sizeof(unsigned short), MEMORY_FLAG_CLEAR);

    // Up to here the numbers in first_placed_plants are 0. The first call counts the plants of the level data there, the second one adds the others and turns
    // the counts into where the plants of each cell start. It returns all of them, so that count has those of the level data twice: too much memory, but no
    // harm
    int count = RS_placedPlantsCountFromLevel(current_vegetation.first_placed_plants, width, height, cell_size, &corner);

    count += RS_placedPlantsCountRandom(current_vegetation.first_placed_plants, width, height, cell_size, &corner, heights);
    current_vegetation.placed_plants = (PlacedPlant *)RS_memAlloc(count * sizeof(PlacedPlant), 0);
    RS_memSet(current_vegetation.placed_plants, NO_PLANT, count * sizeof(PlacedPlant));
    RS_placedPlantsAddFromLevel(current_vegetation.placed_plants, current_vegetation.first_placed_plants, width, height, cell_size, &corner,
                                height_step, heights);
    RS_placedPlantsAddRandom(current_vegetation.placed_plants, current_vegetation.first_placed_plants, width, height,
                             cell_size, &corner, height_step, heights);
}

// Counts the plants of the level data in each cell of the landscape. Returns how many there are.
int RS_placedPlantsCountFromLevel(unsigned short *counts, int width, int height, float cell_size, const Vec3 *corner)
{
    for (int handle = RS_l3dFindByClass(L3D_CLASS_PLANT, 0); handle != 0xffff; handle = RS_l3dFindByClass(L3D_CLASS_PLANT, handle)) {
        L3Dplant *plant = (L3Dplant *)RS_l3dFromHandle(handle);

        if (plant->is_not_placed == 0) {
            Vec3 place;
            Transform transform;

            RS_l3dGetTransform(&transform, plant);
            place.RS_setDifference(transform.position, *corner);

            int column = (int)(place.u.values[0] / cell_size);
            int row = (int)(place.u.values[2] / cell_size);

            counts[column + row * width]++;
        }
    }

    int count = 0;

    for (int i = 0; i < width * height + 1; i++)
        count += counts[i];
    return count;
}

// Puts down the plants of the level data, each at the first free place in the list of its cell of the landscape.
void RS_placedPlantsAddFromLevel(PlacedPlant *plants, const unsigned short *first_plants, int width, int height, float cell_size, const Vec3 *corner,
                                 float height_step, const LandscapeCellHeights *heights)
{
    VegetationModels *models = placed_plant_models;

    for (int handle = RS_l3dFindByClass(L3D_CLASS_PLANT, 0); handle != 0xffff; handle = RS_l3dFindByClass(L3D_CLASS_PLANT, handle)) {
        L3Dplant *plant = (L3Dplant *)RS_l3dFromHandle(handle);

        if (plant->is_not_placed == 0) {
            unsigned int kind;
            Vec3 place;
            Transform transform;

            RS_l3dGetTransform(&transform, plant);
            if (plant->is_on_ground)
                RS_landscapeSampleHeight(transform.position.u.values[0], transform.position.u.values[2], &transform.position.u.values[1], 0);
            place.RS_setDifference(transform.position, *corner);

            int column = (int)(place.u.values[0] / cell_size);
            int row = (int)(place.u.values[2] / cell_size);
            int index = first_plants[column + row * width];
            PlacedPlant *placed = &plants[index];

            while (placed->kind != NO_PLANT)
                placed = &plants[++index];

            kind = 0;

            while (kind < models->fern_count && fn_8003D4C8(plant->model_name, models->names[models->tree_count + kind]))
                kind++;

            // Which one of Vegetation::random_scales it has; the same numbers again from random_scale_count on are for plants with a shadow
            // (RS_vegetationListPlacedPlants)
            int scale = plant->scale & (current_vegetation.settings->random_scale_count - 1);
            bool has_shadow = plant->scale >= current_vegetation.settings->random_scale_count;
            unsigned int x = (unsigned int)((place.u.values[0] / cell_size - column) * 65535.9f);
            unsigned int z = (unsigned int)((place.u.values[2] / cell_size - row) * 65535.9f);
            unsigned int y = 0;
            int cell = column + row * width;
            // The heights of the cell, with some room below. The height of the plant is kept as a part of that.
            float low = heights[cell].low * height_step - 30.0f;
            float high = heights[cell].high * height_step;

            if (!plant->is_on_ground) {
                if (low < high)
                    y = (unsigned int)((place.u.values[1] - low) * 65535.9f / (high - low));
                // 0 would mean that it stands on the ground.
                y = MIN(MAX(y, 1), 0xffff);
            }
            placed->kind = kind | scale << PLACED_PLANT_SCALE_SHIFT | has_shadow << PLACED_PLANT_HAS_SHADOW_SHIFT;
            placed->x = x;
            placed->y = y;
            placed->z = z;
            placed->light_change_count = 0;
        }
    }
}

// Counts the plants that RS_placedPlantsAddRandom will put at random places in each cell of the landscape: it starts with the same random number. Then it makes
// the numbers of the first plants from the counts, which have those of the level data already. Returns how many plants there are, of both.
int RS_placedPlantsCountRandom(unsigned short *counts, int width, int height, float cell_size, const Vec3 *corner,
                               const LandscapeCellHeights *heights)
{
    float step = 32.0f; // from one place to the next one, before each is moved a bit
    float lowest = current_vegetation.settings->random_plants_min_height;
    float min_x = current_vegetation.settings->random_plants_min_x;
    float min_z = current_vegetation.settings->random_plants_min_z;
    float max_x = current_vegetation.settings->random_plants_max_x;
    float max_z = current_vegetation.settings->random_plants_max_z;

    RS_randResetSeed();
    for (float z = min_z; z < max_z; z += step) {
        for (float x = min_x; x < max_x; x += step) {
            Vec3 place;

            place.u.values[0] = x + RS_randRange(step * -0.3f, step * 0.3f);
            place.u.values[2] = z + RS_randRange(step * -0.3f, step * 0.3f);
            if (!RS_landscapeSampleHeight(place.u.values[0], place.u.values[2], &place.u.values[1], 0))
                continue;
            if (place.u.values[1] < lowest)
                continue;
            if (min_x < max_x && (place.u.values[0] < min_x || place.u.values[2] < min_z || place.u.values[0] > max_x || place.u.values[2] > max_z))
                continue;
            if (!RS_vegetationCanPlaceTree(&place))
                continue;
            place.RS_subtract(*corner);

            int column = (int)(place.u.values[0] / cell_size);
            int row = (int)(place.u.values[2] / cell_size);

            if (place.u.values[0] < 0.0f || column >= width || place.u.values[2] < 0.0f || row >= height)
                continue;
            RS_randFloatMax(360.0f); // the same numbers as in RS_placedPlantsAddRandom
            RS_randIntRange(89, 255);

            int cell = column + row * width;

            if ((float)heights[cell].low < (float)heights[cell].high)
                counts[cell]++;
        }
    }

    int first = 0;

    for (int i = 0; i < width * height + 1; i++) {
        int count = counts[i];

        counts[i] = first;
        first += count;
    }
    return first;
}

// Puts down plants at random places of the landscape, a row every 32 units, as far as the ground allows it. RS_placedPlantsCountRandom has counted them before with
// the same random numbers.
void RS_placedPlantsAddRandom(PlacedPlant *plants, const unsigned short *first_plants, int width, int height, float cell_size, const Vec3 *corner,
                              float height_step, const LandscapeCellHeights *heights)
{
    float step = 32.0f; // from one place to the next one, before each is moved a bit
    float lowest = current_vegetation.settings->random_plants_min_height;
    float min_x = current_vegetation.settings->random_plants_min_x;
    float min_z = current_vegetation.settings->random_plants_min_z;
    float max_x = current_vegetation.settings->random_plants_max_x;
    float max_z = current_vegetation.settings->random_plants_max_z;
    VegetationModels *models = placed_plant_models;

    RS_randResetSeed();
    for (float z = min_z; z < max_z; z += step) {
        for (float x = min_x; x < max_x; x += step) {
            Vec3 place;
            Vec3 normal;

            place.u.values[0] = x + RS_randRange(step * -0.3f, step * 0.3f);
            place.u.values[2] = z + RS_randRange(step * -0.3f, step * 0.3f);
            if (!RS_landscapeSampleHeight(place.u.values[0], place.u.values[2], &place.u.values[1], &normal))
                continue;
            if (place.u.values[1] < lowest)
                continue;
            if (min_x < max_x && (place.u.values[0] < min_x || place.u.values[2] < min_z || place.u.values[0] > max_x || place.u.values[2] > max_z))
                continue;
            if (!RS_vegetationCanPlaceTree(&place))
                continue;
            place.RS_subtract(*corner);

            int column = (int)(place.u.values[0] / cell_size);
            int row = (int)(place.u.values[2] / cell_size);

            if (place.u.values[0] < 0.0f || column >= width || place.u.values[2] < 0.0f || row >= height)
                continue;

            int index = first_plants[column + row * width];
            PlacedPlant *placed = &plants[index];

            while (placed->kind != NO_PLANT)
                placed = &plants[++index];

            int kind = models->fern_count - 1;
            Transform transform;

            // Its y axis points straight out of the ground there; it is turned at random and has a random size. A number that does not fit into a signed char
            // becomes 127 or -128
            RS_transformReset(&transform);
            RS_transformAimAxis(&transform, &normal, 1);
            RS_mtxRotateLocalAxisDeg(&transform, 1, RS_randFloatMax(360.0f));

            float size = RS_randIntRange(89, 255);

            placed->rotation[0] = (signed char)(size * transform.rotation[0].u.values[0]);
            placed->rotation[1] = (signed char)(size * transform.rotation[0].u.values[1]);
            placed->rotation[2] = (signed char)(size * transform.rotation[0].u.values[2]);
            placed->rotation[3] = (signed char)(size * transform.rotation[1].u.values[0]);
            placed->rotation[4] = (signed char)(size * transform.rotation[1].u.values[1]);
            placed->rotation[5] = (signed char)(size * transform.rotation[1].u.values[2]);
            placed->rotation[6] = (signed char)(size * transform.rotation[2].u.values[0]);
            placed->rotation[7] = (signed char)(size * transform.rotation[2].u.values[1]);
            placed->rotation[8] = (signed char)(size * transform.rotation[2].u.values[2]);

            unsigned int place_x = (unsigned int)((place.u.values[0] / cell_size - column) * 65535.9f);
            unsigned int place_z = (unsigned int)((place.u.values[2] / cell_size - row) * 65535.9f);
            // The heights of the cell, with some room below.
            // BUG: RS_placedPlantsCountRandom compares without the room, so it doesn't count the plants of flat cells that are put down here. They get places
            // that belong to the next cells.
            int cell = column + row * width;
            float low = heights[cell].low * height_step - 30.0f;
            float high = heights[cell].high * height_step;

            if (low < high) {
                placed->kind = kind;
                placed->x = place_x;
                placed->y = 0;
                placed->z = place_z;
            }
        }
    }
}

// Makes the vegetation of a level.
void RS_vegetationDataInit(LevelDataTable *table, GAME *level)
{
    RS_vegetationLoadStreamInfo();
    RS_vegetationLoadModels(table);
    RS_vegetationInitTables(table, level);
    RS_vegetationInitFernManagers();
    RS_vegetationMakeBundles();
    RS_vegetationFindTreeShaders();
    RS_vegetationMeasureTrees();
    RS_vegetationInitTreeCones();
    RS_vegetationMakePictures(table, level);
    RS_vegetationInitSprites();
    RS_vegetationInitDrawLists();
    RS_vegetationSetFades();
    for (unsigned int i = 0; i < current_vegetation.view_count; i++) {
        current_vegetation.disable_counts[i] = 1; // hidden once, which the call takes back: the view shows it from the start
        RS_vegetationSetViewportVisible(i, 1);
    }
}

// Lets the vegetation's lookup of the landscape forget the cell that it remembers.
void RS_vegetationInitLookup()
{
    RS_landscapeLookupInit(&vegetation_lookup);
}

// Makes the vegetation of a level with VegetationSettings::uses_sprites.
void RS_placedPlantsInit(LevelDataTable *table, GAME *level)
{
    VegetationSettings *settings = level->vegetation;

    placed_plant_models = 0;
    if (settings && settings->uses_sprites) {
        Matrix34 rotation;

        current_vegetation.settings = settings;
        RS_mtxFromRotX(rotation, level->light_angles[0].x);
        RS_mtxRotY(rotation, level->light_angles[0].y);
        fn_8003E8E0(&current_vegetation.light_directions[0], rotation, &z_vector);
        fn_8003E8E0(&current_vegetation.light_directions[1], rotation, &z_vector);
        current_vegetation.light_change_count = 2;
        current_vegetation.light_turn = 0.0f;
        RS_slopeLimitFromAngles(&current_vegetation.slope_limit[0], &current_vegetation.slope_limit[1], &current_vegetation.slope_limit[2],
                                current_vegetation.settings->lying_plants_max_angle, current_vegetation.settings->lying_plants_max_angle);
        current_vegetation.cell_size = (unsigned short)current_landscape->data->grids[1].cell_size;
        RS_placedPlantsListModels(table);
        RS_placedPlantsAddAll();
    }
}

// Reads the file about the vegetation of the level, if it has one.
void RS_vegetationLoadStreamInfo()
{
    VegetationStreamInfo *info = (VegetationStreamInfo *)RS_packagesFindFile("veg/streamInfo", 0);

    if (info) {
        if (info->first_trees.offset)
            info->first_trees.offset += (int)info;
        current_vegetation.cell_size = info->cell_size;
    }
}

// The rim of light around the trees in their pictures (VegetationSettings::dynamic_rim), one of the functions for SidePictureMaker::callback.
void RS_vegetationSetPictureRim(int column, const Vec3 *view_direction, const Vec3 *light_directions, float angle)
{
    RS_renderingComputeDynamicRimLighting(light_directions, view_direction);
}

// How wide the trunk of a tree is there, from the points of its model: how far the highest one that is not above a height is from the middle.
float RS_treeGetTrunkRadius(const Vec3 *points, float count, float highest)
{
    Vec3 best;

    best.RS_set(1.0f, -1e37f, 1.0f);
    for (unsigned int i = 0; i < count; i++) {
        if (points[i].u.values[1] <= highest && points[i].u.values[1] > best.u.values[1])
            best = points[i];
    }
    return RS_sqrt(best.u.values[0] * best.u.values[0] + best.u.values[2] * best.u.values[2]);
}

// The height of the highest one of some points, or 0.
float RS_treeGetHeight(const Vec3 *points, float count)
{
    float highest = 0.0f;

    for (unsigned int i = 0; i < count; i++) {
        if (points[i].u.values[1] > highest)
            highest = points[i].u.values[1];
    }
    return highest;
}

// Whether a tree may stand at a place: at least 5% of the ground there has to be made of materials that allow it. The functions that spread
// the trees at random (RS_placedPlantsCountRandom counts them, RS_placedPlantsAddRandom puts them down) skip all other places.
bool RS_vegetationCanPlaceTree(const Vec3 *place)
{
    return RS_landscapeLookupGetShare(&vegetation_lookup, place->u.values[0], place->u.values[2], ANY_LANDSCAPE_PLANTS,
                                      LANDSCAPE_MATERIAL_TREES) >= 0.05f;
}
