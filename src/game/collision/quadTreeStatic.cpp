// The class QuadTreeStatic.

class type_info;
#pragma implementation "QuadTreeStatic"
#pragma implementation "Tree"

#include "collision/quad_tree.h"
#include "objects/object_table.h"

#define MIN_BRANCH_SIZE 1024.0f
#define MAX_LEAF_ITEMS 3

// The middle of one of the four squares that a square is divided into. half: half the edge of the small one. Its height is not set.
#define SET_CHILD_MIDDLE(child_middle, middle, child, half) \
    if (child == 0) { \
        (child_middle).u.values[0] = (middle).u.values[0] + half; \
        (child_middle).u.values[2] = (middle).u.values[2] + half; \
    } else if (child == 1) { \
        (child_middle).u.values[0] = (middle).u.values[0] + half; \
        (child_middle).u.values[2] = (middle).u.values[2] - half; \
    } else if (child == 2) { \
        (child_middle).u.values[0] = (middle).u.values[0] - half; \
        (child_middle).u.values[2] = (middle).u.values[2] + half; \
    } else { \
        (child_middle).u.values[0] = (middle).u.values[0] - half; \
        (child_middle).u.values[2] = (middle).u.values[2] - half; \
    }

// Whether something reaches into a square; heights do not matter.
#define REACHES_INTO(position, radius, middle, half) \
    ((position)->u.values[0] + (radius) >= (middle).u.values[0] - (half) && (position)->u.values[0] - (radius) <= (middle).u.values[0] + (half) \
        && (position)->u.values[2] + (radius) >= (middle).u.values[2] - (half) && (position)->u.values[2] - (radius) <= (middle).u.values[2] + (half))

#define TREE_SIZE 32768.0f // from the middle of the world to the edge of the tree

// Puts an item into a node of a tree of squares: into a leaf, or into all children of a branch that it reaches into. A leaf with too many items becomes a branch,
// unless its square is small already.
void QuadTreeStatic::RS_insert(unsigned short item, const Vec3 *position, float radius, QuadTreeNode **node, float size, Vec3 middle)
{
    int i;

    if (!(*node)->is_branch) {
        QuadTreeLeaf *leaf = static_cast<QuadTreeLeaf *>(*node);

        if (size < MIN_BRANCH_SIZE || leaf->item_count <= MAX_LEAF_ITEMS) {
            unsigned short *new_items = (unsigned short *)RS_memAlloc((leaf->item_count + 1) * sizeof(*new_items), 0);

            for (i = 0; i < leaf->item_count; i++)
                new_items[i] = leaf->items[i];
            new_items[i] = item;
            if (leaf->items)
                RS_freeItems(leaf->items);
            leaf->item_count++;
            leaf->items = new_items;
        } else {
            float half = size * 0.5f;
            QuadTreeBranch *branch = RS_newBranch();

            for (i = 0; i <= 3; i++) {
                Vec3 child_middle;

                SET_CHILD_MIDDLE(child_middle, middle, i, half);
                branch->children[i] = RS_newLeaf();
                for (int j = 0; j < leaf->item_count; j++) {
                    float item_radius = RS_getRadius(leaf->items[j]);
                    const Vec3 *item_position = RS_getPosition(leaf->items[j]);

                    if (REACHES_INTO(item_position, item_radius, child_middle, half))
                        RS_insert(leaf->items[j], item_position, item_radius, &branch->children[i], half, child_middle);
                }
            }
            RS_freeNode(leaf);
            *node = branch;
            RS_insert(item, position, radius, node, size, middle);
        }
    } else {
        QuadTreeBranch *branch = static_cast<QuadTreeBranch *>(*node);
        float half = size * 0.5f;

        for (i = 0; i <= 3; i++) {
            Vec3 child_middle;

            SET_CHILD_MIDDLE(child_middle, middle, i, half);
            if (REACHES_INTO(position, radius, child_middle, half))
                RS_insert(item, position, radius, &branch->children[i], half, child_middle);
        }
    }
}

// Moves the nodes and the items of a tree of squares next to each other.
void QuadTreeStatic::RS_pack()
{
    int branch_count = 0;
    int new_leaf_count = 0;

    RS_count(&branch_count, &new_leaf_count, root);
    leaf_count = new_leaf_count;
    branches = (QuadTreeBranch *)RS_memAlloc(branch_count * sizeof(*branches), 0);
    leaves = (QuadTreeLeaf *)RS_memAlloc(new_leaf_count * sizeof(*leaves), 0);

    int next_branch = 0;
    int next_leaf = 0;

    RS_move(&next_branch, &next_leaf, &root);

    int i;
    int item_count = 0;

    for (i = 0; i < new_leaf_count; i++)
        item_count += leaves[i].item_count;
    items = (unsigned short *)RS_memAlloc(item_count * sizeof(*items), 0);

    item_count = 0;
    for (i = 0; i < new_leaf_count; i++) {
        if (leaves[i].item_count) {
            for (int j = 0; j < leaves[i].item_count; j++)
                items[item_count + j] = leaves[i].items[j];
            RS_memFree(leaves[i].items);
            leaves[i].items = &items[item_count];
            item_count += leaves[i].item_count;
        }
    }
}

void QuadTreeStatic::RS_init()
{
    root = RS_newLeaf();
    branches = 0;
    leaves = 0;
    items = 0;
}

// Frees the memory of a tree of squares, whether it is packed or not.
void QuadTreeStatic::RS_free()
{
    if (!items && leaves) {
        for (int i = 0; i < leaf_count; i++) {
            if (leaves[i].items)
                RS_memFree(leaves[i].items);
        }
    }
    if (items)
        RS_memFree(items);
    if (branches)
        RS_memFree(branches);
    else
        RS_memFree(root);
    if (leaves && leaves != root)
        RS_memFree(leaves);
}

QuadTreeLeaf *QuadTreeStatic::RS_newLeaf()
{
    QuadTreeLeaf *leaf = (QuadTreeLeaf *)RS_memAlloc(sizeof(QuadTreeLeaf), 0);

    leaf->is_branch = 0;
    leaf->item_count = 0;
    leaf->items = 0;
    return leaf;
}

QuadTreeBranch *QuadTreeStatic::RS_newBranch()
{
    QuadTreeBranch *branch = (QuadTreeBranch *)RS_memAlloc(sizeof(QuadTreeBranch), 0);

    branch->is_branch = 1;
    branch->children[0] = 0;
    branch->children[1] = 0;
    branch->children[2] = 0;
    branch->children[3] = 0;
    return branch;
}

// Frees a node of a tree of squares, and all below it.
void QuadTreeStatic::RS_freeNode(QuadTreeNode *node)
{
    if (!node->is_branch) {
        QuadTreeLeaf *leaf = static_cast<QuadTreeLeaf *>(node);

        if (!items)
            RS_memFree(leaf->items);
        RS_memFree(leaf);
    } else {
        QuadTreeBranch *branch = static_cast<QuadTreeBranch *>(node);

        for (int i = 0; i <= 3; i++)
            RS_freeNode(branch->children[i]);
        RS_memFree(branch);
    }
}

void QuadTreeStatic::RS_freeItems(unsigned short *old_items)
{
    RS_memFree(old_items);
}

// Adds an item to a tree of squares.
void QuadTreeStatic::RS_add(unsigned short item)
{
    Vec3 middle;

    middle.u.values[0] = 0.0f;
    middle.u.values[1] = 0.0f;
    middle.u.values[2] = 0.0f;
    RS_insert(item, RS_getPosition(item), RS_getRadius(item), &root, TREE_SIZE, middle);
}

// Counts the nodes of a tree of squares, from one of them on.
void QuadTreeStatic::RS_count(int *branch_count, int *leaf_count, const QuadTreeNode *node)
{
    if (!node->is_branch) {
        ++*leaf_count;
    } else {
        const QuadTreeBranch *branch = static_cast<const QuadTreeBranch *>(node);

        ++*branch_count;
        for (int i = 0; i <= 3; i++)
            RS_count(branch_count, leaf_count, branch->children[i]);
    }
}

// Moves a node of a tree of squares, and all below it, into the blocks for all of its branches and leaves.
void QuadTreeStatic::RS_move(int *branch_count, int *leaf_count, QuadTreeNode **node)
{
    if (!(*node)->is_branch) {
        leaves[*leaf_count] = *static_cast<QuadTreeLeaf *>(*node);
        RS_memFree(*node);
        *node = &leaves[*leaf_count];
        ++*leaf_count;
    } else {
        QuadTreeBranch *branch = static_cast<QuadTreeBranch *>(*node);

        for (int i = 0; i <= 3; i++)
            RS_move(branch_count, leaf_count, &branch->children[i]);
        branches[*branch_count] = *branch;
        RS_memFree(branch);
        *node = &branches[*branch_count];
        ++*branch_count;
    }
}
