
#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <math.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "driver/i2c_master.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_timer.h"
#include "esp_rom_sys.h"
#include "esp_err.h"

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

// ---------- GLOBALNE PROMENLJIVE ----------

static i2c_master_dev_handle_t lcd;
static adc_oneshot_unit_handle_t adc;

static bool lcd_ready = false;
static portMUX_TYPE dht_mux = portMUX_INITIALIZER_UNLOCKED;

typedef struct {
    float x;
    float y;
    float z;
} Vector3;

static Vector3 reference;

// ---------- LCD 1602 ----------

// PCF8574 standardni raspored:
// P0=RS, P1=RW, P2=EN, P3=BL, P4-P7=DATA

#define LCD_RS 0x01
#define LCD_EN 0x04
#define LCD_BL 0x08

static esp_err_t lcd_write(uint8_t value)
{
    return i2c_master_transmit(
        lcd, &value, 1, 100
    );
}

static esp_err_t lcd_nibble(uint8_t value, bool rs)
{
    uint8_t out = (value & 0xF0) | LCD_BL;

    if (rs) out |= LCD_RS;

    esp_err_t err = lcd_write(out | LCD_EN);
    if (err != ESP_OK) return err;

    esp_rom_delay_us(2);

    err = lcd_write(out);
    esp_rom_delay_us(50);

    return err;
}

static esp_err_t lcd_send(uint8_t value, bool rs)
{
    esp_err_t err = lcd_nibble(value, rs);
    if (err != ESP_OK) return err;

    return lcd_nibble(value << 4, rs);
}

static esp_err_t lcd_command(uint8_t cmd)
{
    esp_err_t err = lcd_send(cmd, false);

    if (cmd == 0x01 || cmd == 0x02)
        vTaskDelay(pdMS_TO_TICKS(2));

    return err;
}

static esp_err_t lcd_line(int row, const char *text)
{
    esp_err_t err = lcd_command(
        0x80 | (row == 0 ? 0x00 : 0x40)
    );

    if (err != ESP_OK) return err;

    int i = 0;

    while (i < 16 && text[i]) {
        err = lcd_send((uint8_t)text[i], true);
        if (err != ESP_OK) return err;
        i++;
    }

    while (i < 16) {
        err = lcd_send(' ', true);
        if (err != ESP_OK) return err;
        i++;
    }

    return ESP_OK;
}

static bool lcd_init(void)
{
    i2c_master_bus_handle_t bus;

    i2c_master_bus_config_t cfg = {
        .i2c_port = I2C_NUM_0,
        .sda_io_num = SDA_PIN,
        .scl_io_num = SCL_PIN,
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true
    };

    if (i2c_new_master_bus(&cfg, &bus) != ESP_OK)
        return false;

    i2c_device_config_t dev = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = LCD_ADDR,
        .scl_speed_hz = 100000
    };

    if (i2c_master_probe(bus, LCD_ADDR, 100) != ESP_OK) {
        printf("LCD nije pronadjen na 0x27\n");
        return false;
    }

    if (i2c_master_bus_add_device(bus, &dev, &lcd) != ESP_OK)
        return false;

    vTaskDelay(pdMS_TO_TICKS(50));

    if (lcd_nibble(0x30, false) != ESP_OK) return false;
    vTaskDelay(pdMS_TO_TICKS(5));

    if (lcd_nibble(0x30, false) != ESP_OK) return false;
    esp_rom_delay_us(150);

    if (lcd_nibble(0x30, false) != ESP_OK) return false;
    if (lcd_nibble(0x20, false) != ESP_OK) return false;

    if (lcd_command(0x28) != ESP_OK) return false;
    if (lcd_command(0x08) != ESP_OK) return false;
    if (lcd_command(0x01) != ESP_OK) return false;
    if (lcd_command(0x06) != ESP_OK) return false;
    if (lcd_command(0x0C) != ESP_OK) return false;

    printf("LCD inicijalizovan\n");
    return true;
}

static void show_lcd(const char *line1, const char *line2)
{
    if (!lcd_ready) return;

    if (lcd_line(0, line1) != ESP_OK ||
        lcd_line(1, line2) != ESP_OK) {
        printf("LCD komunikaciona greska\n");
        lcd_ready = false;
    }
}

// ---------- DHT11 ----------

static bool wait_level(int level, int timeout_us)
{
    int64_t start = esp_timer_get_time();

    while (gpio_get_level(DHT_PIN) != level) {
        if (esp_timer_get_time() - start >= timeout_us)
            return false;
    }

    return true;
}

static bool dht_read(float *temp, float *hum)
{
    uint8_t data[5] = {0};
    bool ok = true;

    gpio_set_direction(DHT_PIN, GPIO_MODE_OUTPUT_OD);
    gpio_set_level(DHT_PIN, 0);

    vTaskDelay(pdMS_TO_TICKS(20));

    // Kratko vremenski osetljivo ocitavanje
    taskENTER_CRITICAL(&dht_mux);

    gpio_set_level(DHT_PIN, 1);
    gpio_set_direction(DHT_PIN, GPIO_MODE_INPUT);

    do {
        if (!wait_level(0, 150) ||
            !wait_level(1, 150) ||
            !wait_level(0, 150)) {
            ok = false;
            break;
        }

        for (int i = 0; i < 40; i++) {
            if (!wait_level(1, 100)) {
                ok = false;
                break;
            }

            int64_t start = esp_timer_get_time();

            if (!wait_level(0, 120)) {
                ok = false;
                break;
            }

            int64_t duration =
                esp_timer_get_time() - start;

            data[i / 8] <<= 1;

            if (duration > 40)
                data[i / 8] |= 1;
        }
    } while (0);

    taskEXIT_CRITICAL(&dht_mux);

    if (!ok) return false;

    uint8_t checksum = (uint8_t)(
        data[0] + data[1] + data[2] + data[3]
    );

    if (checksum != data[4])
        return false;

    *hum = data[0] + data[1] * 0.1f;

    *temp = (data[2] & 0x7F) +
            data[3] * 0.1f;

    if (data[2] & 0x80)
        *temp = -*temp;

    return true;
}

// ---------- AKCELEROMETAR ----------

static void accel_init(void)
{
    adc_oneshot_unit_init_cfg_t unit_cfg = {
        .unit_id = ADC_UNIT_1
    };

    ESP_ERROR_CHECK(
        adc_oneshot_new_unit(&unit_cfg, &adc)
    );

    adc_oneshot_chan_cfg_t channel_cfg = {
        .atten = ADC_ATTEN_DB_12,
        .bitwidth = ADC_BITWIDTH_12
    };

    ESP_ERROR_CHECK(
        adc_oneshot_config_channel(
            adc, X_CHANNEL, &channel_cfg)
    );

    ESP_ERROR_CHECK(
        adc_oneshot_config_channel(
            adc, Y_CHANNEL, &channel_cfg)
    );

    ESP_ERROR_CHECK(
        adc_oneshot_config_channel(
            adc, Z_CHANNEL, &channel_cfg)
    );
}

// Prosecna ADC vrednost za smanjenje suma
static int read_average(adc_channel_t channel)
{
    int total = 0;
    int value = 0;

    for (int i = 0; i < SAMPLE_COUNT; i++) {
        ESP_ERROR_CHECK(
            adc_oneshot_read(adc, channel, &value)
        );

        total += value;
        esp_rom_delay_us(500);
    }

    return total / SAMPLE_COUNT;
}

static Vector3 accel_read(void)
{
    Vector3 v;

    v.x = (float)read_average(X_CHANNEL);
    v.y = (float)read_average(Y_CHANNEL);
    v.z = (float)read_average(Z_CHANNEL);

    return v;
}

// ---------- KALIBRACIJA ----------

// ADC vrednost pri 0g, priblizno 1.65V.
// Ovo je pocetna pretpostavka za 3.3V napajanje.
// Za precizno merenje potrebna je kalibracija.
#define ZERO_G 2048.0f

static Vector3 normalize_accel(Vector3 raw)
{
    Vector3 v;

    v.x = raw.x - ZERO_G;
    v.y = raw.y - ZERO_G;
    v.z = raw.z - ZERO_G;

    return v;
}

static float vector_length(Vector3 v)
{
    return sqrtf(v.x*v.x + v.y*v.y + v.z*v.z);
}

static float calculate_angle(Vector3 a, Vector3 b)
{
    float length_a = vector_length(a);
    float length_b = vector_length(b);

    if (length_a < 1.0f || length_b < 1.0f)
        return 0.0f;

    float dot = a.x*b.x + a.y*b.y + a.z*b.z;

    float cosine = dot / (length_a * length_b);

    if (cosine > 1.0f) cosine = 1.0f;
    if (cosine < -1.0f) cosine = -1.0f;

    return acosf(cosine) * 180.0f / 3.14159265f;
}

static void calibrate_position(void)
{
    printf("Kalibracija: ne pomeraj senzor!\n");

    show_lcd("KALIBRACIJA", "Ne pomeraj!");

    Vector3 sum = {0};

    for (int i = 0; i < 30; i++) {
        Vector3 v = normalize_accel(accel_read());

        sum.x += v.x;
        sum.y += v.y;
        sum.z += v.z;

        vTaskDelay(pdMS_TO_TICKS(50));
    }

    reference.x = sum.x / 30.0f;
    reference.y = sum.y / 30.0f;
    reference.z = sum.z / 30.0f;

    printf("Kalibracija zavrsena\n");
}

// ---------- GLAVNI PROGRAM ----------

void app_main(void)
{
    gpio_reset_pin(DHT_PIN);
    gpio_set_direction(DHT_PIN, GPIO_MODE_INPUT);
    gpio_set_pull_mode(DHT_PIN, GPIO_PULLUP_ONLY);

    accel_init();

    lcd_ready = lcd_init();

    if (!lcd_ready)
        printf("LCD nije dostupan, nastavljam test\n");

    vTaskDelay(pdMS_TO_TICKS(2000));

    calibrate_position();

    float temp = 0;
    float hum = 0;
    bool have_dht = false;

    // Upozorenje ostaje aktivno do stabilizacije
    bool alarm = false;
    int stable_count = 0;

    while (1) {

        // 1. DHT11
        float new_temp, new_hum;

        if (dht_read(&new_temp, &new_hum)) {
            temp = new_temp;
            hum = new_hum;
            have_dht = true;
        } else {
            printf("DHT11: greska ocitavanja\n");
        }

        // 2. Akcelerometar
        Vector3 raw = accel_read();
        Vector3 current = normalize_accel(raw);

        float angle =
            calculate_angle(reference, current);

        printf("\n--- PAMETNA KOSNICA ---\n");

        if (have_dht) {
            printf("Temperatura: %.1f C\n", temp);
            printf("Vlaznost: %.1f %%\n", hum);
        } else {
            printf("DHT11: nema podataka\n");
        }

        printf("GY61 X: %.0f Y: %.0f Z: %.0f\n",
               raw.x, raw.y, raw.z);

        printf("Procenjeni nagib: %.1f stepeni\n",
               angle);

        // 3. Detekcija nagiba
        if (angle >= ANGLE_LIMIT) {
            alarm = true;
            stable_count = 0;
        } else if (alarm) {
            stable_count++;

            // Nakon 3 uzastopna stabilna citanja
            if (stable_count >= 3) {
                alarm = false;
                stable_count = 0;
            }
        }

        // 4. Prikaz na LCD-u
        char line1[17];
        char line2[17];

        if (alarm) {
            snprintf(line1, sizeof(line1),
                     "POMERENO!");

            snprintf(line2, sizeof(line2),
                     "Nagib: %.1f", angle);

            printf("ALARM: POMERENO!\n");

        } else if (have_dht) {
            snprintf(line1, sizeof(line1),
                     "Temp: %.1f C", temp);

            snprintf(line2, sizeof(line2),
                     "Vlaznost: %.1f%%", hum);

            printf("Status: NORMALNO\n");

        } else {
            snprintf(line1, sizeof(line1),
                     "DHT11 GRESKA");

            snprintf(line2, sizeof(line2),
                     "Nema podataka");
        }

        show_lcd(line1, line2);

        vTaskDelay(pdMS_TO_TICKS(2000));
    }
}
