/**
 * @file    member3_integration.h
 * @brief   Member 3 initialization, team integration hook, and optional mock inputs.
 * @note    Set MEMBER3_USE_MOCK_INPUTS to 0 when integrated with Member 1 & Member 2.
 *
 * ---------------------------------------------------------------------------
 * Quick main.c snippet for Member 1 (with 10 ms scheduler tick):
 *
 *   // USER CODE BEGIN 2
 *   SCH_Init();
 *   member3_init(&hi2c1);
 *   SCH_Add_Task(dht20_task, 2, 10);    // 100 ms poll FSM (2 s sample interval)
 *   SCH_Add_Task(lcd_ui_task, 5, 10);   // 100 ms LCD refresh (1 row max per call, < 8 ms)
 *   #if (MEMBER3_USE_MOCK_INPUTS == 1)
 *   SCH_Add_Task(member3_mock_input_task, 200, 100); // 1000 ms demo after 2 s diag
 *   #endif
 *   // USER CODE END 2
 * ---------------------------------------------------------------------------
 */

#ifndef INC_MEMBER3_INTEGRATION_H_
#define INC_MEMBER3_INTEGRATION_H_

#include <stdint.h>
#include "stm32f1xx_hal.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * 1 = Enable temporary mock traffic states so Member 3 can test LCD + DHT20 standalone.
 * 0 = Disable mock inputs (default for integrated team firmware).
 */
#ifndef MEMBER3_USE_MOCK_INPUTS
#define MEMBER3_USE_MOCK_INPUTS 0
#endif

/**
 * 1 = If DHT20 is disconnected/invalid during mock mode, show fallback mock temp/humi
 *     (real DHT20 automatically takes over as soon as dht20_is_valid() == 1).
 */
#ifndef MEMBER3_MOCK_ENV_IF_NO_SENSOR
#define MEMBER3_MOCK_ENV_IF_NO_SENSOR 1
#endif

#define MEMBER3_STATUS_LCD_READY   0x01U
#define MEMBER3_STATUS_DHT20_READY 0x02U

/**
 * @brief  Scan I2C bus, initialize LCD & DHT20, and show I2C diagnostic screen.
 * @param  hi2c  Pointer to initialized HAL I2C handle (typically &hi2c1).
 * @return Bitmask of MEMBER3_STATUS_LCD_READY | MEMBER3_STATUS_DHT20_READY.
 */
uint8_t member3_init(I2C_HandleTypeDef *hi2c);

#if (MEMBER3_USE_MOCK_INPUTS == 1)
/**
 * @brief  Temporary 1000 ms task simulating Auto -> Manual -> Tuning states on LCD.
 * @note   Used only when MEMBER3_USE_MOCK_INPUTS == 1.
 */
void member3_mock_input_task(void);
#else
/**
 * @brief  Restore DHT20 environment source (FSMs call lcd_ui_set_*() directly).
 */
void member3_sync_from_team_globals(void);
#endif

#ifdef __cplusplus
}
#endif

#endif /* INC_MEMBER3_INTEGRATION_H_ */
