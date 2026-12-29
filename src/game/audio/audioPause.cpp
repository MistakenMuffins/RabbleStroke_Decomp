#include "audio/audio.h"
#include "audio/events.h"
#include "audio/level_audio.h"
#include "audio/music.h"
#include "audio/narrator.h"
#include "audio/sound_emitter.h"
#include "audio/sound_events.h"
#include "characters/character.h"
#include "globals.h"
#include "hud/hud.h"
#include "hud/pause.h"
#include "level_data/level_data.h"
#include "levels/level.h"
#include "main/saved_game.h"
#include "levels/level_numbers.h"
#include "models/model.h"
#include "objects/generic_object.h"
#include "objects/object.h"
#include "player/player.h"
#include "shading/texts.h"
#include "system/list.h"
#include "vehicles/speeder_bike.h"

// The sounds that are turned off while the game is paused, and on again afterwards.
List<PausedSound> pausable_sounds;

// Plays the sound of something that is hit, by the kind of the hit and what the thing is made of. For shots it also counts who has fired them: a
// vehicle or a gun, or a character; for others there is no sound. If a player is shot at, it only counts whether he is in a craft and whether he looks
// out of its cockpit. Returns 0 if it can't find out where the hit is.
int RS_hitPlaySound(void *data)
{
    const Message *message = (const Message *)data;
    OBJtychoSpeederBike *tycho = 0;
    int is_player = 0;
    PLAYERmanager *players = player_manager;
    PLAYER *player = 0;
    int by_vehicle = 0;
    int by_character = 0;
    int by_melee = 0;
    int by_speeder_bike = 0;
    int is_tycho = 0;
    int material;
    Transform place;

    if (message->sender_handle != -1) {
        R3Object *object = RS_handleToObject(message->sender_handle);

        if (object) {
            RS_objOwnerPlayerIndex(object);
            if (dynamic_cast<OBJcraft *>(object) || dynamic_cast<OBJturret *>(object) || dynamic_cast<OBJwalker *>(object))
                by_vehicle = 1;
            if (dynamic_cast<OBJcharacter *>(object))
                by_character = 1;
            if (dynamic_cast<OBJgamorreanGuardCharacter *>(object) || dynamic_cast<OBJdagobahSpiderCharacter *>(object))
                by_melee = 1;
            if (dynamic_cast<PLAYERcraftSpeederBike *>(object))
                by_speeder_bike = 1;
        }
    } else {
        R3Object *object = RS_handleToObject(message->shot_handle);

        if (object) {
            RS_objOwnerPlayerIndex(object);
            if (dynamic_cast<OBJcraft *>(object) || dynamic_cast<OBJturret *>(object) || dynamic_cast<OBJwalker *>(object))
                by_vehicle = 1;
            if (dynamic_cast<OBJcharacter *>(object))
                by_character = 1;
            if (dynamic_cast<OBJgamorreanGuardCharacter *>(object) || dynamic_cast<OBJdagobahSpiderCharacterAI *>(object))
                by_melee = 1;
            if (dynamic_cast<PLAYERcraftSpeederBike *>(object))
                by_speeder_bike = 1;
        }
    }

    if (message->hit) {
        RS_transformReset(&place);
        place.position = message->hit->position;
        switch (message->hit->kind) {
        case 0: { // an object
            R3Object *object = RS_handleToObject(message->hit->object_handle);

            if (object) {
                tycho = dynamic_cast<OBJtychoSpeederBike *>(object);
                if (tycho)
                    is_tycho = 1;

                GenericStaticAI *thing = dynamic_cast<GenericStaticAI *>(object);

                if (thing) {
                    int kind = ((L3DgenericStatic *)thing->RS_getAi()->l3d_obj)->kind;

                    if (kind == GENERIC_STATIC_METAL)
                        material = SOUND_MATERIAL_METAL;
                    else if (kind == GENERIC_STATIC_EARTH)
                        material = SOUND_MATERIAL_EARTH;
                    else if (kind == GENERIC_STATIC_WOOD)
                        material = SOUND_MATERIAL_WOOD;
                    else
                        material = SOUND_MATERIAL_EARTH;
                } else {
                    GenericMovingAI *moving = dynamic_cast<GenericMovingAI *>(object);

                    if (moving) {
                        material = SOUND_MATERIAL_EARTH;
                    } else {
                        AUD::ServiceAnswer answer;

                        material = object->RS_answerSoundQuestion(AUD::SOUND_QUESTION_MATERIAL, &answer) ? answer.material : SOUND_MATERIAL_METAL;
                    }
                }

                const Transform &transform = object->RS_seeTransform();

                place.rotation[0] = transform.rotation[0];
                place.rotation[1] = transform.rotation[1];
                place.rotation[2] = transform.rotation[2];
                place.speed = transform.speed;
                place.velocity = transform.velocity;
                for (u32 i = 0; i < players->count; i++) {
                    if (players->RS_getObject(i)->handle != -1 && object->handle == players->RS_getObject(i)->handle) {
                        player = players->RS_getPlayer(i);
                        is_player = 1;
                        goto material_known;
                    }
                }
            } else {
                material = SOUND_MATERIAL_METAL;
            }
            break;
        }
        case HIT_KIND_TILE:
            material = SOUND_MATERIAL_METAL;
            break;
        case HIT_KIND_BUILDING:
            material = SOUND_MATERIAL_METAL;
            break;
        case HIT_KIND_LANDSCAPE:
            material = SOUND_MATERIAL_EARTH;
            break;
        case HIT_KIND_WATER:
            material = SOUND_MATERIAL_WATER;
            break;
        case HIT_KIND_ROOM:
            switch (current_game->ground_kind) {
            case 1:
                material = SOUND_MATERIAL_METAL;
                break;
            case 2:
            case 3:
            case 5:
            case 6:
            case 8:
                material = SOUND_MATERIAL_EARTH;
                break;
            case 4:
                material = SOUND_MATERIAL_WOOD;
                break;
            case 7:
                material = SOUND_MATERIAL_WATER;
                break;
            default:
                material = SOUND_MATERIAL_METAL;
                break;
            }
            break;
        default:
            material = SOUND_MATERIAL_METAL;
            break;
        }
    } else {
        if (message->shot_handle == -1)
            return 0;

        R3Object *object = RS_handleToObject(message->shot_handle);

        if (!object)
            return 0;
        place = object->RS_seeTransform();
        material = SOUND_MATERIAL_METAL;
    }

material_known:
    switch (message->type) {
    case 0:
        break;
    case MESSAGE_LASER_HIT:
    case MESSAGE_ION_HIT:
    case MESSAGE_ROCKET_HIT:
    case MESSAGE_EXPLOSION:
        switch (material) {
        case SOUND_MATERIAL_METAL:
            if (is_player) {
                if (player->is_on_foot == 0) {
                    if (player->RS_isInCockpitView())
                        RS_eventPlayAtPlace(&place, "player_craft_hitby_weapon_int");
                    else
                        RS_eventPlayAtPlace(&place, "player_craft_hitby_weapon_ext");
                } else {
                    RS_eventPlayAtPlace(&place, "player_character_hitby_weapon");
                }
            } else {
                if (by_vehicle) {
                    // Tycho says something if a player on a speeder bike shoots at him.
                    if (is_tycho && by_speeder_bike) {
                        CharacterSpeech speech;

                        speech.kind = SPEECH_KIND_TYCHO;
                        speech.place = tycho->RS_seeTransform().position;
                        speech.chance = 100;
                        speech.curve = 1.0f;
                        speech.max_distance = 2000.0f;
                        speech.min_volume = 80;
                        speech.max_volume = SND_VOLUME_MAX;
                        speech.unk_20 = 0;
                        speech.unk_24 = 255;
                        RS_speechPlayForCharacter(&speech, 0);
                    }
                    RS_eventPlayAtPlace(&place, "object_metal_hitby_craft_weapon");
                }
                if (by_character)
                    RS_eventPlayAtPlace(&place, "object_metal_hitby_character_weapon");
            }
            break;
        case SOUND_MATERIAL_WOOD:
            if (is_player) {
                if (player->is_on_foot == 0) {
                    if (player->RS_isInCockpitView())
                        RS_eventPlayAtPlace(&place, "player_craft_hitby_weapon_int");
                    else
                        RS_eventPlayAtPlace(&place, "player_craft_hitby_weapon_ext");
                } else {
                    RS_eventPlayAtPlace(&place, "player_character_hitby_weapon");
                }
            } else {
                if (by_vehicle) {
                    RS_eventPlayAtPlace(&place, "object_wood_hitby_craft_weapon");
                }
                if (by_character)
                    RS_eventPlayAtPlace(&place, "object_wood_hitby_character_weapon");
            }
            break;
        case SOUND_MATERIAL_EARTH:
            if (is_player) {
                if (player->is_on_foot == 0) {
                    if (player->RS_isInCockpitView())
                        RS_eventPlayAtPlace(&place, "player_craft_hitby_weapon_int");
                    else
                        RS_eventPlayAtPlace(&place, "player_craft_hitby_weapon_ext");
                } else {
                    RS_eventPlayAtPlace(&place, "player_character_hitby_weapon");
                }
            } else {
                if (by_vehicle) {
                    RS_eventPlayAtPlace(&place, "object_earth_hitby_craft_weapon");
                }
                if (by_character)
                    RS_eventPlayAtPlace(&place, "object_earth_hitby_character_weapon");
            }
            break;
        case SOUND_MATERIAL_WATER:
            if (is_player) {
                if (player->is_on_foot == 0) {
                    if (player->RS_isInCockpitView())
                        RS_eventPlayAtPlace(&place, "player_craft_hitby_weapon_int");
                    else
                        RS_eventPlayAtPlace(&place, "player_craft_hitby_weapon_ext");
                } else {
                    RS_eventPlayAtPlace(&place, "player_character_hity_weapon"); // spelled like this, other than for the other materials
                }
            } else {
                if (by_vehicle) {
                    RS_eventPlayAtPlace(&place, "object_water_hitby_craft_weapon");
                }
                if (by_character)
                    RS_eventPlayAtPlace(&place, "object_water_hitby_character_weapon");
            }
            break;
        case SOUND_MATERIAL_GLASS:
            if (is_player) {
                if (player->is_on_foot == 0) {
                    if (player->RS_isInCockpitView())
                        RS_eventPlayAtPlace(&place, "player_craft_hitby_weapon_int");
                    else
                        RS_eventPlayAtPlace(&place, "player_craft_hitby_weapon_ext");
                } else {
                    RS_eventPlayAtPlace(&place, "player_character_hitby_weapon");
                }
            } else {
                if (by_vehicle) {
                    RS_eventPlayAtPlace(&place, "object_glass_hitby_craft_weapon");
                }
                if (by_character)
                    RS_eventPlayAtPlace(&place, "object_glass_hitby_character_weapon");
            }
            break;
        case SOUND_MATERIAL_FLESH:
            if (is_player) {
                if (player->is_on_foot == 1) {
                    if (player->type == PLAYER::PLAYER_TYPE_TAUNTAUN) {
                        if (player->RS_isInCockpitView())
                            RS_eventPlayAtPlace(&place, "player_tauntaun_hitby_weapon_int");
                        else
                            RS_eventPlayAtPlace(&place, "player_tauntaun_hitby_weapon_ext");
                    } else {
                        RS_eventPlayAtPlace(&place, "player_character_hitby_weapon");
                    }
                } else {
                    if (player->RS_isInCockpitView())
                        RS_eventPlayAtPlace(&place, "player_craft_hitby_weapon_int");
                    else
                        RS_eventPlayAtPlace(&place, "player_craft_hitby_weapon_ext");
                }
            } else {
                if (by_vehicle) {
                    RS_eventPlayAtPlace(&place, "object_flesh_hitby_craft_weapon");
                }
                if (by_character)
                    RS_eventPlayAtPlace(&place, "object_flesh_hitby_character_weapon");
            }
            break;
        }
        break;
    case MESSAGE_FLAK:
        switch (material) {
        case SOUND_MATERIAL_METAL:
            if (is_player)
                RS_eventPlayAtPlace(&place, "playermetal_hit_by_world");
            else
                RS_eventPlayAtPlace(&place, "player_craft_hitby_metal_ext");
            break;
        case SOUND_MATERIAL_WOOD:
            if (is_player)
                RS_eventPlayAtPlace(&place, "playerwood_hit_by_world");
            else
                RS_eventPlayAtPlace(&place, "player_craft_hitby_ground_ext");
            break;
        case SOUND_MATERIAL_EARTH:
            if (is_player)
                RS_eventPlayAtPlace(&place, "playerearth_hit_by_world");
            else
                RS_eventPlayAtPlace(&place, "player_craft_hitby_ground_ext");
            break;
        case SOUND_MATERIAL_WATER:
            if (is_player)
                RS_eventPlayAtPlace(&place, "playerwater_hit_by_world");
            else
                RS_eventPlayAtPlace(&place, "player_craft_hitby_water_ext");
            break;
        case SOUND_MATERIAL_GLASS:
            if (is_player)
                RS_eventPlayAtPlace(&place, "playerglass_hit_by_world");
            else
                RS_eventPlayAtPlace(&place, "player_craft_hitby_ground_ext");
            break;
        case SOUND_MATERIAL_FLESH:
            if (is_player)
                RS_eventPlayAtPlace(&place, "playerflesh_hit_by_world");
            else
                RS_eventPlayAtPlace(&place, "player_craft_hitby_ground_ext");
            break;
        }
        break;
    case MESSAGE_CLOSE_HIT:
        if (by_melee) {
            RS_eventPlayAtPlace(&place, "player_character_hitby_nonlaser_weapon");
        } else {
            switch (material) {
            case SOUND_MATERIAL_METAL:
                RS_eventPlayAtPlace(&place, "player_craft_hitby_metal_ext");
                break;
            case SOUND_MATERIAL_WOOD:
                RS_eventPlayAtPlace(&place, "player_craft_hitby_ground_ext");
                break;
            case SOUND_MATERIAL_EARTH:
                RS_eventPlayAtPlace(&place, "player_craft_hitby_ground_ext");
                break;
            case SOUND_MATERIAL_WATER:
                RS_eventPlayAtPlace(&place, "player_craft_hitby_water_ext");
                break;
            case SOUND_MATERIAL_GLASS:
                RS_eventPlayAtPlace(&place, "player_craft_hitby_ground_ext");
                break;
            case SOUND_MATERIAL_FLESH:
                RS_eventPlayAtPlace(&place, "player_craft_hitby_ground_ext");
                break;
            default:
                RS_eventPlayAtPlace(&place, "player_craft_hitby_ground_ext");
                break;
            }
        }
        break;
    }
    return 1;
}

// Finds the entry of a sound with an emitter in the list of those that stop while the game is paused.
PausedSound RS_pausableSoundsFindEmitter(SoundEmitter *sound)
{
    mmlListItr<PausedSound> node;

    for (node = pausable_sounds.RS_begin(); node != pausable_sounds.RS_end(); node++) {
        if (!(*node)->is_voice && (*node)->emitter == sound)
            return *node;
    }
    return 0;
}

// Finds the entry of a sound without an emitter in the list of those that stop while the game is paused.
PausedSound RS_pausableSoundsFindVoice(SND_VOICEID voice)
{
    mmlListItr<PausedSound> node;

    for (node = pausable_sounds.RS_begin(); node != pausable_sounds.RS_end(); node++) {
        if ((*node)->is_voice && (*node)->voice == voice)
            return *node;
    }
    return 0;
}

// Takes a sound with an emitter out of the list of those that stop while the game is paused, and frees its entry. Returns whether it was there.
int RS_pausableSoundsRemoveEmitter(SoundEmitter *sound)
{
    mmlListItr<PausedSound> node;

    for (node = pausable_sounds.RS_begin(); node != pausable_sounds.RS_end(); node++) {
        if (!(*node)->is_voice && (*node)->emitter == sound) {
            delete *node;
            pausable_sounds.RS_removeAt(node);
            return 1;
        }
    }
    return 0;
}

// Takes the sound of an event out of the list of those that stop while the game is paused, if it has no emitter, and frees its entry.
// Returns whether it was there.
int RS_pausableSoundsRemoveHandle(AUD::EVENTmanager::HANDLE_BASE *handle)
{
    mmlListItr<PausedSound> node;

    for (node = pausable_sounds.RS_begin(); node != pausable_sounds.RS_end(); node++) {
        if ((*node)->is_voice && (*node)->handle && (*node)->handle == handle) {
            delete *node;
            pausable_sounds.RS_removeAt(node);
            return 1;
        }
    }
    return 0;
}

// The game is paused, or goes on: turns all sounds that belong to it off or on. Their events are told, so that they leave the volume alone meanwhile.
void RS_pausableSoundsSetPaused(int is_paused)
{
    mmlListItr<PausedSound> node;

    for (node = pausable_sounds.RS_begin(); node != pausable_sounds.RS_end(); node++) {
        if (!(*node)->is_voice) {
            if ((*node)->emitter) {
                if (is_paused) {
                    RS_soundEmitterTurnOff((*node)->emitter);
                    if ((*node)->handle)
                        (*node)->handle->is_quiet = 1;
                } else {
                    RS_soundEmitterTurnOn((*node)->emitter);
                    if ((*node)->handle)
                        (*node)->handle->is_quiet = 0;
                }
            }
        } else if ((*node)->voice != SND_ID_ERROR) {
            if (is_paused) {
                sndFXCtrl((*node)->voice, SND_MIDICTRL_VOLUME, 0);
                if ((*node)->handle)
                    (*node)->handle->is_quiet = 1;
            } else {
                sndFXCtrl((*node)->voice, SND_MIDICTRL_VOLUME, SND_VOLUME_MAX);
                if ((*node)->handle)
                    (*node)->handle->is_quiet = 0;
            }
        }
    }
}

// Turns all sounds without an emitter off or on, as RS_pausableSoundsSetPaused does it for all sounds.
void RS_pausableSoundsSetVoicesQuiet(int is_quiet)
{
    mmlListItr<PausedSound> node;

    for (node = pausable_sounds.RS_begin(); node != pausable_sounds.RS_end(); node++) {
        if ((*node)->is_voice && (*node)->voice != SND_ID_ERROR) {
            if (is_quiet) {
                sndFXCtrl((*node)->voice, SND_MIDICTRL_VOLUME, 0);
                if ((*node)->handle)
                    (*node)->handle->is_quiet = 1;
            } else {
                sndFXCtrl((*node)->voice, SND_MIDICTRL_VOLUME, SND_VOLUME_MAX);
                if ((*node)->handle)
                    (*node)->handle->is_quiet = 0;
            }
        }
    }
}

// Turns the sounds with an emitter that belong to an object off or on. Returns whether it has any.
int RS_pausableSoundsSetObjectQuiet(R3Object *object, int is_quiet)
{
    int found = 0;
    mmlListItr<PausedSound> node;

    for (node = pausable_sounds.RS_begin(); node != pausable_sounds.RS_end(); node++) {
        if (!(*node)->is_voice && (*node)->object != -1 && RS_handleToObject((*node)->object) == object && (*node)->emitter) {
            found = 1;
            if (is_quiet) {
                RS_soundEmitterTurnOff((*node)->emitter);
                if ((*node)->handle)
                    (*node)->handle->is_quiet = 1;
            } else {
                RS_soundEmitterTurnOn((*node)->emitter);
                if ((*node)->handle)
                    (*node)->handle->is_quiet = 0;
            }
        }
    }
    return found;
}

// Updates all sounds, once in a frame. When the sounds of the level don't have to wait any more, those of "sublevelaudio" start, once.
void RS_audioUpdate(float seconds)
{
    if (!level_sounds_started && !RS_pauseIsOpenOrOpening() && !RS_audioIsStartDelayed()) {
        RS_getLevelAudio()->RS_startSublevelAudio();
        RS_getLevelAudio()->game_unk_30();
        level_sounds_started = 1;
    }
    RS_listenersUpdate();
    RS_soundEventTableUpdate(sound_event_table, seconds);
    RS_soundEmitterPoolUpdate();
    RS_soundVolumesUpdate(&sound_volumes, seconds);
    RS_musicUpdate(seconds);
    RS_speechUpdate(seconds);
    if (audio_start_delay)
        audio_start_delay--;
}

// Lets the sounds of the level wait for so many updates before they start.
void RS_audioSetStartDelay(int updates)
{
    audio_start_delay = updates;
}

// Whether the sounds of the level still have to wait.
int RS_audioIsStartDelayed()
{
    return audio_start_delay ? 1 : 0;
}

// Gets the developers' commentary ready if it is turned on and this level has one: it is speech in a language of its own.
void RS_commentaryPrepare()
{
    if (RS_saveIsFlagOn(&current_saved_game, PROFILE_COMMENTARY_ON)) {
        int level = RS_levelHistoryGet(0, 0);

        if ((level >= LEVEL_NUMBER_TRAINING && level <= LEVEL_NUMBER_E_02_HAN) || (level >= LEVEL_NUMBER_L_01_YAVIN && level <= LEVEL_NUMBER_W_05_FONDOR_SHIPYARDS) || level == LEVEL_NUMBER_B_01_DEATH_STAR_ESCAPE) {
            speech_language_before_commentary = RS_gamehubGetLanguage(SETTING_SPEECH);
            RS_gamehubSetLanguage(LANGUAGE_COMMENTARY, SETTING_SPEECH);
            is_commentary_on = 1;
        }
    }
}

// Stops the developers' commentary. The music and the effects get as loud as they were.
void RS_commentaryStop()
{
    if (is_commentary_on) {
        RS_speechQueueClear();
        RS_speechStop();
        is_commentary_on = 0;
        RS_soundVolumesSetDuringSpeech(&sound_volumes, 1.0f, 1.0f, 0.3f);
    }
}

// Starts the developers' commentary: a piece of speech with the name of the level. The training level has a second one.
void RS_commentaryStart()
{
    if (!is_commentary_on)
        return;

    if (RS_saveIsFlagOn(&current_saved_game, PROFILE_COMMENTARY_TRAINING_2) && !RS_stringCompareNoCase(current_level->folder, "Training"))
        RS_speechQueueAdd("Training2", SND_PAN_CENTER, SPEECH_COMMENTARY, 255, 0.0f);
    else
        RS_speechQueueAdd(current_level->folder, SND_PAN_CENTER, SPEECH_COMMENTARY, 255, 0.0f);
    RS_soundVolumesSetDuringSpeech(&sound_volumes, 0.4f, 0.4f, 0.3f);
}

// The language of the speech that was set before the developers' commentary.
int RS_commentaryGetOldLanguage()
{
    return speech_language_before_commentary;
}

// Whether the developers' commentary plays in this level.
int RS_commentaryIsOn()
{
    return is_commentary_on ? 1 : 0;
}

// Adds an entry to the list of the sounds that stop while the game is paused, unless its sound has one already. Returns whether it did. The entry is
// not freed if it isn't added.
int RS_pausableSoundsAdd(AUD::PauseNode *node)
{
    PausedSound old = node->is_voice ? RS_pausableSoundsFindVoice(node->voice) : RS_pausableSoundsFindEmitter(node->emitter);
    int is_new = 0;

    if (!old) {
        pausable_sounds.RS_addLast(node);
        is_new = 1;
    }
    return is_new;
}
