/**
 * @file    dht20.c
 * @brief   Aosong DHT20 I2C driver and non-blocking scheduler task implementation.
 */

#include "dht20.h"

#define DHT20_CMD_STATUS       0x71U
#define DHT20_CMD_TRIGGER      0xACU
#define DHT20_TRIG_PARAM1      0x33U
#define DHT20_TRIG_PARAM2      0x00U
#define DHT20_STATUS_CALIB_MSK 0x18U
#define DHT20_STATUS_BUSY_MSK  0x80U
#define DHT20_MAX_BUSY_RETRIES 3U

typedef enum {
    DHT20_FSM_IDLE = 0,
    DHT20_FSM_WAIT_MEAS
} Dht20FsmState_t;

typedef enum {
    DHT20_REINIT_WAIT = 0,
    DHT20_REINIT_REG_START,
    DHT20_REINIT_REG_READ,
    DHT20_REINIT_REG_WRITE,
    DHT20_REINIT_VERIFY
} Dht20ReinitState_t;

static I2C_HandleTypeDef *s_hi2c = NULL;
static uint8_t s_initialized = 0U;

static Dht20Data_t s_data = {
    .temperature = 0.0f,
    .humidity = 0.0f,
    .temp_x10 = 0,
    .humi_x10 = 0,
    .valid = 0U,
    .last_status = DHT20_ERR_NOT_INIT,
    .sample_count = 0U,
    .error_count = 0U
};

static Dht20FsmState_t s_fsm_state = DHT20_FSM_IDLE;
static uint32_t s_task_period_ms = DHT20_DEFAULT_TASK_PERIOD_MS;
static uint32_t s_sample_interval_ms = DHT20_DEFAULT_SAMPLE_INTERVAL_MS;
static uint32_t s_elapsed_ms = 0U;
static uint8_t s_first_run = 1U;
static uint8_t s_busy_retries = 0U;
static uint8_t s_consec_errors = 0U;

static Dht20ReinitState_t s_reinit_state = DHT20_REINIT_WAIT;
static uint32_t s_reinit_elapsed_ms = 0U;
static uint8_t s_reinit_first_probe = 1U;
static uint8_t s_reinit_reg_idx = 0U;
static uint8_t s_reinit_rx_buf[3] = {0U, 0U, 0U};

static const uint8_t s_calib_regs[3] = {0x1BU, 0x1CU, 0x1EU};

static void dht20_reinit_reset_to_wait(void);

static void dht20_record_error(Dht20Status_t err)
{
    s_data.error_count++;
    s_data.last_status = err;
    if (s_consec_errors < DHT20_MAX_CONSEC_ERRORS) {
        s_consec_errors++;
    }
    if (s_consec_errors >= DHT20_MAX_CONSEC_ERRORS) {
        s_data.valid = 0U;
        s_initialized = 0U;
        s_fsm_state = DHT20_FSM_IDLE;
        s_elapsed_ms = 0U;
        s_reinit_first_probe = 0U;
        dht20_reinit_reset_to_wait();
    }
}

static uint8_t dht20_crc8(const uint8_t *data, uint8_t len)
{
    uint8_t crc = 0xFFU;
    uint8_t i;
    uint8_t bit;

    for (i = 0U; i < len; i++) {
        crc ^= data[i];
        for (bit = 0U; bit < 8U; bit++) {
            if ((crc & 0x80U) != 0U) {
                crc = (uint8_t)((crc << 1U) ^ 0x31U);
            } else {
                crc = (uint8_t)(crc << 1U);
            }
        }
    }
    return crc;
}

static Dht20Status_t dht20_read_status_byte(uint8_t *status_out)
{
    uint8_t cmd = DHT20_CMD_STATUS;

    if (s_hi2c == NULL) {
        return DHT20_ERR_NULL;
    }

    if (HAL_I2C_Master_Transmit(s_hi2c, (uint16_t)(DHT20_I2C_ADDR_7BIT << 1U), &cmd, 1U, DHT20_I2C_TIMEOUT_MS) != HAL_OK) {
        return DHT20_ERR_I2C;
    }
    if (HAL_I2C_Master_Receive(s_hi2c, (uint16_t)(DHT20_I2C_ADDR_7BIT << 1U), status_out, 1U, DHT20_I2C_TIMEOUT_MS) != HAL_OK) {
        return DHT20_ERR_I2C;
    }
    return DHT20_OK;
}

static Dht20Status_t dht20_reset_reg(uint8_t reg)
{
    uint8_t tx_buf[3];
    uint8_t rx_buf[3];

    tx_buf[0] = reg;
    tx_buf[1] = 0x00U;
    tx_buf[2] = 0x00U;

    if (HAL_I2C_Master_Transmit(s_hi2c, (uint16_t)(DHT20_I2C_ADDR_7BIT << 1U), tx_buf, 3U, DHT20_I2C_TIMEOUT_MS) != HAL_OK) {
        return DHT20_ERR_I2C;
    }
    HAL_Delay(5U);

    if (HAL_I2C_Master_Receive(s_hi2c, (uint16_t)(DHT20_I2C_ADDR_7BIT << 1U), rx_buf, 3U, DHT20_I2C_TIMEOUT_MS) != HAL_OK) {
        return DHT20_ERR_I2C;
    }
    HAL_Delay(10U);

    tx_buf[0] = (uint8_t)(0xB0U | reg);
    tx_buf[1] = rx_buf[1];
    tx_buf[2] = rx_buf[2];

    if (HAL_I2C_Master_Transmit(s_hi2c, (uint16_t)(DHT20_I2C_ADDR_7BIT << 1U), tx_buf, 3U, DHT20_I2C_TIMEOUT_MS) != HAL_OK) {
        return DHT20_ERR_I2C;
    }
    HAL_Delay(10U);

    return DHT20_OK;
}

static void dht20_reinit_reset_to_wait(void)
{
    s_reinit_state = DHT20_REINIT_WAIT;
    s_reinit_elapsed_ms = 0U;
    s_reinit_reg_idx = 0U;
}

static void dht20_reinit_step(void)
{
    uint8_t status = 0U;
    uint8_t tx_buf[3];
    Dht20Status_t st;

    if (s_hi2c == NULL) {
        return;
    }

    switch (s_reinit_state) {
    case DHT20_REINIT_WAIT:
        if (s_reinit_first_probe != 0U) {
            s_reinit_first_probe = 0U;
            s_reinit_elapsed_ms = s_sample_interval_ms;
        } else {
            s_reinit_elapsed_ms += s_task_period_ms;
        }

        if (s_reinit_elapsed_ms < s_sample_interval_ms) {
            break;
        }

        s_reinit_elapsed_ms = 0U;
        st = dht20_read_status_byte(&status);
        if (st != DHT20_OK) {
            s_data.last_status = st;
            break;
        }

        if ((status & DHT20_STATUS_CALIB_MSK) == DHT20_STATUS_CALIB_MSK) {
            s_initialized = 1U;
            s_fsm_state = DHT20_FSM_IDLE;
            s_first_run = 1U;
            s_elapsed_ms = 0U;
            s_consec_errors = 0U;
            s_data.last_status = DHT20_OK;
        } else {
            s_reinit_reg_idx = 0U;
            s_reinit_state = DHT20_REINIT_REG_START;
        }
        break;

    case DHT20_REINIT_REG_START:
        tx_buf[0] = s_calib_regs[s_reinit_reg_idx];
        tx_buf[1] = 0x00U;
        tx_buf[2] = 0x00U;
        if (HAL_I2C_Master_Transmit(s_hi2c, (uint16_t)(DHT20_I2C_ADDR_7BIT << 1U), tx_buf, 3U, DHT20_I2C_TIMEOUT_MS) == HAL_OK) {
            s_reinit_state = DHT20_REINIT_REG_READ;
        } else {
            s_data.last_status = DHT20_ERR_I2C;
            dht20_reinit_reset_to_wait();
        }
        break;

    case DHT20_REINIT_REG_READ:
        if (HAL_I2C_Master_Receive(s_hi2c, (uint16_t)(DHT20_I2C_ADDR_7BIT << 1U), s_reinit_rx_buf, 3U, DHT20_I2C_TIMEOUT_MS) != HAL_OK) {
            s_data.last_status = DHT20_ERR_I2C;
            dht20_reinit_reset_to_wait();
        } else {
            s_reinit_state = DHT20_REINIT_REG_WRITE;
        }
        break;

    case DHT20_REINIT_REG_WRITE:
        tx_buf[0] = (uint8_t)(0xB0U | s_calib_regs[s_reinit_reg_idx]);
        tx_buf[1] = s_reinit_rx_buf[1];
        tx_buf[2] = s_reinit_rx_buf[2];
        if (HAL_I2C_Master_Transmit(s_hi2c, (uint16_t)(DHT20_I2C_ADDR_7BIT << 1U), tx_buf, 3U, DHT20_I2C_TIMEOUT_MS) != HAL_OK) {
            s_data.last_status = DHT20_ERR_I2C;
            dht20_reinit_reset_to_wait();
            break;
        }

        s_reinit_reg_idx++;
        if (s_reinit_reg_idx < 3U) {
            /* Yield until next 100 ms tick so >= 10 ms datasheet post-write delay is met. */
            s_reinit_state = DHT20_REINIT_REG_START;
        } else {
            s_reinit_state = DHT20_REINIT_VERIFY;
        }
        break;

    case DHT20_REINIT_VERIFY:
        st = dht20_read_status_byte(&status);
        if ((st == DHT20_OK) && ((status & DHT20_STATUS_CALIB_MSK) == DHT20_STATUS_CALIB_MSK)) {
            s_initialized = 1U;
            s_fsm_state = DHT20_FSM_IDLE;
            s_first_run = 1U;
            s_elapsed_ms = 0U;
            s_consec_errors = 0U;
            s_data.last_status = DHT20_OK;
            dht20_reinit_reset_to_wait();
        } else {
            s_data.last_status = (st == DHT20_OK) ? DHT20_ERR_NOT_CALIB : st;
            dht20_reinit_reset_to_wait();
        }
        break;

    default:
        dht20_reinit_reset_to_wait();
        break;
    }
}

Dht20Status_t dht20_init(I2C_HandleTypeDef *hi2c)
{
    uint8_t status = 0U;
    Dht20Status_t st;

    if (hi2c == NULL) {
        return DHT20_ERR_NULL;
    }

    s_hi2c = hi2c;
    s_initialized = 0U;
    s_fsm_state = DHT20_FSM_IDLE;
    s_elapsed_ms = 0U;
    s_first_run = 1U;
    s_busy_retries = 0U;
    s_consec_errors = 0U;
    s_reinit_first_probe = 1U;
    dht20_reinit_reset_to_wait();

    s_data.temperature = 0.0f;
    s_data.humidity = 0.0f;
    s_data.temp_x10 = 0;
    s_data.humi_x10 = 0;
    s_data.valid = 0U;
    s_data.sample_count = 0U;
    s_data.error_count = 0U;

    /* Datasheet requires >= 100 ms power-on stabilization before reading status. */
    HAL_Delay(100U);

    st = dht20_read_status_byte(&status);
    if (st != DHT20_OK) {
        s_data.last_status = st;
        return st;
    }

    if ((status & DHT20_STATUS_CALIB_MSK) != DHT20_STATUS_CALIB_MSK) {
        uint8_t idx;

        for (idx = 0U; idx < 3U; idx++) {
            st = dht20_reset_reg(s_calib_regs[idx]);
            if (st != DHT20_OK) {
                s_data.last_status = st;
                return st;
            }
        }

        HAL_Delay(10U);
        st = dht20_read_status_byte(&status);
        if (st != DHT20_OK) {
            s_data.last_status = st;
            return st;
        }
        if ((status & DHT20_STATUS_CALIB_MSK) != DHT20_STATUS_CALIB_MSK) {
            s_data.last_status = DHT20_ERR_NOT_CALIB;
            return DHT20_ERR_NOT_CALIB;
        }
    }

    s_initialized = 1U;
    s_data.last_status = DHT20_OK;
    return DHT20_OK;
}

Dht20Status_t dht20_trigger_measurement(void)
{
    uint8_t cmd[3] = {DHT20_CMD_TRIGGER, DHT20_TRIG_PARAM1, DHT20_TRIG_PARAM2};

    if (s_initialized == 0U) {
        s_data.last_status = DHT20_ERR_NOT_INIT;
        return DHT20_ERR_NOT_INIT;
    }
    if (s_hi2c == NULL) {
        s_data.last_status = DHT20_ERR_NULL;
        return DHT20_ERR_NULL;
    }

    if (HAL_I2C_Master_Transmit(s_hi2c, (uint16_t)(DHT20_I2C_ADDR_7BIT << 1U), cmd, 3U, DHT20_I2C_TIMEOUT_MS) != HAL_OK) {
        dht20_record_error(DHT20_ERR_I2C);
        return DHT20_ERR_I2C;
    }

    s_data.last_status = DHT20_OK;
    return DHT20_OK;
}

Dht20Status_t dht20_read_measurement(void)
{
    uint8_t buf[7] = {0U};
    uint32_t raw_humi;
    uint32_t raw_temp;
    float humi;
    float temp;

    if (s_initialized == 0U) {
        s_data.last_status = DHT20_ERR_NOT_INIT;
        return DHT20_ERR_NOT_INIT;
    }
    if (s_hi2c == NULL) {
        s_data.last_status = DHT20_ERR_NULL;
        return DHT20_ERR_NULL;
    }

    if (HAL_I2C_Master_Receive(s_hi2c, (uint16_t)(DHT20_I2C_ADDR_7BIT << 1U), buf, 7U, DHT20_I2C_TIMEOUT_MS) != HAL_OK) {
        dht20_record_error(DHT20_ERR_I2C);
        return DHT20_ERR_I2C;
    }

    if ((buf[0] & DHT20_STATUS_BUSY_MSK) != 0U) {
        s_data.last_status = DHT20_BUSY;
        return DHT20_BUSY;
    }

    if (dht20_crc8(buf, 6U) != buf[6]) {
        dht20_record_error(DHT20_ERR_CRC);
        return DHT20_ERR_CRC;
    }

    raw_humi = ((uint32_t)buf[1] << 12U) | ((uint32_t)buf[2] << 4U) | ((uint32_t)buf[3] >> 4U);
    raw_temp = (((uint32_t)buf[3] & 0x0FU) << 16U) | ((uint32_t)buf[4] << 8U) | (uint32_t)buf[5];

    humi = ((float)raw_humi / 1048576.0f) * 100.0f;
    if (humi < 0.0f) {
        humi = 0.0f;
    } else if (humi > 100.0f) {
        humi = 100.0f;
    }

    temp = (((float)raw_temp / 1048576.0f) * 200.0f) - 50.0f;

    s_data.humidity = humi;
    s_data.temperature = temp;
    s_data.humi_x10 = (int16_t)((humi * 10.0f) + 0.5f);
    s_data.temp_x10 = (int16_t)((temp * 10.0f) + ((temp >= 0.0f) ? 0.5f : -0.5f));
    s_data.valid = 1U;
    s_data.sample_count++;
    s_data.last_status = DHT20_OK;
    s_consec_errors = 0U;

    return DHT20_OK;
}

void dht20_set_timing(uint32_t task_period_ms, uint32_t sample_interval_ms)
{
    s_task_period_ms = (task_period_ms > 0U) ? task_period_ms : DHT20_DEFAULT_TASK_PERIOD_MS;
    s_sample_interval_ms = (sample_interval_ms >= (DHT20_MEAS_WAIT_MS + s_task_period_ms))
                           ? sample_interval_ms
                           : DHT20_DEFAULT_SAMPLE_INTERVAL_MS;
}

void dht20_task(void)
{
    Dht20Status_t st;

    if (s_initialized == 0U) {
        dht20_reinit_step();
        return;
    }

    switch (s_fsm_state) {
    case DHT20_FSM_IDLE:
        if (s_first_run != 0U) {
            s_first_run = 0U;
            s_elapsed_ms = s_sample_interval_ms;
        } else {
            s_elapsed_ms += s_task_period_ms;
        }

        if (s_elapsed_ms >= s_sample_interval_ms) {
            s_elapsed_ms = 0U;
            s_busy_retries = 0U;
            if (dht20_trigger_measurement() == DHT20_OK) {
                s_fsm_state = DHT20_FSM_WAIT_MEAS;
            }
        }
        break;

    case DHT20_FSM_WAIT_MEAS:
        s_elapsed_ms += s_task_period_ms;
        if (s_elapsed_ms >= DHT20_MEAS_WAIT_MS) {
            st = dht20_read_measurement();
            if (st == DHT20_BUSY) {
                s_busy_retries++;
                if (s_busy_retries >= DHT20_MAX_BUSY_RETRIES) {
                    dht20_record_error(DHT20_ERR_TIMEOUT);
                    s_fsm_state = DHT20_FSM_IDLE;
                    s_elapsed_ms = 0U;
                }
            } else {
                s_fsm_state = DHT20_FSM_IDLE;
                s_elapsed_ms = 0U;
            }
        }
        break;

    default:
        s_fsm_state = DHT20_FSM_IDLE;
        s_elapsed_ms = 0U;
        break;
    }
}

void dht20_collect_oneshot_task(void)
{
    (void)dht20_read_measurement();
}

Dht20Status_t dht20_read_blocking(float *temp_out, float *humi_out)
{
    Dht20Status_t st;
    uint8_t retry;

    st = dht20_trigger_measurement();
    if (st != DHT20_OK) {
        return st;
    }

    for (retry = 0U; retry < 5U; retry++) {
        HAL_Delay((retry == 0U) ? DHT20_MEAS_WAIT_MS : 15U);
        st = dht20_read_measurement();
        if (st != DHT20_BUSY) {
            break;
        }
    }

    if (st == DHT20_BUSY) {
        dht20_record_error(DHT20_ERR_TIMEOUT);
        return DHT20_ERR_TIMEOUT;
    }

    if (st == DHT20_OK) {
        if (temp_out != NULL) {
            *temp_out = s_data.temperature;
        }
        if (humi_out != NULL) {
            *humi_out = s_data.humidity;
        }
    }
    return st;
}

float dht20_get_temperature(void)
{
    return s_data.temperature;
}

float dht20_get_humidity(void)
{
    return s_data.humidity;
}

int16_t dht20_get_temperature_x10(void)
{
    return s_data.temp_x10;
}

int16_t dht20_get_humidity_x10(void)
{
    return s_data.humi_x10;
}

uint8_t dht20_is_valid(void)
{
    return s_data.valid;
}

Dht20Status_t dht20_get_last_status(void)
{
    return s_data.last_status;
}

Dht20Data_t dht20_get_data(void)
{
    return s_data;
}
