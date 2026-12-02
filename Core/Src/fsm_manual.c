#include "fsm_manual.h"
#include "fsm_automatic.h"
#include "global.h"
#include "button.h"
#include "traffic_light.h"
#include "lcd_ui.h"

static ManualState_t manual_state = MAN_RED1_GREEN2;

static void apply_manual_state(ManualState_t next_state) {
    manual_state = next_state;
    switch (manual_state) {
        case MAN_RED1_GREEN2:
            traffic_light_set(ROAD_1, LIGHT_RED);
            traffic_light_set(ROAD_2, LIGHT_GREEN);
            lcd_ui_set_manual(LCD_LIGHT_RED, LCD_LIGHT_GREEN);
            break;
        case MAN_RED1_AMBER2:
            traffic_light_set(ROAD_1, LIGHT_RED);
            traffic_light_set(ROAD_2, LIGHT_AMBER);
            lcd_ui_set_manual(LCD_LIGHT_RED, LCD_LIGHT_AMBER);
            break;
        case MAN_GREEN1_RED2:
            traffic_light_set(ROAD_1, LIGHT_GREEN);
            traffic_light_set(ROAD_2, LIGHT_RED);
            lcd_ui_set_manual(LCD_LIGHT_GREEN, LCD_LIGHT_RED);
            break;
        case MAN_AMBER1_RED2:
            traffic_light_set(ROAD_1, LIGHT_AMBER);
            traffic_light_set(ROAD_2, LIGHT_RED);
            lcd_ui_set_manual(LCD_LIGHT_AMBER, LCD_LIGHT_RED);
            break;
        default:
            manual_state = MAN_RED1_GREEN2;
            traffic_light_set(ROAD_1, LIGHT_RED);
            traffic_light_set(ROAD_2, LIGHT_GREEN);
            lcd_ui_set_manual(LCD_LIGHT_RED, LCD_LIGHT_GREEN);
            break;
    }
}

void fsm_manual_init(void) {
    /* Giữ đúng pha đèn vừa chạy ở chế độ Automatic */
    switch (fsm_automatic_get_state()) {
        case AUTO_RED1_GREEN2:
            apply_manual_state(MAN_RED1_GREEN2);
            break;
        case AUTO_RED1_AMBER2:
            apply_manual_state(MAN_RED1_AMBER2);
            break;
        case AUTO_GREEN1_RED2:
            apply_manual_state(MAN_GREEN1_RED2);
            break;
        case AUTO_AMBER1_RED2:
            apply_manual_state(MAN_AMBER1_RED2);
            break;
        default:
            apply_manual_state(MAN_RED1_GREEN2);
            break;
    }

    /* Xóa cờ nút nhấn thừa trước khi bắt đầu nhận lệnh ở Manual */
    (void)is_button_pressed(BTN_UP_INDEX);
    (void)is_button_pressed(BTN_DOWN_INDEX);
    (void)is_button_pressed(BTN_CONFIRM_INDEX);
    (void)is_button_long_pressed(BTN_UP_INDEX);
    (void)is_button_long_pressed(BTN_DOWN_INDEX);
}

void fsm_manual_run(void) {
    /* Chỉ BTN_2 (UP) tiến pha và BTN_3 (DOWN) lùi pha */
    if (is_button_pressed(BTN_UP_INDEX)) {
        ManualState_t next = (ManualState_t)((manual_state + 1) % 4);
        apply_manual_state(next);
    } else if (is_button_pressed(BTN_DOWN_INDEX)) {
        ManualState_t prev = (ManualState_t)((manual_state + 3) % 4);
        apply_manual_state(prev);
    }

    /* BTN_4 (CONFIRM) không đổi pha ở Manual, chỉ đọc để xóa cờ bấm thừa */
    (void)is_button_pressed(BTN_CONFIRM_INDEX);
}

ManualState_t fsm_manual_get_state(void) {
    return manual_state;
}
