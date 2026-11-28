#include "dht11.h"
#include "esp_log.h"
#include "esp_rom_sys.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "DHT11";

esp_err_t dht11_init(gpio_num_t pin)
{
    gpio_config_t io_conf = {
        .pin_bit_mask = (1ULL << pin),
        .mode = GPIO_MODE_INPUT_OUTPUT_OD,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };
    esp_err_t err = gpio_config(&io_conf);
    if (err == ESP_OK) {
        gpio_set_level(pin, 1);
        ESP_LOGI(TAG, "DHT11 inicijalizovan na GPIO %d", pin);
    }
    return err;
}

static int wait_for_level(gpio_num_t pin, int level, int timeout_us)
{
    int elapsed = 0;
    while (gpio_get_level(pin) != level) {
        if (elapsed >= timeout_us) {
            return -1;
        }
        esp_rom_delay_us(1);
        elapsed++;
    }
    return elapsed;
}

bool dht11_read(gpio_num_t pin, float *temp, float *hum)
{
    uint8_t data[5] = {0};

    gpio_set_level(pin, 0);
    vTaskDelay(pdMS_TO_TICKS(20));
    gpio_set_level(pin, 1);
    esp_rom_delay_us(30);

    if (wait_for_level(pin, 0, 100) < 0) return false;
    if (wait_for_level(pin, 1, 100) < 0) return false;
    if (wait_for_level(pin, 0, 100) < 0) return false;

    for (int i = 0; i < 40; i++) {
        if (wait_for_level(pin, 1, 80) < 0) return false;
        int high_us = wait_for_level(pin, 0, 100);
        if (high_us < 0) return false;
        if (high_us > 40) {
            data[i / 8] |= (1U << (7 - (i % 8)));
        }
    }

    uint8_t sum = (uint8_t)(data[0] + data[1] + data[2] + data[3]);
    if (sum != data[4]) {
        return false;
    }

    if (hum) *hum = (float)data[0] + ((float)data[1] * 0.1f);
    if (temp) *temp = (float)data[2] + ((float)data[3] * 0.1f);
    return true;
}