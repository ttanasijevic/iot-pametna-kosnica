
#include "hx711.h"

#include <stddef.h>

#include "driver/gpio.h"
#include "esp_rom_sys.h"
#include "esp_timer.h"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define HX711_DT  GPIO_NUM_6
#define HX711_SCK GPIO_NUM_7

static portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;

// Inicijalizacija HX711
esp_err_t hx711_init(void)
{
    gpio_config_t dt_config = {
        .pin_bit_mask = (1ULL << HX711_DT),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };

    esp_err_t err = gpio_config(&dt_config);

    if (err != ESP_OK)
        return err;

    gpio_config_t sck_config = {
        .pin_bit_mask = (1ULL << HX711_SCK),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };

    err = gpio_config(&sck_config);

    if (err != ESP_OK)
        return err;

    return gpio_set_level(HX711_SCK, 0);
}

// Ocitavanje vrednosti
esp_err_t hx711_read(int32_t *value)
{
    if (value == NULL)
        return ESP_ERR_INVALID_ARG;

    uint32_t data = 0;

    int64_t start = esp_timer_get_time();

    // Cekamo da HX711 bude spreman
    while (gpio_get_level(HX711_DT) == 1)
    {
        if (esp_timer_get_time() - start >= 1000000)
        {
            return ESP_ERR_TIMEOUT;
        }

        vTaskDelay(1);
    }

    taskENTER_CRITICAL(&mux);

    // Citanje 24 bita
    for (int i = 0; i < 24; i++)
    {
        gpio_set_level(HX711_SCK, 1);
        esp_rom_delay_us(1);

        data = (data << 1) |
               gpio_get_level(HX711_DT);

        gpio_set_level(HX711_SCK, 0);
        esp_rom_delay_us(1);
    }

    // Dodatni impuls:
    // Kanal A, pojacanje 128
    gpio_set_level(HX711_SCK, 1);
    esp_rom_delay_us(1);

    gpio_set_level(HX711_SCK, 0);
    esp_rom_delay_us(1);

    taskEXIT_CRITICAL(&mux);

    // Konverzija 24-bitnog oznacenog broja
    if (data & 0x800000)
    {
        *value = (int32_t)data - 0x1000000;
    }
    else
    {
        *value = (int32_t)data;
    }

    return ESP_OK;
}
