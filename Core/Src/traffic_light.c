#include "traffic_light.h"
#include "main.h"

typedef struct {
    GPIO_PinState pin_a;
    GPIO_PinState pin_b;
} LightSignalPair_t;

static const LightSignalPair_t light_signal_map[4] = {
    [LIGHT_OFF]   = {GPIO_PIN_RESET, GPIO_PIN_RESET},
    [LIGHT_GREEN] = {GPIO_PIN_RESET, GPIO_PIN_SET},
    [LIGHT_AMBER] = {GPIO_PIN_SET,   GPIO_PIN_RESET},
    [LIGHT_RED]   = {GPIO_PIN_SET,   GPIO_PIN_SET}
};

void traffic_light_init(void) {
    traffic_light_off_all();
}

void traffic_light_set(uint8_t road, LightColor_t color) {
    if ((uint8_t)color > LIGHT_RED) {
        color = LIGHT_OFF;
    }

    LightSignalPair_t sig = light_signal_map[color];

    if (road == ROAD_1) {
        HAL_GPIO_WritePin(TL1_A_GPIO_Port, TL1_A_Pin, sig.pin_a);
        HAL_GPIO_WritePin(TL1_B_GPIO_Port, TL1_B_Pin, sig.pin_b);
    } else if (road == ROAD_2) {
        HAL_GPIO_WritePin(TL2_A_GPIO_Port, TL2_A_Pin, sig.pin_a);
        HAL_GPIO_WritePin(TL2_B_GPIO_Port, TL2_B_Pin, sig.pin_b);
    }
}

void traffic_light_off_all(void) {
    traffic_light_set(ROAD_1, LIGHT_OFF);
    traffic_light_set(ROAD_2, LIGHT_OFF);
}
