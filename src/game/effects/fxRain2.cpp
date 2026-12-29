#include "console.h"
#include "effects/rain.h"
#include "graphics/display_list.h"
#include "graphics/view.h"
#include "graphics_library.h"
#include "landscape/water_shader.h"
#include "math_asm.h"
#include "objects/object_table.h"
#include "objects/scroller.h"
#include "player/player.h"
#include "shading/tev.h"
#include "vegetation/vegetation.h"
#include "weapons/laser.h"

// From -0.5 to 0.5 with 15 bits behind the point.
inline short RS_getHalf(short number)
{
    return (number & ~0x4000) | ((number >> 1) & 0x4000);
}

// Makes everything that the graphics chip needs for the rain: a display list with the drops of one cube, more random drops than that, so that each cube
// can begin at another one, and the colors for each step of the strength: the stronger the rain, the more drops are visible.
void FXrain2::RS_setupDisplayData()
{
    unsigned int drop_count = settings->drops_per_box;
    unsigned int i = 0;
    unsigned int set;
    unsigned int list_size = (sizeof(RainDisplayList) + drop_count * sizeof(RainDrop) + 31) & ~31;
    unsigned int positions_size = drop_count * 6 * sizeof(short);
    unsigned int colors_size = drop_count * 2 * sizeof(u16);
    unsigned int size = list_size + positions_size * settings->rnd_factor + colors_size * settings->num_fade_frames;

    display_list = (u8 *)RS_memAlloc(size, 0x106);
    display_list_size = list_size;

    RainDisplayList *list = (RainDisplayList *)display_list;
    list->command = DISPLAY_LIST_LINES;
    list->vertex_count = drop_count * 2;
    RainDrop *drop = list->drops;
    for (; i < drop_count; i++) {
        drop->front.matrix = 0;
        drop->front.position = i * 2;
        drop->front.color = i * 2;
        drop->tail.matrix = 3;
        drop->tail.position = i * 2 + 1;
        drop->tail.color = i * 2 + 1;
        drop++;
    }

    short length = (short)(settings->drop_length * 32768.0f / box_size);
    short *position = (short *)&display_list[list_size];
    unsigned int seed = 0x1234;
    unsigned int second_seed = 0xaaaa;

    positions = position;
    for (set = 0; set < settings->rnd_factor; set++) {
        for (i = 0; i < drop_count; i++) {
            RS_randMixSeeds(&seed, &second_seed);
            short x = RS_getHalf(seed);
            short y = RS_getHalf(((seed >> 8) & 0xff00) | ((second_seed >> 16) & 0xff));
            short z = RS_getHalf(second_seed);

            *position++ = x;
            *position++ = y;
            *position++ = z;
            *position++ = x;
            *position++ = y - length;
            *position++ = z;
        }
    }

    u16 *color = (u16 *)position;
    colors = color;
    for (set = 0; set < settings->num_fade_frames; set++) {
        unsigned int visible = drop_count * (set + 1) / settings->num_fade_frames;

        for (i = 0; i < drop_count; i++) {
            if (i > visible) {
                *color++ = 0;
                *color++ = 0;
            } else {
                *color++ = 0xfff2; // white and nearly invisible at the front, solid at the tail
                *color++ = 0xffff;
            }
        }
    }
    DCFlushRange(display_list, size);
}

// Sets the graphics chip up for the drops: lines that are lit by their own alpha, as wide as the settings say, with the colors for the strength that the rain
// has now.
void FXrain2::RS_setupDraw()
{
    RS_shadingResetMaterial(shading_state);
    GXSetTevColor(1, settings->tint_color);
    setTevColor(0, 15, 2, 10, 15, 0, 0, 1, 0, 0);
    setTevAlpha(0, 7, 1, 5, 7, 0, 0, 1, 0, 0);
    fn_7F63B978(0, 255, 255, 4);
    GXSetChanMatColor(4, rain_material_color);
    fn_7F63965C(4, 1, 1, 0, 0, 0, 2);
    GXSetAlphaCompare(7, 0, 0, 7, 0);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_ONE, 0);
    GXSetZMode(1, 3, 0);
    GXSetZCompLoc(1);
    GXSetNumChans(1);
    GXSetNumTevStages(1);
    GXSetNumTexGens(0);
    GXSetLineWidth((u8)settings->drop_width, 0);
    GXSetCullMode(0);

    GXClearVtxDesc();
    GXSetVtxDesc(0, 1);
    GXSetVtxDesc(9, 3);
    GXSetVtxDesc(11, 3);
    GXSetVtxAttrFmt(0, 9, 1, 3, 15);
    GXSetVtxAttrFmt(0, 11, 1, 3, 0);

    u16 step = (u16)(strength * settings->num_fade_frames);
    if (step >= settings->num_fade_frames)
        step = settings->num_fade_frames - 1;
    fn_7F637410(9, positions, 3 * sizeof(short));
    fn_7F637410(11, &colors[step * settings->drops_per_box * 2], sizeof(u16));
}

// Tells the graphics chip where the positions of the next vertices are.
inline void RS_setPositionArray(const short *positions)
{
    GXWGFifo[0].as_u16 = CP_POSITION_ARRAY;
    GXWGFifo[0].as_u32 = OSCachedToPhysical(positions);
}

// Whether the camera sees a sphere, whose place is given as the camera sees it.
inline int RS_seesSphere(const ViewCamera *camera, const Vec3 *center, float radius)
{
    return RS_viewContainsSphere(center, &camera->planes, radius);
}

// Draws the cubes with rain around the camera that it sees. The drops of a cube are chosen by its place, so they stay the same while the camera moves.
void FXrain2::RS_drawBoxes(ViewCamera *camera)
{
    Vec3 place; // of the camera, in cubes; later only how far it is into its cube
    Vec3 step_x; // from one cube to the next, as the camera sees it
    Vec3 step_y;
    Vec3 step_z;
    Vec3 corner; // the middle of the first cube
    Vec3 row;
    Vec3 box;
    Vec3 line;
    Vec3 end;
    MatrixValue front;
    MatrixValue tail;
    int first_x; // the numbers of the cube that the camera is in
    int first_y;
    int first_z;
    int last_start; // the last drop of the list that a cube can begin with
    int count = boxes_per_side;

    const Vec3 &position = camera->position;
    float range = settings->view_distance + box_radius;
    range *= range; // compared with squared distances
    last_start = settings->drops_per_box * (settings->rnd_factor - 1);
    place.RS_setScaledDifference(position, offset, 1.0f / box_size);
    first_x = fn_8003E69C(place.u.values[0]);
    first_y = fn_8003E69C(place.u.values[1]);
    first_z = fn_8003E69C(place.u.values[2]);

    place.u.values[0] -= first_x;
    place.u.values[1] -= first_y;
    place.u.values[2] -= first_z;
    corner.RS_setBehind(position, place, box_size);

    // From the cube of the camera back to the first one.
    float half = box_size * ((count >> 1) - 0.5f);

    corner.u.values[0] -= half;
    corner.u.values[1] -= half;
    corner.u.values[2] -= half;
    PSMTXMultVec(&corner, camera->view_matrix[1], &corner);

    front = *(MatrixValue *)camera->view_matrix[1];
    fn_8003ED14(front.matrix, box_size);
    tail = front;

    RS_mtxGetColumn(&step_x, 0, front.matrix);
    RS_mtxGetColumn(&step_y, 1, front.matrix);
    RS_mtxGetColumn(&step_z, 2, front.matrix);
    FXrain2::RS_getDropLine(&line, camera->view_matrix[1]);

    for (int x = 0; x < count; x++) {
        row = corner;
        for (int y = 0; y < count; y++) {
            box = row;
            for (int z = 0; z < count; z++) {
                if (box.u.values[2] <= box_radius && box.RS_lengthSquared() < range
                    && RS_seesSphere(camera, &box, box_radius)) {
                    unsigned int seed = ((y + first_y) << 16) ^ (x + first_x);
                    unsigned int second_seed = ((y + first_y) & 0xffff0000) ^ (z + first_z);

                    RS_randMixSeeds(&seed, &second_seed);
                    seed = seed % (last_start + 1) * 6;
                    RS_setPosition(front.matrix, box);
                    end.RS_setSum(box, line);
                    RS_setPosition(tail.matrix, end);
                    RS_setPositionArray(&positions[seed]);
                    GXLoadPosMtxImm(front.matrix, 0);
                    GXLoadPosMtxImm(tail.matrix, 3);
                    GXSetClipMode(0);
                    GXCallDisplayList(display_list, display_list_size);
                }
                box.RS_add(step_z);
            }
            row.RS_add(step_y);
        }
        corner.RS_add(step_x);
    }
}

// Constructor of the rain: works out how many cubes with drops there are around the camera and how large they are, from how many drops there have to
// be and how far one sees them.
FXrain2::FXrain2(const RainSettings *new_settings)
{
    RS_memClear(this, sizeof(*this));
    settings = new_settings;
    target_strength = strength = 1.0f;
    boxes_per_side = ((unsigned int)cbrtf(settings->min_drops / settings->drops_per_box) + 1) | 1;
    box_size = settings->view_distance / (boxes_per_side >> 1);

    float half_diagonal = RS_sqrt(3.0f) * 0.5f; // of a cube with a size of 1

    box_radius = box_size * half_diagonal;
    RS_setupDisplayData();
    level_rain = this;
}

FXrain2::~FXrain2()
{
    RS_memFree(display_list);
    level_rain = 0;
}

// Moves the rain on: its drops and how strong it is. The water has to know the strength, too.
void FXrain2::RS_update(float seconds)
{
    RS_moveDrops(seconds);
    RS_updateStrength(seconds);
    if (water_shader)
        water_shader->rain = strength;
}

// Draws the rain, if it is on and not too weak.
void FXrain2::RS_draw()
{
    if (!is_off && strength > 0.0f) {
        ViewCamera *camera = current_view->camera;

        RS_setupDraw();
        RS_drawBoxes(camera);
    }
}

// Lets the rain get this strong within so many seconds, or at once.
void FXrain2::RS_setStrength(float strength, float seconds)
{
    if (seconds <= 0.0f) {
        this->strength = strength;
        target_strength = strength;
        strength_speed = 0.0f;
    } else {
        target_strength = strength;
        strength_speed = (strength - this->strength) / seconds;
    }
}

// Moves the cubes with the drops on.
void FXrain2::RS_moveDrops(float seconds)
{
    Vec3 way;

    FXrain2::RS_getDirection(&way);
    way.RS_scale(settings->falling_speed * seconds);
    offset.RS_add(way);
}

// Changes the strength of the rain until it is as strong as it should be.
void FXrain2::RS_updateStrength(float seconds)
{
    if (strength != target_strength) {
        strength += strength_speed * seconds;
        if (strength_speed < 0.0f ? strength < target_strength : strength > target_strength) {
            strength = target_strength;
            strength_speed = 0.0f;
        }
    }
}

// Works out which way the drops fall, from the angles in the settings.
void FXrain2::RS_getDirection(Vec3 *direction) const
{
    RS_getRainDirection(this, direction);
}

// The line of a drop as the camera sees it: longer than it falls, and to the side only as much as horizontal_scale says, unless it falls straight down.
void FXrain2::RS_getDropLine(Vec3 *line, Matrix34 matrix) const
{
    Vec3 direction;
    Vec3 stretch;

    RS_getRainDirection(this, &direction);
    stretch.RS_setScaledDifference(direction, minus_y_vector, settings->drop_length);

    float slant = RS_smoothStep(1.0f - RS_abs(direction.u.values[1]));
    float scale = settings->horizontal_scale * slant + (1.0f - slant);

    stretch.u.values[0] *= scale;
    stretch.u.values[2] *= scale;
    fn_8003E8E0(line, matrix, &stretch);
}
