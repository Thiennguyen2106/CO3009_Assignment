#ifndef INC_FSM_MANUAL_H_
#define INC_FSM_MANUAL_H_

typedef enum {
    MAN_RED1_GREEN2 = 0,
    MAN_RED1_AMBER2,
    MAN_GREEN1_RED2,
    MAN_AMBER1_RED2
} ManualState_t;

void fsm_manual_init(void);
void fsm_manual_run(void);
ManualState_t fsm_manual_get_state(void);

#endif
