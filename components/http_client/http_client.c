#include "http_client.h"

#include <stdio.h>
#include <inttypes.h>

#include "esp_log.h"
#include "esp_http_client.h"
#include "esp_crt_bundle.h"

static const char *TAG = "HTTPS_CLIENT";

#define HTTPS_SERVER_URL "https://example.com"

esp_err_t https_client_send_sensor_data(
    float temperature,
    float humidity,
    int x,
    int y,
    int z,
    int32_t weight_raw
)
{
    // 1. Formiranje JSON podataka

    char json_data[256];

    int length = snprintf(
        json_data,
        sizeof(json_data),
        "{"
        "\"temperature\":%.1f,"
        "\"humidity\":%.1f,"
        "\"acceleration_x_raw\":%d,"
        "\"acceleration_y_raw\":%d,"
        "\"acceleration_z_raw\":%d,"
        "\"weight_raw\":%" PRId32
        "}",
        (double)temperature,
        (double)humidity,
        x,
        y,
        z,
        weight_raw
    );

    if (length < 0 || length >= sizeof(json_data))
    {
        ESP_LOGE(TAG, "Greska pri formiranju JSON podataka");
        return ESP_FAIL;
    }

    // 2. Konfiguracija HTTPS klijenta

    esp_http_client_config_t config = {
        .url = HTTPS_SERVER_URL,
        .method = HTTP_METHOD_POST,
        .timeout_ms = 10000,
        .crt_bundle_attach = esp_crt_bundle_attach,
    };

    // 3. Inicijalizacija klijenta

    esp_http_client_handle_t client =
        esp_http_client_init(&config);

    if (client == NULL)
    {
        ESP_LOGE(TAG, "Ne mogu da kreiram HTTP klijent");
        return ESP_FAIL;
    }

    // 4. Postavljanje zaglavlja

    esp_err_t err = esp_http_client_set_header(
        client,
        "Content-Type",
        "application/json"
    );

    // 5. Postavljanje tela zahteva

    if (err == ESP_OK)
    {
        err = esp_http_client_set_post_field(
            client,
            json_data,
            length
        );
    }

    // 6. Slanje zahteva serveru

    if (err == ESP_OK)
    {
        ESP_LOGI(TAG, "Saljem podatke: %s", json_data);

        err = esp_http_client_perform(client);
    }

    // 7. Provera odgovora servera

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

    // 8. Oslobadjanje resursa

    esp_http_client_cleanup(client);

    return err;
}