idf_component_register(SRCS "main.c" "lib/ws2812.c" "lib/nrf24.c"
                       INCLUDE_DIRS "." "lib"
                       PRIV_REQUIRES esp_driver_spi esp_driver_gpio  esp_timer led_strip)
