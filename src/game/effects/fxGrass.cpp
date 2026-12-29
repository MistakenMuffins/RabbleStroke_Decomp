#include "audio/atmosphere.h"
#include "console.h"
#include "effects/effect.h"
#include "effects/ground_cover.h"
#include "globals.h"
#include "graphics/rendering.h"
#include "graphics/view.h"
#include "graphics_library.h"
#include "landscape/ground_shading.h"
#include "levels/level.h"
#include "objects/object_table.h"
#include "shading/chip_lights.h"
#include "shading/light_set.h"
#include "shading/tev.h"
#include "shading/texture_priority.h"
#include "tiles/tile_map.h"

// Pixels of 4 bits, as many as are read at once: past the cache only whole words are read.
union PixelWord {
    unsigned int word;
    unsigned char bytes[4];
};

enum { MAX_GROUND_COVER_LIGHTS = 8 };
enum { MAX_GROUND_COVER_PLANES = 10 }; // so many matrices fit into the graphics chip
enum { TEV_COMPARE = 3 }; // as bias and as scale of setTevAlpha: c if a is above b, else 0

// Clears the ground cover before the game starts.
GroundCover level_ground_cover;

// How much a pixel of a texture with 4 bits for each has of 1.
inline float RS_getPixel4(const PixelWord *data, unsigned int width, int x, int y)
{
    int offset = ((x & 7) + (y & 7) * 8 >> 1) + ((x >> 3) + (width >> 3) * (y >> 3)) * 32;
    PixelWord pixels;

    data += offset >> 2;
    pixels.word = data->word;

    unsigned char pixel = pixels.bytes[offset & 3];

    if (x & 1)
        return (pixel & 15) * (1.0f / 15.0f);
    return (pixel >> 4) * (1.0f / 15.0f);
}

// The same for a texture with two such numbers for each pixel.
inline float RS_getPixel44(const PixelWord *data, unsigned int width, int x, int y, int is_upper)
{
    int offset = (x & 7) + (y & 3) * 8 + ((x >> 3) + (width >> 3) * (y >> 2)) * 32;
    PixelWord pixels;

    data += offset >> 2;
    pixels.word = data->word;

    unsigned char pixel = pixels.bytes[offset & 3];

    if (is_upper)
        return (pixel >> 4) * (1.0f / 15.0f);
    return (pixel & 15) * (1.0f / 15.0f);
}

// Where a place is along one side of a texture, from 0 to 1.
inline float RS_getAcross(const float *to_texture,
                          const Vec3 &place) { return to_texture[0] * place.u.values[0] + to_texture[1] * place.u.values[1] + to_texture[2] * place.u.values[2] + to_texture[3]; }

inline float RS_getDown(const float (*to_texture)[4],
                        const Vec3 &place) { return to_texture[1][0] * place.u.values[0] + to_texture[1][1] * place.u.values[1] + to_texture[1][2] * place.u.values[2] + to_texture[1][3]; }

// How high the pebbles lie on the ground at a place: what the texture of their heights has there, less where the material with the pebbles
// goes over into another one.
float RS_pebblesGetHeight(const Vec3 *place)
{
    if (!current_landscape || !level_ground_cover.settings[GROUND_COVER_PEBBLES])
        return 0.0f;

    float height = 0.0f;
    float pixel;

    if (level_ground_cover.settings[GROUND_COVER_PEBBLES]->height != 0.0f && level_ground_cover.settings[GROUND_COVER_PEBBLES]->planes) {
        float weight = 0.0f;
        Matrix34 world_to_vertices;
        Vec3 vertex;
        Vec3 map_place;

        RS_mtxInverse(world_to_vertices, *RS_landscapeGetVerticesToWorld());
        PSMTXMultVec(&vertex, world_to_vertices, place);
        PSMTXMultVec(&map_place, current_landscape->data->grids[current_landscape->data->finest_grid].world_to_map, place);

        int column = (int)map_place.u.values[0];
        int row = (int)map_place.u.values[2];
        float cell_x = RS_floatFraction(map_place.u.values[0]);
        float cell_z = RS_floatFraction(map_place.u.values[2]);
        LandscapeMap *map = current_landscape->data->map;
        int map_width = map->width;
        LandscapeCell *cells = map->cells;
        LandscapeCell cell;

        if (current_landscape->data->finest_grid == 1) {
            cell = cells[column + row * map_width];
        } else {
            cell = cells[(column >> 4) + (row >> 4) * map_width];

            int block = cell.block;

            if (block != NO_LANDSCAPE_BLOCK)
                cell = map->block_cells[((row & 15) << 4) + ((block << 8) + (column & 15))];
        }

        unsigned int tile = current_landscape->data->tiles[cell.tile].value;
        unsigned int count = LANDSCAPE_TILE_COUNT(tile);
        int materials[3];
        unsigned int index;

        materials[0] = LANDSCAPE_TILE_MATERIAL(tile);
        materials[1] = LANDSCAPE_TILE_MATERIAL(tile >> LANDSCAPE_TILE_BITS);
        materials[2] = LANDSCAPE_TILE_MATERIAL(tile >> 2 * LANDSCAPE_TILE_BITS);
        for (index = 0; index < count; index++) {
            if (current_landscape->data->materials[materials[index]].flags & LANDSCAPE_MATERIAL_PEBBLES)
                break;
        }
        if (index == count) {
            pixel = 0.0f;
            goto done;
        }

        int part = ground_cover_mask_weights[count - 1][1 << index];

        if (part == LANDSCAPE_WEIGHT_NONE) {
            pixel = 0.0f;
            goto done;
        }

        const LandscapeMaterial *material = &current_landscape->data->materials[materials[index]];
        LandscapeTexture *texture = &current_landscape->data->textures[material->height_texture];
        const float (*to_texture)[4] = material->texture_matrix;
        float texture_width = texture->width;
        int x = (unsigned int)(texture_width * RS_getAcross(*to_texture, vertex) + 0.5f);
        float texture_height = texture->height;
        int y = (unsigned int)(texture_height * RS_getDown(to_texture, vertex) + 0.5f);

        x %= texture->width;
        y %= texture->height;
        pixel = RS_getPixel4((const PixelWord *)OSPhysicalToUncached(GXGetTexObjData(&texture->object)), texture->width, x, y);

        height = pixel * level_ground_cover.settings[GROUND_COVER_PEBBLES]->height;

        if (part != LANDSCAPE_WEIGHT_ALL) {
            const PixelWord *mask = (const PixelWord *)OSPhysicalToUncached(current_landscape->data->masks[cell.mask].address * 32);
            const TextureObject *mask_texture = &current_landscape->data->mask_textures[count - 2];
            unsigned int width = fn_7F639E64(mask_texture);

            x = (int)(cell_x * (width - 1));
            y = (int)(cell_z * (fn_7F639E74(mask_texture) - 1));
            switch (part) {
            case LANDSCAPE_WEIGHT_FIRST:
                if (count == 2) {
                    pixel = RS_getPixel4(mask, width, x, y);
                    weight = pixel;
                } else {
                    weight = RS_getPixel44(mask, width, x, y, 0);
                }
                break;
            case LANDSCAPE_WEIGHT_NOT_FIRST:
                pixel = RS_getPixel4(mask, width, x, y);
                weight = 1.0f - pixel;
                break;
            case LANDSCAPE_WEIGHT_SECOND:
                weight = RS_getPixel44(mask, width, x, y, 1);
                break;
            case LANDSCAPE_WEIGHT_THIRD:
                weight = 1.0f - (RS_getPixel44(mask, width, x, y, 1) + RS_getPixel44(mask, width, x, y, 0));
                break;
            }
            height *= weight;
        }
    }
    pixel = height;
done:
    return pixel;
}

// How often a cell of the landscape is drawn once more, for the small stones on it: returns whether there are any.
int RS_pebblesGetPlaneCount(int column, int row, unsigned int *count)
{
    const GrassSettings *settings = level_ground_cover.settings[GROUND_COVER_PEBBLES];

    if (settings && settings->height != 0.0f && settings->planes) {
        LandscapeMap *map = current_landscape->data->map;
        int width = map->width;
        LandscapeCell *cells = map->cells;
        LandscapeCell cell;

        if (current_landscape->data->finest_grid == 1) {
            cell = cells[column + row * width];
        } else {
            cell = cells[(column >> 4) + (row >> 4) * width];

            int block = cell.block;

            if (block == NO_LANDSCAPE_BLOCK)
                return 0;
            cell = map->block_cells[((row & 15) << 4) + ((block << 8) + (column & 15))];
        }

        unsigned int tile = current_landscape->data->tiles[cell.tile].value;
        unsigned int material_count = LANDSCAPE_TILE_COUNT(tile);
        int materials[3];

        materials[0] = LANDSCAPE_TILE_MATERIAL(tile);
        materials[1] = LANDSCAPE_TILE_MATERIAL(tile >> LANDSCAPE_TILE_BITS);
        materials[2] = LANDSCAPE_TILE_MATERIAL(tile >> 2 * LANDSCAPE_TILE_BITS);

        for (unsigned int i = 0; i < material_count; i++) {
            if (current_landscape->data->materials[materials[i]].flags & LANDSCAPE_MATERIAL_PEBBLES) {
                *count = level_ground_cover.settings[GROUND_COVER_PEBBLES]->planes;
                return 1;
            }
        }
    }
    return 0;
}

// Works out what is needed to draw the grass or the pebbles on a cell of the landscape: which of its materials have them, and where its mask says how much
// there is of those.
void RS_groundCoverPrepareCell(GroundCoverCell *cover, int kind)
{
    cover->texture_matrix = 0;
    cover->texture = 0;
    cover->mask_texture = (TextureObject *)-1;
    cover->mask_command = 0;

    unsigned int max_materials = kind == GROUND_COVER_GRASS ? 0xffffffff : 1;

    LandscapeMap *map = current_landscape->data->map;
    int width = map->width;
    LandscapeCell *cells = map->cells;
    LandscapeCell cell;

    if (current_landscape->data->finest_grid == 1) {
        cell = cells[cover->column + cover->row * width];
    } else {
        cell = cells[(cover->column >> 4) + (cover->row >> 4) * width];

        int block = cell.block;

        if (block != NO_LANDSCAPE_BLOCK)
            cell = map->block_cells[((cover->row & 15) << 4) + ((block << 8) + (cover->column & 15))];
    }

    unsigned int tile = current_landscape->data->tiles[cell.tile].value;
    unsigned int material_count = LANDSCAPE_TILE_COUNT(tile);
    int materials[3];

    materials[0] = LANDSCAPE_TILE_MATERIAL(tile);
    materials[1] = LANDSCAPE_TILE_MATERIAL(tile >> LANDSCAPE_TILE_BITS);
    materials[2] = LANDSCAPE_TILE_MATERIAL(tile >> 2 * LANDSCAPE_TILE_BITS);
    int found_bits = 0;
    unsigned int found = 0;

    if (kind == GROUND_COVER_GRASS) {
        for (unsigned int i = 0; i < material_count; i++) {
            if (current_landscape->data->materials[materials[i]].flags & LANDSCAPE_MATERIAL_GRASS) {
                found_bits |= 1 << i;
                found++;
                if (found >= max_materials)
                    break;
            }
        }
    } else {
        for (unsigned int i = 0; i < material_count; i++) {
            if (current_landscape->data->materials[materials[i]].flags & LANDSCAPE_MATERIAL_PEBBLES) {
                found_bits |= 1 << i;
                found++;
                if (found >= max_materials) {
                    cover->texture_matrix = current_landscape->data->materials[materials[i]].texture_matrix;
                    cover->texture = &current_landscape->data->textures[current_landscape->data->materials[materials[i]].texture].object;
                    cover->material = materials[i];
                    break;
                }
            }
        }
    }

    cover->weight = ground_cover_mask_weights[material_count - 1][found_bits];
    if (cover->weight != LANDSCAPE_WEIGHT_ALL && cover->weight != LANDSCAPE_WEIGHT_NONE) {
        cover->mask_command = 0x95000000 | current_landscape->data->masks[cell.mask].address;
        cover->mask_texture = &current_landscape->data->mask_textures[material_count - 2];
    } else {
        cover->mask_command = 0;
        cover->mask_texture = 0;
    }
}

// A part of a color.
inline unsigned int RS_limitPart(unsigned int part)
{
    if (part < 255)
        return part;
    return 255;
}

// Draws the grass or the pebbles on a cell of the landscape, plane after plane from the ground up. The higher a plane is, the less of the noise or of the
// stones is still in it: that is its alpha.
void RS_groundCoverDrawCell(const GroundCoverCell *cell, unsigned int planes, const Vec3 *step, int kind, int pass, const Color *ambient_color)
{
    RS_groundCoverSetupCell(&level_ground_cover, kind, pass, cell->weight, cell->mask_texture, cell->mask_command, cell->texture_matrix,
                            cell->texture, cell->material);
    if (pass != GROUND_COVER_Z_PASS)
        RS_landscapeSetCellLights(cell->draw, current_landscape->data->finest_grid, cell->column, cell->row);

    Vec3 place = *step; // moves up with the planes, but nobody reads it: the matrices have it already
    Color height;

    for (unsigned int i = 0; i < planes; i++) {
        if (pass != GROUND_COVER_COLOR_AFTER_Z_PASS) {
            if (kind == GROUND_COVER_GRASS)
                height.a = i * 255 / planes;
            else
                height.a = (i + 1) * 255 / (planes + 1);
            GXSetTevColor(1, height); // only its alpha is set: the stages use nothing else
        }
        GXSetCurrentMtx(i * 3);

        if (kind == GROUND_COVER_GRASS) {
            RS_landscapeDrawCellGrass(cell->draw, current_landscape->data->finest_grid, i);
        } else {
            if (pass == GROUND_COVER_COLOR_AFTER_Z_PASS && kind == GROUND_COVER_PEBBLES) {
                const GrassSettings *settings = level_ground_cover.settings[GROUND_COVER_PEBBLES];
                unsigned int red = ambient_color->r + (i + 1) * settings->ambient_push.r;
                unsigned int green = ambient_color->g + (i + 1) * settings->ambient_push.g;
                unsigned int blue = ambient_color->b + (i + 1) * settings->ambient_push.b;
                Color color;

                color.r = RS_limitPart(red);
                color.g = RS_limitPart(green);
                color.b = RS_limitPart(blue);
                color.a = ambient_color->a;
                GXSetChanAmbColor(5, color);
            }
            switch (pass) {
            case GROUND_COVER_COLOR_PASS:
                RS_landscapeDrawCellPebbles(cell->draw, current_landscape->data->finest_grid);
                break;
            case GROUND_COVER_Z_PASS:
                RS_landscapeDrawCellPebblesDepth(cell->draw, current_landscape->data->finest_grid);
                break;
            case GROUND_COVER_COLOR_AFTER_Z_PASS:
                RS_landscapeDrawCellPebblesColor(cell->draw, current_landscape->data->finest_grid);
                break;
            }
        }
        place.RS_add(*step);
    }
}

// Draws all the grass, or all the pebbles, around the camera. The cells are sorted by how far away they are, the farthest one first. With z_pre_pass everything is
// drawn twice: first only its depth, then the colors of what is in front.
void RS_groundCoverDraw(int is_grass)
{
    int kind = is_grass ? GROUND_COVER_GRASS : GROUND_COVER_PEBBLES;
    GroundCover *cover = &level_ground_cover;

    if (!cover->settings[kind] || cover->settings[kind]->height == 0.0f || !cover->settings[kind]->planes)
        return;

    RS_shadingResetMaterial(shading_state);
    RS_groundCoverUpdateLightColor(cover, kind);
    if (!cover->light_color.a)
        return;

    Vec3 step;

    RS_groundCoverSetupFadeLight(cover, kind);
    RS_groundCoverSetVertexFormats(cover, kind);
    RS_groundCoverLoadMatrices(cover, kind, &step, 0);
    if (kind == GROUND_COVER_GRASS)
        fn_7F63A210(&cover->noise_texture, 0);
    RS_groundCoverForgetSetup(cover);

    cover->height_texture = 0;
    cover->texture = 0;

    unsigned int count = 0;
    int view = current_view_number;
    unsigned int planes = cover->settings[kind]->planes;
    unsigned int i;
    int left;
    int top;
    int right;
    int bottom;

    RS_landscapeGetCellsInCircle(&left, &top, &right, &bottom, (unsigned char)view, current_landscape->data->finest_grid,
                                 &current_view->camera->position, cover->settings[kind]->draw_distance);

    const Vec3 *eye = RS_landscapeGetGridEye((unsigned char)view, current_landscape->data->finest_grid);
    float eye_x = eye->u.values[0] - 0.5f;
    float eye_z = eye->u.values[2] - 0.5f;

    for (int row = top; row <= bottom; row++) {
        for (int column = left; column <= right; column++) {
            LandscapeCellDraw *draw = RS_landscapeGetVisibleCell((unsigned char)view, current_landscape->data->finest_grid, (short)column,
                                                                 (short)row);

            if (!draw)
                continue;

            float x = column - eye_x;
            float z = row - eye_z;
            float distance = x * x + z * z;

            level_ground_cover.cells[count].column = column;
            level_ground_cover.cells[count].row = row;
            level_ground_cover.cells[count].distance = distance;
            level_ground_cover.cells[count].draw = draw;
            RS_groundCoverPrepareCell(&level_ground_cover.cells[count], kind);
            if (!level_ground_cover.cells[count].weight)
                continue;

            for (i = 0; i < count; i++) {
                if (level_ground_cover.cells[level_ground_cover.order[i]].distance <= distance) {
                    for (unsigned int next = count; next > i; next--)
                        level_ground_cover.order[next] = level_ground_cover.order[next - 1];
                    break;
                }
            }
            level_ground_cover.order[i] = count;
            count++;
            if (count == MAX_GROUND_COVER_CELLS)
                goto full; // no room for more.
        }
    }full:

    if (!level_ground_cover.settings[kind]->z_pre_pass) {
        RS_groundCoverSetVertexParts(&level_ground_cover, kind, GROUND_COVER_COLOR_PASS);
        RS_groundCoverSetupLight(&level_ground_cover, kind, GROUND_COVER_COLOR_PASS);
        RS_groundCoverSetupPass(&level_ground_cover, kind, GROUND_COVER_COLOR_PASS);
        for (i = 0; i < count; i++)
            RS_groundCoverDrawCell(&level_ground_cover.cells[level_ground_cover.order[i]], planes, &step, kind, GROUND_COVER_COLOR_PASS,
                                   &level_ground_cover.ambient_color);
    } else {
        RS_groundCoverSetVertexParts(&level_ground_cover, kind, GROUND_COVER_Z_PASS);
        RS_groundCoverSetupLight(&level_ground_cover, kind, GROUND_COVER_Z_PASS);
        RS_groundCoverSetupPass(&level_ground_cover, kind, GROUND_COVER_Z_PASS);
        for (i = 0; i < count; i++)
            RS_groundCoverDrawCell(&level_ground_cover.cells[level_ground_cover.order[i]], planes, &step, kind, GROUND_COVER_Z_PASS,
                                   &level_ground_cover.ambient_color);

        RS_groundCoverForgetSetup(&level_ground_cover);
        RS_groundCoverSetVertexParts(&level_ground_cover, kind, GROUND_COVER_COLOR_AFTER_Z_PASS);
        RS_groundCoverSetupLight(&level_ground_cover, kind, GROUND_COVER_COLOR_AFTER_Z_PASS);
        RS_groundCoverSetupPass(&level_ground_cover, kind, GROUND_COVER_COLOR_AFTER_Z_PASS);
        for (i = 0; i < count; i++)
            RS_groundCoverDrawCell(&level_ground_cover.cells[level_ground_cover.order[i]], planes, &step, kind, GROUND_COVER_COLOR_AFTER_Z_PASS,
                                   &level_ground_cover.ambient_color);
    }
    RS_materialRestoreState(0);
}

// Gets the grass or the pebbles of a level ready: their settings, the texture with the blades of the grass, and the lists that both need.
void RS_groundCoverInitKind(GroundCover *cover, int kind)
{
    if (kind == GROUND_COVER_GRASS) {
        if (current_level)
            cover->settings[GROUND_COVER_GRASS] = &current_level->grass;
        else
            cover->settings[GROUND_COVER_GRASS] = 0;

        if (cover->settings[GROUND_COVER_GRASS]) {
            if (cover->settings[GROUND_COVER_GRASS]->height != 0.0f || cover->settings[GROUND_COVER_GRASS]->planes) {
                unsigned int size = GXGetTexBufferSize(NOISE_SIZE, NOISE_SIZE, 3, 1, 1);

                cover->noise = (unsigned char *)RS_memAlloc(size, 6);
                DCZeroRange(cover->noise, size);
                DCFlushRange(cover->noise, size);
                cover->tints = (Color *)RS_memAlloc(TINT_COUNT * sizeof(Color), 6);
                RS_grassMakeTexture(cover, cover->settings[GROUND_COVER_GRASS]->density_threshold);
                fn_7F63999C(&cover->noise_texture, cover->noise, NOISE_SIZE, NOISE_SIZE, 3, 1, 1, 0);
                fn_7F639C30(&cover->noise_texture, 1, 1, 0.0f, 0.0f, 0.0f, 0, 0, 0);
            } else {
                cover->noise = 0;
                cover->tints = 0;
            }
            cover->z_bend = cover->x_bend = 0.0f;
        }
    } else {
        if (current_level)
            level_ground_cover.settings[GROUND_COVER_PEBBLES] = &current_level->pebbles;
        else
            level_ground_cover.settings[GROUND_COVER_PEBBLES] = 0;
    }

    if (level_ground_cover.settings[kind] && level_ground_cover.settings[kind]->height != 0.0f && level_ground_cover.settings[kind]->planes) {
        for (unsigned int i = 0; i < 2; i++) {
            if (!cover->mask_corners[i]) {
                Vec2 *corners = (Vec2 *)RS_memAlloc(MASK_CORNER_COUNT * MASK_CORNER_COUNT * sizeof(Vec2), 6);
                float scale = (ground_cover_mask_sizes[i] - 1.0f) / (ground_cover_mask_sizes[i] * 8.0f); // from the middle of the first pixel to that of the last one
                float start = 0.5f / ground_cover_mask_sizes[i];
                cover->mask_corners[i] = corners;
                Vec2 *corner = corners;

                for (float y = 0.0f; y < 9.0f; y += 1.0f) {
                    for (float x = 0.0f; x < 9.0f; x += 1.0f) {
                        corner->values[1] = y * scale + start;
                        corner->values[0] = x * scale + start;
                        corner++;
                    }
                }
                DCFlushRange(cover->mask_corners[i], MASK_CORNER_COUNT * MASK_CORNER_COUNT * sizeof(Vec2));
            }
        }
        if (!cover->cells) {
            cover->cells = (GroundCoverCell *)RS_memAlloc(MAX_GROUND_COVER_CELLS * sizeof(GroundCoverCell), 0);
            cover->order = (unsigned short *)RS_memAlloc(MAX_GROUND_COVER_CELLS * sizeof(unsigned short), 0);
        }
    }
}

// Makes the texture with the blades of the grass: at random places, more of them with a low density_threshold. Each one covers 4 * 4 pixels without the
// corners. A pixel has the number of its tint, and how bright it is.
void RS_grassMakeTexture(GroundCover *cover, int density_threshold)
{
    int seed = RS_randGetSeed();

    RS_randResetSeed(); // so that it is always the same grass

    const GrassSettings *settings = cover->settings[GROUND_COVER_GRASS];
    unsigned int dark = settings->dark_blades;
    unsigned int light = settings->light_blades;
    const Color &base_tint = settings->base_tint;
    const Color &rnd_tint = settings->rnd_tint;

    for (unsigned int i = 0; i < TINT_COUNT; i++) {
        unsigned int red = base_tint.r + (RS_randInt() & 255) * rnd_tint.r / 255;
        unsigned int green = base_tint.g + (RS_randInt() & 255) * rnd_tint.g / 255;
        unsigned int blue = base_tint.b + (RS_randInt() & 255) * rnd_tint.b / 255;

        cover->tints[i].r = red > 255 ? 255 : red;
        cover->tints[i].g = green > 255 ? 255 : green;
        cover->tints[i].b = blue > 255 ? 255 : blue;
        cover->tints[i].a = 255;
    }

    DCZeroRange(cover->noise, NOISE_SIZE * NOISE_SIZE * 2);

    for (unsigned int x = 0; x < NOISE_SIZE; x += 4) {
        for (unsigned int y = 0; y < NOISE_SIZE; y += 4) {
            if ((RS_randInt() & 255u) > density_threshold) {
                unsigned int tint = RS_randInt() & 255;
                int height = RS_randInt() & 255;
                unsigned int offset_x = RS_randInt() & 3;
                unsigned int offset_y = RS_randInt() & 3;

                for (unsigned int column = 0; column < 4; column++) {
                    unsigned int pixel_x = x + column + offset_x;

                    for (unsigned int row = 0; row < 4; row++) {
                        unsigned int pixel_y = y + row + offset_y;
                        unsigned char *pixel = &cover->noise[((pixel_x >> 2 & 31) + (pixel_y >> 2 & 31) * 32) * 32
                                                             + ((pixel_x & 3) + (pixel_y & 3) * 4) * 2];

                        if (!(column == 0 && (row == 0 || row == 3)) && !(column == 3 && (row == 0 || row == 3)))
                            pixel[0] = tint;

                        unsigned int part = height * grass_blade_heights[row][column] >> 7;

                        if (part > 255)
                            part = 255;

                        unsigned int brightness = dark + (light - dark) * part / 255;

                        pixel[1] = brightness > 255 ? 255 : brightness;
                    }
                }
            }
        }
    }

    DCFlushRange(cover->noise, NOISE_SIZE * NOISE_SIZE * 2);
    DCFlushRange(cover->tints, TINT_COUNT * sizeof(Color));
    RS_randSetSeed(seed);
}

// How well one sees it from the height of the camera.
inline unsigned char RS_getHeightAlpha(const GroundCover *cover, int kind)
{
    const Vec3 &eye = current_view->camera->position;
    float height;

    if (!RS_landscapeSampleHeight(eye.u.values[0], eye.u.values[2], &height, 0))
        height = current_landscape->data->corner.u.values[1];
    height = eye.u.values[1] - height;

    float start = cover->settings[kind]->height_culling - cover->settings[kind]->height_culling_fade;

    if (height < start)
        return 255;
    if (cover->settings[kind]->height_culling < height)
        return 0;
    return (unsigned char)((1.0f - (height - start) / cover->settings[kind]->height_culling_fade) * 255.0f);
}

// Works out how bright the grass or the pebbles are: the lights of the level together. It also gets paler the higher the camera is above the ground, until
// nothing is left of it.
void RS_groundCoverUpdateLightColor(GroundCover *cover, int kind)
{
    Vec3 directions[MAX_GROUND_COVER_LIGHTS];
    Color colors[MAX_GROUND_COVER_LIGHTS];
    unsigned int count = RS_lightsFindDirectional(current_light_set_bit, current_view_number, MAX_GROUND_COVER_LIGHTS, directions, colors, 0);
    unsigned int blue = 0;
    unsigned int green = 0;
    unsigned int red = 0;

    if (count) {
        for (unsigned int i = 0; i < count; i++) {
            if (colors[i].a) {
                red += colors[i].r * 255u / colors[i].a;
                green += colors[i].g * 255u / colors[i].a;
                blue += colors[i].b * 255u / colors[i].a;
            }
        }
        red /= count;
        green /= count;
        blue /= count;
    }
    cover->light_color.r = red < 255 ? red : 255;
    cover->light_color.g = green < 255 ? green : 255;
    cover->light_color.b = blue < 255 ? blue : 255;
    if (cover->settings[kind]->height_culling == 0.0f)
        cover->light_color.a = 255;
    else
        cover->light_color.a = RS_getHeightAlpha(cover, kind);
}

// Sets up the light for the grass or the pebbles in one pass. The second color channel has only an alpha: how well one still sees it far away.
void RS_groundCoverSetupLight(GroundCover *cover, int kind, int pass)
{
    RS_shadingResetChanCtrl(0);

    switch (pass) {
    case GROUND_COVER_COLOR_PASS: {
        RS_landscapeResetCellLights();
        RS_shadingSetChanCtrl(CHANNELS_LIGHTS_IN_ALPHA, COLOR_OF_VERTEX, 2, 1, 0);

        Color ambient;
        Color white;

        ambient = RS_lightSetGetAmbientColor(current_light_set_bit)->RS_asColor();
        white.r = 255;
        white.g = 255;
        white.b = 255;
        ambient.a = 0;
        white.a = 0;
        GXSetChanAmbColor(4, ambient);
        GXSetChanMatColor(4, white);
        ground_cover_fade_material.a = kind == GROUND_COVER_GRASS ? cover->settings[kind]->blend_alpha : 255;
        GXSetChanAmbColor(5, ground_cover_fade_ambient);
        GXSetChanMatColor(5, ground_cover_fade_material);
        fn_7F63965C(1, 1, 0, 1, 0, 0, 2);
        fn_7F63965C(3, 1, 0, 0, 128, 0, 1);
        GXSetNumChans(2);
        break;
    }
    case GROUND_COVER_Z_PASS:
        GXSetNumChans(0);
        break;
    case GROUND_COVER_COLOR_AFTER_Z_PASS: {
        RS_landscapeResetCellLights();
        RS_shadingSetChanCtrl(CHANNELS_HAZE_LIGHTS_AND_POINTS, COLOR_OF_VERTEX, 2, 1, 0);

        Color ambient;
        Color white;

        ambient = RS_lightSetGetAmbientColor(current_light_set_bit)->RS_asColor();
        white.r = 255;
        white.g = 255;
        white.b = 255;
        ambient.a = 0;
        white.a = 255;
        cover->ambient_color = ambient;
        GXSetChanAmbColor(5, ambient);
        GXSetChanMatColor(5, white);
        ground_cover_fade_material.a = kind == GROUND_COVER_GRASS ? cover->settings[kind]->blend_alpha : 255;
        GXSetChanAmbColor(2, ground_cover_fade_ambient);
        GXSetChanMatColor(2, ground_cover_fade_material);
        fn_7F63965C(2, 1, 0, 0, 128, 0, 1);
        GXSetNumChans(2);
        break;
    }
    }
}

// Sets up the light that makes the grass or the pebbles fade far away: a spot light high above the camera that shines straight down. Its brightness goes from 1 at
// fade_distance to 0 at the end of fade_width.
void RS_groundCoverSetupFadeLight(GroundCover *cover, int kind)
{
    LightObject light;
    Vec3 position;
    Vec3 direction;
    float ground;
    const GrassSettings *settings = cover->settings[kind];
    float start = settings->fade_distance;
    float end = settings->fade_distance + settings->fade_width;
    float height = end * 5.0f;
    float start_cosine = RS_sqrt(1.0f - (start / height) * (start / height));
    float end_cosine = RS_sqrt(1.0f - (end / height) * (end / height));
    float a1 = -1.0f / (end_cosine - start_cosine);
    float a0 = 1.0f / (1.0f - start_cosine / end_cosine);
    ViewCamera *camera = current_view->camera;
    Matrix34 *view_matrix = &camera->view_matrix[0];
    const Vec3 &eye = camera->position;

    if (!RS_landscapeSampleHeight(eye.u.values[0], eye.u.values[2], &ground, 0))
        position.RS_setAlong(eye, y_vector, height);
    else
        position.RS_set(eye.u.values[0], ground + height, eye.u.values[2]);
    PSMTXMultVec(&position, *view_matrix, &position);
    fn_8003E8E0(&direction, *view_matrix, &minus_y_vector);
    RS_vec3Normalize(&direction);

    fn_7F6390A8(&light, a0, a1, 0.0f, 1.0f, 0.0f, 0.0f);
    fn_7F639370(&light, ground_cover_fade_light);
    fn_7F639344(&light, position.u.values[0], position.u.values[1], position.u.values[2]);
    fn_7F639354(&light, direction.u.values[0], direction.u.values[1], direction.u.values[2]);
    fn_7F63937C(&light, 128);
}

// Sets up what is the same for all cells with grass or pebbles in one pass: the coordinates of the textures, the first stages (after the z pass all of them), and
// how the pixels are written.
void RS_groundCoverSetupPass(GroundCover *cover, int kind, int pass)
{
    setTevRegister(GX_TEVREG1, cover->light_color);

    switch (pass) {
    case GROUND_COVER_COLOR_PASS:
        setTevColor(0, GX_CC_ZERO, GX_CC_RASA, GX_CC_C1, GX_CC_RASC, 0, 0, 1, 0, GX_TEVPREV);
        if (kind == GROUND_COVER_GRASS) {
            GXSetTexCoordGen2(0, 1, 0, 33, 0, 125);
            GXSetTexCoordGen2(1, 1, 4, 60, 0, 125);
        } else {
            GXSetTexCoordGen2(0, 1, 0, 33, 0, 125);
            GXSetTexCoordGen2(1, 1, 0, 33, 0, 125);
            GXSetTexCoordGen2(2, 1, 4, 60, 0, 125);
        }
        GXSetAlphaCompare(4, 0, 0, 7, 0);
        GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, LOGIC_OLD);
        GXSetZMode(1, 3, cover->settings[kind]->write_z ? 1 : 0);
        GXSetZCompLoc(0);
        break;
    case GROUND_COVER_Z_PASS:
        setTevColor(0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVPREV);
        setTevColor(1, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_CPREV, 0, 0, 1, 0, GX_TEVPREV);
        setTevColor(2, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_CPREV, 0, 0, 1, 0, GX_TEVPREV);
        setTevColor(3, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_CPREV, 0, 0, 1, 0, GX_TEVPREV);
        GXSetTexCoordGen2(0, 1, 0, 33, 0, 125);
        GXSetTexCoordGen2(1, 1, 4, 60, 0, 125);
        RS_viewportSetWritesColor(current_view->viewport, false);
        GXSetZMode(1, 3, 1);
        GXSetZCompLoc(0);
        GXSetAlphaCompare(4, 0, 0, 7, 0);
        GXSetBlendMode(GX_BM_NONE, GX_BL_ONE, GX_BL_ONE, LOGIC_OLD);
        break;
    case GROUND_COVER_COLOR_AFTER_Z_PASS: {
        TextureMatrix cloud_matrix;
        StageCounters counters;
        int is_darkness;
        int is_in_alpha;
        int has_light;
        TextureObject *clouds = RS_groundShaderGetClouds(ground_shader, &cloud_matrix, &is_darkness, &is_in_alpha, &has_light);
        int stage;

        if (clouds) {
            if (has_light) {
                GXSetTexCoordGen2(1, 0, 0, 0, 0, 97);
            } else {
                GXLoadTexMtxImm(cloud_matrix.rows, 30, 1);
                GXSetTexCoordGen2(1, 1, 0, 30, 0, 125);
            }
            fn_7F63A210(clouds, 1);

            int shadow = is_in_alpha ? GX_CC_TEXA : GX_CC_TEXC;

            if (!is_darkness)
                setTevColor(0, GX_CC_ZERO, GX_CC_RASA, shadow, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVPREV);
            else
                setTevColor(0, GX_CC_RASA, GX_CC_ZERO, shadow, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVPREV);
            setTevAlpha(0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
            fn_7F63B978(0, 1, 1, CHANNEL_BOTH_1);
            setTevColor(1, GX_CC_ZERO, GX_CC_CPREV, GX_CC_C1, GX_CC_RASC, 0, 0, 1, 0, GX_TEVPREV);
            stage = 1;
        } else {
            setTevColor(0, GX_CC_ZERO, GX_CC_RASA, GX_CC_C1, GX_CC_RASC, 0, 0, 1, 0, GX_TEVPREV);
            stage = 0;
        }
        setTevAlpha(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
        fn_7F63B978(stage, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, CHANNEL_BOTH_1);
        stage++;

        int scale = RS_getLightScale();

        setTevColor(stage, GX_CC_ZERO, GX_CC_CPREV, GX_CC_TEXC, GX_CC_ZERO, 0, 0, 1, scale, GX_TEVPREV);
        setTevAlpha(stage, GX_CA_ZERO, GX_CA_RASA, GX_CA_A1, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
        fn_7F63B978(stage, 0, 0, CHANNEL_BOTH_0);
        stage++;
        GXSetTexCoordGen2(0, 1, 0, 33, 0, 125);

        RS_stageCountersClear(&counters);
        counters.tev_stage = stage;
        counters.tex_coord = clouds ? 2 : 1;
        counters.texture_map = clouds ? 2 : 1;
        RS_effectAddFogStages(&counters, 5, 1);
        RS_stageCountersApply(&counters);
        RS_viewportSetWritesColor(current_view->viewport, true);
        GXSetZMode(1, 2, 0);
        GXSetZCompLoc(1);
        GXSetAlphaCompare(4, 0, 0, 7, 0);
        GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, LOGIC_OLD);
        break;
    }
    }
}

// Loads the matrices for the planes of the grass or the pebbles: each one is a step higher. The planes of the grass also bend with the wind, the more the higher
// they are, or stand still at random places.
void RS_groundCoverLoadMatrices(GroundCover *cover, int kind, Vec3 *step, int first_matrix)
{
    Matrix34 translation;
    Matrix34 matrix;
    const GrassSettings *settings = cover->settings[kind];
    unsigned int planes = settings->planes;
    float height = settings->height;
    float horizontal_scale = settings->horizontal_scale;
    float x_max_bend = settings->x_max_bend;
    float z_max_bend = settings->z_max_bend;
    Matrix34 *vertices_to_world = RS_landscapeGetVerticesToWorld();

    step->RS_set(0.0f, height / (planes + 1), 0.0f);
    if (planes > MAX_GROUND_COVER_PLANES)
        planes = MAX_GROUND_COVER_PLANES;

    Vec3 place = *step;
    float x_bend;
    float z_bend;

    if (kind == GROUND_COVER_GRASS) {
        x_bend = x_max_bend * RS_sin(cover->x_bend);
        z_bend = z_max_bend * RS_sin(cover->z_bend);
    } else {
        x_bend = z_bend = 0.0f;
    }

    Matrix34 *view_matrix = &current_view->camera->view_matrix[0];

    for (unsigned int i = 0; i < planes; i++) {
        RS_mtxFromPosition(translation, &place);
        PSMTXConcat(matrix, translation, *vertices_to_world);
        PSMTXConcat(matrix, *view_matrix, matrix);
        GXLoadPosMtxImm(matrix, first_matrix + i * 3);
        GXLoadNrmMtxImm(*view_matrix, first_matrix + i * 3);
        place.RS_add(*step);

        if (kind == GROUND_COVER_GRASS) {
            Matrix34 texture_matrix;

            RS_memSet(texture_matrix, 0, sizeof(texture_matrix));
            texture_matrix[0][0] = horizontal_scale;
            texture_matrix[1][2] = horizontal_scale;
            if (!level_ground_cover.settings[kind]->use_rnd_offset) {
                texture_matrix[0][3] = x_bend * i / planes;
                texture_matrix[1][3] = z_bend * i / planes;
            } else {
                texture_matrix[0][3] = grass_plane_offsets[i].values[0];
                texture_matrix[1][3] = grass_plane_offsets[i].values[1];
            }
            PSMTXConcat(texture_matrix, texture_matrix, *vertices_to_world);
            GXLoadTexMtxImm(texture_matrix, 33 + i * 2, 1);
        }
    }
}

inline int RS_toFlag(int value) { return value ? 1 : 0; }

// Sets up the stages and textures for the grass or the pebbles on a cell of the landscape. Only what is different from the cell before is sent.
// The first stages put the weight of the material into the alpha, out of the mask. After them come the noise or the texture of the stones.
void RS_groundCoverSetupCell(GroundCover *cover, int kind, int pass, int weight, TextureObject *mask_texture, unsigned int mask_command,
                             const float (*texture_matrix)[4], TextureObject *texture, int material)
{
    if (pass != GROUND_COVER_COLOR_AFTER_Z_PASS) {
        if (cover->weight != weight) {
            cover->weight = weight;

            int stage = 1;
            int is_inverted = 0; // the alpha says how much there is of the other materials
            int coord = pass == GROUND_COVER_COLOR_PASS ? (kind == GROUND_COVER_GRASS ? 1 : 2) : 1;

            switch (weight) {
            case LANDSCAPE_WEIGHT_NONE:
                break;
            case LANDSCAPE_WEIGHT_SECOND:
                // BUG: the mask is added once more at the end; all the other cases have GX_CA_ZERO there.
                setTevAlpha(0, GX_CA_ZERO, GX_CA_TEXA, GX_CA_A1, GX_CA_TEXA, 0, 0, 1, 0, GX_TEVPREV);
                fn_7F63B978(0, coord, 1, CHANNEL_BOTH_0);
                break;
            case LANDSCAPE_WEIGHT_NOT_SECOND:
                setTevAlpha(0, GX_CA_A1, GX_CA_ZERO, GX_CA_TEXA, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
                fn_7F63B978(0, coord, 1, CHANNEL_BOTH_0);
                break;
            case LANDSCAPE_WEIGHT_FIRST:
                setTevAlphaSwap(0, GX_CA_ZERO, GX_CA_TEXA, GX_CA_A1, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV, GX_TEV_SWAP1);
                fn_7F63B978(0, coord, 1, CHANNEL_BOTH_0);
                break;
            case LANDSCAPE_WEIGHT_NOT_FIRST:
                setTevAlphaSwap(0, GX_CA_A1, GX_CA_ZERO, GX_CA_TEXA, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV, GX_TEV_SWAP1);
                fn_7F63B978(0, coord, 1, CHANNEL_BOTH_0);
                break;
            case LANDSCAPE_WEIGHT_NOT_THIRD:
                setTevAlphaSwap(0, GX_CA_ZERO, GX_CA_TEXA, GX_CA_A1, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV, GX_TEV_SWAP1);
                fn_7F63B978(0, coord, 1, CHANNEL_BOTH_0);
                setTevColor(1, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_CPREV, 0, 0, 1, 0, GX_TEVPREV);
                setTevAlpha(1, GX_CA_ZERO, GX_CA_TEXA, GX_CA_A1, GX_CA_APREV, 0, 0, 1, 0, GX_TEVPREV);
                fn_7F63B978(1, coord, 1, CHANNEL_NONE);
                stage = 2;
                break;
            case LANDSCAPE_WEIGHT_THIRD:
                setTevAlphaSwap(0, GX_CA_ZERO, GX_CA_TEXA, GX_CA_A1, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV, GX_TEV_SWAP1);
                fn_7F63B978(0, coord, 1, CHANNEL_BOTH_0);
                setTevColor(1, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_CPREV, 0, 0, 1, 0, GX_TEVPREV);
                setTevAlpha(1, GX_CA_ZERO, GX_CA_TEXA, GX_CA_A1, GX_CA_APREV, 0, 0, 1, 0, GX_TEVPREV);
                fn_7F63B978(1, coord, 1, CHANNEL_NONE);
                stage = 2;
                is_inverted = 1;
                break;
            case LANDSCAPE_WEIGHT_ALL:
                if (pass == GROUND_COVER_Z_PASS) {
                    stage = 0;
                } else {
                    setTevAlpha(0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_A1, 0, 0, 1, 0, GX_TEVPREV);
                    fn_7F63B978(0, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, CHANNEL_BOTH_0);
                }
                break;
            }

            if (pass == GROUND_COVER_COLOR_PASS) {
                if (cover->is_inverted != RS_toFlag(is_inverted) || cover->stage != stage) {
                    cover->is_inverted = RS_toFlag(is_inverted);
                    if (!is_inverted)
                        setTevAlpha(stage, GX_CA_ZERO, GX_CA_RASA, GX_CA_APREV, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
                    else
                        setTevAlpha(stage, GX_CA_RASA, GX_CA_ZERO, GX_CA_APREV, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);

                    if (cover->stage != stage) {
                        cover->stage = stage;
                        if (kind == GROUND_COVER_GRASS) {
                            setTevColor(stage, GX_CC_ZERO, GX_CC_CPREV, GX_CC_RASC, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVPREV);
                            fn_7F63B978(stage, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, CHANNEL_BOTH_1);
                        } else {
                            setTevColor(stage, GX_CC_ZERO, GX_CC_CPREV, GX_CC_TEXC, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVPREV);
                            fn_7F63B978(stage, 1, 2, CHANNEL_BOTH_1);
                        }
                        stage++;

                        if (kind == GROUND_COVER_GRASS) {
                            int scale = RS_getLightScale();

                            setTevColor(stage, GX_CC_ZERO, GX_CC_CPREV, GX_CC_TEXC, GX_CC_ZERO, 0, 0, 1, scale, GX_TEVPREV);
                        } else {
                            int scale = RS_getLightScale();

                            setTevColor(stage, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_CPREV, 0, 0, 1, scale, GX_TEVPREV);
                        }
                        setTevAlpha(stage, GX_CA_TEXA, GX_CA_A0, GX_CA_APREV, GX_CA_ZERO, TEV_COMPARE, 0, 1, TEV_COMPARE, GX_TEVPREV);
                        fn_7F63B978(stage, 0, 0, CHANNEL_NONE);
                        GXSetNumTevStages((unsigned char)(stage + 1));
                    }
                }
            } else {
                if (cover->is_inverted != RS_toFlag(is_inverted) || cover->stage != stage) {
                    cover->is_inverted = RS_toFlag(is_inverted);
                    if (weight == LANDSCAPE_WEIGHT_ALL)
                        setTevAlpha(stage, GX_CA_ZERO, GX_CA_TEXA, GX_CA_A1, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
                    else if (!is_inverted)
                        setTevAlpha(stage, GX_CA_ZERO, GX_CA_TEXA, GX_CA_APREV, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
                    else
                        setTevAlpha(stage, GX_CA_TEXA, GX_CA_ZERO, GX_CA_APREV, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);

                    if (cover->stage != stage) {
                        cover->stage = stage;
                        fn_7F63B978(stage, 0, 0, CHANNEL_NONE);
                        stage++;
                        setTevAlpha(stage, GX_CA_APREV, GX_CA_A0, GX_CA_KONST, GX_CA_ZERO, TEV_COMPARE, 0, 1, TEV_COMPARE, GX_TEVPREV);
                        fn_7F63B978(stage, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, CHANNEL_NONE);
                        GXSetNumTevStages((unsigned char)(stage + 1));
                    }
                }
            }
        }

        if (cover->mask_texture != mask_texture) {
            cover->mask_texture = mask_texture;
            if (mask_texture) {
                fn_7F63A210(mask_texture, 1);
                fn_7F637410(13, cover->mask_corners[0], sizeof(Vec2));
                if (pass == GROUND_COVER_COLOR_PASS)
                    GXSetNumTexGens(kind == GROUND_COVER_GRASS ? 2 : 3);
                else
                    GXSetNumTexGens(2);
            } else {
                switch (pass) {
                case GROUND_COVER_COLOR_PASS:
                    GXSetNumTexGens(kind == GROUND_COVER_GRASS ? 1 : 2);
                    break;
                case GROUND_COVER_Z_PASS:
                    GXSetNumTexGens(1);
                    break;
                }
            }
        }
        if (mask_command) {
            GXWGFifo[0].as_u8 = 0x61;
            GXWGFifo[0].as_u32 = mask_command;
        }
    }

    if (kind == GROUND_COVER_PEBBLES) {
        if (pass != GROUND_COVER_COLOR_AFTER_Z_PASS) {
            TextureObject *height_texture = &current_landscape->data->textures[current_landscape->data->materials[material].height_texture].object;

            if (height_texture != cover->height_texture) {
                cover->height_texture = height_texture;
                fn_7F63A210(height_texture, 0);
            }
        }
        if (pass != GROUND_COVER_Z_PASS && texture != cover->texture) {
            cover->texture = texture;
            fn_7F63A210(texture, pass == GROUND_COVER_COLOR_PASS ? 2 : 0);
        }
        GXLoadTexMtxImm(texture_matrix, 33, 1);
    }
}

extern "C" {

// Gets the grass and the pebbles of a level ready.
void RS_fxGroundCoverInit()
{
    RS_groundCoverInitKind(&level_ground_cover, GROUND_COVER_GRASS);
    RS_groundCoverInitKind(&level_ground_cover, GROUND_COVER_PEBBLES);
}

// Frees the memory of the grass and the pebbles when a level ends.
void RS_fxGroundCoverFree()
{
    RS_groundCoverFreeKind(&level_ground_cover, GROUND_COVER_PEBBLES);
    RS_groundCoverFreeKind(&level_ground_cover, GROUND_COVER_GRASS);
}

// The wind goes on moving the grass.
void RS_groundCoverUpdate(float seconds)
{
    GroundCover *cover = &level_ground_cover;

    if (cover->settings[GROUND_COVER_GRASS]) {
        cover->x_bend += cover->settings[GROUND_COVER_GRASS]->x_bend_speed * seconds;
        cover->z_bend += cover->settings[GROUND_COVER_GRASS]->z_bend_speed * seconds;
    }
}

}

// Frees what RS_groundCoverInitKind made for the grass or the pebbles. The lists that both use go with the first one.
void RS_groundCoverFreeKind(GroundCover *cover, int kind)
{
    if (kind == GROUND_COVER_GRASS) {
        if (level_ground_cover.settings[GROUND_COVER_GRASS]) {
            if (cover->noise) {
                RS_textureCacheRemoveTexture(&cover->noise_texture);
                RS_memFree(cover->noise);
            }
            if (cover->tints)
                RS_memFree(cover->tints);
            level_ground_cover.settings[GROUND_COVER_GRASS] = 0;
        }
    } else {
        if (level_ground_cover.settings[GROUND_COVER_PEBBLES])
            level_ground_cover.settings[GROUND_COVER_PEBBLES] = 0;
    }

    for (unsigned int i = 0; i < 2; i++) {
        if (cover->mask_corners[i]) {
            RS_memFree(cover->mask_corners[i]);
            cover->mask_corners[i] = 0;
        }
    }
    if (cover->cells) {
        RS_memFree(cover->cells);
        cover->cells = 0;
    }
    if (cover->order) {
        RS_memFree(cover->order);
        cover->order = 0;
    }
}

// Tells the graphics chip which kinds of numbers the vertices of the grass or the pebbles have.
void RS_groundCoverSetVertexFormats(GroundCover *cover, int kind)
{
    RS_landscapeSetupDraw(level_ground_cover.settings[kind]->z_pre_pass ? LANDSCAPE_DRAW_COVER_AFTER_Z_PASS : LANDSCAPE_DRAW_COVER);
    if (kind == GROUND_COVER_GRASS) {
        GXSetCullMode(0);
        GXSetVtxAttrFmt(0, 11, 1, 5, 0);
        GXSetVtxAttrFmt(0, 12, 1, 5, 0);
        GXSetVtxAttrFmt(0, 13, 1, 4, 0);
        fn_7F637410(12, cover->tints, sizeof(Color));
    } else {
        GXSetCullMode(1);
        GXSetVtxAttrFmt(0, 11, 1, 5, 0);
        GXSetVtxAttrFmt(0, 13, 1, 4, 0);
    }
}

// Tells the graphics chip what the vertices of the grass or the pebbles have in each pass.
void RS_groundCoverSetVertexParts(GroundCover *, int kind, int pass)
{
    GXClearVtxDesc();
    if (kind == GROUND_COVER_GRASS) {
        GXSetVtxDesc(1, 1);
        GXSetVtxDesc(9, 3);
        GXSetVtxDesc(10, 3);
        GXSetVtxDesc(11, 3);
        GXSetVtxDesc(12, 2);
        GXSetVtxDesc(13, 2);
    } else {
        GXSetVtxDesc(9, 3);
        switch (pass) {
        case GROUND_COVER_COLOR_PASS:
            GXSetVtxDesc(10, 3);
            GXSetVtxDesc(11, 3);
            GXSetVtxDesc(13, 2);
            break;
        case GROUND_COVER_Z_PASS:
            GXSetVtxDesc(13, 2);
            break;
        case GROUND_COVER_COLOR_AFTER_Z_PASS:
            GXSetVtxDesc(10, 3);
            GXSetVtxDesc(11, 3);
            GXSetVtxDesc(12, 3);
            break;
        }
    }
}

// Forgets what the graphics chip is set up for, so that everything is sent for the next cell of the grass or the pebbles.
void RS_groundCoverForgetSetup(GroundCover *cover)
{
    cover->weight = 8; // no such weight, and no such stage
    cover->is_inverted = 1;
    cover->stage = 15;
    cover->mask_texture = (TextureObject *)-1;
}

// Loads the matrices for drawing the pebbles once more on the ground, one for each plane.
void RS_pebblesLoadMatrices(int matrix)
{
    Vec3 step;

    RS_groundCoverLoadMatrices(&level_ground_cover, GROUND_COVER_PEBBLES, &step, matrix);
}
