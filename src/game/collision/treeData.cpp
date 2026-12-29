#include "collision/object_tree.h"

// Puts an object into the smallest square of the tree that it fits into. If it is not known that it fits into this node, and it doesn't, it goes up to the
// parent. Else it goes to the child that it fits into, which is made if there is none yet; the squares only get halved until the tree is deep enough.
void RS_objectTreePlace(ObjectTree *tree, ObjectTreeNode *node, ObjectTreeItem *item, const Vec3 *low, const Vec3 *high, int is_inside)
{
    int is_outside = !is_inside && !RS_IS_IN_SQUARE(*low, *high, node->low, node->high);

    if (is_outside) {
        if (node->parent)
            RS_objectTreePlace(tree, node->parent, item, low, high, 0);
        else
            node->RS_add(item);
        return;
    }

    if (node->depth < tree->max_depth) {
        for (int i = 0; i < 4; i++) {
            Vec3 child_low;
            Vec3 child_high;

            switch (i) {
            case 0:
                child_low = node->low;
                child_high.u.values[0] = (node->high.u.values[0] - node->low.u.values[0]) * 0.5f + node->low.u.values[0];
                child_high.u.values[2] = (node->high.u.values[2] - node->low.u.values[2]) * 0.5f + node->low.u.values[2];
                break;
            case 1:
                child_low.u.values[0] = (node->high.u.values[0] - node->low.u.values[0]) * 0.5f + node->low.u.values[0];
                child_low.u.values[2] = node->low.u.values[2];
                child_high.u.values[0] = node->high.u.values[0];
                child_high.u.values[2] = (node->high.u.values[2] - node->low.u.values[2]) * 0.5f + node->low.u.values[2];
                break;
            case 2:
                child_low.u.values[0] = node->low.u.values[0];
                child_low.u.values[2] = (node->high.u.values[2] - node->low.u.values[2]) * 0.5f + node->low.u.values[2];
                child_high.u.values[0] = (node->high.u.values[0] - node->low.u.values[0]) * 0.5f + node->low.u.values[0];
                child_high.u.values[2] = node->high.u.values[2];
                break;
            default:
                child_low.u.values[0] = (node->high.u.values[0] - node->low.u.values[0]) * 0.5f + node->low.u.values[0];
                child_low.u.values[2] = (node->high.u.values[2] - node->low.u.values[2]) * 0.5f + node->low.u.values[2];
                child_high = node->high;
                break;
            }
            if (RS_IS_IN_SQUARE(*low, *high, child_low, child_high)) {
                if (node->children[i]) {
                    RS_objectTreePlace(tree, node->children[i], item, low, high, 1);
                    return;
                }

                ObjectTreeNode *child = tree->RS_newNode();

                node->children[i] = child;
                if (child) {
                    child_low.u.values[1] = child_high.u.values[1] = 0.0f;
                    child->RS_init(&child_low, &child_high, node->depth + 1, node, i);
                    RS_objectTreePlace(tree, node->children[i], item, low, high, 1);
                    return;
                }
                node->RS_add(item);
                return;
            }
        }
        node->RS_add(item);
    } else {
        node->RS_add(item);
    }
}

// Moves an object to another node of the tree when it has moved: to a child, or up if it is not in the square of its node any more. Returns the object.
WObject *RS_objectTreeMove(ObjectTree *tree, ObjectTreeItem *item, const Vec3 *center, float radius)
{
    Vec3 low;
    Vec3 high;
    ObjectTreeNode *node = item->node;

    low.RS_set(center->u.values[0] - radius, center->u.values[1], center->u.values[2] - radius);
    high.RS_set(center->u.values[0] + radius, center->u.values[1], center->u.values[2] + radius);
    if (RS_IS_IN_SQUARE(low, high, node->low, node->high)) {
        node->RS_remove(item);
        RS_objectTreePlace(tree, node, item, &low, &high, 1);
    } else if (node->parent) {
        node->RS_remove(item);
        RS_objectTreePlace(tree, node->parent, item, &low, &high, 0);
        tree->RS_freeNode(node);
    }
    return item->object;
}

// Whether a line gets into the square of a node of the tree of objects, seen from above. line: from its start to its end.
int RS_objectTreeNodeHitsRay(const ObjectTreeNode *node, const Vec3 *start, const Vec3 *line)
{
    Vec3 end;
    int start_sides;
    int end_sides;

    end.RS_setSum(*start, *line);

    if (start->u.values[0] < node->low.u.values[0]) {
        if (end.u.values[0] < node->low.u.values[0])
            return 0;
        start_sides = SQUARE_LEFT;
        end_sides = 0;
    } else {
        start_sides = 0;
        end_sides = end.u.values[0] < node->low.u.values[0] ? SQUARE_LEFT : 0;
    }
    if (start->u.values[2] < node->low.u.values[2]) {
        if (end.u.values[2] < node->low.u.values[2])
            return 0;
        start_sides |= SQUARE_ABOVE;
    } else if (end.u.values[2] < node->low.u.values[2]) {
        end_sides |= SQUARE_ABOVE;
    }
    if (start->u.values[0] > node->high.u.values[0]) {
        if (end.u.values[0] > node->high.u.values[0])
            return 0;
        start_sides |= SQUARE_RIGHT;
    } else if (end.u.values[0] > node->high.u.values[0]) {
        end_sides |= SQUARE_RIGHT;
    }
    if (start->u.values[2] > node->high.u.values[2]) {
        if (end.u.values[2] > node->high.u.values[2])
            return 0;
        start_sides |= SQUARE_BELOW;
    } else if (end.u.values[2] > node->high.u.values[2]) {
        end_sides |= SQUARE_BELOW;
    }

    int crossed = start_sides ^ end_sides;
    if ((crossed & (SQUARE_LEFT | SQUARE_RIGHT)) == crossed || (crossed & (SQUARE_ABOVE | SQUARE_BELOW)) == crossed)
        return 1;

    float scale = 1.0f / (end.u.values[0] - start->u.values[0]);
    if (crossed & SQUARE_LEFT) {
        float z = (end.u.values[2] - start->u.values[2]) * (node->low.u.values[0] - start->u.values[0]) * scale + start->u.values[2];

        if (z >= node->low.u.values[2] && z <= node->high.u.values[2])
            return 1;
    }
    if (crossed & SQUARE_RIGHT) {
        float z = (end.u.values[2] - start->u.values[2]) * (node->high.u.values[0] - start->u.values[0]) * scale + start->u.values[2];

        if (z >= node->low.u.values[2] && z <= node->high.u.values[2])
            return 1;
    }

    scale = 1.0f / (end.u.values[2] - start->u.values[2]);
    if (crossed & SQUARE_ABOVE) {
        float x = (end.u.values[0] - start->u.values[0]) * (node->low.u.values[2] - start->u.values[2]) * scale + start->u.values[0];

        if (x >= node->low.u.values[0] && x <= node->high.u.values[0])
            return 1;
    }
    if (crossed & SQUARE_BELOW) {
        float x = (end.u.values[0] - start->u.values[0]) * (node->high.u.values[2] - start->u.values[2]) * scale + start->u.values[0];

        if (x >= node->low.u.values[0] && x <= node->high.u.values[0])
            return 1;
    }
    return 0;
}

// Whether something with a radius that moves along a line gets into the square of a node of the tree of objects, seen from above. The same as RS_objectTreeNodeHitsRay
// with a larger square.
int RS_objectTreeNodeHitsSweep(const ObjectTreeNode *node, const Vec3 *start, const Vec3 *line, float radius)
{
    if (radius == 0.0f)
        return RS_objectTreeNodeHitsRay(node, start, line);

    Vec3 end;
    int start_sides;
    int end_sides;

    end.RS_setSum(*start, *line);

    float low_x = node->low.u.values[0] - radius;
    float low_z = node->low.u.values[2] - radius;
    float high_x = node->high.u.values[0] + radius;
    float high_z = node->high.u.values[2] + radius;

    if (start->u.values[0] < low_x) {
        if (end.u.values[0] < low_x)
            return 0;
        start_sides = SQUARE_LEFT;
        end_sides = 0;
    } else {
        start_sides = 0;
        end_sides = end.u.values[0] < low_x ? SQUARE_LEFT : 0;
    }
    if (start->u.values[2] < low_z) {
        if (end.u.values[2] < low_z)
            return 0;
        start_sides |= SQUARE_ABOVE;
    } else if (end.u.values[2] < low_z) {
        end_sides |= SQUARE_ABOVE;
    }
    if (start->u.values[0] > high_x) {
        if (end.u.values[0] > high_x)
            return 0;
        start_sides |= SQUARE_RIGHT;
    } else if (end.u.values[0] > high_x) {
        end_sides |= SQUARE_RIGHT;
    }
    if (start->u.values[2] > high_z) {
        if (end.u.values[2] > high_z)
            return 0;
        start_sides |= SQUARE_BELOW;
    } else if (end.u.values[2] > high_z) {
        end_sides |= SQUARE_BELOW;
    }

    int crossed = start_sides ^ end_sides;
    if ((crossed & (SQUARE_LEFT | SQUARE_RIGHT)) == crossed || (crossed & (SQUARE_ABOVE | SQUARE_BELOW)) == crossed)
        return 1;

    float scale = 1.0f / (end.u.values[0] - start->u.values[0]);
    if (crossed & SQUARE_LEFT) {
        float z = (end.u.values[2] - start->u.values[2]) * (low_x - start->u.values[0]) * scale + start->u.values[2];

        if (z >= low_z && z <= high_z)
            return 1;
    }
    if (crossed & SQUARE_RIGHT) {
        float z = (end.u.values[2] - start->u.values[2]) * (high_x - start->u.values[0]) * scale + start->u.values[2];

        if (z >= low_z && z <= high_z)
            return 1;
    }

    scale = 1.0f / (end.u.values[2] - start->u.values[2]);
    if (crossed & SQUARE_ABOVE) {
        float x = (end.u.values[0] - start->u.values[0]) * (low_z - start->u.values[2]) * scale + start->u.values[0];

        if (x >= low_x && x <= high_x)
            return 1;
    }
    if (crossed & SQUARE_BELOW) {
        float x = (end.u.values[0] - start->u.values[0]) * (high_z - start->u.values[2]) * scale + start->u.values[0];

        if (x >= low_x && x <= high_x)
            return 1;
    }
    return 0;
}

// Makes the tree of all objects that can be hit.
ObjectTree *RS_objectTreeCreate(const Vec3 *low, const Vec3 *high, int max_depth, int node_count, int item_count)
{
    ObjectTree *tree = new ObjectTree;

    RS_objectTreeInit(tree, low, high, max_depth, node_count, item_count);
    return tree;
}

// Changes how large the first node of the tree of objects is. The loop in front of it looks for children, but its result is not used.
void RS_objectTreeSetBounds(ObjectTree *tree, const Vec3 *low, const Vec3 *high)
{
    tree->root.RS_hasChild(); // UNUSED: the answer makes no difference
    tree->root.low = *low;
    tree->root.high = *high;
}

// Sets up the tree of all objects that can be hit: the memory for its nodes and items, which all go to the lists of those that are not used, and the first
// node. Returns 0 if there is no memory.
int RS_objectTreeInit(ObjectTree *tree, const Vec3 *low, const Vec3 *high, int max_depth, int node_count, int item_count)
{
    ObjectTreeNode *memory = (ObjectTreeNode *)RS_memAlloc(node_count * sizeof(ObjectTreeNode) + item_count * sizeof(ObjectTreeItem), 0);
    int i;

    if (!memory)
        return 0;

    tree->free_nodes = tree->nodes = memory;
    for (i = 0; i < node_count; i++) {
        tree->nodes[i].children[0] = &tree->nodes[i - 1];
        tree->nodes[i].children[1] = &tree->nodes[i + 1];
    }
    tree->nodes[0].children[0] = tree->nodes[i - 1].children[1] = 0;

    memory += node_count; // the items are behind the nodes
    tree->free_items = tree->items = (ObjectTreeItem *)memory;
    for (i = 0; i < item_count; i++) {
        tree->items[i].previous = &tree->items[i - 1];
        tree->items[i].next = &tree->items[i + 1];
    }
    tree->items[0].previous = tree->items[i - 1].next = 0;

    tree->max_depth = max_depth;
    RS_objectTreeNodeInit(&tree->root, low, high, 0, 0, 0);
    return 1;
}

// The destructor of the tree of objects. The nodes and the items are one block of memory.
ObjectTree::~ObjectTree()
{
    RS_memFree(nodes);
}

// Sets up a node of the tree of all objects that can be hit: no children and no objects yet.
void RS_objectTreeNodeInit(ObjectTreeNode *node, const Vec3 *low, const Vec3 *high, int depth, ObjectTreeNode *parent, int number)
{
    node->RS_init(low, high, depth, parent, number);
}

// Gives back a node of the tree of objects if nothing is left in it, and then looks at the one that it was in.
void RS_objectTreeFreeNode(ObjectTree *tree, ObjectTreeNode *node)
{
    tree->RS_freeNode(node);
}

// Adds an object to the tree of all objects that can be hit, by the sphere around it. Returns its item, or 0 if there are too many.
ObjectTreeItem *RS_objectTreeAdd(ObjectTree *tree, WObject *object, const Vec3 *center, float radius)
{
    Vec3 low;
    Vec3 high;

    low.RS_set(center->u.values[0] - radius, center->u.values[1], center->u.values[2] - radius);
    high.RS_set(center->u.values[0] + radius, center->u.values[1], center->u.values[2] + radius);

    ObjectTreeItem *item = tree->RS_newItem();

    if (item) {
        item->object = object;
        RS_objectTreePlace(tree, &tree->root, item, &low, &high, 0);
    }
    return item;
}

// Takes an object out of the tree of all objects that can be hit. Its item goes to those that are not used, and its node, too, if nothing is left in it.
void RS_objectTreeRemove(ObjectTree *tree, ObjectTreeItem *item)
{
    ObjectTreeNode *node = item->node;

    node->RS_remove(item);
    item->next = tree->free_items;
    item->previous = 0;
    tree->free_items = item;
    tree->RS_freeNode(node);
}
