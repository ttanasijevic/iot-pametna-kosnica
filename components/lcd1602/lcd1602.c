#include "lcd1602.h"
#include "esp_log.h"
#include "esp_rom_sys.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "LCD1602";

static void pulse_enable(const lcd1602_t *lcd)
{
    gpio_set_level(lcd->en, 1);
    esp_rom_delay_us(1);
    gpio_set_level(lcd->en, 0);
    esp_rom_delay_us(50);
}

static void write_nibble(const lcd1602_t *lcd, uint8_t nibble)
{
    gpio_set_level(lcd->d4, (nibble >> 0) & 0x01);
    gpio_set_level(lcd->d5, (nibble >> 1) & 0x01);
    gpio_set_level(lcd->d6, (nibble >> 2) & 0x01);
    gpio_set_level(lcd->d7, (nibble >> 3) & 0x01);
    pulse_enable(lcd);
}

static void lcd_send_byte(const lcd1602_t *lcd, uint8_t val, int rs_level)
{
    gpio_set_level(lcd->rs, rs_level);
    write_nibble(lcd, (val >> 4) & 0x0F);
    write_nibble(lcd, val & 0x0F);
    if (val == 0x01 || val == 0x02) {
        vTaskDelay(pdMS_TO_TICKS(2));
    }
}

esp_err_t lcd1602_init(const lcd1602_t *lcd)
{
    if (!lcd) return ESP_ERR_INVALID_ARG;
    gpio_config_t io_conf = {
        .pin_bit_mask = (1ULL << lcd->rs) | (1ULL << lcd->en) |
                        (1ULL << lcd->d4) | (1ULL << lcd->d5) |
                        (1ULL << lcd->d6) | (1ULL << lcd->d7),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };
    esp_err_t err = gpio_config(&io_conf);
    if (err != ESP_OK) return err;

    vTaskDelay(pdMS_TO_TICKS(40));
    gpio_set_level(lcd->rs, 0);
    gpio_set_level(lcd->en, 0);

    write_nibble(lcd, 0x03);
    vTaskDelay(pdMS_TO_TICKS(5));
    write_nibble(lcd, 0x03);
    esp_rom_delay_us(150);
    write_nibble(lcd, 0x03);
    esp_rom_delay_us(150);
    write_nibble(lcd, 0x02);
    esp_rom_delay_us(150);

    lcd_send_byte(lcd, 0x28, 0);
    lcd_send_byte(lcd, 0x0C, 0);
    lcd_send_byte(lcd, 0x06, 0);
    lcd_send_byte(lcd, 0x01, 0);

    ESP_LOGI(TAG, "LCD1602 inicijalizovan");
    return ESP_OK;
}

void lcd1602_clear(const lcd1602_t *lcd)
{
    if (!lcd) return;
    lcd_send_byte(lcd, 0x01, 0);
}

void lcd1602_set_cursor(const lcd1602_t *lcd, uint8_t col, uint8_t row)
{
    if (!lcd) return;
    uint8_t row_offsets[] = {0x00, 0x40};
    if (row > 1) row = 1;
    lcd_send_byte(lcd, (uint8_t)(0x80 | (col + row_offsets[row])), 0);
}

void lcd1602_print(const lcd1602_t *lcd, const char *str)
{
    if (!lcd || !str) return;
    while (*str) {
        lcd_send_byte(lcd, (uint8_t)(*str++), 1);
    }
}