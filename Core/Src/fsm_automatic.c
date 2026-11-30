#include "fsm_automatic.h"
#include "global.h"
#include "software_timer.h"
#include "traffic_light.h"
#include "lcd.h"

static AutoState_t auto_state = AUTO_RED1_GREEN2;

static void enter_auto_state(AutoState_t next_state) {
    auto_state = next_state;
    switch (auto_state) {
        case AUTO_RED1_GREEN2:
            traffic_light_set(ROAD_1, LIGHT_RED);
            traffic_light_set(ROAD_2, LIGHT_GREEN);
            set_timer(TIMER_TRAFFIC_IDX, time_green_ms);
            lcd_set_cursor(0, 0);
            lcd_send_string("MODE: AUTO      ");
            break;
        case AUTO_RED1_AMBER2:
            traffic_light_set(ROAD_1, LIGHT_RED);
            traffic_light_set(ROAD_2, LIGHT_AMBER);
            set_timer(TIMER_TRAFFIC_IDX, time_amber_ms);
            break;
        case AUTO_GREEN1_RED2:
            traffic_light_set(ROAD_1, LIGHT_GREEN);
            traffic_light_set(ROAD_2, LIGHT_RED);
            set_timer(TIMER_TRAFFIC_IDX, time_green_ms);
            break;
        case AUTO_AMBER1_RED2:
            traffic_light_set(ROAD_1, LIGHT_AMBER);
            traffic_light_set(ROAD_2, LIGHT_RED);
            set_timer(TIMER_TRAFFIC_IDX, time_amber_ms);
            break;
        default:
            auto_state = AUTO_RED1_GREEN2;
            traffic_light_set(ROAD_1, LIGHT_RED);
            traffic_light_set(ROAD_2, LIGHT_GREEN);
            set_timer(TIMER_TRAFFIC_IDX, time_green_ms);
            break;
    }
}

void fsm_automatic_init(void) {
    enter_auto_state(AUTO_RED1_GREEN2);
}

void fsm_automatic_run(void) {
    if (!is_timer_expired(TIMER_TRAFFIC_IDX)) {
        return;
    }

    switch (auto_state) {
        case AUTO_RED1_GREEN2:
            enter_auto_state(AUTO_RED1_AMBER2);
            break;
        case AUTO_RED1_AMBER2:
            enter_auto_state(AUTO_GREEN1_RED2);
            break;
        case AUTO_GREEN1_RED2:
            enter_auto_state(AUTO_AMBER1_RED2);
            break;
        case AUTO_AMBER1_RED2:
            enter_auto_state(AUTO_RED1_GREEN2);
            break;
        default:
            enter_auto_state(AUTO_RED1_GREEN2);
            break;
    }
}

AutoState_t fsm_automatic_get_state(void) {
    return auto_state;
}
