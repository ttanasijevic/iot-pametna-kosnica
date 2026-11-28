#include <stdio.h>
#include <stdbool.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_err.h"

#include "dht11.h"
#include "gy61.h"
#include "lcd1602.h"

// ---------- PODESAVANJA ----------

#define DHT_PIN GPIO_NUM_4

#define SDA_PIN GPIO_NUM_8
#define SCL_PIN GPIO_NUM_9
#define LCD_ADDR 0x27

#define X_CHANNEL ADC_CHANNEL_0
#define Y_CHANNEL ADC_CHANNEL_1
#define Z_CHANNEL ADC_CHANNEL_2

#define ANGLE_LIMIT 10.0f
#define SAMPLE_COUNT 20
#define ZERO_G 2048.0f

void app_main(void)
{
    ESP_ERROR_CHECK(dht11_init(DHT_PIN));

    gy61_config_t accel_cfg = {
        .unit = ADC_UNIT_1,
        .x_ch = X_CHANNEL,
        .y_ch = Y_CHANNEL,
        .z_ch = Z_CHANNEL,
        .sample_count = SAMPLE_COUNT,
        .zero_g = ZERO_G
    };
    ESP_ERROR_CHECK(gy61_init(&accel_cfg));

    lcd1602_config_t lcd_cfg = {
        .i2c_port = I2C_NUM_0,
        .sda_pin = SDA_PIN,
        .scl_pin = SCL_PIN,
        .addr = LCD_ADDR,
        .scl_speed_hz = 100000
    };

    bool lcd_ready = (lcd1602_init(&lcd_cfg) == ESP_OK);
    if (!lcd_ready) {
        printf("LCD nije dostupan, nastavljam test\n");
    }

    vTaskDelay(pdMS_TO_TICKS(2000));

    printf("Kalibracija: ne pomeraj senzor!\n");
    if (lcd_ready) {
        lcd1602_show("KALIBRACIJA", "Ne pomeraj!");
    }

    gy61_vec3_t reference = {0};
    ESP_ERROR_CHECK(gy61_calibrate(30, &reference));
    printf("Kalibracija zavrsena\n");

    float temp = 0.0f;
    float hum = 0.0f;
    bool have_dht = false;

    bool alarm = false;
    int stable_count = 0;

    while (1) {
        float new_temp = 0.0f;
        float new_hum = 0.0f;

        if (dht11_read(DHT_PIN, &new_temp, &new_hum)) {
            temp = new_temp;
            hum = new_hum;
            have_dht = true;
        } else {
            printf("DHT11: greska ocitavanja\n");
        }

        gy61_vec3_t raw = {0};
        gy61_vec3_t current = {0};
        float angle = 0.0f;

        if (gy61_read_raw(&raw) == ESP_OK &&
            gy61_read_normalized(&current) == ESP_OK) {
            angle = gy61_angle_deg(reference, current);
        }

        printf("\n--- PAMETNA KOSNICA ---\n");

        if (have_dht) {
            printf("Temperatura: %.1f C\n", temp);
            printf("Vlaznost: %.1f %%\n", hum);
        } else {
            printf("DHT11: nema podataka\n");
        }

        printf("GY61 X: %.0f Y: %.0f Z: %.0f\n", raw.x, raw.y, raw.z);
        printf("Procenjeni nagib: %.1f stepeni\n", angle);

        if (angle >= ANGLE_LIMIT) {
            alarm = true;
            stable_count = 0;
        } else if (alarm) {
            stable_count++;
            if (stable_count >= 3) {
                alarm = false;
                stable_count = 0;
            }
        }

        char line1[17];
        char line2[17];

        if (alarm) {
            snprintf(line1, sizeof(line1), "POMERENO!");
            snprintf(line2, sizeof(line2), "Nagib: %.1f", angle);
            printf("ALARM: POMERENO!\n");
        } else if (have_dht) {
            snprintf(line1, sizeof(line1), "Temp: %.1f C", temp);
            snprintf(line2, sizeof(line2), "Vlaznost: %.1f%%", hum);
            printf("Status: NORMALNO\n");
        } else {
            snprintf(line1, sizeof(line1), "DHT11 GRESKA");
            snprintf(line2, sizeof(line2), "Nema podataka");
        }

        if (lcd_ready) {
            if (lcd1602_show(line1, line2) != ESP_OK) {
                printf("LCD komunikaciona greska\n");
                lcd_ready = false;
            }
        }

        vTaskDelay(pdMS_TO_TICKS(2000));
    }
}