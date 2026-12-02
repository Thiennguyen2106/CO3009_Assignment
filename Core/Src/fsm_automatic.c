#include "fsm_automatic.h"
#include "global.h"
#include "software_timer.h"
#include "traffic_light.h"
#include "lcd_ui.h"

static AutoState_t auto_state = AUTO_RED1_GREEN2;

static void update_auto_lcd(void) {
    uint32_t rem_ms = get_timer_remaining_ms(TIMER_TRAFFIC_IDX);
    uint8_t rem_s = (uint8_t)((rem_ms + 999U) / 1000U);
    uint8_t amb_s = (uint8_t)(time_amber_ms / 1000U);

    switch (auto_state) {
        case AUTO_RED1_GREEN2:
            lcd_ui_set_auto(LCD_LIGHT_RED, (uint8_t)(rem_s + amb_s), LCD_LIGHT_GREEN, rem_s);
            break;
        case AUTO_RED1_AMBER2:
            lcd_ui_set_auto(LCD_LIGHT_RED, rem_s, LCD_LIGHT_AMBER, rem_s);
            break;
        case AUTO_GREEN1_RED2:
            lcd_ui_set_auto(LCD_LIGHT_GREEN, rem_s, LCD_LIGHT_RED, (uint8_t)(rem_s + amb_s));
            break;
        case AUTO_AMBER1_RED2:
            lcd_ui_set_auto(LCD_LIGHT_AMBER, rem_s, LCD_LIGHT_RED, rem_s);
            break;
        default:
            lcd_ui_set_auto(LCD_LIGHT_OFF, 0U, LCD_LIGHT_OFF, 0U);
            break;
    }
}

static void enter_auto_state(AutoState_t next_state) {
    auto_state = next_state;
    switch (auto_state) {
        case AUTO_RED1_GREEN2:
            traffic_light_set(ROAD_1, LIGHT_RED);
            traffic_light_set(ROAD_2, LIGHT_GREEN);
            set_timer(TIMER_TRAFFIC_IDX, time_green_ms);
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
    update_auto_lcd();
}

void fsm_automatic_init(void) {
    enter_auto_state(AUTO_RED1_GREEN2);
}

void fsm_automatic_run(void) {
    if (!is_timer_expired(TIMER_TRAFFIC_IDX)) {
        update_auto_lcd();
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
