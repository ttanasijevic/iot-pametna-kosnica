
#include "dht11.h"

#include <stdint.h>
#include <stdbool.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "driver/gpio.h"
#include "esp_timer.h"

#define DHT_PIN GPIO_NUM_4

static portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;

// Inicijalizacija senzora
void dht11_init(void)
{
    gpio_reset_pin(DHT_PIN);
    gpio_set_direction(DHT_PIN, GPIO_MODE_INPUT);
    gpio_set_pull_mode(DHT_PIN, GPIO_PULLUP_ONLY);
}

// Cekanje promene logickog nivoa
static bool wait_level(int level, int timeout_us)
{
    int64_t start = esp_timer_get_time();

    while (gpio_get_level(DHT_PIN) == level)
    {
        if (esp_timer_get_time() - start >= timeout_us)
        {
            return false;
        }
    }

    return true;
}

// Ocitavanje temperature i vlaznosti
esp_err_t dht11_read(float *temperature, float *humidity)
{
    uint8_t data[5] = {0};

    // Slanje start signala
    gpio_set_direction(DHT_PIN, GPIO_MODE_INPUT_OUTPUT_OD);
    gpio_set_level(DHT_PIN, 0);

    vTaskDelay(pdMS_TO_TICKS(25));

    taskENTER_CRITICAL(&mux);

    // Oslobadjanje DATA linije
    gpio_set_level(DHT_PIN, 1);
    gpio_set_direction(DHT_PIN, GPIO_MODE_INPUT);

    // Cekanje odgovora senzora
    if (!wait_level(1, 120))
        goto timeout;

    if (!wait_level(0, 120))
        goto timeout;

    if (!wait_level(1, 120))
        goto timeout;

    // Citanje 40 bitova
    for (int i = 0; i < 40; i++)
    {
        if (!wait_level(0, 100))
            goto timeout;

        int64_t start = esp_timer_get_time();

        if (!wait_level(1, 120))
            goto timeout;

        int64_t duration = esp_timer_get_time() - start;

        data[i / 8] <<= 1;

        if (duration > 40)
        {
            data[i / 8] |= 1;
        }
    }

    taskEXIT_CRITICAL(&mux);

    // Provera checksum-a
    uint8_t checksum = data[0] + data[1] +
                       data[2] + data[3];

    if (checksum != data[4])
    {
        return ESP_ERR_INVALID_CRC;
    }

    // Izracunavanje temperature i vlaznosti
    *humidity = data[0] + data[1] / 10.0f;
    *temperature = data[2] + data[3] / 10.0f;

    return ESP_OK;

timeout:
    taskEXIT_CRITICAL(&mux);
    return ESP_ERR_TIMEOUT;
}
