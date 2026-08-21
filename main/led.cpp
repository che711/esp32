#include "led.h"

#include "driver/gpio.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "led";

static const gpio_num_t LED_GPIO = GPIO_NUM_2;
static const int LED_PERIOD_MS = 500;

// Отдельная задача, чтобы мигание не зависело от того, чем занят app_main.
static void led_task(void *arg)
{
    gpio_config_t cfg = {};
    cfg.pin_bit_mask = 1ULL << LED_GPIO;
    cfg.mode = GPIO_MODE_OUTPUT;
    cfg.pull_up_en = GPIO_PULLUP_DISABLE;
    cfg.pull_down_en = GPIO_PULLDOWN_DISABLE;
    cfg.intr_type = GPIO_INTR_DISABLE;
    ESP_ERROR_CHECK(gpio_config(&cfg));

    ESP_LOGI(TAG, "blinking on GPIO%d, period %d ms", (int)LED_GPIO, LED_PERIOD_MS * 2);

    int level = 0;
    while (true) {
        level = !level;
        gpio_set_level(LED_GPIO, level);
        vTaskDelay(pdMS_TO_TICKS(LED_PERIOD_MS));
    }
}

void led_start(void)
{
    xTaskCreate(led_task, "led", 2048, nullptr, 3, nullptr);
}
