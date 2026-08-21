#include <cstdio>

#include "esp_chip_info.h"
#include "esp_log.h"
#include "esp_event.h"
#include "esp_system.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "nvs_flash.h"

#include "ble.h"
#include "led.h"
#include "wifi_scan.h"

static const char *TAG = "devesp32";

static void log_chip_info(void)
{
    esp_chip_info_t info;
    esp_chip_info(&info);
    ESP_LOGI(TAG, "chip: %d cores, rev %d, free heap %u bytes",
             info.cores, info.revision, (unsigned)esp_get_free_heap_size());
}

// Общее хранилище для Wi-Fi и BLE — инициализируем один раз до их старта.
static void nvs_init(void)
{
    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        err = nvs_flash_init();
    }
    ESP_ERROR_CHECK(err);
}

// app_main вызывается из C-кода ESP-IDF, поэтому нужен extern "C":
// без него линковщик не найдёт символ из-за манглинга имён C++.
extern "C" void app_main(void)
{
    ESP_LOGI(TAG, "devesp32 started");
    log_chip_info();

    nvs_init();
    ESP_ERROR_CHECK(esp_event_loop_create_default());

    led_start();
    wifi_scan_start();
    ble_start();

    // Раз в 10 секунд показываем, что система жива — заодно видно,
    // не течёт ли память.
    while (true) {
        vTaskDelay(pdMS_TO_TICKS(10000));
        ESP_LOGI(TAG, "alive, free heap %u bytes", (unsigned)esp_get_free_heap_size());
    }
}
