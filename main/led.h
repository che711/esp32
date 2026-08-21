#pragma once

// Мигание встроенным светодиодом. На большинстве плат ESP32 DevKitC он
// висит на GPIO2; если у вас другой пин — поменяйте LED_GPIO в led.cpp.
void led_start(void);
