#include <cstdio>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"

static const char *TAG = "devesp32";

// app_main вызывается из C-кода ESP-IDF, поэтому нужен extern "C":
// без него линковщик не найдёт символ из-за манглинга имён C++.
extern "C" void app_main(void)
{
    ESP_LOGI(TAG, "devesp32 started");

    while (true) {
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}
