#include "fsm_tuning.h"
#include "global.h"
#include "button.h"
#include "lcd.h"

void fsm_tuning_init(void) {
    current_tuning_state = TUNING_INIT;
}

void fsm_tuning_run(void) {
}
