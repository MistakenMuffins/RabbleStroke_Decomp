#include "asteroids/asteroid_field.h"
#include "audio/events.h"
#include "globals.h"
#include "landscape/landscape.h"
#include "objects/object.h"
#include "player/player.h"
#include "tiles/tile_map.h"
#include "vegetation/vegetation.h"

// Something hits the landscape: if it is one of the trees, that becomes an object of its own that falls or explodes, and is not drawn as one of the vegetation
// any more. The small lasers do nothing to trees: then, and if it was no tree, it returns 0.
int RS_vegetationOnHit(const Message *message)
{
    if (!message || !message->hit)
        return 0;

    unsigned int tree = message->hit->hit_id;

    if (tree >> 24 != HIT_TREE >> 24 || message->weapon == WEAPON_ID_SMALL_LASER)
        return 0;

    unsigned short number = tree;
    PlacedTree *placed = &current_vegetation.placed_trees[number];

    if (placed->flags & PLACED_TREE_OUTCOME) {
        if (!(placed->flags & PLACED_TREE_GONE)) {
            placed->flags |= PLACED_TREE_GONE;

            float height = RS_placedTreeGetHeight(number);

            if (height > 0.0f) {
                Vec3 position;
                unsigned char outcome; // the lowest 2 bits: 0: it explodes, else it falls (OBJtreeAI::RS_onHit)

                position.RS_setSum(current_vegetation.placed_trees[number].position, current_landscape->data->corner);
                if (placed->flags & PLACED_TREE_RANDOM_OUTCOME) {
                    if (message->type != MESSAGE_CLOSE_HIT)
                        outcome = RS_randInt() & 31;
                    else // as when another tree falls on it (OBJtreeAI::RS_update): it never explodes
                        outcome = RS_randInt() % 3 + 1;
                } else
                    outcome = placed->flags >> PLACED_TREE_OUTCOME_SHIFT & 31;
                OBJtreeAI::RS_createFromHit(number, &position, height, outcome, (Message *)message);
            }
        }
    } else {
        // This one stays as it is
        RS_eventPlayFromHitAtObject(0, message, "VFX_treeHit");
        RS_hitPlaySound((void *)message);
    }
    return 1;
}

// Looks for a fern that a ball touches, on a level with VegetationSettings::uses_sprites, and gives some random places that are in both. Returns 0 if there is none.
// unk_r5 is only handed on, and nothing reads it.
int RS_vegetationFindTouchedFern(const Vec3 *place, float radius, unsigned int place_count, int unk_r5, FernPlaces *result)
{
    if (!current_vegetation.settings || !current_vegetation.settings->uses_sprites)
        return 0;

    Vec3 middle; // in squares
    int first_column = 0;
    float scale;
    float x;
    float y;
    float z;

    PSMTXMultVec(&middle, current_vegetation.world_to_cells, place);

    const LandscapeData *landscape = current_landscape->data;
    unsigned char last_shader = current_vegetation.fern_bundle->shader_count - 1;
    const LandscapeCellHeights *heights = landscape->map->heights;
    int width = landscape->map->width;
    int height = landscape->map->height;
    float corner_x = landscape->corner.u.values[0];
    float corner_z = landscape->corner.u.values[2];
    float height_step = landscape->height_range * (1.0f / 256.0f);
    float cell_radius = radius / (float)(int)current_vegetation.cell_size;
    float cell_scale = (float)(int)current_vegetation.cell_size * (1.0f / 65536.0f);
    int limit;

    limit = (short)(middle.u.values[0] - cell_radius);
    if (limit >= 0)
        first_column = limit;

    int first_row = 0;

    limit = (short)(middle.u.values[2] - cell_radius);
    if (limit >= 0)
        first_row = limit;

    int last_column = (short)(middle.u.values[0] + cell_radius);
    if (last_column > width - 1)
        last_column = width - 1;
    int last_row = (short)(middle.u.values[2] + cell_radius);
    if (last_row > height - 1)
        last_row = height - 1;

    for (int row = first_row; row <= last_row; row++) {
        for (int column = first_column; column <= last_column; column++) {
            int cell = column + row * width;
            float low = (float)heights[cell].low * height_step - 30.0f;
            float high = (float)heights[cell].high * height_step;
            float cell_x = (float)column * 65536.0f;
            float cell_z = (float)row * 65536.0f;
            // Its plants, as RS_vegetationListPlacedPlants finds them
            const unsigned short *first_plants = &current_vegetation.first_placed_plants[cell];
            unsigned int first = first_plants[0];
            unsigned short count = first_plants[1] - first;
            const PlacedPlant *plant = &current_vegetation.placed_plants[first];

            for (unsigned short i = 0; i < count; i++, plant++) {
                x = (float)plant->x;
                z = (float)plant->z;
                x = (cell_x + x) * cell_scale + corner_x;
                z = (cell_z + z) * cell_scale + corner_z;
                scale = 1.0f;

                const VegetationFern *fern = &current_vegetation.ferns[plant->kind & PLACED_PLANT_KIND];
                int is_on_ground = fern->shader == last_shader;

                if (!is_on_ground)
                    scale = current_vegetation.random_scales[plant->kind >> PLACED_PLANT_SCALE_SHIFT];

                float y_scale = (high - low) * (1.0f / 65536.0f);
                y = (float)plant->y * y_scale + low + landscape->corner.u.values[1];
                Vec3 center;
                Vec3 centers[2];

                center.RS_set(x, y, z);
                center.RS_addScaled(fern->sphere.center, scale);

                float reach = radius + fern->sphere.radius;

                if (RS_distanceSquared(*place, center) < reach * reach) {
                    float radii[2];

                    if (RS_fernTouchesBall(centers, radii, place, radius, is_on_ground, fern, &center, scale) == 2) {
                        RS_fernFindPlaces(result, place, radius, place_count, unk_r5, 2, centers, radii);
                        result->unk_0 = 0;
                        return 1;
                    }
                }
            }
        }
    }
    return 0;
}

// Whether a ball touches a fern. For that the fern is where two balls overlap, one moved up from its middle and one moved down, by numbers in the settings;
// these are given back, for looking for places in both of them (RS_fernFindPlaces).
int RS_fernTouchesBall(Vec3 *centers, float *radii, const Vec3 *place, float radius, int is_on_ground, const VegetationFern *fern,
                       const Vec3 *fern_center, float scale)
{
    const float *shares;
    const float *sizes;

    if (is_on_ground) {
        shares = current_vegetation.settings->lying_places;
        sizes = current_vegetation.settings->lying_sizes;
    } else {
        shares = current_vegetation.settings->standing_places;
        sizes = current_vegetation.settings->standing_sizes;
    }

    float y = fern_center->u.values[1];

    centers[0] = *fern_center;
    centers[1] = *fern_center;
    centers[0].u.values[1] = shares[0] * y + (1.0f - shares[0]) * (y + fern->sphere.radius * sizes[0]);
    centers[1].u.values[1] = shares[1] * y + (1.0f - shares[1]) * (y - fern->sphere.radius * sizes[1]);
    radii[0] = fern->sphere.radius * sizes[0] * scale;
    radii[1] = fern->sphere.radius * sizes[1] * scale;

    float reach = radius + radii[0];

    if (RS_distanceSquared(*place, centers[0]) < reach * reach) {
        reach = radius + radii[1];
        return RS_distanceSquared(*place, centers[1]) < reach * reach ? 2 : 0;
    }
    return 0;
}

// Finds random places that are in both balls of a fern and in a third one as well (RS_vegetationFindTouchedFern). Each starts on the surface of the first ball
// and looks on the way to the middle of the second one for a place that is in both: it halves that way, on toward the end if the place is not in the second
// ball yet, and back if it has left the first one. Then it does the same from there to the middle of the third ball. After 8 steps it takes what it has.
// UNUSED: unk_r6 and unk_r7.
void RS_fernFindPlaces(FernPlaces *result, const Vec3 *place, float radius, unsigned int count, int unk_r6, int unk_r7, const Vec3 *centers,
                       const float *radii)
{
    float first_radius = radii[0];
    float first_square = first_radius * first_radius;
    float second_square = radii[1] * radii[1];
    float place_square = radius * radius;

    for (unsigned int i = 0; i < count; i++) {
        Vec3 middle;
        Vec3 start;
        Vec3 end;

        RS_randDirection(&start);
        start.RS_setAlong(centers[0], start, first_radius);
        end = centers[1];
        for (int j = 0; j < 8; j++) {
            middle.RS_setScaledSum(start, end, 0.5f);

            float first_distance = RS_distanceSquared(middle, centers[0]);
            float second_distance = RS_distanceSquared(middle, centers[1]);

            if (first_distance >= first_square)
                end = middle;
            else if (second_distance >= second_square)
                start = middle;
            else
                break;
        }
        start = middle;
        end = *place;
        for (int j = 0; j < 8; j++) {
            middle.RS_setScaledSum(start, end, 0.5f);

            float first_distance = RS_distanceSquared(middle, centers[0]);
            float second_distance = RS_distanceSquared(middle, centers[1]);
            float place_distance = RS_distanceSquared(middle, *place);

            if (first_distance >= first_square || second_distance >= second_square)
                end = middle;
            else if (place_distance >= place_square)
                start = middle;
            else
                break;
        }
        result->places[i] = middle;
    }
}

// When a level with vegetation starts: wants to know when something hits the landscape.
void RS_vegetationAddHitHandler()
{
    RS_worldDummyAddHandler(RS_vegetationOnHit);
}

// At its end: no longer.
void RS_vegetationRemoveHitHandler()
{
    RS_worldDummyRemoveHandler(RS_vegetationOnHit);
}

// Whether something hit one of the placed trees; then result gets whether a hit does something to it, as in RS_vegetationOnHit: it falls or explodes.
int RS_hitIsPlacedTree(const GroundHit *hit, int *result)
{
    unsigned int tree = hit->hit_id;

    if (tree >> 24 == HIT_TREE >> 24) {
        unsigned short number = tree;

        *result = (current_vegetation.placed_trees[number].flags & PLACED_TREE_OUTCOME) != 0;
        return 1;
    }
    return 0;
}
