// The class FXPDLSpaceStuff.

class type_info;
#pragma implementation "FXPDLSpaceStuff"

#include "cutscene/cutscene.h"
#include "data/registry.h"
#include "effects/effect.h"
#include "effects/fx_settings.h"
#include "globals.h"
#include "graphics/display_list.h"
#include "graphics/view.h"
#include "graphics_library.h"
#include "hud/pause.h"
#include "math_asm.h"
#include "models/model.h"
#include "objects/object_table.h"
#include "particles/pdl_manager.h"
#include "player/player.h"
#include "scripts/script.h"

// Draws a particle of space: a short line, from the place of the particle back to where it came from.
void FXPDLSpaceStuff::RS_drawParticle(void *data, u8 **cursor)
{
    SpaceStuffParticle *particle = (SpaceStuffParticle *)data;

    if (strength == 0.0f || !space_stuff_globals.is_drawn || RS_isHidden())
        return;

    Vec3 ends[2]; // of the line
    DisplayListWriter writer(*cursor);
    float x;
    float y;

    writer.RS_loadTransformRegister(XF_CLIP_DISABLE, 0);

    u8 flags = particle->flags;

    RS_LOAD_BYTE_PAIR(x, y, particle->place);

    float distance = RS_loadShort(particle->distance, 6);
    float length = -RS_loadShort(particle->size, 7);

    ends[0].u.values[0] = view.position.u.values[0] + x * view.rotation[0].u.values[0] + y * view.rotation[1].u.values[0] + distance * view.rotation[2].u.values[0];
    ends[0].u.values[1] = view.position.u.values[1] + x * view.rotation[0].u.values[1] + y * view.rotation[1].u.values[1] + distance * view.rotation[2].u.values[1];
    ends[0].u.values[2] = view.position.u.values[2] + x * view.rotation[0].u.values[2] + y * view.rotation[1].u.values[2] + distance * view.rotation[2].u.values[2];
    ends[1].RS_setAlong(ends[0], view.rotation[2], length * line_length);
    writer.RS_begin(DISPLAY_LIST_LINES, 2);
    RS_WRITE_VECTOR(writer, ends[0]);
    writer.RS_write(flags);
    RS_WRITE_VECTOR(writer, ends[1]);
    writer.RS_write((u8)(flags + 1));
}

// Sets up the graphics chip for the particles of space: plain lines with a color for each end, which get brighter with the effect's strength.
void FXPDLSpaceStuff::RS_preDraw()
{
    if (!space_stuff_globals.is_drawn || RS_isHidden())
        return;

    RS_shadingResetMaterial(shading_state);
    GXSetLineWidth(12, 5);
    GXLoadPosMtxImm(current_view->camera->view_matrix[0], 0);
    GXSetCurrentMtx(0);
    GXClearVtxDesc();
    GXSetVtxDesc(9, 1);
    GXSetVtxDesc(11, 2);
    GXSetVtxAttrFmt(0, 9, 1, 4, 0);
    GXSetVtxAttrFmt(0, 11, 1, 5, 0);
    fn_7F637410(11, space_stuff_colors, sizeof(Color));
    fn_7F63965C(4, 0, 0, 1, 0, 2, 2);
    GXSetNumChans(1);
    GXSetBlendMode(1, 4, 5, 0);
    GXSetZMode(1, 3, 0);
    GXSetCullMode(0);
    fn_7F63B464(0, 15, 15, 15, 10);
    fn_7F63B4EC(0, 0, 0, 0, 1, 0);
    fn_7F63B4A8(0, 7, 5, 1, 7);
    fn_7F63B554(0, 0, 0, 0, 1, 0);
    fn_7F63B978(0, 255, 255, 4);
    GXSetNumTexGens(0);
    GXSetNumTevStages(1);

    Color color; // only its alpha is used

    color.a = (u8)(strength * 255.0f);
    GXSetTevColor(1, color);
    GXSetClipMode(0);
}

// Moves the particles of space with the camera of their view: they are in front of it as long as the ship flies the way they come from, and the lines are the longer,
// the faster and the straighter it flies.
void FXPDLSpaceStuff::RS_followCamera(int view, float seconds)
{
    ViewCamera *camera = RS_viewGet(view)->camera;

    strength = RS_curveStep(&strength_curve, seconds);

    PLAYER *player = player_manager->RS_getPlayer(view);

    if (!player || RS_playerStateGet(&player->player_state) == PLAYER_IS_DESTROYED || RS_playerStateGet(&player->player_state) == PLAYER_FALLS)
        return;

    const Transform *craft = player->RS_getTransform();

    this->view = start;

    float facing = craft->rotation[2].RS_dot(this->view.rotation[2]);

    if (camera)
        this->view.position.RS_setAlong(camera->draw_position, start.rotation[2], unk_3a0 * (facing + 1.0f) - unk_39c);
    else
        this->view.position.RS_clear();
    line_length = facing * facing * 1.2f + 1.0f;

    float slowest = player->RS_getConfigMinSpeed();

    float part = player->RS_getConfigMaxSpeed() - slowest; // first the whole range of his speed, then where in it he is

    part = (craft->speed - slowest) / part;
    scale = part + 1.0f;
}

// Gets the particles of space ready before the first ones are made: no view has any, and their four colors come from "Spacedust" in the registry of the level.
void RS_fxSpaceStuffInit()
{
    RS_memClear(&space_stuff_globals, sizeof(space_stuff_globals));
    for (int i = 0; i < 4; i++)
        space_stuff_globals.systems[i] = -1;
    space_stuff_globals.is_drawn = 1;

    RS_memCopy(space_stuff_colors, default_space_stuff_colors, sizeof(default_space_stuff_colors));
    if (level_registry) {
        RegistryKey *key = RS_regFind(level_registry, "Spacedust");

        if (key) {
            RS_regGetColor(key, "col1 front", &space_stuff_colors[0]);
            RS_regGetColor(key, "col1 tail", &space_stuff_colors[1]);
            RS_regGetColor(key, "col2 front", &space_stuff_colors[2]);
            RS_regGetColor(key, "col2 tail", &space_stuff_colors[3]);
        }
    }
    DCStoreRange(space_stuff_colors, sizeof(space_stuff_colors));
}

// Makes the particles of space for a view: stars and dust that come from one direction. They are let go for as long as one of them lives, so that all of them are there
// from the start.
void RS_fxSpawnSpaceStuff(int view, const Vec3 *direction)
{
    const SpaceStuffSettings *settings = &fxusrprm_space_stuff;

    RS_SET_PACKED_FORMATS(PACKED_FORMAT(PACKED_S16, 6), PACKED_FORMAT(PACKED_S16, 10));

    space_stuff_globals.systems[view] = RS_pdlCreate<FXPDLSpaceStuff>(24, 29, settings->count);

    FXPDLSpaceStuff *system = dynamic_cast<FXPDLSpaceStuff *>(PDLManager::RS_getPtrById(space_stuff_globals.systems[view]));

    if (!system)
        return;

    RS_transformReset(&system->transform);
    system->direction = *direction;
    RS_transformReset(&system->start);
    RS_transformAimAxis(&system->start, &system->direction, 2);
    RS_transformReset(&system->view);
    system->strength = system->scale = system->line_length = 1.0f;
    RS_curveStart(&system->strength_curve, 1.0f, 1.0f, 0.0f, CURVE_LINEAR, 0);
    system->places.RS_setSize(-settings->half_width, settings->half_width, -settings->half_width, settings->half_width);
    system->emit_count = -1;
    system->emit_rate = settings->density * 200.0f;
    system->emit_rate_random = settings->density * 50.0f;
    system->emit_rate_decrease_decrease = 0.0f;
    system->emit_rate_decrease = 0.0f;
    system->new_life_time_random = 0.0f;
    system->new_life_time = 0.0f;
    system->speed = settings->speed;
    RS_storeShort(system->life_time_packed, settings->life_time, 7);
    system->unk_39c = settings->unk_3c;
    system->unk_3a0 = settings->unk_40;
    system->view_mask = 1 << view;
    system->view_index = view;
    RS_pdlSetData(space_stuff_globals.systems[view], settings);
    system->RS_preRoll(settings->life_time, retrace_seconds);
}

// Makes the particles of space of a view, or of all views with a view below 0, brighter or darker until they have a new strength. A view without any gets them.
void RS_fxSpaceStuffSetStrength(int view, float strength)
{
    if (view < 0) {
        for (int i = 0; i < (int)RS_viewGetCount(); i++)
            RS_fxSpaceStuffSetStrength(i, strength);
        return;
    }

    if (space_stuff_globals.systems[view] != -1) {
        FXPDLSpaceStuff *system = dynamic_cast<FXPDLSpaceStuff *>(PDLManager::RS_getPtrById(space_stuff_globals.systems[view]));

        if (system) {
            if (RS_curveGetEnd(&system->strength_curve) != strength) {
                float time = RS_curveGetValue(&system->strength_curve) > strength ? 1.0f : 2.0f;

                RS_curveMoveTo(&system->strength_curve, strength, time, CURVE_LINEAR);
            }
        } else {
            RS_fxSpawnSpaceStuff(view, &z_vector);
        }
    } else {
        RS_fxSpawnSpaceStuff(view, &z_vector);
    }
}

const Sphere *FXPDLSpaceStuff::RS_getDataBounds(float *growth_scale)
{
    if (data) {
        *growth_scale = data->bsphere.growth_scale;
        return &data->bsphere.RS_getSphere();
    }
    return 0;
}

FXPDLSpaceStuff::FXPDLSpaceStuff(int max_particles) : PDLSystem(sizeof(SpaceStuffParticle), max_particles)
{
    flags |= PDLSYS_CAN_BE_DELETED;
}

FXPDLSpaceStuff::~FXPDLSpaceStuff()
{
    PDLSystem::RS_leaveManager();
}

// Sets up a new particle of space, somewhere on a plane in front of the ship.
void FXPDLSpaceStuff::RS_emit(void *particle_data)
{
    SpaceStuffParticle *particle = static_cast<SpaceStuffParticle *>(particle_data);
    Vec3 place;

    places.RS_getRandomPoint(&place);
    RS_storeShortPair(particle->place, place.u.values[0], place.u.values[2], 6);
    particle->distance = 0;

    const SpaceStuffSettings *settings = (const SpaceStuffSettings *)data;
    particle->life_time = life_time_packed;
    RS_storeShort(particle->size, RS_randRange(settings->size_min, settings->size_max), 7);
    particle->flags = RS_randIntMax(100) < settings->flag_chance ? 2 : 0;
}

void FXPDLSpaceStuff::RS_setPackedFormats()
{
    RS_SET_PACKED_FORMATS(PACKED_FORMAT(PACKED_S16, 6), PACKED_FORMAT(PACKED_S16, 10));
}

// Moves a particle of space for one frame: it comes closer until its time is over. Returns whether it stays.
int FXPDLSpaceStuff::RS_updateParticle(void *data, float seconds)
{
    SpaceStuffParticle *particle = (SpaceStuffParticle *)data;
    float life_time = RS_loadShort(particle->life_time, 7);

    life_time -= seconds;
    if (life_time <= 0.0f)
        return 0;
    RS_storeShort(particle->life_time, life_time, 7);

    float distance = RS_loadShort(particle->distance, 6);
    distance += speed * seconds * scale;
    RS_storeShort(particle->distance, distance, 6);
    return 1;
}

inline int RS_isGameStopped() { return RS_gamehubIsStopped() ? 1 : 0; }

// Whether the particles of space are hidden now: while the game stands still, or while the player of this view is not in control of a craft.
int FXPDLSpaceStuff::RS_isHidden()
{
    int is_hidden = RS_isGameStopped();
    PLAYER *player = player_manager->RS_getPlayer(view_index);

    if (!player || RS_playerStateGet(&player->player_state) == PLAYER_IS_DESTROYED || RS_playerStateGet(&player->player_state) == PLAYER_FALLS
        || (RS_playerStateGet(&player->player_state) == PLAYER_IN_SHOT && player->shot_state == PLAYER_SHOT_CUTSCENE))
        is_hidden = 1;
    return is_hidden;
}

// Removes the particles of space of all views.
void RS_fxSpaceStuffFree()
{
    for (int i = 0; i < 4; i++) {
        if (space_stuff_globals.systems[i] != -1)
            PDLManager::RS_remove(space_stuff_globals.systems[i]);
    }
    RS_memClear(&space_stuff_globals, sizeof(space_stuff_globals));
}

// Moves the particles of space of all views for one frame.
void RS_fxSpaceStuffUpdate(float seconds)
{
    for (int view = 0; view < (int)RS_viewGetCount(); view++) {
        if (space_stuff_globals.systems[view] != -1) {
            FXPDLSpaceStuff *system = dynamic_cast<FXPDLSpaceStuff *>(PDLManager::RS_getPtrById(space_stuff_globals.systems[view]));

            if (system)
                system->RS_followCamera(view, seconds);
            else
                space_stuff_globals.systems[view] = -1;
        }
    }
}

// Does nothing. A channel of a cutscene switches it on or off.
void fn_7F588A28(int is_on)
{
}
