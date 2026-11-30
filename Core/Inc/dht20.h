/**
 * @file    dht20.h
 * @brief   Aosong DHT20 I2C temperature & humidity driver with non-blocking FSM.
 * @note    CO3009 Course Project - Member 3 (XNUCLEO-F103RB).
 */

#ifndef INC_DHT20_H_
#define INC_DHT20_H_

#include <stdint.h>
#include "stm32f1xx_hal.h"

#ifdef __cplusplus
extern "C" {
#endif

#define DHT20_I2C_ADDR_7BIT              0x38U
#define DHT20_I2C_TIMEOUT_MS             20U
#define DHT20_MEAS_WAIT_MS               80U
#define DHT20_DEFAULT_TASK_PERIOD_MS     100U
#define DHT20_DEFAULT_SAMPLE_INTERVAL_MS 2000U
#define DHT20_MAX_CONSEC_ERRORS          3U

typedef enum {
    DHT20_OK = 0,
    DHT20_BUSY,
    DHT20_ERR_NULL,
    DHT20_ERR_NOT_INIT,
    DHT20_ERR_I2C,
    DHT20_ERR_NOT_CALIB,
    DHT20_ERR_CRC,
    DHT20_ERR_TIMEOUT
} Dht20Status_t;

typedef struct {
    float temperature;
    float humidity;
    int16_t temp_x10;
    int16_t humi_x10;
    uint8_t valid;
    Dht20Status_t last_status;
    uint32_t sample_count;
    uint32_t error_count;
} Dht20Data_t;

/**
 * @brief  Initialize and verify DHT20 calibration registers (call before scheduler starts).
 * @note   Uses HAL_Delay during initialization only. Stores hi2c for later non-blocking recovery.
 * @param  hi2c  Pointer to initialized HAL I2C handle.
 * @return Dht20Status_t status code.
 */
Dht20Status_t dht20_init(I2C_HandleTypeDef *hi2c);

/**
 * @brief  Trigger a DHT20 measurement (non-blocking, sends 0xAC 0x33 0x00).
 */
Dht20Status_t dht20_trigger_measurement(void);

/**
 * @brief  Read 7 bytes from DHT20, check BUSY & CRC-8, and update cached values (non-blocking).
 */
Dht20Status_t dht20_read_measurement(void);

/**
 * @brief  Configure task call period and sampling interval for dht20_task().
 * @param  task_period_ms     Scheduler period at which dht20_task() is called (e.g. 100 ms).
 * @param  sample_interval_ms Interval between measurements (e.g. 2000 ms).
 */
void dht20_set_timing(uint32_t task_period_ms, uint32_t sample_interval_ms);

/**
 * @brief  Periodic non-blocking DHT20 scheduler task (zero HAL_Delay).
 *         Includes automatic non-blocking re-initialization if initial probe failed.
 * @note   Schedule every DHT20_DEFAULT_TASK_PERIOD_MS (100 ms = 10 ticks at 10 ms tick).
 */
void dht20_task(void);

/**
 * @brief  One-shot collection task wrapper for scheduler (calls dht20_read_measurement).
 */
void dht20_collect_oneshot_task(void);

/**
 * @brief  Blocking measurement helper for standalone Step 3 hardware testing ONLY.
 * @note   Do NOT call inside scheduler tasks.
 */
Dht20Status_t dht20_read_blocking(float *temp_out, float *humi_out);

/* Cached value getters (safe to call from UI/FSM without triggering I2C) */
float dht20_get_temperature(void);
float dht20_get_humidity(void);
int16_t dht20_get_temperature_x10(void);
int16_t dht20_get_humidity_x10(void);
uint8_t dht20_is_valid(void);
Dht20Status_t dht20_get_last_status(void);
Dht20Data_t dht20_get_data(void);

#ifdef __cplusplus
}
#endif

#endif /* INC_DHT20_H_ */
