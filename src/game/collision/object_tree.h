#ifndef OBJECT_TREE_H
#define OBJECT_TREE_H

// All objects that a search along a line can hit, sorted by where they are: a tree of squares, seen from above. An object is in the smallest square that it
// fits into as a whole.

#include "objects/object.h"
#include "objects/object_table.h"

struct ObjectTreeNode;

// The place of an object in the tree.
struct ObjectTreeItem {
    ObjectTreeNode *node;
    ObjectTreeItem *previous; // in the list of the node, or of those that are not used
    ObjectTreeItem *next;
    WObject *object;
};

struct ObjectTreeNode {
    ObjectTreeNode *children[4]; // 0 where there is nothing. In the list of those that are not used: the previous one and the next one
    ObjectTreeNode *parent; // or 0
    Vec3 low; // two corners of its box
    Vec3 high;
    ObjectTreeItem *items; // what does not fit into one of its children
    unsigned char depth; // 0: the first one
    unsigned char number; // its place in the parent's list of children

    int RS_hasChild() const
    {
        int i = 0;

        while (i < 4 && !children[i])
            i++;
        return i < 4;
    }

    // Whether nothing is left in it. The first node always stays.
    int RS_isUnused() const
    {
        if (!parent || items)
            return 0;
        for (int i = 0; i < 4; i++) {
            if (children[i])
                return 0;
        }
        return 1;
    }

    // Puts an object at the front of its list.
    void RS_add(ObjectTreeItem *item)
    {
        if (items)
            items->previous = item;
        item->next = items;
        item->previous = 0;
        item->node = this;
        items = item;
    }

    // Sets it up without children and objects.
    void RS_init(const Vec3 *new_low, const Vec3 *new_high, int new_depth, ObjectTreeNode *new_parent, int new_number)
    {
        RS_memClear(children, sizeof(children));
        items = 0;
        low = *new_low;
        high = *new_high;
        depth = new_depth;
        parent = new_parent;
        number = new_number;
    }

    // Takes one out of its list.
    void RS_remove(ObjectTreeItem *item)
    {
        if (item->next)
            item->next->previous = item->previous;
        if (item->previous)
            item->previous->next = item->next;
        else
            items = item->next;
    }
};

// On which sides of a square a place is outside.
enum { SQUARE_LEFT = 1, SQUARE_ABOVE = 2, SQUARE_RIGHT = 4, SQUARE_BELOW = 8 };

// Whether a box, given by two corners, is in the square between two others as a whole.
#define RS_IS_IN_SQUARE(box_low, box_high, low, high) \
    ((box_low).u.values[0] >= (low).u.values[0] && (box_low).u.values[2] >= (low).u.values[2] && (box_high).u.values[0] < (high).u.values[0] \
        && (box_high).u.values[2] < (high).u.values[2])

struct ObjectTree {
    int max_depth;
    ObjectTreeNode root;
    ObjectTreeNode *free_nodes;
    ObjectTreeNode *nodes; // the block of memory that all of them are in, and all items behind them
    ObjectTreeItem *items;
    ObjectTreeItem *free_items;

    ~ObjectTree();
    inline void RS_freeNode(ObjectTreeNode *node);

    // Take one that is not used; 0: there is none.
    ObjectTreeNode *RS_newNode()
    {
        ObjectTreeNode *node = free_nodes;

        if (node) {
            free_nodes = node->children[1];
            if (free_nodes)
                free_nodes->children[0] = 0;
        }
        return node;
    }

    ObjectTreeItem *RS_newItem()
    {
        ObjectTreeItem *item = free_items;

        if (item) {
            free_items = item->next;
            if (free_items)
                free_items->previous = 0;
        }
        return item;
    }
};

extern "C" {

ObjectTree *RS_objectTreeCreate(const Vec3 *low, const Vec3 *high, int max_depth, int node_count, int item_count); // makes one
int RS_objectTreeInit(ObjectTree *tree, const Vec3 *low, const Vec3 *high, int max_depth, int node_count, int item_count); // sets it up; 0: no memory
void RS_objectTreeNodeInit(ObjectTreeNode *node, const Vec3 *low, const Vec3 *high, int depth, ObjectTreeNode *parent, int number); // sets up a node
void RS_objectTreeSetBounds(ObjectTree *tree, const Vec3 *low, const Vec3 *high); // changes how large the first node is
void RS_objectTreeFreeNode(ObjectTree *tree, ObjectTreeNode *node); // gives back a node if nothing is left in it, and then those that it is in
ObjectTreeItem *RS_objectTreeAdd(ObjectTree *tree, WObject *object, const Vec3 *center, float radius); // adds an object
void RS_objectTreeRemove(ObjectTree *tree, ObjectTreeItem *item); // takes it out
WObject *RS_objectTreeMove(ObjectTree *tree, ObjectTreeItem *item, const Vec3 *center, float radius); // it has moved; returns its object
// Puts an item into the smallest square that it fits into, from a node on: down to its children, or up if it does not fit into the node. low and high: the
// box around it. is_inside: it is known that it fits into the node.
void RS_objectTreePlace(ObjectTree *tree, ObjectTreeNode *node, ObjectTreeItem *item, const Vec3 *low, const Vec3 *high, int is_inside);
// Whether a line gets into the square of a node, or something with a radius that moves along it.
int RS_objectTreeNodeHitsRay(const ObjectTreeNode *node, const Vec3 *start, const Vec3 *line);
int RS_objectTreeNodeHitsSweep(const ObjectTreeNode *node, const Vec3 *start, const Vec3 *line, float radius);

}

// Gives back a node if nothing is left in it.
inline void ObjectTree::RS_freeNode(ObjectTreeNode *node)
{
    if (node->RS_isUnused()) {
        ObjectTreeNode *parent = node->parent;

        parent->children[node->number] = 0;
        node->children[1] = free_nodes;
        node->children[0] = 0;
        free_nodes = node;
        RS_objectTreeFreeNode(this, parent);
    }
}

#endif
