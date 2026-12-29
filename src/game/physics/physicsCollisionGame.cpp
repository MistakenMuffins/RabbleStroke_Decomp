// The class PHYSICScollisionGame.

class type_info;
#pragma implementation "PHYSICScollisionGame"

#include "collision/clsn.h"
#include "math_asm.h"
#include "physics/physics.h"
#include "player/player.h"
#include "tiles/tile_map.h"

// Whether a line runs into the ground, and if so where.
int PHYSICScollisionGame::RS_lineIntersects(const Vec3 &start, const Vec3 &line, PHYSICScollision &collision) const
{
    if (!is_enabled || RS_isNear(line, zero_vector))
        return 0;

    if (!uses_height_only) {
        GroundHit hit;
        Vec3 direction = line;
        float length = RS_vec3Normalize(&direction);
        float check = direction.RS_lengthSquared();
        if (!fn_8003E6EC(check, 1.0f, 0.0001f) || RS_floatIsInvalid(check))
            return 0;
        if (!RS_collideSweepRef(start, direction, length, radius, 30, &hit, ground_types, ground_type_count, 0, 0))
            return 0;
        collision.time = hit.fraction;
        collision.normal = hit.normal;
        collision.object = this;
        collision.time = RS_clamp(collision.time, 0.0f, 1.0f);
        collision.depth = 0.0f;
        collision.index = 0;
        return 1;
    } else {
        if (line.u.values[1] >= 0.0f) // it goes up
            return 0;
        Vec3 end;
        GroundHit hit;
        float height;
        end.RS_setSum(start, line);
        if (!RS_playerFindGroundHeight(&end, &height, &hit, 0))
            return 0;
        if (height < end.u.values[1])
            return 0;
        collision.time = 0.0f;
        collision.normal = hit.normal;
        collision.object = this;
        collision.time = RS_clamp(collision.time, 0.0f, 1.0f);
        collision.depth = height - end.u.values[1];
        collision.index = 0;
        return 1;
    }
}

// Looks which particles run into the ground in this time. Each one that does so earlier than what is in collisions gets a new entry there.
int PHYSICScollisionGame::RS_findCollisions(float seconds, const PHYSICSlargeVector &inverse_masses, const PHYSICSlargeVector &positions,
                                            const PHYSICSlargeVector &velocities, PHYSICScollision *collisions) const
{
    if (!is_enabled)
        return 0;

    int has_hit = 0;
    for (unsigned int i = 0; i < positions.count; i++) {
        if (inverse_masses[i].u.values[0] == 0.0f)
            continue;
        if (collisions[i].time == 0.0f)
            continue;

        Vec3 position = positions[i];
        Vec3 velocity = velocities[i];
        Vec3 way;
        way.RS_setScaled(velocity, seconds);

        PHYSICScollision collision;
        if (RS_lineIntersects(position, way, collision)) {
            if (collision.time < collisions[i].time) {
                collision.index = i;
                collisions[i] = collision;
            }
            has_hit = 1;
        }
    }
    return has_hit;
}

PHYSICScollisionGame::PHYSICScollisionGame()
{
    radius = 0.0f;
    ground_types = 0;
    ground_type_count = 0;
    unk_58 = 0;
    uses_height_only = 0;
}

// Destructor of the ground that a cloth can touch: frees its list of the types of objects that count as ground.
PHYSICScollisionGame::~PHYSICScollisionGame()
{
    delete[] ground_types;
}

// Whether it is inside, or at most this far outside. Nothing here: the classes that need it have their own.
int PHYSICScollisionGame::RS_isPointNear(const Vec3 &point, float margin) const
{
    return 1;
}

// Whether the ground can be in a box. It looks only if that is quick: with uses_height_only it compares the height at one corner, and else it
// always says yes.
int PHYSICScollisionGame::RS_boxIntersects(const Vec3 &low, const Vec3 &high) const
{
    if (!is_enabled)
        return 0;
    if (uses_height_only && RS_playerGetGroundHeight(&low, 0, 0) + 2.0f < low.u.values[1])
        return 0;
    return 1;
}
