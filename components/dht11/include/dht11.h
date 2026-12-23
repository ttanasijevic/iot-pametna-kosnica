#ifndef DHT11_H
#define DHT11_H

#include "esp_err.h"

void dht11_init(void);

esp_err_t dht11_read(float *temperature, float *humidity);

#endif