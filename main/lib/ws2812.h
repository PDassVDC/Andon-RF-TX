#ifndef WS2812_H
#define WS2812_H

#include "led_strip.h"

#define LED_STRIP_LED_COUNT 3
#define LED_STRIP_MEMORY_BLOCK_WORDS 0
#define LED_STRIP_GPIO_PIN 13
#define LED_STRIP_RMT_RES_HZ (10 * 1000 * 1000)

led_strip_handle_t configure_led(void);

#endif // WS2812_H