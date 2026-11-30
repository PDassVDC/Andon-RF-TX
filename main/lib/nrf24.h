#ifndef NRF24_H
#define NRF24_H

#include <stdint.h>
#include <stdbool.h>
#include "driver/spi_master.h"
#include "driver/gpio.h"

// Definição de Pinos
#define NRF_PIN_MOSI 23
#define NRF_PIN_MISO 19
#define NRF_PIN_CLK  18
#define NRF_PIN_CSN  5
#define NRF_PIN_CE   4

// Comandos SPI do nRF24L01
#define R_REGISTER    0x00
#define W_REGISTER    0x20
#define R_RX_PAYLOAD  0x61
#define W_TX_PAYLOAD  0xA0
#define FLUSH_TX      0xE1
#define FLUSH_RX      0xE2
#define NOP           0xFF

// Registradores principais
#define REG_CONFIG      0x00
#define REG_EN_AA       0x01
#define REG_EN_RXADDR   0x02
#define REG_SETUP_AW    0x03
#define REG_SETUP_RETR  0x04
#define REG_RF_CH       0x05
#define REG_RF_SETUP    0x06
#define REG_STATUS      0x07
#define REG_RX_ADDR_P0  0x0A
#define REG_TX_ADDR     0x10
#define REG_RX_PW_P0    0x11
#define REG_FIFO_STATUS 0x17

// Bits de Status
#define RX_DR 6
#define TX_DS 5
#define MAX_RT 4

// Adicione esta declaração no nrf24.h para teste:
uint8_t nrf24_read_register(uint8_t reg);

void nrf24_init(void);
void nrf24_set_tx_mode(const uint8_t *address, uint8_t channel);
void nrf24_set_rx_mode(const uint8_t *address, uint8_t channel);
bool nrf24_send(const uint8_t *data, uint8_t len);
bool nrf24_available(void);
void nrf24_receive(uint8_t *data, uint8_t len);

// Adicione no nrf24.h (antes do #endif)
#define REG_RX_ADDR_P1  0x0B
#define REG_RX_ADDR_P2  0x0C
#define REG_RX_PW_P1    0x12
#define REG_RX_PW_P2    0x13

typedef struct __attribute__((packed)) {
    uint8_t posto_id;     // 1 = Transmissor 1, 2 = Transmissor 2
    uint8_t status;       // Ex: 0 = Normal, 1 = Alerta/Manutenção, 2 = Parada
    uint32_t contador;    // Sequencial para rastrear perda de pacotes
    char mensagem[26];    // Total = 1 + 1 + 4 + 26 = 32 bytes exatos
} andon_packet_t;

void nrf24_set_rx_multi_mode(const uint8_t *addr_p1, uint8_t addr_p2_lsb, uint8_t channel);
uint8_t nrf24_available_pipe(uint8_t *pipe_num);

#endif