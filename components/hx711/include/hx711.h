#ifndef HX711_H
#define HX711_H

#include <stdint.h>
#include "esp_err.h"

esp_err_t hx711_init(void);

esp_err_t hx711_read(int32_t *value);

#endif