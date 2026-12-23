#ifndef GY61_H
#define GY61_H

#include "esp_err.h"

esp_err_t gy61_init(void);

esp_err_t gy61_read(int *x, int *y, int *z);

#endif