#include "lcd1602.h"
#include <stdbool.h>

#include "esp_rom_sys.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define LCD_BACKLIGHT 0x08
#define LCD_ENABLE    0x04
#define LCD_RS        0x01
#define I2C_TIMEOUT_MS 1000

static i2c_master_dev_handle_t s_lcd_device;

static esp_err_t expander_write(uint8_t value)
{
    return i2c_master_transmit(s_lcd_device, &value, 1, I2C_TIMEOUT_MS);
}

static esp_err_t write_nibble(uint8_t nibble, bool data)
{
    uint8_t value = (uint8_t)((nibble << 4) | LCD_BACKLIGHT |
                              (data ? LCD_RS : 0));
    esp_err_t err = expander_write(value);
    if (err != ESP_OK) {
        return err;
    }

    err = expander_write(value | LCD_ENABLE);
    if (err != ESP_OK) {
        return err;
    }
    esp_rom_delay_us(1);

    return expander_write(value);
}

static esp_err_t write_byte(uint8_t value, bool data)
{
    esp_err_t err = write_nibble(value >> 4, data);
    if (err != ESP_OK) {
        return err;
    }
    return write_nibble(value & 0x0F, data);
}

static esp_err_t lcd_command(uint8_t command)
{
    esp_err_t err = write_byte(command, false);
    if (err == ESP_OK && (command == 0x01 || command == 0x02)) {
        vTaskDelay(pdMS_TO_TICKS(2));
    }
    return err;
}

esp_err_t lcd1602_init(const lcd1602_config_t *config)
{
    if (config == NULL || config->addr > 0x7F ||
        config->scl_speed_hz == 0) {
        return ESP_ERR_INVALID_ARG;
    }

    i2c_master_bus_config_t bus_config = {
        .i2c_port = config->i2c_port,
        .sda_io_num = config->sda_pin,
        .scl_io_num = config->scl_pin,
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true,
    };

    i2c_master_bus_handle_t bus;
    esp_err_t err = i2c_new_master_bus(&bus_config, &bus);
    if (err != ESP_OK) {
        return err;
    }

    i2c_device_config_t device_config = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = config->addr,
        .scl_speed_hz = config->scl_speed_hz,
    };

    err = i2c_master_bus_add_device(bus, &device_config, &s_lcd_device);
    if (err != ESP_OK) {
        return err;
    }

    vTaskDelay(pdMS_TO_TICKS(50));

    // Initialize the LCD in 4-bit mode.
    if ((err = write_nibble(0x03, false)) != ESP_OK) return err;
    vTaskDelay(pdMS_TO_TICKS(5));
    if ((err = write_nibble(0x03, false)) != ESP_OK) return err;
    vTaskDelay(pdMS_TO_TICKS(1));
    if ((err = write_nibble(0x03, false)) != ESP_OK) return err;
    if ((err = write_nibble(0x02, false)) != ESP_OK) return err;

    if ((err = lcd_command(0x28)) != ESP_OK) return err; // 4-bit, 2 lines
    if ((err = lcd_command(0x0C)) != ESP_OK) return err; // Display on
    if ((err = lcd_command(0x06)) != ESP_OK) return err; // Increment cursor
    return lcd_command(0x01);                            // Clear display
}

esp_err_t lcd1602_show(const char *line1, const char *line2)
{
    if (line1 == NULL || line2 == NULL || s_lcd_device == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    const char *lines[2] = {line1, line2};
    const uint8_t row_offsets[2] = {0x00, 0x40};

    for (int row = 0; row < 2; ++row) {
        esp_err_t err = lcd_command((uint8_t)(0x80 | row_offsets[row]));
        if (err != ESP_OK) {
            return err;
        }

        for (int col = 0; col < 16; ++col) {
            char ch = lines[row][col];
            if (ch == '\0') {
                // Pad shorter strings to erase leftover characters.
                for (; col < 16; ++col) {
                    err = write_byte(' ', true);
                    if (err != ESP_OK) {
                        return err;
                    }
                }
                break;
            }

            err = write_byte((uint8_t)ch, true);
            if (err != ESP_OK) {
                return err;
            }
        }
    }

    return ESP_OK;
}