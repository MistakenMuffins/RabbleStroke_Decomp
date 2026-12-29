#ifndef AIM_NODES_H
#define AIM_NODES_H

// The nodes of all models that others aim at: RS_objectFindAimNodes looks them up once for each model.

enum { MAX_AIM_MODELS = 192, MAX_AIM_NODES = 768 };

struct AimNodeTable {
    const char *model_names[MAX_AIM_MODELS]; // compared by their addresses
    unsigned short first_nodes[MAX_AIM_MODELS]; // in nodes
    unsigned short node_counts[MAX_AIM_MODELS];
    unsigned int model_count;
    int nodes[MAX_AIM_NODES];
    int node_count;
};

extern "C" {

extern AimNodeTable aim_node_table;

void RS_aimNodesClear(); // empties it, for a new level

}

#endif
