#include "mqtt_manager.h"

#include "esp_log.h"
#include "mqtt_client.h"

static const char *TAG = "MQTT_MANAGER";

#define MQTT_BROKER_URI  "mqtt://172.25.151.72:1883"
#define MQTT_USERNAME    "esp32_license_001"
#define MQTT_PASSWORD    "mqttpass"
#define MQTT_TOPIC_SUB   "esp32_license_001/print"

static esp_mqtt_client_handle_t s_client = NULL;

static void mqtt_event_handler(void *handler_args, esp_event_base_t base, int32_t event_id, void *event_data)
{
    esp_mqtt_event_handle_t event = event_data;

    switch ((esp_mqtt_event_id_t)event_id)
    {
    case MQTT_EVENT_CONNECTED:
        ESP_LOGI(TAG, "Povezan na MQTT broker!");
        int msg_id = esp_mqtt_client_subscribe(s_client, MQTT_TOPIC_SUB, 1);
        ESP_LOGI(TAG, "Pretplata na '%s' poslata (msg_id=%d)", MQTT_TOPIC_SUB, msg_id);
        break;

    case MQTT_EVENT_DISCONNECTED:
        ESP_LOGW(TAG, "Prekinuta veza sa MQTT brokerom.");
        break;

    case MQTT_EVENT_DATA:
        ESP_LOGI(TAG, ">>> PRIMLJENA MQTT PORUKA <<<");
        ESP_LOGI(TAG, "Tema: %.*s", event->topic_len, event->topic);
        ESP_LOGI(TAG, "Sadrzaj: %.*s", event->data_len, event->data);
        break;

    case MQTT_EVENT_ERROR:
        ESP_LOGE(TAG, "MQTT greska!");
        break;

    default:
        break;
    }
}

esp_err_t mqtt_manager_init(void)
{
    if (s_client != NULL)
    {
        return ESP_ERR_INVALID_STATE;
    }

    const esp_mqtt_client_config_t mqtt_cfg = {
        .broker.address.uri = MQTT_BROKER_URI,
        .credentials.username = MQTT_USERNAME,
        .credentials.authentication.password = MQTT_PASSWORD,
    };

    s_client = esp_mqtt_client_init(&mqtt_cfg);
    if (s_client == NULL)
    {
        ESP_LOGE(TAG, "Neuspesna inicijalizacija MQTT klijenta.");
        return ESP_FAIL;
    }

    return esp_mqtt_client_register_event(s_client, ESP_EVENT_ANY_ID, mqtt_event_handler, NULL);
}

esp_err_t mqtt_manager_start(void)
{
    if (s_client == NULL)
    {
        return ESP_ERR_INVALID_STATE;
    }

    return esp_mqtt_client_start(s_client);
}