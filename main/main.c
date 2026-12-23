
#include <stdint.h>
#include <inttypes.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "esp_log.h"
#include "esp_err.h"

#include "dht11.h"
#include "gy61.h"
#include "hx711.h"
#include "wifi_manager.h"

static const char *TAG = "MAIN";

void app_main(void)
{
    float temperature, humidity;
    int x, y, z;
    int32_t weight_raw;

    // 1. Inicijalizacija DHT11
    dht11_init();

    ESP_LOGI(TAG, "DHT11 je inicijalizovan.");


    // 2. Inicijalizacija GY-61
    esp_err_t gy61_status = gy61_init();

    if (gy61_status == ESP_OK)
    {
        ESP_LOGI(TAG, "GY-61 je inicijalizovan.");
    }
    else
    {
        ESP_LOGE(TAG, "GY-61 init greska: %s",
                 esp_err_to_name(gy61_status));
    }


    // 3. Inicijalizacija HX711
    esp_err_t hx711_status = hx711_init();

    if (hx711_status == ESP_OK)
    {
        ESP_LOGI(TAG, "HX711 je inicijalizovan.");
    }
    else
    {
        ESP_LOGE(TAG, "HX711 init greska: %s",
                 esp_err_to_name(hx711_status));
    }


    // 4. Inicijalizacija Wi-Fi managera
    esp_err_t wifi_status = wifi_manager_init();

    if (wifi_status == ESP_OK)
    {
        wifi_status = wifi_manager_start();
    }

    if (wifi_status != ESP_OK)
    {
        ESP_LOGE(TAG, "Wi-Fi greska: %s",
                 esp_err_to_name(wifi_status));
    }

    vTaskDelay(pdMS_TO_TICKS(2000));


    while (1)
    {
        // 1. DHT11
        esp_err_t err = dht11_read(
            &temperature, &humidity
        );

        if (err == ESP_OK)
        {
            ESP_LOGI(TAG,
                "DHT11: Temperatura: %.1f C | Vlaznost: %.1f %%",
                (double)temperature,
                (double)humidity);
        }
        else
        {
            ESP_LOGE(TAG, "DHT11 greska: %s",
                     esp_err_to_name(err));
        }


        // 2. GY-61
        if (gy61_status == ESP_OK)
        {
            err = gy61_read(&x, &y, &z);

            if (err == ESP_OK)
            {
                ESP_LOGI(TAG,
                         "GY-61: X=%d | Y=%d | Z=%d",
                         x, y, z);
            }
            else
            {
                ESP_LOGE(TAG, "GY-61 greska: %s",
                         esp_err_to_name(err));
            }
        }


        // 3. HX711
        if (hx711_status == ESP_OK)
        {
            err = hx711_read(&weight_raw);

            if (err == ESP_OK)
            {
                ESP_LOGI(TAG,
                         "HX711: RAW=%" PRId32,
                         weight_raw);
            }
            else
            {
                ESP_LOGE(TAG, "HX711 greska: %s",
                         esp_err_to_name(err));
            }
        }


        // 4. Provera Wi-Fi konekcije
        if (wifi_manager_is_connected())
        {
            ESP_LOGI(TAG, "Wi-Fi: POVEZAN");
        }
        else
        {
            ESP_LOGW(TAG, "Wi-Fi: NIJE POVEZAN");
        }

        ESP_LOGI(TAG, "-------------------------");

        vTaskDelay(pdMS_TO_TICKS(2000));
    }
}
