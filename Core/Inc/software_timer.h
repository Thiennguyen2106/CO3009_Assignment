#ifndef INC_SOFTWARE_TIMER_H_
#define INC_SOFTWARE_TIMER_H_

#include <stdint.h>

#define SOFTWARE_TIMER_TICK_MS   10
#define MAX_SOFTWARE_TIMERS      8

void set_timer(uint8_t index, uint32_t duration_ms);
uint8_t is_timer_expired(uint8_t index);
void clear_timer(uint8_t index);
void software_timer_run(void);

#endif
