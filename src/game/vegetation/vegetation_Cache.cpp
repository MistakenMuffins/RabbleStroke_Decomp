#include "graphics/view.h"
#include "objects/object_table.h"
#include "system/memory_heap.h"
#include "vegetation/vegetation.h"
#include "weapons/laser.h"

// Gets the size of the squares that are planted together from the file "veg/streamInfo", or else from the landscape, and works out what depends on it. The view and
// the camera are not used: the size is the same for all views.
void RS_vegetationUpdateCellSize(int, ViewCamera *)
{
    unsigned short landscape_cell_size = (unsigned short)current_landscape->data->grids[1].cell_size;

    current_vegetation.cell_size = vegetation_stream_info ? vegetation_stream_info->cell_size : landscape_cell_size;

    // From here to the last call this does the same as RS_vegetationSetCellMatrix.
    LandscapeData *landscape = current_landscape->data;
    Matrix34 matrix;
    Matrix34 translation;
    Vec3 side;
    Vec3 forward;
    Vec3 up;
    Vec3 corner = landscape->corner;
    float height_step = landscape->height_range * (1.0f / 256.0f);

    fn_8003E8E0(&side, landscape->grids[1].map_to_world, &x_vector);
    fn_8003E8E0(&forward, landscape->grids[1].map_to_world, &z_vector);
    RS_vec3Normalize(&side);
    RS_vec3Normalize(&forward);
    RS_vec3Cross(&up, &forward, &side);
    RS_mtxFromRows(matrix, &side, &up, &forward);
    RS_mtxScaleAxes(matrix, 1.0f / current_vegetation.cell_size, 1.0f / height_step, 1.0f / current_vegetation.cell_size);
    RS_mtxFromTranslation(translation, -corner.u.values[0], -corner.u.values[1], -corner.u.values[2]);
    PSMTXConcat(current_vegetation.world_to_cells, matrix, translation);
    RS_vegetationSetFades();
}

// When a level with vegetation starts, looks for the two files that say where its trees stand: "veg/streamInfo" says which trees belong to which square, and
// "veg/streamImage" has the trees. RS_vegetationStreamFree forgets the first one.
void RS_vegetationStreamInit()
{
    unsigned int view_count = RS_viewGetCount();

    vegetation_unused_memory = RS_memAlloc(28, MEMORY_FLAG_CLEAR);
    vegetation_stream_info = (VegetationStreamInfo *)RS_packagesFindFile("veg/streamInfo", 0);
    if (vegetation_stream_info) {
        // RS_vegetationLoadStreamInfo has made an address of the offset in first_trees already
        current_vegetation.column_count = vegetation_stream_info->column_count;
        current_vegetation.row_count = vegetation_stream_info->row_count;
        current_vegetation.first_trees = (unsigned short *)vegetation_stream_info->first_trees.data;
        current_vegetation.placed_trees = (PlacedTree *)RS_packagesFindFile("veg/streamImage", 0);
    }
    // UNUSED: does nothing for each view
    for (unsigned int i = 0; i < view_count; i++) {
    }
    fn_7F360508(-1);
}

// At the end of a level with vegetation, frees the 28 bytes of vegetation_unused_memory and forgets the file "veg/streamInfo". RS_vegetationStreamInit got
// both when the level started.
void RS_vegetationStreamFree()
{
    RS_memFree(vegetation_unused_memory);
    vegetation_unused_memory = 0;
    vegetation_stream_info = 0;
}

// UNUSED: does nothing. RS_vegetationStreamInit still calls it, with -1.
void fn_7F360508(int)
{
}
