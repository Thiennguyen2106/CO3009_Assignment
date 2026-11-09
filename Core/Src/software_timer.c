#include "software_timer.h"

static int32_t timer_counters[MAX_SOFTWARE_TIMERS];
static uint8_t timer_flags[MAX_SOFTWARE_TIMERS];

void set_timer(uint8_t index, uint32_t duration_ms) {
    if (index >= MAX_SOFTWARE_TIMERS) return;
    timer_counters[index] = duration_ms / SOFTWARE_TIMER_TICK_MS;
    timer_flags[index] = 0;
}

uint8_t is_timer_expired(uint8_t index) {
    if (index >= MAX_SOFTWARE_TIMERS) return 0;
    if (timer_flags[index] == 1) {
        timer_flags[index] = 0;
        return 1;
    }
    return 0;
}

void clear_timer(uint8_t index) {
    if (index >= MAX_SOFTWARE_TIMERS) return;
    timer_counters[index] = 0;
    timer_flags[index] = 0;
}

void software_timer_run(void) {
    for (uint8_t i = 0; i < MAX_SOFTWARE_TIMERS; i++) {
        if (timer_counters[i] > 0) {
            timer_counters[i]--;
            if (timer_counters[i] == 0) {
                timer_flags[i] = 1;
            }
        }
    }
}
