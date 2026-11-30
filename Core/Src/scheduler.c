#include "scheduler.h"
#include "main.h"

static sTask    SCH_tasks_G[SCH_MAX_TASKS];
static uint8_t  SCH_count = 0;
static uint32_t SCH_next_id = 1;

#define ENTER_CRITICAL()  uint32_t primask = __get_PRIMASK(); __disable_irq()
#define EXIT_CRITICAL()   do { if (!primask) __enable_irq(); } while (0)

static uint8_t sch_insert(void (*pFunc)(void), uint32_t delay,
                          uint32_t period, uint32_t id)
{
    if (SCH_count >= SCH_MAX_TASKS) return 0;

    uint8_t pos = 0;
    uint32_t remaining = delay;

    while (pos < SCH_count && remaining >= SCH_tasks_G[pos].Delay) {
        remaining -= SCH_tasks_G[pos].Delay;
        pos++;
    }

    if (pos < SCH_count) SCH_tasks_G[pos].Delay -= remaining;

    for (uint8_t i = SCH_count; i > pos; i--) SCH_tasks_G[i] = SCH_tasks_G[i - 1];

    SCH_tasks_G[pos].pTask  = pFunc;
    SCH_tasks_G[pos].Delay  = remaining;
    SCH_tasks_G[pos].Period = period;
    SCH_tasks_G[pos].RunMe  = (pos == 0 && remaining == 0) ? 1 : 0;
    SCH_tasks_G[pos].TaskID = id;
    SCH_count++;
    return 1;
}

static void sch_remove_at(uint8_t idx)
{

    if (idx + 1 < SCH_count) SCH_tasks_G[idx + 1].Delay += SCH_tasks_G[idx].Delay;

    for (uint8_t i = idx; i + 1 < SCH_count; i++) SCH_tasks_G[i] = SCH_tasks_G[i + 1];
    SCH_count--;

    if (SCH_count > 0 && SCH_tasks_G[0].Delay == 0) SCH_tasks_G[0].RunMe = 1;
}

void SCH_Init(void)
{
    ENTER_CRITICAL();
    SCH_count = 0;
    SCH_next_id = 1;
    EXIT_CRITICAL();
}

uint32_t SCH_Add_Task(void (*pFunc)(void), uint32_t DELAY, uint32_t PERIOD)
{
    if (pFunc == 0) return SCH_NO_TASK_ID;

    ENTER_CRITICAL();
    uint32_t id = SCH_next_id;
    uint8_t ok = sch_insert(pFunc, DELAY, PERIOD, id);
    if (ok) {
        SCH_next_id++;
        if (SCH_next_id == SCH_NO_TASK_ID) SCH_next_id = 1;
    }
    EXIT_CRITICAL();

    return ok ? id : SCH_NO_TASK_ID;
}

uint8_t SCH_Delete_Task(uint32_t taskID)
{
    uint8_t found = 0;
    ENTER_CRITICAL();
    for (uint8_t i = 0; i < SCH_count; i++) {
        if (SCH_tasks_G[i].TaskID == taskID) {
            sch_remove_at(i);
            found = 1;
            break;
        }
    }
    EXIT_CRITICAL();
    return found;
}

void SCH_Update(void)
{
    if (SCH_count == 0) return;
    if (SCH_tasks_G[0].Delay > 0) SCH_tasks_G[0].Delay--;
    if (SCH_tasks_G[0].Delay == 0) SCH_tasks_G[0].RunMe = 1;
}

void SCH_Dispatch_Tasks(void)
{
    for (;;) {
        void (*pFunc)(void) = 0;
        uint32_t period = 0, id = 0;

        ENTER_CRITICAL();
        if (SCH_count > 0 && SCH_tasks_G[0].RunMe) {
            pFunc  = SCH_tasks_G[0].pTask;
            period = SCH_tasks_G[0].Period;
            id     = SCH_tasks_G[0].TaskID;
            sch_remove_at(0);
            if (period > 0) sch_insert(pFunc, period, period, id);

        }
        EXIT_CRITICAL();

        if (pFunc == 0) break;
        pFunc();
    }
}
