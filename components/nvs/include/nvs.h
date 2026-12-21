#ifndef NVS_STORAGE_H
#define NVS_STORAGE_H

#include <stddef.h>
#include <stdint.h>
#include "esp_err.h"

esp_err_t initialize_nvs(void);

esp_err_t nvs_write_i32(const char *key, int32_t value);
esp_err_t nvs_read_i32(const char *key, int32_t *out_value);

esp_err_t nvs_write_str(const char *key, const char *value);
esp_err_t nvs_read_str(const char *key, char *out_buf, size_t buf_size);

#endif