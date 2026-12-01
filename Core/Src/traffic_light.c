#include "traffic_light.h"
#include "main.h"

typedef struct {
    GPIO_PinState pin_a;
    GPIO_PinState pin_b;
} LightSignalPair_t;

/* Real GROVE 2-pin traffic light mapping on XNUCLEO-F103RB:
 * (0,0)=OFF, (1,0)=GREEN, (0,1)=AMBER, (1,1)=RED
 */
static const LightSignalPair_t light_signal_map[4] = {
    [LIGHT_OFF]   = {GPIO_PIN_RESET, GPIO_PIN_RESET}, /* A=0, B=0 -> Off   */
    [LIGHT_GREEN] = {GPIO_PIN_SET,   GPIO_PIN_RESET}, /* A=1, B=0 -> Green */
    [LIGHT_AMBER] = {GPIO_PIN_RESET, GPIO_PIN_SET},   /* A=0, B=1 -> Amber */
    [LIGHT_RED]   = {GPIO_PIN_SET,   GPIO_PIN_SET}    /* A=1, B=1 -> Red   */
};

void traffic_light_init(void) {
    traffic_light_off_all();
}

void traffic_light_set(uint8_t road, LightColor_t color) {
    if ((uint8_t)color > LIGHT_RED) {
        color = LIGHT_OFF;
    }

    LightSignalPair_t sig = light_signal_map[color];

    /* Write pin B before pin A when B=SET so OFF->RED passes via AMBER, not GREEN. */
    if (road == ROAD_1) {
        if (sig.pin_b == GPIO_PIN_SET) {
            HAL_GPIO_WritePin(TL1_B_GPIO_Port, TL1_B_Pin, sig.pin_b);
            HAL_GPIO_WritePin(TL1_A_GPIO_Port, TL1_A_Pin, sig.pin_a);
        } else {
            HAL_GPIO_WritePin(TL1_A_GPIO_Port, TL1_A_Pin, sig.pin_a);
            HAL_GPIO_WritePin(TL1_B_GPIO_Port, TL1_B_Pin, sig.pin_b);
        }
    } else if (road == ROAD_2) {
        if (sig.pin_b == GPIO_PIN_SET) {
            HAL_GPIO_WritePin(TL2_B_GPIO_Port, TL2_B_Pin, sig.pin_b);
            HAL_GPIO_WritePin(TL2_A_GPIO_Port, TL2_A_Pin, sig.pin_a);
        } else {
            HAL_GPIO_WritePin(TL2_A_GPIO_Port, TL2_A_Pin, sig.pin_a);
            HAL_GPIO_WritePin(TL2_B_GPIO_Port, TL2_B_Pin, sig.pin_b);
        }
    }
}

void traffic_light_off_all(void) {
    traffic_light_set(ROAD_1, LIGHT_OFF);
    traffic_light_set(ROAD_2, LIGHT_OFF);
}
