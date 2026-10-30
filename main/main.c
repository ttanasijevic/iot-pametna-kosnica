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
#include "nvs.h"

static const char *TAG = "MAIN";

void app_main(void)
{
    esp_err_t err = initialize_nvs();

    if (err == ESP_OK)
    {
        ESP_LOGI(TAG, "NVS je inicijalizovan.");
    }
    else
    {
        ESP_LOGW(TAG, "Ne mogu da inicijalizujem NVS.");
        return;
    }

    ESP_ERROR_CHECK(wifi_manager_init());

    ESP_ERROR_CHECK(wifi_manager_start());

    ESP_LOGI(TAG, "Cekam Wi-Fi konekciju...");

    err = wifi_manager_wait_connected(15000);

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
            continue;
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
