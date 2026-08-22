#include "led.h"

#include "driver/gpio.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "led";

// Описание одного светодиода: имя для логов, нога и полупериод мигания.
// Полупериод — это сколько горит и сколько не горит. 500 мс = полный
// цикл в секунду.
struct led_t {
    const char *name;
    gpio_num_t pin;
    int half_period_ms;
};

// Список светодиодов. Чтобы добавить ещё один — допишите строчку сюда,
// больше нигде ничего менять не нужно.
//
// Красный светодиод на самой плате — это индикатор питания, он припаян
// к 3.3 В и программно не управляется. Строчка ниже ждёт внешний
// светодиод, подключённый к GPIO4 через резистор на 220-330 Ом.
static const led_t LEDS[] = {
    { "blue", GPIO_NUM_2, 1500 },
    { "red",  GPIO_NUM_4, 150 },
};

// Одна задача на один светодиод: настроила ногу и мигает в своём темпе.
static void led_task(void *arg)
{
    const led_t *led = static_cast<const led_t *>(arg);

    gpio_config_t cfg = {};
    cfg.pin_bit_mask = 1ULL << led->pin;
    cfg.mode = GPIO_MODE_OUTPUT;
    cfg.pull_up_en = GPIO_PULLUP_DISABLE;
    cfg.pull_down_en = GPIO_PULLDOWN_DISABLE;
    cfg.intr_type = GPIO_INTR_DISABLE;
    ESP_ERROR_CHECK(gpio_config(&cfg));

    ESP_LOGI(TAG, "%s: GPIO%d, period %d ms",
             led->name, (int)led->pin, led->half_period_ms * 2);

    int level = 0;
    while (true) {
        level = !level;
        gpio_set_level(led->pin, level);
        vTaskDelay(pdMS_TO_TICKS(led->half_period_ms));
    }
}

void led_start(void)
{
    for (const led_t &led : LEDS) {
        xTaskCreate(led_task, led.name, 2048, (void *)&led, 3, nullptr);
    }
}
