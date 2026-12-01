#include "button.h"
#include "main.h"

#define BUTTON_IS_PRESSED            GPIO_PIN_RESET
#define BUTTON_IS_RELEASED           GPIO_PIN_SET
#define LONG_PRESS_THRESHOLD_TICKS   200
#define LONG_PRESS_REPEAT_TICKS      25

static uint8_t reg0[NUM_BUTTONS];
static uint8_t reg1[NUM_BUTTONS];
static uint8_t reg2[NUM_BUTTONS];
static uint8_t stable_state[NUM_BUTTONS];

static uint8_t flag_pressed[NUM_BUTTONS];
static uint8_t flag_long_pressed[NUM_BUTTONS];
static uint16_t press_counter[NUM_BUTTONS];

static GPIO_TypeDef * const btn_ports[NUM_BUTTONS] = {BTN_1_GPIO_Port, BTN_2_GPIO_Port, BTN_3_GPIO_Port, BTN_4_GPIO_Port, B1_GPIO_Port};

static const uint16_t btn_pins[NUM_BUTTONS] = {BTN_1_Pin, BTN_2_Pin, BTN_3_Pin, BTN_4_Pin, B1_Pin};

void button_init(void) {
    for (uint8_t i = 0; i < NUM_BUTTONS; i++) {
        reg0[i] = BUTTON_IS_RELEASED;
        reg1[i] = BUTTON_IS_RELEASED;
        reg2[i] = BUTTON_IS_RELEASED;
        stable_state[i] = BUTTON_IS_RELEASED;
        flag_pressed[i] = 0;
        flag_long_pressed[i] = 0;
        press_counter[i] = 0;
    }
}

void button_read(void) {
    for (uint8_t i = 0; i < NUM_BUTTONS; i++) {
        reg2[i] = reg1[i];
        reg1[i] = reg0[i];
        reg0[i] = (uint8_t)HAL_GPIO_ReadPin(btn_ports[i], btn_pins[i]);

        if ((reg0[i] == reg1[i]) && (reg1[i] == reg2[i])) {
            if (stable_state[i] != reg0[i]) {
                stable_state[i] = reg0[i];
                if (stable_state[i] == BUTTON_IS_PRESSED) {
                    flag_pressed[i] = 1;
                    press_counter[i] = 0;
                } else {
                    flag_long_pressed[i] = 0;
                    press_counter[i] = 0;
                }
            } else if (stable_state[i] == BUTTON_IS_PRESSED) {
                if (press_counter[i] < LONG_PRESS_THRESHOLD_TICKS) {
                    press_counter[i]++;
                    if (press_counter[i] >= LONG_PRESS_THRESHOLD_TICKS) {
                        flag_long_pressed[i] = 1;
                        press_counter[i] = LONG_PRESS_THRESHOLD_TICKS - LONG_PRESS_REPEAT_TICKS;
                    }
                }
            }
        }
    }
}

uint8_t is_button_pressed(uint8_t index) {
    if (index >= NUM_BUTTONS) return 0;
    if (flag_pressed[index] == 1) {
        flag_pressed[index] = 0;
        return 1;
    }
    return 0;
}

uint8_t is_button_long_pressed(uint8_t index) {
    if (index >= NUM_BUTTONS) return 0;
    if (flag_long_pressed[index] == 1) {
        flag_long_pressed[index] = 0;
        return 1;
    }
    return 0;
}
