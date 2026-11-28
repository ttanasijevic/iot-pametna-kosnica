#pragma once

#include "esp_err.h"
#include "esp_adc/adc_oneshot.h"

typedef struct {
    float x;
    float y;
    float z;
} gy61_vec3_t;

typedef struct {
    adc_unit_t unit;
    adc_channel_t x_ch;
    adc_channel_t y_ch;
    adc_channel_t z_ch;
    int sample_count;
    float zero_g;
} gy61_config_t;

esp_err_t gy61_init(const gy61_config_t *config);
esp_err_t gy61_read_raw(gy61_vec3_t *out_raw);
esp_err_t gy61_read_normalized(gy61_vec3_t *out_norm);
esp_err_t gy61_calibrate(int samples, gy61_vec3_t *out_reference);
float gy61_angle_deg(gy61_vec3_t a, gy61_vec3_t b);