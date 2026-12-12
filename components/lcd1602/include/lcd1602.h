#pragma once

#include <stdint.h>
#include "driver/gpio.h"
#include "driver/i2c_master.h"
#include "esp_err.h"

typedef struct {
    i2c_port_num_t i2c_port;
    gpio_num_t sda_pin;
    gpio_num_t scl_pin;
    uint8_t addr;
    uint32_t scl_speed_hz;
} lcd1602_config_t;

esp_err_t lcd1602_init(const lcd1602_config_t *config);
esp_err_t lcd1602_show(const char *line1, const char *line2);