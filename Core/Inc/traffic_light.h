#ifndef INC_TRAFFIC_LIGHT_H_
#define INC_TRAFFIC_LIGHT_H_

#include <stdint.h>

#define ROAD_1   1
#define ROAD_2   2

typedef enum {
    LIGHT_OFF = 0,
    LIGHT_GREEN,
    LIGHT_AMBER,
    LIGHT_RED
} LightColor_t;

void traffic_light_init(void);
void traffic_light_set(uint8_t road, LightColor_t color);
void traffic_light_off_all(void);

#endif
