#ifndef INC_GLOBAL_H_
#define INC_GLOBAL_H_

#include <stdint.h>

typedef enum {
    MODE_INIT = 0,
    MODE_AUTOMATIC,
    MODE_MANUAL,
    MODE_TUNING
} SystemMode_t;

typedef enum {
    LIGHT_OFF = 0,
    LIGHT_GREEN,
    LIGHT_AMBER,
    LIGHT_RED
} LightColor_t;

typedef enum {
    AUTO_INIT = 0,
    AUTO_RED1_GREEN2,
    AUTO_RED1_AMBER2,
    AUTO_GREEN1_RED2,
    AUTO_AMBER1_RED2
} AutoState_t;

typedef enum {
    MANUAL_INIT = 0,
    MANUAL_RED1_GREEN2,
    MANUAL_GREEN1_RED2,
    MANUAL_ALL_RED
} ManualState_t;

typedef enum {
    TUNING_INIT = 0,
    TUNING_CONFIG_RED,
    TUNING_CONFIG_AMBER,
    TUNING_CONFIG_GREEN
} TuningState_t;

extern SystemMode_t current_mode;
extern AutoState_t current_auto_state;
extern ManualState_t current_manual_state;
extern TuningState_t current_tuning_state;

extern uint32_t red_duration;
extern uint32_t green_duration;
extern uint32_t amber_duration;

extern float current_temperature;
extern float current_humidity;

void global_init(void);

#endif
