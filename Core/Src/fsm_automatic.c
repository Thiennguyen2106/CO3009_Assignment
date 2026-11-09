#include "fsm_automatic.h"
#include "global.h"
#include "traffic_light.h"
#include "software_timer.h"
#include "button.h"

void fsm_automatic_init(void) {
    current_auto_state = AUTO_INIT;
}

void fsm_automatic_run(void) {
}
