#ifndef INC_DHT20_H_
#define INC_DHT20_H_

#include <stdint.h>

#define DHT20_I2C_ADDRESS   (0x38 << 1)

uint8_t dht20_init(void);
uint8_t dht20_read(float *temperature, float *humidity);
void dht20_update_task(void);

#endif
