/**
 * @file    lcd.c
 * @brief   PCF8574 I2C 16x2 HD44780 LCD driver implementation.
 */

#include "lcd.h"
#include "i2c_scanner.h"

/* PCF8574 -> HD44780 pin mapping: P0=RS, P1=RW, P2=EN, P3=BL, P4..P7=D4..D7 */
#define LCD_BIT_RS  0x01U
#define LCD_BIT_RW  0x02U
#define LCD_BIT_EN  0x04U
#define LCD_BIT_BL  0x08U

#define LCD_CMD_CLEAR        0x01U
#define LCD_CMD_ENTRY_MODE   0x06U
#define LCD_CMD_DISPLAY_OFF  0x08U
#define LCD_CMD_DISPLAY_ON   0x0CU
#define LCD_CMD_FUNC_SET_4B  0x28U
#define LCD_CMD_DDRAM_ROW0   0x80U
#define LCD_CMD_DDRAM_ROW1   0xC0U

static I2C_HandleTypeDef *s_hi2c = NULL;
static uint8_t s_addr_7bit = LCD_I2C_ADDR_DEFAULT;
static uint8_t s_backlight = LCD_BIT_BL;
static uint8_t s_initialized = 0U;

static LcdStatus_t lcd_write_nibble(uint8_t nibble_hi, uint8_t rs_mask)
{
    uint8_t high = (uint8_t)(nibble_hi & 0xF0U);
    uint8_t buf[2];

    if (s_hi2c == NULL) {
        return LCD_ERR_NULL;
    }

    buf[0] = (uint8_t)(high | rs_mask | s_backlight | LCD_BIT_EN);
    buf[1] = (uint8_t)(high | rs_mask | s_backlight);

    if (HAL_I2C_Master_Transmit(s_hi2c, (uint16_t)(s_addr_7bit << 1U), buf, 2U, LCD_I2C_TIMEOUT_MS) != HAL_OK) {
        return LCD_ERR_I2C;
    }
    return LCD_OK;
}

static LcdStatus_t lcd_send_byte(uint8_t value, uint8_t rs_mask)
{
    uint8_t hi = (uint8_t)(value & 0xF0U);
    uint8_t lo = (uint8_t)((value << 4U) & 0xF0U);
    uint8_t buf[4];

    if (s_hi2c == NULL) {
        return LCD_ERR_NULL;
    }

    buf[0] = (uint8_t)(hi | rs_mask | s_backlight | LCD_BIT_EN);
    buf[1] = (uint8_t)(hi | rs_mask | s_backlight);
    buf[2] = (uint8_t)(lo | rs_mask | s_backlight | LCD_BIT_EN);
    buf[3] = (uint8_t)(lo | rs_mask | s_backlight);

    if (HAL_I2C_Master_Transmit(s_hi2c, (uint16_t)(s_addr_7bit << 1U), buf, 4U, LCD_I2C_TIMEOUT_MS) != HAL_OK) {
        return LCD_ERR_I2C;
    }
    return LCD_OK;
}

static LcdStatus_t lcd_send_cmd(uint8_t cmd)
{
    return lcd_send_byte(cmd, 0U);
}

static LcdStatus_t lcd_send_data(uint8_t data)
{
    return lcd_send_byte(data, LCD_BIT_RS);
}

LcdStatus_t lcd_init(I2C_HandleTypeDef *hi2c, uint8_t addr_7bit)
{
    LcdStatus_t st;

    if (hi2c == NULL) {
        return LCD_ERR_NULL;
    }

    s_hi2c = hi2c;
    s_addr_7bit = (addr_7bit != 0U) ? addr_7bit : LCD_I2C_ADDR_DEFAULT;
    s_backlight = LCD_BIT_BL;
    s_initialized = 0U;

    /* HD44780 4-bit power-on initialization sequence (HAL_Delay allowed in init only). */
    HAL_Delay(50U);

    st = lcd_write_nibble(0x30U, 0U);
    if (st != LCD_OK) {
        return st;
    }
    HAL_Delay(5U);

    st = lcd_write_nibble(0x30U, 0U);
    if (st != LCD_OK) {
        return st;
    }
    HAL_Delay(1U);

    st = lcd_write_nibble(0x30U, 0U);
    if (st != LCD_OK) {
        return st;
    }
    HAL_Delay(1U);

    st = lcd_write_nibble(0x20U, 0U);
    if (st != LCD_OK) {
        return st;
    }
    HAL_Delay(1U);

    st = lcd_send_cmd(LCD_CMD_FUNC_SET_4B);
    if (st != LCD_OK) {
        return st;
    }
    st = lcd_send_cmd(LCD_CMD_DISPLAY_OFF);
    if (st != LCD_OK) {
        return st;
    }
    st = lcd_send_cmd(LCD_CMD_CLEAR);
    if (st != LCD_OK) {
        return st;
    }
    HAL_Delay(2U);

    st = lcd_send_cmd(LCD_CMD_ENTRY_MODE);
    if (st != LCD_OK) {
        return st;
    }
    st = lcd_send_cmd(LCD_CMD_DISPLAY_ON);
    if (st != LCD_OK) {
        return st;
    }

    s_initialized = 1U;
    return LCD_OK;
}

LcdStatus_t lcd_init_auto(I2C_HandleTypeDef *hi2c, uint8_t fallback_addr_7bit)
{
    uint8_t detected_addr;

    if (hi2c == NULL) {
        return LCD_ERR_NULL;
    }

    detected_addr = i2c_scanner_detect_lcd_addr(hi2c, fallback_addr_7bit);
    return lcd_init(hi2c, detected_addr);
}

uint8_t lcd_get_address(void)
{
    return s_addr_7bit;
}

uint8_t lcd_is_initialized(void)
{
    return s_initialized;
}

LcdStatus_t lcd_clear(void)
{
    LcdStatus_t st;

    if (s_initialized == 0U) {
        return LCD_ERR_NOT_INIT;
    }

    st = lcd_send_cmd(LCD_CMD_CLEAR);
    if (st == LCD_OK) {
        HAL_Delay(2U);
    }
    return st;
}

LcdStatus_t lcd_set_cursor(uint8_t row, uint8_t col)
{
    uint8_t base_addr;

    if (s_initialized == 0U) {
        return LCD_ERR_NOT_INIT;
    }

    if (row >= LCD_ROWS) {
        row = (uint8_t)(LCD_ROWS - 1U);
    }
    if (col >= LCD_COLS) {
        col = (uint8_t)(LCD_COLS - 1U);
    }

    base_addr = (row == 0U) ? LCD_CMD_DDRAM_ROW0 : LCD_CMD_DDRAM_ROW1;
    return lcd_send_cmd((uint8_t)(base_addr + col));
}

LcdStatus_t lcd_send_char(char ch)
{
    if (s_initialized == 0U) {
        return LCD_ERR_NOT_INIT;
    }

    return lcd_send_data((uint8_t)ch);
}

LcdStatus_t lcd_send_string(const char *str)
{
    LcdStatus_t st;

    if (s_initialized == 0U) {
        return LCD_ERR_NOT_INIT;
    }
    if (str == NULL) {
        return LCD_ERR_NULL;
    }

    while (*str != '\0') {
        st = lcd_send_data((uint8_t)(*str));
        if (st != LCD_OK) {
            return st;
        }
        str++;
    }
    return LCD_OK;
}

LcdStatus_t lcd_write_line(uint8_t row, const char *str)
{
    LcdStatus_t st;
    uint8_t i;
    uint8_t ended = 0U;

    if (s_initialized == 0U) {
        return LCD_ERR_NOT_INIT;
    }
    if (str == NULL) {
        return LCD_ERR_NULL;
    }

    st = lcd_set_cursor(row, 0U);
    if (st != LCD_OK) {
        return st;
    }

    for (i = 0U; i < LCD_COLS; i++) {
        char ch = ' ';
        if (ended == 0U) {
            if (str[i] == '\0') {
                ended = 1U;
            } else {
                ch = str[i];
            }
        }
        st = lcd_send_data((uint8_t)ch);
        if (st != LCD_OK) {
            return st;
        }
    }
    return LCD_OK;
}

static LcdStatus_t lcd_send_uint(uint32_t value)
{
    char digits[11];
    uint8_t idx = 0U;
    LcdStatus_t st;

    if (value == 0U) {
        return lcd_send_char('0');
    }

    while ((value > 0U) && (idx < sizeof(digits))) {
        digits[idx++] = (char)('0' + (value % 10U));
        value /= 10U;
    }

    while (idx > 0U) {
        idx--;
        st = lcd_send_char(digits[idx]);
        if (st != LCD_OK) {
            return st;
        }
    }
    return LCD_OK;
}

LcdStatus_t lcd_send_int(int32_t value)
{
    LcdStatus_t st;
    uint32_t abs_val;

    if (s_initialized == 0U) {
        return LCD_ERR_NOT_INIT;
    }

    if (value < 0) {
        st = lcd_send_char('-');
        if (st != LCD_OK) {
            return st;
        }
        abs_val = (uint32_t)(-(value + 1)) + 1U;
    } else {
        abs_val = (uint32_t)value;
    }

    return lcd_send_uint(abs_val);
}

LcdStatus_t lcd_send_float(float value, uint8_t decimals)
{
    static const uint32_t s_pow10[3] = {1U, 10U, 100U};
    uint8_t dec = (decimals > 2U) ? 2U : decimals;
    uint32_t scale = s_pow10[dec];
    float rounded_f;
    int32_t scaled;
    uint32_t u_scaled;
    uint32_t int_part;
    uint32_t frac_part;
    LcdStatus_t st;

    if (s_initialized == 0U) {
        return LCD_ERR_NOT_INIT;
    }

    rounded_f = (value * (float)scale) + ((value >= 0.0f) ? 0.5f : -0.5f);
    scaled = (int32_t)rounded_f;

    if (scaled < 0) {
        st = lcd_send_char('-');
        if (st != LCD_OK) {
            return st;
        }
        u_scaled = (uint32_t)(-(scaled + 1)) + 1U;
    } else {
        u_scaled = (uint32_t)scaled;
    }

    int_part = u_scaled / scale;
    frac_part = u_scaled % scale;

    st = lcd_send_uint(int_part);
    if (st != LCD_OK) {
        return st;
    }

    if (dec > 0U) {
        st = lcd_send_char('.');
        if (st != LCD_OK) {
            return st;
        }
        if (dec == 2U) {
            st = lcd_send_char((char)('0' + (frac_part / 10U)));
            if (st != LCD_OK) {
                return st;
            }
            st = lcd_send_char((char)('0' + (frac_part % 10U)));
            if (st != LCD_OK) {
                return st;
            }
        } else {
            st = lcd_send_char((char)('0' + frac_part));
            if (st != LCD_OK) {
                return st;
            }
        }
    }

    return LCD_OK;
}

LcdStatus_t lcd_set_backlight(uint8_t on)
{
    uint8_t val;

    if (s_hi2c == NULL) {
        return LCD_ERR_NULL;
    }

    s_backlight = (on != 0U) ? LCD_BIT_BL : 0U;
    val = s_backlight;

    if (HAL_I2C_Master_Transmit(s_hi2c, (uint16_t)(s_addr_7bit << 1U), &val, 1U, LCD_I2C_TIMEOUT_MS) != HAL_OK) {
        return LCD_ERR_I2C;
    }
    return LCD_OK;
}
