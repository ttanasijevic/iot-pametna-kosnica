#pragma once

#include <stdbool.h>
 #include "driver/gpio.h"
#include "esp_err.h"

esp_err_t dht11_init(gpio_num_t pin);
bool dht11_read(gpio_num_t pin, float *temp, float *hum);