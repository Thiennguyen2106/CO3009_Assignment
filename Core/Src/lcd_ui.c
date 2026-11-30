/**
 * @file    lcd_ui.c
 * @brief   16x2 LCD UI formatter and time-sliced shadow-buffered diff renderer.
 */

#include "lcd_ui.h"
#include "lcd.h"
#include "dht20.h"
#include <string.h>

#define LCD_LINE_LEN    16U
#define LCD_FORCE_LINE0 0x01U
#define LCD_FORCE_LINE1 0x02U
#define LCD_FORCE_BOTH  (LCD_FORCE_LINE0 | LCD_FORCE_LINE1)

typedef struct {
    LcdUiMode_t mode;
    LcdLightColor_t road1;
    LcdLightColor_t road2;
    uint8_t cnt1_s;
    uint8_t cnt2_s;
    LcdLightColor_t tune_selected;
    uint8_t tune_editing_s;
    uint8_t red_s;
    uint8_t green_s;
    uint8_t amber_s;
    LcdTuneNotice_t tune_notice;
    uint8_t diag_lcd_addr;
    uint8_t diag_dht_addr;
    int16_t temp_x10;
    int16_t humi_x10;
    uint8_t env_valid;
} LcdUiState_t;

static LcdUiState_t s_ui = {
    .mode = LCD_UI_MODE_STARTUP,
    .road1 = LCD_LIGHT_RED,
    .road2 = LCD_LIGHT_GREEN,
    .cnt1_s = 0U,
    .cnt2_s = 0U,
    .tune_selected = LCD_LIGHT_RED,
    .tune_editing_s = 0U,
    .red_s = 5U,
    .green_s = 3U,
    .amber_s = 2U,
    .tune_notice = LCD_TUNE_NOTICE_NONE,
    .diag_lcd_addr = 0U,
    .diag_dht_addr = 0U,
    .temp_x10 = 0,
    .humi_x10 = 0,
    .env_valid = 0U
};

static uint8_t s_use_manual_env = 0U;
static uint8_t s_force_redraw = LCD_FORCE_BOTH;
static char s_prev_line0[LCD_LINE_LEN + 1U];
static char s_prev_line1[LCD_LINE_LEN + 1U];

static uint8_t clamp_u8_99(uint8_t val)
{
    return (val > 99U) ? 99U : val;
}

static char color_to_char(LcdLightColor_t color)
{
    switch (color) {
    case LCD_LIGHT_RED:   return 'R';
    case LCD_LIGHT_AMBER: return 'A';
    case LCD_LIGHT_GREEN: return 'G';
    case LCD_LIGHT_OFF:
    default:              return '-';
    }
}

static const char *color_to_tag3(LcdLightColor_t color)
{
    switch (color) {
    case LCD_LIGHT_RED:   return "RED";
    case LCD_LIGHT_AMBER: return "AMB";
    case LCD_LIGHT_GREEN: return "GRN";
    case LCD_LIGHT_OFF:
    default:              return "OFF";
    }
}

static char hex_nibble(uint8_t nibble)
{
    uint8_t n = (uint8_t)(nibble & 0x0FU);
    return (n < 10U) ? (char)('0' + n) : (char)('A' + (n - 10U));
}

static void write_2digits(char *dst, uint8_t val)
{
    uint8_t v = clamp_u8_99(val);
    dst[0] = (char)('0' + (v / 10U));
    dst[1] = (char)('0' + (v % 10U));
}

static void copy_fixed_str(char *dst, const char *src)
{
    uint8_t i;
    uint8_t ended = 0U;

    for (i = 0U; i < LCD_LINE_LEN; i++) {
        if ((ended == 0U) && (src[i] != '\0')) {
            dst[i] = src[i];
        } else {
            ended = 1U;
            dst[i] = ' ';
        }
    }
    dst[LCD_LINE_LEN] = '\0';
}

static void format_env_line(char *out, int16_t temp_x10, int16_t humi_x10, uint8_t valid)
{
    /* Template: "T:28.5C  H:65.2%" (16 chars) */
    copy_fixed_str(out, "T:--.-C  H:--.-%");
    if (valid == 0U) {
        return;
    }

    if (temp_x10 < 0) {
        int16_t abs_t = (int16_t)(-temp_x10);
        if (abs_t > 99) {
            int16_t deg = abs_t / 10;
            if (deg > 99) {
                deg = 99;
            }
            out[2] = '-';
            out[3] = (char)('0' + (deg / 10));
            out[4] = (char)('0' + (deg % 10));
            out[5] = ' ';
        } else {
            out[2] = '-';
            out[3] = (char)('0' + (abs_t / 10));
            out[4] = '.';
            out[5] = (char)('0' + (abs_t % 10));
        }
    } else {
        int16_t t = (temp_x10 > 999) ? 999 : temp_x10;
        int16_t deg = t / 10;
        out[2] = (deg >= 10) ? (char)('0' + (deg / 10)) : ' ';
        out[3] = (char)('0' + (deg % 10));
        out[4] = '.';
        out[5] = (char)('0' + (t % 10));
    }

    if (humi_x10 < 0) {
        humi_x10 = 0;
    }
    if (humi_x10 >= 1000) {
        out[11] = ' ';
        out[12] = '1';
        out[13] = '0';
        out[14] = '0';
    } else {
        int16_t pct = humi_x10 / 10;
        out[11] = (pct >= 10) ? (char)('0' + (pct / 10)) : ' ';
        out[12] = (char)('0' + (pct % 10));
        out[13] = '.';
        out[14] = (char)('0' + (humi_x10 % 10));
    }
}

static void format_diag_row(char *out, const char *prefix3, uint8_t addr_7bit)
{
    /* "LCD:0x27   READY" or "LCD:NONE   ERROR" (16 chars) */
    copy_fixed_str(out, "                ");
    out[0] = prefix3[0];
    out[1] = prefix3[1];
    out[2] = prefix3[2];
    out[3] = ':';

    if (addr_7bit != 0U) {
        out[4] = '0';
        out[5] = 'x';
        out[6] = hex_nibble((uint8_t)(addr_7bit >> 4U));
        out[7] = hex_nibble(addr_7bit);
        out[11] = 'R';
        out[12] = 'E';
        out[13] = 'A';
        out[14] = 'D';
        out[15] = 'Y';
    } else {
        out[4] = 'N';
        out[5] = 'O';
        out[6] = 'N';
        out[7] = 'E';
        out[11] = 'E';
        out[12] = 'R';
        out[13] = 'R';
        out[14] = 'O';
        out[15] = 'R';
    }
}

static void format_lines(char *line0, char *line1)
{
    const char *tag1;
    const char *tag2;

    switch (s_ui.mode) {
    case LCD_UI_MODE_STARTUP:
        copy_fixed_str(line0, "CO3009 TRAFFIC  ");
        copy_fixed_str(line1, "INITIALIZING... ");
        break;

    case LCD_UI_MODE_AUTO:
        /* "A R1:R05  R2:G03" */
        copy_fixed_str(line0, "A R1:R00  R2:G00");
        line0[5] = color_to_char(s_ui.road1);
        write_2digits(&line0[6], s_ui.cnt1_s);
        line0[13] = color_to_char(s_ui.road2);
        write_2digits(&line0[14], s_ui.cnt2_s);
        format_env_line(line1, s_ui.temp_x10, s_ui.humi_x10, s_ui.env_valid);
        break;

    case LCD_UI_MODE_MANUAL:
        /* "M R1:RED  R2:GRN" */
        copy_fixed_str(line0, "M R1:OFF  R2:OFF");
        tag1 = color_to_tag3(s_ui.road1);
        tag2 = color_to_tag3(s_ui.road2);
        line0[5] = tag1[0];
        line0[6] = tag1[1];
        line0[7] = tag1[2];
        line0[13] = tag2[0];
        line0[14] = tag2[1];
        line0[15] = tag2[2];
        format_env_line(line1, s_ui.temp_x10, s_ui.humi_x10, s_ui.env_valid);
        break;

    case LCD_UI_MODE_TUNING:
        /* "TUNE:RED   [05s]" */
        copy_fixed_str(line0, "TUNE:RED   [00s]");
        tag1 = color_to_tag3(s_ui.tune_selected);
        line0[5] = tag1[0];
        line0[6] = tag1[1];
        line0[7] = tag1[2];
        write_2digits(&line0[12], s_ui.tune_editing_s);

        if (s_ui.tune_notice == LCD_TUNE_NOTICE_SAVED) {
            copy_fixed_str(line1, "SAVED! R=G+A OK ");
        } else if (s_ui.tune_notice == LCD_TUNE_NOTICE_INVALID) {
            copy_fixed_str(line1, "ERR: R != G + A ");
        } else {
            /* "R:05  G:03  A:02" */
            copy_fixed_str(line1, "R:00  G:00  A:00");
            write_2digits(&line1[2], s_ui.red_s);
            write_2digits(&line1[8], s_ui.green_s);
            write_2digits(&line1[14], s_ui.amber_s);
        }
        break;

    case LCD_UI_MODE_DIAG_I2C:
        format_diag_row(line0, "LCD", s_ui.diag_lcd_addr);
        format_diag_row(line1, "DHT", s_ui.diag_dht_addr);
        break;

    default:
        copy_fixed_str(line0, "CO3009 TRAFFIC  ");
        copy_fixed_str(line1, "STATE ERROR     ");
        break;
    }
}

void lcd_ui_init(void)
{
    memset(s_prev_line0, 0, sizeof(s_prev_line0));
    memset(s_prev_line1, 0, sizeof(s_prev_line1));
    s_use_manual_env = 0U;
    s_force_redraw = LCD_FORCE_BOTH;
    s_ui.mode = LCD_UI_MODE_STARTUP;
    lcd_ui_render_all();
}

void lcd_ui_force_refresh(void)
{
    s_force_redraw = LCD_FORCE_BOTH;
}

void lcd_ui_show_startup(void)
{
    s_ui.mode = LCD_UI_MODE_STARTUP;
}

void lcd_ui_show_i2c_diag(uint8_t lcd_addr, uint8_t dht_addr)
{
    s_ui.mode = LCD_UI_MODE_DIAG_I2C;
    s_ui.diag_lcd_addr = lcd_addr;
    s_ui.diag_dht_addr = dht_addr;
}

void lcd_ui_set_auto(LcdLightColor_t road1, uint8_t cnt1_s,
                     LcdLightColor_t road2, uint8_t cnt2_s)
{
    s_ui.mode = LCD_UI_MODE_AUTO;
    s_ui.road1 = road1;
    s_ui.cnt1_s = clamp_u8_99(cnt1_s);
    s_ui.road2 = road2;
    s_ui.cnt2_s = clamp_u8_99(cnt2_s);
}

void lcd_ui_set_manual(LcdLightColor_t road1, LcdLightColor_t road2)
{
    s_ui.mode = LCD_UI_MODE_MANUAL;
    s_ui.road1 = road1;
    s_ui.road2 = road2;
}

void lcd_ui_set_tuning(LcdLightColor_t selected_light, uint8_t editing_s,
                       uint8_t red_s, uint8_t green_s, uint8_t amber_s,
                       LcdTuneNotice_t notice)
{
    s_ui.mode = LCD_UI_MODE_TUNING;
    s_ui.tune_selected = selected_light;
    s_ui.tune_editing_s = clamp_u8_99(editing_s);
    s_ui.red_s = clamp_u8_99(red_s);
    s_ui.green_s = clamp_u8_99(green_s);
    s_ui.amber_s = clamp_u8_99(amber_s);
    s_ui.tune_notice = notice;
}

void lcd_ui_set_env_manual(int16_t temp_x10, int16_t humi_x10, uint8_t valid)
{
    s_use_manual_env = 1U;
    s_ui.temp_x10 = temp_x10;
    s_ui.humi_x10 = humi_x10;
    s_ui.env_valid = (valid != 0U) ? 1U : 0U;
}

void lcd_ui_use_dht20_env(void)
{
    s_use_manual_env = 0U;
}

void lcd_ui_render(void)
{
    char line0[LCD_LINE_LEN + 1U];
    char line1[LCD_LINE_LEN + 1U];
    uint8_t need0;
    uint8_t need1;

    if (lcd_is_initialized() == 0U) {
        return;
    }

    format_lines(line0, line1);

    need0 = (((s_force_redraw & LCD_FORCE_LINE0) != 0U) ||
             (strncmp(line0, s_prev_line0, LCD_LINE_LEN) != 0)) ? 1U : 0U;
    need1 = (((s_force_redraw & LCD_FORCE_LINE1) != 0U) ||
             (strncmp(line1, s_prev_line1, LCD_LINE_LEN) != 0)) ? 1U : 0U;

    /* Time-slice: transmit at most ONE 16-char row per tick (~7.6 ms at 100 kHz I2C < 10 ms). */
    if (need0 != 0U) {
        if (lcd_write_line(0U, line0) == LCD_OK) {
            memcpy(s_prev_line0, line0, LCD_LINE_LEN + 1U);
            s_force_redraw &= (uint8_t)(~LCD_FORCE_LINE0);
        }
    } else if (need1 != 0U) {
        if (lcd_write_line(1U, line1) == LCD_OK) {
            memcpy(s_prev_line1, line1, LCD_LINE_LEN + 1U);
            s_force_redraw &= (uint8_t)(~LCD_FORCE_LINE1);
        }
    }
}

void lcd_ui_render_all(void)
{
    lcd_ui_render();
    lcd_ui_render();
}

void lcd_ui_task(void)
{
    if (s_use_manual_env == 0U) {
        s_ui.env_valid = dht20_is_valid();
        if (s_ui.env_valid != 0U) {
            s_ui.temp_x10 = dht20_get_temperature_x10();
            s_ui.humi_x10 = dht20_get_humidity_x10();
        }
    }

    lcd_ui_render();
}
