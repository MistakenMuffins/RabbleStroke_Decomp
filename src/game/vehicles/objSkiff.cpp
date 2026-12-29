// The classes OBJskiffAI, OBJskiffRailGunner, OBJskiffRailGunnerAI and OBJmannedTripodGunWeapons.

class type_info;
#pragma implementation "OBJskiffAI"
#pragma implementation "OBJskiffRailGunner"
#pragma implementation "OBJmannedTripodGunWeapons"
#pragma implementation "OBJskiffRailGunnerAI"
#pragma implementation "OBJskiff"
#pragma implementation "OBJcraftAI"

#include "audio/events.h"
#include "characters/character.h"
#include "globals.h"
#include "objects/object.h"

extern const LaserParams skiff_rail_gunner_laser_params;
extern const SalvoShotParams skiff_rail_gunner_shot_params;
extern const float skiff_rail_gunner_aim_limit;
extern const NodeNames skiff_node_names;

// Updates the rail gun on a skiff for one frame. Once it is destroyed it plays its last animation, waits, fades out and is removed.
void OBJskiffRailGunnerAI::RS_update()
{
    if (is_object_destroyed) {
        if (destroyed_frame < 20.0f) {
            destroyed_frame += frame_seconds * 20.0f;
            if (destroyed_frame >= 20.0f) {
                destroyed_frame = 20.0f;
                remove_timer = -1.0f;
            }
            RS_simaSetPart(*this, 3, destroyed_frame);
        } else if (remove_timer >= 0.0f) {
            if (remove_timer != 0.0f) {
                remove_timer -= frame_seconds;
                if (remove_timer <= 0.0f)
                    remove_timer = 0.0f;
            } else {
                opacity -= frame_seconds * 256.0f;
                if (opacity <= 0.0f) {
                    RS_objectRemove(this);
                    return;
                }
                RS_modelInstanceSetOpacity(model_handle, (unsigned char)opacity);
            }
        }
    }
    OBJmannedTripodGun::RS_update();
    RS_weaponsUpdate(*this);
    RS_aiUpdate(frame_seconds);
    RS_modelInstanceUpdatePose(model_handle);
}

OBJskiffRailGunner::OBJskiffRailGunner(int type) : OBJmannedTripodGun(type)
{
}

int OBJskiffRailGunnerAI::RS_handleMessage(Message *message)
{
    RS_takeHit(message, 0);
}

template <> void Skiff::RS_update()
{
}

extern "C" {

void RS_skiffSetEngineEffect(Skiff *object, int is_on)
{
    if (is_on)
        RS_eventTurnOnAtObject(*object, "skiff_engine");
    else
        RS_eventTurnOffAtObject(*object, "skiff_engine");
}

}

// A skiff is made of wood.
template <> int Skiff::RS_answerSoundQuestion(int question, AUD::ServiceAnswer *answer)
{
    if (question == AUD::SOUND_QUESTION_MATERIAL) {
        answer->material = SOUND_MATERIAL_WOOD;
        return 1;
    }
    return R3Object::RS_answerSoundQuestion(question, answer);
}

// Updates a skiff for one frame, and takes along what stands on it.
void OBJskiffAI::RS_update()
{
    Vec3 old_place = transform.position;
    float old_heading = RS_transformGetHeading(&transform);

    OBJskiffAI__RS_updateCraftAI(this);
    StandOnBase::RS_carryObjects(&old_place, old_heading, &transform);
}

// Sets up its laser.
void OBJskiffRailGunner::RS_initWeapons(R3Object *owner)
{
    RS_setOwner(owner);
    RS_laserSalvoSetSettings(&laser, &skiff_rail_gunner_laser_params, &skiff_rail_gunner_shot_params, &skiff_rail_gunner_aim_limit);
}

// Releases its weapons, then does what all these turrets do.
void OBJskiffRailGunner::RS_delete()
{
    RS_weaponsRelease(*this);
    OBJmannedTripodGun::RS_delete();
}

// Updates the rail gun on a skiff and its weapon for one frame.
void OBJskiffRailGunner::RS_update()
{
    OBJmannedTripodGun::RS_update();
    RS_weaponsUpdate(*this);
}

void OBJskiffRailGunner::RS_playWeaponSound(int weapon, void *sound_object, int)
{
    RS_eventPlayAtPlace(sound_object, "barge_gunner_laser");
}

extern "C" {

int RS_skiffrailgunnerDestroyed(OBJskiffRailGunner *object, Message *message)
{
    RS_eventPlayFromHitAtObject(object, message, "VFX_skiffrailgunnerXplo");
    RS_eventPlayFromHitAtObject(object, message, "stormtrooper_die");
    return 1;
}

}

void OBJskiffRailGunnerAI::RS_delete()
{
    RS_weaponsRelease(*this);
    OBJmannedTripodGun::RS_delete();
    delete this;
}

// Sets up the rail gun on a skiff, with the one who fires it, from the level data.
void OBJskiffRailGunnerAI::RS_initFromLevel(L3Dobject *l3d_obj)
{
    OBJmannedTripodGun::RS_init();
    RS_initWeapons(this);
    RS_objectClearDrawFlags(this, SHADOW_ON | SHADOW_FAR_DETAIL, 0);
    RS_aiInit(l3d_obj, AI_SETS_ALL, 0);
    RS_turretSetNodes(*this, 0, -1);
    pitch_factor = -1.0f;
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
    destroyed_frame = 0.0f;
    remove_timer = 0.0f;
    opacity = 255.0f;
}

// The gun is destroyed. Returns whether it stays in the level: not where Global_800A0908::has_no_landscape is set, but then the effects of that
// start.
int OBJskiffRailGunnerAI::RS_destroyObject(Message *message)
{
    AI &ai = *this;

    if (current_game->has_no_landscape) {
        ai.object->RS_destroyed(message);
        return 0;
    }
    return 1;
}

template <> void Skiff::RS_init()
{
    OBJcraft::RS_init();
    node_names = &skiff_node_names;
    RS_objectAddType(this, GRP_WALKABLE);
    RS_objectClearDrawFlags(this, SHADOW_FAR_DETAIL | SHADOW_ONLY_ON_GROUND, 0);
    RS_objectAddDrawFlags(this, SHADOW_LARGE_PICTURE | SHADOW_HAS_BACK | SHADOW_IS_BLURRED, 0);
    object_flags |= OBJECT_NO_LOCK_ON;
    RS_setSoundOn(1);
}

template <> void Skiff::RS_free()
{
    RS_setSoundOn(0);
    OBJcraft::RS_free();
}
