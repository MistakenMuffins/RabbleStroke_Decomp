// The classes OBJfrontend, OBJfrontendAnim, OBJfrontendMedal, OBJfrontendWireframeModel and OBJfrontendHelmet.

class type_info;
#pragma implementation "OBJfrontend"
#pragma implementation "OBJfrontendAnim"
#pragma implementation "OBJfrontendMedal"
#pragma implementation "OBJfrontendWireframeModel"
#pragma implementation "OBJfrontendHelmet"

#include "globals.h"
#include "graphics/view.h"
#include "math_asm.h"
#include "menus/frontend.h"
#include "menus/frontend_object.h"
#include "objects/object.h"
#include "shading/light_set.h"
#include "stdlib.h"

// Gives the object a model of the main menu's background, hidden at first. Its animation is the file with the model's name and "_an", if there is one.
void OBJfrontendAnim::RS_init(unsigned char number)
{
    node_names = frontend_model_node_names[number];
    RS_setModel(number);

    RS_changeTransform().position.u.values[2] = this->number <= FRONTEND_MODEL_LAST_BACKGROUND ? -6000.0f : -1000.0f;
    RS_applyTransform();

    char name[256];

    sprintf(name, "%s_an", frontend_model_names[this->number]);
    frontend_model_clips[this->number] = (AnimClip *)RS_textureFind(name, 0); // it finds any file in memory
    if (frontend_model_clips[this->number]) {
        RS_modelInstancePrepareClip(model_handle, frontend_model_clips[this->number], &frontend_model_clip_ranges[this->number]);
        RS_modelInstanceStartClip(model_handle, &frontend_model_clip_ranges[this->number], 0);
    } else {
        frontend_model_clip_ranges[this->number].last_frame = 1.0f;
    }

    frame = 0.0f;
    target_frame = 0.0f;
    RS_modelInstanceSetTrackFrame(model_handle, 0, 0.0f);
    RS_modelInstanceUpdatePose(model_handle);

    if (number <= FRONTEND_MODEL_LAST_BACKGROUND)
        RS_objectAddType(this, GRP_FX_POST_ORTHOGONAL_RENDER2);
    else if (number != FRONTEND_MODEL_VERSUS)
        RS_objectAddType(this, GRP_FX_POST_ORTHOGONAL_RENDER);
    set = 127; // no page
    plays_whole = 0;
}

// Plays the animation of a model of the background, 24 frames per second, forwards or backwards to where it has to go. At its start the model is hidden.
void OBJfrontendAnim::RS_update()
{
    if (frame != target_frame) {
        if (frame < target_frame) {
            frame += frame_seconds * 24.0f;
            if (frame > target_frame)
                frame = target_frame;
        } else {
            frame -= frame_seconds * 24.0f;
            if (frame < target_frame)
                frame = target_frame;
        }
        if (frontend_model_clips[number]) {
            RS_modelInstanceSetTrackFrame(model_handle, 0, frame);
            RS_modelInstanceUpdatePose(model_handle);
        }
        if (frame == 0.0f)
            hidden = -1;
        else
            hidden = 0;
    }
    if (number <= FRONTEND_MODEL_LAST_BACKGROUND)
        RS_modelInstanceSetRgb(model_handle, 128, 128, 128);
}

// Draws a model of the background, if its page is set up, with an ambient light of half the brightness. Those that belong to the flat pictures
// of the menu are drawn at once: first their usual meshes, then those that are transparent. The model of the page where a level is
// chosen isn't drawn here.
void OBJfrontendAnim::RS_draw(int mode)
{
    if (RS_isPageSetUp(set) && hidden != -1 && number != FRONTEND_MODEL_LEVEL_SELECT) {
        Mtx43ToMtxScaled(&transform, matrix);

        LightColor color = {127, 127, 127, 0};
        LightColor old_color = current_light_set->ambient_color;

        RS_lightSetSetAmbientColor(1, &color);
        if (RS_objectHasType(this, GRP_FX_POST_ORTHOGONAL_RENDER) || RS_objectHasType(this, GRP_FX_POST_ORTHOGONAL_RENDER2)) {
            RS_modelInstanceDraw(model_handle, 0, 0, matrix, INSTANCE_FLAG_AT_ONCE, 0.0f, 0);
            RS_modelInstanceDraw(model_handle, 1, 0, matrix, INSTANCE_FLAG_AT_ONCE, 0.0f, 0);
        } else {
            RS_objectDrawModel(*this, mode, model_handle);
        }
        RS_lightSetSetAmbientColor(1, &old_color);
    }
}

// Lets a medal swing slowly. It grows to its full size, fast at first, or shrinks until it is gone.
void OBJfrontendMedal::RS_update()
{
    if (hidden != -1) {
        float time = RS_frontendGetTime();
        Transform &transform = this->transform;
        Matrix34 turn;

        RS_mtxFromRotZ(turn, cosf(time * 0.1f) * cosf(time * 0.35f) * 1.2f);
        RS_mtxRotY(turn, cosf(time * 0.2f) * cosf(time * 0.25f) * 15.2f);
        RS_transformFromMtxWithSpeed(&RS_changeTransform(), turn);

        // UNUSED: a direction that goes around.
        Vec3 direction = VEC3(0.0f, -1.0f, 0.0f);

        direction.u.values[0] = sinf(time * 1.2f);
        direction.u.values[1] = -0.4f;
        direction.u.values[2] = cosf(time * 1.2f);
        RS_vec3Normalize(&direction);

        if (is_growing) {
            if (size < 1.0f) {
                size += frame_seconds * RS_maxPlain((1.0f - size) * 4.0f, 0.03f);
                if (size > 1.0f)
                    size = 1.0f;
            }
        } else {
            if (size > 0.0f)
                size -= frame_seconds * 2.0f;
            if (size <= 0.0f) {
                size = 0.0f;
                hidden = -1;
            }
        }
        transform.scale = size;
        transform.position.u.values[2] = number == MEDAL_MODEL_NONE ? -36.5f : -58.5f;
    }
}

// Sets up the pilot's helmet in the light of this set, at its place on the page, small and hidden at first.
void OBJfrontendHelmet::RS_init(unsigned char light_set)
{
    RS_setModel(HELMET_MODEL);
    this->light_set = light_set;

    Transform &transform = RS_changeTransform();

    transform.position.u.values[0] = 20.0f;
    transform.position.u.values[1] = -2.4f;
    transform.position.u.values[2] = -155.0f;
    transform.scale = 0.0f;
    target_scale = 0.0f;
    RS_applyTransform();
    RS_objectAddType(this, GRP_DRAW_NOT_IN_TGT_COMP);
}

// Lets the helmet grow or shrink to the size that it has to have, and swing slowly. When it has shrunk to nothing, it is hidden.
void OBJfrontendHelmet::RS_update()
{
    Transform &transform = RS_changeTransform();

    if (transform.scale < target_scale) {
        transform.scale += frame_seconds * 4.0f;
        if (transform.scale > target_scale)
            transform.scale = target_scale;
    } else if (transform.scale > target_scale) {
        transform.scale -= frame_seconds * 4.0f;
        if (transform.scale < target_scale)
            transform.scale = target_scale;
        if (transform.scale == 0.0f)
            hidden = -1;
    }

    if (hidden == 0) {
        float time = RS_frontendGetTime();
        Matrix34 turn;

        RS_mtxFromRotZ(turn, cosf(time * 0.1f) * cosf(time * 0.35f) * 1.2f);
        RS_mtxRotY(turn, cosf(time * 0.2f) * cosf(time * 0.25f) * 15.2f);
        RS_transformSetAxes(&transform, turn);
    }
    RS_applyTransform();
}

// Lets go of what the object holds in model_handle, then deletes the object.
void OBJfrontend::RS_delete()
{
    if (model_handle != 0) {
        RS_modelInstanceRemove(model_handle);
        model_handle = 0;
    }
    delete this;
}

// Gives the object the model of a medal, or whatever else RS_getModelNames has the name of, hidden at first. The helmet, the medals and the
// background have their own versions.
void OBJfrontend::RS_init(unsigned char number)
{
    RS_setModel(number);
}

// The names of the models that OBJfrontend can show: the medals and the helmet.
const char **OBJfrontend::RS_getModelNames()
{
    return medal_model_names;
}

// Draws a medal in the light of its set.
void OBJfrontend::RS_draw(int mode)
{
    RS_drawInLight(mode);
}

OBJfrontendAnim *OBJfrontendAnim::RS_create(int type)
{
    return new OBJfrontendAnim(type);
}

// The names of the models of the main menu's background.
const char **OBJfrontendAnim::RS_getModelNames()
{
    return frontend_model_names;
}

// How far the animation of a model of the background goes. The one with the kinds of level for two players stops earlier while they can be chosen.
float RS_frontendAnimGetLastFrame(const OBJfrontendAnim *model)
{
    if (model->number != FRONTEND_MODEL_VERSUS_KINDS)
        return frontend_model_clip_ranges[model->number].last_frame;
    if (!model->plays_whole)
        return 14.0f;
    return frontend_model_clip_ranges[FRONTEND_MODEL_VERSUS_KINDS].last_frame;
}

// Where a part of a model of the background is on the screen, for the texts and pictures that move with it: in pixels from the upper left corner.
void RS_frontendAnimGetPartMatrix(OBJfrontendAnim *model, int part, Matrix34 matrix)
{
    Matrix34 place;

    Mtx43ToMtxScaled(&model->transform, place);
    RS_modelInstanceGetPartMatrix(matrix, model->model_handle, place, part);
    RS_screenGet(); // UNUSED: its result. The menus have 640 x 480, whatever the mode is

    float width = 640.0f;
    float height = 480.0f;

    matrix[0][3] = width * 0.5f + matrix[0][3];
    matrix[1][3] = height * 0.5f - matrix[1][3];
    matrix[2][3] = -100.0f;
}

OBJfrontendMedal *OBJfrontendMedal::RS_create(int type)
{
    return new OBJfrontendMedal(type);
}

// Gives the object the model of another medal, in the light of this set, small and hidden at first.
void OBJfrontendMedal::RS_initWithLight(unsigned char number, unsigned char light_set)
{
    RS_setModel(number);
    is_growing = 0;
    size = 0.0f;
    RS_objectAddType(this, GRP_DRAW_NOT_IN_TGT_COMP);
    this->light_set = light_set;
}

// A medal appears: from now on it grows.
void RS_frontendMedalShow(OBJfrontendMedal *medal)
{
    medal->is_growing = 1;
    medal->hidden = 0;
}

// A medal goes away: from now on it shrinks.
void RS_frontendMedalHide(OBJfrontendMedal *medal)
{
    medal->is_growing = 0;
}

OBJfrontendWireframeModel *OBJfrontendWireframeModel::RS_create(int type)
{
    return new OBJfrontendWireframeModel(type);
}

// Lets go of what the object holds in model_handle, then deletes the object.
void OBJfrontendWireframeModel::RS_delete()
{
    if (model_handle != 0) {
        RS_modelInstanceRemove(model_handle);
        model_handle = 0;
    }
    delete this;
}

// Sets up a craft of lines: it turns around the y axis, is a little inclined, and isn't shown yet.
void OBJfrontendWireframeModel::RS_init()
{
    player_type = PLAYER::PLAYER_TYPE_XWING;
    state = WIREFRAME_HIDDEN;

    Transform &transform = RS_changeTransform();

    RS_transformReset(&transform);
    RS_transformRotateAxisDeg(&transform, &z_vector, -30.0f);
    RS_applyTransform();
    RS_frontendWireframeSetCraft(this, PLAYER::PLAYER_TYPE_XWING);
    RS_objectAddType(this, GRP_HARMLESS);
    RS_objectAddType(this, GRP_DRAW_IN_TGT_COMP);
    RS_objectAddType(this, GRP_TARGET_CLASS_REBEL_TROOPER);
    RS_objectAddDrawFlags(this, 0, DRAW_LATE);
    y_turn_speed = 40.0f;
    x_turn_speed = 0.0f;
}

// Turns a craft of lines, if it is shown, and gives it its size.
void OBJfrontendWireframeModel::RS_update()
{
    if (state != WIREFRAME_HIDDEN) {
        Transform &transform = RS_changeTransform();

        RS_transformRotateAxisDeg(&transform, &x_vector, x_turn_speed * frame_seconds);
        RS_transformRotateAxisDeg(&transform, &y_vector, y_turn_speed * frame_seconds);
        RS_transformStraighten(&transform);
        transform.scale = size * model_scale;
    }
}

// A craft of lines isn't shown any more, if RS_frontendWireframeStartHiding has been called for it.
void RS_frontendWireframeFinishHiding(OBJfrontendWireframeModel *model)
{
    if (model->state == WIREFRAME_LEAVES)
        model->state = WIREFRAME_HIDDEN;
}

// Draws a craft as lines, if its page is set up: white while the background has a picture, else in a pale blue.
void OBJfrontendWireframeModel::RS_draw(int mode)
{
    if (state != WIREFRAME_HIDDEN && mode == 2 && RS_isPageSetUp(set)) {
        unsigned char red;
        unsigned char green;
        unsigned char blue;
        unsigned char opacity;
        Matrix34 matrix;

        if (frontend_level && frontend_level->RS_isDrawingPicture()) {
            red = 255;
            green = 255;
            blue = 255;
            opacity = 255;
        } else {
            red = 181;
            green = 201;
            blue = 201;
            opacity = 128;
        }
        Mtx43ToMtxScaled(&transform, matrix);
        RS_modelInstanceSetColor(model_handle, red, green, blue, opacity);
        RS_modelInstanceDrawWireframe(model_handle, matrix, 8, 0, 0);
    }
}

// Shows another craft as lines.
void RS_frontendWireframeSetCraft(OBJfrontendWireframeModel *model, int type)
{
    model->player_type = type;
    RS_frontendWireframeSetModel(model, craft_wire_model_names[type], 0, INSTANCE_NO_EXTRA);
}

// Shows a craft of lines from now on.
void RS_frontendWireframeShow(OBJfrontendWireframeModel *model)
{
    model->state = WIREFRAME_SHOWN;
}

// The page of a craft of lines ends: it is still shown until RS_frontendWireframeFinishHiding is called.
void RS_frontendWireframeStartHiding(OBJfrontendWireframeModel *model)
{
    if (model->state == WIREFRAME_SHOWN)
        model->state = WIREFRAME_LEAVES;
}

// Moves a craft of lines.
void RS_frontendWireframeSetPosition(OBJfrontendWireframeModel *model, const Vec3 *position)
{
    model->RS_changeTransform().position = *position;
    model->RS_applyTransform();
}

// Gives a craft of lines its model, and works out how large it has to be drawn: each craft reaches equally far from its middle along x, y or z. The speeder bike
// and the swoop bike have a fixed size. Returns whether it has a model now.
int RS_frontendWireframeSetModel(OBJfrontendWireframeModel *model, const char *name, int track_count, int flags)
{
    RS_objectSetModelByName(model, name, track_count, flags | INSTANCE_NO_EXTRA);
    if (model->model_handle) {
        float size;

        RS_modelInstanceUseDisplayList(model->model_handle);
        if (model->player_type == PLAYER::PLAYER_TYPE_SPEEDER_BIKE || model->player_type == PLAYER::PLAYER_TYPE_SWOOP_BIKE) {
            size = 2.25f;
        } else {
            BoundingBox box;

            RS_modelInstanceGetBox(model->model_handle, &box);
            size = box.maximum.u.values[0];
            if (box.maximum.u.values[1] > size)
                size = box.maximum.u.values[1];
            if (box.maximum.u.values[2] > size)
                size = box.maximum.u.values[2];
            size = 9.0f / size;
        }
        model->model_scale = size;
    }
    return model->model_handle ? 1 : 0;
}

OBJfrontendHelmet *OBJfrontendHelmet::RS_create(int type)
{
    return new OBJfrontendHelmet(type);
}

// Draws the pilot's helmet, with hardly any light where none of its lamps reach.
void OBJfrontendHelmet::RS_draw(int mode)
{
    LightColor color = {22, 21, 20, 0};
    LightColor old_color = current_light_set->ambient_color;

    RS_lightSetSetAmbientColor(1, &color);
    RS_drawInLight(mode);
    RS_lightSetSetAmbientColor(1, &old_color);
}

// The helmet appears: it grows to twice its size.
void RS_frontendHelmetShow(OBJfrontendHelmet *helmet)
{
    helmet->hidden = 0;
    helmet->target_scale = 2.0f;
}

// The helmet goes away: it shrinks to nothing.
void RS_frontendHelmetHide(OBJfrontendHelmet *helmet)
{
    helmet->target_scale = 0.0f;
}
