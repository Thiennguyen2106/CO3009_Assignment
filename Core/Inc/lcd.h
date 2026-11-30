/**
 * @file    lcd.h
 * @brief   PCF8574 I2C 16x2 HD44780 LCD driver (HAL-backed).
 * @note    CO3009 Course Project - Member 3 (XNUCLEO-F103RB).
 */

#ifndef INC_LCD_H_
#define INC_LCD_H_

#include <stdint.h>
#include "stm32f1xx_hal.h"

#ifdef __cplusplus
extern "C" {
#endif

#define LCD_COLS              16U
#define LCD_ROWS              2U
/** Common PCF8574 7-bit LCD addresses: 0x21 (HCMUT kit), 0x27, or 0x3F. */
#define LCD_I2C_ADDR_DEFAULT  0x21U
#define LCD_I2C_TIMEOUT_MS    20U

typedef enum {
    LCD_OK = 0,
    LCD_ERR_NULL,
    LCD_ERR_I2C,
    LCD_ERR_NOT_INIT
} LcdStatus_t;

/**
 * @brief  Initialize HD44780 16x2 LCD in 4-bit mode via PCF8574.
 * @note   Uses HAL_Delay during power-on init only; call before scheduler starts.
 * @param  hi2c       Pointer to initialized HAL I2C handle.
 * @param  addr_7bit  7-bit I2C address of PCF8574 (e.g. 0x21, 0x27, 0x3F).
 * @return LcdStatus_t status code.
 */
LcdStatus_t lcd_init(I2C_HandleTypeDef *hi2c, uint8_t addr_7bit);

/**
 * @brief  Auto-detect LCD address via I2C scanner and initialize LCD.
 * @param  hi2c               Pointer to initialized HAL I2C handle.
 * @param  fallback_addr_7bit Fallback 7-bit address if scan finds none.
 * @return LcdStatus_t status code.
 */
LcdStatus_t lcd_init_auto(I2C_HandleTypeDef *hi2c, uint8_t fallback_addr_7bit);

/**
 * @brief  Return the active 7-bit LCD I2C address.
 */
uint8_t lcd_get_address(void);

/**
 * @brief  Return 1U if LCD is initialized, 0U otherwise.
 */
uint8_t lcd_is_initialized(void);

/**
 * @brief  Clear entire LCD display and return cursor to (0, 0).
 * @note   Uses HAL_Delay(2); intended for initialization or hardware tests only,
 *         not inside periodic scheduler tasks.
 */
LcdStatus_t lcd_clear(void);

/**
 * @brief  Move cursor to (row, col) without blocking delays.
 * @param  row  Row index (0..LCD_ROWS-1). Clamped if out of range.
 * @param  col  Column index (0..LCD_COLS-1). Clamped if out of range.
 */
LcdStatus_t lcd_set_cursor(uint8_t row, uint8_t col);

/**
 * @brief  Write a single character at the current cursor position (non-blocking).
 */
LcdStatus_t lcd_send_char(char ch);

/**
 * @brief  Write a NUL-terminated string starting at the current cursor (non-blocking).
 */
LcdStatus_t lcd_send_string(const char *str);

/**
 * @brief  Overwrite a full 16-char row starting at (row, 0), space-padded (non-blocking).
 * @note   Recommended for scheduler tasks instead of lcd_clear() to avoid flicker.
 */
LcdStatus_t lcd_write_line(uint8_t row, const char *str);

/**
 * @brief  Format and print a signed 32-bit integer at the current cursor (non-blocking).
 */
LcdStatus_t lcd_send_int(int32_t value);

/**
 * @brief  Format and print a floating-point number without printf float support.
 * @param  value     Value to print.
 * @param  decimals  Number of fractional digits (0..2).
 */
LcdStatus_t lcd_send_float(float value, uint8_t decimals);

/**
 * @brief  Control LCD backlight bit on PCF8574 (non-blocking).
 * @param  on  Non-zero to turn backlight on, 0 to turn off.
 */
LcdStatus_t lcd_set_backlight(uint8_t on);

#ifdef __cplusplus
}
#endif

#endif /* INC_LCD_H_ */
