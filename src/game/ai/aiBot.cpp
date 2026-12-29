#include "ai/ai_collision.h"
#include "characters/character.h"
#include "collision/model_ray.h"
#include "globals.h"
#include "graphics/view.h"
#include "level_data/level_data.h"
#include "levels/level_numbers.h"
#include "math_asm.h"
#include "models/model.h"
#include "objects/object_table.h"
#include "player/player.h"
#include "scripts/script.h"
#include "tiles/tile_map.h"
#include "weapons/weapon.h"

// Constructor of what controls a character on foot or a walker: its first values, by its kind and the level data, its weapons, its attack wave, and its
// squad if it is a leader. A member of a squad starts to keep its formation. The better its skill is, the more courage it has, and the less likely it
// runs away.
AIbot::AIbot(AIMOVE *move, int kind)
{
    this->kind = kind;
    const BotKind &numbers = bot_kinds[this->kind];
    wall_time = next_bot_wall_time;
    next_bot_wall_time += 1.0f / game_frame_rate;
    if (next_bot_wall_time >= 0.2f)
        next_bot_wall_time = 0.0f;
    has_hit_wall = 0;
    wall_normal.RS_set(1.0f, 0.0f, 0.0f);
    player = -1;
    stand_frames = 0;
    this->move = move;
    L3Dobject *l3d_obj = move->l3d_obj;
    const AIbotInfo *info = l3d_obj->RS_getBotInfo();
    squad_place = 0;
    state = BOT_STATE_NONE;
    waypoint = NO_WAYPOINT;
    attack_waypoint = NO_WAYPOINT;
    reserved_waypoint = NO_WAYPOINT;
    this->info = info;
    squad = 0;
    next_command_id = 0;
    RS_botClearCommands(this);
    flags = move->RS_getBotFlags();
    more_flags = new_bot_more_flags;
    if (!info->has_weapon)
        flags |= BOT_HOLDS_FIRE;
    flags |= BOT_TURNS_WALKING;
    flags |= BOT_NEVER_RUNS_AWAY;
    R3Object *object = this->move->object;
    if (object->affiliation != SIDE_IMPERIAL)
        flags |= BOT_IGNORES_ENEMY_SHAPES;
    walk_speed = numbers.walk_speed;
    run_speed = numbers.run_speed;
    has_landed = 1;
    height = move->RS_getBotHeight();
    far_distance = -1.0f;
    far_speed = run_speed * 2.0f;
    retreat_distance = 4.0f;
    give_way_distance = 1.5f;
    ion_turn_time = 0.0f;
    ion_turn = 0.0f;
    attack_distance = numbers.attack_distance;
    sprint_speed = numbers.sprint_speed;
    turn_speed = 0.0f;
    block_normal.RS_set(1.0f, 0.0f, 0.0f);
    view_block = BOT_VIEW_FREE;
    cover_flag = 0;
    cover_flag_value = 0;
    cover_list = -1;
    cover_place = NO_COVER_PLACE;
    acceleration = 6.0f;
    RS_botTargetsInit(&targets, this);
    if (this->kind == BOT_TYPE_TUSKEN_RAIDER)
        targets.RS_setMaxShotCount(1);
    flee_delay = 0.0f;
    bot_grenade_gap = 5.0f;
    WPNbasic *weapons = dynamic_cast<WPNbasic *>(object);
    if (weapons && weapons->RS_getWeaponCount()) {
        WPNCtrlBase *weapon = RS_ownerGetWeapon(weapons, 0);
        if (weapon) {
            switch (weapon->RS_getKind()) {
            case WEAPON_CONTROL_LASER: {
                float aim_limit = 0.7853982f; // 45 degrees
                RS_laserSetSettings((WPNCtrlLaser *)weapon, 0, 0, &aim_limit);
                weapon->RS_setLeadsTarget(1);
                break;
            }
            case WEAPON_CONTROL_SALVO_LASER: {
                float aim_limit = 0.7853982f; // 45 degrees
                RS_laserSalvoSetSettings((WPNCtrlLaser *)weapon, 0, 0, &aim_limit);
                weapon->RS_setLeadsTarget(1);
                break;
            }
            }
        }
        if (flags & BOT_HAS_GRENADES) {
            flags ^= BOT_HAS_GRENADES; // only if its second weapon throws them
            if (weapons->RS_getWeaponCount() > 1) {
                weapon = RS_ownerGetWeapon(weapons, 1);
                if (weapon && dynamic_cast<WPNCtrlGrenade *>(weapon)) {
                    grenade_delay = RS_randRange(5.0f, 10.0f);
                    flags |= BOT_HAS_GRENADES;
                }
            }
        }
    }
    float skill = this->info->skill * 0.01f;
    courage = max_courage = skill * 50.0f + 60.0f;
    courage_recovery = skill + 0.5f;
    int chance = 190 - (int)(skill * 200.0f);
    if (chance < 0)
        chance = 0;
    run_away_chance = chance;
    may_run_away = 1;
    if (current_game->bots_never_run_away)
        flags |= BOT_NEVER_RUNS_AWAY;
    if (info->attack_wave)
        wave = RS_attackWaveFromNumber(info->attack_wave);
    else
        wave = 0;
    if (!this->info->is_wandering)
        RS_botAddGuardCommand(this, BOT_COMMAND_DEFAULT, 0, 0xffff);
    else
        RS_botAddWanderCommand(this, BOT_COMMAND_DEFAULT, 0);
    RS_botStartCommand(this, command);
    if (!squad_making_step) {
        if (this->info->squad_size > 1) {
            squad = new BotSquad(l3d_obj, this->info, this);
            if (squad->members)
                RS_botCreateSquad(this);
            else
                delete squad; // BUG: the bot keeps the pointer to it
        }
    } else if (squad_making_step == 1) {
        RS_botClearCommands(this);
        RS_botAddKeepFormationCommand(this, BOT_COMMAND_LAST, 0);
    }
}

// Sets up what all bots share, at the start of a level. Without a landscape they aim less exactly at first, but better from afar. In the level on the
// Endurance the shots of troopers are slower at first.
void RS_botsInit()
{
    squad_making_step = 0;
    next_bot_wall_time = 0.0f;
    bots_warned_time = 0.0f;
    new_bot_more_flags = BOT_STAYS;
    if (current_game->has_no_landscape) {
        bot_first_miss_distance = 30.0f;
        bot_spread_per_meter = 0.03f;
    } else {
        bot_first_miss_distance = 10.0f;
        bot_spread_per_meter = 0.1f;
    }
    for (int i = 0; i < MAX_COVER_LISTS; i++) {
        cover_places[i] = 0;
        cover_lists[i].count = 0;
        cover_lists[i].recovery = 0.0f;
        cover_lists[i].max_losses = 255;
    }
    if (RS_levelHistoryGet(0, 0) == LEVEL_NUMBER_B_07_ENDURANCE)
        trooper_shot_speed = 17.0f;
    else
        trooper_shot_speed = 30.0f;
    fn_7F4CAFD4();
    max_hearing_distance = 20.0f;
}

// Lets the losses at all places for taking cover be forgotten little by little.
void RS_coverForgetLosses(float seconds)
{
    for (int i = 0; i < MAX_COVER_LISTS; i++) {
        if (cover_places[i] && cover_lists[i].recovery != 0.0f) {
            for (int j = 0; j < cover_lists[i].count; j++) {
                if (cover_places[i][j].losses > 0.0f) {
                    cover_places[i][j].losses -= cover_lists[i].recovery * seconds;
                    if (cover_places[i][j].losses < 0.0f)
                        cover_places[i][j].losses = 0.0f;
                }
            }
        }
    }
}

inline int RS_isTarget(const AIbot *bot, const R3Object *object) { return bot->targets.target == object->handle; }

inline int RS_ignoresTargets(const AIbot *bot) { return bot->state_flags & BOT_STATE_IGNORES_TARGETS; }

// The update of a bot for one frame. It keeps it out of others, starts an attack, gets it out of the way of a player, and does what its state says. Then its
// courage comes back or it runs away, and it is put on the ground, falls or jumps; a fall of more than 20 metres destroys it. At the end it fires, crouches when
// it stands, the companion of a player when he does, and sends the message that a command has asked for.
void RS_botUpdate(AIbot *bot, float seconds)
{
    if (!(bot->flags & BOT_KEEPS_TURNING))
        bot->turn_speed = 0.0f;
    if (bot->info->update_script)
        RS_scriptRun(bot->move->l3d_obj->RS_getAddress(bot->info->update_script), 0, bot->move->l3d_obj, bot->move->l3d_obj);
    R3Object *object = bot->move->object;
    Transform *transform = &object->RS_changeTransform();
    AIMOVEcharacter *move = bot->move->RS_getCharacterMove();
    if (move)
        bot->last_place = move->object_place;
    else
        bot->last_place = object->transform.position;

    NearbyEntry *nearby = bot->move->RS_getNearby();
    if (nearby && !(bot->flags & BOT_IGNORES_AIMING)) {
        RS_aiCollisionPushOut(nearby, transform);
        if (nearby->touch_flags & NEARBY_TOUCHES) { // it has been pushed away
            Vec3 way;
            way.RS_setDifference(transform->position, bot->last_place);
            float speed = RS_vec3Normalize(&way) * game_frame_rate;
            if (speed > bot->walk_speed)
                speed = bot->walk_speed;
            if (transform->speed < speed) {
                transform->velocity.RS_addScaled(way, speed - transform->speed);
                transform->speed = RS_vec3Length(&transform->velocity);
            }
        }
    }
    if (!RS_ignoresTargets(bot) && !(bot->flags & BOT_NEVER_ATTACKS) && RS_handleToObject(bot->targets.target))
        RS_botStartAttack(bot);

    int is_moved = 0;
    if (bot->state != BOT_DESTROYED && !(bot->state_flags & BOT_STATE_CHARGES) && !(bot->state_flags & BOT_STATE_PLAYS)) {
        R3Object *player = player_manager->RS_getObject(0);
        if (player) {
            int is_target = RS_isTarget(bot, player);
            if (!is_target || bot->state != BOT_ATTACK) {
                Transform *player_transform = &player->transform;
                if (is_target)
                    is_moved = RS_botRetreatFrom(bot, transform, player_transform, 0, bot->retreat_distance);
                else
                    is_moved = RS_botGiveWayTo(bot, transform, player_transform, 0, bot->give_way_distance);
                if (is_moved)
                    RS_transformSetLevel(transform);
            }
        }
    }
    // Something stands right in front of it: it goes to its waypoint.
    if (!is_moved && bot->flags & BOT_IS_BLOCKED && transform->speed != 0.0f && bot->waypoint != NO_WAYPOINT) {
        is_moved = 1;
        Vec3 place;
        place = RS_waypointGetPosition(bot->waypoint);
        RS_botWalkTo(bot, transform, &place, bot->walk_speed, -1.0f, 0);
        RS_transformSetLevel(transform);
    }
    if (!is_moved) {
        if (!(bot->*bot_state_kinds[bot->state].update)(transform)) { // its command is done
            if (bot->commands[bot->command].is_once == 1)
                RS_botRemoveCommand(bot, bot->command);
            else
                RS_botStartCommand(bot, bot->command + 1);
        }
    }

    if (bot->state != BOT_DESTROYED) {
        if (bot->move->object->object_flags & OBJECT_ION_DISABLED) {
            RS_debugTextPrintAt(&transform->position, 0, "stunned");
            bot->ion_turn_time -= frame_seconds;
            if (bot->ion_turn_time <= 0.0f) {
                bot->ion_turn = RS_randRange(0.08726646f, 0.34906584f); // 5 to 20 degrees
                if (RS_randInt() & 0x80)
                    bot->ion_turn = -bot->ion_turn;
                bot->ion_turn_time = RS_randRange(0.5f, 1.0f);
            }
        }
        if (!(bot->flags & BOT_NEVER_RUNS_AWAY) && bot->courage < bot->max_courage) {
            bot->courage += bot->courage_recovery * frame_seconds;
            if (bot->courage > bot->max_courage)
                bot->courage = bot->max_courage;
            else if (bot->courage < bot_run_away_courage && bot->may_run_away && bot->state != BOT_RUN_AWAY
                     && (!bot->squad || bot->squad_place != 0)) {
                bot->may_run_away = 0;
                if ((RS_randInt() & 0xff) <= bot->run_away_chance) {
                    RS_botAddRunAwayCommand(bot, BOT_COMMAND_FIRST, 1);
                    RS_botStartCommand(bot, 0);
                }
            }
        }
    }

    StandOnBase *stand_on = 0;
    Vec3 normal;
    float ground_height;
    if (!(bot->flags & BOT_GROUND_LIKE_PLAYER)) {
        // In a room its waypoint says how high the ground is, unless the ground there is uneven.
        if (bot->waypoint == NO_WAYPOINT || RS_waypointGetFlags(bot->waypoint) & WAYPOINT_UNEVEN || !bot->move->room) {
            object->RS_hide(1);
            int ignores_water = 1;
            if (bot->kind == BOT_TYPE_PROBE_DROID)
                ignores_water = 0;
            int uses_boxes = 0;
            if (bot->more_flags & BOT_GROUND_BY_BOXES)
                uses_boxes = 1;
            ground_height = RS_aiMoveGetGroundHeight(bot->move, transform->position.u.values[0], transform->position.u.values[1],
                                                     transform->position.u.values[2], &normal, &stand_on, ignores_water, uses_boxes);
            object->RS_hide(0);
        } else {
            Vec3 place;
            place = RS_waypointGetPosition(bot->waypoint);
            ground_height = place.u.values[1];
            normal.RS_set(0.0f, 1.0f, 0.0f);
        }
    } else {
        Vec3 place;
        place.u.values[0] = transform->position.u.values[0];
        place.u.values[1] = transform->position.u.values[1] + 0.3f;
        place.u.values[2] = transform->position.u.values[2];
        GroundHit hit;
        object->RS_hide(1);
        if (RS_playerFindGroundHeight(&place, &ground_height, &hit, 0))
            normal = hit.normal;
        else {
            ground_height = transform->position.u.values[1];
            normal = y_vector;
        }
        object->RS_hide(0);
    }

    OBJcharacter *character = bot->move->RS_getCharacter();
    if (character)
        character->ground_height = ground_height;
    if (bot->height == 0.0f) {
        if (bot->has_landed) {
            if (transform->speed > bot->sprint_speed)
                transform->speed = bot->sprint_speed;
            if (stand_on)
                stand_on->RS_addObject(bot->move->object->handle, &transform->position);
            if (ground_height < transform->position.u.values[1] + -30.0f * 0.01f) { // it starts to fall
                bot->has_landed = 0;
                bot->fall_height = transform->position.u.values[1];
            } else {
                transform->position.u.values[1] = ground_height;
                if (transform->speed != 0.0f) { // up or down the slope
                    Vec3 way;
                    way.u.values[0] = transform->velocity.u.values[0];
                    way.u.values[2] = transform->velocity.u.values[2];
                    if (RS_abs(normal.u.values[1]) > 0.001f)
                        way.u.values[1] = (-normal.u.values[0] * transform->velocity.u.values[0]
                                           - normal.u.values[2] * transform->velocity.u.values[2])
                            / normal.u.values[1];
                    else
                        way.u.values[1] = 10000.0f;
                    float length = RS_vec3Length(&way);
                    float scale;
                    if (length > 0.001f)
                        scale = transform->speed / length;
                    else
                        scale = 0.0f;
                    transform->velocity.RS_setScaled(way, scale);
                    transform->position.RS_addScaled(transform->velocity, seconds);
                    transform->speed = RS_vec3Length(&transform->velocity);
                }
            }
        } else {
            if (bot->more_flags & BOT_JUMPS)
                transform->velocity.u.values[1] += -20.0f * seconds;
            else
                transform->velocity.u.values[1] += -30.0f * seconds;
            transform->speed = RS_vec3Length(&transform->velocity);
            transform->position.RS_addScaled(transform->velocity, seconds);
            if (transform->position.u.values[1] <= ground_height && transform->velocity.u.values[1] < 0.0f) {
                transform->position.u.values[1] = ground_height;
                bot->has_landed = 1;
                if (bot->more_flags & BOT_JUMPS) {
                    RS_debugPrint(" on ground\n");
                    transform->speed = 0.0f;
                    transform->velocity.RS_set(0.0f, 0.0f, 0.0f);
                }
                if (bot->fall_height - ground_height > 20.0f) {
                    Message message;
                    message.RS_setHit(-1, 0, -1, 0, 10000000, 0, 0);
                    RS_objectSendMessage(&message, object);
                    return;
                }
            }
        }
        if (bot->more_flags & BOT_JUMPS) {
            AstHandler *animation = bot->move->RS_aiGetAnimation();
            if (animation && RS_astGetProgress(animation) >= 1.0f) {
                bot->more_flags &= ~BOT_JUMPS;
                OBJcharacter *jumper = bot->move->RS_getCharacter();
                if (jumper)
                    RS_characterSetAction(jumper, CHARACTER_STANDS);
            }
        }
    } else { // it floats
        transform->velocity.u.values[1] = bot->height - (transform->position.u.values[1] - ground_height);
        transform->speed = RS_vec3Length(&transform->velocity);
        transform->position.RS_addScaled(transform->velocity, seconds);
    }

    if (bot->state != BOT_DESTROYED) {
        RS_botCollideWithWalls(bot, transform);
        RS_botFireAtTarget(&bot->targets, bot, transform, bot->flags & BOT_RETREATS);
        bot->flags &= ~BOT_RETREATS;
        if (character && bot->stand_frames >= 15 && !(bot->flags & BOT_NEVER_CROUCHES)) {
            if (transform->speed == 0.0f) {
                if (bot->state != BOT_FOLLOW_PLAYER) {
                    if (bot->targets.target == -1 || bot->targets.RS_isTargetAhead()) {
                        if (!(bot->flags & BOT_HAS_STOPPED)) {
                            bot->flags |= BOT_HAS_STOPPED;
                            if (bot->flags & BOT_ALWAYS_CROUCHES || RS_randInt() & 0x800)
                                bot->flags |= BOT_CROUCHES;
                        }
                    } else
                        bot->flags &= ~(BOT_HAS_STOPPED | BOT_CROUCHES);
                } else { // as its player does
                    OBJcharacter *player;
                    PLAYERinfo *info;
                    if (player_manager && (info = &player_manager->entries[bot->player]) && info->player_actor) {
                        player = info->player_actor->RS_getCharacter();
                        if (player) {
                            if (player->RS_isCrouching())
                                bot->flags |= BOT_CROUCHES;
                            else
                                bot->flags &= ~BOT_CROUCHES;
                        }
                    } else
                        player = 0;
                    if (!player)
                        bot->flags &= ~BOT_CROUCHES;
                }
            } else if (bot->flags & BOT_HAS_STOPPED)
                bot->flags &= ~(BOT_HAS_STOPPED | BOT_CROUCHES);
        }
    }
    if (bot->message_command != -1) {
        R3Object *receiver = bot->move->object;
        Message message;
        RS_initMessage(message);
        message.type = bot->commands[bot->message_command].message;
        RS_objectSendMessage(&message, receiver);
        bot->message_command = -1;
    }
    if (bot->stand_frames < 15)
        bot->stand_frames++;
}

// The smaller one of two numbers.
inline int RS_smaller(int a, int b)
{
    if (a < b)
        return a;
    return b;
}

// What a bot does not do in every frame: it looks for grenades that it has to run away from, for something right in front of it, and for its target. With a
// skill of 50 or more it may throw a grenade itself, at a target that is 10 to 30 metres away. Then it looks whether the player is near enough for its
// BOT_COMMAND_WATCH_PLAYER, and whether a more important command can start.
// Returns whether there was something to do.
int RS_botThink(AIbot *bot, float seconds)
{
    int result = 0;
    if (bot->state != BOT_DESTROYED) {
        R3Object *object = bot->move->object;
        const Transform *transform = &object->transform;
        if (bot->move->room)
            bot->waypoint = RS_waypointFindNearest(&object->transform.position, RS_botGetWaypointFlags(bot), 3.0f);
        RS_botLookForGrenades(bot, seconds);
        if (bot->flags & BOT_HAS_GRENADES && bot->info->skill >= 50 && bot->state != BOT_THROW_GRENADE) {
            R3Object *target = RS_handleToObject(bot->targets.target);
            if (target) {
                Vec3 place = object->transform.position;
                place.u.values[1] += 2.0f;
                float distance = RS_vec3Distance(&target->transform.position, &place);
                if (distance > 10.0f && distance < 30.0f) {
                    bot->grenade_delay -= seconds;
                    if (bot->grenade_delay <= 0.0f) {
                        bot->grenade_delay = RS_randRange(5.0f, 10.0f);
                        if (RS_aiMayThrowGrenade(&ai_shared))
                            RS_botStartThrowGrenade(bot);
                    }
                }
            }
        }
        Vec3 place;
        place.u.values[0] = transform->position.u.values[0];
        place.u.values[1] = transform->position.u.values[1] + 0.95f;
        place.u.values[2] = transform->position.u.values[2];
        GroundHit hit;
        Vec3 direction;
        VecNormalize(&direction, &transform->rotation[2]);
        if (RS_collideSweep(&place, &direction, 0.3f, 0.32f, RAY_USUAL | RAY_BOXES | RAY_DEFAULT_SHAPE, &hit, 0, 0, 0, 0)) {
            bot->flags |= BOT_IS_BLOCKED;
            bot->block_normal = hit.normal;
        } else
            bot->flags &= ~BOT_IS_BLOCKED;
        RS_botCheckTarget(&bot->targets, bot, transform);
        RS_transformSetLevel(&object->RS_changeTransform());
        object->RS_applyTransform();
        RS_botCheckViewBlock(bot, transform);
        RS_botCheckCover(bot);
        if ((bot->more_flags & (BOT_STAYS | BOT_HELD_OUT_OF_VIEW)) != BOT_STAYS)
            RS_botMoveNearPlayer(bot, transform);
    }
    if (bot_state_kinds[bot->state].look) {
        result = 1;
        (bot->*bot_state_kinds[bot->state].look)(seconds);
    }
    if (bot->watch_command != -1) {
        R3Object *player = player_manager->RS_getObject(0);
        if (player) {
            float distance = RS_vec3Distance(&bot->move->object->transform.position, &player->transform.position);
            if (distance <= (float)bot->commands[bot->watch_command].watch.distance) {
                level_counters[bot->commands[bot->watch_command].watch.counter & 127]++;
                if (bot->commands[bot->watch_command].watch.command_id != -1)
                    RS_botRemoveCommandById(bot, bot->commands[bot->watch_command].watch.command_id);
                bot->watch_command = -1;
            }
        }
    }
    if (bot->command != 0 && !(bot->state_flags & BOT_STATE_IGNORES_COMMANDS)) {
        int count = RS_smaller(bot->command, bot->command_count);
        int i;
        for (i = 0; i < count; i++) {
            if ((bot->*bot_command_kinds[bot->commands[i].kind].can_start)(i))
                break;
        }
        if (i != count)
            RS_botStartCommand(bot, i);
        result = 1;
    }
    RS_botForgetHit(&bot->hit_news);
    return result;
}

// Looks whether a bot hides the first player from the camera. If so, or if it is close to the line between them, it gets out of the view.
void RS_botCheckViewBlock(AIbot *bot, const Transform *transform)
{
    if (bot->flags & BOT_IGNORES_AIMING || bot->more_flags & BOT_IGNORES_AIMING_TOO || bot->state_flags & BOT_STATE_IGNORES_AIMING)
        return;
    const Vec3 *camera = &RS_viewGet(0)->camera->draw_position;
    R3Object *object = player_manager->entries[0].object;
    if (object) {
        float along;
        float distance = RS_vec3DistanceToSegment(&transform->position, camera, &object->transform.position, &along);
        if (along == 0.0f || along == 1.0f)
            bot->view_block = BOT_VIEW_FREE;
        else if (distance < 1.0f)
            bot->view_block = BOT_VIEW_BLOCKED;
        else if (distance < 1.5f)
            bot->view_block = BOT_VIEW_CLOSE;
        else
            bot->view_block = BOT_VIEW_FREE;
        if (bot->view_block)
            RS_botStartGiveWay(bot);
    }
}

// How fast something moves up or down after it has fallen for this time.
inline float RS_getFallSpeed(float time, float gravity) { return gravity * time; }

// Lets a bot jump to a place, where it lands after seven eighths of a second, and plays the animation for that. Nothing happens if it is in the air already.
void RS_botJumpTo(AIbot *bot, Transform *transform, const Vec3 *place)
{
    if (bot->more_flags & BOT_JUMPS)
        return;
    float time = 0.875f;
    transform->velocity.RS_setDifference(*place, transform->position);
    transform->velocity.u.values[1] = 0.0f;
    float scale = 1.0f / time;
    float gravity = -20.0f;
    float fall_speed = RS_getFallSpeed(time * 0.5f, gravity);
    transform->velocity.RS_scale(scale);
    transform->velocity.u.values[1] = (place->u.values[1] - transform->position.u.values[1]) / time - fall_speed;
    transform->speed = RS_vec3Length(&transform->velocity);
    bot->has_landed = 0;
    bot->more_flags |= BOT_JUMPS;
    AIMOVEcharacter *move = bot->move->RS_getCharacterMove();
    if (move)
        RS_characterMovePlayAnimation(move, bot->move->RS_getCharacter()->RS_getJumpAnimation(), 1.0f);
}

// Puts a bot that is out of view of the camera at another place near the player: one that only walks on objects (room) at the first waypoint out of view
// on the way from the player to the goal, another one 20 m in front of the camera, just outside the picture. Not in some levels, not while the player is
// at a tripod gun or on a tauntaun, not a bot of the rebels, and only a few bots at a time.
void RS_botMoveNearPlayer(AIbot *bot, const Transform *transform)
{
    R3Object *object = bot->move->object;
    if (object->affiliation == SIDE_REBEL)
        return;
    ViewCamera *camera = RS_viewGet(0)->camera;
    Vec3 seen_place;
    PSMTXMultVec(&seen_place, camera->view_matrix[0], &transform->position);
    int is_out_of_view;
    // behind the camera, or more than twice as far to the side as ahead
    if (seen_place.u.values[2] >= -0.01f || RS_abs(seen_place.u.values[0]) / -seen_place.u.values[2] > 2.0f)
        is_out_of_view = 1;
    else
        is_out_of_view = 0;
    if (bot->more_flags & BOT_HELD_OUT_OF_VIEW) {
        if (is_out_of_view)
            bot->more_flags |= BOT_IS_HELD;
        else
            bot->more_flags &= ~BOT_IS_HELD;
    }
    int part;
    int level = RS_levelHistoryGet(&part, 0);
    if (level == LEVEL_NUMBER_W_02_EP2 || level == LEVEL_NUMBER_B_05_SARLACC_PIT || (level == LEVEL_NUMBER_L_04_RALLTIIR_PART2 && part == 1)
        || level == LEVEL_NUMBER_B_07_ENDURANCE || level == LEVEL_NUMBER_L_06_HOTH || level == LEVEL_NUMBER_B_04_DAGOBAH
        || (level == LEVEL_NUMBER_TRAINING && (part == 2 || part == 3)))
        return;
    if (bot->more_flags & BOT_STAYS || !is_out_of_view)
        return;
    PLAYER *player = player_manager->entries[0].player;
    if (player->type == PLAYER::PLAYER_TYPE_IMPERIAL_TRIPOD_GUN || player->type == PLAYER::PLAYER_TYPE_TAUNTAUN)
        return;

    Vec3 place;
    if (bot->move->room) {
        int from = ai_shared.players[0]->side_2_waypoint;
        if (from == NO_WAYPOINT)
            return;
        int to = ai_shared.goal_waypoint;
        if (to == NO_WAYPOINT)
            return;
        u16 route[40];
        if (!RS_waypointFindRoute(from, to, route, 40, 0, 0.0f, 0, 0))
            return;
        int i;
        for (i = 0; i < 40; i++) {
            place = RS_waypointGetPosition(route[i]);
            if (!RS_sphereInAnyView(&place, 3.0f))
                break;
            if (route[i] == to)
                return;
        }
        if (i == 40)
            return;
    } else {
        float distance = 20.0f;
        float width = camera->view_angle;
        width = tanf(width * 0.0087266462f) + 0.15f; // half the angle, in radians
        place.RS_setAlong(camera->draw_position, camera->forward[0], distance);
        if (RS_randInt() & 128)
            distance = -distance;
        place.RS_addScaled(camera->side[0], distance * width);
        place.u.values[1] = RS_aiMoveGetGroundHeight(bot->move, place.u.values[0], place.u.values[1], place.u.values[2], 0, 0, 0, 0);
    }
    if (!RS_aiMayMoveNearPlayer(&ai_shared))
        return;
    object->RS_changeTransform().position = place;
    bot->last_place = object->transform.position;
    AIMOVEcharacter *move = bot->move->RS_getCharacterMove();
    if (move)
        move->RS_setPlace(object->transform.position);
    if (!bot->move->room) {
        object->transform.rotation[2] = camera->forward[0];
        object->transform.rotation[0] = camera->side[0];
        object->transform.rotation[1] = camera->up[0];
        RS_transformSetLevel(&object->transform);
    }
    object->RS_applyTransform();
    bot->more_flags &= ~BOT_IS_HELD;
}

// The higher one of two numbers.
inline float RS_maxOf(const float &a, const float &b)
{
    if (a < b)
        return b;
    return a;
}

extern "C" {

// What a bot does in BOT_GIVE_WAY: it walks out of the line between the camera and the first player, to the side where it is already. If it is only close
// to that line, or walks into something, it stands and looks at its target. When the view is free it goes on with its command.
int RS_botUpdateGiveWay(AIbot *bot, Transform *transform)
{
    Vec3 place;
    Vec3 way;
    Vec3 side;

    if (!bot->state_data.give_way.has_stopped) {
        if (bot->has_hit_wall)
            bot->state_data.give_way.has_stopped = 1;
        switch (bot->view_block) {
        case BOT_VIEW_BLOCKED: {
            ViewCamera *camera = RS_viewGet(0)->camera;
            R3Object *player = player_manager->entries[0].object;
            if (player) {
                way.RS_setDifference(player->transform.position, camera->draw_position);
                RS_vec3Cross(&side, &way, &y_vector);
                place.RS_setDifference(transform->position, camera->draw_position);
                float amount;
                if (place.RS_dot(side) >= 0.0f)
                    amount = 2.0f;
                else
                    amount = -2.0f;
                place.RS_setAlong(transform->position, side, amount);
                RS_botWalkTo(bot, transform, &place, RS_maxOf(transform->speed, bot->walk_speed), -1.0f, 0);
                RS_transformSetLevel(transform);
            }
            break;
        }
        case BOT_VIEW_CLOSE: {
            RS_botWalk(bot, transform, 0.0f, 0);
            R3Object *target = RS_handleToObject(bot->targets.target);
            if (target) {
                RS_botTurnTo(bot, transform, &target->transform.position, 0);
                RS_transformSetLevel(transform);
            }
            break;
        }
        }
    } else {
        RS_botWalk(bot, transform, 0.0f, 0);
        R3Object *target = RS_handleToObject(bot->targets.target);
        if (target) {
            RS_botTurnTo(bot, transform, &target->transform.position, 0);
            RS_transformSetLevel(transform);
        }
    }
    if (!bot->view_block)
        RS_botStartCommand(bot, bot->command);
    return 1;
}

// A bot takes the place of another one that is gone, the leader of its squad: it goes on in the same state, unless it is just getting into an object,
// and gets the commands and the place in the squad. Some states have a function of their own for that (the fourth one in bot_state_kinds).
void RS_botTakeOver(AIbot *bot, AIbot *other)
{
    if (bot->state != BOT_BOARD) {
        RS_botChangeState(bot, other->state);
        bot->state_flags = other->state_flags;
        if (bot_state_kinds[bot->state].take_over)
            (bot->*bot_state_kinds[bot->state].take_over)(other);
        else
            bot->state_data = other->state_data;
    }
    bot->command = other->command;
    bot->command_count = other->command_count;
    for (int i = 0; i < MAX_BOT_COMMANDS; i++)
        bot->commands[i] = other->commands[i];
    bot->squad_place = other->squad_place;
}

// Ends the state that a bot is in and starts another one. Its caller then sets state_data. When it attacks, runs away or is destroyed it gives back the
// waypoint that it has reserved; a destroyed one also its place for taking cover, which has one more loss then.
void RS_botChangeState(AIbot *bot, int state)
{
    R3Object *object = bot->move->object;
    if (RS_objectHasType(object, GRP_BOT_HEARING))
        RS_objectRemoveType(object, GRP_BOT_HEARING);
    if (bot->state == state)
        return;
    if (bot->state == BOT_BOARD) {
        R3Object *carrier = RS_handleToObject(bot->state_data.board.object);
        if (carrier) {
            AI *ai = dynamic_cast<AI *>(carrier);
            if (ai)
                ai->RS_endBoarding();
        }
    }
    if (bot->reserved_waypoint != NO_WAYPOINT && (state == BOT_DESTROYED || state == BOT_ATTACK || state == BOT_RUN_AWAY)) {
        RS_waypointReserve(bot->reserved_waypoint, 1);
        bot->reserved_waypoint = NO_WAYPOINT;
    }
    if (state == BOT_DESTROYED && bot->cover_list != -1 && bot->cover_place != NO_COVER_PLACE) {
        CoverPlace *places = cover_places[bot->cover_list];
        int place = bot->cover_place;
        int waypoint = places[place].waypoint;
        places[place].losses += 1.0f;
        RS_waypointReserve(waypoint, 1);
        bot->cover_place = NO_COVER_PLACE;
    }
    int old_flags = bot->state_flags;
    bot->state = state;
    if (old_flags & BOT_STATE_PLAYS)
        object->object_flags &= ~OBJECT_NO_LOCK_ON;
    bot->state_flags = 0;
    OBJcharacter *character = bot->move->RS_getCharacter();
    if (character && character->action == CHARACTER_PLAYS)
        RS_characterSetAction(character, CHARACTER_STANDS);
}

// Whether a bot looks at its target while it walks.
inline int RS_facesTarget(const AIbot *bot)
{
    if (bot->state_flags & BOT_STATE_FACES_TARGET || bot->flags & BOT_FACES_TARGET)
        return 1;
    return 0;
}

// Turns a bot towards a heading for one frame and walks. While it looks at its target it walks to the side or backwards. distance: how far away the
// place is that it walks to, or -1; it does not walk while it would miss that. last_heading: gets the way that it pointed before it turned; may be 0.
void RS_botWalkHeading(AIbot *bot, Transform *transform, float heading, float speed, float *last_heading, float distance)
{
    float wanted = heading;
    int faces_target = RS_facesTarget(bot);
    if (faces_target) {
        R3Object *target = RS_handleToObject(bot->targets.target);
        if (target) {
            Vec3 way;
            way.RS_setDifference(target->transform.position, transform->position);
            wanted = RS_directionGetHeading(way.u.values[0], way.u.values[2]);
            float turn = RS_angleDifference(wanted, heading);
            float size = RS_abs(turn);
            // The target is not ahead: it walks to the side, or backwards, so that it looks towards the target as well as it can.
            if (size >= 0.7853982f) { // 45 degrees
                if (size > 2.3561945f) // 135 degrees
                    wanted = heading + 3.1415927f;
                else if (turn < 0.0f)
                    wanted = heading + 1.5707964f;
                else
                    wanted = heading - 1.5707964f;
            }
        }
    }
    float turn = RS_botTurnToHeading(bot, transform, wanted, last_heading);
    Vec3 direction;
    const Vec3 *way;
    if (faces_target) {
        way = &direction;
        direction.u.values[0] = -fn_8003DD68(&direction.u.values[2], heading);
        direction.u.values[1] = 0.0f;
        RS_vec3Normalize(&direction);
    } else {
        if (distance > 0.0f) {
            if (RS_abs(turn / bot_kinds[bot->kind].turn_speed) * transform->speed > distance * 0.5f)
                speed = 0.0f;
        }
        if (RS_abs(turn) > 1.2217305f) { // 70 degrees
            if (bot->flags & BOT_CROUCHES)
                bot->flags ^= BOT_CROUCHES;
            if (bot->flags & BOT_TURNS_WALKING) {
                if (transform->speed == 0.0f)
                    speed = 0.0f;
                else if (speed > 1.0f)
                    speed = 1.0f;
            } else
                speed = 0.0f;
        }
        way = 0;
    }
    RS_botWalk(bot, transform, speed, way);
}

// Turns a bot towards a heading for one frame, without walking, and returns how far it still had to turn before that. last_heading: gets the way that it
// pointed before; may be 0. A walker that stands does not turn for less than 55 degrees, and one that crouches does not turn at all. With
// BOT_KEEPS_TURNING it turns in any case, by turn_speed.
float RS_botTurnToHeading(AIbot *bot, Transform *transform, float heading, float *last_heading)
{
    float seconds = frame_seconds;
    float step;
    if (transform->speed == 0.0f && bot->kind == BOT_TYPE_WALKER)
        step = 1.5707964f * seconds; // 90 degrees per second
    else
        step = bot_kinds[bot->kind].turn_speed * seconds;
    if (bot->move->object->object_flags & OBJECT_ION_DISABLED)
        heading += bot->ion_turn;
    float old_heading = RS_transformGetHeading(transform);
    if (last_heading)
        *last_heading = old_heading;
    float turn = RS_angleDifference(heading, old_heading);
    if (bot->more_flags & BOT_JUMPS && bot->has_landed)
        return turn;
    if (bot->kind == BOT_TYPE_WALKER && transform->speed == 0.0f && RS_abs(turn) < 0.95993108f) // 55 degrees
        turn = 0.0f;
    if ((!(bot->flags & BOT_CROUCHES) && RS_abs(turn) > 0.0087266462f) || bot->flags & BOT_KEEPS_TURNING) {
        float angle = turn;
        if (turn > step)
            angle = step;
        else if (turn < -step)
            angle = -step;
        if (RS_abs(angle) > RS_abs(turn))
            angle = turn;
        if (!(bot->flags & BOT_KEEPS_TURNING))
            bot->turn_speed = angle / seconds;
        else
            angle = bot->turn_speed * seconds;
        float cosine;
        float sine = RS_sinCos(&cosine, angle);
        float x = transform->rotation[2].u.values[0];
        transform->rotation[2].u.values[0] = x * cosine + transform->rotation[2].u.values[2] * sine;
        transform->rotation[2].u.values[2] = transform->rotation[2].u.values[2] * cosine - x * sine;
        x = transform->rotation[0].u.values[0];
        transform->rotation[0].u.values[0] = x * cosine + transform->rotation[0].u.values[2] * sine;
        transform->rotation[0].u.values[2] = transform->rotation[0].u.values[2] * cosine - x * sine;
        x = transform->rotation[1].u.values[0];
        transform->rotation[1].u.values[0] = x * cosine + transform->rotation[1].u.values[2] * sine;
        transform->rotation[1].u.values[2] = transform->rotation[1].u.values[2] * cosine - x * sine;
    }
    return turn;
}

inline int RS_isHit(const OBJcharacter *character) { return character->action == CHARACTER_IS_HIT; }

inline int RS_isDead(const OBJcharacter *character) { return character->action == CHARACTER_IS_DEAD; }

inline int RS_touchesBlocker(const NearbyEntry *nearby) { return nearby->touch_flags & NEARBY_TOUCHES_BLOCKER; }

// Lets a bot walk for one frame: changes its speed and turns its velocity to a direction. direction: 0: straight on. It stands if something is in its way.
// While the character plays the animation for a hit, and when it is dead, its animation moves it instead.
void RS_botWalk(AIbot *bot, Transform *transform, float speed, const Vec3 *direction)
{
    Vec3 way;
    OBJcharacter *character = bot->move->RS_getCharacter();
    if (character && (RS_isHit(character) || RS_isDead(character))) {
        Vec3 motion;
        motion = bot->move->RS_aiGetAnimation()->RS_getAnimationMotion();
        way.RS_setScaled(transform->rotation[2], motion.u.values[2]);
        way.RS_addScaled(transform->rotation[0], motion.u.values[0]);
        transform->velocity = way;
        speed = RS_vec3Normalize(&way);
        transform->speed = speed;
        direction = &way;
    }
    if (bot->more_flags & BOT_JUMPS && bot->has_landed && speed != 0.0f) {
        bot->more_flags &= ~BOT_JUMPS;
        character = bot->move->RS_getCharacter();
        if (character)
            RS_characterSetAction(character, CHARACTER_STANDS);
    }
    if (speed != 0.0f) {
        if (bot->flags & BOT_ALWAYS_RUNS && bot->squad_place == 0)
            speed = bot->run_speed;
        else if (bot->flags & BOT_ALWAYS_WALKS && bot->squad_place == 0)
            speed = bot->walk_speed;
        int is_above = 0;
        if (bot->more_flags & BOT_STAYS_UP && player_manager && player_manager->RS_getObject(0))
            is_above = player_manager->RS_getObject(0)->transform.position.u.values[1] < transform->position.u.values[1] - 5.0f;
        if (bot->more_flags & BOT_IS_HELD || is_above || (bot->flags & BOT_IS_BLOCKED && bot->more_flags & BOT_STOPS_WHEN_BLOCKED))
            speed = 0.0f;
    }
    if (!bot->has_landed)
        return;
    if (!direction)
        direction = &transform->rotation[2];
    if (speed != 0.0f) {
        NearbyEntry *nearby = bot->move->RS_getNearby();
        if (nearby && nearby->is_waiting && !RS_touchesBlocker(nearby))
            speed = 0.0f;
    }
    float step = bot->acceleration * frame_seconds;
    if (transform->speed <= step)
        VecNormalize(&transform->velocity, direction);
    else {
        float heading = RS_directionGetHeading(transform->velocity.u.values[0], transform->velocity.u.values[2]);
        float turn = RS_angleDifference(RS_directionGetHeading(direction->u.values[0], direction->u.values[2]), heading);
        RS_vec3Normalize(&transform->velocity);
        const BotKind &kind = bot_kinds[bot->kind];
        if (!(kind.flags & BOT_KIND_WALKS_BACK) && RS_abs(turn) > 1.5707964f)
            speed = 0.0f;
        else {
            float limit = kind.walk_turn_speed * frame_seconds;
            if (turn > limit)
                turn = limit;
            else if (turn < -limit)
                turn = -limit;
            float cosine;
            float sine = RS_sinCos(&cosine, turn);
            float x = transform->velocity.u.values[0];
            transform->velocity.u.values[0] = x * cosine + transform->velocity.u.values[2] * sine;
            transform->velocity.u.values[2] = transform->velocity.u.values[2] * cosine - x * sine;
        }
    }
    if (transform->speed != speed) {
        if (transform->speed > speed) {
            transform->speed -= step;
            if (transform->speed < speed)
                transform->speed = speed;
        } else if (transform->speed < speed) {
            transform->speed += step;
            if (transform->speed > speed)
                transform->speed = speed;
        }
    }
    if (transform->speed != 0.0f) {
        if (bot->flags & BOT_CROUCHES)
            bot->flags ^= BOT_CROUCHES;
    }
    transform->velocity.RS_scale(transform->speed);
}

// Lets a bot get out of the way of somebody for one frame when he is nearer than distance: it goes to a place next to him, or straight on if he is behind
// it. Returns whether it does that or stands because of him. result: gets how far away he is; may be 0. BUG: at the end it clears the flag of
// RS_botRetreatFrom and not its own, so once a wall has stopped it here it never goes out of the way again, but only stands.
int RS_botGiveWayTo(AIbot *bot, Transform *transform, Transform *other, float *result, float distance)
{
    if (bot->flags & (BOT_IGNORES_AIMING | BOT_NEVER_GIVES_WAY)) {
        if (result)
            *result = 100.0f;
        return 0;
    }
    float other_distance = RS_vec3DistanceFlat(&transform->position, &other->position);
    Vec3 way;
    way.RS_setDifference(other->position, transform->position);
    RS_vec3Normalize(&way);
    if (result)
        *result = other_distance;
    if (other_distance < distance) {
        if (!(bot->more_flags & BOT_CANT_GIVE_WAY) && bot->state != BOT_BOARD) {
            float speed = 0.0f;
            if (bot->has_hit_wall && bot->wall_normal.RS_dot(transform->velocity) < -0.4f)
                bot->more_flags |= BOT_CANT_GIVE_WAY;
            float side;
            Vec3 place;
            if (transform->rotation[2].RS_dot(way) > -0.5f) {
                side = distance;
                if (transform->rotation[0].RS_dot(way) > 0.0f)
                    side = -side;
                place.RS_setAlong(other->position, transform->rotation[0], side);
            } else
                place.RS_setSum(transform->position, transform->rotation[2]);
            Vec3 place_way;
            place_way.RS_setDifference(place, transform->position);
            RS_botTurnToHeading(bot, transform, RS_directionGetHeading(place_way.u.values[0], place_way.u.values[2]), 0);
            if (other->speed < bot->walk_speed)
                speed = bot->walk_speed;
            else
                speed = other->speed;
            if (transform->speed < speed)
                RS_botWalk(bot, transform, speed, 0);
            else
                RS_botWalk(bot, transform, transform->speed, 0);
            RS_transformStraightenAround(transform, 1);
            if (bot->flags & BOT_CROUCHES)
                bot->flags ^= BOT_CROUCHES;
        } else {
            RS_botWalk(bot, transform, 0.0f, 0);
            Vec3 other_way;
            other_way.RS_setDifference(other->position, transform->position);
            RS_botTurnToHeading(bot, transform, RS_directionGetHeading(other_way.u.values[0], other_way.u.values[2]), 0);
            RS_transformSetLevel(transform);
        }
        return 1;
    }
    bot->more_flags &= ~BOT_CANT_RETREAT;
    return 0;
}

// Which way it is from one place to another, in radians.
inline float RS_getHeadingTo(const Vec3 &from, const Vec3 &to)
{
    Vec3 way;
    way.RS_setDifference(to, from);
    return RS_directionGetHeading(way.u.values[0], way.u.values[2]);
}

inline int RS_cantRetreat(const AIbot *bot) { return bot->more_flags & BOT_CANT_RETREAT; }

// Lets a bot walk backwards for one frame, with its face to its target, when that is nearer than distance. If there is a wall behind it, it only stands.
// Returns whether it does one of these. result: gets how far away the target is; may be 0.
int RS_botRetreatFrom(AIbot *bot, Transform *transform, Transform *target, float *result, float distance)
{
    if (bot->flags & (BOT_IGNORES_AIMING | BOT_NEVER_GIVES_WAY)) {
        if (result)
            *result = 100.0f;
        return 0;
    }
    float target_distance = RS_vec3DistanceFlat(&transform->position, &target->position);
    float approach = transform->rotation[2].RS_dot(target->velocity);
    if (approach < 0.0f) // the target comes nearer
        target_distance += approach;
    if (result)
        *result = target_distance;
    if (target_distance < distance) {
        if (!RS_cantRetreat(bot) && bot->state != BOT_BOARD) {
            if (bot->has_hit_wall && bot->wall_normal.RS_dot(transform->velocity) < -0.4f)
                bot->more_flags |= BOT_CANT_RETREAT;
            Vec3 way;
            way.RS_setDifference(transform->position, target->position);
            if (RS_vec3Normalize(&way) < 0.001f)
                way.RS_setScaled(transform->rotation[2], -1.0f);
            float side = target->rotation[0].RS_dot(way);
            if (RS_abs(side) < 0.3f) { // the target looks at it, or away from it: it goes to the side as well
                if (side >= 0.0f)
                    side = -1.0f;
                else
                    side = 1.0f;
                way.RS_addScaled(transform->rotation[0], side);
                RS_vec3Normalize(&way);
            }
            RS_botWalk(bot, transform, 4.0f, &way);
            way.RS_setAlong(transform->position, way, -10.0f);
            Vec3 opposite; // of the way that it walks
            opposite.RS_setDifference(way, transform->position);
            RS_botTurnToHeading(bot, transform, RS_directionGetHeading(opposite.u.values[0], opposite.u.values[2]), 0);
            AIMOVEcharacter *move = bot->move->RS_getCharacterMove();
            if (move)
                move->action_delay = 0.0f;
            RS_transformSetLevel(transform);
        } else {
            RS_botWalk(bot, transform, 0.0f, 0);
            RS_botTurnToHeading(bot, transform, RS_getHeadingTo(transform->position, target->position), 0);
            RS_transformSetLevel(transform);
        }
        bot->flags |= BOT_RETREATS;
        return 1;
    }
    bot->more_flags &= ~BOT_CANT_RETREAT;
    return 0;
}

// Looks whether a bot has walked into something in this frame, and pushes it out of that. One that a moving APC hits is destroyed, except for
// walkers.
void RS_botCollideWithWalls(AIbot *bot, Transform *transform)
{
    // The wait between two looks. The time is set to -1 first, so the bot looks in every frame.
    bot->wall_time = -1.0f;
    bot->wall_time -= frame_seconds;
    if (bot->wall_time >= 0.0f && !bot->has_hit_wall)
        return;
    if (bot->wall_time < 0.0f)
        bot->wall_time += 0.2f;

    R3Object *object = bot->move->object;
    int hidden_handles[2];
    int hidden_count;
    hidden_handles[0] = object->handle;
    // The bot itself does not count, and neither does what it gets into, except in the level at the Sarlacc's pit.
    if (bot->state == BOT_BOARD && RS_levelHistoryGet(0, 0) != LEVEL_NUMBER_B_05_SARLACC_PIT) {
        hidden_handles[1] = bot->state_data.board.object;
        hidden_count = 2;
    } else
        hidden_count = 1;
    // RAY_BOXES is also one of the two bits of RAY_COLLISION_AI, and 0x8000 one of RAY_COLLISION_ENEMY: that shape counts only for a bot without
    // BOT_IGNORES_ENEMY_SHAPES.
    int flags = RAY_USUAL | RAY_BOXES | RAY_DEFAULT_SHAPE;
    if (!(bot->flags & BOT_IGNORES_ENEMY_SHAPES))
        flags = RAY_USUAL | RAY_BOXES | RAY_DEFAULT_SHAPE | 0x8000;

    Vec3 start;
    Vec3 way;
    way.RS_setDifference(transform->position, bot->last_place);
    Vec3 direction;
    float distance = VecNormalize(&direction, &way);
    if (distance < 0.00001f) {
        way = transform->rotation[2]; // does nothing
        VecNormalize(&direction, &transform->rotation[2]);
    }
    float radius = 0.32f;
    float length = distance;
    if (length <= 0.001f)
        length = 0.001f;
    start.u.values[0] = bot->last_place.u.values[0];
    if (bot->kind == BOT_TYPE_DAGOBAH_SPIDER) // the dagobah spider is lower
        start.u.values[1] = bot->last_place.u.values[1] + 0.4f;
    else
        start.u.values[1] = bot->last_place.u.values[1] + 0.95f;
    start.u.values[2] = bot->last_place.u.values[2];
    Vec3 old_position = transform->position;
    GroundHit hits[10]; // the first one is not in the list
    int has_normal = 0;
    GroundHit *all_hits = hits;
    HitList list(&hits[1], 9);
    RS_collideSetHitList(&list);
    if (RS_collideSweep(&start, &direction, length, radius, flags | RAY_STARTS_INSIDE, all_hits, bot_wall_types, 1, hidden_handles, hidden_count)) {
        Vec3 push;
        push.RS_set(0.0f, 0.0f, 0.0f);

        for (int i = 0; i <= list.count; i++) {
            GroundHit *hit = &all_hits[i];
            if (RS_floatIsInvalid(hit->normal.u.values[0]) || RS_floatIsInvalid(hit->normal.u.values[1]) || RS_floatIsInvalid(hit->normal.u.values[2])
                || RS_floatIsInvalid(hit->position.u.values[0]) || RS_floatIsInvalid(hit->position.u.values[1]) || RS_floatIsInvalid(hit->position.u.values[2]))
                continue;
            if (hit->normal.u.values[1] > 0.5f) // it can walk on that
                continue;
            // too far away, unless it has walked into something in the frame before
            if (!bot->has_hit_wall && hit->distance >= distance && hit->distance >= 0.5f)
                continue;
            const Vec3 *normal = &hit->normal;
            if (!has_normal) {
                has_normal = 1;
                bot->wall_normal = all_hits[i].normal;
            }
            Vec3 place; // does nothing
            place.RS_setAlong(hit->position, *normal, radius + 0.01f);
            normal = &all_hits[i].normal;
            // The farthest push counts, for each axis.
            if (hit->fraction == 0.0f) {
                Vec3 step;
                step.RS_setDifference(hit->position_2, transform->position);
                step.RS_addScaled(*normal, 0.01f);
                if (RS_abs(step.u.values[0]) > RS_abs(push.u.values[0]))
                    push.u.values[0] = step.u.values[0];
                if (RS_abs(step.u.values[2]) > RS_abs(push.u.values[2]))
                    push.u.values[2] = step.u.values[2];
            } else {
                Vec3 side; // does nothing
                RS_vec3Cross(&side, &transform->rotation[1], normal);
                Vec3 step;
                step.RS_setDifference(hit->position_2, old_position);
                float depth = normal->RS_dot(step);
                if (depth < 0.0f)
                    depth -= 0.01f;
                else
                    depth += 0.01f;
                step.RS_setScaled(*normal, depth);
                if (RS_abs(step.u.values[0]) > RS_abs(push.u.values[0]))
                    push.u.values[0] = step.u.values[0];
                if (RS_abs(step.u.values[2]) > RS_abs(push.u.values[2]))
                    push.u.values[2] = step.u.values[2];
            }
            if (bot->kind != BOT_TYPE_WALKER && hit->kind == HIT_KIND_OBJECT) {
                R3Object *wall = RS_handleToObject(hit->object_handle);
                if (wall && wall->transform.speed > 2.0f && dynamic_cast<OBJaPC *>(wall)) {
                    Message message;
                    message.RS_setHit(-1, 0, -1, 0, 10000000, 0, 0);
                    RS_objectSendMessage(&message, object);
                    return;
                }
            }
        }
        transform->position.RS_add(push);
        transform->velocity.RS_setDifference(transform->position, bot->last_place);
        transform->velocity.u.values[1] = 0.0f;
        if (frame_seconds != 0.0f)
            transform->velocity.RS_scale(1.0f / frame_seconds);
        transform->speed = RS_vec3Length(&transform->velocity);
        bot->has_hit_wall = 1;
    } else
        bot->has_hit_wall = 0;
}

// Does BOT_COMMAND_SET_TARGETS: the bot, and its whole squad if it is the leader, gets other targets. It is done at once.
int RS_botDoSetTargets(AIbot *bot)
{
    int i;
    if (bot->commands[bot->command].targets.action == BOT_TARGETS_REMOVE_ALL) {
        RS_botTargetsClear(&bot->targets);
        if (bot->squad_place == 0 && bot->squad) {
            for (i = 1; i < bot->squad->size; i++) {
                if (bot->squad->members[i])
                    RS_botTargetsClear(&bot->squad->members[i]->targets);
            }
        }
    } else if (bot->commands[bot->command].targets.object == -1) {
        int type;
        if (bot->move->object->affiliation == SIDE_REBEL) {
            switch (bot->commands[bot->command].targets.group) {
            case BOT_TARGET_GROUP_PLAYERS: type = GRP_PLAYER; break;
            case BOT_TARGET_GROUP_TROOPERS: type = GRP_TARGET_CLASS_IMPERIAL_TROOPER; break;
            case BOT_TARGET_GROUP_OFFICERS: type = GRP_TARGET_CLASS_IMPERIAL_OFFICER; break;
            case BOT_TARGET_GROUP_CHARACTERS: type = GRP_TARGET_CLASS_IMPERIAL_GROUND_UNIT; break;
            case BOT_TARGET_GROUP_CRAFTS: type = GRP_AI_IMPERIAL_CRAFTS; break;
            default: return 0;
            }
        } else {
            switch (bot->commands[bot->command].targets.group) {
            case BOT_TARGET_GROUP_PLAYERS: type = GRP_PLAYER; break;
            case BOT_TARGET_GROUP_TROOPERS: type = GRP_TARGET_CLASS_REBEL_TROOPER; break;
            case BOT_TARGET_GROUP_OFFICERS: type = GRP_TARGET_CLASS_REBEL_OFFICER; break;
            case BOT_TARGET_GROUP_CHARACTERS: type = GRP_TARGET_CLASS_REBEL_GROUND_UNIT; break;
            case BOT_TARGET_GROUP_CRAFTS: type = GRP_AI_REBEL_CRAFTS; break;
            default: return 0;
            }
        }
        if (bot->commands[bot->command].targets.action) {
            RS_botTargetsAddType(&bot->targets, type, bot->commands[bot->command].targets.priority);
            if (bot->squad_place == 0 && bot->squad) {
                for (i = 1; i < bot->squad->size; i++) {
                    if (bot->squad->members[i])
                        RS_botTargetsAddType(&bot->squad->members[i]->targets, type, bot->commands[bot->command].targets.priority);
                }
            }
        } else {
            RS_botTargetsRemoveType(&bot->targets, type);
            if (bot->squad_place == 0 && bot->squad) {
                for (i = 1; i < bot->squad->size; i++) {
                    if (bot->squad->members[i])
                        RS_botTargetsRemoveType(&bot->squad->members[i]->targets, type);
                }
            }
        }
    } else if (bot->commands[bot->command].targets.action) {
        RS_botTargetsAddObject(&bot->targets, bot->commands[bot->command].targets.object, bot->commands[bot->command].targets.priority);
        if (bot->squad_place == 0 && bot->squad) {
            for (i = 1; i < bot->squad->size; i++) {
                if (bot->squad->members[i])
                    RS_botTargetsAddObject(&bot->squad->members[i]->targets, bot->commands[bot->command].targets.object,
                                           bot->commands[bot->command].targets.priority);
            }
        }
    } else {
        RS_botTargetsRemoveObject(&bot->targets, bot->commands[bot->command].targets.object);
        if (bot->squad_place == 0 && bot->squad) {
            for (i = 1; i < bot->squad->size; i++) {
                if (bot->squad->members[i])
                    RS_botTargetsRemoveObject(&bot->squad->members[i]->targets, bot->commands[bot->command].targets.object);
            }
        }
    }
    return 0;
}

// Whether a BOT_COMMAND_REMOVE_BY_COUNTER can be done now: one of the level's numbers is as it should be, and it was not done before.
int RS_botCanRemoveByCounter(AIbot *bot, int index)
{
    if (bot->commands[index].counter.is_done)
        return 0;
    const int *counter = &level_counters[bot->commands[index].counter.counter & 127];
    int value = bot->commands[index].counter.value;
    switch (bot->commands[index].counter.comparison) {
    case COMPARE_EQUAL:
        return *counter == value;
    case COMPARE_NOT_EQUAL:
        return *counter != value;
    case COMPARE_LESS:
        return *counter < value;
    case COMPARE_NOT_MORE:
        return *counter <= value;
    case COMPARE_MORE:
        return *counter > value;
    case COMPARE_NOT_LESS:
        return *counter >= value;
    }
    return 0;
}

// Sets or clears one of the flags of a bot, for BOT_COMMAND_SET_FLAG. The scripts have numbers of their own for the flags.
void RS_botSetFlag(AIbot *bot, int flag, int is_cleared)
{
    int flags = 0;
    int more_flags = 0;
    switch (flag) {
    case 0:
        flags = BOT_NEVER_ATTACKS;
        break;
    case 1:
        flags = BOT_TAKES_NO_DAMAGE;
        break;
    case 2:
        flags = BOT_NEVER_FALLS_BACK;
        break;
    case 3:
        flags = BOT_FACES_TARGET;
        break;
    case 4:
        flags = BOT_ALWAYS_RUNS;
        break;
    case 6:
        flags = BOT_ALWAYS_WALKS;
        break;
    case 5:
        flags = BOT_TURNS_WALKING;
        break;
    case 7:
        flags = BOT_NEVER_HIDES;
        break;
    case 8:
        flags = BOT_NEVER_FLEES;
        break;
    case 9:
        flags = BOT_IGNORES_ENEMY_SHAPES;
        break;
    case 10:
        flags = BOT_TAKES_NO_LASER_DAMAGE;
        break;
    case 11:
        flags = BOT_SHOWS_NO_HITS;
        break;
    case 12:
        flags = BOT_IGNORES_AIMING;
        break;
    case 13:
        more_flags = BOT_IGNORES_AIMING_TOO;
        break;
    case 14:
        more_flags = BOT_BRAKES_AT_END;
        break;
    case 15:
        more_flags = BOT_IS_DEADLY;
        RS_botSetDamage(bot, 10000);
        break;
    case 16:
        more_flags = BOT_STAYS;
        break;
    case 17:
        more_flags = BOT_HELD_OUT_OF_VIEW;
        break;
    case 18:
        more_flags = BOT_STAYS_CLOSE;
        break;
    case 19:
        more_flags = BOT_STAYS_UP;
        break;
    case 20:
        more_flags = BOT_GROUND_BY_BOXES;
        break;
    case 21:
        more_flags = BOT_HUNTS_PLAYER;
        break;
    case 22:
        more_flags = BOT_STOPS_WHEN_BLOCKED;
        break;
    case 23:
        more_flags = BOT_NO_COMPANION_TARGETS;
        break;
    }
    if (!is_cleared) {
        bot->flags |= flags;
        bot->more_flags |= more_flags;
    } else {
        bot->flags &= ~flags;
        bot->more_flags &= ~more_flags;
    }
}

// Starts BOT_BOARD: the bot gets into the object that its spawner stands on, for example a big ship. If it leads a squad, all others do so, too.
// They start at the places that it gives them (RS_getPassengerStart).
void RS_botStartBoarding(AIbot *bot)
{
    L3Dspawner *spawner = bot->move->spawner;
    if (!spawner || !spawner->carrier_id)
        return;
    int handle;
    R3Object *carrier = 0;
    if (RS_scriptResolveId(&handle, 1, (u16)spawner->carrier_id, 0) == 1)
        carrier = RS_handleToObject(handle);
    if (!carrier)
        return;
    AI *ai = dynamic_cast<AI *>(carrier);
    if (!ai)
        return;
    RS_botChangeState(bot, BOT_BOARD);
    bot->state_flags |= BOT_STATE_IGNORES_TARGETS | BOT_STATE_IGNORES_COMMANDS;
    bot->state_data.board.object = handle;
    ai->RS_getBoardingPlace(&bot->state_data.board.place, bot->squad_place);
    ai->RS_startBoarding();
    bot->move->ground_handle = handle;
    if (!bot->squad)
        return;
    if (bot->squad_place == 0) {
        for (int i = 1; i < bot->squad->size; i++) {
            AIbot *member = bot->squad->members[i];
            if (member) {
                member->move->RS_setSpawner(spawner);
                RS_botStartBoarding(member);
            }
        }
    } else {
        R3Object *object = bot->move->object;
        Transform &transform = object->RS_changeTransform();
        ai->RS_getPassengerStart(&transform.position, bot->squad_place);
        bot->last_place = transform.position;
        object->RS_applyTransform();
    }
}

// Walks to a place without slowing down.
inline void RS_botRunTo(AIbot *bot, Transform *transform, const Vec3 *place, float speed, float *heading)
{
    Vec3 way;
    way.RS_setDifference(*place, transform->position);
    float wanted = RS_directionGetHeading(way.u.values[0], way.u.values[2]);
    RS_botWalkHeading(bot, transform, wanted, speed, heading, RS_wayLength(way));
}

// BOT_BOARD for one frame: the bot runs to the door of an object that carries troops. While the door is closed it waits. When it is there, or if the object
// is gone, it goes on with its commands.
int RS_botUpdateBoarding(AIbot *bot, Transform *transform)
{
    int is_over = 0;
    OBJcraft *craft = (OBJcraft *)RS_handleToObject(bot->state_data.board.object);
    if (!craft)
        is_over = 1;
    else if (craft->RS_isDoorOpen()) {
        RS_botRunTo(bot, transform, &bot->state_data.board.place, bot->run_speed, 0);
        RS_transformStraightenAround(transform, 1);
        if (!craft->RS_isInside(transform->position.u.values[0], transform->position.u.values[2]))
            bot->move->ground_handle = -1;
        if (RS_vec3DistanceFlat(&transform->position, &bot->state_data.board.place) < 2.0f)
            is_over = 1;
    } else
        transform->velocity.RS_set(0.0f, 0.0f, 0.0f);
    if (is_over) {
        bot->move->ground_handle = -1;
        RS_startBotCommand(bot, bot->command);
    }
    return 1;
}

}

// Empties a HitList.
void HitList::RS_clear()
{
    count = 0;
    mark_count = 0;
    marks[0] = 0;
}

// The end of a bot: it leaves its squad and its player, and gives back its place for taking cover.
AIbot::~AIbot()
{
    if (squad)
        RS_squadRemoveMember(squad, squad_place);
    RS_botLeavePlayer(this);
    RS_botFreeCover(this);
}

// Frees all lists of places where bots can take cover, at the end of a level.
void RS_coverFreeLists()
{
    for (int i = 0; i < MAX_COVER_LISTS; i++) {
        if (cover_places[i]) {
            RS_memFree(cover_places[i]);
            cover_places[i] = 0;
        }
    }
}

// Marks the level data of the object that leads the squad of a bot: that one is never put into the lists of the objects that wait or are too far away, and
// is not marked when it is destroyed.
void RS_botMarkLeaderRecord(const AIbotInfo *info)
{
    L3DmodelObject *leader = static_cast<L3DmodelObject *>(RS_l3dObjectFromHandle(info->leader_l3d_handle));
    if (leader)
        leader->common.flags |= L3D_COMMON_NOT_MARKED | L3D_COMMON_NEVER_FAR;
}

// Counts down how long the bots still count as warned: until then no new sound is played when one of them sees the player.
void RS_botsUpdateWarnedTime(float seconds)
{
    if (bots_warned_time != 0.0f) {
        bots_warned_time -= seconds;
        if (bots_warned_time < 0.0f)
            bots_warned_time = 0.0f;
    }
}

// A bot starts to get out of the view between the camera and the player. Always returns 1.
int RS_botStartGiveWay(AIbot *bot)
{
    if (bot->state != BOT_GIVE_WAY) {
        RS_botChangeState(bot, BOT_GIVE_WAY);
        bot->state_flags |= BOT_STATE_IGNORES_TARGETS;
        if (bot_kinds[bot->kind].flags & BOT_KIND_FACES_TARGET_LATER)
            bot->state_flags |= BOT_STATE_FACES_TARGET;
        bot->state_data.give_way.has_stopped = 0;
    }
    return 1;
}

// Sets the gap between two grenades of all computer-controlled characters together: when the player has an AT-PT they throw them twice as often.
void RS_botsSetGrenadeGap(const PLAYER *player)
{
    if (player->type == PLAYER::PLAYER_TYPE_ATPT)
        bot_grenade_gap = 2.5f;
    else
        bot_grenade_gap = 5.0f;
}

// A bot forgets an object: see RS_botTargetsForgetObject.
void RS_botForgetObject(AIbot *bot, int handle)
{
    RS_botTargetsForgetObject(&bot->targets, handle);
}

// A bot joins the attack wave of the spawner that it came from, if there is one. It need not wait for room in that (RS_botStartAttack).
void RS_botJoinAttackWave(AIbot *bot, const L3Dspawner *spawner)
{
    if (spawner->object_class == L3D_CLASS_SPAWNER) {
        AttackWave *wave = RS_attackWaveFind(spawner);
        if (wave) {
            bot->wave = wave;
            bot->flags |= BOT_HAS_WAVE;
        }
    }
}

// Whether a bot is on its last way: it has little health left and goes straight to its target. A probe droid blows itself up when it is there
// (AIMOVEprobeDroid::RS_aiUpdate).
int RS_botIsCharging(AIbot *bot)
{
    if (bot->state == BOT_ATTACK && bot->state_flags & BOT_STATE_CHARGES)
        return 1;
    return 0;
}

// Every BOT_COMMAND_FOLLOW_OBJECT of a bot that is about one object gets another one instead, for example the new leader of a squad.
void RS_botReplaceFollowedObject(AIbot *bot, int old_object, int new_object)
{
    for (int i = 0; i < bot->command_count; i++) {
        if (bot->commands[i].kind == BOT_COMMAND_FOLLOW_OBJECT && bot->commands[i].object.object == old_object)
            bot->commands[i].object.object = new_object;
    }
}

// Gives the leader of the squad that a bot belongs to, or the bot itself if it has none. The commands of the script go to that one.
AIbot *RS_botGetSquadLeader(AIbot *bot)
{
    if (bot->squad)
        return bot->squad->members[0];
    return bot;
}

// Empties the list of commands of a bot, except for what it does when it has no other.
void RS_botClearCommands(AIbot *bot)
{
    bot->command_count = 0;
    bot->command = MAX_BOT_COMMANDS - 1;
    bot->watch_command = -1;
    bot->message_command = -1;
}

// Gives a bot a command. place: BOT_COMMAND_LAST, BOT_COMMAND_FIRST or BOT_COMMAND_DEFAULT; a destroyed one always gets it as the last. is_once: it
// is taken off the list when it is done. Returns where it is in the list; the caller then sets its data.
int RS_botAddCommand(AIbot *bot, int place, int is_once, int kind)
{
    return RS_addBotCommand(bot, place, is_once, kind);
}

// Takes the command with this id off the list of a bot.
void RS_botRemoveCommandById(AIbot *bot, int id)
{
    RS_removeBotCommand(bot, id);
}

// Takes a command off the list of a bot. If it was the one that the bot follows, the next one starts.
void RS_botRemoveCommand(AIbot *bot, int index)
{
    RS_takeBotCommand(bot, index);
}

extern "C" {

// Whether a bot may start a command: always. Most kinds of commands have this one, see bot_command_kinds.
int RS_botCanAlwaysStart(AIbot *bot, int index)
{
    return 1;
}

// Whether a bot may start a command of one of the kinds that are only done once: it may if it has not started it yet.
int RS_botCanStartOnce(AIbot *bot, int index)
{
    return !bot->commands[index].is_started;
}

// A bot starts a command of its list. Some are done at once, or can't be started now: then it goes on with the next one. After the last one it does
// what it does when it has no command.
void RS_botStartCommand(AIbot *bot, int index)
{
    RS_startBotCommand(bot, index);
}

// Lets a bot walk to a place for one frame. end_speed: how fast it still is when it gets there, or -1: it does not slow down before that.
void RS_botWalkTo(AIbot *bot, Transform *transform, const Vec3 *place, float speed, float end_speed, float *heading)
{
    Vec3 way;
    way.RS_setDifference(*place, transform->position);
    float wanted = RS_directionGetHeading(way.u.values[0], way.u.values[2]);
    if (end_speed != -1.0f) {
        float distance = RS_wayLength(way);
        float acceleration;
        if (transform->speed > end_speed)
            acceleration = -bot->acceleration;
        else
            acceleration = bot->acceleration;
        float time = (end_speed - transform->speed) / acceleration;
        if (transform->speed * time + 0.5f * acceleration * time * time > distance)
            speed = end_speed;
    }
    RS_botWalkHeading(bot, transform, wanted, speed, heading, RS_vec3Length(&way));
}

// A bot turns towards a place for one frame, without walking. Returns how far it still had to turn before that; heading: gets the way that it pointed
// before, may be 0.
float RS_botTurnTo(AIbot *bot, Transform *transform, const Vec3 *place, float *heading)
{
    Vec3 way;
    way.RS_setDifference(*place, transform->position);
    return RS_botTurnToHeading(bot, transform, RS_directionGetHeading(way.u.values[0], way.u.values[2]), heading);
}

// Gives a bot a BOT_COMMAND_SET_TARGETS for one object. place and is_once: see RS_addBotCommand; action: see BOT_TARGETS_...
void RS_botAddTargetObjectCommand(AIbot *bot, int place, int is_once, int action, int object, int priority)
{
    int index = RS_addBotCommand(bot, place, is_once, BOT_COMMAND_SET_TARGETS);
    bot->commands[index].targets.action = action;
    bot->commands[index].targets.object = object;
    bot->commands[index].targets.priority = priority;
}

// Gives a bot a BOT_COMMAND_SET_TARGETS for a group of objects. place and is_once: see RS_addBotCommand; action: see BOT_TARGETS_...
void RS_botAddTargetGroupCommand(AIbot *bot, int place, int is_once, int action, int group, int priority)
{
    int index = RS_addBotCommand(bot, place, is_once, BOT_COMMAND_SET_TARGETS);
    bot->commands[index].targets.action = action;
    bot->commands[index].targets.group = group;
    bot->commands[index].targets.object = -1;
    bot->commands[index].targets.priority = priority;
}

// Gives a bot a BOT_COMMAND_SET_TARGETS that removes all its targets. place and is_once: see RS_addBotCommand.
void RS_botAddRemoveTargetsCommand(AIbot *bot, int place, int is_once)
{
    int index = RS_addBotCommand(bot, place, is_once, BOT_COMMAND_SET_TARGETS);
    bot->commands[index].targets.action = BOT_TARGETS_REMOVE_ALL;
}

// Starts BOT_COMMAND_DESTROYED: the bot has no health left. It leaves its squad, its player and its attack wave.
int RS_botStartDestroyed(AIbot *bot)
{
    if (bot->squad) {
        RS_squadRemoveMember(bot->squad, bot->squad_place);
        bot->squad = 0;
    }
    RS_botLeavePlayer(bot);
    if (bot->wave && bot->flags & (BOT_IN_WAVE | BOT_HAS_WAVE)) {
        RS_attackWaveMemberGone(bot->wave);
        bot->flags &= ~(BOT_IN_WAVE | BOT_HAS_WAVE);
    }
    RS_botChangeState(bot, BOT_DESTROYED);
    bot->state_flags |= BOT_STATE_IGNORES_TARGETS;
    bot->command = 0;
    bot->commands[0].kind = BOT_COMMAND_DESTROYED;
    bot->targets.is_off = 1;
    R3Object *object = bot->move->object;
    if (RS_objectHasType(object, GRP_DESTRUCTIBLE))
        RS_objectRemoveType(object, GRP_DESTRUCTIBLE);
    return 1;
}

// What a bot does in BOT_DESTROYED: it stops and stands there.
int RS_botUpdateDestroyed(AIbot *bot, Transform *transform)
{
    RS_botWalk(bot, transform, 0.0f, 0);
    return 1;
}

// Gives a bot a BOT_COMMAND_REMOVE_BY_FLAG. place and is_once: see RS_addBotCommand.
void RS_botAddRemoveByFlagCommand(AIbot *bot, int place, int is_once, int command_id, int flag, int is_set)
{
    int index = RS_addBotCommand(bot, place, is_once, BOT_COMMAND_REMOVE_BY_FLAG);
    bot->commands[index].flag.command_id = command_id;
    bot->commands[index].flag.flag = flag;
    bot->commands[index].flag.is_set = is_set;
    bot->commands[index].flag.is_done = 0;
}

// Does BOT_COMMAND_REMOVE_BY_FLAG: if its condition is true now, another command is taken off the list of the bot. Always returns 0: the bot goes on
// with the next command.
int RS_botDoRemoveByFlag(AIbot *bot)
{
    if (RS_botCanRemoveByFlag(bot, bot->command)) {
        bot->commands[bot->command].flag.is_done = 1;
        RS_removeBotCommand(bot, bot->commands[bot->command].flag.command_id);
    }
    return 0;
}

// Whether a BOT_COMMAND_REMOVE_BY_FLAG can be done now: the flag of the level has the right value, and it was not done before.
int RS_botCanRemoveByFlag(AIbot *bot, int index)
{
    if (bot->commands[index].flag.is_done)
        return 0;
    if (!bot->commands[index].flag.flag)
        return 0;
    int is_true = RS_isLevelFlagSet(bot->commands[index].flag.flag);
    if (!bot->commands[index].flag.is_set)
        is_true ^= 1;
    return is_true;
}

// Gives a bot a BOT_COMMAND_REMOVE_BY_COUNTER. place and is_once: see RS_addBotCommand.
void RS_botAddRemoveByCounterCommand(AIbot *bot, int place, int is_once, int command_id, int counter, int comparison, int value)
{
    int index = RS_addBotCommand(bot, place, is_once, BOT_COMMAND_REMOVE_BY_COUNTER);
    bot->commands[index].counter.command_id = command_id;
    bot->commands[index].counter.is_done = 0;
    bot->commands[index].counter.counter = counter;
    bot->commands[index].counter.comparison = comparison;
    bot->commands[index].counter.value = value;
}

// Does BOT_COMMAND_REMOVE_BY_COUNTER, as RS_botDoRemoveByFlag does the other one: always returns 0.
int RS_botDoRemoveByCounter(AIbot *bot)
{
    if (RS_botCanRemoveByCounter(bot, bot->command)) {
        bot->commands[bot->command].counter.is_done = 1;
        RS_removeBotCommand(bot, bot->commands[bot->command].counter.command_id);
    }
    return 0;
}

// Takes a command off the list of a bot. number: its place there, the first one is 1.
void RS_botRemoveCommandByNumber(AIbot *bot, int number)
{
    RS_takeBotCommand(bot, number - 1);
}

// Gives a bot a BOT_COMMAND_WAIT. place and is_once: see RS_addBotCommand; time: in seconds, 0: for ever.
void RS_botAddWaitCommand(AIbot *bot, int place, int is_once, float time)
{
    int index = RS_addBotCommand(bot, place, is_once, BOT_COMMAND_WAIT);
    bot->commands[index].time = time;
}

// Starts BOT_COMMAND_WAIT: the bot stands for some seconds, or for ever.
int RS_botStartWait(AIbot *bot)
{
    RS_botChangeState(bot, BOT_WAIT);
    bot->state_data.time = bot->commands[bot->command].time;
    return 1;
}

// What a bot does in BOT_WAIT: it stands until the time is over. Returns 0 then. With a time of 0 it waits for ever.
int RS_botUpdateWait(AIbot *bot, Transform *transform)
{
    RS_botWalk(bot, transform, 0.0f, 0);
    if (bot->state_data.time != 0.0f) {
        bot->state_data.time -= frame_seconds;
        if (bot->state_data.time <= 0.0f)
            return 0;
    }
    return 1;
}

// Gives a bot a BOT_COMMAND_WATCH_PLAYER. place and is_once: see RS_addBotCommand.
void RS_botAddWatchPlayerCommand(AIbot *bot, int place, int is_once, int command_id, int counter, int distance)
{
    int index = RS_addBotCommand(bot, place, is_once, BOT_COMMAND_WATCH_PLAYER);
    bot->commands[index].watch.command_id = command_id;
    bot->commands[index].watch.counter = counter;
    bot->commands[index].watch.distance = distance;
}

// Starts BOT_COMMAND_WATCH_PLAYER: the bot remembers the command (RS_botThink looks how far away the player is) and goes on with the next one.
int RS_botDoWatchPlayer(AIbot *bot)
{
    bot->watch_command = bot->command;
    return 0;
}

// Gives a bot a BOT_COMMAND_SEND_MESSAGE. place and is_once: see RS_addBotCommand. The message is always the same one, whatever the script asks for.
void RS_botAddSendMessageCommand(AIbot *bot, int place, int is_once, int message)
{
    int index = RS_addBotCommand(bot, place, is_once, BOT_COMMAND_SEND_MESSAGE);
    bot->commands[index].message = MESSAGE_FROM_SCRIPT;
}

// Starts BOT_COMMAND_SEND_MESSAGE: the bot stops, and at the end of its update (RS_botUpdate) it sends its own object the message of the command, which
// destroys that.
int RS_botStartSendMessage(AIbot *bot)
{
    RS_botChangeState(bot, BOT_DESTROYED);
    bot->message_command = bot->command;
    return 1;
}

// Gives a bot a BOT_COMMAND_SET_CROUCHING. place and is_once: see RS_addBotCommand.
void RS_botAddSetCrouchingCommand(AIbot *bot, int place, int is_once, int crouching)
{
    int index = RS_addBotCommand(bot, place, is_once, BOT_COMMAND_SET_CROUCHING);
    bot->commands[index].crouching = crouching;
}

// Does BOT_COMMAND_SET_CROUCHING: says whether the bot crouches when it stands. If it leads a squad, that is for all of them.
int RS_botDoSetCrouching(AIbot *bot)
{
    int crouching = bot->commands[bot->command].crouching;
    RS_botSetCrouching(bot, crouching);
    if (bot->squad) {
        for (int i = 1; i < bot->squad->size; i++) {
            if (bot->squad->members[i])
                RS_botSetCrouching(bot->squad->members[i], crouching);
        }
    }
    return 0;
}

// Says whether a bot crouches when it stands: always, never, or by chance.
void RS_botSetCrouching(AIbot *bot, int crouching)
{
    bot->flags &= ~(BOT_NEVER_CROUCHES | BOT_ALWAYS_CROUCHES);
    if (crouching == BOT_CROUCHES_ALWAYS)
        bot->flags |= BOT_ALWAYS_CROUCHES;
    else if (crouching == BOT_CROUCHES_NEVER) {
        bot->flags |= BOT_NEVER_CROUCHES;
        bot->flags &= ~BOT_CROUCHES;
    }
}

// Gives a bot a BOT_COMMAND_SET_FLAG. place and is_once: see RS_addBotCommand.
void RS_botAddSetFlagCommand(AIbot *bot, int place, int is_once, int is_cleared, int flag)
{
    int index = RS_addBotCommand(bot, place, is_once, BOT_COMMAND_SET_FLAG);
    bot->commands[index].bot_flag.is_cleared = is_cleared;
    bot->commands[index].bot_flag.flag = flag;
}

// Does BOT_COMMAND_SET_FLAG: sets or clears a flag of the bot. If it leads a squad, that is for all of them.
int RS_botDoSetFlag(AIbot *bot)
{
    int flag = bot->commands[bot->command].bot_flag.flag;
    int is_cleared = bot->commands[bot->command].bot_flag.is_cleared;
    RS_botSetFlag(bot, flag, is_cleared);
    if (bot->squad) {
        for (int i = 1; i < bot->squad->size; i++) {
            if (bot->squad->members[i])
                RS_botSetFlag(bot->squad->members[i], flag, is_cleared);
        }
    }
    return 0;
}

// Gives a bot a BOT_COMMAND_SET_NUMBER. place and is_once: see RS_addBotCommand.
void RS_botAddSetNumberCommand(AIbot *bot, int place, int is_once, int kind, float value)
{
    int index = RS_addBotCommand(bot, place, is_once, BOT_COMMAND_SET_NUMBER);
    bot->commands[index].number.kind = kind;
    bot->commands[index].number.value = value;
}

// Does BOT_COMMAND_SET_NUMBER: changes one of the numbers that say how the bot fights. If it leads a squad, that is for all of them.
int RS_botDoSetNumber(AIbot *bot)
{
    float value = bot->commands[bot->command].number.value;
    int kind = bot->commands[bot->command].number.kind;
    RS_botSetNumber(bot, kind, value);
    if (bot->squad) {
        for (int i = 1; i < bot->squad->size; i++) {
            if (bot->squad->members[i])
                RS_botSetNumber(bot->squad->members[i], kind, value);
        }
    }
    return 0;
}

// Changes one of the numbers that say how a bot fights.
void RS_botSetNumber(AIbot *bot, int number, float value)
{
    switch (number) {
    case BOT_NUMBER_FAR_SPEED:
        bot->far_speed = value;
        break;
    case BOT_NUMBER_FAR_DISTANCE:
        bot->far_distance = value;
        break;
    case BOT_NUMBER_VIEW_ANGLE:
        bot->targets.view_cosine = RS_cos(value * 0.017453292f);
        break;
    case BOT_NUMBER_ATTACK_DISTANCE:
        bot->attack_distance = value;
        break;
    case BOT_NUMBER_RETREAT_DISTANCE:
        bot->retreat_distance = value;
        break;
    case BOT_NUMBER_GIVE_WAY_DISTANCE:
        bot->give_way_distance = value;
        break;
    case BOT_NUMBER_HEARING_DISTANCE:
        bot->hit_news.hearing_distance = value;
        if (value > max_hearing_distance)
            max_hearing_distance = value;
        break;
    }
}

// Gives a bot a BOT_COMMAND_CHANGE_COUNTER. place and is_once: see RS_addBotCommand.
void RS_botAddChangeCounterCommand(AIbot *bot, int place, int is_once, int is_subtracted, int amount, int counter)
{
    int index = RS_addBotCommand(bot, place, is_once, BOT_COMMAND_CHANGE_COUNTER);
    bot->commands[index].change.is_subtracted = is_subtracted;
    bot->commands[index].change.amount = amount;
    bot->commands[index].change.counter = counter;
}

// Does BOT_COMMAND_CHANGE_COUNTER: adds something to one of the level's numbers, or takes it away. The bot goes on with the next command at once.
int RS_botDoChangeCounter(AIbot *bot)
{
    if (!bot->commands[bot->command].change.is_subtracted)
        level_counters[bot->commands[bot->command].change.counter & 127] += bot->commands[bot->command].change.amount;
    else
        level_counters[bot->commands[bot->command].change.counter & 127] -= bot->commands[bot->command].change.amount;
    return 0;
}

// A bot takes the place of the leader of its squad, who was in BOT_BOARD: it has no object to get into, so it goes on with its commands
// in its next update.
void RS_botTakeOverBoarding(AIbot *bot, const AIbot *leader)
{
    bot->state_data.board.place = bot->move->object->transform.position;
    bot->state_data.board.object = -1;
}

}

// How long a bot waits after some shots until it fires again, in seconds. A better one waits less, but above 50 they are all the same. In a level where
// players fight each other the walkers fire much more often.
float RS_botGetFireDelay(AIbot *bot)
{
    float time;
    if (bot->kind == BOT_TYPE_TUSKEN_RAIDER)
        time = 1.5f;
    else if (bot->kind == BOT_TYPE_WALKER && versus_level)
        time = 0.2f;
    else if (bot->player == -1) {
        if (bot->info->skill <= 50)
            time = bot->info->skill * -0.074f + 4.0f;
        else
            time = 0.3f;
    } else
        time = 1.0f;
    return time;
}
