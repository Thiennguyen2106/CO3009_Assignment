#ifndef INC_FSM_AUTOMATIC_H_
#define INC_FSM_AUTOMATIC_H_

typedef enum {
    AUTO_RED1_GREEN2 = 0,
    AUTO_RED1_AMBER2,
    AUTO_GREEN1_RED2,
    AUTO_AMBER1_RED2
} AutoState_t;

void fsm_automatic_init(void);
void fsm_automatic_run(void);
AutoState_t fsm_automatic_get_state(void);

#endif
