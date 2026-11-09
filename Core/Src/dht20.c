#include "dht20.h"
#include "global.h"

uint8_t dht20_init(void) {
    return 1;
}

uint8_t dht20_read(float *temperature, float *humidity) {
    return 0;
}

void dht20_update_task(void) {
    float temp = 0.0f, hum = 0.0f;
    if (dht20_read(&temp, &hum)) {
        current_temperature = temp;
        current_humidity = hum;
    }
}
