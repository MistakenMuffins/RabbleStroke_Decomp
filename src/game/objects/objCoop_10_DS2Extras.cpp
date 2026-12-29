// The classes OBJds2Core, OBJds2CoreAI, OBJds2CoreTowerAI, OBJds2Fire, OBJds2FireAI and more.

class type_info;
#pragma implementation "OBJds2Core"
#pragma implementation "OBJds2CoreAI"
#pragma implementation "OBJds2CoreTowerAI"
#pragma implementation "OBJds2CoreTower"
#pragma implementation "OBJds2Fire"
#pragma implementation "OBJds2FireAI"

#include "audio/events.h"
#include "characters/character.h"
#include "common.h"
#include "effects/ion_sparks.h"
#include "globals.h"
#include "graphics/image.h"
#include "graphics/view.h"
#include "graphics_library.h"
#include "hud/pause.h"
#include "level_data/level_data.h"
#include "levels/level.h"
#include "math/vector.h"
#include "math_asm.h"
#include "models/model.h"
#include "objects/object.h"
#include "objects/object_search.h"
#include "objects/object_table.h"
#include "player/player.h"
#include "shading/movie_screen.h"
#include "shading/tev.h"
#include "shading/texture_projection.h"
#include "weapons/laser.h"

// Makes the ball that the shields of the second Death Star's core are drawn with, if that level is played: a list of commands for the graphics
// chip, the places of its points, and a color for each of its rings. The lowest and the highest ring are transparent.
void RS_ds2ShieldMakeBall()
{
    int part;

    if (RS_fxGetLevel(&part) == 34 && part > 0) {
        int rings = 16;
        int steps = 32;
        int list_size = rings * ((steps * 2 + 2) * 3 + 32) + 128;

        ds2_shield_draw_commands = RS_memAlloc(list_size, 6);
        DCInvalidateRange(ds2_shield_draw_commands, list_size);
        ds2_shield_points = (float *)RS_memAlloc((rings + 1) * steps * sizeof(Vec3), 6);
        ds2_shield_ring_colors = (Color *)RS_memAlloc((rings + 1) * sizeof(Color), 6);

        fn_7F63C184(ds2_shield_draw_commands, list_size);
        int ring;
        int step;
        for (ring = 0; ring < rings; ring++) {
            GXBegin(0x98, 0, (u16)(steps * 2 + 2)); // the triangle strip between two rings
            for (step = 0; step < steps; step++) {
                RS_writeIndex(step + (ring + 1) * steps);
                RS_writeByteIndex(ring + 1);
                RS_writeIndex(step + ring * steps);
                RS_writeByteIndex(ring);
            }
            RS_writeIndex((ring + 1) * steps);
            RS_writeByteIndex(ring + 1);
            RS_writeIndex(ring * steps);
            RS_writeByteIndex(ring);
        }
        ds2_shield_draw_commands_size = fn_7F63C24C();

        float *point = ds2_shield_points;
        float turn = 6.28318548f / steps;
        float tilt = 0.785398185f / (rings >> 1);
        for (ring = 0; ring <= rings; ring++) {
            float radius;
            float height = fn_8003DD68(&radius, tilt * (ring - (rings >> 1)));
            for (step = 0; step < steps; step++) {
                float cosine;
                float sine = fn_8003DD68(&cosine, turn * step);
                *point++ = sine * radius;
                *point++ = height;
                *point++ = cosine * radius;
            }
        }
        DCFlushRange(ds2_shield_points, (rings + 1) * steps * sizeof(Vec3));

        RS_memSet(ds2_shield_ring_colors, 110, rings * sizeof(Color));
        ds2_shield_ring_colors[0].a = 0;
        ds2_shield_ring_colors[rings].a = 0;
        DCFlushRange(ds2_shield_ring_colors, rings * sizeof(Color));
    }
}

// Sets up the shield of the second Death Star's core. Its lightning turns at random.
void RS_ds2ShieldInit(Ds2Shield *shield)
{
    for (unsigned int i = 0; i < DS2_SHIELD_LAYERS; i++) {
        shield->angles[i].u.values[0] = RS_randByte() * (360.0f / 255.0f);
        shield->angles[i].u.values[1] = RS_randByte() * (360.0f / 255.0f);
        shield->angles[i].u.values[2] = RS_randByte() * (360.0f / 255.0f);
        shield->turn_speeds[i].u.values[0] = RS_randByte() * (1000.0f / 255.0f) - 500.0f;
        shield->turn_speeds[i].u.values[1] = RS_randByte() * (1000.0f / 255.0f) - 500.0f;
        shield->turn_speeds[i].u.values[2] = RS_randByte() * (1000.0f / 255.0f) - 500.0f;
    }
    shield->ball_alpha = 1.0f;
    shield->beam_alpha = 1.0f;
    shield->size = 1.0f;
    shield->growth = 3.0f;
    shield->ball_time = 1.5f;
    shield->ball_fade = 0.6666667f;
    shield->beam_fade = 6.0f;
    shield->is_on = 1;
}

// Updates the shield of the second Death Star's core for one frame. Once the core is destroyed, it grows and fades away: first the beam below it.
void RS_ds2ShieldUpdate(Ds2Shield *shield, float seconds)
{
    if (!shield->is_on)
        return;

    if (is_ds2_core_destroyed) {
        shield->size += shield->growth * seconds;
        if (shield->ball_time <= 0.0f)
            shield->ball_alpha = RS_clamp(shield->ball_alpha - shield->ball_fade * seconds, 0.0f, 1.0f);
        else
            shield->ball_time -= seconds;
        shield->beam_alpha = RS_clamp(shield->beam_alpha - shield->beam_fade * seconds, 0.0f, 1.0f);
        if (shield->size > 15.0f)
            shield->is_gone = 1;
    }

    for (unsigned int i = 0; i < DS2_SHIELD_LAYERS; i++)
        shield->angles[i].RS_setAlong(shield->angles[i], shield->turn_speeds[i], frame_seconds);
    shield->shake_x = (RS_randInt() & 0xffff) * (0.2f / 65535.0f) - 0.1f;
    shield->shake_y = (RS_randInt() & 0xffff) * (0.2f / 65535.0f) - 0.1f;
    RS_ds2ShieldHurtPlayers(shield);
}

// The shield of the second Death Star's core hurts the players who are too near to it.
void RS_ds2ShieldHurtPlayers(Ds2Shield *shield)
{
    for (unsigned int i = 0; i < current_game->player_count; i++) {
        PLAYERinfo &info = player_manager->entries[i];
        if (!info.player)
            continue;
        R3Object *object = info.object;
        if (!object)
            continue;

        Vec3 way;
        const float radius = 200.0f;
        const float damage = 150.0f; // per second
        static Vec3 middle = VEC3(21.995f, -820.355f, -24.661f); // of the shield, from the place of the tower
        Vec3 place;

        place.RS_setSum(shield->object->transform.position, middle);
        way.RS_setDifference(object->transform.position, place);
        if (RS_vec3Length(&way) > radius)
            return; // BUG (probably): the players after this one are not hurt then, even if they are near enough

        float hurt = frame_seconds * damage;
        Message message;
        RS_initMessage(message);
        message.damage = 0;
        message.damage = (int)hurt;
        RS_objectSendMessageByHandle(&message, object->WObject::handle);
    }
}

// Draws the shield of the second Death Star's core: the ball around the tower and the beam that it stands on. Both are the same rings of points
// (RS_ds2ShieldMakeBall), with five layers of the lightning that ion weapons have.
void RS_ds2ShieldDraw(Ds2Shield *shield)
{
    if (!shield->is_on)
        return;

    RS_ionSparksSetupDraw(shield->angles, shield->shake_x + 0.6f, shield->shake_y + 1.0f, 0);
    fn_7F63B978(0, 0, 0, 4);
    fn_7F63B978(1, 1, 0, 4);
    fn_7F63B978(2, 2, 0, 4);
    fn_7F63B978(3, 3, 0, 4);
    fn_7F63B978(4, 4, 0, 4);
    setTevColor(0, 15, 11, 8, 15, 0, 0, 1, 0, 0);
    setTevColor(1, 15, 11, 8, 0, 0, 0, 1, 0, 0);
    setTevColor(2, 15, 11, 8, 0, 0, 0, 1, 0, 0);
    setTevColor(3, 15, 11, 8, 0, 0, 0, 1, 0, 0);
    setTevColor(4, 15, 11, 8, 0, 0, 0, 1, 0, 0);
    setTevAlpha(0, 7, 7, 7, 7, 0, 0, 1, 0, 0);
    setTevAlpha(1, 7, 7, 7, 7, 0, 0, 1, 0, 0);
    setTevAlpha(2, 7, 7, 7, 7, 0, 0, 1, 0, 0);
    setTevAlpha(3, 7, 7, 7, 7, 0, 0, 1, 0, 0);
    setTevAlpha(4, 7, 7, 7, 7, 0, 0, 1, 0, 0);

    Matrix34 place;
    Matrix34 scale;
    Matrix34 matrix;
    Color color;

    color.a = (u8)(shield->ball_alpha * 255.0f);
    GXSetChanAmbColor(2, color);
    fn_7F63965C(2, 1, 0, 1, 0, 2, 1);
    GXSetNumChans(1);
    GXSetCullMode(0);
    GXClearVtxDesc();
    GXSetVtxDesc(9, 3);
    GXSetVtxDesc(11, 2);
    GXSetVtxAttrFmt(0, 9, 1, 4, 0);
    GXSetVtxAttrFmt(0, 11, 1, 5, 0);
    GXSetCurrentMtx(0);
    PSMTXConcat(place, current_view->camera->view_matrix[0], shield->object->matrix);

    RS_mtxFromScaleFactors(scale, shield->size * 200.0f, ((shield->size - 1.0f) * 0.5f + 1.0f) * 140.0f, shield->size * 200.0f);
    fn_8003ED90(scale, 21.995f, -820.355f, -24.661f);
    PSMTXConcat(matrix, place, scale);
    GXLoadPosMtxImm(matrix, 0);
    GXSetClipMode(0);
    fn_7F637410(9, ds2_shield_points, sizeof(Vec3));
    fn_7F637410(11, ds2_shield_ring_colors, sizeof(Color));
    GXCallDisplayList(ds2_shield_draw_commands, ds2_shield_draw_commands_size);

    static const Matrix34 beam_texture = {
        { 0.3f, 0.0f, 0.0f, 0.5f },
        { 0.0f, -0.9f, 0.0f, 0.5f },
        { 0.0f, 0.0f, 0.0f, 1.0f },
    };
    color.a = (u8)(shield->beam_alpha * 255.0f);
    GXSetChanAmbColor(2, color);
    GXLoadTexMtxImm(beam_texture, 118, 0);
    RS_mtxFromScaleFactors(scale, 15.0f, 150.0f, 15.0f);
    fn_8003ED90(scale, 21.995f, -800.355f, -24.661f);
    PSMTXConcat(matrix, place, scale);
    GXLoadPosMtxImm(matrix, 0);
    GXSetClipMode(0);
    fn_7F637410(9, ds2_shield_points, sizeof(Vec3));
    fn_7F637410(11, ds2_shield_ring_colors, sizeof(Color));
    GXCallDisplayList(ds2_shield_draw_commands, ds2_shield_draw_commands_size);
}

// Draws the fire in the second Death Star: a movie of flames that fills the screen. A round picture is the mask for it, and
// is used three times: turned one way, turned the other way, and turned twice as far. The nearer the camera, the stronger is the fire.
void RS_ds2FireDrawMovie(OBJds2Fire *fire)
{
    if (RS_gamehubWasEndRequested())
        return;

    float distance = RS_vec3Distance(&fire->transform.position, &current_view->camera->position);
    if (distance > fire->far_distance)
        return;
    float scale;
    if (distance < fire->near_distance)
        scale = 1.0f;
    else
        scale = 1.0f - (distance - fire->near_distance) / (fire->far_distance - fire->near_distance);
    scale *= 1.5f;

    Matrix34 half;
    Matrix34 forward;
    Matrix34 back;
    Matrix34 twice;
    float sine = sinf(fire->angle);
    float cosine = cosf(fire->angle);
    RS_mtxFromScaleFactors(half, 0.5f, 0.5f, 0.0f);
    forward[0][0] = scale * cosine;
    forward[0][1] = scale * -sine;
    forward[0][2] = 0.0f;
    forward[0][3] = 0.5f;
    forward[1][0] = scale * sine;
    forward[1][1] = scale * cosine;
    forward[1][2] = 0.0f;
    forward[1][3] = 0.5f;
    back[0][0] = scale * cosine;
    back[0][1] = scale * sine;
    back[0][2] = 0.0f;
    back[0][3] = 0.5f;
    back[1][0] = scale * -sine;
    back[1][1] = scale * cosine;
    back[1][2] = 0.0f;
    back[1][3] = 0.5f;
    twice[0][0] = scale * cosf(fire->angle * 2.0f);
    twice[0][1] = scale * -sinf(fire->angle * 2.0f);
    twice[0][2] = 0.0f;
    twice[0][3] = 0.5f;
    twice[1][0] = scale * sinf(fire->angle * 2.0f);
    twice[1][1] = scale * cosf(fire->angle * 2.0f);
    twice[1][2] = 0.0f;
    twice[1][3] = 0.5f;
    GXLoadTexMtxImm(half, 30, 1);
    GXLoadTexMtxImm(forward, 33, 1);
    GXLoadTexMtxImm(back, 36, 1);
    GXLoadTexMtxImm(twice, 39, 1);
    RS_shadingResetMaterial(shading_state);

    StageCounters counters;
    Material material;
    RS_memClear(&material, sizeof(material));
    material.movie_brightness = 255;
    if (current_movie_screen->is_closing || current_movie_screen->video == -1)
        return;

    TextureProjections *projections = texture_projections;
    projections->items[0].RS_reset();
    projections->items[0].RS_setMatrixId(30);

    RS_stageCountersClear(&counters);
    RS_movieShadersAddMovieLookup(&counters, &material, 0);
    int stage = counters.tev_stage;
    int map = counters.texture_map;
    int coord = counters.tex_coord;
    RS_stageCountersAdd(&counters, 3, 3, 1, 0);
    GXSetTexCoordGen2(coord, 1, 5, 33, 0, 125);
    GXSetTexCoordGen2(coord + 1, 1, 5, 36, 0, 125);
    GXSetTexCoordGen2(coord + 2, 1, 5, 39, 0, 125);
    fn_7F63A210(fire->texture, map);
    fn_7F63B978(stage, coord, map, 255);
    fn_7F63B978(stage + 1, coord + 1, map, 255);
    fn_7F63B978(stage + 2, coord + 2, map, 255);
    setTevColor(stage, 15, 15, 15, 0, 0, 0, 1, 0, 0);
    setTevColor(stage + 1, 15, 15, 15, 0, 0, 0, 1, 0, 0);
    setTevColor(stage + 2, 15, 15, 15, 0, 0, 0, 1, 0, 0);
    setTevAlpha(stage, 7, 7, 7, 4, 0, 0, 1, 0, 0);
    setTevAlpha(stage + 1, 7, 0, 4, 7, 0, 0, 1, 0, 0);
    setTevAlpha(stage + 2, 7, 0, 4, 7, 0, 0, 1, 0, 0);
    RS_stageCountersApply(&counters);

    GXSetAlphaCompare(7, 0, 0, 7, 0);
    GXSetZCompLoc(1);
    GXSetBlendMode(1, 4, 5, 5);
    GXSetZMode(0, 7, 0);
    GXSetCullMode(0);
    GXSetCurrentMtx(60);
    GXClearVtxDesc();
    GXSetVtxDesc(9, 1);
    GXSetVtxDesc(13, 1);
    GXSetVtxDesc(14, 1);
    GXSetVtxAttrFmt(0, 9, 0, 4, 0);
    GXSetVtxAttrFmt(0, 13, 1, 4, 0);
    GXSetVtxAttrFmt(0, 14, 1, 4, 0);

    float top = 240.0f;
    float right = 320.0f;
    GXBegin(128, 0, 4);
    RS_writeFlatPosition(-right, top);
    RS_writeTexCoordFloat(0.0f, 1.0f);
    RS_writeTexCoordFloat(-0.5f, 0.25f);
    RS_writeFlatPosition(right, top);
    RS_writeTexCoordFloat(1.0f, 1.0f);
    RS_writeTexCoordFloat(0.5f, 0.25f);
    RS_writeFlatPosition(right, -top);
    RS_writeTexCoordFloat(1.0f, 0.0f);
    RS_writeTexCoordFloat(0.5f, -0.25f);
    RS_writeFlatPosition(-right, -top);
    RS_writeTexCoordFloat(0.0f, 0.0f);
    RS_writeTexCoordFloat(-0.5f, -0.25f);
}

// Makes a fire of the second Death Star, or returns 0 when the level ends or a cutscene plays. Those that are there already go away.
OBJds2FireAI *OBJds2FireAI::RS_alloc(int priority)
{
    if (RS_gamehubWasEndRequested() || RS_csServicesIsRequested(&current_game->cutscenes) || RS_csServicesIsPlaying(&current_game->cutscenes))
        return 0;

    ds2_fire_count++;
    if (ds2_fire_count > 1u) {
        ObjectIterator iterator;
        for (int handle = RS_objectIterFirst(GRP_FX_POST_ORTHOGONAL_RENDER, &iterator); handle != NO_HANDLE; handle = RS_objectIterNext(&iterator)) {
            if (dynamic_cast<OBJds2FireAI *>(RS_handleToObject(handle)))
                RS_objectRemoveByHandle(handle);
        }
    }
    return new OBJds2FireAI(priority);
}

void OBJds2Core::RS_showHit(Message *message)
{
    RS_eventPlayFromHitAtObject(this, message, "VFX_ds2coreHit");
    RS_hitPlaySound(message);
}

int OBJds2Core::RS_destroyed(Message *)
{
    RS_simpleObjectRemoveShadow(this);
    return 1;
}

OBJds2CoreAI *OBJds2CoreAI::RS_create(int type)
{
    return new OBJds2CoreAI(type);
}

// Sets up the core of the second Death Star: its AI and its type.
void OBJds2CoreAI::RS_init(L3Dobject *l3d_obj)
{
    OBJsimple::l3d_obj = l3d_obj;
    RS_aiInit(l3d_obj, AI_SETS_ALL, 0);
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
}

int OBJds2CoreAI::RS_handleMessage(Message *message)
{
    RS_takeHit(message, 0);
}

int OBJds2CoreAI::RS_destroyObject(Message *message)
{
    return RS_destroy(message);
}

// Frees the ball of the shields that RS_ds2ShieldMakeBall has made.
void RS_ds2ShieldFreeBall()
{
    int part;

    if (RS_fxGetLevel(&part) == 34 && part > 0) {
        RS_memFree(ds2_shield_draw_commands);
        RS_memFree(ds2_shield_points);
        RS_memFree(ds2_shield_ring_colors);
    }
}

OBJds2CoreTowerAI *OBJds2CoreTowerAI::RS_create(int type)
{
    return new OBJds2CoreTowerAI(type);
}

// Deletes a tower of the second Death Star, as with all simple objects.
void OBJds2CoreTowerAI::RS_delete()
{
    OBJsimple::RS_delete();
}

// Sets up a tower in the core of the second Death Star: its AI and its types. The one in the middle has the shield; the bent one is under the
// lightning of an ion weapon in the first part of the level.
void OBJds2CoreTowerAI::RS_init(L3Dobject *l3d_obj)
{
    int part;

    OBJsimple::l3d_obj = l3d_obj;
    RS_aiInit(l3d_obj, AI_SETS_ALL, 0);
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);

    const char *vrml = l3d_obj->RS_getCommon()->vrml;
    RS_fxGetLevel(&part);
    is_ds2_core_destroyed = 0;
    if (RS_stringCompareNoCase(vrml, "grndDS2CoreInteriorTower2") == 0) {
        RS_objectAddType(this, GRP_LASER_IONFX);
        RS_ds2ShieldInit(&shield);
    } else if (RS_stringCompareNoCase(vrml, "grndDS2CoreInteriorTowerBent") == 0) {
        if (part == 1)
            RS_ionSparksAdd(WObject::handle, 4, 0);
    }
}

// Updates a tower in the core of the second Death Star for one frame: its AI and its shield. When the shield is gone, the tower is removed.
void OBJds2CoreTowerAI::RS_update()
{
    RS_aiUpdate(frame_seconds);
    RS_ds2ShieldUpdate(&shield, frame_seconds);
    if (shield.is_gone)
        RS_objectRemove(this);
}

// Draws a tower in the core of the second Death Star. Its shield is drawn with mode 5.
void OBJds2CoreTowerAI::RS_draw(int mode)
{
    RS_objectDrawModel(*this, mode, model_handle);
    if (mode == 5)
        RS_ds2ShieldDraw(&shield);
}

int OBJds2CoreTowerAI::RS_handleMessage(Message *message)
{
    RS_takeHit(message, 0);
}

// The AI of a tower in the core of the second Death Star learns that it is destroyed: the shield goes away, and the tower gets its destroyed model. Returns
// whether there is one.
int OBJds2CoreTowerAI::RS_destroyObject(Message *message)
{
    is_ds2_core_destroyed = 1;
    return RS_destroy(message);
}

// Turns the fire in the second Death Star for one frame.
void OBJds2Fire::RS_update()
{
    angle += frame_seconds * 2.1991148f;
    if (angle >= 6.28318548f)
        angle -= 6.28318548f;
}

// Draws the fire in the second Death Star: with mode 3 the movie of it, which RS_ds2FireDrawMovie does.
void OBJds2Fire::RS_draw(int mode)
{
    if (mode != 3)
        RS_objectDrawModel(*this, mode, model_handle);
    else
        RS_ds2FireDrawMovie(this);
}

// There are no fires in the second Death Star yet.
int OBJds2FireAI::RS_load()
{
    ds2_fire_count = 0;
    return 0;
}

// Sets up the fire in the second Death Star: from how far it is to be seen, the picture that makes it round, and the movie that it shows.
void OBJds2FireAI::RS_init(L3Dobject *l3d_obj)
{
    OBJsimple::l3d_obj = l3d_obj;
    RS_aiInit(l3d_obj, AI_SETS_ALL, 0);
    far_distance = ((L3Dds2Fire *)l3d_obj)->far_distance;
    near_distance = ((L3Dds2Fire *)l3d_obj)->near_distance;
    unk_178 = 0;
    angle = 0.0f;
    RS_objectAddType(this, GRP_FX_POST_ORTHOGONAL_RENDER);

    TextureFile *file = RS_textureFind("circleFireMask", 0);
    texture = new LoadedTexture;
    RS_textureInit(texture, file, 1);
    RS_movieShadersStartMovie("rogue3/NewFire.movie", 17);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
}

// Deletes the fire in the second Death Star, with its picture.
void OBJds2FireAI::RS_delete()
{
    LoadedTexture *texture = this->texture;

    if (texture) {
        RS_textureFree(texture);
        delete texture;
    }
    OBJsimple::RS_delete();
    ds2_fire_count--;
}

// It goes around 0.35 times in a second.
static inline void RS_turnFire(OBJds2Fire *fire, float seconds)
{
    fire->angle += seconds * 2.1991148f;
    if (fire->angle >= 6.28318548f)
        fire->angle -= 6.28318548f;
}

// Updates the fire in the second Death Star that has an AI for one frame.
void OBJds2FireAI::RS_update()
{
    RS_aiUpdate(frame_seconds);
    RS_turnFire(this, frame_seconds);
}

// Something hits the fire in the second Death Star: only messages with a type above 7 remove it.
int OBJds2FireAI::RS_handleMessage(Message *message)
{
    if (message->type > 7) {
        RS_objectRemove(this);
        return 0;
    }
    return -1;
}
