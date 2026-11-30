#ifndef INC_SOFTWARE_TIMER_H_
#define INC_SOFTWARE_TIMER_H_

#include <stdint.h>

#define NUM_TIMERS   10

extern uint8_t timer_flag[NUM_TIMERS];

void    timer_init(void);
void    setTimer(uint8_t index, uint32_t duration_ms);
void    clearTimer(uint8_t index);
uint8_t isTimerExpired(uint8_t index);
void    timer_run(void);

#endif
