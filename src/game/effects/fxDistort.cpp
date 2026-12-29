#include "effects/blast_waves.h"
#include "math_asm.h"
#include "models/model.h"
#include "objects/object_table.h"
#include "objects/scroller.h"

// Removes all blast waves and puts them in the list of the free ones.
void RS_blastWavesClear()
{
    BlastWaves *waves = blast_waves;
    unsigned int i;

    for (i = 0; i < BLAST_WAVE_KINDS; i++) {
        while (waves->first[i]) {
            BlastWave *wave = waves->first[i];

            waves->first[i] = wave->next;
            RS_blastWaveFreeShape(wave);
        }
    }

    for (i = 0; i < waves->count; i++)
        waves->waves[i].next = i == waves->count - 1 ? 0 : &waves->waves[i + 1];
    waves->first_free = waves->waves;
    for (i = 0; i < BLAST_WAVE_KINDS; i++)
        waves->first[i] = waves->last[i] = 0;
}

// Adds a blast wave.
void RS_blastWaveAdd(int kind, const Transform *place)
{
    BlastWaves *waves = blast_waves;
    BlastWave *wave = RS_blastWaveTake(waves);

    if (waves->last[kind])
        waves->last[kind]->next = wave;
    waves->last[kind] = wave;
    if (!waves->first[kind])
        waves->first[kind] = wave;

    wave->age = 0.0f;
    wave->transform = *place;
    switch (kind) {
    case BLAST_WAVE_RISING:
        wave->shape = RS_postInstanceCreate(1, SIMPLE_SHAPE_POINTS, 4, flat_blast_wave_corners, 4, 0, 0);
        wave->time_left = 0.8f;
        break;
    case BLAST_WAVE_FLAT:
        wave->shape = RS_postInstanceCreate(1, SIMPLE_SHAPE_POINTS, 4, flat_blast_wave_corners, 4, 0, 0);
        wave->time_left = 0.7f;
        break;
    case BLAST_WAVE_FLASH:
        wave->shape = RS_postInstanceCreate(1, SIMPLE_SHAPE_POINTS, 4, upright_blast_wave_corners, 4, 0, 0);
        wave->time_left = 0.5f;
        break;
    }
}

// Lets the blast waves age. In each list the oldest is the first, so only that one has to be looked at to find those that are over.
void RS_blastWavesUpdate(float seconds)
{
    BlastWaves *waves = blast_waves;
    int i;

    for (i = 0; i < BLAST_WAVE_KINDS; i++) {
        for (BlastWave *wave = waves->first[i]; wave; wave = wave->next) {
            wave->time_left -= seconds;
            wave->age += seconds;
        }
    }

    for (i = 0; i < BLAST_WAVE_KINDS; i++) {
        while (waves->first[i] && waves->first[i]->time_left <= 0.0f) {
            BlastWave *wave = waves->first[i];

            waves->first[i] = wave->next;
            wave->next = waves->first_free;
            waves->first_free = wave;
            if (!waves->first[i])
                waves->last[i] = 0;
            RS_blastWaveFreeShape(wave);
        }
    }
}

// Draws the blast waves: the older, the larger and the darker, and in the end they fade.
void RS_blastWavesDraw()
{
    BlastWaves *waves = blast_waves;

    for (int kind = 0; kind < BLAST_WAVE_KINDS; kind++) {
        for (BlastWave *wave = waves->first[kind]; wave; wave = wave->next) {
            Matrix34 matrix;
            Matrix34 rotation;
            Color color;
            float opacity;
            float growth;

            switch (kind) {
            case BLAST_WAVE_RISING:
                growth = wave->age + 1.0f;
                RS_mtxFromScale(matrix, growth * 17.5f * growth * growth);
                fn_8003ED90(matrix, 0.0f, wave->age * 40.0f, 0.0f);
                fn_8003ED90(matrix, wave->transform.position.u.values[0], wave->transform.position.u.values[1], wave->transform.position.u.values[2]);
                opacity = RS_clamp(wave->time_left * 1500.0f, 0.0f, 255.0f);
                color.r = color.g = color.b = (u8)RS_clamp((0.5f - wave->age) * 75.0f, 0.0f, 255.0f);
                RS_postInstanceAdd(wave->shape, (u8)opacity, &color, matrix, 0);
                break;
            case BLAST_WAVE_FLAT:
                growth = wave->age + 1.0f;
                RS_mtxFromScale(matrix, growth * 5.5f);
                fn_8003ED90(matrix, wave->transform.position.u.values[0], wave->transform.position.u.values[1], wave->transform.position.u.values[2]);
                opacity = RS_clamp(wave->time_left * 1500.0f, 0.0f, 255.0f);
                color.r = color.g = color.b = (u8)RS_clamp((0.5f - wave->age) * 75.0f, 0.0f, 255.0f);
                RS_postInstanceAdd(wave->shape, (u8)opacity, &color, matrix, 0);
                break;
            case BLAST_WAVE_FLASH:
                RS_mtxFromRotZ(rotation, wave->age * 1000.0f);
                Mtx43ToMtxScaled(&wave->transform, matrix);
                PSMTXConcat(matrix, matrix, rotation);
                fn_8003ED14(matrix, wave->age * 0.8f + 1.0f);
                RS_setPositionByRows(matrix, wave->transform.position);
                if (wave->time_left < 0.25f)
                    opacity = RS_smoothStep(wave->time_left * 4.0f) * 255.0f;
                else
                    opacity = 255.0f;
                color.r = color.g = color.b = (u8)RS_clamp((0.5f - wave->age) * 45.0f, 0.0f, 255.0f);
                RS_postInstanceAdd(wave->shape, (u8)opacity, &color, matrix, 0);
                break;
            }
        }
    }
}

// Makes room for so many blast waves.
void RS_fxBlastWavesInit(int count)
{
    BlastWaves *waves = (BlastWaves *)RS_memAlloc(sizeof(BlastWaves), 0x100);

    waves->count = count;
    blast_waves = waves;
    waves->waves = (BlastWave *)RS_memAlloc(count * sizeof(BlastWave), 0x100);
    RS_blastWavesClear();
}

// Frees the blast waves.
void RS_fxBlastWavesFree()
{
    BlastWaves *waves = blast_waves;

    RS_blastWavesClear();
    RS_memFree(waves->waves);
    RS_memFree(waves);
    blast_waves = 0;
}

// Takes a blast wave that is free. If there is none, the oldest one of the first kind that has any is used again.
BlastWave *RS_blastWaveTake(BlastWaves *waves)
{
    BlastWave *wave = 0;

    if (waves->first_free) {
        wave = waves->first_free;
        waves->first_free = wave->next;
    } else {
        for (int i = 0; i < BLAST_WAVE_KINDS; i++) {
            wave = waves->first[i];
            if (wave) {
                waves->first[i] = wave->next;
                if (!waves->first[i])
                    waves->last[i] = 0;
                RS_blastWaveFreeShape(wave);
                break;
            }
        }
    }

    wave->next = 0;
    wave->shape = 0;
    return wave;
}

// Frees what a blast wave draws.
void RS_blastWaveFreeShape(BlastWave *wave)
{
    RS_postInstanceFree(wave->shape);
    wave->shape = 0;
}
