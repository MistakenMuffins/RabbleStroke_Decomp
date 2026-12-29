#ifndef USAGE_LIST_H
#define USAGE_LIST_H

// A list of numbered things in the order in which they were used, so that the one that nobody needed for the longest time can be replaced.

#include "common.h"

struct UsageNode {
    UsageNode *previous; // was used later than this one, or 0
    UsageNode *next;
    int number;
    int unk_c;
};

struct UsageList {
    unsigned int count;
    unsigned int limit; // how many there may be now
    int most_count; // how many nodes has room for
    UsageNode *first; // was used last
    UsageNode *last;
    UsageNode *nodes; // one for each thing

    UsageList(int most) NAMED(UsageList__ctor);

    void RS_link(int number) // puts it in front, as the one that was used last
    {
        UsageNode *node = &nodes[number];
        if (first)
            first->previous = node;
        if (!last)
            last = node;
        node->next = first;
        node->previous = 0;
        first = node;
    }

    void RS_unlink(int number) // takes it out
    {
        UsageNode *node = &nodes[number];
        if (node == first)
            first = node->next;
        if (node == last)
            last = node->previous;
        if (node->previous)
            node->previous->next = node->next;
        if (node->next)
            node->next->previous = node->previous;
    }
};

extern "C" {

void RS_usageListClear(UsageList *list, unsigned int limit); // makes it empty
void RS_usageListAdd(UsageList *list, int number); // it was used for the first time
void RS_usageListRemove(UsageList *list, int number); // it is not there any more
void RS_usageListMoveToFront(UsageList *list, int number); // it was used again
int RS_usageListGetOldest(const UsageList *list); // the one that was not used for the longest time
int RS_usageListGetSecondOldest(const UsageList *list); // the one before that

}

#endif
