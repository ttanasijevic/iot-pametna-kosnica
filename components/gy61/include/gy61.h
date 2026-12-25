#ifndef GY61_H
#define GY61_H

#include <stdint.h>
#include <stdbool.h>
#include "esp_err.h"

esp_err_t gy61_init(void);

esp_err_t gy61_read(int *x, int *y, int *z);

esp_err_t gy61_read_average(
    uint8_t samples,
    float *x,
    float *y,
    float *z
);

esp_err_t gy61_set_reference(void);

esp_err_t gy61_check_movement(
    float *deviation,
    bool *movement
);

#endif