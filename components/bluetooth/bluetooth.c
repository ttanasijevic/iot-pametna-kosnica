#include "bluetooth.h"
#include <string.h>
#include "esp_log.h"
#include "esp_timer.h"
#include "nimble/nimble_port.h"
#include "nimble/nimble_port_freertos.h"
#include "host/ble_hs.h"
#include "services/gap/ble_svc_gap.h"
#include "services/gatt/ble_svc_gatt.h"

static const char *TAG = "BLE_WINDOW";

#define DEVICE_NAME "ESP32S3_BLE"
#define GATT_SVR_SVC_UUID  0xABF0
#define GATT_SVR_CHR_UUID  0xABF1

static uint8_t ble_addr_type;
static esp_timer_handle_t ble_timeout_timer = NULL;
static bool is_ble_running = false;

static void ble_app_advertise(void);

static int gatt_svr_chr_access(uint16_t conn_handle, uint16_t attr_handle,
                               struct ble_gatt_access_ctxt *ctxt, void *arg) {
    if (ctxt->op == BLE_GATT_ACCESS_OP_WRITE_CHR) {
        uint16_t len = OS_MBUF_PKTLEN(ctxt->om);
        char msg[256] = {0};

        if (len >= sizeof(msg)) {
            len = sizeof(msg) - 1;
        }

        ble_hs_mbuf_to_flat(ctxt->om, msg, len, NULL);
        ESP_LOGI(TAG, "Primljena poruka preko BLE (%d bajtova): %s", len, msg);

        if (strcmp(msg, "ping") == 0) {
            ESP_LOGI(TAG, "Akcija: Odgovor na PING!");
        }
        return 0;
    }
    return BLE_ATT_ERR_UNLIKELY;
}

static const struct ble_gatt_svc_def gatt_svr_svcs[] = {
    {
        .type = BLE_GATT_SVC_TYPE_PRIMARY,
        .uuid = BLE_UUID16_DECLARE(GATT_SVR_SVC_UUID),
        .characteristics = (struct ble_gatt_chr_def[]) {
            {
                .uuid = BLE_UUID16_DECLARE(GATT_SVR_CHR_UUID),
                .access_cb = gatt_svr_chr_access,
                .flags = BLE_GATT_CHR_F_WRITE | BLE_GATT_CHR_F_WRITE_NO_RSP,
            },
            { 0 }
        },
    },
    { 0 }
};

static int ble_gap_event(struct ble_gap_event *event, void *arg) {
    switch (event->type) {
        case BLE_GAP_EVENT_CONNECT:
            if (event->connect.status == 0) {
                ESP_LOGI(TAG, "Uredjaj povezan!");
            } else {
                ble_app_advertise();
            }
            break;

        case BLE_GAP_EVENT_DISCONNECT:
            ESP_LOGI(TAG, "Uredjaj diskonektovan.");
            if (is_ble_running) {
                ble_app_advertise();
            }
            break;

        default:
            break;
    }
    return 0;
}

static void ble_app_advertise(void) {
    struct ble_gap_adv_params adv_params = {0};
    struct ble_hs_adv_fields fields = {0};

    fields.flags = BLE_HS_ADV_F_DISC_GEN | BLE_HS_ADV_F_BREDR_UNSUP;
    fields.name = (uint8_t *)DEVICE_NAME;
    fields.name_len = strlen(DEVICE_NAME);
    fields.name_is_complete = 1;

    ble_gap_adv_set_fields(&fields);

    adv_params.conn_mode = BLE_GAP_CONN_MODE_UND;
    adv_params.disc_mode = BLE_GAP_DISC_MODE_GEN;
    ble_gap_adv_start(ble_addr_type, NULL, BLE_HS_FOREVER, &adv_params, ble_gap_event, NULL);
    ESP_LOGI(TAG, "BLE oglasavanje aktivno pod imenom: %s", DEVICE_NAME);
}

static void ble_on_sync(void) {
    ble_hs_id_infer_auto(0, &ble_addr_type);
    ble_app_advertise();
}

static void ble_host_task(void *param) {
    nimble_port_run();
    nimble_port_freertos_deinit();
}

static void ble_timeout_cb(void *arg) {
    ESP_LOGI(TAG, "Isteklo vreme (30s). Gasim Bluetooth...");
    bluetooth_stop();
}

esp_err_t bluetooth_start_window(uint32_t timeout_sec) {
    if (is_ble_running) {
        return ESP_OK;
    }

    ESP_LOGI(TAG, "Pokrecem Bluetooth na %lu sekundi...", timeout_sec);

    esp_err_t ret = nimble_port_init();
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Neuspela inicijalizacija NimBLE: %s", esp_err_to_name(ret));
        return ret;
    }

    ble_hs_cfg.sync_cb = ble_on_sync;

    ble_svc_gap_init();
    ble_svc_gatt_init();
    ble_gatts_count_cfg(gatt_svr_svcs);
    ble_gatts_add_svcs(gatt_svr_svcs);
    ble_svc_gap_device_name_set(DEVICE_NAME);

    nimble_port_freertos_init(ble_host_task);
    is_ble_running = true;

    const esp_timer_create_args_t timer_args = {
        .callback = &ble_timeout_cb,
        .name = "ble_timeout"
    };
    ESP_ERROR_CHECK(esp_timer_create(&timer_args, &ble_timeout_timer));
    ESP_ERROR_CHECK(esp_timer_start_once(ble_timeout_timer, timeout_sec * 1000000ULL));

    return ESP_OK;
}

void bluetooth_stop(void) {
    if (!is_ble_running) {
        return;
    }
    is_ble_running = false;

    if (ble_timeout_timer) {
        esp_timer_stop(ble_timeout_timer);
        esp_timer_delete(ble_timeout_timer);
        ble_timeout_timer = NULL;
    }

    int rc = nimble_port_stop();
    if (rc == 0) {
        nimble_port_deinit();
        ESP_LOGI(TAG, "Bluetooth ugasen i resursi oslobodjeni.");
    }
}