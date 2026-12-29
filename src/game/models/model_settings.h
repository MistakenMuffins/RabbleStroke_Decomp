#ifndef MODEL_SETTINGS_H
#define MODEL_SETTINGS_H

// How many of everything a level needs. Part of the data of a level.
struct ModelSettings {
    unsigned int queue_parts; // both are for the queue of mini instances (RS_miniQueueCreate); 0: no queue
    unsigned int queue_instances;
    unsigned short first_shade_count;
    unsigned short second_shade_count;
    unsigned short first_shade_size;
    unsigned short second_shade_size;
    unsigned char unk_10;
    unsigned short first_picture_count; // 0: no ModelPictures
    unsigned short second_picture_count;
    unsigned short first_picture_size;
    unsigned short second_picture_size;
};

#endif
