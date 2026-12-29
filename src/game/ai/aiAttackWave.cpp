#include "characters/character.h"
#include "level_data/level_data.h"

// The attack wave with a number of the level data. Makes it if there is none yet.
AttackWave *RS_attackWaveFromNumber(int id)
{
    for (AttackWave *wave = first_attack_wave; wave; wave = wave->next) {
        if (wave->id == id)
            return wave;
    }
    return new AttackWave(id, 0);
}

// The attack wave that belongs to a spawner, or 0.
AttackWave *RS_attackWaveFind(const L3Dspawner *spawner)
{
    AttackWave *wave;
    for (wave = first_attack_wave; wave; wave = wave->next) {
        if (wave->spawner == spawner)
            return wave;
    }
    return wave;
}

// Makes the attack wave of a spawner.
AttackWave *RS_attackWaveCreate(L3Dspawner *spawner)
{
    return new AttackWave(0, spawner);
}

// Updates all attack waves of the level.
void RS_attackWaveUpdateAll(float seconds)
{
    for (AttackWave *wave = first_attack_wave; wave; wave = wave->next)
        RS_attackWaveUpdate(wave, seconds);
}

// Removes all attack waves, at the end of a level.
void RS_attackWaveRemoveAll()
{
    AttackWave *wave = first_attack_wave;
    while (wave) {
        AttackWave *next = wave->next;
        delete wave;
        wave = next;
    }
    first_attack_wave = 0;
}

// Changes how an attack wave works; -1 leaves a value as it is. A script of the level does it (RS_scriptChangeAttackWave).
void RS_attackWaveChange(AttackWave *wave, int size, int max_losses, int max_time)
{
    if (size != -1)
        wave->size = size;
    if (max_losses != -1)
        wave->max_losses = max_losses;
    if (max_time != -1)
        wave->max_time = max_time;
}

// A member of an attack wave is gone. If that makes enough losses, the next wave starts.
void RS_attackWaveMemberGone(AttackWave *wave)
{
    wave->losses++;
    if (wave->losses >= wave->max_losses)
        RS_attackWaveStartNext(wave);
}

// Whether one more object may attack now. If so it belongs to this wave; if the wave is full it has to wait for the next one. The waves only go on once
// somebody has asked for this.
int RS_attackWaveTryJoin(AttackWave *wave)
{
    wave->is_off = 0;
    if (wave->member_count < wave->size) {
        wave->member_count++;
        return 1;
    }
    return 0;
}

// Updates an attack wave: starts the next one if this one has lasted long enough.
void RS_attackWaveUpdate(AttackWave *wave, float seconds)
{
    if (!wave->is_off && wave->max_time != 0.0f) {
        wave->time += seconds;
        if (wave->time >= wave->max_time)
            RS_attackWaveStartNext(wave);
    }
}

// Starts the next attack wave: its members are counted from 0 again, so others may attack. If the wave has a spawner, that makes new ones.
void RS_attackWaveStartNext(AttackWave *wave)
{
    if (!wave->is_off) {
        wave->time = 0.0f;
        wave->losses = 0;
        wave->member_count = 0;
        if (wave->spawner)
            RS_spawnerSpawn(wave->spawner, wave->spawner_entry);
    }
}
