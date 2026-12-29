// The classes PLAYERclsnHandler, PLAYERclsnHandlerActor, PLAYERclsnHandlerWalker and PLAYERclsnHandlerSpeeder.

class type_info;
#pragma implementation "PLAYERclsnHandler"
#pragma implementation "PLAYERclsnHandlerActor"
#pragma implementation "PLAYERclsnHandlerWalker"
#pragma implementation "PLAYERclsnHandlerSpeeder"

#include "characters/character.h"
#include "collision/clsn.h"
#include "collision/model_ray.h"
#include "models/model.h"
#include "objects/object.h"
#include "objects/object_search.h"
#include "objects/object_table.h"
#include "physics/physics.h"
#include "player/player.h"
#include "vehicles/speeder_bike.h"

// The shape of a player on foot: two balls above each other, as wide as half of his model's size.
void PLAYERclsnHandlerActor::RS_setObject(int new_handle)
{
    object_handle = new_handle;
    int model = RS_handleResolve(new_handle)->model_handle;

    shape.RS_reset();

    ClsnShape ball;
    Sphere sphere;

    RS_modelInstanceGetLocalSphere(model, &sphere);

    float radius = sphere.radius * 0.5f - 0.15;

    sphere.center.u.values[0] = sphere.center.u.values[2] = 0.0f;
    sphere.center.u.values[1] = radius + 0.35f;
    ball.RS_setAtPlace(sphere.center, radius);
    shapes.RS_add(ball);
    sphere.center.u.values[1] += radius + 0.05f;
    ball.RS_setAtPlace(sphere.center, radius);
    shapes.RS_add(ball);
    model_ball_scale = 1.1f;
}

// While a player on foot hangs on a rope or falls, he also goes through the object that the rope belongs to.
void PLAYERclsnHandlerActor::RS_listHiddenObjects()
{
    CLSNhandler::RS_listHiddenObjects();

    PLAYERactor *actor = dynamic_cast<PLAYERactor *>(player);

    if (actor && (actor->RS_getActorState() == ACTOR_CLIMBS || actor->RS_getActorState() == ACTOR_FALLS)
        && actor->RS_getRopePointConst()->object_handle != NO_HANDLE && RS_tagPointIsValid(actor->RS_getRopePointConst()))
        clsn_hidden_handles[clsn_hidden_handle_count++] = actor->RS_getRopePointConst()->object_handle;
}

// The shape of a walker: two balls above each other for the AT-ST, one for any other (the AT-PT). They are placed by the size of its model.
void PLAYERclsnHandlerWalker::RS_setObject(int new_handle)
{
    object_handle = new_handle;
    int model = RS_handleResolve(new_handle)->model_handle;

    shape.RS_reset();

    ClsnShape ball;
    Sphere sphere;
    float radius;

    RS_modelInstanceGetLocalSphere(model, &sphere);
    if (player->type == PLAYER::PLAYER_TYPE_ATST) {
        radius = sphere.radius * 0.25f;

        sphere.center.u.values[0] = sphere.center.u.values[2] = 0.0f;
        sphere.center.u.values[1] = radius + radius * 0.8f;
        ball.RS_setAtPlace(sphere.center, radius);
        shapes.RS_add(ball);
        sphere.center.u.values[1] += radius;
        ball.RS_setAtPlace(sphere.center, radius);
        shapes.RS_add(ball);
        model_ball_scale = 1.1f;
    } else {
        radius = sphere.radius * 0.55f;

        sphere.center.u.values[0] = sphere.center.u.values[2] = 0.0f;
        sphere.center.u.values[1] = radius + radius * 0.75f;
        ball.RS_setAtPlace(sphere.center, radius);
        shapes.RS_add(ball);
        model_ball_scale = 1.1f;
    }
}

// Whether what a walker has hit does not stop it: also characters of its own side, which the next search does not find any more.
int PLAYERclsnHandlerWalker::RS_passesThroughHit(const GroundHit *hit, int hides_any)
{
    if (CLSNhandler::RS_passesThroughHit(hit, 0))
        return 1;
    if (!hit->kind) {
        if (hit->object_handle == NO_HANDLE)
            return 0;

        R3Object *object = RS_handleToObject(hit->object_handle);

        if (object) {
            int is_hidden = hides_any;

            if (!is_hidden) {
                int side = object->affiliation;

                if (side == player->RS_getObject()->affiliation && dynamic_cast<OBJcharacter *>(object))
                    is_hidden = 1;
            }
            if (is_hidden && clsn_hidden_handle_count < MOST_HIDDEN_HANDLES - 1) {
                clsn_hidden_handles[clsn_hidden_handle_count++] = hit->object_handle;
                return 1;
            }
        }
    }
    return 0;
}

// The same as for others, but a speeder bike pushes him straight away from its middle, and not up or down.
int PLAYERclsnHandlerSpeeder::RS_sweepBall(const Vec3 &start, float radius, const Vec3 &direction, float length, GroundHit *hit)
{
    int has_hit = CLSNhandler::RS_sweepBall(start, radius, direction, length, hit);

    if (has_hit && RS_hitIsObject(hit)) {
        WObject *object = RS_handleResolve(hit->object_handle);

        if (object && dynamic_cast<OBJspeederBike *>(object)) {
            Vec3 way;
            Vec3 normal;

            way.RS_setDifference(player->RS_getTransform()->position, object->transform.position);
            if (!RS_isNear(way, zero_vector)) {
                RS_vec3Normalize(&way);
                normal = way;
            } else {
                normal = object->transform.rotation[0];
            }
            if (!RS_isNear(RS_abs(normal.u.values[1]), 1.0f)) {
                normal.u.values[1] = 0.0f;
                RS_vec3Normalize(&normal);
            }
            hit->RS_setNormal(normal);
        }
    }
    return has_hit;
}

// Adds a ball around each of these nodes of the object's model to the shape of a player on foot.
void PLAYERclsnHandlerActor::RS_addNodeBalls(const ClsnNode *nodes)
{
    CLSNhandler::RS_addNodeBalls(nodes);
}

// Gives a player on foot the shape of these balls.
void PLAYERclsnHandlerActor::RS_setBalls(const Sphere &first, const Sphere *others, unsigned int other_count)
{
    CLSNhandler::RS_setBalls(first, others, other_count);
}

// Adds a ball around each of these nodes of the object's model to the shape of a player's walker.
void PLAYERclsnHandlerWalker::RS_addNodeBalls(const ClsnNode *nodes)
{
    CLSNhandler::RS_addNodeBalls(nodes);
}

// Gives a player's walker the shape of these balls.
void PLAYERclsnHandlerWalker::RS_setBalls(const Sphere &first, const Sphere *others, unsigned int other_count)
{
    CLSNhandler::RS_setBalls(first, others, other_count);
}

// Lets the walker of a player go through an object from now on. Returns 0 if there are too many.
int PLAYERclsnHandlerWalker::RS_ignoreObject(int object_handle)
{
    return CLSNhandler::RS_ignoreObject(object_handle);
}

// Finds out what a shape hits that moves along with the speeder of a player.
int PLAYERclsnHandlerSpeeder::RS_sweepShape(const ClsnShape *shape, const Vec3 *way, GroundHit *hit)
{
    return CLSNhandler::RS_sweepShape(shape, way, hit);
}

PLAYERclsnHandler::PLAYERclsnHandler(int shape_count) : CLSNhandler(shape_count)
{
    player = 0;
}

PLAYERclsnHandler::~PLAYERclsnHandler()
{
}

// Sets the CLSNhandler of a player up: it takes the shape of his object, and he does not collide with that and with those of the type GRP_DESTRUCTIBLE.
void PLAYERclsnHandler::RS_initForPlayer(PLAYER *new_player)
{
    CLSNhandler::RS_init();
    player = new_player;
    object_handle = new_player->RS_getObject()->handle;
    RS_setObject(new_player->RS_getObject()->handle);
    RS_hideObject(new_player->RS_getObject()->handle);
    RS_addHitType(GRP_DESTRUCTIBLE);
    flags = RAY_USUAL;
}

// Lists the objects that he goes through: only those that any other object goes through too.
void PLAYERclsnHandler::RS_listHiddenObjects()
{
    CLSNhandler::RS_listHiddenObjects();
}

// Before the player moves: takes the flag for collisions with objects away while has_no_collision is on, and sets it again after that.
void PLAYERclsnHandler::RS_updateFlags()
{
    const PLAYERinfo &info = player_manager->entries[player->player];

    if (info.has_no_collision) {
        if (flags & RAY_OBJECTS)
            flags &= ~RAY_OBJECTS;
    } else {
        if (!(flags & RAY_OBJECTS))
            flags |= RAY_OBJECTS;
    }
}

// The player finds out that he has run into something, and says whether that stops him.
int PLAYERclsnHandler::RS_onHit(const Vec3 *velocity, const GroundHit *hit, int is_stuck)
{
    return player->RS_handleCollision(*velocity, hit, is_stuck);
}

PLAYERclsnHandlerActor::PLAYERclsnHandlerActor(int shape_count) : PLAYERclsnHandler(shape_count)
{
    tries_whole_ball = 0;
}

int PLAYERclsnHandlerActor::RS_onStuck(Vec3 *velocity, const GroundHit *)
{
    velocity->RS_clear();
    return 1;
}

// He goes on.
int PLAYERclsnHandlerActor::RS_onTurnBack(Vec3 *, const GroundHit *)
{
    return 0;
}

int PLAYERclsnHandlerActor::RS_onBadHit(Vec3 *velocity, const GroundHit *)
{
    velocity->RS_clear();
    return 1;
}

PLAYERclsnHandlerWalker::PLAYERclsnHandlerWalker(int shape_count) : PLAYERclsnHandler(shape_count)
{
    tries_whole_ball = 0;
}

// Lists the objects that he goes through: only those that any other object goes through too.
void PLAYERclsnHandlerWalker::RS_listHiddenObjects()
{
    CLSNhandler::RS_listHiddenObjects();
}

int PLAYERclsnHandlerWalker::RS_onStuck(Vec3 *velocity, const GroundHit *)
{
    velocity->RS_clear();
    return 1;
}

int PLAYERclsnHandlerWalker::RS_onTurnBack(Vec3 *velocity, const GroundHit *)
{
    velocity->RS_clear();
    return 1;
}

int PLAYERclsnHandlerWalker::RS_onBadHit(Vec3 *velocity, const GroundHit *)
{
    velocity->RS_clear();
    return 1;
}

PLAYERclsnHandlerSpeeder::PLAYERclsnHandlerSpeeder(int shape_count) : PLAYERclsnHandler(shape_count)
{
    chaser_handle = -1;
    rammer_handle = -1;
}

int PLAYERclsnHandlerSpeeder::RS_onStuck(Vec3 *velocity, const GroundHit *)
{
    velocity->RS_clear();
    return 1;
}

// The player would have to turn back: that stops him, but not if it is another speeder bike.
int PLAYERclsnHandlerSpeeder::RS_onTurnBack(Vec3 *velocity, const GroundHit *hit)
{
    if (RS_hitIsObject(hit)) {
        WObject *object = RS_handleResolve(hit->object_handle);

        if (object && dynamic_cast<OBJspeederBike *>(object))
            return 0;
    }
    velocity->RS_clear();
    RS_onHit(velocity, hit, 1);
    return 1;
}

int PLAYERclsnHandlerSpeeder::RS_onBadHit(Vec3 *velocity, const GroundHit *)
{
    velocity->RS_clear();
    return 1;
}

// Lists the objects that he goes through: also two more, as long as they have any health.
void PLAYERclsnHandlerSpeeder::RS_listHiddenObjects()
{
    CLSNhandler::RS_listHiddenObjects();
    if (chaser_handle != NO_HANDLE) {
        R3Object *object = RS_handleToObject(chaser_handle);

        if (object && object->health > 0)
            clsn_hidden_handles[clsn_hidden_handle_count++] = chaser_handle;
    }
    if (clsn_hidden_handle_count < MOST_HIDDEN_HANDLES - 1 && rammer_handle != NO_HANDLE) {
        R3Object *object = RS_handleToObject(rammer_handle);

        if (object && object->health > 0)
            clsn_hidden_handles[clsn_hidden_handle_count++] = rammer_handle;
    }
}
