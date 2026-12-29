// The class OBJqueequayCharacter.

class type_info;
#pragma implementation "OBJqueequayCharacter"
#pragma implementation "R3instCallback"
#pragma implementation "OBJtrooperCharacter"

#include "audio/events.h"
#include "characters/character.h"
#include "globals.h"

template struct OBJtrooperCharacter<WPNgenericTrooper, OBJcharacterType1>;
template struct OBJqueequayCharacter<TrooperCharacter>;

// Sets up a Queequay as all troopers. He has no cloth yet: the callback for a new model makes it (RS_onModelChanged).
template <> void OBJqueequayCharacter<TrooperCharacter>::RS_init()
{
    OBJtrooperCharacter__RS_init(this);
    picture_kind = BLOKE_STORMTROOPER;
    cloth = 0;

    R3instCallback &callback = RS_getCallback();
    RS_objectAddCallback(this, &callback);
}

// Removes the cloth of a Queequay.
template <> void OBJqueequayCharacter<TrooperCharacter>::RS_freeCloth()
{
    if (cloth) {
        delete cloth;
        cloth = 0;
    }
}

// Frees what all troopers have, then removes his cloth.
template <> void OBJqueequayCharacter<TrooperCharacter>::RS_free()
{
    OBJtrooperCharacter__RS_free(this);
    RS_freeCloth();
}

// Makes the cloth of a Queequay. It doesn't touch the ground, and doesn't look at how he moves.
template <> void OBJqueequayCharacter<TrooperCharacter>::RS_makeCloth()
{
    cloth = CLOTHmanager::RS_create(this);
    cloth->RS_setGroundEnabled(0);
    cloth->RS_setFollowsObject(0);
}

// A Queequay has another model now: makes his cloth again.
template <> void OBJqueequayCharacter<TrooperCharacter>::RS_onModelChanged()
{
    RS_freeCloth();
    RS_makeCloth();
}

// Lets the cloth of a Queequay hang as it does at first (CLOTHmanager::RS_reset).
template <> void OBJqueequayCharacter<TrooperCharacter>::RS_resetCloth()
{
    if (cloth)
        cloth->RS_reset();
}

// Updates a Queequay for one frame: the version of all troopers, then his cloth.
template <> void OBJqueequayCharacter<TrooperCharacter>::RS_update()
{
    OBJtrooperCharacter__RS_update(this);
    if (cloth)
        cloth->RS_update(frame_seconds);
}

// The cloth that a Queequay wears, or 0.
template <> CLOTHmanager *OBJqueequayCharacter<TrooperCharacter>::RS_getCloth()
{
    return cloth;
}

template <> CLOTHmanager *OBJqueequayCharacter<TrooperCharacter>::RS_getClothConst()
{
    return cloth;
}

template <> void OBJqueequayCharacter<TrooperCharacter>::RS_playWeaponSound(int weapon, void *sound_object, int)
{
    RS_eventPlayAtPlace(sound_object, "barge_gunner_laser");
}

template <> int OBJqueequayCharacter<TrooperCharacter>::RS_destroyed(Message *message)
{
    RS_eventPlayFromHitAtObject(this, message, "stormtrooper_die");
    return 1;
}
