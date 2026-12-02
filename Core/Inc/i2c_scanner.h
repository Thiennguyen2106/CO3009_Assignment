/**
 * @file    i2c_scanner.h
 * @brief   I2C bus scanner for detecting DHT20 and PCF8574 LCD addresses.
 * @note    CO3009 Course Project - Member 3 (XNUCLEO-F103RB).
 */

#ifndef INC_I2C_SCANNER_H_
#define INC_I2C_SCANNER_H_

#include <stdint.h>
#include "stm32f1xx_hal.h"

#ifdef __cplusplus
extern "C" {
#endif

#define I2C_SCANNER_MAX_DEVICES 8U
#define I2C_SCANNER_TIMEOUT_MS  10U
#define I2C_SCANNER_DHT20_ADDR  0x38U

typedef struct {
    uint8_t found_addrs[I2C_SCANNER_MAX_DEVICES];
    uint8_t count;
    uint8_t dht20_addr;
    uint8_t lcd_addr;
} I2C_ScanResult_t;

/**
 * @brief Global scan result for CubeIDE Live Expressions / breakpoint inspection.
 */
extern volatile I2C_ScanResult_t g_i2c_scan_result;

/**
 * @brief  Scan 7-bit I2C addresses (1..127) on the specified I2C handle.
 * @param  hi2c   Pointer to initialized HAL I2C handle (e.g. &hi2c1).
 * @param  result Optional output pointer (may be NULL).
 * @return Number of responding I2C devices found (capped at I2C_SCANNER_MAX_DEVICES in array).
 */
uint8_t i2c_scanner_run(I2C_HandleTypeDef *hi2c, I2C_ScanResult_t *result);

/**
 * @brief  Scan the bus and return the detected LCD 7-bit address, or fallback_addr.
 * @param  hi2c          Pointer to initialized HAL I2C handle.
 * @param  fallback_addr Default 7-bit LCD address to use if none detected.
 * @return 7-bit LCD I2C address.
 */
uint8_t i2c_scanner_detect_lcd_addr(I2C_HandleTypeDef *hi2c, uint8_t fallback_addr);

/**
 * @brief  Probe a single 7-bit I2C device address.
 * @param  hi2c       Pointer to initialized HAL I2C handle.
 * @param  addr_7bit  7-bit I2C address.
 * @return 1U if device responds ACK, 0U otherwise.
 */
uint8_t i2c_scanner_is_device_ready(I2C_HandleTypeDef *hi2c, uint8_t addr_7bit);

#ifdef __cplusplus
}
#endif

#endif /* INC_I2C_SCANNER_H_ */
