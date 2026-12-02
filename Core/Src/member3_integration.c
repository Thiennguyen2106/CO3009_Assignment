/**
 * @file    member3_integration.c
 * @brief   Member 3 startup orchestration, optional mock input generator, and integration hook.
 */

#include "member3_integration.h"
#include "i2c_scanner.h"
#include "lcd.h"
#include "dht20.h"
#include "lcd_ui.h"

uint8_t member3_init(I2C_HandleTypeDef *hi2c)
{
    I2C_ScanResult_t scan = {
        .found_addrs = {0U},
        .count = 0U,
        .dht20_addr = 0U,
        .lcd_addr = 0U
    };
    uint8_t status_mask = 0U;
    uint8_t target_lcd_addr;

    if (hi2c == NULL) {
        return 0U;
    }

    (void)i2c_scanner_run(hi2c, &scan);
    target_lcd_addr = (scan.lcd_addr != 0U) ? scan.lcd_addr : LCD_I2C_ADDR_DEFAULT;

    if (lcd_init(hi2c, target_lcd_addr) == LCD_OK) {
        status_mask |= MEMBER3_STATUS_LCD_READY;
    }

    if (dht20_init(hi2c) == DHT20_OK) {
        status_mask |= MEMBER3_STATUS_DHT20_READY;
    }

    lcd_ui_init();
    lcd_ui_show_i2c_diag(scan.lcd_addr, scan.dht20_addr);
    lcd_ui_render_all();

    return status_mask;
}

#if (MEMBER3_USE_MOCK_INPUTS == 1)

void member3_mock_input_task(void)
{
    static uint8_t s_step = 0U;

#if (MEMBER3_MOCK_ENV_IF_NO_SENSOR == 1)
    if (dht20_is_valid() != 0U) {
        lcd_ui_use_dht20_env();
    } else {
        lcd_ui_set_env_manual(285, 652, 1U);
    }
#else
    lcd_ui_use_dht20_env();
#endif

    if (s_step < 3U) {
        uint8_t r2 = (uint8_t)(3U - s_step);
        uint8_t r1 = (uint8_t)(r2 + 2U);
        lcd_ui_set_auto(LCD_LIGHT_RED, r1, LCD_LIGHT_GREEN, r2);
    } else if (s_step < 5U) {
        uint8_t rem = (uint8_t)(5U - s_step);
        lcd_ui_set_auto(LCD_LIGHT_RED, rem, LCD_LIGHT_AMBER, rem);
    } else if (s_step < 8U) {
        uint8_t r1 = (uint8_t)(8U - s_step);
        uint8_t r2 = (uint8_t)(r1 + 2U);
        lcd_ui_set_auto(LCD_LIGHT_GREEN, r1, LCD_LIGHT_RED, r2);
    } else if (s_step < 10U) {
        uint8_t rem = (uint8_t)(10U - s_step);
        lcd_ui_set_auto(LCD_LIGHT_AMBER, rem, LCD_LIGHT_RED, rem);
    } else if (s_step < 12U) {
        lcd_ui_set_manual(LCD_LIGHT_RED, LCD_LIGHT_GREEN);
    } else if (s_step < 14U) {
        lcd_ui_set_manual(LCD_LIGHT_GREEN, LCD_LIGHT_RED);
    } else if (s_step < 16U) {
        lcd_ui_set_tuning(LCD_LIGHT_RED, 6U, 6U, 3U, 2U, LCD_TUNE_NOTICE_NONE);
    } else if (s_step == 16U) {
        lcd_ui_set_tuning(LCD_LIGHT_RED, 6U, 6U, 3U, 2U, LCD_TUNE_NOTICE_INVALID);
    } else {
        lcd_ui_set_tuning(LCD_LIGHT_RED, 6U, 6U, 4U, 2U, LCD_TUNE_NOTICE_SAVED);
    }

    s_step = (uint8_t)((s_step + 1U) % 18U);
}

#else /* MEMBER3_USE_MOCK_INPUTS == 0 */

void member3_sync_from_team_globals(void)
{
    lcd_ui_use_dht20_env();
}

#endif /* MEMBER3_USE_MOCK_INPUTS */
