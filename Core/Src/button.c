#include "button.h"

static uint8_t reg0[NUM_BUTTONS];
static uint8_t reg1[NUM_BUTTONS];
static uint8_t reg2[NUM_BUTTONS];
static uint8_t stable_state[NUM_BUTTONS];

static uint8_t flag_pressed[NUM_BUTTONS];
static uint8_t flag_long_pressed[NUM_BUTTONS];
static uint16_t press_counter[NUM_BUTTONS];

#define LONG_PRESS_THRESHOLD_TICKS   200

void button_init(void) {
    for (uint8_t i = 0; i < NUM_BUTTONS; i++) {
        reg0[i] = 1;
        reg1[i] = 1;
        reg2[i] = 1;
        stable_state[i] = 1;
        flag_pressed[i] = 0;
        flag_long_pressed[i] = 0;
        press_counter[i] = 0;
    }
}

void button_read(void) {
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
