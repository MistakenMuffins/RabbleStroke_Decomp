#include "models/model.h"
#include "player/player.h"
#include "shading/layered_fog.h"
#include "shading/shadow.h"
#include "tiles/tile_map.h"

// The shadow of something falls on the ground: notes it together with the tiles around it, to be drawn at the end of the frame.
void RS_tilesAddShadow(const Vec3 *center, const float radius, ModelShade *shade)
{
    TileMap *map = current_tiles->maps;
    Vec3 place; // in tiles
    Vec3 reach;
    Vec3 size;

    size.RS_set(radius, radius, radius);
    PSMTXMultVec(&place, map->world_to_map, center);
    fn_8003E8E0(&reach, map->world_to_map, &size);

    int left = MAX(fn_8003E69C(place.u.values[0] - reach.u.values[0]), 0);
    int top = MAX(fn_8003E69C(place.u.values[2] - reach.u.values[2]), 0);
    int right = MIN(fn_8003E69C(place.u.values[0] + reach.u.values[0]), map->width - 1);
    int bottom = MIN(fn_8003E69C(place.u.values[2] + reach.u.values[2]), map->height - 1);

    if (current_tiles->shadow_count < MAX_TILE_SHADOWS) {
        TileShadow *shadow = &current_tiles->shadows[current_tiles->shadow_count++];

        shadow->left = left;
        shadow->top = top;
        shadow->right = right;
        shadow->bottom = bottom;
        shadow->shade = shade;
        shadow->sphere.center = *center;
        shadow->sphere.radius = radius;
    }
}

// Draws the shadows of objects on the tiles: each tile that one may fall on is drawn once more, with the shadow alone.
void RS_tilesDrawShadows(TileView *view, TileMap *map)
{
    Material *material = &shadow_textures->material;
    int viewport = current_view_number;
    TileShadow *shadow = current_tiles->shadows;

    RS_materialPrepareDraw(0);
    RS_shadowLightBegin();

    int fog = 0;

    for (int i = 0; i < current_tiles->shadow_count; i++, shadow++) {
        if (shadow->shade->ground_alpha[viewport]) {
            for (int row = shadow->top; row <= shadow->bottom; row++) {
                for (int column = shadow->left; column <= shadow->right; column++) {
                    unsigned char cell = map->cells[column + row * map->width];

                    if (cell != NO_TILE) {
                        int kind = cell & TILE_KIND_MASK;
                        Vec3 place;
                        Vec3 from_eye;

                        place.RS_set(column, 0.0f, row);
                        PSMTXMultVec(&place, view->map_to_view, &place);
                        from_eye.RS_setDifference(place, view->eye);
                        MatrixValue *matrix = &view->tile_matrices[cell >> TILE_DIRECTION_SHIFT];
                        RS_setPosition(matrix->matrix, place);
                        if (RS_tileViewSeesTile(column, row, view)) {
                            if (current_layered_fog->flags) {
                                Tile *tile = &current_tiles->tiles[kind];

                                fog = RS_layeredFogObjectMask(0, (tile->top + tile->bottom) * 0.5f, (tile->top - tile->bottom) * 0.5f);
                            }
                            RS_materialSetupDraw(material, &material->color, 0, shadow->shade, 0, 0, 0.0f, fog);
                            RS_modelInstanceDrawShadowOn((int)current_tiles->tiles[kind].models[0], matrix->matrix, &shadow->sphere, MODEL_IN_VIEW_SPACE, 0, 0);
                        }
                    }
                }
            }
        }
    }
    RS_shadowLightEnd();
}

// Whether a view sees a tile of the map, or a part of it.
int RS_tileViewSeesTile(int column, int row, const TileView *view)
{
    int span = view->eye_span + (row - view->eye_row);

    if (span < view->first_span || span > view->last_span || column < view->spans[span].first || column > view->spans[span].last)
        return 0;
    return 1;
}
