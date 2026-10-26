#include "http_client.h"

#include <stdio.h>
#include <string.h>

#include "esp_log.h"
#include "esp_http_client.h"
#include "esp_crt_bundle.h"

static const char *TAG = "HTTPS_CLIENT";

#define HTTPS_SERVER_URL "https://ce59-109-245-36-164.ngrok-free.app"

esp_err_t https_client_send_sensor_data(
    float temperature,
    float humidity
)
{
    char json_data[128];

    int length = snprintf(
        json_data,
        sizeof(json_data),
        "{\"temperature\":%.1f,\"humidity\":%.1f}",
        (double)temperature,
        (double)humidity
    );

    if (length < 0 || length >= sizeof(json_data))
    {
        ESP_LOGE(TAG, "Greska pri formiranju JSON podataka");
        return ESP_FAIL;
    }

    esp_http_client_config_t config = {
        .url = HTTPS_SERVER_URL,
        .method = HTTP_METHOD_POST,
        .timeout_ms = 10000,
        .crt_bundle_attach = esp_crt_bundle_attach,
    };

    esp_http_client_handle_t client =
        esp_http_client_init(&config);

    if (client == NULL)
    {
        ESP_LOGE(TAG, "Ne mogu da kreiram HTTP klijent");
        return ESP_FAIL;
    }

    esp_err_t err = esp_http_client_set_header(
        client,
        "Content-Type",
        "application/json"
    );

    if (err == ESP_OK)
    {
        err = esp_http_client_set_post_field(
            client,
            json_data,
            length
        );
    }

    if (err == ESP_OK)
    {
        ESP_LOGI(TAG, "Saljem podatke: %s", json_data);

        err = esp_http_client_perform(client);
    }

    if (err == ESP_OK)
    {
        int status_code =
            esp_http_client_get_status_code(client);

        ESP_LOGI(TAG, "HTTP status: %d", status_code);

        if (status_code >= 200 && status_code < 300)
        {
            ESP_LOGI(TAG, "Podaci su uspesno poslati");
        }
        else
        {
            ESP_LOGE(
                TAG,
                "Server je vratio HTTP status %d",
                status_code
            );

            err = ESP_FAIL;
        }
    }
    else
    {
        ESP_LOGE(
            TAG,
            "HTTPS zahtev nije uspeo: %s",
            esp_err_to_name(err)
        );
    }

    esp_http_client_cleanup(client);

    return err;
}