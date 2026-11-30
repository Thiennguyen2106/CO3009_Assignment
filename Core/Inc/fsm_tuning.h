#ifndef INC_FSM_TUNING_H_
#define INC_FSM_TUNING_H_

#include <stdint.h>

typedef enum {
    TUNING_RED = 0,
    TUNING_AMBER,
    TUNING_GREEN
} TuningTarget_t;

void fsm_tuning_init(void);
void fsm_tuning_run(void);
TuningTarget_t fsm_tuning_get_target(void);
uint32_t fsm_tuning_get_temp_value_ms(void);

#endif
