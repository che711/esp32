#pragma once

// Поднимает BLE (стек NimBLE): плата начинает рекламироваться под именем
// BLE_DEVICE_NAME и одновременно сканирует чужие BLE-устройства.
void ble_start(void);
