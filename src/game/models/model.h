#ifndef MODEL_H
#define MODEL_H

#include "models/anim_range.h"
#include "models/model_name.h"
#include "models/model_settings.h"
#include "objects/object_table.h"
#include "shading/tev.h"
#include "math/vector.h"

// Models, and the copies of them that objects show.

enum { MAX_MODELS = 192, MAX_MODEL_INSTANCES = 768, MAX_MODEL_TRACKS = 8, MAX_MODEL_EXTENSIONS = 3, MAX_QUEUE_KINDS = 256,
    MAX_LATE_INSTANCES = 64 };

// Where one of a model's moving parts has its value.
union ModelPart {
    struct {
        unsigned int type : 4; // the group that its node is in; 1 for a part that has a value
        unsigned int offset : 28;
    };
    int value; // -1 for a part that doesn't exist
};

// MaterialList::flags, set by RS_materialsInitTextures while the textures are ready for drawing.
enum {
    MATERIALS_BUMPS = 1, // some have a bump map; the next two with MATERIAL_LIGHT_PICTURE_1 and MATERIAL_LIGHT_PICTURE_2
    MATERIALS_BUMPS_PICTURE_1 = 2,
    MATERIALS_BUMPS_PICTURE_2 = 4,
    MATERIALS_XYZ_BUMPS = 8, // the same three for materials with MATERIAL_XYZ_BUMPS
    MATERIALS_XYZ_BUMPS_PICTURE_1 = 16,
    MATERIALS_XYZ_BUMPS_PICTURE_2 = 32,
    MATERIALS_ANY_BUMPS = 0x7f,
    MATERIALS_NEED_BUMP_AXES = 0x80, // MATERIAL_UNK_20 or MATERIAL_COLOR_HAS_BUMPS
    MATERIALS_NO_LIGHT_BUMPS = 0x100, // there are bump maps, but none of them has MATERIAL_HAS_LIGHT_BUMPS
    MATERIALS_TEXTURE_COUNT = 0x3e00 // how many textures the texture manager has to load for them
};
enum { MATERIALS_TEXTURE_COUNT_SHIFT = 9 };

struct MaterialList {
    unsigned char unk_0[4];
    unsigned short flags; // MATERIALS_...
    unsigned short count;
    Material materials[1]; // count of them
};

// The kinds of simple shapes that something can hit. Only what RS_shapeFindVolume needs is known.
enum { VOLUME_BOX = 0, VOLUME_UNK_1 = 1, VOLUME_SPHERE = 2 }; // nothing uses 1

struct ModelVolumeBox {
    Vec3 half_size;
    Vec3 center;
    Vec3 axes[3]; // of length 1
};

struct ModelVolume {
    unsigned char unk_0;
    unsigned char type; // VOLUME_...: which of the two comes after unk_2
    unsigned char unk_2[2];
    union {
        ModelVolumeBox box;
        Sphere sphere;
    };

    // They stand right after one another in the file, each as long as it needs to be.
    const ModelVolume *RS_getAfterBox() const { return (const ModelVolume *)(&box + 1); }
    const ModelVolume *RS_getAfterSphere() const { return (const ModelVolume *)(&sphere + 1); }
};

struct ModelVolumes {
    unsigned short count;
    ModelVolume *volumes;
};

// One polygon of a shape. The next one follows after its numbers.
struct ModelPolygon {
    unsigned char vertex_format; // how many numbers each corner has in points: 0: one, 3: three, else two
    unsigned char point_count;
    unsigned short normal; // in ModelShapes::normals
    unsigned char unk_4[0x8 - 0x4];
    unsigned short points[1]; // for each corner: first its place in ModelShapes::points

    int RS_getStride() const { return vertex_format == 0 ? 1 : vertex_format == 3 ? 3 : 2; }

    // The one that follows in the file. In bytes: a corner has no type of its own, as its size is different from polygon to polygon.
    const ModelPolygon *RS_getNext(int stride) const
    {
        const unsigned char *corners = (const unsigned char *)points;
        int corner_size = stride << 1;

        return (const ModelPolygon *)&corners[corner_size * point_count];
    }
};

struct ModelPolygons {
    unsigned int count;
    ModelPolygon polygons[1]; // count of them, of different lengths
};

// One with volumes has no children.
struct ModelShapeNode {
    ModelShapeNode *children[8]; // or 0
    ModelVolumes volumes;
    ModelPolygons polygons;
};

struct ModelShapeTree {
    Vec3 low; // two corners of the box around it
    Vec3 high;
    ModelShapeNode root;
};

struct ModelShapePart {
    unsigned short node; // of the model, from 1; see Model::sphere_node. 0: none
    ModelShapeTree *tree;

    int RS_getNode() const { return node; }
};

struct ModelShape {
    unsigned int part_count;
    ModelShapePart parts[1]; // part_count of them
};

// What a model collides with. Its file has offsets, which RS_modelShapesOffsetsToAddresses turns into addresses.
struct ModelShapes {
    const Vec3 *points; // of all polygons
    const Vec3 *normals; // of all polygons, too
    void *unk_8;
    void *unk_c;
    void *unk_10;
    void *unk_14;
    int unk_18;
    unsigned int count;
    ModelShape *shapes[1]; // count of them
};

// What the ModelShapes are for: the place of the shape's name in shape_names.
enum { SHAPE_DEFAULT, SHAPE_BSPHERE, SHAPE_COLLISION_PLY, SHAPE_COLLISION_AI, SHAPE_COLLISIONSPHERES, SHAPE_COLLISION_ENEMY,
    SHAPE_COLLISION_CLOTH, MODEL_SHAPES };

// Which of the ModelShapes to use for what; -1 if there is none.
struct ModelShapeIndices {
    int indices[MODEL_SHAPES];
};

// Drawing commands made in advance.
struct ModelDisplayList {
    void *commands;
    unsigned int size;
};

// In the file, right after one another. Not aligned.
struct NamedNodeEntry {
    unsigned char unk_0;
    int index __attribute__((packed));
    char name[1]; // as long as it needs to be
};

struct NamedNodeGroup {
    int nodes_offset; // from the start of the NamedNodes
    int count;
    char name[1];
};

// A model's named nodes, in groups.
struct NamedNodes {
    unsigned int group_count;
    int group_offsets[1]; // group_count of them, from the start of this

    // The address of what an offset in the file stands for.
    void *RS_getAddress(int offset)
    {
        int address = offset + (int)this;

        return (void *)address;
    }

    NamedNodeGroup *RS_getGroup(int offset) { return (NamedNodeGroup *)RS_getAddress(offset); }
    const char *RS_getNodes(NamedNodeGroup *group) { return (const char *)RS_getAddress(group->nodes_offset); }
};

// What RS_modelFindNamedNode finds.
struct NamedNode {
    int unk_0; // one byte in the file
    int index;
};

// The groups that a model's named nodes are in: the place of the group's name in node_group_names. "locatormatrix" is the first.
enum { NODE_LOCATOR_MATRIX, NODE_MATRIX_ARRAY = 3, NODE_COLL_SUBSET = 7, NODE_GROUPS };

// One found node after another: in one group, or in all.
struct NamedNodeSearch {
    NamedNode node;
    NamedNodes *nodes;
    const char *wanted_group; // or 0 for all of them
    int group;
    const char *next; // a NamedNodeEntry, or the end of the last one
    int next_in_group;
    const char *group_name;
    const char *name;
};

// What ModelNodeSearch__ctor makes for a search in a model instance.
struct ModelNodeSearch {
    NamedNodeSearch *search;
    const char *group_name;
    const char *name; // all three are 0 at the end
    int index;

    ModelNodeSearch() NAMED(ModelNodeSearch__ctor);
    ~ModelNodeSearch();
};

// A box that is turned.
struct OrientedBox {
    Vec3 center;
    Vec3 axes[3]; // from the center to a side
};

struct BoundingBox {
    Vec3 minimum;
    Vec3 maximum;
};

// What the first two parts of a model's file become. In a file all addresses are offsets from its start, and
// 0 stands for nothing.

// What a place in ModelNodeData::code needs when the code moves: the whole new address, or its high or low half.
enum { CODE_ADDRESS = 0, CODE_ADDRESS_HIGH = 1, CODE_ADDRESS_LOW = 2 };

struct ModelCodePlace {
    unsigned char kind; // CODE_ADDRESS...
    unsigned short low; // for CODE_ADDRESS_HIGH: the low half of the same address, which decides how the high one is rounded
    int offset; // of the place, from the start of the code
};

// The things in the lists of ModelNodeData. Only which of their fields are addresses is known.
struct ModelNodeUnk18 {
    int unk_0;
    void *unk_4;
};

struct CSEvent; // in cutscene.h

struct ModelNodeUnk5C {
    void *unk_0;
    int unk_4;
};

struct ClothShape; // in cloth.h

// A model has two of these lists: the first holds its pieces of cloth (RS_animGetJointConnection), the second the bones for its volumetric shadow (RS_boneShadowCreateModel), which
// are stored in the same way.
struct ModelNodeList {
    unsigned int count;
    ClothShape *items;
};

// Where a node is in the space of its parent, and how it is turned and scaled there.
struct AnimNode {
    Vec3 scale_pivot; // the place that stays where it is when the node is scaled
    Vec3 scale;
    Vec3 scale_pivot_move;
    Vec3 rotate_pivot; // the same for a turn
    Quaternion rotate_axis; // a turn before that of the angles
    Vec3 angles; // in radians
    Vec3 rotate_pivot_move;
    Vec3 place; // in the space of its parent. OBJcharacterType2::RS_updateShared puts the place for a hand there
    unsigned char is_shown;
};

// The same for a joint of a skeleton.
struct AnimJoint {
    Vec3 scale;
    Quaternion rotate_axis; // a turn before that of the angles
    Vec3 angles; // in radians
    Quaternion orient; // a turn after that of the angles
    Vec3 parent_scale; // the size of its parent, which has no effect on the joint
    Vec3 place;
};

// Around which axis a node is turned first, second and last.
enum RotationOrder {
    ROTATION_ORDER_XYZ = 0,
    ROTATION_ORDER_XZY = 1,
    ROTATION_ORDER_YXZ = 2,
    ROTATION_ORDER_YZX = 3,
    ROTATION_ORDER_ZYX = 4,
    ROTATION_ORDER_ZXY = 5
};

// A camera of a model. Its lengths are those of a real camera: the lens in millimetres, the film in inches.
struct AnimCamera {
    float focal_length;
    float unk_4;
    float near_distance;
    float far_distance;
    float focus_distance; // for the depth of field
    float film_width; // these two: half of it, probably
    float film_height;
};

// A light of a model.
struct AnimLight {
    float color[3]; // red, green and blue; 1 is 128 of 255
    float strength;
    float unk_10;
    float unk_14;
};

struct ModelRestNode {
    AnimNode node;
    RotationOrder rotation_order;
};

struct ModelRestJoint {
    AnimJoint joint;
    RotationOrder rotation_order;
};

struct ModelRestCamera {
    AnimCamera camera;
    unsigned short node; // which one it hangs on, from 1, or 0
};

struct ModelRestLight {
    AnimLight light;
    unsigned short node; // which one it hangs on, from 1, or 0
    unsigned char type; // CS_LIGHT_..., see cutscene.h
    unsigned char unk_1b;
};

// In ModelNodeData::nodes.
enum {
    MODEL_NODE_NUMBER = 0x3fff, // for NODE_IS_PARENT: of the matrix, from 1, or 0; for the others: of the AnimNode or AnimJoint
    MODEL_NODE_IS_JOINT = 0x4000, // it has an AnimJoint, not an AnimNode
    MODEL_NODE_IS_PARENT = 0x8000, // not a node: the parent of the next ones
    MODEL_NODES_END = 0xffff
};

struct ModelNodeData {
    unsigned short *nodes; // how they hang together, see RS_animGetParentNodes; 0xffff at the end
    unsigned char *code; // the model's own code for the processor
    int code_size;
    ModelCodePlace *code_places;
    unsigned int code_place_count;
    unsigned int unk_14; // the length of unk_18
    ModelNodeUnk18 *unk_18;
    int node_count;
    int curve_count; // how many values the clips move
    int rest_values_size; // in bytes
    void *rest_values; // what AnimTrack::values has without an animation
    int transform_count;
    ModelRestNode *rest_nodes; // as the model is without an animation, probably; RotationOrder is only here
    int joint_count;
    ModelRestJoint *rest_joints;
    int camera_count;
    ModelRestCamera *rest_cameras;
    int light_count;
    ModelRestLight *rest_lights;
    unsigned int event_count;
    CSEvent *events; // of a cutscene, or 0
    char *event_texts; // the names of the events, see CSEvent::name_offset
    unsigned int unk_58; // the length of unk_5c
    ModelNodeUnk5C *unk_5c;
    unsigned int unk_60; // the length of unk_64
    void **unk_64;
    ModelNodeList joint_connections[2];
    unsigned short *standing_places; // for each node that stands still: which one of standing_matrices is its place
    Matrix34 *standing_matrices;
    float *rest_curves; // a value for each AnimCurveState, for those that the clip has no curve for
};

struct ModelNodes {
    ModelNodeData *data;
};

// Around the vertices of a batch, both a sphere and a box.
struct ModelBounds {
    Sphere sphere;
    OrientedBox box;
};

// Drawing commands and what they use.
struct ModelMeshBatch {
    unsigned short node_count; // 0: it moves with one node, ModelMeshBatchList::node
    unsigned short range; // which ModelMeshRange it is for; 0xffff: all of them. See the next two fields
    unsigned short attributes; // VERTEX_..., see mesh_draw.h
    unsigned char is_ready; // it has addresses: more than one list can have it
    unsigned char nearest; // these two: the numbers, from 1, of the distances where it starts and ends to be drawn; 0 and 255: none
    unsigned char farthest;
    unsigned char last_texture; // the number of its last set of texture coordinates
    unsigned short position_count;
    unsigned short normal_count;
    unsigned short texture_coordinate_count;
    unsigned char unk_10[0x12 - 0x10];
    unsigned short moved_vertices; // its place in AnimState::moved_vertices
    unsigned short *nodes; // node_count of them
    void *positions;
    void *normals;
    void *colors; // or 0
    void *texture_coordinates;
    ModelBounds *bounds; // around what it draws
    ModelDisplayList display_list;

    // Which of the mesh's formats it uses: in the lowest bits of its first drawing command.
    int RS_getFormat() const { return *(const unsigned char *)display_list.commands & 7; }
};

struct ModelMeshBatchList {
    ModelMeshBatchList *next;
    ModelMeshBatch *batch;
    unsigned short node;
    unsigned short moving_node; // from 1, or 0: the one that the batch's sphere moves with
    unsigned short group; // its place in AnimState::mixed_matrices
    short depth; // of the middle of its sphere, while the instance is drawn
};

// What is drawn with one material.
struct ModelMeshPart {
    ModelMeshPart *next;
    unsigned short material;
    ModelMeshBatchList *batches;
};

struct ModelMesh {
    ModelMesh *next;
    ModelMeshPart *first_part;
    unsigned char unk_8[3];
    unsigned char format_count;
    int formats[1]; // format_count of them: how the graphics chip reads the vertices
};

enum { MAX_VERTEX_FORMATS = 8 };

// How the graphics chip reads the vertices of what is drawn now, for each of its vertex formats; the number of a batch's format is in its drawing
// commands.
struct VertexFormats {
    unsigned char source_sizes[MAX_VERTEX_FORMATS]; // of positions that the processor moves with the nodes before they are drawn (RS_meshMoveVertices)
    unsigned char position_sizes[MAX_VERTEX_FORMATS]; // of what the graphics chip reads
    unsigned char normal_sizes[MAX_VERTEX_FORMATS];
    unsigned char texture_coordinate_sizes[MAX_VERTEX_FORMATS];
    unsigned short position_types[MAX_VERTEX_FORMATS]; // how the processor unpacks them: a value for its quantization registers
    unsigned short normal_types[MAX_VERTEX_FORMATS];
    unsigned int end_marks[MAX_VERTEX_FORMATS]; // a number that no position has; probably the end of a list
    unsigned char count;
    float normal_matrix[3][3];
    unsigned char skipped; // SKIP_..., see mesh_draw.h
};

extern "C" {
extern VertexFormats drawn_vertex_formats;

void RS_vertexFormatsSet(VertexFormats *result, const int *formats, unsigned int count, int unk_r6); // sets the formats, from ModelMesh::formats
// Says what the vertices have, by ModelMeshBatch::attributes. texture_count: how many textures use their texture coordinates, probably.
void RS_vertexFormatsSetAttributes(VertexFormats *formats, unsigned short attributes, unsigned int texture_count);
void RS_vertexFormatsSetArrays(VertexFormats *formats, ModelMeshBatch *batch); // sets the arrays that its vertices are in
}

// The edge of a polygon of a ModelHidingShape.
struct ModelEdge {
    unsigned short from;
    unsigned short to;
};

// One side of the shape.
struct ModelPolygonCorner {
    unsigned short corner;
    unsigned short edge; // to the next one; 0x8000: it runs the other way
};

struct ModelHidingPolygon {
    unsigned short count;
    ModelPolygonCorner corners[1]; // count of them
};

// A shape that hides what is behind it.
struct ModelHidingShape {
    ModelHidingShape *next;
    Vec3 *corners;
    ModelEdge *edges;
    unsigned short corner_count;
    unsigned short edge_count;
    unsigned short node; // from 1, or 0
    unsigned short polygon_count;
    ModelHidingPolygon polygons[1]; // one after another, each as long as it needs to be
};

// Distances from the camera at which parts of a mesh start and end to be drawn.
struct ModelMeshRange {
    unsigned short unk_0;
    unsigned short node; // from 1, or 0
    Vec3 center; // what the distance is measured to
    float *distances; // from the camera, see ModelMeshBatch::nearest
};

// How much one node counts for vertices that hang on several.
struct ModelNodeWeight {
    unsigned short node; // from 1
    unsigned short bind; // its place in ModelMeshData::binds
    float weight;
};

// One mix of nodes: its matrix is the sum of theirs, each times its weight.
struct ModelNodeMix {
    unsigned short unk_0;
    unsigned short node_count;
    ModelNodeWeight *nodes; // node_count of them
};

// Mixes of nodes for some of the vertices of a model.
struct ModelNodeMixGroup {
    ModelNodeMixGroup *next;
    unsigned short node; // from 1, or 0
    unsigned short bind; // its place in ModelMeshData::binds, or 0xffff
    unsigned short place; // in AnimState::mixed_matrices
    unsigned char unk_a[0xc - 0xa];
    unsigned short drawn_matrix_count; // these two together: the length of items
    unsigned short mixed_matrix_count;
    ModelNodeMix items[1];
};

// In flags of ModelMeshData.
enum {
    MESHES_SHARE_ARRAYS = 1, // all batches have the same vertex arrays, which are set only once
    MESHES_NEED_TANGENTS = 2 // the tangents of the normals are always needed
};

struct ModelMeshData {
    Matrix34 *binds; // where the nodes were when the vertices were made, probably
    ModelMesh *meshes;
    ModelMesh *second_meshes; // or 0
    ModelHidingShape *occluders;
    Sphere *sphere;
    OrientedBox *oriented_box;
    BoundingBox *bounding_box;
    ModelMeshRange *lod_groups;
    unsigned short lod_group_count; // the length of lod_groups
    unsigned short matrix_count; // how many matrices its nodes need. 0: its instances get no ModelExtra
    unsigned short flags; // MESHES_...
    unsigned short group_count; // how many first_group there are
    ModelNodeMixGroup first_group; // the first one; the others are where next says
};

struct ModelMeshes {
    ModelMeshData *data;
};

// What RS_modelInstanceGetParts gives about a model.
struct ModelParts {
    ModelNodeData *node_data;
    ModelMeshData *mesh_data;
    MaterialList *materials; // 0 for a mini instance
    ModelShapes *shapes;
    NamedNodes *named_nodes;
};

struct Model {
    char name[0x40];
    Model *next;
    Model *previous;
    short instance_count;
    unsigned char unk_4a[0x4c - 0x4a];
    ModelNodeData *node_data;
    ModelMeshData *mesh_data;
    MaterialList *materials;
    ModelShapes *shapes;
    NamedNodes *named_nodes;
    ModelDisplayList *display_list; // 0 while no instance uses it
    short display_list_users;
    unsigned char unk_66[0x68 - 0x66];
    ModelNodes nodes; // from node_data
    ModelMeshes meshes; // from mesh_data
    int node_count;
    int unk_74; // the size of ModelInstance::unk_27c
    int values_size; // of one track, in bytes
    int moved_vertices_size; // of ModelInstance::unk_280
    Sphere sphere;
    int sphere_node; // the node it moves with, from 1. 0: none; -1: none as well
    int part_count;
    ModelPart *parts;
    ModelNameEntry *node_names; // or 0
    ModelShapeIndices shape_indices;
    void *extensions[MAX_MODEL_EXTENSIONS]; // what each ModelExtension made for the model, or 0
};

// How far a clip moves the model.
struct ClipMotion {
    int unk_0;
    Vec3 distance;
};

struct AnimClip {
    // RS_animClipPrepare turns the offsets that a file has here and in unk_4, unk_8 and curves into addresses.
    ClipMotion *motion; // or 0
    u32 *unk_4; // a bit for each joint and then each node of the model: the clip moves those that have one here or in unk_8
    u32 *unk_8;
    float first_frame;
    float last_frame;
    unsigned int curve_count;
    unsigned int curves[1]; // curve_count of them: offsets of AnimCurves, or their addresses

    bool RS_hasAddresses() const
    {
        if (curves[0] & 0xf0000000)
            return true;
        return false;
    }
};

// One key of a curve. The flags of the curve say which kind it has.
union AnimCurveKey {
    short words[1];
    struct {
        unsigned short time; // in 1/128 of a frame
        short value; // in 1/16384 of AnimCurve::scale
    } packed;
    struct {
        float time;
        short value;
    } timed;
    struct {
        float time;
        float factors[4]; // of the curve up to the next key: the last one is the value at this one
    } cubic;
};

enum {
    CURVE_FLOAT_TIMES = 1, // its keys are AnimCurveKey::timed
    CURVE_IS_CONSTANT = 2, // no keys: the value is scale
    CURVE_HAS_ALL_FACTORS = 4, // its keys have one more number
    CURVE_IS_CUBIC = 8 // its keys are AnimCurveKey::cubic
};

// How one number changes in the course of a clip; AnimCurveEval works it out.
struct AnimCurve {
    unsigned char flags; // CURVE_...
    unsigned char unk_1;
    unsigned short key_count;
    float scale;
    float end_time;
    AnimCurveKey keys; // the first one of key_count; how long each of them is depends on the flags
};

// Where a track is in one of the curves of its clip.
struct AnimCurveState {
    float value; // now
    const AnimCurveKey *key; // the one that it has reached, or 0
    const AnimCurveKey *end; // behind the last one
    float time; // that of the last call of AnimCurveEval; at first the time of key
};

struct AnimTrack {
    AnimNode *nodes; // or 0
    AnimJoint *joints;
    AnimCurveState *curves; // curve_count of ModelNodeData
    AnimCamera *cameras;
    AnimLight *lights;
    unsigned char *values; // of several types: the data tells the place of each, in bytes
    float *joint_weights; // or 0: a weight for each joint, times that of the track
    float *node_weights; // the same for the nodes
    int has_inverse_weights; // 1 - the weight of a node or joint is used
    AnimClip *clip; // what it plays
    float weight;
};

// A plane in front of what a model's own shapes hide.
struct ModelPlane {
    Vec3 normal; // as the camera sees it
    float distance;
};

enum { MAX_MODEL_PLANES = 128 };

// The planes of all shapes: a batch behind all planes of one shape can't be seen. RS_occlusionPlanesUpdate makes them, RS_occlusionPlanesHideBatch uses them.
struct ModelBuffers {
    ModelPlane *planes; // MAX_MODEL_PLANES of them, or 0
    int *starts; // 1 for the first plane of each shape
    unsigned int count;

    ModelBuffers() : planes(0), starts(0) {}
    ~ModelBuffers();
};

// The vertices of a batch that hangs on several nodes, moved by the processor.
struct MovedVertices {
    void *memory; // positions and normals, only for one frame
    int frame; // mesh_frame when they were made
    unsigned int memory_frame; // what RS_frameMemoryAlloc gave
};

// The matrices for such vertices, one for each mix of nodes.
struct MixedMatrices {
    Matrix34 *matrices; // only for one frame
    int frame; // like that of MovedVertices
    ModelNodeMixGroup *group; // what they are made from
};

// What is called for each node while its matrix is worked out, and may change it. parent: the parent's matrix, or 0.
typedef int (*AnimNodeCallback)(Matrix34 matrix, int node, Matrix34 *parent, void *context);

// Set by RS_animSetNodeCallback and RS_animSetJointCallback. If one of them returns something, the matrix is ready: it is not multiplied with the parent's any more.
struct AnimNodeCallbacks {
    AnimNodeCallback before; // or 0; if it returns something, the animation's own values are not used
    AnimNodeCallback after; // or 0
    void *before_context;
    void *after_context;

    void RS_clear()
    {
        before = 0;
        after = 0;
    }
};

enum { MAX_ANIM_VIEWS = 8 };
enum { NODE_IS_SHOWN = 1, NODE_IS_SCALED = 2 };

struct AnimState {
    AnimTrack tracks[MAX_MODEL_TRACKS];
    unsigned char *track_order; // or 0
    unsigned short root_joint; // the node, from 1, that decides how far away a batch is whose vertices hang on several
    unsigned char unk_166[0x168 - 0x166];
    MaterialList *materials;
    ModelNodes *nodes;
    Matrix34 *node_matrices;
    unsigned char *node_flags; // NODE_...
    ModelMeshes *meshes; // or 0
    int unk_17c; // only set to 0
    float detail_bias; // probably how much further away it looks for the distances of its batches; can be below 0
    // The matrices for the graphics chip: for each view, probably
    void *view_matrices[MAX_ANIM_VIEWS]; // only for one frame
    int view_frames[MAX_ANIM_VIEWS]; // like that of MovedVertices
    unsigned int memory_frames[MAX_ANIM_VIEWS];
    unsigned short matrix_size; // 160: of a NodeDrawMatrices
    unsigned char matrix_count; // 12: how many the processor works on at once, probably
    unsigned char used_tracks; // a bit for each
    unsigned char used_track_count;
    unsigned char changes; // it has moved: a bit for each of those who want to know that (RS_animDirtyIdAllocate), who take it away
    Color color;
    unsigned char unk_1ee[0x1f0 - 0x1ee];
    AnimNodeCallbacks node_callbacks;
    AnimNodeCallbacks joint_callbacks;
    MovedVertices *moved_vertices; // one for each batch that needs it
    MixedMatrices *mixed_matrices; // one for each ModelNodeMixGroup
    ModelBuffers planes;

    bool RS_isTrackUsed(int track) const { return used_tracks >> track & 1; }
};

// Whether a node stands still: such a number has the node in its upper half, and the bone that it hangs on in the lower one.
inline bool RS_isStandingNode(int node)
{
    return node < 0;
}

// The impostor of a model: while a model is small on the screen, a picture of it is drawn, which is only made again when it is not right any more.
// impostors.h has the rest.

// The picture for one view, and what was true when it was made.
struct ModelExtraView {
    unsigned short pixel_count; // so many of the screen's pixels are covered, at most 65535, which also stands for: it has no picture
    unsigned char is_new; // it was never made
    unsigned char shadow_alpha; // ModelShade::alpha, 0 without a shadow
    float unlit_part; // how much the model looked as if it was fully lit
    unsigned char alpha;
    unsigned char unk_9[0xc - 0x9];
    Vec3 up; // which way was up in the picture
    Vec3 eye; // where the camera was
    Vec3 back; // the ends of the model's sphere, as the camera saw it: the far one
    Vec3 front; // and the near one
    Vec3 axes[3]; // how the model was turned
    TextureObject *texture; // one of the ImpostorPool, or 0
} __attribute__((packed));

struct MiniInstance;

struct ModelExtra {
    unsigned char number; // each one has another, so that not all of them are made again in the same frame
    unsigned char is_mini; // which one of the two
    union {
        AnimState *animation;
        MiniInstance *instance;
    } model;
    ModelExtraView views[1]; // one for each view
};

// What a callback for a node gets, and WObject::RS_changeNodeMatrix as well.
struct NodeCallbackInfo {
    int is_joint; // this and the next one: which of ModelInstance::node_callbacks it is
    int is_after;
    int value; // ModelManager::callback_value
    Matrix34 *parent; // the matrix of the node that this one hangs on, or 0
    float (*matrix)[4]; // a Matrix34 that the callback may change
    int node;
    void *user; // ModelInstance::callback_user
};

typedef int (*NodeCallback)(NodeCallbackInfo *info);

// Sets one of a model instance's node_callbacks: is_joint and is_after say which one.
extern "C" void RS_modelInstanceSetNodeCallback(int model_handle, int is_joint, int is_after, NodeCallback callback, void *user);

// In ModelInstance::flags; RS_modelInstanceDraw and RS_modelInstanceDrawAt take the same ones for one drawing.
enum {
    INSTANCE_FLAG_NO_MATERIAL = 4, // its own materials are not set up: it is drawn with what is set up already
    INSTANCE_FLAG_IN_VIEW = 32, // neither it nor its parts are tested for being in view (RS_modelInstanceIsInView, RS_animDraw)
    INSTANCE_FLAG_AT_ONCE = 64 // also draws what is transparent now; else RS_modelQueueAdd puts that into a list for later, the farthest first
};

struct ModelInstance {
    Model *model;
    int flags; // INSTANCE_FLAG_...
    Color color; // the animation has its own copy
    AnimState animation;
    Sphere sphere; // with the instance's own transform; see is_sphere_valid
    NodeCallback node_callbacks[2][2]; // see RS_modelInstanceSetNodeCallback
    void *callback_user; // what the callbacks get
    Matrix34 *node_matrices;
    unsigned char unk_258[0x25c - 0x258];
    float *values[MAX_MODEL_TRACKS];
    void *unk_27c;
    void *unk_280;
    ModelDisplayList *display_list; // the model's, or 0
    ModelExtra *impostor;
    float counter_scale;
    int shade;
    unsigned short shadow_flags; // bits, see RS_modelInstanceCastShadow
    signed char track_count;
    unsigned char is_sphere_valid; // whether sphere is up to date
    unsigned char visible_views; // a bit for each view
    unsigned char checked_views; // the views for which visible_views is known
    unsigned char unk_29a[0x29c - 0x29a];
    int checked_frame; // when that was
    void *extensions[MAX_MODEL_EXTENSIONS]; // what each ModelExtension made for the instance
    unsigned char unk_2ac[0x2c0 - 0x2ac];

    // Its memory is allocated with that of the arrays that come right after it.
    static void *operator new(unsigned int, void *memory) { return memory; }

    void RS_updateSphere(Matrix34 matrix)
    {
        if (model->sphere_node == -1) {
            const Sphere &model_sphere = model->sphere;

            sphere.radius = model_sphere.radius;
            PSMTXMultVec(&sphere.center, matrix, &model_sphere.center);
            is_sphere_valid = 1;
        } else {
            sphere.radius = model->sphere.radius;
            if (model->sphere_node > 0)
                PSMTXMultVec(&sphere.center, node_matrices[model->sphere_node - 1], &model->sphere.center);
            else
                sphere.center = model->sphere.center;
            PSMTXMultVec(&sphere.center, matrix, &sphere.center);
            is_sphere_valid = 1;
        }
    }

    Sphere *RS_getSphere(Matrix34 matrix, Sphere *result)
    {
        if (!is_sphere_valid)
            RS_updateSphere(matrix);
        if (result)
            *result = sphere;
        return &sphere;
    }
};

// For RS_modelInstanceCreate.
enum { INSTANCE_NO_EXTRA = 1, INSTANCE_MINI = 2 };

// In flags of a ModelInstance and of RS_modelInstanceDraw, which joins both.
enum {
    MODEL_LIGHTS_BY_PART = 2, // the lights that reach it are found for each part of the model, not once for all of it (RS_animDraw)
    MODEL_REDO_SPHERE = 0x400, // the sphere around it is worked out again
    MODEL_WITHOUT_SHADE = 0x200000, // the shadow that it throws on itself is left out
    MODEL_LEAST_DETAIL = 0x400000, // it is drawn as its materials' simplest kinds: DRAW_..., all but a few
    MODEL_WITHOUT_GLOW_MAPS = 0x800000, // DRAW_WITHOUT_GLOW_MAPS
    MODEL_BEST_SHADOW = 0x1000000, // set by cutscenes that want the best level of detail for its shadow
    MODEL_IN_VIEW_SPACE = 0x2000000, // the matrix already has that of the view in it
    MODEL_FIXED_DETAIL = 0x10000000, // DRAW_SIMPLER_KINDS, not what RS_modelGetDetailFlags gives for the distance
    MODEL_TEST_PARTS = 0x20000000, // its parts are still tested for being in view, even with INSTANCE_FLAG_IN_VIEW
    MODEL_WITHOUT_GLOW = 0x40000000, // DRAW_WITHOUT_GLOW
    MODEL_WITHOUT_LIGHTS = 0x80000000, // DRAW_WITHOUT_LIGHTS
    MODEL_PART_FLAGS = 0xfffff // these are for RS_animDraw and RS_miniInstanceDraw, see MESH_...
};

// What RS_modelInstanceCreate makes instead if it may and the model is simple enough. The number in model_handle then is its address, so it is even.
struct MiniInstance {
    MaterialList *materials;
    ModelNodes *model_nodes;
    ModelMeshes *model_meshes; // its own
    Color color;
    ModelNodeData *node_data;
    ModelMeshes meshes;
    ModelShapes *shapes;
    NamedNodes *named_nodes;
    ModelShapeIndices shape_indices;
    Sphere *sphere;
    Sphere own_sphere; // RS_miniInstanceGetSphere copies the other one here
    Model *model;
};

// One part of a mini instance after another (RS_miniInstanceFirstPart finds the first, RS_miniInstanceNextPart the next).
struct MiniInstancePart {
    MiniInstance *instance;
    ModelMesh *mesh;
    ModelMeshPart *part;

    Material *RS_getMaterial() const { return &instance->materials->materials[part->material]; }
    bool RS_hasColors() const { return part->batches->batch->colors != 0; }
};

// Which kinds of MiniInstanceQueue a mini instance's parts are.
struct MiniInstanceKinds {
    unsigned char count;
    unsigned char kinds[11];
};

struct QueuedPart {
    unsigned short instance; // its matrix and sphere
    unsigned char alpha;
    unsigned char brightness; // 0: its lights are out
    unsigned char depth_function;
    unsigned char normal_scale; // in 255ths, see RS_miniPartDraw
    unsigned char raises_textures; // the textures of its model get a higher priority the larger it is on the screen
    MiniInstancePart part;
    QueuedPart *next; // of the same kind
};

// Mini instances to be drawn, sorted by the kinds of their parts: those that look the same are drawn together.
struct MiniInstanceQueue {
    unsigned short max_parts;
    unsigned short max_instances;
    QueuedPart *parts;
    Matrix34 *matrices;
    Sphere *spheres;
    // For each kind; those of a model's second meshes come after all the others.
    QueuedPart **first; // what RS_miniQueueAdd adds, drawn by RS_miniQueueDraw
    QueuedPart **second_first; // what RS_miniQueueAddFaded adds, drawn by RS_miniQueueDrawFaded (the last one first)
    QueuedPart **last; // the end of the lists in first
    MiniInstancePart *kinds;
    unsigned int kind_count;
    unsigned int part_count;
    unsigned int instance_count;
    unsigned short material_flags; // of all in first
};

// An instance whose display list is drawn as lines at the end of a view, the farthest one first.
struct LateInstance {
    ModelDisplayList *display_list;
    Matrix34 matrix;
    Color color;
    unsigned char line_width;
    unsigned char in_view; // whether matrix has the view's matrix in it already
    float depth; // z as the camera sees it, so below 0 in front of it
};

struct ViewCamera;
struct WObject;
struct ModelPicture; // a square texture of 16 bit colors (152 bytes, made by RS_modelReflectionCreate)
struct ModelShade; // see shadow.h

// Something that is drawn with a ModelPicture. RS_modelPictureUse adds one.
struct ModelPictureUser {
    ModelInstance *instance;
    float distance; // from the camera
    float opacity; // goes down to 0 far away
    Sphere *sphere; // the instance's
    float radius;
    Matrix34 matrix;
    Vec3 place; // on the water; these four from RS_modelReflectionFindOnWater
    Vec3 direction;
    float place_radius;
    Vec3 mirrored_camera;
    unsigned char is_partly_under;
    unsigned char view;
    unsigned char unk_6e[0x70 - 0x6e];
};

extern "C" void RS_modelReflectionSetAnimState(ModelPicture *picture, AnimState *animation); // what it is of

// Two sets of pictures, each with its own size, made once for the level, and what uses them in this frame.
struct ModelPictures {
    unsigned int first_count;
    unsigned int first_used; // how many of them have a model in this frame
    ModelPicture *first[16];
    unsigned int second_count;
    unsigned int second_used;
    ModelPicture *second[32];
    unsigned int user_count;
    ModelPictureUser users[64];

    // One that isn't in use yet, set up for the instance, or 0.
    ModelPicture *RS_takePicture(ModelInstance *instance)
    {
        ModelPicture *picture = 0;

        if (first_used < first_count)
            picture = first[first_used++];
        if (!picture)
            if (second_used < second_count)
                picture = second[second_used++];
        if (picture)
            RS_modelReflectionSetAnimState(picture, &instance->animation);
        return picture;
    }
};

// In flags of a ModelShadeUser.
enum { SHADE_IS_SMALL = 1 }; // it gets one of the second set of shadows, in all views

// Something that is drawn with a ModelShade. RS_modelShadeUse adds one, or changes the one that the instance has already.
struct ModelShadeUser {
    ModelInstance *instance;
    Matrix34 matrix;
    int flags; // SHADE_IS_SMALL
    Sphere *sphere; // the instance's
    float radius;
    float distance; // what RS_shadowFindGround gives; the smallest one of the views
    Sphere ground; // the shade on the ground: its place and its size; the size is 0 if there is none
    unsigned char alpha[2]; // for each view, like ground_alpha
    unsigned char ground_alpha[2];
    unsigned char views_with_back; // a bit for each view, see ModelShade
    unsigned char views_with_blur;
    unsigned char unk_5a[0x5c - 0x5a];
};

struct ModelShades {
    unsigned int first_count;
    unsigned int first_used; // how many of them have a model in this frame
    ModelShade *first[32];
    unsigned int second_count;
    unsigned int second_used;
    ModelShade *second[144];
    unsigned int user_count;
    ModelShadeUser users[255];
};

// What was hit, in GroundHit::kind.
enum {
    HIT_KIND_OBJECT = 0, // see object_handle
    HIT_KIND_TILE = 1, // the ground of a tile map (tile_map.h)
    HIT_KIND_BUILDING = 2, // a building on it
    HIT_KIND_LANDSCAPE = 3, // the ground of the landscape (landscape.h)
    HIT_KIND_WATER = 4, // its water: pieces of debris sink there, and make splashes
    HIT_KIND_ROOM = 5 // a room (portals.h); hit_id is the Room, room_model its PropModel
};

// What a search for the ground finds: below something (RS_collideLine), or along a line (RS_groundRaycast, RS_collideRay).
struct GroundHit {
    Vec3 position;
    Vec3 position_2; // for something with a radius where its middle is then, else the same
    Vec3 normal;
    Vec3 normal_2; // for something with a radius the direction from position to position_2, else the same
    float fraction; // how far along the line, from 0 to 1
    float distance;
    float object_volume;
    float part_volume;
    unsigned char kind; // HIT_KIND_...
    unsigned char hit_part;
    int room_model;
    int object_handle; // or -1
    union {
        // What of it was hit. An object: the node of the part; a large asteroid: its number; a tree: HIT_TREE and its number; a room: the Room.
        int hit_id;
        unsigned char hit_id_byte; // 1: a tree (HIT_TREE); a player on foot takes no damage from it, and a light saber that is only held does not hurt it
    };
    Vec3 start; // of the line that has hit it, as OBJgeneric::RS_showHit uses these three
    Vec3 direction;
    float length;
    float radius; // of what has moved along it (RS_collideSweep)

    // For something that is hit at a place, or by a line.
    void RS_setPlace(const Vec3 &place, const Vec3 &new_normal, float new_fraction, float new_distance, int new_kind, int new_unk_41, int handle)
    {
        position_2 = place;
        position = position_2;
        normal_2 = new_normal;
        normal = normal_2;
        fraction = new_fraction;
        distance = new_distance;
        kind = new_kind;
        hit_part = new_unk_41;
        object_handle = handle;
        object_volume = 0.0f;
        part_volume = 0.0f;
        room_model = 0;
        hit_id = 0;
    }

    int RS_isTree() const { return hit_id_byte == 1; }
    R3Object *RS_getObject() const { return RS_handleToObject(object_handle); }
    const Vec3 &RS_getPosition() const { return position; }
    const Vec3 &RS_getNormal() const { return normal; }

    // For ground that is no object.
    void RS_setGround(const Vec3 &place, const Vec3 &up)
    {
        position_2 = place;
        position = position_2;
        normal_2 = up;
        normal = normal_2;
        fraction = 0.0f;
        distance = 0.0f;
        kind = 0;
        hit_part = 0;
        object_handle = -1;
        object_volume = 0.0f;
        part_volume = 0.0f;
        room_model = 0;
        hit_id = 0;
    }

    // Only where it is.
    void RS_setPlace(const Vec3 &place, const Vec3 &up, float new_fraction)
    {
        position_2 = place;
        position = position_2;
        fraction = new_fraction;
        normal_2 = up;
        normal = normal_2;
    }

    // The place and the normal one by one.
    void RS_setPlace(const Vec3 &place)
    {
        position_2 = place;
        position = position_2;
    }
    void RS_setNormal(const Vec3 &up)
    {
        normal_2 = up;
        normal = normal_2;
    }

    // For ground of any kind.
    void RS_setGround(const Vec3 &place, const Vec3 &up, float new_fraction, int new_kind, int new_unk_41, int handle)
    {
        position_2 = place;
        position = position_2;
        normal_2 = up;
        normal = normal_2;
        fraction = new_fraction;
        distance = 0.0f;
        kind = new_kind;
        hit_part = new_unk_41;
        object_handle = handle;
        object_volume = 0.0f;
        part_volume = 0.0f;
        room_model = 0;
        hit_id = 0;
    }

    // For something that explodes without hitting anything.
    void RS_setNoObject(const Vec3 &place)
    {
        position_2 = place;
        position = position_2;
        normal_2 = y_vector;
        normal = normal_2;
        fraction = 0.0f;
        distance = 0.0f;
        kind = 0;
        hit_part = 0;
        object_handle = -1;
        object_volume = 0.0f;
        part_volume = 0.0f;
        room_model = 0;
        hit_id = 0;
    }
};

// In the flags of a search.
enum {
    HIT_SHIELDS = 12, // either of these two bits: the shields between generators count (RS_rayHitsShieldCores)
    HIT_WANTS_SHAPE = 512 // last_hit_shape (tile_map.h) gets the shape that is hit
};

// Where a line enters a box.
struct BoxHit {
    float fraction; // how far along the line, from 0 to 1
    unsigned char unk_4[0x1c - 0x4];
    short side; // which one it is
    unsigned char unk_1e[0x20 - 0x1e];
};

// How lines are compared with what is there already.
enum {
    LINES_IN_FRONT = 3, // PASSES_IF_LESS_OR_EQUAL: the usual way
    LINES_ALWAYS = 7 // PASSES_ALWAYS
};

extern "C" {

// What a search along a line looks at. Most callers use 30.
enum {
    RAY_LANDSCAPE = 4, // the ground
    RAY_TREES = 8, // and the rooms (portals.h)
    RAY_WATER = 0x10, // of the landscape; the large asteroids count with it, too
    RAY_TILES = 4 | 8, // the tile maps
    RAY_BOXES = 0x200, // takes the boxes around the tiles and buildings instead of their models, and leaves the one that it hits in last_hit_shape
    RAY_STARTS_INSIDE = 0x4000, // also hits a tree or a box if it starts inside of it, no matter which way it goes
    RAY_USUAL = 2 | RAY_TILES | RAY_WATER // objects as well (RAY_OBJECTS): what most callers use
};

// Whether a line hits a box that is grown by a radius on all sides. low and high: two opposite corners.
int RS_rayHitsGrownBox(const Vec3 *start, const Vec3 *direction, float length, float radius, const Vec3 *low, const Vec3 *high, BoxHit *hit);
// Whether something with a radius that moves along a line hits a box, once RS_rayHitsGrownBox has found that it hits the grown box.
int RS_sweepHitsBox(const Vec3 *start, const Vec3 *direction, float length, float radius, const Vec3 *low, const Vec3 *high, const BoxHit *hit);
// Whether a line hits a ball, and where.
int RS_rayHitsSphere(GroundHit *hit, const Vec3 *start, const Vec3 *direction, float length, const Vec3 *center, float ball_radius, int flags);
int RS_sweepHitsSphere(GroundHit *hit, const Vec3 *start, const Vec3 *direction, float length, float radius, const Vec3 *center, float ball_radius, int flags); // the same for something with a radius

}

// Everything that a search hits right at its start, not only the first thing. With such a list set (RS_collideSetHitList) RS_collideSweep and
// RS_collideRay add to it what they find.
struct HitList {
    unsigned char marks[64]; // a stack: count at some earlier moments (RS_hitListMark and RS_hitListCountSinceMark)
    unsigned char mark_count;
    int max_count;
    GroundHit *hits;
    int count;

    HitList(GroundHit *hits, int max_count) : max_count(max_count), hits(hits) { RS_clear(); }
    void RS_clear() NAMED(HitList__RS_clear);
};

extern "C" {

// Looks for hits with this set of what counts until RS_hitListPop goes back to the last one: a stack. list: gets the hits that it finds; 0: none does.
void RS_hitListPush(GroundHit *hit, HitList *list);
void RS_hitListPop(GroundHit *hit);
// Adds a hit to the list of the search if it is right at the start of the line. Returns 0 if it is not, or if there is no list.
int RS_hitListAdd(GroundHit *unused_hit, const GroundHit *hit);
struct MiniInstance;
// Whether a line hits the model of a mini instance, and the same for something with a radius.
int RS_rayHitsMiniInstance(GroundHit *hit, const Vec3 *start, const Vec3 *direction, float length, const MiniInstance *model, int flags);
int RS_sweepHitsMiniInstance(GroundHit *hit, const Vec3 *start, const Vec3 *direction, float length, float radius, const MiniInstance *model, int flags);
// Whether something with a radius that moves along a line hits a box, and where, once RS_rayHitsGrownBox has found that it hits the grown box.
int RS_sweepFillBoxHit(GroundHit *hit, const Vec3 *start, const Vec3 *direction, float length, float radius, const Vec3 *low, const Vec3 *high, int flags,
    const BoxHit *box_hit);

}

// Whether something with a radius that moves along a line hits a box, and where.
inline int RS_hitsBox(GroundHit &hit, const Vec3 *start, const Vec3 *direction, float length, float radius, const Vec3 &low, const Vec3 &high)
{
    BoxHit box_hit;

    if (!RS_rayHitsGrownBox(start, direction, length, radius, &low, &high, &box_hit))
        return 0;
    return RS_sweepFillBoxHit(&hit, start, direction, length, radius, &low, &high, RAY_STARTS_INSIDE, &box_hit);
}

extern "C" float RS_vec3DistanceToLine(const Vec3 *place, const Vec3 *start, const Vec3 *line); // how far a place is from a line that has no end
extern "C" void RS_collideSetHitList(HitList *list); // the next search uses this list

// The block of memory that ModelManager::instances and generations are in.
struct ModelInstanceTable {
    ModelInstance *instances[MAX_MODEL_INSTANCES];
    unsigned int generations[MAX_MODEL_INSTANCES];
};

// Which places of an array are free: each place is in the list of the free ones or in the one of those in use. 0xffff: none.
struct Place {
    u16 previous;
    u16 next;
};

struct PlaceList {
    Place *places; // is storage
    u16 first_used;
    u16 last_used;
    u16 first_free;
    u16 last_free;
    u16 free_count;
    u16 count;
    Place storage[0]; // as many as count
};

struct ModelManager {
    Model models[MAX_MODELS];
    Model *first;
    Model *first_free;
    short free_count;
    unsigned char unk_960a[0x963c - 0x960a];
    ViewCamera *camera; // of the view that is drawn now
    unsigned char anim_views[3]; // View::anim_views
    float far_distance; // from the camera
    WObject *callback_object; // an object that gets the callbacks instead, or 0
    int callback_value;
    ModelInstance **instances;
    unsigned int *generations; // how often each place in instances was given to another one
    PlaceList *free_places;
    int instance_count;
    ModelShades *shades;
    ModelPictures *pictures; // or 0
};

struct ModelInstance;

// Something that other code adds to the drawing of models (RS_modelExtensionAdd adds one).
typedef void *(*ModelCreate)(Model *model); // the result goes to Model::extensions
typedef void (*ModelDestroy)(void *model_data);
typedef void *(*ModelCreateInstance)(void *model_data, ModelInstance *instance); // the result goes to ModelInstance::extensions
typedef void (*ModelDestroyInstance)(void *model_data, void *instance_data, ModelInstance *instance);
typedef bool (*ModelBeforeDraw)(void *model_data, void *instance_data, ModelInstance *instance, Matrix34 matrix, int unk_r7, void *unk_r8); // returns whether to draw it
typedef void (*ModelDraw)(void *model_data, void *instance_data, ModelInstance *instance, Matrix34 matrix, int unk_r7, void *unk_r8);

struct ModelExtension {
    ModelCreate create;
    ModelDestroy destroy;
    ModelCreateInstance create_instance;
    ModelDestroyInstance destroy_instance;
    ModelBeforeDraw before_draw;
    ModelDraw draw;
};

extern "C" {

// Makes an instance of the model with this name, see INSTANCE_...; 0 if it can't. names: may be 0.
unsigned int RS_modelInstanceCreate(const char *name, int track_count, int flags, ModelNameEntry *names);
float RS_modelInstanceSetDetailBias(int model_handle, float bias); // sets AnimState::detail_bias; returns the old one
void RS_modelInstanceMakeImpostor(int model_handle); // makes what its instance keeps in impostor
extern ModelNameEntry target_display_model_names[]; // the names for the model of the targeting displays
extern const ModelNameEntry rebel_pilot_node_names[1]; // for a pilot of the rebels (unk_124 of R3Object): no names
int RS_modelExtensionAdd(ModelCreate create, ModelDestroy destroy, ModelCreateInstance create_instance, ModelDestroyInstance destroy_instance,
    ModelBeforeDraw before_draw, ModelDraw draw); // adds a model extension; returns its place, or -1 if all are taken
bool RS_pointInBox(const Vec3 *place, const BoundingBox *box); // whether the place is in the box
// Sets ModelInstance::counter_scale, which RS_modelInstanceDraw gives to RS_mtxShrinkNearCamera: how many times as big the instance is drawn where the view
// ends. It shrinks towards the camera, where it has its own size. 0: it always has that. A mini instance has none.
void RS_modelInstanceSetCounterScale(int model_handle, float scale);
void RS_modelInstanceChangeFlags(int model_handle, int set, int clear); // sets and clears flags of an instance
// Draws an instance's display list as lines in its color. in_view: matrix has the view's matrix in it. late: at the end of the view.
void RS_modelInstanceDrawWireframe(int model_handle, Matrix34 matrix, int line_width, int in_view, int late);
void RS_modelInstanceSetRgb(int model_handle, unsigned char red, unsigned char green, unsigned char blue); // sets its color, but not its opacity
void RS_modelInstanceUseDisplayList(int model_handle); // gives an instance the display list of its model
Material *RS_modelInstanceFindMaterial(int model_handle, const char *name); // finds a material of an instance by its name
int RS_modelNamedNode(int model_handle, int part);
int RS_modelInstanceFindName(int model_handle, const char *name); // finds a part by its name; -1 if there is none
Matrix34 *RS_modelInstanceGetNodeMatrix(int model_handle, int node, Matrix34 *result);
// The animation of a model instance. They return whether there is such an instance.
int RS_modelInstancePrepareClip(int model_handle, AnimClip *clip, AnimRange *range); // makes a range play all of a clip, and gets the clip ready
int RS_modelInstanceGetClipRange(int model_handle, AnimClip *clip, AnimRange *range); // the same for a clip that is ready
int RS_modelInstanceGetClipVelocity(int model_handle, AnimClip *clip, Vec3 *velocity, float scale); // how fast a clip moves the model
int RS_modelInstanceStartClip(int model_handle, AnimRange *range, int track); // starts it on a track
int RS_modelInstanceSetTrackWeight(int model_handle, int track, float weight); // sets how much a track counts
int RS_modelInstanceSetTrackNodeWeights(int model_handle, float *weights, int has_inverse_weights, int track); // which parts it moves: see RS_animSetTrackPartWeights
int RS_modelInstanceSetTrackOrder(int model_handle, unsigned char *track_order); // the order in which its tracks are mixed
int RS_modelInstanceFindNode(int *index, int model_handle, const char *name, int group); // finds a named node; returns whether it exists
void RS_modelInstanceSetPartVector(int model_handle, int part, const Vec3 *value, int track); // the value of a part, as RS_modelInstanceSetPartValue
void RS_modelInstanceClearShadow(int model_handle); // clears shade and shadow_flags of an instance
void RS_modelInstanceSetShadowFlags(int model_handle, int flags); // sets shadow_flags of an instance
void RS_modelInstanceSetFlags(int model_handle, int flags); // sets flags of an instance
int RS_modelNodeSearchStart(ModelNodeSearch *result, int model_handle, int group); // starts a search; returns whether there is a node
int RS_modelNodeSearchNext(ModelNodeSearch *result); // goes on; returns whether there is another node

extern ModelManager model_manager;
MaterialList *RS_modelGetMaterials(const char *name); // the materials of the model with this name, or 0
extern Matrix34 shrunk_model_matrix; // what RS_mtxShrinkNearCamera makes for the instance that is drawn
extern ModelExtension model_extensions[MAX_MODEL_EXTENSIONS];
extern const char *const node_group_names[NODE_GROUPS];
extern const char *shape_names[MODEL_SHAPES]; // the names of the shapes
extern LateInstance late_wireframes[MAX_LATE_INSTANCES];
extern unsigned int late_wireframe_count; // how many of them
extern unsigned char draws_wireframes_at_once; // whether they are drawn at once instead
extern MiniInstanceQueue mini_queue;
extern int has_mini_queue; // whether there is a queue

float RS_animGetTrackValue(AnimState *animation, unsigned char track, int offset);
void RS_animSetTrackValue(AnimState *animation, unsigned char track, int offset, float value);
void RS_animSetTrackVector(AnimState *animation, unsigned char track, int offset, const Vec3 *value);
void RS_animStartTrack(AnimState *animation, unsigned char track, AnimClip *clip, float weight, float *values);
void RS_animSetTrackToRest(AnimState *animation, unsigned char track); // gives a track the model's own values
float *RS_animSetTrackPartWeights(AnimState *animation, unsigned char track, float *weights, int has_inverse_weights);
int RS_animGetUsedTracks(AnimState *animation); // gives its used_tracks
AnimNode *RS_animGetTrackNodes(AnimState *animation, unsigned char track); // gives the nodes of a track
int RS_animGetPartWeightsSize(AnimState *animation); // how many bytes the weights of all joints and nodes take, for RS_animSetTrackPartWeights
void RS_animCurveStart(AnimCurveState *state, const AnimCurve *curve); // to the start of a curve
void RS_animClipPrepare(AnimClip *clip, float *first_frame, float *last_frame);
void RS_animStopTrack(AnimState *animation, unsigned char track);
void RS_animSetTrackWeight(AnimState *animation, unsigned char track, float weight);
void RS_animUpdateTrack(AnimState *animation, unsigned char track, float unk_f1);
void RS_animSetTrackOrder(AnimState *animation, unsigned char *track_order);
void RS_animUpdateNodeMatrices(AnimState *animation);
ModelExtra *RS_impostorCreate(AnimState *animation, Model *model);
void RS_impostorInitMini(ModelExtra *extra, MiniInstance *instance, const char *name); // makes the one of a mini instance, in memory that exists already
int RS_impostorGetSize(); // the size of a ModelExtra with all its views
void RS_impostorFree(ModelExtra *extra);
Material *RS_materialFindByName(MaterialList *materials, const char *name);
ModelDisplayList *RS_wireframeCreate(ModelShapes *shapes, Model *model);
void RS_wireframeFree(ModelDisplayList *display_list);
Matrix34 *RS_modelNodesGetMatrix(ModelNodes *nodes, int node, int *bone); // for a node that stands still: its place from the bone that it hangs on, and that bone
int RS_modelFindNamedNode(NamedNode *result, NamedNodes *nodes, const char *group, const char *name); // returns whether it exists
BoundingBox *RS_miniInstanceGetBox(MiniInstance *instance);
BoundingBox *RS_animGetBox(AnimState *animation);
// The matrix of one of the model's parts, or of the whole for part 0, with the transform applied. The result must be another matrix.
Matrix34 *RS_animGetPartMatrix(AnimState *animation, Matrix34 result, Matrix34 transform, int part);
Matrix34 *RS_mtxRemoveScale(Matrix34 result, Matrix34 matrix); // without the scale; both may be the same
void RS_transformFromMtx(Transform *result, Matrix34 matrix);
void RS_modelInstanceGetPartMatrix(Matrix34 result, int model_handle, Matrix34 transform, int part); // like RS_modelGetNodeMatrix, for effects at a part
int RS_modelInstanceExists(int model); // whether there is such a model instance
// The matrix of a transform whose three axes get another length each.
Matrix34 *RS_mtxFromTransformScaledXyz(const Transform *transform, Matrix34 result, const Vec3 *scale);
Matrix34 *Mtx43ToMtxScaled(const Transform *transform, Matrix34 result); // returns result
Matrix34 *RS_mtxFromTransformScaled(const Vec3 axes[4], Matrix34 result, float scale); // the same, but the axes are multiplied by this scale. axes: with the position as the last one
void RS_modelGetNodePosition(Vec3 *position, int model, const Transform *transform, int node); // where a node is in the world
void RS_modelGetNodeMatrix(Matrix34 result, int model_handle, Matrix34 transform, int part); // the matrix of a part, by its place in Model::parts
MaterialList *RS_modelInstanceGetMaterials(int model_handle); // of an instance's model
int RS_modelInstanceGetParts(int model_handle, ModelParts *result); // returns whether the model exists
int RS_modelInstanceHasPart(int model_handle, int part);
// Draws a model instance, if it is in view.
MiniInstance *RS_miniInstanceGet(int model_handle); // the mini instance that this number stands for, or 0: for 0 and odd numbers
MiniInstance *RS_miniInstanceCreate(const char *name, int material_flags); // makes one of a model, which is loaded if need be
void RS_modelInstanceDrawAt(int model_handle, int mode, Matrix34 matrix, const Vec3 *position, int flags); // draws it, with a matrix for its directions and a separate position
void RS_miniQueueFindKinds(MiniInstanceKinds *result, MiniInstance *instance); // finds the kinds of its parts, and tells the queue about new ones
void RS_modelInstanceCastShadow(int model_handle, Matrix34 matrix, float scale); // draws its shadow in this frame, probably
void RS_modelInstanceAddReflection(int model_handle, Matrix34 matrix); // uses its ModelPicture, if it is near enough
const Sphere *RS_modelShadeGetCurrentGround(); // these two: what RS_modelShadeSetCurrent has set last
ModelShade *RS_modelShadeGetCurrent();
void RS_modelInstanceGetLocalSphere(int model_handle, Sphere *result); // the sphere around it, without the object's transform
void RS_modelInstanceDraw(int model_handle, int mode, void *user, Matrix34 matrix, int flags, float unlit_part, int anim_view);
void *RS_memCopy(void *destination, const void *source, unsigned int size); // memcpy; its result is no use, see there
int RS_modelNextNamedNode(NamedNodeSearch *search); // finds the next one
int fn_8003D4C8(const char *a, const char *b); // strcmp
char *RS_gsysStrstrNoCase(const char *text, const char *part); // where part is in text, or 0; capital letters count as small ones
void RS_modelShadesStartFrame(void);
ModelPictures *RS_modelPicturesCreate(unsigned int first_count, unsigned short first_size, unsigned int second_count, unsigned short second_size);
void RS_modelPicturesStartFrame(ModelPictures *pictures);
void RS_modelPicturesDestroy(ModelPictures *pictures);
ModelShades *RS_modelShadesCreate(unsigned int first_count, unsigned short first_size, unsigned int second_count, unsigned short second_size, bool falls_behind_middle);
void RS_modelShadesDestroy(ModelShades *shades);
ModelPicture *RS_modelReflectionCreate(unsigned short size, AnimState *animation);
ModelShade *RS_modelShadeCreate(unsigned short size, AnimState *animation, int falls_behind_middle); // makes one
void RS_modelShadeSetModel(ModelShade *shade, AnimState *animation); // sets which model it is of
extern unsigned char anim_dirty_id_count; // how many of those bits are given out
void RS_animDirtyIdsFreeAll(); // forgets them all
int RS_animDirtyIdAllocate(const char *name); // the number of a new bit for AnimState::changes; it does not use the name
void RS_miniQueueCreate(unsigned int parts, unsigned int instances); // makes the queue of mini instances
void RS_miniQueueDestroy();
void RS_modelReflectionFree(ModelPicture *picture);
void RS_modelShadeFree(ModelShade *shade);
int RS_modelRemoveIfUnused(Model *model, int restore_file); // frees it; returns whether it did
int RS_miniInstanceFirstPart(MiniInstance *instance, MiniInstancePart *result, int second); // the first part, of the second meshes or not; returns whether it exists
int RS_miniInstanceNextPart(MiniInstance *instance, MiniInstancePart *result, const MiniInstancePart *part); // the next one
int RS_miniInstancePartsMatch(const MiniInstancePart *a, const MiniInstancePart *b); // returns whether they look the same
int RS_debugPrint(const char *format, ...); // prints a message
int RS_debugTextPrint(const char *format, ...); // does nothing, and returns 0
int RS_debugTextPrintAt(const Vec3 *position, int unk_r4, const char *format, ...); // does nothing
const char *RS_modelInstanceGetName(int model_handle); // the name of an object's model
bool RS_modelIsLoaded(const char *name); // whether a model with this name is loaded
// These turn the offsets in the parts of a model's file into addresses.
int RS_modelNodesOffsetsToAddresses(ModelNodeData *file, ModelNodes *nodes, int *node_count, int *other_count); // returns the size of ModelInstance::unk_280, probably
int RS_modelMeshesOffsetsToAddresses(ModelMeshData *file, ModelMeshes *meshes, const ModelMeshes *other); // other: the model that it shares vertices with, or 0. Returns how much
    // memory an instance needs for its vertices
void RS_materialsInitTextures(MaterialList *materials, const char *model_name); // makes all their textures ready for drawing
void RS_modelShapesOffsetsToAddresses(ModelShapes *shapes);
ModelShapes *RS_modelInstanceGetShapes(int model_handle, ModelShapeIndices **indices); // the shapes of a model instance, and which of them to use for what
void *RS_shapeFindVolume(ModelShapeNode *node, int type); // the first volume of a type, without the start of the ModelVolume; or 0
void RS_modelFindShapes(Model *model); // finds its shapes and its sphere
void RS_modelExtensionsLoad(Model *model); // tells the extensions about it
int RS_gsysStrncmpNoCase(const char *a, const char *b, int size); // 0 if they are the same; small and capital letters count as the same
void RS_materialChangeFlags(Material *material, int set_flags, int clear_flags);
void RS_materialSetMovieBrightness(Material *material, float opacity); // sets movie_brightness, from 0 to 1
void RS_miniInstanceInit(MiniInstance *instance, ModelNodes *nodes, ModelMeshes *meshes, MaterialList *materials);
ModelMeshes *RS_modelGetMeshes(const char *name); // of the model with this name
int RS_animHasMeshes(const AnimState *animation); // whether it has anything to draw
Sphere *RS_animGetSphere(AnimState *animation);
Sphere *RS_meshesGetSphere(ModelMeshes *meshes);
OrientedBox *RS_meshesGetTurnedBox(ModelMeshes *meshes); // the box around them
void RS_modelExtensionsFree(Model *model);
void RS_materialsUnlinkTextures(MaterialList *materials); // frees what the materials use
// These three turn the addresses in a part of a model's file into offsets again.
void RS_modelShapesAddressesToOffsets(ModelShapes *shapes);
void RS_modelMeshesAddressesToOffsets(ModelMeshData *file, ModelMeshes *meshes);
void RS_modelNodesAddressesToOffsets(ModelNodeData *file);
void RS_modelShapeNodeOffsetsToAddresses(ModelShapeNode *node, ModelShapes *file); // RS_modelShapesOffsetsToAddresses for a node and all below it
void RS_modelShapeNodeAddressesToOffsets(ModelShapeNode *node, ModelShapes *file); // the same for RS_modelShapesAddressesToOffsets
PlaceList *RS_placeListCreate(int count); // makes a list of free places
void RS_placeListDestroy(PlaceList *list); // frees its memory
void RS_placeListClear(PlaceList *list); // makes all places free
int RS_modelExtensionsClear();
void RS_meshDrawStartFrame(void);
// Sets what is called for each node: 1 or 0 for unk_r5.
void RS_animSetNodeCallback(AnimState *animation, AnimNodeCallback callback, int unk_r5, void *context);
void RS_animSetJointCallback(AnimState *animation, AnimNodeCallback callback, int unk_r5, void *context);
// Those for ModelInstance::node_callbacks.
int RS_modelInstanceBeforeNode(Matrix34 matrix, int node, Matrix34 *parent, void *instance);
int RS_modelInstanceAfterNode(Matrix34 matrix, int node, Matrix34 *parent, void *instance);
int RS_modelInstanceBeforeJoint(Matrix34 matrix, int node, Matrix34 *parent, void *instance);
int RS_modelInstanceAfterJoint(Matrix34 matrix, int node, Matrix34 *parent, void *instance);
float RS_miniInstanceGetRadius(MiniInstance *instance); // the radius of its sphere
int RS_impostorAdd(ModelExtra *extra, ModelShade *shade, Matrix34 matrix, Sphere *sphere, float radius, float unlit_part, unsigned char alpha); // returns whether to draw the model itself as well
void RS_preImpostorPoolReleaseTexture(ModelExtraView *view); // gives its texture back
bool RS_instanceExtensionsAskDraw(ModelInstance *instance, Matrix34 matrix, int mode, void *user);
void RS_instanceExtensionsDraw(ModelInstance *instance, Matrix34 matrix, int mode, void *user);
int RS_modelInstanceIsInView(int model_handle, Matrix34 matrix); // returns whether it is in the view that is drawn now
// The distance of a sphere from the camera, as a part of the largest one for a shade on the ground: less than 1 if it has such
// a shade. size: the size of the shade.
void RS_modelInstanceGetPartTransform(Transform *result, int model_handle, Matrix34 transform, int part); // where a part is in the world, not moving
#define MODEL_DRAW_BEST 0x100000 // draws it with all of its details, however far away it is.
void RS_miniInstanceSetupMaterial(MiniInstance *instance, int flags); // sets up the material of its first part, to draw something else with it; flags: 0 for the flat tiles
void RS_miniInstanceSetBatchMaterial(MiniInstance *instance, int draw_flags); // does that; draw_flags: unk_r7 of RS_materialSetupDraw
void RS_volumetricShadowsAddMini(MiniInstance *instance, Matrix34 matrix, float length); // notes its volumetric shadow for this frame
int RS_miniInstanceIsOneBatch(MiniInstance *instance); // whether a mini instance is only one batch that nothing is seen through; 0 for any other model instance
void RS_modelInstanceDrawShadowOn(int model_handle, Matrix34 matrix, const Sphere *sphere, int flags, int own_shade, int is_second); // draws a model with a sphere of the caller's
void RS_miniQueueClear(); // makes the lists of the queue of mini instances empty
// Add a mini instance to the queue. second: whether to draw the second meshes. brightness: 0 for tiles whose lights are out.
// sphere: for the lights, in the axes of the camera, or 0; a radius that is not above 0 means only the lights that shine everywhere.
void RS_miniQueueAdd(const MiniInstanceKinds *kinds, MiniInstance *instance, Matrix34 matrix, int second, unsigned char raises_textures,
    unsigned char brightness, const Sphere *sphere, float normal_scale);
void RS_miniQueueAddFaded(const MiniInstanceKinds *kinds, MiniInstance *instance, Matrix34 matrix, int second, unsigned char alpha,
    unsigned char depth_function, unsigned char brightness, const Sphere *sphere, float normal_scale);
void RS_miniQueueDraw(float emboss_scale); // draws the first lists of the queue
void RS_miniQueueDrawFaded(float emboss_scale); // draws the second ones
void RS_depthStateSetBlendedWritesDepth(int writes_depth); // whether what is blended also writes its depth
int RS_modelInstanceFindLocator(int model_handle, const char *name); // the node of a model instance that has this name
int RS_modelInstanceGetVisibleViews(int model_handle); // visible_views of its model instance
float RS_shadowFindGround(const Sphere *sphere, float radius, GroundHit *ground, float *size, unsigned char *alpha);
void RS_modelShadeUse(ModelInstance *instance, Matrix34 matrix, int flags, Sphere *sphere, float distance, float radius,
    const Vec3 *ground, float ground_size, int ground_alpha, int alpha, int has_back, int is_blurred);
void RS_modelPictureUse(ModelInstance *instance, Matrix34 matrix, Sphere *sphere, float radius, const Vec3 *place, float place_radius,
    const Vec3 *direction, int is_partly_under, float opacity, float distance, const Vec3 *mirrored_camera);
float RS_mtxShrinkNearCamera(Matrix34 result, Matrix34 matrix, const Vec3 *position, float near_scale);
void RS_miniInstanceDraw(MiniInstance *instance, Matrix34 matrix, int is_second, int flags, int detail, Sphere *sphere);
int RS_modelStartNodeSearch(NamedNodeSearch *search, NamedNodes *nodes, const char *group); // finds the first one
int RS_stringCompareNoCase(const char *a, const char *b); // 0 if they are the same; small and capital letters count as the same
OrientedBox *RS_miniInstanceGetTurnedBox(MiniInstance *instance);
// Find where a line first hits a whole model and a mini instance. length: how long the line is; *hit_length becomes how far away the hit is, and *normal is in the world, not
// scaled to length 1. direction has length 1. Return whether something was hit, or 0 at once if the processor moves the vertices with the nodes.
int RS_rayHitsAnimTriangles(AnimState *animation, float *hit_length, Vec3 *normal, Matrix34 matrix, const Vec3 *start, const Vec3 *direction, float length);
int RS_rayHitsMiniTriangles(MiniInstance *instance, float *hit_length, Vec3 *normal, Matrix34 matrix, const Vec3 *start, const Vec3 *direction, float length);
OrientedBox *RS_animGetTurnedBox(AnimState *animation);
Sphere *RS_miniInstanceGetLocalSphere(MiniInstance *instance);
// A camera that is part of a model.
struct ModelCamera {
    Matrix34 *matrix; // of its node, or 0
    float angle; // of what it shows, probably from the top to the bottom
    float near_distance;
    float far_distance;
    float unk_10; // AnimCamera::unk_4
    float aspect; // the width of its film by the height
    float focus_distance; // for the depth of field
};

void RS_animGetCamera(AnimState *animation, int track, ModelCamera *result, int camera); // how one of a model's cameras is now
// The box around a model instance or a mini instance: a matrix with its center and directions, and half its size.
void RS_modelInstanceGetTurnedBox(int model_handle, Matrix34 result, Vec3 *half_size);
int RS_modelInstanceGetParentNodes(unsigned short *result, int max_count, int model_handle, int node, int reversed); // lists a node and the ones that it hangs on; returns how many
Sphere *RS_miniInstanceGetSphere(int mini_instance); // copies its sphere to own_sphere, and returns that. The caller may change it
MiniInstance *RS_modelInstanceAsMini(int model_handle); // 0 if it is not a mini instance
AnimState *RS_modelInstanceGetAnimation(int model_handle); // of a model instance
const unsigned char *RS_animGetTrackValues(const AnimState *animation, int track); // the values that the animation of a track has now
int RS_animGetCameraNode(AnimState *animation, int camera); // the node that one of the model's cameras hangs on, from 1; 0: none
int RS_animFindFirstJoint(AnimState *animation); // the first node with 0x4000, from 1; 0: none
int RS_animGetParentNodes(AnimState *animation, unsigned short *result, int *count, int node); // the nodes above a node
void RS_modelInstanceDropDisplayList(int model_handle);
bool RS_modelCanBeMini(ModelNodes *nodes, ModelMeshes *meshes); // whether the model is simple enough for a MiniInstance
int RS_modelHasExtensionData(Model *model); // whether an extension uses it
void RS_modelSetNodeNames(Model *model, ModelNameEntry *names);
void RS_instanceExtensionsLoad(ModelInstance *instance);
unsigned int RS_placeListTake(PlaceList *list); // takes a free place; 0xffff: there is none
void RS_animInit(AnimState *animation, float *values, Matrix34 *node_matrices, void *node_flags, ModelNodes *nodes);
void RS_animSetMeshes(AnimState *animation, ModelMeshes *meshes, void *memory, MaterialList *materials); // memory: for its mixed_matrices and moved_vertices, or 0
void RS_instanceExtensionsFree(ModelInstance *instance);
void RS_depthStateSetCompare(int compare); // how everything that is drawn with a material compares the depth: LINES_...
// Draws lines. in_view: whether matrix has the view's matrix in it already.
void RS_wireframeDraw(ModelDisplayList *display_list, Matrix34 matrix, const Color *color, int line_width, int in_view);
// For the parts of mini instances: the state that all share, one kind's material, and one part with it.
void RS_miniPartsStartDraw();
void RS_miniPartsSetupMaterial(const MiniInstancePart *kind, int is_transparent, int is_second);
void RS_miniPartDraw(const MiniInstancePart *part, Matrix34 matrix, int alpha, int depth_function, unsigned int brightness, int scale);
int RS_materialsLookAlike(const Material *a, const Material *b); // returns whether they look the same
// A model in the water: what it is of, where it is, and its alpha.
void RS_modelReflectionDrawPicture(ModelPicture *picture, Matrix34 matrix, Sphere *sphere, float radius, const Vec3 *direction, int is_partly_under,
    const Vec3 *mirrored_camera, int view);
void RS_modelReflectionAdd(ModelPicture *picture, const Vec3 *place, float radius, float opacity, int alpha, int view);
float RS_modelReflectionFindOnWater(const Sphere *sphere, Vec3 *place, float *place_radius, Vec3 *direction, int *is_partly_under, Vec3 *mirrored_camera, float radius);
void RS_placeListGiveBack(PlaceList *list, int place); // makes a place free
Sphere *RS_modelInstanceGetSphere(Matrix34 matrix, ModelInstance *instance, Sphere *result); // result may be 0
void RS_modelInstanceGetBox(int model_handle, BoundingBox *result); // gets the size of a model
float RS_boxDistanceToCamera(Matrix34 matrix, const BoundingBox *box); // from the camera to the nearest of 13 points: the corners of the box and some between them
// 1 up to this distance between the camera and the box, see above; then it rises, over the range that follows, to 1 + increase.
float RS_boxDistanceFactor(Matrix34 matrix, float distance, float range, float increase, const BoundingBox *box);
int RS_modelGetDetailFlags(float distance, float radius);
// Draws it.
void RS_animDraw(AnimState *animation, Matrix34 matrix, int is_second, float distance, int flags, int shade, int detail, float unlit_part,
    unsigned char view, Sphere *sphere, Sphere *wanted); // shade: the address of a ModelShade, or 0; ModelInstance::shade. wanted: see MESH_IN_SPHERE
unsigned int RS_memGetSize(void *block); // the size of an allocated block

}

inline Model *RS_findModel(const char *name)
{
    for (Model *model = model_manager.first; model; model = model->next)
        if (RS_gsysStrncmpNoCase(name, model->name, sizeof(model->name)) == 0)
            return model;
    return 0;
}

// The flags are set for all of the model's materials.
inline MiniInstance *RS_newMiniInstance(Model *model, int material_flags)
{
    MiniInstance *mini = (MiniInstance *)RS_memAlloc(sizeof(MiniInstance), 0);

    if (mini) {
        mini->shapes = model->shapes;
        mini->named_nodes = model->named_nodes;
        mini->meshes = model->meshes;
        mini->model = model;
        RS_memCopy(&mini->shape_indices, &model->shape_indices, sizeof(ModelShapeIndices));
        if (material_flags)
            for (unsigned int i = 0; i < model->materials->count; i++)
                RS_materialChangeFlags(&model->materials->materials[i], material_flags, 0);
        RS_miniInstanceInit(mini, &model->nodes, &mini->meshes, model->materials);
        mini->sphere = RS_meshesGetSphere(&mini->meshes);
    }
    return mini;
}

// A handle is an instance's place and generation, and an odd number. Returns 0 if the instance is gone.
inline ModelInstance *RS_modelInstance(unsigned int handle)
{
    if (!handle || (handle & 1) == 0)
        return 0;

    unsigned int index = handle >> 1 & 0x3ff;

    if (model_manager.generations[index] != handle >> 11)
        return 0;
    return model_manager.instances[index];
}

extern "C" float RS_steppedWave(float time, float frequency);

#endif
