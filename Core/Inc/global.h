#ifndef INC_GLOBAL_H_
#define INC_GLOBAL_H_

#include <stdint.h>

#define TIMER_TRAFFIC_IDX    0
#define TIMER_BLINK_IDX      1

#define DEFAULT_RED_MS       5000
#define DEFAULT_AMBER_MS     2000
#define DEFAULT_GREEN_MS     3000

#define MIN_DURATION_MS      1000
#define MAX_DURATION_MS      99000
#define DURATION_STEP_MS     1000

typedef enum {
    MODE_AUTOMATIC = 0,
    MODE_MANUAL,
    MODE_TUNING
} SystemMode_t;

extern SystemMode_t current_mode;

extern uint32_t time_red_ms;
extern uint32_t time_amber_ms;
extern uint32_t time_green_ms;

void fsm_mode_init(void);
void fsm_mode_run(void);

#endif
