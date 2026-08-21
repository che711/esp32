# Добавляя новый .c/.cpp файл, впишите его сюда.
# Правка этого файла автоматически запускает переконфигурацию CMake,
# поэтому новые исходники подхватываются сразу.
idf_component_register(SRCS "main.cpp"
                            "led.cpp"
                            "wifi_scan.cpp"
                            "ble.cpp"
                       INCLUDE_DIRS ".")
