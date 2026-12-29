#ifndef FRONTEND_OBJECT_H
#define FRONTEND_OBJECT_H

// What the models of the menus (frontend.h) share.

#include "menus/frontend.h"
#include "models/model.h"
#include "player/player.h"

using namespace FrontendCoreImpl; // the numbers of the models and the functions for them are in there

extern "C" {

// Gives it a model, with track_count and flags as for RS_objectSetModelByName. Returns whether it has one.
int RS_frontendWireframeSetModel(OBJfrontendWireframeModel *model, const char *name, int track_count, int flags);
extern const char *medal_model_names[MEDAL_MODEL_COUNT + 1]; // the names of the medals and of the helmet
extern const char *frontend_model_names[FRONTEND_MODEL_COUNT]; // the names of the models of the background, by their numbers; the next three also
extern const NodeNames *frontend_model_node_names[FRONTEND_MODEL_COUNT]; // the names of their nodes, for R3Object::node_names
extern AnimClip *frontend_model_clips[FRONTEND_MODEL_COUNT]; // their animations, or 0
extern AnimRange frontend_model_clip_ranges[FRONTEND_MODEL_COUNT]; // which part of that they play
extern const char *const craft_wire_model_names[PLAYER::PLAYER_TYPE_LAND_SPEEDER]; // the names of the crafts' models of lines

}

// OBJfrontendWireframeModel::state.
enum {
    WIREFRAME_HIDDEN = 0,
    WIREFRAME_SHOWN = 1,
    WIREFRAME_LEAVES = 2 // its page ends: it is still drawn until RS_frontendWireframeFinishHiding is called
};

// Whether this one of the two pages of the main menu is set up now.
inline int RS_isPageSetUp(int page)
{
    return page == frontend_level->RS_getSet();
}

// Gives it another model, hidden at first. In OBJfrontendMedal and OBJfrontendHelmet as well.
inline void OBJfrontend::RS_setModel(unsigned char new_number)
{
    number = new_number;
    RS_transformReset(&RS_changeTransform());
    RS_applyTransform();
    RS_objectSetModelByName(this, RS_getModelNames()[number], 0, INSTANCE_NO_EXTRA);
    RS_objectAddType(this, GRP_HARMLESS);
    hidden = -1;
    light_set = 1;
}

// Draws it in the light of its set, if it has one of its own; also for the helmet. Those with GRP_FX_POST_ORTHOGONAL_RENDER are only drawn with mode
// 3, when the main menu draws its flat pictures.
inline void OBJfrontend::RS_drawInLight(int mode)
{
    if (hidden == -1)
        return;
    if (RS_objectHasType(this, GRP_FX_POST_ORTHOGONAL_RENDER)) {
        if (mode == 3)
            RS_modelInstanceDraw(model_handle, 0, 0, matrix, 0, 0.0f, 0);
    } else {
        if (light_set != 1)
            RS_lightSetUse(light_set);
        RS_objectDrawModel(*this, mode, model_handle);
        if (light_set != 1)
            RS_lightSetUse(1);
    }
}

#endif
