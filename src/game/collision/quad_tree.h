#ifndef QUAD_TREE_H
#define QUAD_TREE_H

#include "common.h"
#include "math/vector.h"

// Finds the things that do not move near a place: the ground is divided into four squares, those into four again, and so on.

struct QuadTreeNode {
    unsigned char is_branch;
};

struct QuadTreeLeaf : QuadTreeNode {
    unsigned char item_count;
    unsigned short *items; // everything that reaches into its square
};

struct QuadTreeBranch : QuadTreeNode {
    QuadTreeNode *children[4]; // right far, right near, left far and left near quarter, with x to the right and z away
};

struct Tree {
    QuadTreeNode *root;

    virtual void RS_init() = 0;
    virtual void RS_add(unsigned short item) = 0;
    virtual void RS_pack() = 0;
    virtual void RS_free() = 0;
};

// What the items are, the classes made from this one know.
struct QuadTreeStatic : Tree {
    QuadTreeBranch *branches; // these four: 0 before RS_pack
    QuadTreeLeaf *leaves;
    unsigned short *items; // the items of all leaves
    unsigned short leaf_count;

    virtual void RS_init() NAMED(QuadTreeStatic__RS_init);
    virtual void RS_add(unsigned short item) NAMED(QuadTreeStatic__RS_add);
    virtual void RS_pack() NAMED(QuadTreeStatic__RS_pack); // moves all nodes and items next to each other; nothing can be added afterwards
    virtual void RS_free() NAMED(QuadTreeStatic__RS_free);
    virtual QuadTreeLeaf *RS_newLeaf() NAMED(QuadTreeStatic__RS_newLeaf);
    virtual QuadTreeBranch *RS_newBranch() NAMED(QuadTreeStatic__RS_newBranch);
    virtual void RS_freeNode(QuadTreeNode *node) NAMED(QuadTreeStatic__RS_freeNode); // and all below it
    virtual void RS_freeItems(unsigned short *old_items) NAMED(QuadTreeStatic__RS_freeItems);
    virtual float RS_getRadius(unsigned short item) = 0;
    virtual const Vec3 *RS_getPosition(unsigned short item) = 0;
    virtual void RS_insert(unsigned short item, const Vec3 *position, float radius, QuadTreeNode **node, float size, Vec3 middle) NAMED(QuadTreeStatic__RS_insert); // middle, size: the square of the node

    void RS_count(int *branch_count, int *leaf_count, const QuadTreeNode *node) NAMED(QuadTreeStatic__RS_count);
    void RS_move(int *branch_count, int *leaf_count, QuadTreeNode **node) NAMED(QuadTreeStatic__RS_move);
};

#endif
