#include "http_client.h"
#include "sdkconfig.h"

#include <stdio.h>
#include <inttypes.h>

#include "esp_log.h"
#include "esp_http_client.h"
#include "esp_crt_bundle.h"

#include <errno.h>
#include <string.h>

static const char *TAG = "HTTPS_CLIENT";

// ALPN - eksplicitno koriscenje HTTP/1.1
static const char *alpn_protocols[] = {
    "http/1.1",
    NULL
};


// =====================================================
// POST - Slanje podataka senzora
// =====================================================

esp_err_t https_client_send_sensor_data(
    float temperature,
    float humidity,
    int x,
    int y,
    int z,
    int32_t weight_raw
)
{
    // 1. Provera konfiguracije

    if (CONFIG_HTTP_CLIENT_SERVER_URL[0] == '\0' ||
        CONFIG_HTTP_CLIENT_API_KEY[0] == '\0')
    {
        ESP_LOGE(TAG, "Nedostaje URL ili API kljuc");
        return ESP_ERR_INVALID_STATE;
    }

    // 2. Formiranje JSON podataka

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

    if (length < 0 || length >= (int)sizeof(json_data))
    {
        ESP_LOGE(TAG, "Greska pri formiranju JSON podataka");
        return ESP_FAIL;
    }

    // 3. Konfiguracija HTTPS klijenta

    esp_http_client_config_t config = {
        .url = CONFIG_HTTP_CLIENT_SERVER_URL,
        .method = HTTP_METHOD_POST,
        .timeout_ms = 30000,
        .crt_bundle_attach = esp_crt_bundle_attach,
        .disable_auto_redirect = true,
        .alpn_protos = alpn_protocols,
    };

    // 4. Inicijalizacija HTTPS klijenta

    esp_http_client_handle_t client =
        esp_http_client_init(&config);

    if (client == NULL)
    {
        ESP_LOGE(TAG, "Ne mogu da kreiram HTTP klijent");
        return ESP_FAIL;
    }

    // 5. Postavljanje HTTP zaglavlja

    esp_err_t err = esp_http_client_set_header(
        client,
        "Content-Type",
        "application/json"
    );

    if (err == ESP_OK)
    {
        err = esp_http_client_set_header(
            client,
            "X-API-Key",
            CONFIG_HTTP_CLIENT_API_KEY
        );
    }

    if (err == ESP_OK)
    {
        err = esp_http_client_set_header(
            client,
            "Connection",
            "close"
        );
    }

    // 6. Otvaranje HTTPS konekcije

    if (err == ESP_OK)
    {
        ESP_LOGI(TAG, "KORAK 1: Otvaranje HTTPS konekcije");

        err = esp_http_client_open(client, length);

        if (err == ESP_OK)
        {
            ESP_LOGI(TAG, "KORAK 1: USPESNO");
        }
        else
        {
            ESP_LOGE(
                TAG,
                "KORAK 1: GRESKA: %s",
                esp_err_to_name(err)
            );
        }
    }

    // 7. Slanje JSON podataka

    if (err == ESP_OK)
    {
        ESP_LOGI(TAG, "KORAK 2: Slanje JSON podataka");

        int written = esp_http_client_write(
            client,
            json_data,
            length
        );

        ESP_LOGI(
            TAG,
            "Poslato %d od %d bajtova",
            written,
            length
        );

        if (written != length)
        {
            ESP_LOGE(TAG, "KORAK 2: GRESKA");
            err = ESP_FAIL;
        }
        else
        {
            ESP_LOGI(TAG, "KORAK 2: USPESNO");
        }
    }

    // 8. Citanje HTTP zaglavlja odgovora

    if (err == ESP_OK)
    {
        ESP_LOGI(TAG, "KORAK 3: Cekanje odgovora servera");

        int64_t response_length =
            esp_http_client_fetch_headers(client);

        ESP_LOGI(
            TAG,
            "Fetch headers rezultat: %" PRId64,
            response_length
        );

        if (response_length < 0)
        {
            ESP_LOGE(TAG, "KORAK 3: GRESKA");
            err = ESP_ERR_HTTP_FETCH_HEADER;
        }
        else
        {
            ESP_LOGI(TAG, "KORAK 3: USPESNO");
        }
    }

    // 9. Provera HTTP statusa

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

    // 10. Oslobadjanje resursa

    esp_http_client_cleanup(client);

    return err;
}

esp_err_t https_client_test_get(void)
{
    esp_http_client_config_t config = {
        .url = "https://repository-douglas-comparing-register.trycloudflare.com/",
        .method = HTTP_METHOD_GET,
        .timeout_ms = 30000,
        .crt_bundle_attach = esp_crt_bundle_attach,
        .disable_auto_redirect = true,
        .alpn_protos = alpn_protocols,
    };

    esp_http_client_handle_t client =
        esp_http_client_init(&config);

    if (client == NULL)
    {
        ESP_LOGE(TAG, "Inicijalizacija nije uspela");
        return ESP_FAIL;
    }

    ESP_LOGI(TAG, "TEST: Saljem GET zahtev");

    esp_err_t err = esp_http_client_perform(client);

    if (err == ESP_OK)
    {
        int status_code =
            esp_http_client_get_status_code(client);

        ESP_LOGI(TAG, "HTTP status = %d", status_code);

        if (status_code < 200 || status_code >= 300)
        {
            err = ESP_FAIL;
        }
    }
    else
    {
        // Detaljna dijagnostika

        int socket_errno =
            esp_http_client_get_errno(client);

        int tls_error_code = 0;
        int tls_flags = 0;

        esp_err_t tls_err =
            esp_http_client_get_and_clear_last_tls_error(
                client,
                &tls_error_code,
                &tls_flags
            );

        ESP_LOGE(TAG, "========== DIJAGNOSTIKA ==========");

        ESP_LOGE(
            TAG,
            "HTTP greska: %s",
            esp_err_to_name(err)
        );

        ESP_LOGE(
            TAG,
            "Socket errno: %d (%s)",
            socket_errno,
            strerror(socket_errno)
        );

        ESP_LOGE(
            TAG,
            "ESP TLS greska: %s (0x%x)",
            esp_err_to_name(tls_err),
            (unsigned int)tls_err
        );

        ESP_LOGE(
            TAG,
            "mbedTLS error code: %d",
            tls_error_code
        );

        ESP_LOGE(
            TAG,
            "mbedTLS error hex: 0x%x",
            (unsigned int)(
                tls_error_code < 0
                ? -tls_error_code
                : tls_error_code
            )
        );

        ESP_LOGE(
            TAG,
            "TLS certificate flags: 0x%x",
            (unsigned int)tls_flags
        );

        ESP_LOGE(
            TAG,
            "HTTP status: %d",
            esp_http_client_get_status_code(client)
        );

        ESP_LOGE(TAG, "==================================");
    }

    esp_http_client_cleanup(client);

    return err;
}