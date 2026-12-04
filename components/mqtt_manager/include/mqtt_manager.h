#ifndef MQTT_MANAGER_H
#define MQTT_MANAGER_H

#include "esp_err.h"

esp_err_t mqtt_manager_init(void);
esp_err_t mqtt_manager_start(void);

#endif