// The classes OBJtree and OBJtreeAI.

class type_info;
#pragma implementation "OBJtree"
#pragma implementation "OBJtreeAI"

#include "ai/homing.h"
#include "audio/events.h"
#include "characters/character.h"
#include "collision/model_ray.h"
#include "common.h"
#include "effects/effect.h"
#include "globals.h"
#include "graphics/view.h"
#include "level_data/level_data.h"
#include "math_asm.h"
#include "models/model.h"
#include "objects/object.h"
#include "player/player.h"
#include "tiles/tile_map.h"
#include "vegetation/vegetation.h"

extern const Color tree_explosion_smoke_color; // of the smoke of an explosion
extern const Color tree_landing_dust_color; // of the dust where a tree lands

// Sets up a tree from its level data. Those with a number of their own there can be destroyed.
void OBJtreeAI::RS_initFromLevel(L3Dobject *l3d_obj)
{
    this->l3d_obj = l3d_obj;

    L3Dcommon *common = l3d_obj->RS_getCommon();
    L3Dtree *l3d_tree = static_cast<L3Dtree *>(this->l3d_obj);

    RS_l3dGetTransform(&RS_changeTransform(), l3d_obj);
    RS_applyTransform();
    RS_objectAddType(this, GRP_DRAW_IN_TGT_COMP);
    RS_objectAddType(this, GRP_AI_AVOID);
    if (common->vrml) {
        RS_objectSetModelByName(this, common->vrml, 0, 0);
        has_own_model = 1;
    } else {
        has_own_model = 0;
    }
    RS_modelInstanceUpdatePose(model_handle);

    is_placed = l3d_tree->is_placed ? 1 : 0;
    is_hit = 0;
    if (!is_placed) {
        RS_objectAddType(this, GRP_HARMLESS);
        tree_item = 0;
    } else {
        RS_objectAddType(this, GRP_DESTRUCTIBLE);
        tree_item = RS_collideAddObject(this);
        RS_objectFindRooms(this);
    }
    has_hit_player = 0;
}

// 0 to 4095.
inline float RS_rand12Bits() { return RS_randInt() & 0xfff; }

// The update of a tree that was hit. It explodes in many small explosions, or falls until it lies on something or hits a player, who then dies.
void OBJtreeAI::RS_update()
{
    if (is_placed)
        return;

    time -= frame_seconds;
    if (time > 0.0f) {
        alpha = time < 1.0f ? (unsigned char)RS_clamp(time * 255.0f, 0.0f, 255.0f) : 255;
        switch (state) {
        case TREE_EXPLODES:
            explosion_wait -= frame_seconds;
            if (explosion_wait <= 0.0f) {
                Vec3 velocity;
                Vec3 place;
                int more = 1;
                while (more) {
                    place.u.values[0] = RS_rand12Bits() * (1.5f / 4096.0f) + explosion_place.u.values[0] - 0.75f;
                    place.u.values[1] = RS_rand12Bits() * (1.5f / 4096.0f) + explosion_place.u.values[1] - 0.75f;
                    place.u.values[2] = RS_rand12Bits() * (1.5f / 4096.0f) + explosion_place.u.values[2] - 0.75f;
                    RS_fxSpawnExplo(-1, &place, 3.5f, 1.0f, 2.0f, 0.0f, 0.0f, 0, 1);
                    explosion_wait += 0.01f;
                    more = explosion_wait <= 0.0f;
                }
                velocity.RS_setScaled(y_vector, RS_randByte() * (0.1f / 255.0f));
                RS_fxSpawnSmokePuff(&place, 2.0f, 0.8f, 0.0f, 10.0f, 5.0f, 0.0f, 0.2f, 0.0f, 1, &tree_explosion_smoke_color, &velocity, 0);
            }
            explosion_place.u.values[1] += frame_seconds * 20.0f;
            break;
        case TREE_FALLS:
            if (!has_landed) {
                Quaternion turn;
                Matrix34 matrix;
                Vec3 up = transform.rotation[1];
                float old_angle = angle;
                int lands;

                angle += turn_speed * frame_seconds;
                if (angle > 135.0f) {
                    angle = 135.0f;
                    lands = 1;
                } else {
                    Vec3 new_up;
                    Vec3 way;
                    Vec3 start;
                    Vec3 end;
                    GroundHit hit;
                    unsigned int i;

                    const Vec3 &start_of_tree = transform.position;
                    RS_quatFromUnitAxisDeg(&turn, &axis, angle);
                    RS_vec3RotateByQuat(&new_up, &y_vector, &turn);
                    for (i = 1; i < 5; i++) {
                        float height = i * 6.0f;
                        float length;

                        end.RS_setAlong(start_of_tree, new_up, height);
                        start.RS_setAlong(start_of_tree, up, height);
                        way.RS_setDifference(end, start);
                        length = RS_vec3Normalize(&way);
                        if (length > 0.001f && RS_collideLine(&start, &way, length, 12, &hit, 0, 0, 0, 0))
                            break;
                    }
                    if (i != 5) {
                        int is_large;
                        const GroundHit *found = &hit;

                        way.RS_setDifference(found->position, start_of_tree);
                        RS_vec3Normalize(&way);
                        angle = RS_toDegrees(RS_acos(up.RS_dot(way))) + old_angle;
                        lands = 1;
                        if (RS_hitIsPlacedTree(found, &is_large)) {
                            if (is_large) {
                                Message message;

                                message.RS_setHit(-1, 0, -1, MESSAGE_CLOSE_HIT, 1, 0, &hit);
                                lands = 0;
                                RS_objectSendMessageByHandle(&message, hit.object_handle);
                            } else {
                                RS_eventPlayAtPlace(&transform, "tree_hits_tree");
                            }
                        }
                    } else {
                        lands = 0;
                    }
                }

                RS_quatFromUnitAxisDeg(&turn, &axis, angle);
                PSMTXQuat(matrix, &turn);
                RS_transformSetAxes(&RS_changeTransform(), matrix);

                if (lands) {
                    Vec3 velocity;
                    Vec3 place;
                    Vec3 center;
                    float height;

                    velocity.u.values[0] = velocity.u.values[2] = 0.0f;
                    velocity.u.values[1] = RS_randByte() * (1.4f / 255.0f);
                    height = 0.0f;
                    const Vec3 &trunk = transform.rotation[1];
                    for (unsigned int i = 0; i < 20; i++, height += 1.5f) {
                        center.RS_setAlong(transform.position, trunk, height);
                        place.u.values[0] = RS_rand12Bits() * (2.5f / 4096.0f) + center.u.values[0] - 1.25f;
                        place.u.values[1] = center.u.values[1] - RS_rand12Bits() * (0.5f / 4096.0f);
                        place.u.values[2] = RS_rand12Bits() * (2.5f / 4096.0f) + center.u.values[2] - 1.25f;
                        RS_fxSpawnSmokePuff(&place, 4.0f, 2.0f, 0.0f, 4.0f, 5.0f, 0.0f, 0.0f, 0.0f, 1, &tree_landing_dust_color, &velocity, 0);
                    }
                    RS_eventPlayAtPlace(&transform, "tree_hits_ground");
                    RS_eventTurnOffAtPlace(&transform, "tree_start_falling");
                    has_landed = 1;
                } else {
                    turn_speed += frame_seconds * 45.0f;
                }

                if (!has_hit_player) {
                    GroundHit hit;
                    Vec3 top;
                    int types[1];

                    RS_transformStraighten(&RS_changeTransform());
                    types[0] = GRP_PLAYER;
                    int is_hit = RS_collideSweep(&transform.position, &transform.rotation[1], this->height, 0.2f, RAY_OBJECTS, &hit, types, 1, 0, 0);
                    top.RS_setAlong(transform.position, transform.rotation[1], this->height);
                    if (is_hit) {
                        PLAYER *player = player_manager->RS_getPlayer(0);

                        if (player->is_on_foot == 1) {
                            Message message;

                            has_hit_player = 1;
                            message.RS_setHit(handle, 0, handle, MESSAGE_FLAK, falling_tree_damage, 0, &hit);
                            RS_objectSendMessage(&message, player->RS_getObject());
                        }
                    }
                }
            }
            break;
        }
    } else {
        RS_objectRemove(this);
    }
}

// Decides what a hit does to a tree: it explodes, or falls away from where the shot came from.
void OBJtreeAI::RS_onHit(int tree_number, float height, int kind, Message *message)
{
    is_hit = 1;
    this->tree_number = tree_number;
    this->height = height;
    if (!message->hit)
        kind = 0;

    switch (kind & 3) {
    case 0:
        state = TREE_EXPLODES;
        time = 1.5f;
        explosion_place = this->transform.position;
        explosion_wait = 0.0f;
        RS_eventPlayAtPlace(&this->transform, "tree_explo");
        break;
    case 1:
    case 2:
    case 3:
        {
            Vec3 direction;

            state = TREE_FALLS;
            time = 6.0f;
            direction.u.values[1] = 0.0f;
            if (!message->direction) {
                R3Object *sender = RS_handleToObject(message->sender_handle);

                if (sender) {
                    const Transform &transform = sender->transform;

                    direction.u.values[0] = message->hit->position.u.values[0] - transform.position.u.values[0];
                    direction.u.values[2] = message->hit->position.u.values[2] - transform.position.u.values[2];
                } else {
                    direction.u.values[0] = -message->hit->normal_2.u.values[0];
                    direction.u.values[2] = -message->hit->normal_2.u.values[2];
                }
            } else {
                direction.u.values[0] = message->direction->u.values[0];
                direction.u.values[2] = message->direction->u.values[2];
            }
            RS_vec3Cross(&axis, &y_vector, &direction);
            RS_vec3Normalize(&axis);
            has_landed = 0;
            angle = 0.0f;
            turn_speed = 0.0f;
            RS_eventTurnOnAtPlace(&this->transform, "tree_start_falling");
        }
        break;
    }
}

void OBJtree::RS_update()
{
}

void OBJtree::RS_showHit(Message *message)
{
    RS_hitPlaySound(message);
    RS_eventPlayFromHitAtObject(this, message, "VFX_defaultHit");
}

OBJtreeAI *OBJtreeAI::RS_create(int type)
{
    return new OBJtreeAI(type);
}

// A tree is removed from the level.
void OBJtreeAI::RS_delete()
{
    if (model_handle && has_own_model) {
        RS_modelInstanceRemove(model_handle);
        model_handle = 0;
    }
    if (l3d_obj->RS_isAdded())
        RS_l3dOnObjectRemoved(l3d_obj);
    delete this;
}

// Draws a tree that is an object of its own. One of the landscape's trees that was hit is still drawn as such, while it fades out.
void OBJtreeAI::RS_draw(int mode)
{
    if (!is_placed && is_hit) {
        Mtx43ToMtxScaled(&transform, matrix);
        RS_vegetationDrawTreeObject(mode, tree_number, matrix, alpha);
    } else {
        RS_objectDrawModel(*this, mode, model_handle);
    }
}

// Makes a tree that was hit: the landscape's own trees are only drawn, so one that falls or burns becomes an object of its own.
// Nothing happens if it is more than 400 away from every player.
void OBJtreeAI::RS_createFromHit(int tree_number, const Vec3 *position, float height, int kind, Message *message)
{
    if (RS_camerasGetNearestZoomedDistanceSquared(position) >= 400.0f * 400.0f)
        return;

    L3Dtree *l3d_obj = (L3Dtree *)RS_l3dAddOfClass(L3D_CLASS_TREE, 0);

    if (!l3d_obj)
        return;

    Transform transform;

    RS_transformReset(&transform);
    transform.position = *position;
    RS_recordPlaceAtObject(l3d_obj, &transform);
    l3d_obj->RS_getCommon()->vrml = 0;
    l3d_obj->is_placed = 0;

    OBJtreeAI *tree = new OBJtreeAI(GRP_AI);

    if (!tree) {
        RS_l3dOnObjectRemoved(l3d_obj);
        return;
    }
    tree->RS_initFromLevel(l3d_obj);
    tree->RS_onHit(tree_number, height, kind, message);
}
