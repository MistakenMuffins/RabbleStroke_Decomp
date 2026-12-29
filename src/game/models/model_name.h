#ifndef MODEL_NAME_H
#define MODEL_NAME_H

// A node of a model that the code of an object needs. Lists of them say which part of the model has which number: that is the place in the list
// (RS_modelSetNodeNames).
struct ModelNameEntry {
    int group; // which of node_group_names the name belongs to, or -1 at the end of the list
    const char *name;
};

#endif
