#ifndef HTTP_CLIENT_H
#define HTTP_CLIENT_H

#include <stdint.h>
#include "esp_err.h"

esp_err_t https_client_send_sensor_data(
    float temperature,
    float humidity,
    int x,
    int y,
    int z,
    int32_t weight_raw
);

#endif