#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "pir.h"
#include "esp_log.h"

static const char *TAG = "MAIN";

void app_main(void)
{
    ESP_LOGI(TAG, "Pokretanje aplikacije");

    pir_init();

    ESP_LOGI(TAG, "PIR senzor je inicijalizovan");

    int previous_motion = -1;

    while (1)
    {
        int motion = pir_motion_detected();

        if (motion == 1 && previous_motion != 1)
        {
            ESP_LOGI(TAG, "Pokret detektovan!");
        }
        else if (motion == 0 && previous_motion != 0)
        {
            ESP_LOGI(TAG, "Pokret vise nije detektovan");
        }

        previous_motion = motion;

        vTaskDelay(pdMS_TO_TICKS(200));
    }
}