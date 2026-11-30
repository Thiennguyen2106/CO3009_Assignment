#include "software_timer.h"
#include "scheduler.h"

static uint32_t timer_counter[NUM_TIMERS];
uint8_t         timer_flag[NUM_TIMERS];

void timer_init(void)
{
    for (uint8_t i = 0; i < NUM_TIMERS; i++) {
        timer_counter[i] = 0;
        timer_flag[i]    = 0;
    }
}

void setTimer(uint8_t index, uint32_t duration_ms)
{
    if (index >= NUM_TIMERS) return;

    uint32_t ticks = (duration_ms + SCH_TICK_MS - 1) / SCH_TICK_MS;

    timer_counter[index] = ticks;
    timer_flag[index]    = (ticks == 0) ? 1 : 0;
}

void clearTimer(uint8_t index)
{
    if (index >= NUM_TIMERS) return;
    timer_counter[index] = 0;
    timer_flag[index]    = 0;
}

uint8_t isTimerExpired(uint8_t index)
{
    if (index >= NUM_TIMERS) return 0;
    return timer_flag[index];
}

uint32_t getTimerRemainingMs(uint8_t index)
{
    if (index >= NUM_TIMERS) return 0;
    return timer_counter[index] * SCH_TICK_MS;
}

void timer_run(void)
{
    for (uint8_t i = 0; i < NUM_TIMERS; i++) {
        if (timer_counter[i] > 0) {
            timer_counter[i]--;
            if (timer_counter[i] == 0) timer_flag[i] = 1;
        }
    }
}
