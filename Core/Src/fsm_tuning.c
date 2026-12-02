#include "fsm_tuning.h"
#include "global.h"
#include "button.h"
#include "software_timer.h"
#include "traffic_light.h"
#include "lcd_ui.h"

#define TUNING_BLINK_MS   250

static TuningTarget_t tuning_target = TUNING_RED;
static uint32_t temp_red_ms = DEFAULT_RED_MS;
static uint32_t temp_amber_ms = DEFAULT_AMBER_MS;
static uint32_t temp_green_ms = DEFAULT_GREEN_MS;
static uint8_t blink_on = 0;

static LightColor_t target_to_color(TuningTarget_t target) {
    switch (target) {
        case TUNING_RED:   return LIGHT_RED;
        case TUNING_AMBER: return LIGHT_AMBER;
        case TUNING_GREEN: return LIGHT_GREEN;
        default:           return LIGHT_OFF;
    }
}

static LcdLightColor_t target_to_lcd_color(TuningTarget_t target) {
    switch (target) {
        case TUNING_RED:   return LCD_LIGHT_RED;
        case TUNING_AMBER: return LCD_LIGHT_AMBER;
        case TUNING_GREEN: return LCD_LIGHT_GREEN;
        default:           return LCD_LIGHT_OFF;
    }
}

static uint32_t *target_to_ptr(TuningTarget_t target) {
    switch (target) {
        case TUNING_RED:   return &temp_red_ms;
        case TUNING_AMBER: return &temp_amber_ms;
        case TUNING_GREEN: return &temp_green_ms;
        default:           return &temp_red_ms;
    }
}

static void update_tuning_lcd(LcdTuneNotice_t notice) {
    uint8_t editing_s = (uint8_t)(*target_to_ptr(tuning_target) / 1000U);
    uint8_t red_s     = (uint8_t)(temp_red_ms / 1000U);
    uint8_t green_s   = (uint8_t)(temp_green_ms / 1000U);
    uint8_t amber_s   = (uint8_t)(temp_amber_ms / 1000U);

    lcd_ui_set_tuning(target_to_lcd_color(tuning_target), editing_s,
                      red_s, green_s, amber_s, notice);
}

static void apply_tuning_constraints(TuningTarget_t changed) {
    if (changed == TUNING_RED) {
        if (temp_red_ms < 2 * MIN_DURATION_MS) {
            temp_red_ms = 2 * MIN_DURATION_MS;
        }
        if (temp_amber_ms >= temp_red_ms) {
            temp_amber_ms = MIN_DURATION_MS;
        }
        temp_green_ms = temp_red_ms - temp_amber_ms;
    } else {
        if (temp_green_ms + temp_amber_ms > MAX_DURATION_MS) {
            if (changed == TUNING_GREEN) {
                temp_green_ms = MAX_DURATION_MS - temp_amber_ms;
            } else {
                temp_amber_ms = MAX_DURATION_MS - temp_green_ms;
            }
        }
        temp_red_ms = temp_green_ms + temp_amber_ms;
    }
}

static void update_tuning_blink(void) {
    if (!is_timer_expired(TIMER_BLINK_IDX)) {
        return;
    }
    set_timer(TIMER_BLINK_IDX, TUNING_BLINK_MS);
    blink_on = !blink_on;
    LightColor_t color = blink_on ? target_to_color(tuning_target) : LIGHT_OFF;
    traffic_light_set(ROAD_1, color);
    traffic_light_set(ROAD_2, color);
}

void fsm_tuning_init(void) {
    tuning_target = TUNING_RED;
    temp_red_ms = time_red_ms;
    temp_amber_ms = time_amber_ms;
    temp_green_ms = time_green_ms;
    blink_on = 1;
    traffic_light_set(ROAD_1, LIGHT_RED);
    traffic_light_set(ROAD_2, LIGHT_RED);
    set_timer(TIMER_BLINK_IDX, TUNING_BLINK_MS);
    update_tuning_lcd(LCD_TUNE_NOTICE_NONE);

    (void)is_button_pressed(BTN_UP_INDEX);
    (void)is_button_pressed(BTN_DOWN_INDEX);
    (void)is_button_pressed(BTN_CONFIRM_INDEX);
    (void)is_button_long_pressed(BTN_UP_INDEX);
    (void)is_button_long_pressed(BTN_DOWN_INDEX);
}

void fsm_tuning_run(void) {
    update_tuning_blink();

    uint32_t *val = target_to_ptr(tuning_target);

    if (is_button_pressed(BTN_UP_INDEX) || is_button_long_pressed(BTN_UP_INDEX)) {
        if (*val + DURATION_STEP_MS <= MAX_DURATION_MS) {
            *val += DURATION_STEP_MS;
        } else {
            *val = MIN_DURATION_MS;
        }
        apply_tuning_constraints(tuning_target);
        update_tuning_lcd(LCD_TUNE_NOTICE_NONE);
    } else if (is_button_pressed(BTN_DOWN_INDEX) || is_button_long_pressed(BTN_DOWN_INDEX)) {
        if (*val >= MIN_DURATION_MS + DURATION_STEP_MS) {
            *val -= DURATION_STEP_MS;
        } else {
            *val = MAX_DURATION_MS;
        }
        apply_tuning_constraints(tuning_target);
        update_tuning_lcd(LCD_TUNE_NOTICE_NONE);
    } else if (is_button_pressed(BTN_CONFIRM_INDEX)) {
        if (tuning_target == TUNING_GREEN) {
            if ((temp_red_ms == temp_green_ms + temp_amber_ms) &&
                (temp_green_ms >= MIN_DURATION_MS) &&
                (temp_amber_ms >= MIN_DURATION_MS)) {
                time_red_ms = temp_red_ms;
                time_amber_ms = temp_amber_ms;
                time_green_ms = temp_green_ms;
                tuning_target = TUNING_RED;
                if (blink_on) {
                    traffic_light_set(ROAD_1, LIGHT_RED);
                    traffic_light_set(ROAD_2, LIGHT_RED);
                }
                update_tuning_lcd(LCD_TUNE_NOTICE_SAVED);
            } else {
                update_tuning_lcd(LCD_TUNE_NOTICE_INVALID);
            }
        } else {
            tuning_target = (TuningTarget_t)(tuning_target + 1);
            if (blink_on) {
                LightColor_t color = target_to_color(tuning_target);
                traffic_light_set(ROAD_1, color);
                traffic_light_set(ROAD_2, color);
            }
            update_tuning_lcd(LCD_TUNE_NOTICE_NONE);
        }
    }
}

TuningTarget_t fsm_tuning_get_target(void) {
    return tuning_target;
}

uint32_t fsm_tuning_get_temp_value_ms(void) {
    return *target_to_ptr(tuning_target);
}
