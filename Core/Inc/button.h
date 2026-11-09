#ifndef INC_BUTTON_H_
#define INC_BUTTON_H_

#include <stdint.h>

#define NUM_BUTTONS             5

#define BTN_MODE_INDEX          0
#define BTN_UP_INDEX            1
#define BTN_DOWN_INDEX          2
#define BTN_CONFIRM_INDEX       3
#define BTN_USER_INDEX          4

void button_init(void);
void button_read(void);
uint8_t is_button_pressed(uint8_t index);
uint8_t is_button_long_pressed(uint8_t index);

#endif
