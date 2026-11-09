#include "fsm_manual.h"
#include "global.h"
#include "traffic_light.h"
#include "button.h"
#include "software_timer.h"

void fsm_manual_init(void) {
    current_manual_state = MANUAL_INIT;
}

void fsm_manual_run(void) {
}
