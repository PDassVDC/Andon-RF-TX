
#include <stdio.h>
#include "esp_log.h"
#include "driver/gpio.h"
#include "driver/spi_master.h"
#include "esp_task_wdt.h"
#include "esp_timer.h"
#include "esp_err.h"
#include "ws2812.h"
#include "led_strip.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "nrf24.h"

#define TEMPO_DESLIGAMENTO_US (5ULL * 1000000ULL) // 300.000.000 us
#define TEMPO_LED_US (3ULL * 100000ULL)           // 300.000.000 us

// Dispositivos do sistema
#define LED_STRIP_LED_COUNT 3

#define BUTTON_ESTADO 25

static const char *TAG = "NRF24_TX";

void app_main(void)
{
    // nrf config
    const uint8_t address[5] = {0xC1, 0xE7, 0xE7, 0xE7, 0xE7};
    const uint8_t channel = 76; // Mesmo canal do transmissor

    nrf24_init();
    nrf24_set_tx_mode(address, channel);

    andon_packet_t pkt = {
        .posto_id = 1,
        .status = 1,
        .contador = 0};

    // No app_main(), logo após nrf24_set_tx_mode() ou nrf24_set_rx_mode():
    ESP_LOGI(TAG, "RF_CH = 0x%02X | RF_SETUP = 0x%02X | CONFIG = 0x%02X",
             nrf24_read_register(REG_RF_CH),
             nrf24_read_register(REG_RF_SETUP),
             nrf24_read_register(REG_CONFIG));

    led_strip_handle_t led_strip = configure_led();
    gpio_reset_pin(BUTTON_ESTADO);
    gpio_set_direction(BUTTON_ESTADO, GPIO_MODE_INPUT);
    gpio_pullup_en(BUTTON_ESTADO);

    int64_t tempo_pressionado = 0;
    int64_t tempo_ligado = 0;
    int64_t led_pisca = 0;
    bool estado_led = false;
    bool ativado = false;

    while (1)
    {

        if (gpio_get_level(BUTTON_ESTADO) == 0)
        {
            if (tempo_pressionado == 0)
            {
                tempo_pressionado = esp_timer_get_time();
            }
            else if (esp_timer_get_time() - tempo_pressionado >= 2e6)
            {
                ativado = true;
                pkt.contador++;

                snprintf(pkt.mensagem, sizeof(pkt.mensagem), "Posto 1 OK");

                if (nrf24_send((uint8_t *)&pkt, sizeof(pkt)))
                {
                    ESP_LOGI(TAG, "[TX1] Enviado #%lu", pkt.contador);
                    // Pisca Verde alertando o envio correto
                    for (int i = 0; i < LED_STRIP_LED_COUNT; i++)
                        led_strip_set_pixel(led_strip, i, 0, 24, 0);
                    led_strip_refresh(led_strip);
                }
                else
                {
                    ESP_LOGW(TAG, "Falha no envio (Sem ACK do receptor)");
                    // Pisca Vermelho alertando a falha no envio
                    for (int i = 0; i < LED_STRIP_LED_COUNT; i++)
                        led_strip_set_pixel(led_strip, i, 24, 0, 0);
                    led_strip_refresh(led_strip);
                }
            }
            tempo_ligado = esp_timer_get_time();
        }
        else
        {
            tempo_pressionado = 0;
            if (ativado && (esp_timer_get_time() - tempo_ligado >= TEMPO_DESLIGAMENTO_US))
            {
                led_strip_clear(led_strip);
                ativado = false;
            }
            else if (!ativado && (esp_timer_get_time() - led_pisca >= TEMPO_LED_US))
            {
                led_pisca = esp_timer_get_time();
                if (!estado_led)
                {

                    led_strip_set_pixel(led_strip, 1, 0, 0, 24); // Verde
                    led_strip_refresh(led_strip);
                    estado_led = true;
                }
                else
                {
                    led_strip_clear(led_strip);
                    estado_led = false;
                }
            }
        }

        vTaskDelay(pdMS_TO_TICKS(10));
    }
}
