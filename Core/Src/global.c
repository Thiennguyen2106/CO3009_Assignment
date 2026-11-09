#include "global.h"

SystemMode_t current_mode = MODE_INIT;
AutoState_t current_auto_state = AUTO_INIT;
ManualState_t current_manual_state = MANUAL_INIT;
TuningState_t current_tuning_state = TUNING_INIT;

uint32_t red_duration = 5;
uint32_t green_duration = 3;
uint32_t amber_duration = 2;

float current_temperature = 0.0f;
float current_humidity = 0.0f;

void global_init(void) {
    current_mode = MODE_AUTOMATIC;
    current_auto_state = AUTO_INIT;
    current_manual_state = MANUAL_INIT;
    current_tuning_state = TUNING_INIT;

    red_duration = 5;
    green_duration = 3;
    amber_duration = 2;
}
