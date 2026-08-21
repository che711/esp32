#include "wifi_scan.h"

#include <cstring>

#include "esp_event.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_wifi.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "wifi";

static const uint16_t SCAN_MAX_AP = 20;
static const int SCAN_PERIOD_MS = 15000;

static const char *auth_mode_str(wifi_auth_mode_t mode)
{
    switch (mode) {
    case WIFI_AUTH_OPEN:            return "OPEN";
    case WIFI_AUTH_WEP:             return "WEP";
    case WIFI_AUTH_WPA_PSK:         return "WPA";
    case WIFI_AUTH_WPA2_PSK:        return "WPA2";
    case WIFI_AUTH_WPA_WPA2_PSK:    return "WPA/WPA2";
    case WIFI_AUTH_WPA3_PSK:        return "WPA3";
    case WIFI_AUTH_WPA2_WPA3_PSK:   return "WPA2/WPA3";
    default:                        return "?";
    }
}

static void wifi_scan_once(void)
{
    // Блокирующий скан: функция вернётся, когда эфир будет прослушан.
    esp_err_t err = esp_wifi_scan_start(nullptr, true);
    if (err != ESP_OK) {
        ESP_LOGW(TAG, "scan failed to start: %s", esp_err_to_name(err));
        return;
    }

    // Порядок важен: esp_wifi_scan_get_ap_records() освобождает внутренний
    // список точек, после неё esp_wifi_scan_get_ap_num() вернёт 0.
    uint16_t total = 0;
    ESP_ERROR_CHECK(esp_wifi_scan_get_ap_num(&total));

    wifi_ap_record_t ap[SCAN_MAX_AP];
    uint16_t count = SCAN_MAX_AP;
    memset(ap, 0, sizeof(ap));
    ESP_ERROR_CHECK(esp_wifi_scan_get_ap_records(&count, ap));

    ESP_LOGI(TAG, "networks found: %u (showing %u)", total, count);
    for (uint16_t i = 0; i < count; i++) {
        ESP_LOGI(TAG, "  %2u. %-32s ch%-3d %4d dBm  %s",
                 i + 1,
                 reinterpret_cast<const char *>(ap[i].ssid),
                 ap[i].primary,
                 ap[i].rssi,
                 auth_mode_str(ap[i].authmode));
    }
}

static void wifi_task(void *arg)
{
    while (true) {
        wifi_scan_once();
        vTaskDelay(pdMS_TO_TICKS(SCAN_PERIOD_MS));
    }
}

void wifi_scan_start(void)
{
    // NVS уже инициализирован в app_main — Wi-Fi хранит там калибровку.
    ESP_ERROR_CHECK(esp_netif_init());
    esp_netif_create_default_wifi_sta();

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_start());

    xTaskCreate(wifi_task, "wifi_scan", 4096, nullptr, 4, nullptr);
}
