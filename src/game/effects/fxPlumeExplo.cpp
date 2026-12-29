// The class OBJplumeExplo.

class type_info;
#pragma implementation "OBJplumeExplo"

#include "ai/homing.h"
#include "effects/explosion.h"
#include "globals.h"
#include "objects/object.h"
#include "shading/light_set.h"

// Starts a piece of fire that flies away from an explosion: it makes two explosions where it starts.
void OBJplumeExplo::RS_start(const Transform *place, float extra_time)
{
    RS_changeTransform() = *place;
    start_place = *place;
    RS_applyTransform();
    RS_fxSpawnExplo(handle, &place->position, 3.0f, 0.5f, 3.0f, 0.0f, 0.0f, true, true);
    RS_fxSpawnExplo(-1, &place->position, 1.5f, 0.5f, 6.0f, 0.0f, 0.0f, false, true);
    time_left = RS_randRange(extra_time * -0.5f, extra_time * 0.5f) + 0.7f;
    spark_wait = 0.0f;
    RS_objectAddType(this, GRP_PARTICLE_EMITTERS);
}

// Moves a piece of fire that flies away from an explosion. Now and then it leaves a puff of smoke where it is; in its last 0.3 seconds it also throws
// particles around itself, which are lighter on the side that the light comes from.
void OBJplumeExplo::RS_update()
{
    time_left -= frame_seconds;
    if (time_left <= 0.0f) {
        RS_objectRemove(this);
        return;
    }

    Transform &transform = this->transform;

    spark_wait -= frame_seconds;
    if (spark_wait <= 0.0f) {
        Vec3 place;

        place.u.values[0] = start_place.position.u.values[0] + ((RS_randInt() & 0xff) * (0.8f / 255.0f) - 0.4f);
        place.u.values[1] = start_place.position.u.values[1] + ((RS_randInt() & 0xff) * (0.3f / 255.0f) - 0.15f);
        place.u.values[2] = start_place.position.u.values[2] + ((RS_randInt() & 0xff) * (0.8f / 255.0f) - 0.4f);
        RS_fxSpawnSmokePuff(&place, 2.0f, 1.0f, 0.0f, 5.0f, 2.0f, 0.0f, 0.0f, 0.0f, 1, &plume_trail_smoke_colors[RS_randInt() & 7], 0, 0);
        spark_wait = 0.03f;
    }

    if (time_left < 0.3f) {
        for (unsigned int i = 0; i < 8; i++) {
            Vec3 place;
            Vec3 velocity;
            Vec3 direction;
            Quaternion turn;

            RS_quatFromUnitAxisDeg(&turn, &start_place.rotation[1], i * 45.0f + (RS_randInt() & 0xff) * (45.0f / 255.0f));
            RS_vec3RotateByQuat(&place, &start_place.rotation[2], &turn);
            velocity.RS_setScaled(place, 0.8f);
            place.RS_setAlong(start_place.position, place, (0.3f - time_left) * (0.5f / 0.3f) + 0.5f);
            place.u.values[0] += (RS_randInt() & 0xff) * (0.4f / 255.0f) - 0.2f;
            place.u.values[1] += (RS_randInt() & 0xff) * (0.4f / 255.0f) - 0.2f;
            place.u.values[2] += (RS_randInt() & 0xff) * (0.4f / 255.0f) - 0.2f;
            velocity.RS_addScaled(start_place.rotation[1], 0.75f);
            direction.RS_setDifference(place, start_place.position);
            RS_vec3Normalize(&direction);

            float light = RS_clamp((1.0f - direction.RS_dot(current_light_set->direction)) * 0.5f, 0.0f, 1.0f);

            if ((RS_randInt() & 0xff) < 128)
                RS_fxSpawnSmokePuff(&place, 2.2f, 2.0f, 0.0f, 5.4f, 0.0f, 0.0f, 0.0f, 0.0f, 1, &plume_end_smoke_colors[(unsigned int)(light * 7.0f
                    + 0.5f)], &velocity, 0);
            else
                RS_fxSpawnSmokePuff(&place, 2.2f, 2.0f, 0.0f, 5.4f, 0.0f, 0.0f, 0.0f, 0.0f, 1, &plume_end_smoke_colors[(unsigned int)(light * 7.0f
                    + 0.5f) & ~1], &velocity, 0);
        }
    }

    start_place.position.RS_addScaled(start_place.rotation[1], frame_seconds * 7.0f);
    RS_changeTransform().position.RS_setAlong(transform.position, transform.rotation[1], frame_seconds * 3.0f);
}

void OBJplumeExplo::RS_delete()
{
    delete this;
}

// Makes an explosion with pieces of fire that fly away. Returns its handle, or -1 if there is no memory.
int RS_fxSpawnPlumeExplo(const Transform *place, float extra_time)
{
    OBJplumeExplo *explosion = new OBJplumeExplo(GRP_HARMLESS);

    if (!explosion)
        return -1;
    explosion->RS_start(place, extra_time);
    return explosion->handle;
}
