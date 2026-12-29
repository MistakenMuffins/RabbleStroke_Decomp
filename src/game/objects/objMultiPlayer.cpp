// The classes OBJmultiPlayerTAG_Base, OBJmultiPlayerTAG_BuildingAI and OBJplayerVsModeSettings.

class type_info;
#pragma implementation "OBJmultiPlayerTAG_Base"
#pragma implementation "OBJmultiPlayerTAG_BuildingAI"
#pragma implementation "OBJplayerVsModeSettings"

#include "audio/events.h"
#include "characters/character.h"
#include "common.h"
#include "cutscene/cutscene.h"
#include "globals.h"
#include "graphics/view.h"
#include "graphics_library.h"
#include "hud/hud.h"
#include "hud/pause.h"
#include "hud/target_computer.h"
#include "level_data/level_data.h"
#include "level_data/level_objects.h"
#include "level_data/object_create.h"
#include "levels/level.h"
#include "main/saved_game.h"
#include "math_asm.h"
#include "menus/frontend.h"
#include "objects/multiplayer.h"
#include "objects/object.h"
#include "objects/object_table.h"
#include "player/player.h"
#include "player/stats.h"
#include "shading/tev.h"
#include "shading/text_images.h"
#include "shading/texts.h"
#include "stdlib.h"
#include "vehicles/select_craft.h"

inline void RS_makeLater(unsigned int handle)
{
    L3Dobject *l3d_obj = RS_l3dFromHandle(handle);
    if (!l3d_obj)
        return;
    L3Dcommon *common = l3d_obj->RS_getCommon();
    if (common)
        common->flags |= L3D_COMMON_NEVER_FAR;
}

// Nothing that the stages of a base bring is made at the start of a level: the base does it later.
int OBJmultiPlayerTAG_Base::RS_load(L3Dobject *l3d_obj)
{
    for (unsigned int i = 0; i < BASE_STAGE_COUNT; i++) {
        BaseStage stage;

        RS_baseGetStage(&stage, static_cast<BaseSettings *>(l3d_obj), i);
        RS_makeLater(stage.building);
        RS_makeLater(stage.guards[0]);
        RS_makeLater(stage.guards[1]);
    }
    return 0;
}

// Sets up a base from its level data: it is free and nothing has been built, unless the level data gives it to a team.
void OBJmultiPlayerTAG_Base::RS_init(L3Dobject *settings)
{
    this->settings = (BaseSettings *)settings;
    RS_craftSelectInitSymbol(this);
    RS_l3dGetTransform(&RS_changeTransform(), settings);
    RS_applyTransform();
    RS_craftSelectSetSymbolModel(this, this->settings->model_name, 0, 0);
    RS_objectAddType(this, GRP_CRAFT_SWITCH);
    RS_objectAddDrawFlags(this, 0, DRAW_LATE);
    RS_objectAddType(this, GRP_RADAR_BLUE);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);

    symbol_size = this->settings->size.u.values[0];
    far_distance = 300.0f;
    near_distance = 150.0f;
    far_growth = 0.0f;
    far_height = 0.0f;
    bar_position = this->settings->position;
    shown_stage = 0.0f;
    stage_time_left = 0.0f;
    bar_half_width = 20.0f;
    bar_half_height = 2.0f;
    bar_near_distance = 300.0f;
    bar_growth = 0.001f;
    symbol_colors = 4;
    owner = -1;
    stage = 0;
    team = 0;
    RS_objectSetHealth(this, 0, 0);
    for (unsigned int i = 0; i < BASE_STAGE_COUNT; i++) {
        building_handles[i] = -1;
        guard_handles[i][1] = -1;
        guard_handles[i][0] = -1;
        unk_1b8[i] = 0.0f;
    }
    RS_baseStartStage(this, 0, -1, 0, 1);
    if (this->settings->first_team != 0) {
        for (unsigned int i = 1; i <= this->settings->first_stage; i++)
            RS_baseSetTeam(this, this->settings->first_team, i, 1);
    }
    RS_objectAddDrawFlags(this, 0, DRAW_SINKS);
}

// Updates a base of the versus mode for one frame: its symbol turns, players can capture it, it is built up, and its owner gets
// points for it.
void OBJmultiPlayerTAG_Base::RS_update()
{
    OBJcraftSelect::RS_update();

    symbol_angle[0] = RS_remainder(symbol_angle[0] - frame_seconds * 35.0f, 360.0f);
    symbol_angle[1] = RS_remainder(symbol_angle[0] - frame_seconds * 35.0f, 360.0f);

    RS_baseUpdateCapture(this);
    RS_baseUpdateStage(this);

    if (owner >= 0 && stage > 1) {
        point_time_left -= frame_seconds;
        if (point_time_left <= 0.0f) {
            OBJplayerVsModeSettings *settings = RS_versusModeGet();

            if (settings && this->settings->point_kind != BASE_NO_POINTS)
                RS_versusModeGivePoints(settings, owner, this->settings->point_kind);
            point_time_left += this->settings->point_time;
        }
    }
    if (stage > 1) {
        float highest = stage - 1;

        shown_stage = RS_min(shown_stage + frame_seconds * 0.5f, highest);
    }
}

// Draws the health bar of a base of the versus mode: it always faces the camera, and gets larger when it is far away.
void OBJmultiPlayerTAG_Base::RS_draw(int mode)
{
    if (mode != 2)
        return;

    OBJcraftSelect::RS_draw(2);
    if (shown_stage > 0.0f) {
        ViewCamera *camera = current_view->camera;

        if (RS_sphereInView(&transform.position, 20.0f, &camera->planes)) {
            float growth = RS_max(RS_vec3Distance(&bar_position, &camera->draw_position) - bar_near_distance, 0.0f)
                * bar_growth;
            float health = (float)this->health / full_health;
            Matrix34 matrix;
            Matrix34 scale;
            const Color *colors = base_colors;
            Color color;

            RS_colorLerp(&color, &colors[BAR_FULL], &colors[BAR_EMPTY], health);
            color.a = 255;

            float half_width = bar_half_width;

            float *y_row = matrix[1];
            float *z_row = matrix[2];

            __builtin_memcpy(matrix, camera->facing_matrix[0], sizeof(Matrix34));
            RS_setLastColumn(matrix[0], y_row, z_row, bar_position);
            RS_mtxFromScale(scale, growth + 1.0f);
            PSMTXConcat(matrix, matrix, scale);
            PSMTXConcat(matrix, camera->view_matrix[0], matrix);

            RS_baseDrawBar(this, matrix, -half_width - 0.5f, half_width + 0.5f, bar_half_height + 0.5f, &colors[BAR_FRAME]);
            RS_baseDrawBar(this, matrix, -half_width, half_width, bar_half_height, &colors[BAR_BACKGROUND]);
            RS_baseDrawBar(this, matrix, -half_width, half_width * (health - 0.5f) * 2.0f, bar_half_height, &color);
        }
    }
}

// Draws a rectangle in one color; for the health bar of a base.
void RS_baseDrawBar(OBJmultiPlayerTAG_Base *base, Matrix34 matrix, float left, float right, float half_height, const Color *color)
{
    RS_shadingResetMaterial(shading_state);
    GXLoadPosMtxImm(matrix, 0);
    GXLoadNrmMtxImm(matrix, 0);
    GXSetCurrentMtx(0);
    fn_7F63965C(4, 0, 0, 0, 0, 2, 2);
    GXSetNumChans(1);
    GXSetBlendMode(0, 1, 1, 0);
    GXSetZMode(1, 3, 1);
    GXSetCullMode(0);
    GXClearVtxDesc();
    GXSetVtxDesc(9, 1);
    GXSetVtxDesc(10, 0);
    GXSetVtxDesc(13, 0);
    GXSetVtxAttrFmt(0, 9, 1, 4, 0);
    setTevColor(0, 15, 2, 12, 15, 0, 0, 1, 0, 0);
    setTevAlpha(0, 7, 7, 7, 1, 0, 0, 1, 0, 0);
    fn_7F63B978(0, 255, 255, 4);
    GXSetNumTexGens(0);
    GXSetNumTevStages(1);
    if (color->a != 255) {
        GXSetBlendMode(1, 4, 5, 15);
        GXSetZMode(1, 3, 0);
    }
    GXSetTevColor(1, *color);
    GXSetClipMode(0);
    GXBegin(0xa0, 0, 4);
    RS_writePosition(left, half_height, 0.0f);
    RS_writePosition(right, half_height, 0.0f);
    RS_writePosition(right, -half_height, 0.0f);
    RS_writePosition(left, -half_height, 0.0f);
    if (color->a != 255) {
        GXSetBlendMode(0, 4, 5, 15);
        GXSetZMode(1, 3, 1);
    }
}

// A base gets a message. Shots of the other team take its health; when that is gone, the buildings and guards of all stages from 1 on are
// destroyed and it is free again. A script of the level runs each time.
int OBJmultiPlayerTAG_Base::RS_handleMessage(Message *message)
{
    Message destroy;
    R3Object *object;

    RS_initMessage(destroy);

    object = RS_handleToObject(message->sender_handle);
    if (object && affiliation == object->affiliation)
        return -1;

    if (health > 0 && !RS_objectChangeHealth(this, -message->damage, 0)) {
        destroy = *message;
        destroy.type = 8;
        destroy.damage = 100000;
        for (unsigned int i = 1; i < BASE_STAGE_COUNT; i++) {
            object = RS_baseGetBuilding(this, i);
            if (object)
                object->RS_handleMessage(&destroy);

            object = RS_baseGetGuard(this, i, 0);
            if (object) {
                object->RS_handleMessage(&destroy);
                RS_objectRemove(RS_baseGetGuard(this, i, 0));
            }
            object = RS_baseGetGuard(this, i, 1);
            if (object) {
                object->RS_handleMessage(&destroy);
                RS_objectRemove(RS_baseGetGuard(this, i, 1));
            }
            building_handles[i] = -1;
            guard_handles[i][0] = -1;
            guard_handles[i][1] = -1;
        }
        shown_stage = 0.0f;
        RS_baseSetTeam(this, 0, 0, 0);
        RS_eventPlay("player_craft_capture_flag");
    }
    if (settings->hit_script)
        RS_scriptRun(settings->RS_getAddress(settings->hit_script), 1, settings, settings);
    return -1;
}

// The first player who touches a free base captures it. Its symbol fades in until then, and out afterwards.
void RS_baseUpdateCapture(OBJmultiPlayerTAG_Base *base)
{
    const Sphere *sphere = base->RS_getSphere();
    unsigned int i;

    if (base->stage > 0) {
        for (i = 0; i < player_manager->RS_getCount(); i++)
            base->opacity[i] = RS_max(base->opacity[i] - frame_seconds * 2.0f, 0.0f);
    } else {
        for (i = 0; i < player_manager->RS_getCount(); i++) {
            base->opacity[i] = RS_min(base->opacity[i] + frame_seconds * 2.0f, 1.0f);

            PLAYER *player = player_manager->RS_getPlayer(i);

            if (!RS_playerStateGet(&player->player_state) && i != base->owner) {
                const Sphere *other = player->RS_getObject()->RS_getSphere();

                if (RS_vec3Distance(&sphere->center, &other->center) <= sphere->radius + other->radius) {
                    base->owner = i;
                    RS_baseSetTeam(base, i == 0 ? 2 : 3, 1, 0);
                    RS_eventPlay("player_craft_capture_flag");
                }
            }
        }
    }
}

// Gives a base to a team (2 or 3, anything else: none) and starts a stage of it.
void RS_baseSetTeam(OBJmultiPlayerTAG_Base *base, int team, int stage, int is_quiet)
{
    R3Object *owner = 0;
    int owner_handle = -1;

    base->team = team;
    base->owner = -1;
    base->point_time_left = base->settings->point_time;
    base->symbol_colors = 4;
    switch (team) {
    case 2:
        base->ai_mode = *RS_playerFindStart(0)->RS_getAiModePart();
        base->owner = 0;
        base->symbol_colors = 3;
        owner = player_manager->RS_getPlayer(0)->RS_getObject();
        owner_handle = owner->handle;
        break;
    case 3:
        base->ai_mode = *RS_playerFindStart(1)->RS_getAiModePart();
        base->symbol_colors = 1;
        base->owner = 1;
        owner = player_manager->RS_getPlayer(1)->RS_getObject();
        owner_handle = owner->handle;
        break;
    default:
        base->ai_mode.side = L3D_SIDE_IMPERIAL;
        base->ai_mode.radar_color = 0;
        base->ai_mode.mode = 7;
        break;
    }
    base->ai_mode.radar_color = 4;
    base->ai_mode.mode = 0;
    base->affiliation = owner ? owner->affiliation : SIDE_NEUTRAL;
    RS_baseStartStage(base, stage, owner_handle, 0, is_quiet);
    if (stage == 0) {
        for (unsigned int i = 0; i < BASE_STAGE_COUNT; i++) {
            if (RS_baseGetBuilding(base, i))
                RS_baseBuildingSetTeam(RS_baseGetBuilding(base, i), base->handle, base->team);
        }
    }
}

// Starts the next stage of a base when it is time. At the last one it only runs the script again and gets its health.
void RS_baseUpdateStage(OBJmultiPlayerTAG_Base *base)
{
    if (base->stage == 0)
        return;
    base->stage_time_left -= frame_seconds;
    if (base->stage_time_left > 0.0f)
        return;

    if (base->stage == BASE_LAST_STAGE)
        RS_baseStartStage(base, BASE_LAST_STAGE, base->owner >= 0 ? player_manager->RS_getPlayer(base->owner)->RS_getObject()->handle : -1, 1, 0);
    else
        RS_baseStartStage(base, base->stage + 1, base->owner >= 0 ? player_manager->RS_getPlayer(base->owner)->RS_getObject()->handle : -1, 0, 0);

    if (base->stage > 1) {
        for (unsigned int i = 0; i < BASE_STAGE_COUNT; i++) {
            if (RS_baseGetBuilding(base, i))
                RS_baseBuildingSetTeam(RS_baseGetBuilding(base, i), base->handle, base->team);
        }
    }
}

// Lets an object of the level data be made, on the side of the base.
inline void RS_prepareForBase(L3Dobject *l3d_obj, L3Dcommon *common, const OBJmultiPlayerTAG_Base *base)
{
    common->flags &= ~(L3D_COMMON_IS_DESTROYED | L3D_COMMON_IS_GONE);
    L3DaiModePart *ai_mode = l3d_obj->RS_getAiModePart();
    if (ai_mode)
        *ai_mode = base->ai_mode;
}

// Starts a stage of a base: makes its building and guards, runs its script, gives the base its health, and works out where its health
// bar is: above the highest building.
void RS_baseStartStage(OBJmultiPlayerTAG_Base *base, int stage, int sender_handle, int is_complete, int is_quiet)
{
    BaseStage data;
    L3Dobject *l3d_obj;

    if (stage == 0) {
        base->team = 0;
        base->owner = -1;
    }
    RS_baseGetStage(&data, base->settings, stage);
    if (!is_complete) {
        l3d_obj = RS_l3dFromHandle(data.building);
        if (l3d_obj) {
            L3Dcommon *common = l3d_obj->RS_getCommon();
            if (common) {
                RS_prepareForBase(l3d_obj, common, base);
                base->building_handles[stage] = RS_objectCreateFromRecord(l3d_obj);
                base->unk_1b8[stage] = 0.0f;
                if (RS_baseGetBuilding(base, stage))
                    RS_baseBuildingSetTeam(RS_baseGetBuilding(base, stage), base->handle, base->team);
            }
        }
        l3d_obj = RS_l3dFromHandle(data.guards[0]);
        if (l3d_obj) {
            L3Dcommon *common = l3d_obj->RS_getCommon();
            if (common) {
                RS_prepareForBase(l3d_obj, common, base);
                base->guard_handles[stage][0] = RS_objectCreateFromRecord(l3d_obj);
            }
        }
        l3d_obj = RS_l3dFromHandle(data.guards[1]);
        if (l3d_obj) {
            L3Dcommon *common = l3d_obj->RS_getCommon();
            if (common) {
                RS_prepareForBase(l3d_obj, common, base);
                base->guard_handles[stage][1] = RS_objectCreateFromRecord(l3d_obj);
            }
        }
    }
    if (data.script && !is_quiet)
        RS_scriptRunByHandle(data.script, 1, base->settings, sender_handle);
    base->stage_time_left = data.time;
    RS_objectSetHealth(base, stage ? base->health + data.health : 0, 0);
    base->stage = stage;

    float highest = base->RS_seeTransform().position.u.values[1];
    int i = 0;

    base->full_health = 0;
    for (; i <= stage; i++) {
        RS_baseGetStage(&data, base->settings, i);
        base->full_health += data.health;

        OBJmultiPlayerTAG_BuildingAI *building = RS_baseGetBuilding(base, i);
        Transform box;
        if (building && building->RS_calcBox(&box)) {
            Vec3 corner;
            RS_transformPoint(&box, &corner, &box.velocity);
            if (corner.u.values[1] > highest)
                highest = corner.u.values[1];
        }
    }
    base->bar_position.RS_set(base->RS_seeTransform().position.u.values[0], highest + 10.0f, base->RS_seeTransform().position.u.values[2]);
}

// Sets up a building of a base from its level data.
void OBJmultiPlayerTAG_BuildingAI::RS_init(L3Dobject *l3d_obj)
{
    RS_simpleObjectInit(this, l3d_obj);

    L3DaiModePart *ai_mode = l3d_obj->RS_getAiModePart();
    if (ai_mode) {
        switch (ai_mode->side) {
        case L3D_SIDE_IMPERIAL: affiliation = SIDE_IMPERIAL; break;
        case L3D_SIDE_REBEL: affiliation = SIDE_REBEL; break;
        case L3D_SIDE_NEUTRAL:
        default: affiliation = SIDE_NEUTRAL; break;
        case L3D_SIDE_TEAM_1: affiliation = SIDE_TEAM_1; break;
        case L3D_SIDE_TEAM_2: affiliation = SIDE_TEAM_2; break;
        case L3D_SIDE_TEAM_3: affiliation = SIDE_TEAM_3; break;
        case L3D_SIDE_TEAM_4: affiliation = SIDE_TEAM_4; break;
        case L3D_SIDE_8: affiliation = SIDE_8; break;
        }
    }
    base_handle = -1;
    team = 0;
    opacity = 0.0f;
    color_change = 1.0f;
    old_color = base_team_colors[0];
    RS_objectAddDrawFlags(this, 0, DRAW_SINKS);
}

// Sets up a versus mode: takes over its rules, and puts the counters, the timer or the goal of a race on the screen.
void OBJplayerVsModeSettings::RS_initFromLevel(L3Dobject *l3d_mode)
{
    const VersusSettings *rules = RS_saveGetVersusRules(&current_saved_game, -1);

    versus_mode_handle = handle;
    this->l3d_mode = (L3DversusMode *)l3d_mode;
    RS_objectAddType(this, GRP_HARMLESS);
    for (unsigned int i = 0; i < VS_MODE_PLAYER_COUNT; i++) {
        points[i] = 0;
        counter_fade[i] = 0.0f;
        has_arrived[i] = 0;
        RS_curveStart(&brightness[i], 0.0f, 0.0f, 0.0f, CURVE_LINEAR, 0);
        race_times[i] = 0.0f;
    }
    wingmen_give_points = 1;
    time_left = -1.0f;
    points_to_win = 0;
    loses_points = 0;
    has_winner = 0;
    RS_versusModeFindFont();

    if (rules) {
        if (!(rules->flags & VERSUS_FLAG_WINGMEN))
            RS_commandCrossesSetBlocked(&command_cross_switch, 1, -1);
        if (!(rules->flags & VERSUS_FLAG_KEEPS_POINTS))
            loses_points = 1;
        if (rules->time_limit != 255)
            time_left = rules->time_limit * 60.0f;
        if (rules->target_score != 0)
            points_to_win = rules->target_score;
    }

    goal = RS_l3dFromHandle(this->l3d_mode->goal);
    if (goal) {
        RS_hintsShowRaceGoal(&hints_switch, goal);
        radars_switch.is_hidden = 1;
    } else {
        if (RS_saveGetVersusRules(&current_saved_game, -1))
            RS_targetCompShowPlayers(&target_computer_switch, -1);
        for (unsigned int i = 0; i < player_manager->RS_getCount(); i++) {
            RS_hudTimersShowCounter(&hud_timers, "Versus/Score", 0, 1, versus_mode_layout.counters[i].kind);
            RS_hudCountersSetCount(&hud_timers, versus_mode_layout.counters[i].kind, points[i], versus_mode_layout.counters[i].x,
                versus_mode_layout.counters[i].y, versus_mode_layout.counter_size);
        }
        if (time_left >= 0.0f)
            RS_hudTimersShowTimer(&hud_timers, "Versus/Time", 0, 1, 2);
    }
}

inline float RS_raise(float value, float seconds, float speed, float most) { return RS_min(value + seconds * speed, most); }

inline float RS_lower(float value, float seconds, float speed, float least) { return RS_max(value - seconds * speed, least); }

// The whole part of a number.
inline void RS_getWhole(float value, int &whole) { whole = fn_8003E69C(value); }

inline void RS_moveWithin(Curve *curve, float to, float time)
{
    RS_curveStart(curve, curve->value, to, time - RS_curveGetTimeLeft(curve), CURVE_LINEAR, 0);
}

inline void RS_showPoints(int player, int points, float offset)
{
    RS_hudCountersSetCount(&hud_timers, versus_mode_layout.counters[player].kind, points,
        offset + versus_mode_layout.counters[player].x, versus_mode_layout.counters[player].y, versus_mode_layout.counter_size);
}

// Updates a versus mode for one frame: shows the points and the time, finds out who has reached the goal of a race first, and
// ends the game when it is over.
void OBJplayerVsModeSettings::RS_update()
{
    int is_over = 0;
    unsigned int i;

    if (RS_viewGetCount() != game_hud.player_count)
        return;

    for (i = 0; i < player_manager->RS_getCount(); i++) {
        if (RS_commandCrossIsOpen(&command_cross_switch, i))
            counter_fade[i] = RS_raise(counter_fade[i], frame_seconds, 2.0f, 1.0f);
        else
            counter_fade[i] = RS_lower(counter_fade[i], frame_seconds, 2.0f, 0.0f);

        float offset = (1.0f - RS_cos(counter_fade[i] * 3.1415927f)) * 0.07f;

        RS_showPoints(i, points[i], offset);
        if (points_to_win > 0 && points[i] >= points_to_win)
            is_over = 1;
    }

    if (time_left >= 0.0f) {
        if (time_left > 0.0f) {
            time_left -= frame_seconds;
            if (time_left <= 0.0f) {
                time_left = 0.0f;
                is_over = 1;
            }
        }
        RS_hudTimersSetTime(&hud_timers, 2, time_left, -1.0f, versus_mode_layout.timer_y, versus_mode_layout.timer_size);
    }

    if (goal && !RS_gamehubWasEndRequested()) {
        is_over = 1;
        for (i = 0; i < player_manager->RS_getCount(); i++) {
            if (!has_arrived[i]) {
                PLAYER *player = player_manager->RS_getPlayer(i);

                is_over = 0;
                if (RS_areaContainsPoint(&player->RS_getTransform()->position, goal, 1.0f)) {
                    has_arrived[i] = 1;
                    if (!has_winner)
                        points[i]++;
                    player->RS_stopPlaying();

                    RS_moveWithin(&brightness[i], 1.0f, 0.5f);

                    race_times[i] = RS_statsGetPlayTime(&level_stats, i);

                    int minutes;
                    int seconds;
                    float rest = race_times[i];

                    RS_getWhole(rest * (1.0f / 60.0f), minutes);
                    rest -= minutes * 60.0f;
                    RS_getWhole(rest, seconds);
                    rest -= seconds;

                    if (minutes > 99)
                        RS_gsysStrcpy(race_time_texts[i], "99:99:999");
                    else
                        sprintf(race_time_texts[i], "%ld:%02ld.%03ld", minutes, seconds,
                            fn_8003E69C(rest * 1000.0f));

                    TextImage *image = race_texts[i].winner.image;

                    RS_textImageSetFont(image, versus_mode_font);
                    image->RS_setView(i);
                    RS_textImageSetColor(image, 0, 251, 227, 81, 255);
                    RS_versusTextSetPosition(&race_texts[i].winner, 0.5f, 0.5f);
                    RS_versusTextSetScale(&race_texts[i].winner, 1.0f);
                    RS_versusTextShowByName(&race_texts[i].winner, i == 0 ? "P1Wins" : "P2Wins");
                    RS_versusTextFadeIn(&race_texts[i].winner, 0.5f);

                    image = race_texts[i].time.image;
                    RS_textImageSetFont(image, versus_mode_font);
                    image->RS_setView(i);
                    RS_textImageSetColor(image, 0, 255, 255, 255, 255);
                    RS_versusTextSetPosition(&race_texts[i].time, 0.5f, 0.65f);
                    RS_versusTextSetScale(&race_texts[i].time, 0.7f);
                    RS_versusTextShow(&race_texts[i].time, race_time_texts[i]);
                    RS_versusTextFadeIn(&race_texts[i].time, 0.5f);

                    RS_frontendGetVersusGame()->times[i] = race_times[i];
                    has_winner = 1;
                    break;
                }
            } else {
                RS_renderSetViewDarkness(main_renderer, i, (u8)(RS_curveStep(&brightness[i], frame_seconds) * 255.0f));
                race_texts[i].RS_step(frame_seconds);
                RS_raceTextsSetOpacity(&race_texts[i], game_hud.fade[0]);
            }
        }
    }

    if (is_over && !RS_gamehubWasEndRequested()) {
        current_level->RS_setResult(1, 0);
        RS_gamehubRequestEnd(0);
    }
}

// Gives points to the player who has destroyed something. Unless the rules say otherwise he loses them if it was on his own side. A killer
// from 4 to 7 is probably a wingman of that player, and with 9 the points are for the player whose object it was.
void RS_versusModeGivePointsForKill(OBJplayerVsModeSettings *settings, L3Dobject *l3d_target, L3Dobject *l3d_sender, int kind)
{
    float points = 0.0f;
    int player = -1;
    int is_by_wingman = 0;
    int handle;
    R3Object *object;

    if (!l3d_target || !l3d_sender)
        return;

    switch (kind) {
    case POINTS_KIND_0:
        points = settings->l3d_mode->points_0;
        break;
    case POINTS_KIND_1:
        points = settings->l3d_mode->points_1;
        break;
    case POINTS_KIND_2:
        points = settings->l3d_mode->points_2;
        break;
    }

    int killer = RS_l3dGetKiller(l3d_target);
    switch (killer) {
    case 4:
        is_by_wingman = 1;
    case 0:
        player = 0;
        break;
    case 5:
        is_by_wingman = 1;
    case 1:
        player = 1;
        break;
    case 6:
        is_by_wingman = 1;
    case 2:
        player = 2;
        break;
    case 7:
        is_by_wingman = 1;
    case 3:
        player = 3;
        break;
    case 10:
        handle = RS_recordObjectIterFirst(l3d_sender, 0);
        if (handle != -1) {
            object = RS_handleToObject(handle);
            if (object)
                player = RS_objOwnerPlayerIndex(object);
        }
        break;
    }

    if (player >= 0 && !is_by_wingman) {
        handle = RS_recordObjectIterFirst(l3d_target, 0);
        if (handle != -1) {
            object = RS_handleToObject(handle);
            if (object) {
                int side = object->affiliation;
                if (side == player_manager->RS_getPlayer(player)->RS_getObject()->affiliation && settings->loses_points)
                    points = -points;
            }
        }
    }

    handle = RS_recordObjectIterFirst(l3d_target, 0);
    if (handle != -1) {
        object = RS_handleToObject(handle);
        if (object && RS_objOwnerPlayerIndex(object) >= 0 && killer == 9) {
            is_by_wingman = 0;
            player = RS_objOwnerPlayerIndex(object);
            points = settings->l3d_mode->points_other;
        }
    }

    if (player >= 0 && is_by_wingman && settings->wingmen_give_points == 0)
        points = 0.0f;
    if (player >= 0 && points != 0.0f)
        RS_addPoints(settings, player, (int)points);
}

// Gives a player points.
void RS_versusModeGivePoints(OBJplayerVsModeSettings *settings, int player, int point_kind)
{
    int points = 0;

    switch (point_kind) {
    case POINTS_KIND_0:
        points = settings->l3d_mode->points_0;
        break;
    case POINTS_KIND_1:
        points = settings->l3d_mode->points_1;
        break;
    case POINTS_KIND_2:
        points = settings->l3d_mode->points_2;
        break;
    }
    RS_addPoints(settings, player, points);
}

// The rules of the versus mode don't want wingmen: no object of some classes is made, that of L3D_CLASS_WINGMAN among them, and the
// power-ups (class 310) do not give one.
void RS_versusModeForbidWingmen()
{
    static const unsigned short CLASSES[] = {133, 134, 135, 137, 256, 138, 257, 136, L3D_CLASS_WINGMAN, 312, L3D_CLASS_COUNT};

    for (unsigned int i = 0; CLASSES[i] != L3D_CLASS_COUNT; i++)
        RS_versusModeForbidClass(CLASSES[i]);

    unsigned int handle = RS_l3dFindByClass(310, 0);
    L3Dobject *l3d_obj;

    while ((l3d_obj = RS_l3dFromHandle(handle)) != 0) {
        ((L3DmpPowerUp *)l3d_obj)->RS_removeKind(POWER_UP_WINGMAN);
        handle = RS_l3dFindByClass(310, handle);
    }
}

// No object of this class is made at the start of the level.
void RS_versusModeForbidClass(int object_class)
{
    unsigned int handle = RS_l3dFindByClass(object_class, 0);
    L3Dobject *l3d_obj;

    while ((l3d_obj = RS_l3dFromHandle(handle)) != 0) {
        L3Dcommon *common = l3d_obj->RS_getCommon();
        if (common) {
            common->flags |= L3D_COMMON_NEVER_FAR;

            L3DpickupPart *pickup = l3d_obj->RS_getPickupPart();
            if (pickup)
                pickup->is_held = 1;
        }
        handle = RS_l3dFindByClass(object_class, handle);
    }
}

void OBJmultiPlayerTAG_Base::RS_delete()
{
    RS_craftSelectRemoveModel(this);
    delete this;
}

// The building of a stage of a base, or 0. A building that is gone is forgotten.
OBJmultiPlayerTAG_BuildingAI *RS_baseGetBuilding(OBJmultiPlayerTAG_Base *base, int stage)
{
    if (base->building_handles[stage] != -1) {
        R3Object *object = RS_handleToObject(base->building_handles[stage]);

        if (object)
            return dynamic_cast<OBJmultiPlayerTAG_BuildingAI *>(object);
        base->building_handles[stage] = -1;
    }
    return 0;
}

// One of the two guards of a stage of a base, or 0. One that is gone is forgotten.
R3Object *RS_baseGetGuard(OBJmultiPlayerTAG_Base *base, int stage, int guard)
{
    if (base->guard_handles[stage][guard] != -1) {
        R3Object *object = RS_handleToObject(base->guard_handles[stage][guard]);

        if (object)
            return object;
        base->guard_handles[stage][guard] = -1;
    }
    return 0;
}

// Finds out what the level data says about a stage of a base: the three kinds of stages keep it in different places.
void RS_baseGetStage(BaseStage *result, BaseSettings *settings, int stage)
{
    RS_memClear(result, sizeof(*result));

    const BaseStageSettings *later = 0;
    switch (stage) {
    case 0:
        result->building = settings->free_building;
        result->script_distance = settings->free_script;
        break;
    case 1:
        result->script_distance = settings->capture_script;
        result->time = settings->capture_time;
        break;
    case 2:
        later = &settings->later_stages[0];
        break;
    case 3:
        later = &settings->later_stages[1];
        break;
    case 4:
        later = &settings->later_stages[2];
        break;
    case 5:
        later = &settings->later_stages[3];
        break;
    }
    if (later) {
        result->building = later->building;
        result->guards[0] = later->guards[0];
        result->guards[1] = later->guards[1];
        result->time = later->time;
        result->script_distance = later->script;
        result->health = later->health;
    }
    if (result->script_distance)
        result->script = settings->RS_getAddress(result->script_distance);
}

void OBJmultiPlayerTAG_BuildingAI::RS_delete()
{
    OBJsimple::RS_free();
    delete this;
}

// Updates a building of the multiplayer game for one frame: in half a second it becomes visible, and its color changes from the
// last one to that of the team it belongs to.
void OBJmultiPlayerTAG_BuildingAI::RS_update()
{
    const Color *team_color;
    Color color;

    opacity = RS_min(opacity + frame_seconds * 255.0f * 2.0f, 255.0f);
    color_change = RS_min(color_change + frame_seconds * 2.0f, 1.0f);

    switch (team) {
    case 2:
        team_color = &base_team_colors[1];
        break;
    case 3:
        team_color = &base_team_colors[2];
        break;
    default:
        team_color = &base_team_colors[0];
        break;
    }
    RS_colorLerp(&color, team_color, &old_color, color_change);
    RS_modelInstanceSetColor(model_handle, color.r, color.g, color.b, (unsigned char)opacity);
}

// Sets which base and team a building belongs to. Its color changes from that of the team before.
void RS_baseBuildingSetTeam(OBJmultiPlayerTAG_BuildingAI *building, int base_handle, int team)
{
    building->base_handle = base_handle;
    if (building->team != team) {
        const Color *color;

        switch (building->team) {
        case 2:
            color = &base_team_colors[1];
            break;
        case 3:
            color = &base_team_colors[2];
            break;
        default:
            color = &base_team_colors[0];
            break;
        }
        building->old_color = *color;
        building->color_change = 0.0f;
    }
    building->team = team;
}

// A building of a base gets a message: it passes on to its base what hits it.
int OBJmultiPlayerTAG_BuildingAI::RS_handleMessage(Message *message)
{
    if (message->type == MESSAGE_SELF_DESTRUCT) {
        RS_destroyed(message);
        RS_objectRemove(this);
        return 0;
    }
    RS_showHit(message);
    if (base_handle != -1) {
        R3Object *base = RS_handleToObject(base_handle);

        if (base)
            return base->RS_handleMessage(message);
    }
    return -1;
}

extern "C" {

int RS_multiplayerBaseDestroyed(OBJmultiPlayerTAG_BuildingAI *object, Message *message)
{
    RS_eventPlayFromHitAtObject(object, message, "VFX_multiplayerBaseXplo");
    RS_eventPlayFromHitAtObject(object, message, "maw_base_xplo");
    return 1;
}

}

// Applies the rules of the versus mode to the level data, before its objects are made.
int OBJplayerVsModeSettings::RS_load()
{
    const VersusSettings *rules = RS_saveGetVersusRules(&current_saved_game, -1);

    if (rules) {
        if (!(rules->flags & VERSUS_FLAG_WINGMEN))
            RS_versusModeForbidWingmen();
        if (!(rules->flags & VERSUS_FLAG_POWER_UPS))
            RS_versusModeForbidClass(310);
    }
    versus_mode_handle = -1;
    return 0;
}

// The versus mode is over: remembers the points for the menu, and removes the object.
void OBJplayerVsModeSettings::RS_delete()
{
    for (unsigned int i = 0; i < VS_MODE_PLAYER_COUNT; i++)
        RS_frontendSetPoints((unsigned char)i, points[i]);
    RS_versusModeForgetFont();
    delete this;
}

// The object with the rules of the versus mode, or 0.
OBJplayerVsModeSettings *RS_versusModeGet()
{
    if (versus_mode_handle != -1) {
        R3Object *object = RS_handleToObject(versus_mode_handle);

        if (object)
            return static_cast<OBJplayerVsModeSettings *>(object);
    }
    return 0;
}

// Finds the font for the texts of the versus mode.
void RS_versusModeFindFont()
{
    versus_mode_font = RS_fontFind("FranklinGotCdITC_24_400_N");
}

// Forgets the font for the texts of the versus mode.
void RS_versusModeForgetFont()
{
    versus_mode_font = 0;
    lbl_800A0AC8 = 0;
}

// A text that a versus mode shows: nothing at first.
VsModeText::VsModeText()
{
    image = new TextImage(-1, 1);
    y = 0.0f;
    x = 0.0f;
    scale = 1.0f;
    RS_curveStart(&alpha, 0.0f, 0.0f, 0.0f, CURVE_LINEAR, 0);
}

// Destructor of a text of the versus modes: deletes its image.
VsModeText::~VsModeText()
{
    delete image;
}

// Shows a text of a versus mode.
void RS_versusTextShow(VsModeText *text, const char *string)
{
    text->text = string;
    RS_textImageSetVisible(text->image, 1);
    RS_textImageSetSize(text->image, text->scale);
    RS_textImageSetShadow(text->image, 0, 1.5f, 1.0f, 0.5f);
    RS_textImageSetOpacity(text->image, text->alpha.value);
    RS_textImageSetPosition(text->image, 0.0f, 0.0f);
    RS_textImageSetAlignment(text->image, 2);
    RS_textImageSetNarrowText(text->image, text->text);
    RS_textImageSetPosition(text->image, text->x, text->y);
}

// Shows a text of a versus mode in the player's language; name: which one of the texts for several players.
void RS_versusTextShowByName(VsModeText *text, const char *name)
{
    char path[256];

    sprintf(path, "InGame/Multi/%s", name);

    const Text *found = RS_textFind(path);

    text->text = 0;
    RS_textImageSetVisible(text->image, 1);
    RS_textImageSetSize(text->image, text->scale);
    RS_textImageSetShadow(text->image, 0, 1.5f, 1.0f, 0.5f);
    RS_textImageSetOpacity(text->image, text->alpha.value);
    RS_textImageSetPosition(text->image, 0.0f, 0.0f);
    RS_textImageSetAlignment(text->image, 2);
    RS_textImageSetText(text->image, found->text);
    RS_textImageSetPosition(text->image, text->x, text->y);
}

// Moves a text of a versus mode; it is there once the text is shown again.
void RS_versusTextSetPosition(VsModeText *text, float x, float y)
{
    text->x = x;
    text->y = y;
}

// Sets the size of a text of a game with two players.
void RS_versusTextSetScale(VsModeText *text, float scale)
{
    text->scale = scale;
}

// Fades a line of text of the versus mode in, within the given time less what is left of the fade that is going on.
void RS_versusTextFadeIn(VsModeText *text, float time)
{
    Curve &alpha = text->alpha;

    RS_curveStart(&alpha, alpha.value, 1.0f, time - RS_curveGetTimeLeft(&alpha), CURVE_LINEAR, 0);
}

// Shows the texts at the end of a race as strongly as the rest of what is on the screen.
void RS_raceTextsSetOpacity(RaceTexts *texts, float opacity)
{
    int is_visible = opacity > 0.01f;

    RS_textImageSetVisible(texts->time.image, is_visible);
    RS_textImageSetVisible(texts->winner.image, is_visible);
    RS_textImageSetOpacity(texts->time.image, texts->time.alpha.value * opacity);
    RS_textImageSetOpacity(texts->winner.image, texts->winner.alpha.value * opacity);
}
