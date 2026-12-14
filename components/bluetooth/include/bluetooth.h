#ifndef BLUETOOTH_H
#define BLUETOOTH_H

#include <stdint.h>
#include "esp_err.h"

esp_err_t bluetooth_start_window(uint32_t timeout_sec);
void bluetooth_stop(void);

#endif