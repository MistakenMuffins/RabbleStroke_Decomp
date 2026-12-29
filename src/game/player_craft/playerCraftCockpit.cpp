// The class PLAYERcockpit.

class type_info;
#pragma implementation "PLAYERcockpit"

#include "globals.h"
#include "graphics/view.h"
#include "hud/hud.h"
#include "hud/pause.h"
#include "math_asm.h"
#include "models/model.h"
#include "main/game_state.h"
#include "objects/object.h"
#include "player/player_models.h"
#include "player/stats.h"
#include "player_craft/cockpit.h"
#include "player_craft/gun_aim.h"
#include "shading/layered_fog.h"

// The unit for how far and how fast the cockpits sway: 6.5.
static inline float swayUnits(float count)
{
    float scale = 6.5f;
    return count * scale;
}

// Sets how far all cockpits sway at most and gives it.
static inline const Vec3 &getMaxSway()
{
    cockpit_max_sway.RS_set(0.4f * swayUnits(0.02f), 0.3f * swayUnits(0.02f), 0.4f * swayUnits(0.02f));
    return cockpit_max_sway;
}

int PLAYERcockpit::RS_init(PLAYERcraft *player)
{
    RS_objectAddType(this, GRP_COCKPIT);
    look_flags = 0;
    player_type = player->type;
    panel_displays[1] = 1;
    panel_displays[2] = 2;
    panel_displays[3] = 3;
    panel_displays[0] = 0;
    has_displays = 0;
    RS_setCraft(player);
    config = player->RS_getCraftConfig();
    input = player->RS_getInput();
    RS_transformReset(&RS_changeTransform());
    RS_applyTransform();
    view_offset.RS_clear();
    sway.RS_clear();
    RS_memClear(&shake, sizeof(shake));
    sway_speed = cockpit_sway_speed;
    max_sway = getMaxSway();
    RS_loadModel();
    RS_reset();
    return 1;
}

// The player leaves the craft: turns the targeting display off and lets the craft go.
void PLAYERcockpit::RS_free()
{
    RS_reset();
    RS_freeModel();
    RS_objectRemoveType(this, GRP_COCKPIT);
    RS_objectRemoveType(this, GRP_DRAW_NOT_IN_TGT_COMP);
    if (RS_getCraft()) {
        RS_getCraft()->cockpit = 0;
        RS_targetDisplaySetModelParts(&target_display_switch, RS_getCraft()->player, 0, 0, 0, 0, 0);
        RS_targetDisplaySetGreen(&target_display_switch, RS_getCraft()->player, 0);
    }
}

// Draws the cockpit, in the view of its own player and while he sits in it; and what its displays show.
void PLAYERcockpit::RS_draw(int mode)
{
    Matrix34 matrix;
    Transform place = transform;

    if (!RS_getCraft()->RS_isInCockpitView())
        return;
    if (RS_playerStateGet(&RS_getCraft()->player_state) == PLAYER_IN_SHOT)
        return;

    int view = current_view_number;

    if (view != RS_getCraft()->player || mode != 1 || !model_handle)
        return;

    const Vec3 &eye = current_view->camera->draw_position;
    int fog_flags = RS_layeredFogSetFlags(0);

    Mtx43ToMtxScaled(&place, matrix);
    if (RS_gameFlagsTest(GAME_FLAGS_STOPPED)) {
        RS_modelInstanceDraw(model_handle, 0, 0, matrix, 32, 0.0f, 0);
    } else {
        Vec3 position;

        if (RS_getCraft()->RS_getConfig()->walks)
            position.RS_setDifference(transform.position, eye);
        else
            position = RS_getCraft()->camera_offset;
        RS_modelInstanceDrawAt(model_handle, 0, matrix, &position, 32);
    }
    if (has_displays)
        RS_hudDrawOnPanels(&game_hud, RS_getCraft()->player);
    RS_layeredFogSetFlags(fog_flags);
}

// The angles between a direction and straight ahead, in degrees: how far up or down it goes, and how far to the side.
void RS_directionGetAngles(const Vec3 *direction, float *pitch, float *heading)
{
    Matrix34 matrix;
    Vec3 flat;

    flat.RS_set(direction->u.values[0], 0.0f, direction->u.values[2]);
    RS_vec3Normalize(&flat);

    float heading_angle = RS_toDegrees(RS_acos(z_vector.RS_dot(flat)));

    if (direction->u.values[0] < 0.0f)
        heading_angle = -heading_angle;
    *heading = heading_angle;
    RS_mtxFromRotY(matrix, -heading_angle);
    fn_8003E8E0(&flat, matrix, direction);
    RS_vec3Normalize(&flat);

    float pitch_angle = RS_toDegrees(RS_acos(z_vector.RS_dot(flat)));

    if (direction->u.values[1] < 0.0f)
        pitch_angle = -pitch_angle;
    *pitch = pitch_angle;
}

// Lets the player look around in his cockpit with the second stick, for one frame.
void PLAYERcockpit::RS_updateLook()
{
    if (look_flags & COCKPIT_LOOKS_AHEAD) {
        const Vec3 &ahead = z_vector;

        look.RS_clear();
        RS_directionTurnerStart(&look_turner, 150.0f, &ahead, &ahead);
        return;
    }

    float side = input->RS_getAxis(AXIS_LOOK_X);
    float up = -input->RS_getAxis(AXIS_LOOK_Y);
    float most_up = up < 0.0f ? config->look_around_pitch_max : RS_abs(config->look_around_pitch_min);
    float most_side = side > 0.0f ? config->look_around_turn_max : RS_abs(config->look_around_turn_min);
    float yaw = -side * most_side;
    float pitch = up * most_up;
    Vec3 &angles = look;
    float yaw_change = yaw - angles.u.values[1];
    float speed = -pitch - angles.u.values[0]; // first how far it is to go, then how fast it turns

    speed = RS_sqrt(speed * speed + yaw_change * yaw_change);

    if (speed < 1.0f)
        return;
    speed *= 5.0f;
    if (speed < 2.0f)
        speed = 2.0f;
    RS_directionTurnerSetMinSpeed(&look_turner, speed);

    Matrix34 matrix;
    Vec3 direction;

    RS_mtxFromRotX(matrix, pitch);
    RS_mtxRotY(matrix, yaw);
    fn_8003E8E0(&direction, matrix, &z_vector);
    RS_directionTurnerSetTarget(&look_turner, &direction);
    RS_directionTurnerUpdate(&look_turner, frame_seconds);
    RS_directionGetAngles(&look_turner.direction, &angles.u.values[0], &angles.u.values[1]);
    if (RS_abs(angles.u.values[0]) + RS_abs(angles.u.values[1]) > 15.0f)
        RS_statsAddLookTime(&level_stats, RS_getCraft()->player, 1.0f);
}

// Brings the value nearer to 0.
static inline void swayBack(float &value, const float &speed)
{
    if (value > 0.0f) {
        float step = frame_seconds * 0.25f;

        value -= speed * step;
        if (value < 0.0f)
            value = 0.0f;
    } else {
        float step = frame_seconds * 0.25f;

        value += speed * step;
        if (value > 0.0f)
            value = 0.0f;
    }
}

static inline float getButton(Input *input, int button, float up)
{
    if (RS_inputIsButtonOff(input, button))
        return up;
    if (input->use_other_buttons[button])
        return (input->other_buttons & input->RS_getMask(button)) ? 1.0f : 0.0f;
    return (input->buttons & input->RS_getMask(button)) ? 1.0f : 0.0f;
}

// The cockpit sways against the turns of the craft, for one frame: as far as the stick is held, up to max_sway, and slowly back.
// While the player looks around it does so only to the side. A shake takes the place of all that.
void PLAYERcockpit::RS_updateSway()
{
    Vec3 angles;

    if (RS_updateShake(&angles))
        sway = angles;

    float back_speed = -sway_speed;
    float side = input->RS_getAxisValue(AXIS_STICK_X);
    float up = input->RS_getAxisValue(AXIS_STICK_Y);

    getButton(input, 16, 0.0f);
    float looking = getButton(input, 15, 0.0f);
    if (looking == 0.0f && input->RS_getAxis(AXIS_LOOK_X) == 0.0f && input->RS_getAxis(AXIS_LOOK_Y) == 0.0f && RS_abs(side) > 0.1f) {
        float &x = sway.u.values[0];

        if (RS_abs(x) < max_sway.u.values[0]) {
            x += side * back_speed * frame_seconds;
            if (RS_abs(x) > max_sway.u.values[0])
                x = x > 0.0f ? max_sway.u.values[0] : max_sway.u.values[0] * -1.0;
        }

        Vec3 &angle = sway;

        angle.u.values[1] += up * sway_speed * -frame_seconds;
        if (RS_abs(angle.u.values[1]) > max_sway.u.values[1])
            angle.u.values[1] = angle.u.values[1] > 0.0 ? max_sway.u.values[1] : -max_sway.u.values[1];
    }

    Vec3 &angle = sway;

    angle.u.values[2] += up * sway_speed * frame_seconds;
    if (up != 0.0f) {
        const Vec3 &most = max_sway;

        // BUG: compares z with the limit of y, which is smaller, and then sets it to its own, so z jumps there
        if (RS_abs(angle.u.values[2]) > most.u.values[1]) {
            if (angle.u.values[2] > 0.0)
                angle.u.values[2] = most.u.values[2];
            else
                angle.u.values[2] = -most.u.values[2];
        }
    }
    swayBack(sway.u.values[0], sway_speed);
    swayBack(angle.u.values[1], sway_speed);
    swayBack(angle.u.values[2], sway_speed);
}

// How far the shake turns the cockpit in this frame, for each angle. Returns whether it shakes at all.
int PLAYERcockpit::RS_updateShake(Vec3 *angles)
{
    angles->RS_clear();
    if (!shake.is_on)
        return 0;

    float strength = shake.strength * (1.0f - shake.time / shake.duration);
    const Vec3 &most = max_sway;

    angles->u.values[0] = sinf(shake.phase * shake.speed.u.values[0]) * most.u.values[0] * strength;
    angles->u.values[1] = sinf(shake.phase * shake.speed.u.values[1]) * most.u.values[1] * strength;
    angles->u.values[2] = sinf(shake.phase * shake.speed.u.values[2]) * most.u.values[2] * strength;
    shake.time += frame_seconds;
    shake.phase += frame_seconds;
    if (shake.time > shake.duration)
        RS_stopShake();
    return 1;
}

// Finds the displays in the model of the cockpit: four nodes each, for their corners. "dsp_a_ul" is the upper left one of the first display.
void PLAYERcockpit::RS_prepCockpitDisplays()
{
    ModelNodeSearch search;
    Matrix34 identity;
    Vec3 corners[20]; // four for each display
    Matrix34 matrix;
    unsigned int found = 0; // a bit for each corner
    unsigned int i;

    RS_mtxIdentity(identity);
    if (RS_modelNodeSearchStart(&search, model_handle, 0)) {
        do {
            const char *name = RS_gsysStrstrNoCase(search.name, "dsp_");

            if (name != search.name)
                continue;
            if (name[4] >= 'a' && name[4] <= 'e') {
                i = (name[4] - 'a') * 4;

                if (name[6] == 'l')
                    i += 2;
                else if (name[6] != 'u')
                    continue;
                if (search.name[7] == 'r')
                    i += 1;
                else if (search.name[7] != 'l')
                    continue;

                RS_modelGetNodeMatrix(matrix, model_handle, identity, search.index);
                RS_mtxGetPosition(&corners[i], matrix);
                found |= 1 << i;
            }
        } while (RS_modelNodeSearchNext(&search));
    }
    if ((found & 0xffff) != 0xffff)
        return;
    for (i = 0; i <= 4; i++) {
        if ((found >> i * 4 & 15) == 15) {
            Vec3 right;
            Vec3 down;
            Vec3 normal;

            right.RS_setDifference(corners[i * 4 + 1], corners[i * 4]);
            down.RS_setDifference(corners[i * 4 + 2], corners[i * 4]);
            RS_vec3Cross(&normal, &right, &down);
            RS_mtxFromColumns(displays[i], &right, &down, &normal, &corners[i * 4]);
        } else {
            RS_mtxIdentity(displays[i]);
        }
    }
    has_displays = 1;
    display_count = found == 0xfffff ? 5 : 4;
}

static inline float RS_getSwaySpeed(float value)
{
    return value * 6.5f;
}

// How fast cockpits sway.
float cockpit_sway_speed = RS_getSwaySpeed(0.02f);

// Lets the cockpit shake. If it does already, that only lasts longer.
void PLAYERcockpit::RS_startShake(const Vec3 *speed, float duration, float strength)
{
    if (shake.is_on) {
        shake.time = 0.0f;
        shake.duration = duration;
        return;
    }
    shake.phase = RS_randFloatMax(100.0f);
    shake.speed = *speed;
    shake.strength = strength;
    shake.time = 0.0f;
    shake.duration = duration;
    shake.is_on = 1;
}

// The cockpit stops shaking.
void PLAYERcockpit::RS_stopShake()
{
    shake.is_on = 0;
}

extern "C" {

void fn_7F446458(PLAYERcockpit *)
{
}

}

PLAYERcockpit::PLAYERcockpit(int type) : R3Object(type), SIMAhandler(this)
{
    node_names = 0;
}

PLAYERcockpit::~PLAYERcockpit()
{
}

// The player looks straight ahead again, and nothing moves in the cockpit.
void PLAYERcockpit::RS_reset()
{
    look.RS_clear();
    sway.RS_clear();
    RS_stopShake();

    const Vec3 &ahead = z_vector;

    RS_directionTurnerStart(&look_turner, 150.0f, &ahead, &ahead);
}

// Gives the cockpit the model that belongs to the type of its craft, if there is one.
void PLAYERcockpit::RS_loadModel()
{
    model_handle = 0;
    if (RS_playerModelsGetCockpitName(player_type)) {
        RS_objectSetModelByName(this, RS_playerModelsGetCockpitName(player_type), config->track_count, 1);
        RS_prepCockpitDisplays();
    }
}

void PLAYERcockpit::RS_freeModel()
{
    if (model_handle) {
        RS_modelInstanceRemove(model_handle);
        model_handle = 0;
    }
}

extern "C" {

void fn_7F446670(PLAYERcockpit *)
{
}

void fn_7F446674(PLAYERcockpit *)
{
}

}

// How far the camera in the cockpit is moved now: by view_offset, which PLAYERcockpit::RS_init clears, and by the sway.
void PLAYERcockpit::RS_getViewOffset(Vec3 *offset)
{
    offset->RS_setSum(view_offset, sway);
}

// Puts the cockpit where its craft is.
void PLAYERcockpit::RS_moveToCraft()
{
    RS_changeTransform() = *RS_getCraft()->RS_getTransform();
    RS_applyTransform();
}

// Moves the cockpit with its craft, and everything in it while the player sees it from inside.
void PLAYERcockpit::RS_update()
{
    if (!RS_getCraft()->RS_isInCockpitView()) {
        RS_moveToCraft();
        return;
    }
    RS_updateLook();
    RS_updateParts();
    RS_updateSway();
    RS_moveToCraft();
    RS_modelInstanceUpdatePose(model_handle);
}

int PLAYERcockpit::RS_handleMessage(Message *)
{
    return 0;
}

extern "C" {

void fn_7F446864(PLAYERcockpit *)
{
}

}

void PLAYERcockpit::RS_updateParts()
{
}

// Lets the cockpit shake after a hit: the more of its full damage the craft takes, the stronger.
void PLAYERcockpit::RS_shakeFromHit(const Vec3 *normal, float damage, int unk_r5)
{
    Vec3 speed;

    speed.RS_set(RS_randFloatMax(20.0f) + 30.0f, RS_randFloatMax(25.0f) + 35.0f, RS_randFloatMax(20.0f));
    RS_startShake(&speed, 0.5f, RS_larger(0.3f, damage / RS_playerGetHealthStep(RS_getCraft(), 6)));
}

// Where the panels of the HUD are in a cockpit, as matrices in the world: each one is on one of its displays. Returns 0 if its model has no displays.
int RS_cockpitGetPanelMatrices(PLAYERcockpit *cockpit, Matrix34 *panels)
{
    if (cockpit->has_displays) {
        for (unsigned int i = 0; i < HUD_PANEL_COUNT; i++)
            PSMTXConcat(panels[i], cockpit->matrix, cockpit->displays[cockpit->panel_displays[i]]);
        return 1;
    }
    return 0;
}
