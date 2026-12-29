#include "graphics_library.h"
#include "shading/tev.h"

// Tells the graphics chip how many stages, texture coordinates and indirect stages are used, after it has set up the reserved texture coordinates. Those of a
// bump map have to come before those that are made from a color, so the two are exchanged if they are not in that order.
//
// Only sums[0] is set up here.
void RS_stageCountersApply(StageCounters *counters)
{
    TexCoordSettings *bump = &counters->bump;
    TexCoordSum *sum = &counters->sums[0];

    if (bump->coord != -1 && sum->coord != -1 && bump->coord > sum->coord) {
        int coord = bump->coord;
        bump->coord = sum->coord;
        sum->coord = coord;
    }
    if (bump->coord != -1) {
        GXSetTexCoordGen2(bump->coord, bump->function, bump->source, TEXTURE_MATRIX_NONE, 0, SECOND_MATRIX_NONE);
        fn_7F63B978(bump->stage, bump->coord, bump->texture_map, bump->color_channel);
    }
    if (sum->coord != -1) {
        for (unsigned int i = 0; i < sum->count; i++)
            fn_7F63B978(sum->stages[i], sum->coord, sum->texture_maps[i], sum->color_channels[i]);
        GXSetTexCoordGen2(sum->coord, COORDS_FROM_RED_GREEN, sum->function, TEXTURE_MATRIX_NONE, 0, SECOND_MATRIX_NONE);
    }
    GXSetNumTevStages((u8)counters->tev_stage);
    GXSetNumTexGens((u8)counters->tex_coord);
    fn_7F63B268((u8)counters->indirect_stage);
    if (counters->indirect_stage)
        has_indirect_stages = 1;
    render_state->stage_count = counters->tev_stage;
}

// Starts to count the stages, texture coordinates and textures for a material: nothing is used yet.
void RS_stageCountersClear(StageCounters *counters)
{
    counters->tev_stage = 0;
    counters->tex_coord = 0;
    counters->texture_map = 0;
    counters->indirect_stage = 0;
    counters->sums[1].coord = -1;
    counters->sums[0].coord = -1;
    counters->sums[1].count = 0;
    counters->sums[0].count = 0;
    counters->sum_count = 0;
    counters->bump.coord = -1;
    counters->light_kinds = 0;
    counters->scattering_map = 255;
}

// Counts what a material uses.
void RS_stageCountersAdd(StageCounters *counters, int tev_stages, int tex_coords, int texture_maps, int indirect_stages)
{
    counters->tev_stage += tev_stages;
    counters->tex_coord += tex_coords;
    counters->texture_map += texture_maps;
    counters->indirect_stage += indirect_stages;
}

// Reserves the texture coordinates of a bump map, for one stage. They are set up later: until then RS_stageCountersAddTexCoord moves them behind the others.
// Returns their number.
int RS_stageCountersReserveBumpCoord(StageCounters *counters, int function, int source, int stage, int texture_map, int color_channel)
{
    int coord = counters->tex_coord;
    counters->bump.coord = coord;
    TexCoordSettings *settings = &counters->bump;
    settings->function = function;
    settings->source = source;
    settings->stage = stage;
    settings->texture_map = texture_map;
    settings->color_channel = color_channel;
    counters->tex_coord++;
    return coord;
}

// Reserves texture coordinates that are made from a color, for up to four stages. source: the color, COORDS_OF_COLOR_0. Returns their number.
int RS_stageCountersReserveColorCoord(StageCounters *counters, int source, int stage, int texture_map, int color_channel)
{
    int coord = counters->tex_coord;
    TexCoordSum *sum = &counters->sums[counters->sum_count++];
    sum->coord = coord;
    sum->function = source;
    sum->stages[0] = stage;
    sum->texture_maps[0] = texture_map;
    sum->color_channels[0] = color_channel;
    sum->count = 1;
    counters->tex_coord++;
    return coord;
}

// Adds a stage to the texture coordinates that RS_stageCountersReserveColorCoord has reserved. number: the color that they are made from,
// COORDS_OF_COLOR_0 for the first one.
void RS_stageCountersAddColorCoordStage(StageCounters *counters, int number, int stage, int texture_map, int color_channel)
{
    TexCoordSum *sum = &counters->sums[number - COORDS_OF_COLOR_0];
    sum->stages[sum->count] = stage;
    sum->texture_maps[sum->count] = texture_map;
    sum->color_channels[sum->count] = color_channel;
    sum->count++;
}

// Sets up texture coordinates and returns their number. Those that were reserved before are moved behind them.
int RS_stageCountersAddTexCoord(StageCounters *counters, int function, int source, int matrix, int normalize, int post_matrix)
{
    int coord = counters->tex_coord;

    if (counters->sums[0].coord != -1) {
        coord = counters->sums[0].coord;
        counters->sums[0].coord = counters->tex_coord;
    }
    if (counters->bump.coord != -1 && coord > counters->bump.coord) {
        int reserved = counters->bump.coord;

        counters->bump.coord = coord;
        coord = reserved;
    }
    GXSetTexCoordGen2(coord, function, source, matrix, normalize, post_matrix);
    counters->tex_coord++;
    return coord;
}
