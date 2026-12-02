/**
 * @file    i2c_scanner.c
 * @brief   I2C bus scanner implementation for DHT20 and PCF8574 LCD detection.
 */

#include "i2c_scanner.h"

volatile I2C_ScanResult_t g_i2c_scan_result = {
    .found_addrs = {0U},
    .count = 0U,
    .dht20_addr = 0U,
    .lcd_addr = 0U
};

static uint8_t is_pcf8574_range(uint8_t addr_7bit)
{
    if ((addr_7bit >= 0x20U) && (addr_7bit <= 0x27U)) {
        return 1U;
    }
    if ((addr_7bit >= 0x39U) && (addr_7bit <= 0x3FU)) {
        return 1U;
    }
    return 0U;
}

uint8_t i2c_scanner_is_device_ready(I2C_HandleTypeDef *hi2c, uint8_t addr_7bit)
{
    if ((hi2c == NULL) || (addr_7bit == 0U) || (addr_7bit > 127U)) {
        return 0U;
    }

    if (HAL_I2C_IsDeviceReady(hi2c, (uint16_t)(addr_7bit << 1U), 1U, I2C_SCANNER_TIMEOUT_MS) == HAL_OK) {
        return 1U;
    }
    return 0U;
}

uint8_t i2c_scanner_run(I2C_HandleTypeDef *hi2c, I2C_ScanResult_t *result)
{
    I2C_ScanResult_t local_res = {
        .found_addrs = {0U},
        .count = 0U,
        .dht20_addr = 0U,
        .lcd_addr = 0U
    };
    uint8_t first_non_dht = 0U;

    if (hi2c != NULL) {
        for (uint8_t addr = 1U; addr < 128U; addr++) {
            if (HAL_I2C_IsDeviceReady(hi2c, (uint16_t)(addr << 1U), 1U, I2C_SCANNER_TIMEOUT_MS) == HAL_OK) {
                if (local_res.count < I2C_SCANNER_MAX_DEVICES) {
                    local_res.found_addrs[local_res.count] = addr;
                    local_res.count++;
                }

                if (addr == I2C_SCANNER_DHT20_ADDR) {
                    local_res.dht20_addr = addr;
                } else {
                    if (first_non_dht == 0U) {
                        first_non_dht = addr;
                    }
                    if ((local_res.lcd_addr == 0U) && (is_pcf8574_range(addr) != 0U)) {
                        local_res.lcd_addr = addr;
                    }
                }
            }
        }

        if (local_res.lcd_addr == 0U) {
            local_res.lcd_addr = first_non_dht;
        }
    }

    for (uint8_t i = 0U; i < I2C_SCANNER_MAX_DEVICES; i++) {
        g_i2c_scan_result.found_addrs[i] = local_res.found_addrs[i];
    }
    g_i2c_scan_result.count = local_res.count;
    g_i2c_scan_result.dht20_addr = local_res.dht20_addr;
    g_i2c_scan_result.lcd_addr = local_res.lcd_addr;

    if (result != NULL) {
        *result = local_res;
    }

    return local_res.count;
}

uint8_t i2c_scanner_detect_lcd_addr(I2C_HandleTypeDef *hi2c, uint8_t fallback_addr)
{
    I2C_ScanResult_t res;
    (void)i2c_scanner_run(hi2c, &res);
    return (res.lcd_addr != 0U) ? res.lcd_addr : fallback_addr;
}
