#ifndef INC_TRAFFIC_LIGHT_H_
#define INC_TRAFFIC_LIGHT_H_

#include <stdint.h>
#include "global.h"

#define ROAD_1   1
#define ROAD_2   2

void traffic_light_init(void);
void traffic_light_set(uint8_t road, LightColor_t color);
void traffic_light_off_all(void);

#endif
