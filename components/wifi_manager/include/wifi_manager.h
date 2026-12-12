#pragma once

#include <stdbool.h>
#include <stdint.h>
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Inicijalizuje Wi-Fi STA netif, event loop, event handlere i konfiguraciju iz Kconfig-a.
 *
 * @return
 *  - ESP_OK: uspesno inicijalizovano
 *  - ESP_ERR_INVALID_ARG: neispravan SSID ili predugacka lozinka
 *  - ESP_ERR_NO_MEM: greska pri alokaciji event grupe
 *  - ostali esp_err_t kodovi u slucaju greske pri inicijalizaciji mreze/Wi-Fi drajvera
 */
esp_err_t wifi_manager_init(void);

/**
 * @brief Pokrece Wi-Fi drajver u STA rezimu i zapocinje povezivanje.
 *
 * @return
 *  - ESP_OK: uspesno pokrenuto
 *  - ESP_ERR_INVALID_STATE: pozvano pre wifi_manager_init()
 *  - ostali esp_err_t kodovi ako esp_wifi_start() ne uspe
 */
esp_err_t wifi_manager_start(void);

/**
 * @brief Proverava da li je uredjaj povezan na Wi-Fi i da li je dobijena IP adresa.
 *
 * @return true ako je povezan, inace false.
 */
bool wifi_manager_is_connected(void);

/**
 * @brief Ceka dok se ne dobije IP adresa ili ne istekne zadati timeout.
 *
 * @param timeout_ms Maksimalno vreme cekanja u milisekundama (0 = beskonacno cekanje).
 *
 * @return
 *  - ESP_OK: dobijena IP adresa
 *  - ESP_ERR_TIMEOUT: isteklo vreme cekanja
 *  - ESP_ERR_INVALID_STATE: pozvano pre init() ili start()
 */
esp_err_t wifi_manager_wait_connected(uint32_t timeout_ms);

#ifdef __cplusplus
}
#endif