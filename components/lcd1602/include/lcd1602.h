#pragma once
#include <stdbool.h>
#include <stdint.h>
#include "driver/gpio.h"
#include "esp_err.h"

typedef struct {
    gpio_num_t rs;
    gpio_num_t en;
    gpio_num_t d4;
    gpio_num_t d5;
    gpio_num_t d6;
    gpio_num_t d7;
} lcd1602_t;

esp_err_t lcd1602_init(const lcd1602_t *lcd);
void lcd1602_clear(const lcd1602_t *lcd);
void lcd1602_set_cursor(const lcd1602_t *lcd, uint8_t col, uint8_t row);
void lcd1602_print(const lcd1602_t *lcd, const char *str);
