#ifndef INC_LCD_H_
#define INC_LCD_H_

#include <stdint.h>

#define LCD_DEFAULT_ADDR    (0x27 << 1)

void lcd_init(void);
void lcd_clear(void);
void lcd_set_cursor(uint8_t row, uint8_t col);
void lcd_send_string(char *str);
void lcd_update_task(void);

#endif
