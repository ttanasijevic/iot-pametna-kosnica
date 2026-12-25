#include <stdint.h>
#include <inttypes.h>
#include <stdbool.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"

#include "esp_log.h"
#include "esp_err.h"

#include "dht11.h"
#include "gy61.h"
#include "hx711.h"
#include "wifi_manager.h"
#include "http_client.h"

#define SENSOR_INTERVAL_MS   10000
#define MOVEMENT_INTERVAL_MS 500
#define STABILIZATION_MS     2000

static const char *TAG = "MAIN";
static const char *MOVEMENT_TAG = "MOVEMENT";

static SemaphoreHandle_t gy61_mutex = NULL;


// =====================================================
// TASK ZA DETEKCIJU POMERANJA KOSNICE
// =====================================================

static void movement_task(void *pvParameters)
{
    (void)pvParameters;

    float deviation;
    bool movement;

    while (1)
    {
        xSemaphoreTake(gy61_mutex, portMAX_DELAY);

        esp_err_t err = gy61_check_movement(
            &deviation,
            &movement
        );

        xSemaphoreGive(gy61_mutex);

        if (err == ESP_OK)
        {
            if (movement)
            {
                ESP_LOGW(
                    MOVEMENT_TAG,
                    "UPOZORENJE: Kosnica je pomerena! "
                    "Odstupanje: %.2f %%",
                    (double)deviation
                );
            }
            else
            {
                ESP_LOGI(
                    MOVEMENT_TAG,
                    "Kosnica miruje | Odstupanje: %.2f %%",
                    (double)deviation
                );
            }
        }
        else
        {
            ESP_LOGE(
                MOVEMENT_TAG,
                "GY-61 greska: %s",
                esp_err_to_name(err)
            );
        }

        vTaskDelay(pdMS_TO_TICKS(MOVEMENT_INTERVAL_MS));
    }
}


// =====================================================
// GLAVNI PROGRAM
// =====================================================

void app_main(void)
{
    float temperature;
    float humidity;

    int x, y, z;
    int32_t weight_raw;

    // Sprecavanje nepotrebnih DEBUG ispisa
    esp_log_level_set("HTTP_CLIENT", ESP_LOG_INFO);
    esp_log_level_set("esp-tls", ESP_LOG_WARN);
    esp_log_level_set("esp-tls-mbedtls", ESP_LOG_WARN);


    // =================================================
    // 1. INICIJALIZACIJA DHT11
    // =================================================

    dht11_init();

    ESP_LOGI(TAG, "DHT11 je inicijalizovan");


    // =================================================
    // 2. INICIJALIZACIJA GY-61
    // =================================================

    esp_err_t gy61_status = gy61_init();

    if (gy61_status == ESP_OK)
    {
        ESP_LOGI(TAG, "GY-61 je inicijalizovan");
    }
    else
    {
        ESP_LOGE(
            TAG,
            "GY-61 init greska: %s",
            esp_err_to_name(gy61_status)
        );
    }


    // =================================================
    // 3. INICIJALIZACIJA HX711
    // =================================================

    esp_err_t hx711_status = hx711_init();

    if (hx711_status == ESP_OK)
    {
        ESP_LOGI(TAG, "HX711 je inicijalizovan");
    }
    else
    {
        ESP_LOGE(
            TAG,
            "HX711 init greska: %s",
            esp_err_to_name(hx711_status)
        );
    }


    // =================================================
    // 4. STABILIZACIJA SENZORA
    // =================================================

    vTaskDelay(pdMS_TO_TICKS(STABILIZATION_MS));


    // =================================================
    // 5. REFERENTNI POLOZAJ AKCELEROMETRA
    // =================================================

    if (gy61_status == ESP_OK)
    {
        ESP_LOGI(
            TAG,
            "Odredjivanje referentnog polozaja..."
        );

        esp_err_t err = gy61_set_reference();

        if (err == ESP_OK)
        {
            ESP_LOGI(
                TAG,
                "Referentni polozaj je postavljen"
            );

            gy61_mutex = xSemaphoreCreateMutex();

            if (gy61_mutex != NULL)
            {
                BaseType_t result = xTaskCreate(
                    movement_task,
                    "movement_task",
                    4096,
                    NULL,
                    5,
                    NULL
                );

                if (result == pdPASS)
                {
                    ESP_LOGI(
                        TAG,
                        "Movement task je pokrenut"
                    );
                }
                else
                {
                    ESP_LOGE(
                        TAG,
                        "Movement task nije pokrenut"
                    );

                    vSemaphoreDelete(gy61_mutex);
                    gy61_mutex = NULL;
                }
            }
            else
            {
                ESP_LOGE(
                    TAG,
                    "Greska pri kreiranju mutex-a"
                );
            }
        }
        else
        {
            ESP_LOGE(
                TAG,
                "Greska referentnog polozaja: %s",
                esp_err_to_name(err)
            );
        }
    }


    // =================================================
    // 6. INICIJALIZACIJA WI-FI KONEKCIJE
    // =================================================

    esp_err_t wifi_status = wifi_manager_init();

    if (wifi_status == ESP_OK)
    {
        wifi_status = wifi_manager_start();
    }

    if (wifi_status != ESP_OK)
    {
        ESP_LOGE(
            TAG,
            "Wi-Fi greska: %s",
            esp_err_to_name(wifi_status)
        );
    }


    // =================================================
    // 7. GLAVNA PETLJA
    // =================================================

    while (1)
    {
        bool dht_ok = false;
        bool gy61_ok = false;
        bool hx711_ok = false;

        esp_err_t err;


        // ---------------------------------------------
        // DHT11 - TEMPERATURA I VLAZNOST
        // ---------------------------------------------

        err = dht11_read(
            &temperature,
            &humidity
        );

        if (err == ESP_OK)
        {
            dht_ok = true;

            ESP_LOGI(
                TAG,
                "DHT11: Temperatura: %.1f C | "
                "Vlaznost: %.1f %%",
                (double)temperature,
                (double)humidity
            );
        }
        else
        {
            ESP_LOGE(
                TAG,
                "DHT11 greska: %s",
                esp_err_to_name(err)
            );
        }


        // ---------------------------------------------
        // GY-61 - RAW VREDNOSTI AKCELEROMETRA
        // ---------------------------------------------

        if (gy61_status == ESP_OK)
        {
            if (gy61_mutex != NULL)
            {
                xSemaphoreTake(
                    gy61_mutex,
                    portMAX_DELAY
                );
            }

            err = gy61_read(&x, &y, &z);

            if (gy61_mutex != NULL)
            {
                xSemaphoreGive(gy61_mutex);
            }

            if (err == ESP_OK)
            {
                gy61_ok = true;

                ESP_LOGI(
                    TAG,
                    "GY-61: X=%d | Y=%d | Z=%d",
                    x, y, z
                );
            }
            else
            {
                ESP_LOGE(
                    TAG,
                    "GY-61 greska: %s",
                    esp_err_to_name(err)
                );
            }
        }


        // ---------------------------------------------
        // HX711 - MERENJE TEZINE
        // ---------------------------------------------

        if (hx711_status == ESP_OK)
        {
            err = hx711_read(&weight_raw);

            if (err == ESP_OK)
            {
                hx711_ok = true;

                ESP_LOGI(
                    TAG,
                    "HX711: RAW=%" PRId32,
                    weight_raw
                );
            }
            else
            {
                ESP_LOGE(
                    TAG,
                    "HX711 greska: %s",
                    esp_err_to_name(err)
                );
            }
        }


        // ---------------------------------------------
        // WI-FI I HTTPS KOMUNIKACIJA
        // ---------------------------------------------

        if (wifi_manager_is_connected())
        {
            ESP_LOGI(TAG, "Wi-Fi: POVEZAN");

            if (dht_ok && gy61_ok && hx711_ok)
            {
                ESP_LOGI(
                    TAG,
                    "Slanje podataka serveru..."
                );

                err = https_client_send_sensor_data(
                    temperature,
                    humidity,
                    x,
                    y,
                    z,
                    weight_raw
                );

                if (err == ESP_OK)
                {
                    ESP_LOGI(
                        TAG,
                        "Podaci uspesno poslati serveru"
                    );
                }
                else
                {
                    ESP_LOGE(
                        TAG,
                        "Slanje nije uspelo: %s",
                        esp_err_to_name(err)
                    );
                }
            }
            else
            {
                ESP_LOGW(
                    TAG,
                    "Slanje preskoceno: "
                    "neispravno ocitavanje senzora"
                );
            }
        }
        else
        {
            ESP_LOGW(TAG, "Wi-Fi: NIJE POVEZAN");
        }

        ESP_LOGI(TAG, "-------------------------");

        vTaskDelay(pdMS_TO_TICKS(SENSOR_INTERVAL_MS));
    }
}