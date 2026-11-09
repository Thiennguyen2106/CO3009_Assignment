#include "traffic_light.h"

void traffic_light_init(void) {
    traffic_light_off_all();
}

void traffic_light_set(uint8_t road, LightColor_t color) {
    switch (color) {
        case LIGHT_RED:
            break;
        case LIGHT_GREEN:
            break;
        case LIGHT_AMBER:
            break;
        case LIGHT_OFF:
        default:
            break;
    }
}

void traffic_light_off_all(void) {
    traffic_light_set(ROAD_1, LIGHT_OFF);
    traffic_light_set(ROAD_2, LIGHT_OFF);
}
