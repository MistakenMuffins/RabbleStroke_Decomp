// The class FElevelSelectPilot.

class type_info;
#pragma implementation "FElevelSelectPilot"

#include "globals.h"
#include "menus/level_select.h"

// Puts 16 pilots into the briefing room, one for each of their animations. There are four models, which take turns; the first is chosen at random.
void RS_levelSelectPilotsInit(FElevelSelectFade *)
{
    int i = 0;
    int model = RS_randInt() % 4;

    for (; i < 16; i++) {
        FElevelSelectPilot *pilot = new FElevelSelectPilot(15);

        pilot->RS_init(model, i);
        model = (model + 1) % 4;
    }
}

// Called when the menu with the levels ends, but does nothing: the pilots are removed as all other objects are.
void RS_levelSelectPilotsFree(FElevelSelectFade *)
{
}

// Called for each frame of the menu with the levels, but does nothing: each pilot has an update of its own.
void RS_levelSelectPilotsUpdate(FElevelSelectFade *, float)
{
}

// Removes a pilot from the briefing room, where the levels are chosen.
void FElevelSelectPilot::RS_delete()
{
    RS_gameObjSetModel(this, 0);
    delete this;
}

// Sets up a pilot in the briefing room. model: one of briefing_pilot_model_names; animation: 0 to 15 for "pilot_01_an" to "pilot_16_an".
void FElevelSelectPilot::RS_init(int model, int animation)
{
    char name[256];

    RS_transformReset(&RS_changeTransform());
    RS_objectAddType(this, GRP_HARMLESS);
    RS_objectAddType(this, GRP_DRAW_NOT_IN_TGT_COMP);
    RS_objectSetModelByName(this, briefing_pilot_model_names[model], 0, 1);
    sprintf(name, "pilot_%02ld_an", animation + 1);

    // RS_textureFind finds loaded files of every kind.
    PilotAnimationFile *file = (PilotAnimationFile *)RS_textureFind(name, 0);
    SIMAhandler &handler = *this;

    RS_simaSetAnimation(handler, (AnimClip *)&file->bytes[file->animation_offset]);
    RS_simaSetFrame(handler, frame_now = handler.first_frame);
    RS_applyTransform();
}

// Updates a pilot in the briefing room for one frame: its animation goes on, 24 pictures a second, and starts again at the end.
void FElevelSelectPilot::RS_update()
{
    SIMAhandler &handler = *this;

    frame_now += 24.0f * frame_seconds;
    if (frame_now >= handler.last_frame)
        frame_now = frame_now - handler.last_frame + handler.first_frame;
    RS_modelInstanceForgetSphere(model_handle);
    RS_simaSetFrame(handler, frame_now);
    RS_simaUpdateModel(handler);
}
