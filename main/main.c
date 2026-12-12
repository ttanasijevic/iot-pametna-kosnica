#include <stdio.h>
#include <stdbool.h>
#include <stdint.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_err.h"
#include "esp_log.h"

#include "dht11.h"
#include "gy61.h"
#include "lcd1602.h"
#include "wifi_manager.h"

static const char *TAG = "MAIN";

/* TODO: Proveri i prilagodi ove pinove / adrese prema tvom projektu */
#ifndef I2C_NUM_0
#define I2C_NUM_0 0
#endif
#ifndef SDA_PIN
#define SDA_PIN 21
#endif
#ifndef SCL_PIN
#define SCL_PIN 22
#endif
#ifndef LCD_ADDR
#define LCD_ADDR 0x27
#endif

void app_main(void)
{
    ESP_LOGI(TAG, "Pokretanje sistema...");

    /* 1. Inicijalizacija LCD 1602 preko I2C */
    lcd1602_config_t lcd_cfg = {
        .i2c_port = I2C_NUM_0,
        .sda_pin = SDA_PIN,
        .scl_pin = SCL_PIN,
        .addr = LCD_ADDR,
        .scl_speed_hz = 100000
    };

    bool lcd_ready = (lcd1602_init(&lcd_cfg) == ESP_OK);
    if (!lcd_ready) {
        ESP_LOGW(TAG, "LCD nije spreman / nije pronadjen");
    } else {
        lcd1602_show("Pametna kosnica", "Inicijalizacija...");
    }

    /* 2. Inicijalizacija i kalibracija GY-61 */
    gy61_config_t accel_cfg = {
        .unit = ADC_UNIT_1,
        .x_ch = ADC_CHANNEL_0,
        .y_ch = ADC_CHANNEL_1,
        .z_ch = ADC_CHANNEL_2,
        .sample_count = 20,
        .zero_g = 2048.0f
    };
    ESP_ERROR_CHECK(gy61_init(&accel_cfg));

    if (lcd_ready) {
        lcd1602_show("Kalibracija...", "Molim sacekajte");
    }

    gy61_vec3_t reference = {0};
    ESP_ERROR_CHECK(gy61_calibrate(30, &reference));
    ESP_LOGI(TAG, "Kalibracija zavrsena");

    /* 3. Inicijalizacija DHT11 */
    /* TODO: Ako tvoj dht11.h ima init funkciju (npr. dht11_init(pin)), pozovi je ovde */

    /* 4. Pokretanje Wi-Fi managera */
    esp_err_t wifi_init_err = wifi_manager_init();
    if (wifi_init_err != ESP_OK) {
        ESP_LOGE(TAG, "Greska pri inicijalizaciji Wi-Fi-ja: %s", esp_err_to_name(wifi_init_err));
        if (lcd_ready) {
            lcd1602_show("Wi-Fi greska", "Proveri config");
        }
    } else {
        ESP_ERROR_CHECK(wifi_manager_start());

        if (lcd_ready) {
            lcd1602_show("Wi-Fi povezivanje", "Cekam IP...");
        }

        esp_err_t wifi_ret = wifi_manager_wait_connected(10000);
        if (wifi_ret != ESP_OK) {
            ESP_LOGW(TAG, "Wi-Fi nije povezan u roku (kod: %s)", esp_err_to_name(wifi_ret));
            if (lcd_ready) {
                lcd1602_show("Wi-Fi timeout", "Nastavljam...");
            }
        } else {
            ESP_LOGI(TAG, "Wi-Fi uspesno povezan");
            if (lcd_ready) {
                lcd1602_show("Wi-Fi povezan", "Spremno za rad");
            }
        }
    }

    vTaskDelay(pdMS_TO_TICKS(1500));

    /* 5. Glavna petlja citanja senzora i prikaza */
    while (1) {
        /* TODO: Ovde pozovi citanje sa DHT11 i GY-61 (npr. dht11_read, gy61_read)
         * i po potrebi osvezi prikaz na LCD-u preko lcd1602_show("...", "...") */

        if (wifi_manager_is_connected()) {
            ESP_LOGD(TAG, "Wi-Fi aktivan");
        }

        vTaskDelay(pdMS_TO_TICKS(2000));
    }
}