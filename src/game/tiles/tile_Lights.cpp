#include "tiles/tile_map.h"

// A light shines on the ground: marks each tile that is high enough to be in its reach.
// BUG: a place without a tile has the kind NO_TILE, so highest is read from tiles[31], which is mostly behind the end of the array. Nothing looks at the mark there.
void RS_tilesAddLight(const Vec3 *center, float radius)
{
    TileMap *map = current_tiles->maps;
    Vec3 place; // in tiles
    Vec3 reach;
    Vec3 size;

    size.RS_set(radius, radius, radius);
    fn_8003E978(&place, &reach, map->world_to_map, center, &size);
    if (map->highest > place.u.values[1] - reach.u.values[1]) {
        int first_column = MAX((short)(place.u.values[0] - reach.u.values[0]), 0);
        int first_row = MAX((short)(place.u.values[2] - reach.u.values[2]), 0);
        int last_column = MIN((short)(place.u.values[0] + reach.u.values[0]), map->width - 1);
        int last_row = MIN((short)(place.u.values[2] + reach.u.values[2]), map->height - 1);

        for (int row = first_row; row <= last_row; row++) {
            for (int column = first_column; column <= last_column; column++) {
                if (current_tiles->tiles[map->cells[column + row * map->width] & TILE_KIND_MASK].highest > place.u.values[1] - reach.u.values[1])
                    current_tiles->light_mask[(column >> 5) + row * current_tiles->light_mask_width] |= 1 << (column & 31);
            }
        }
    }
}
