#ifndef INC_SOFTWARE_TIMER_H_
#define INC_SOFTWARE_TIMER_H_

#include <stdint.h>

#define NUM_TIMERS   10

extern uint8_t timer_flag[NUM_TIMERS];

void     timer_init(void);
void     setTimer(uint8_t index, uint32_t duration_ms);
void     clearTimer(uint8_t index);
uint8_t  isTimerExpired(uint8_t index);
uint32_t getTimerRemainingMs(uint8_t index);
void     timer_run(void);

static inline void set_timer(uint8_t index, uint32_t duration_ms)
{
    setTimer(index, duration_ms);
}

static inline void clear_timer(uint8_t index)
{
    clearTimer(index);
}

static inline uint8_t is_timer_expired(uint8_t index)
{
    return isTimerExpired(index);
}

static inline uint32_t get_timer_remaining_ms(uint8_t index)
{
    return getTimerRemainingMs(index);
}

#endif
