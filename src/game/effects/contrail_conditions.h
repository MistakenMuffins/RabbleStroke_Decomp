#ifndef CONTRAIL_CONDITIONS_H
#define CONTRAIL_CONDITIONS_H

// "Contrails" in the registry of a level: the trails of ships high up.
struct ContrailConditions {
    int con_trail_count;
    float lower_altitude;
    float lower_temperature;
    float lower_humidity;
    float upper_altitude;
    float upper_temperature;
    float upper_humidity;
    float shortest_time; // a ship makes trails for so many seconds, chosen at random
    float longest_time; // less than shortest_time: it makes none

    // Sets the conditions to their usual values, without any contrails.
    void RS_reset()
    {
        con_trail_count = 0;
        lower_altitude = -100000.0f;
        lower_humidity = 0.0f;
        lower_temperature = 20.0f;
        upper_altitude = 100000.0f;
        upper_temperature = 20.0f;
        upper_humidity = 0.0f;
        shortest_time = 1.2f;
        longest_time = 2.0f;
    }
};

#endif
