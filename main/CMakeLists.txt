# Добавляя новый .c/.cpp файл, впишите его сюда.
# Правка этого файла автоматически запускает переконфигурацию CMake,
# поэтому новые исходники подхватываются сразу.
idf_component_register(SRCS "ble.cpp" "wifi_scan.cpp" "led.cpp" "main.cpp"
                       INCLUDE_DIRS ".")
