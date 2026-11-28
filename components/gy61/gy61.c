#include "gy61.h"
#include <math.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_rom_sys.h"

static adc_oneshot_unit_handle_t s_adc = NULL;
static gy61_config_t s_cfg = {
    .unit = ADC_UNIT_1,
    .x_ch = ADC_CHANNEL_0,
    .y_ch = ADC_CHANNEL_1,
    .z_ch = ADC_CHANNEL_2,
    .sample_count = 20,
    .zero_g = 2048.0f
};

esp_err_t gy61_init(const gy61_config_t *config)
{
    if (!config) return ESP_ERR_INVALID_ARG;

    s_cfg = *config;
    if (s_cfg.sample_count <= 0) {
        s_cfg.sample_count = 20;
    }

    adc_oneshot_unit_init_cfg_t unit_cfg = {
        .unit_id = s_cfg.unit
    };

    esp_err_t err = adc_oneshot_new_unit(&unit_cfg, &s_adc);
    if (err != ESP_OK) return err;

    adc_oneshot_chan_cfg_t channel_cfg = {
        .atten = ADC_ATTEN_DB_12,
        .bitwidth = ADC_BITWIDTH_12
    };

    err = adc_oneshot_config_channel(s_adc, s_cfg.x_ch, &channel_cfg);
    if (err != ESP_OK) return err;

    err = adc_oneshot_config_channel(s_adc, s_cfg.y_ch, &channel_cfg);
    if (err != ESP_OK) return err;

    return adc_oneshot_config_channel(s_adc, s_cfg.z_ch, &channel_cfg);
}

static esp_err_t read_average(adc_channel_t channel, float *out_avg)
{
    if (!s_adc || !out_avg) return ESP_ERR_INVALID_STATE;

    int total = 0;
    int value = 0;

    for (int i = 0; i < s_cfg.sample_count; i++) {
        esp_err_t err = adc_oneshot_read(s_adc, channel, &value);
        if (err != ESP_OK) return err;

        total += value;
        esp_rom_delay_us(500);
    }

    *out_avg = (float)total / (float)s_cfg.sample_count;
    return ESP_OK;
}

esp_err_t gy61_read_raw(gy61_vec3_t *out_raw)
{
    if (!out_raw) return ESP_ERR_INVALID_ARG;

    esp_err_t err = read_average(s_cfg.x_ch, &out_raw->x);
    if (err != ESP_OK) return err;

    err = read_average(s_cfg.y_ch, &out_raw->y);
    if (err != ESP_OK) return err;

    return read_average(s_cfg.z_ch, &out_raw->z);
}

esp_err_t gy61_read_normalized(gy61_vec3_t *out_norm)
{
    if (!out_norm) return ESP_ERR_INVALID_ARG;

    gy61_vec3_t raw;
    esp_err_t err = gy61_read_raw(&raw);
    if (err != ESP_OK) return err;

    out_norm->x = raw.x - s_cfg.zero_g;
    out_norm->y = raw.y - s_cfg.zero_g;
    out_norm->z = raw.z - s_cfg.zero_g;
    return ESP_OK;
}

esp_err_t gy61_calibrate(int samples, gy61_vec3_t *out_reference)
{
    if (!out_reference || samples <= 0) return ESP_ERR_INVALID_ARG;

    gy61_vec3_t sum = {0};

    for (int i = 0; i < samples; i++) {
        gy61_vec3_t v;
        esp_err_t err = gy61_read_normalized(&v);
        if (err != ESP_OK) return err;

        sum.x += v.x;
        sum.y += v.y;
        sum.z += v.z;

        vTaskDelay(pdMS_TO_TICKS(50));
    }

    out_reference->x = sum.x / (float)samples;
    out_reference->y = sum.y / (float)samples;
    out_reference->z = sum.z / (float)samples;
    return ESP_OK;
}

static float vector_length(gy61_vec3_t v)
{
    return sqrtf(v.x * v.x + v.y * v.y + v.z * v.z);
}

float gy61_angle_deg(gy61_vec3_t a, gy61_vec3_t b)
{
    float len_a = vector_length(a);
    float len_b = vector_length(b);

    if (len_a < 1.0f || len_b < 1.0f) {
        return 0.0f;
    }

    float dot = a.x * b.x + a.y * b.y + a.z * b.z;
    float cosine = dot / (len_a * len_b);

    if (cosine > 1.0f) cosine = 1.0f;
    if (cosine < -1.0f) cosine = -1.0f;

    return acosf(cosine) * 180.0f / 3.14159265f;
}