/**
 * @file    lcd_ui.h
 * @brief   Hardware-independent 16x2 LCD UI layer for the 3 traffic-light modes.
 * @note    Deliberately includes ONLY <stdint.h> (NO HAL/driver headers) so Member 2's
 *          fsm_*.c files can include it without introducing HAL dependencies.
 *          CO3009 Course Project - Member 3.
 */

#ifndef INC_LCD_UI_H_
#define INC_LCD_UI_H_

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    LCD_UI_MODE_STARTUP = 0,
    LCD_UI_MODE_AUTO,
    LCD_UI_MODE_MANUAL,
    LCD_UI_MODE_TUNING,
    LCD_UI_MODE_DIAG_I2C
} LcdUiMode_t;

typedef enum {
    LCD_LIGHT_OFF = 0,
    LCD_LIGHT_RED,
    LCD_LIGHT_AMBER,
    LCD_LIGHT_GREEN
} LcdLightColor_t;

typedef enum {
    LCD_TUNE_NOTICE_NONE = 0,
    LCD_TUNE_NOTICE_SAVED,
    LCD_TUNE_NOTICE_INVALID
} LcdTuneNotice_t;

/**
 * @brief  Initialize LCD UI state and display the startup screen.
 */
void lcd_ui_init(void);

/**
 * @brief  Force full 2-line redraw across subsequent lcd_ui_render() / lcd_ui_task() calls.
 */
void lcd_ui_force_refresh(void);

/**
 * @brief  Switch UI to startup banner screen.
 */
void lcd_ui_show_startup(void);

/**
 * @brief  Switch UI to I2C diagnostic screen showing detected 7-bit addresses.
 * @param  lcd_addr  7-bit LCD address (0 if not found).
 * @param  dht_addr  7-bit DHT20 address (0 if not found).
 */
void lcd_ui_show_i2c_diag(uint8_t lcd_addr, uint8_t dht_addr);

/**
 * @brief  Update UI data for Automatic mode (countdown + road states).
 * @param  road1   Current color of Road 1.
 * @param  cnt1_s  Remaining seconds of Road 1 (clamped 0..99).
 * @param  road2   Current color of Road 2.
 * @param  cnt2_s  Remaining seconds of Road 2 (clamped 0..99).
 */
void lcd_ui_set_auto(LcdLightColor_t road1, uint8_t cnt1_s,
                     LcdLightColor_t road2, uint8_t cnt2_s);

/**
 * @brief  Update UI data for Manual mode.
 * @param  road1  Current color of Road 1.
 * @param  road2  Current color of Road 2.
 */
void lcd_ui_set_manual(LcdLightColor_t road1, LcdLightColor_t road2);

/**
 * @brief  Update UI data for Timing Adjustment (Tuning) mode.
 * @param  selected_light  Light currently being edited (RED/GREEN/AMBER).
 * @param  editing_s       Draft duration in seconds being edited (clamped 0..99).
 * @param  red_s           Configured/draft Red duration in seconds.
 * @param  green_s         Configured/draft Green duration in seconds.
 * @param  amber_s         Configured/draft Amber duration in seconds.
 * @param  notice          Status/validation notice on row 1.
 */
void lcd_ui_set_tuning(LcdLightColor_t selected_light, uint8_t editing_s,
                       uint8_t red_s, uint8_t green_s, uint8_t amber_s,
                       LcdTuneNotice_t notice);

/**
 * @brief  Override temperature & humidity manually (useful for UI tests without sensor).
 * @param  temp_x10  Temperature in tenths of degC (e.g. 285 -> 28.5C).
 * @param  humi_x10  Humidity in tenths of %RH (e.g. 652 -> 65.2%).
 * @param  valid     Non-zero if values are valid, 0 to show "--.-".
 */
void lcd_ui_set_env_manual(int16_t temp_x10, int16_t humi_x10, uint8_t valid);

/**
 * @brief  Restore automatic reading of environment values from DHT20 driver.
 */
void lcd_ui_use_dht20_env(void);

/**
 * @brief  Render at most ONE changed LCD row per call (< 8 ms I2C occupancy at 100 kHz).
 */
void lcd_ui_render(void);

/**
 * @brief  Render both LCD rows immediately (for init-time use BEFORE scheduler starts).
 */
void lcd_ui_render_all(void);

/**
 * @brief  Periodic scheduler task: sync DHT20 environment data and render LCD UI.
 */
void lcd_ui_task(void);

#ifdef __cplusplus
}
#endif

#endif /* INC_LCD_UI_H_ */
