#include "gy61.h"

#include <stddef.h>
#include <math.h>

#include "esp_adc/adc_oneshot.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

// ADC kanali
#define GY61_X ADC_CHANNEL_0
#define GY61_Y ADC_CHANNEL_1
#define GY61_Z ADC_CHANNEL_4

// Prag odstupanja u procentima
#define MOVEMENT_THRESHOLD 10.0f

static adc_oneshot_unit_handle_t adc_handle = NULL;

// Referentne vrednosti
static float reference_x = 0.0f;
static float reference_y = 0.0f;
static float reference_z = 0.0f;

static bool reference_ready = false;


// =====================================================
// 1. INICIJALIZACIJA AKCELEROMETRA
// =====================================================

esp_err_t gy61_init(void)
{
    adc_oneshot_unit_init_cfg_t init_config = {
        .unit_id = ADC_UNIT_1
    };

    esp_err_t err = adc_oneshot_new_unit(
        &init_config, &adc_handle
    );

    if (err != ESP_OK)
        return err;

    adc_oneshot_chan_cfg_t channel_config = {
        .atten = ADC_ATTEN_DB_12,
        .bitwidth = ADC_BITWIDTH_12
    };

    err = adc_oneshot_config_channel(
        adc_handle, GY61_X, &channel_config
    );

    if (err != ESP_OK)
        return err;

    err = adc_oneshot_config_channel(
        adc_handle, GY61_Y, &channel_config
    );

    if (err != ESP_OK)
        return err;

    return adc_oneshot_config_channel(
        adc_handle, GY61_Z, &channel_config
    );
}


// =====================================================
// 2. CITANJE RAW VREDNOSTI
// =====================================================

esp_err_t gy61_read(int *x, int *y, int *z)
{
    if (x == NULL || y == NULL || z == NULL)
        return ESP_ERR_INVALID_ARG;

    if (adc_handle == NULL)
        return ESP_ERR_INVALID_STATE;

    esp_err_t err;

    err = adc_oneshot_read(adc_handle, GY61_X, x);

    if (err != ESP_OK)
        return err;

    err = adc_oneshot_read(adc_handle, GY61_Y, y);

    if (err != ESP_OK)
        return err;

    return adc_oneshot_read(adc_handle, GY61_Z, z);
}


// =====================================================
// 3. RACUNANJE SREDNJE VREDNOSTI
// =====================================================

esp_err_t gy61_read_average(
    uint8_t samples,
    float *x,
    float *y,
    float *z
)
{
    if (samples == 0 ||
        x == NULL ||
        y == NULL ||
        z == NULL)
    {
        return ESP_ERR_INVALID_ARG;
    }

    int32_t sum_x = 0;
    int32_t sum_y = 0;
    int32_t sum_z = 0;

    for (uint8_t i = 0; i < samples; i++)
    {
        int raw_x;
        int raw_y;
        int raw_z;

        esp_err_t err = gy61_read(
            &raw_x,
            &raw_y,
            &raw_z
        );

        if (err != ESP_OK)
            return err;

        sum_x += raw_x;
        sum_y += raw_y;
        sum_z += raw_z;

        if (i + 1 < samples)
        {
            vTaskDelay(pdMS_TO_TICKS(100));
        }
    }

    *x = (float)sum_x / samples;
    *y = (float)sum_y / samples;
    *z = (float)sum_z / samples;

    return ESP_OK;
}


// =====================================================
// 4. POSTAVLJANJE REFERENTNOG POLOZAJA
// =====================================================

esp_err_t gy61_set_reference(void)
{
    reference_ready = false;

    // Tri pocetna merenja
    esp_err_t err = gy61_read_average(
        3,
        &reference_x,
        &reference_y,
        &reference_z
    );

    if (err != ESP_OK)
        return err;

    // Zastita od deljenja nulom
    if (fabsf(reference_x) < 1.0f ||
        fabsf(reference_y) < 1.0f ||
        fabsf(reference_z) < 1.0f)
    {
        return ESP_ERR_INVALID_STATE;
    }

    reference_ready = true;

    return ESP_OK;
}


// =====================================================
// 5. DETEKCIJA POMERANJA KOSNICE
// =====================================================

esp_err_t gy61_check_movement(
    float *deviation,
    bool *movement
)
{
    if (deviation == NULL || movement == NULL)
        return ESP_ERR_INVALID_ARG;

    if (!reference_ready)
        return ESP_ERR_INVALID_STATE;

    float x, y, z;

    // Srednja vrednost tri trenutna merenja
    esp_err_t err = gy61_read_average(
        3, &x, &y, &z
    );

    if (err != ESP_OK)
        return err;

    // Odstupanje X ose u procentima
    float deviation_x =
        fabsf(x - reference_x) /
        fabsf(reference_x) * 100.0f;

    // Odstupanje Y ose u procentima
    float deviation_y =
        fabsf(y - reference_y) /
        fabsf(reference_y) * 100.0f;

    // Odstupanje Z ose u procentima
    float deviation_z =
        fabsf(z - reference_z) /
        fabsf(reference_z) * 100.0f;

    // Odredjivanje najveceg odstupanja
    *deviation = fmaxf(
        deviation_x,
        fmaxf(deviation_y, deviation_z)
    );

    // Alarm ako odstupanje prelazi 10%
    *movement = (*deviation > MOVEMENT_THRESHOLD);

    return ESP_OK;
}