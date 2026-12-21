#include <stdio.h>
#include "services.h"
#include "http_client.h"
#include "esp_log.h"
#include "esp_mac.h"

#define DEVICE_LICENCE "ESP32-LICENSE-001"

static const char *TAG = "SERVICES";

esp_err_t send_temperature_and_humidity(float temperature, float humidity)
{

    char json_data[128];

    int length = snprintf(
        json_data,
        sizeof(json_data),
        "{\"licence\":\"%s\","
        "\"sensorType\":%d,"
        "\"temperature\":%.1f,"
        "\"humidity\":%.1f}",
        DEVICE_LICENCE,
        0,
        (double)temperature,
        (double)humidity);

    if (length < 0 || length >= sizeof(json_data))
    {
        ESP_LOGE(TAG, "Greska pri formiranju JSON podataka");
        return ESP_FAIL;
    }

    return https_client_send_sensor_data(json_data, length);
}

void get_device_strings(char *topic_buf, size_t topic_len,
                        char *id_buf, size_t id_len)
{
    uint8_t mac[6];
    esp_efuse_mac_get_default(mac);

    snprintf(id_buf, id_len, "ESP32-%02X%02X%02X%02X%02X%02X",
             mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);

    snprintf(topic_buf, topic_len, "esp32_%02x%02x%02x%02x%02x%02x/print",
             mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
}