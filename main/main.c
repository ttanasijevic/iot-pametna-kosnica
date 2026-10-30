#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "pir.h"
#include "buzzer.h"
#include "dht11.h"
#include "esp_log.h"
#include "wifi_manager.h"
#include "http_client.h"
#include "esp_log.h"
#include "services.h"

static const char *TAG = "MAIN";

void app_main(void)
{
    // ESP_LOGI(TAG, "Pokretanje aplikacije");

    // pir_init();
    // ESP_LOGI(TAG, "PIR senzor je inicijalizovan");

    // dht11_init();
    // ESP_LOGI(TAG, "DHT11 senzor je inicijalizovan");

    // buzzer_init();
    // ESP_LOGI(TAG, "BUZZER je inicijalizovan");

    // int previous_motion = -1;

    // while (1)
    // {
    //     float temperature;
    //     float humidity;

    //     int motion = pir_motion_detected();

    //     if (motion == 1 && previous_motion != 1)
    //     {
    //         ESP_LOGI(TAG, "Pokret detektovan!");
    //         ESP_LOGI(TAG, "Ukljucujem buzzer");
    //         ESP_ERROR_CHECK(buzzer_on());
    //     }
    //     else if (motion == 0 && previous_motion != 0)
    //     {
    //         ESP_LOGI(TAG, "Pokret vise nije detektovan");
    //         ESP_LOGI(TAG, "Iskljucujem buzzer");
    //         ESP_ERROR_CHECK(buzzer_off());
    //     }

    //     previous_motion = motion;

    // esp_err_t err = dht11_read(&temperature, &humidity);

    // if (err == ESP_OK)
    // {
    //     ESP_LOGI(TAG,
    //              "Temperatura: %.1f C | Vlaznost: %.1f %%",
    //              (double)temperature,
    //              (double)humidity);
    // }
    // else
    // {
    //     ESP_LOGE(TAG, "Greska citanja: %s",
    //              esp_err_to_name(err));
    // }

    ESP_ERROR_CHECK(wifi_manager_init());

    ESP_ERROR_CHECK(wifi_manager_start());

    ESP_LOGI(TAG, "Cekam Wi-Fi konekciju...");

    esp_err_t err = wifi_manager_wait_connected(15000);

    if (err == ESP_OK)
    {
        ESP_LOGI(TAG, "Wi-Fi povezan; uredjaj ima IP adresu");
    }
    else
    {
        ESP_LOGW(TAG, "Wi-Fi jos nije povezan; aplikacija nastavlja rad");
    }

    dht11_init();
    ESP_LOGI(TAG, "DHT11 senzor je inicijalizovan");

    while (1)
    {

        float temperature;
        float humidity;

        esp_err_t err_dht = dht11_read(&temperature, &humidity);

        if (err_dht == ESP_OK)
        {
            ESP_LOGI(TAG,
                     "Temperatura: %.1f C | Vlaznost: %.1f %%",
                     (double)temperature,
                     (double)humidity);
        }
        else
        {
            ESP_LOGE(TAG, "Greska citanja dht11: %s",
                     esp_err_to_name(err_dht));
        }

        if (wifi_manager_is_connected())
        {
            ESP_LOGI(TAG, "Wi-Fi status: povezan");

            esp_err_t https_err =
                send_temperature_and_humidity(
                    temperature,
                    humidity);

            if (https_err == ESP_OK)
            {
                ESP_LOGI(TAG, "Slanje podataka uspesno");
            }
            else
            {
                ESP_LOGE(
                    TAG,
                    "Slanje podataka nije uspelo: %s",
                    esp_err_to_name(https_err));
            }
        }
        else
        {
            ESP_LOGW(TAG, "Wi-Fi status: nije povezan");
        }

        vTaskDelay(pdMS_TO_TICKS(5000));
    }
}