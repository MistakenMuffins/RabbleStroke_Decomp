#include "globals.h"
#include "math/vector.h"
#include "objects/object.h"
#include "scripts/script.h"
#include "weapons/weapon.h"
#include "weapons/weapon_frame.h"

static inline unsigned long long getTimerBit(int timer) { return 1ULL << timer; }

// Shoots at the objects whose timer is over: a laser from behind them, a little to the left or to the right.
void RS_timedShotsUpdate(float seconds)
{
    for (unsigned int i = 0; i < MAX_TIMED_SHOTS; i++) {
        int object_handle = timed_shots[i].object_handle;

        if (object_handle != -1) {
            int timer = timed_shots[i].timer;

            if (!(running_script_timers & getTimerBit(timer))) {
                timed_shots[i].object_handle = -1;
            } else if (finished_script_timers & getTimerBit(timer)) {
                R3Object *object = RS_handleToObject(object_handle);

                if (!object) {
                    timed_shots[i].object_handle = -1;
                    continue;
                }

                Transform start = object->RS_seeTransform();
                float angle = RS_randIntRange(-10, 10);
                LaserShot shot;

                if (angle < 0.0f)
                    angle -= 5.0f;
                else
                    angle += 5.0f;
                RS_mtxRotateLocalAxisDeg(&start, 1, angle);
                RS_mtxRotateLocalAxisDeg(&start, 0, -10.0f);
                start.position.RS_addScaled(start.rotation[2], -50.0f);
                shot.width = 0.65f;
                shot.length = 100.0f;
                shot.color = 0;
                shot.speed = 1500.0f;
                shot.damage = 1000;
                shot.acceleration = 0.0f;
                shot.acceleration_start = 0.0f;
                RS_timedShotAimAhead(object, &start, 1500.0f, 3.1415927f);
                RS_laserShotCreate(&shot, &start, -1, 0.0f, 0.0f, 0, -1, 0);
                timed_shots[i].object_handle = -1;
            }
        }
    }
}

// Turns a place towards the point where a shot from there would meet an object, at most by this angle (radians). BUG: it takes the sum of the way's
// parts for how far the object moves along it, so it only comes near.
void RS_timedShotAimAhead(R3Object *target, Transform *place, float shot_speed, float max_angle)
{
    Vec3 position;
    Vec3 way;
    Transform &transform = target->transform;

    int point = target->RS_chooseAimPoint(&place->position, 0);

    target->RS_getAimPoint(point, &position);
    way.RS_setDifference(position, place->position);

    float a = transform.speed * transform.speed - shot_speed * shot_speed;
    float b = 2.0f * (way.u.values[0] + way.u.values[1] + way.u.values[2]);
    float c = way.RS_lengthSquared();
    // the value under the root, then the root, then the result
    float time = b * b - 4.0f * a * c;

    if (time > 0.0f) {
        time = RS_sqrt(time);
        time = a >= 0.0f ? (time - b) / (2.0f * a) : (-b - time) / (2.0f * a);

        position.RS_addScaled(transform.rotation[2], time * transform.speed * 0.8f);
        RS_transformTurnTowards(place, &position, max_angle);
    }
}

// Forgets the shots that wait for a timer.
void RS_timedShotsInit()
{
    for (unsigned int i = 0; i < MAX_TIMED_SHOTS; i++)
        timed_shots[i].object_handle = -1;
}

void RS_timedShotsFree()
{
}
