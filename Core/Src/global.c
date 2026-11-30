#include "global.h"
#include "button.h"
#include "software_timer.h"
#include "fsm_automatic.h"
#include "fsm_manual.h"
#include "fsm_tuning.h"

SystemMode_t current_mode = MODE_AUTOMATIC;

uint32_t time_red_ms = DEFAULT_RED_MS;
uint32_t time_amber_ms = DEFAULT_AMBER_MS;
uint32_t time_green_ms = DEFAULT_GREEN_MS;

static void switch_mode(SystemMode_t next_mode) {
    clear_timer(TIMER_TRAFFIC_IDX);
    clear_timer(TIMER_BLINK_IDX);
    current_mode = next_mode;

    switch (current_mode) {
        case MODE_AUTOMATIC:
            fsm_automatic_init();
            break;
        case MODE_MANUAL:
            fsm_manual_init();
            break;
        case MODE_TUNING:
            fsm_tuning_init();
            break;
        default:
            current_mode = MODE_AUTOMATIC;
            fsm_automatic_init();
            break;
    }
}

void fsm_mode_init(void) {
    switch_mode(MODE_AUTOMATIC);
}

void fsm_mode_run(void) {
    if (is_button_pressed(BTN_USER_INDEX)) {
        switch_mode(MODE_AUTOMATIC);
        return;
    }

    if (is_button_pressed(BTN_MODE_INDEX)) {
        switch (current_mode) {
            case MODE_AUTOMATIC:
                switch_mode(MODE_MANUAL);
                break;
            case MODE_MANUAL:
                switch_mode(MODE_TUNING);
                break;
            case MODE_TUNING:
                switch_mode(MODE_AUTOMATIC);
                break;
            default:
                switch_mode(MODE_AUTOMATIC);
                break;
        }
        return;
    }

    switch (current_mode) {
        case MODE_AUTOMATIC:
            fsm_automatic_run();
            break;
        case MODE_MANUAL:
            fsm_manual_run();
            break;
        case MODE_TUNING:
            fsm_tuning_run();
            break;
        default:
            switch_mode(MODE_AUTOMATIC);
            break;
    }
}
