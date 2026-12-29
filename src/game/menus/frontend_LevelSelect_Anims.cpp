// The classes FElevelSelectAnim, FElevelSelectAnimTable, FElevelSelectAnimRing and FElevelSelectAnimCamera.

class type_info;
#pragma implementation "FElevelSelectAnim"
#pragma implementation "FElevelSelectAnimTable"
#pragma implementation "FElevelSelectAnimRing"
#pragma implementation "FElevelSelectAnimCamera"

#include "characters/character.h"
#include "globals.h"
#include "graphics/view.h"
#include "level_data/level_data.h"
#include "menus/level_select.h"
#include "models/model.h"
#include "movie/video.h"

// Sets up the table of the briefing room from the level data: this object is its main part, and makes the two others.
void FElevelSelectAnimTable::RS_init(L3Dobject *l3d_obj)
{
    RS_initMenuAnim(this, l3d_obj, &briefing_table_node_names);

    for (unsigned int i = 0; i < TABLE_PART_COUNT; i++)
        part_handles[i] = -1;
    part_handles[TABLE_MAIN] = handle;
    part = TABLE_MAIN;
    unk_198 = 1;
    is_light_on = 0;
    part_handles[TABLE_LIT] = RS_makeTablePart(priority, TABLE_LIT);
    part_handles[TABLE_LIGHT_RING] = RS_makeTablePart(priority, TABLE_LIGHT_RING);
}

// Updates a part of the table in the briefing room for one frame. The projector on the main part ("table_control_holoprojector") moves as far as its tween has
// come. When it is there, the ring of light goes on, flickers for a second and then stays on; it goes off as soon as the projector moves back.
void FElevelSelectAnimTable::RS_update()
{
    RS_tweenUpdate(&RS_tween(), frame_seconds);
    switch (part) {
    case TABLE_MAIN: {
        SIMAhandler &handler = *this;

        RS_simaSetPart(handler, 0, RS_tweenGetValue(&RS_tween()));
        RS_simaUpdateModel(handler);
        if (RS_tweenGetValue(&RS_tween()) >= 1.0f && !is_light_on) {
            RS_tweenGoTo(&RS_getPart(TABLE_LIGHT_RING)->RS_tween(), 1.0f, 1.0f, 0.0f);
            is_light_on = 1;
        } else if (RS_tweenGetValue(&RS_tween()) < 1.0f && is_light_on) {
            RS_tweenGoTo(&RS_getPart(TABLE_LIGHT_RING)->RS_tween(), 0.0f, 0.0f, 0.0f);
            is_light_on = 0;
        }
        break;
    }
    case TABLE_LIT:
        break;
    case TABLE_LIGHT_RING: {
        int is_on = RS_tweenGetValue(&RS_tween()) > 0.0f;

        if (is_on) {
            flicker_time -= frame_seconds;
            if (flicker_time <= 0.0f) { // it goes off for one frame: at first ten times in a second, at last five times
                is_on = is_light_on ^ 1;
                flicker_time = (RS_tweenGetValue(&RS_tween()) * RS_tweenGetValue(&RS_tween()) * 0.5f + 0.5f) * 0.2f;
            }
        }
        if (RS_tweenGetValue(&RS_tween()) >= 1.0f)
            is_on = 1;
        if (is_on != is_light_on) {
            is_light_on = is_on;
            RS_objectSetModelByName(this, is_on ? "TableLightRingOn" : 0, 0, 1);
            flags |= TRANSFORM_CHANGED;
            RS_applyTransform();
        }
        break;
    }
    }
}

// Sets up the camera of the briefing room from the level data: it follows the only animation of its model.
void FElevelSelectAnimCamera::RS_init(L3Dobject *l3d_obj)
{
    Transform &transform = RS_changeTransform();
    L3Dcommon *common = l3d_obj->RS_getCommon();

    RS_l3dGetTransform(&transform, l3d_obj);
    RS_objectAddType(this, GRP_DRAW_IN_TGT_COMP);
    RS_objectSetModelByName(this, common->vrml, 0, 1);
    RS_mtxIdentity(camera_matrix);
    move_name = (char *)RS_memAlloc(RS_gsysStrlen(common->vrml) + RS_gsysStrlen("_move") + 1, 0);
    RS_gsysStrcpy(move_name, common->vrml);
    RS_gsysStrcat(move_name, "_move");
    animation = new AstHandler(this);
    animations.name_count = 1;
    animations.transition_count = 0;
    animations.groups = 0;
    animations.transitions = 0;
    RS_astLoadAnimations(*animation, 0, &animations, "camera_move", &move_name, 1, 0);
    RS_astStartPlaying(*animation);
    RS_astSetProgress(*animation, 0.0f);
    RS_applyTransform();
}

// The camera of the briefing room, or 0.
FElevelSelectAnimCamera *FElevelSelectAnimCamera::RS_getCamera()
{
    L3Dobject *l3d_obj = RS_l3dFromHandle(RS_l3dFindByClass(L3D_CLASS_LEVEL_SELECT_CAMERA, 0));

    return l3d_obj ? dynamic_cast<FElevelSelectAnimCamera *>(RS_handleToObject(RS_recordObjectIterFirst(l3d_obj, 0))) : 0;
}

// Sets up one of the rings that move in the briefing room from the level data. node_names: of its moving parts.
void FElevelSelectAnimRing::RS_init(L3Dobject *l3d_obj, const NodeNames *node_names)
{
    RS_initMenuAnim(this, l3d_obj, node_names);
}

// Removes one of the things that move in the briefing room: the rings and the table.
void FElevelSelectAnim::RS_delete()
{
    RS_gameObjSetModel(this, 0);
    delete this;
}

// Sets up one of the other parts of the table in the briefing room. The ring of light has no model until it goes on.
void FElevelSelectAnimTable::RS_initPart(int part)
{
    Transform &transform = RS_changeTransform();

    for (unsigned int i = 0; i < TABLE_PART_COUNT; i++)
        part_handles[i] = -1;
    this->part = part;
    RS_transformReset(&transform);
    RS_objectAddType(this, GRP_HARMLESS);
    RS_objectAddType(this, GRP_DRAW_IN_TGT_COMP);
    node_names = &briefing_table_node_names;
    if (this->part == TABLE_LIT)
        RS_objectSetModelByName(this, "MapRoomTableLit", 0, 1);
    unk_198 = 1;
    is_light_on = 0;
    flicker_time = 0.0f;
    RS_tweenStart(&RS_tween(), 0.0f, 0.0f, 0.0f, 0.0f);
    RS_applyTransform();
}

// One of the parts of the table in the briefing room, or 0.
FElevelSelectAnim *FElevelSelectAnimTable::RS_getPart(int part)
{
    if (part_handles[part] != -1) {
        R3Object *object = RS_handleToObject(part_handles[part]);

        if (object)
            return (FElevelSelectAnim *)object;
    }
    return 0;
}

// Updates one of the rings that move in the briefing room for one frame: its moving part goes as far as its tween has come.
void FElevelSelectAnimRing::RS_update()
{
    RS_tweenUpdate(&RS_tween(), frame_seconds);

    SIMAhandler &handler = *this;

    RS_simaSetPart(handler, 0, RS_tweenGetValue(&RS_tween()));
    RS_simaUpdateModel(handler);
}

// Removes the camera of the briefing room.
void FElevelSelectAnimCamera::RS_delete()
{
    RS_gameObjSetModel(this, 0);
    RS_astStopPlaying(*animation);
    RS_memFree(move_name);
    delete animation;
    delete this;
}

// One number of a matrix, by its row and its column.
inline float RS_at(const MatrixValue &matrix, int row, int column)
{
    return matrix.matrix[row][column];
}

// Updates the camera of the briefing room for one frame: it is where the camera of its model is. x and z are turned around, as a camera
// looks the other way.
void FElevelSelectAnimCamera::RS_update()
{
    ModelCamera model_camera;

    RS_astUpdate(*animation);
    RS_animGetCamera(RS_modelInstanceGetAnimation(model_handle), 0, &model_camera, 1);
    if (model_camera.matrix) {
        for (int i = 0; i < 3; i++) {
            camera_matrix[i][0] = -RS_at(*(const MatrixValue *)model_camera.matrix, i, 0);
            camera_matrix[i][1] = RS_at(*(const MatrixValue *)model_camera.matrix, i, 1);
            camera_matrix[i][2] = -RS_at(*(const MatrixValue *)model_camera.matrix, i, 2);
            camera_matrix[i][3] = RS_at(*(const MatrixValue *)model_camera.matrix, i, 3);
        }
    }
}

// Puts the cameras of all views where the camera of the briefing room is.
void FElevelSelectAnimCamera::RS_applyToViews()
{
    for (unsigned int i = 0; i < RS_viewGetCount(); i++)
        RS_cameraSetMatrix(RS_viewGet(i)->camera, camera_matrix);
}
