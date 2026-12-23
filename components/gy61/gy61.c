#include "gy61.h"
#include <stddef.h>
#include "esp_adc/adc_oneshot.h"

#define GY61_X ADC_CHANNEL_0
#define GY61_Y ADC_CHANNEL_1
#define GY61_Z ADC_CHANNEL_4

static adc_oneshot_unit_handle_t adc_handle = NULL;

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

esp_err_t gy61_read(int *x, int *y, int *z)
{
    esp_err_t err;

    err = adc_oneshot_read(adc_handle, GY61_X, x);

    if (err != ESP_OK)
        return err;

    err = adc_oneshot_read(adc_handle, GY61_Y, y);

    if (err != ESP_OK)
        return err;

    return adc_oneshot_read(adc_handle, GY61_Z, z);
}