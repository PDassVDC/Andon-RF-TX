#include "nrf24.h"
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_rom_sys.h"

static spi_device_handle_t spi;

static void csn_low(void)  { gpio_set_level(NRF_PIN_CSN, 0); }
static void csn_high(void) { gpio_set_level(NRF_PIN_CSN, 1); }
static void ce_low(void)   { gpio_set_level(NRF_PIN_CE, 0); }
static void ce_high(void)  { gpio_set_level(NRF_PIN_CE, 1); }

static uint8_t spi_transfer(uint8_t data) {
    uint8_t rx_data = 0;
    spi_transaction_t t = {
        .length = 8,
        .tx_buffer = &data,
        .rx_buffer = &rx_data
    };
    spi_device_transmit(spi, &t);
    return rx_data;
}

static void write_reg(uint8_t reg, uint8_t value) {
    csn_low();
    spi_transfer(W_REGISTER | (reg & 0x1F));
    spi_transfer(value);
    csn_high();
}

static uint8_t read_reg(uint8_t reg) {
    csn_low();
    spi_transfer(R_REGISTER | (reg & 0x1F));
    uint8_t val = spi_transfer(NOP);
    csn_high();
    return val;
}

static void write_reg_multi(uint8_t reg, const uint8_t *data, uint8_t len) {
    csn_low();
    spi_transfer(W_REGISTER | (reg & 0x1F));
    for (uint8_t i = 0; i < len; i++) {
        spi_transfer(data[i]);
    }
    csn_high();
}

static void flush_tx(void) {
    csn_low();
    spi_transfer(FLUSH_TX);
    csn_high();
}

static void flush_rx(void) {
    csn_low();
    spi_transfer(FLUSH_RX);
    csn_high();
}

void nrf24_init(void) {
    // Configura pinos CE e CSN
    gpio_reset_pin(NRF_PIN_CE);
    gpio_set_direction(NRF_PIN_CE, GPIO_MODE_OUTPUT);
    gpio_reset_pin(NRF_PIN_CSN);
    gpio_set_direction(NRF_PIN_CSN, GPIO_MODE_OUTPUT);

    ce_low();
    csn_high();

    // Configura barramento SPI
    spi_bus_config_t buscfg = {
        .miso_io_num = NRF_PIN_MISO,
        .mosi_io_num = NRF_PIN_MOSI,
        .sclk_io_num = NRF_PIN_CLK,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1
    };
    spi_bus_initialize(SPI2_HOST, &buscfg, SPI_DMA_CH_AUTO);

    spi_device_interface_config_t devcfg = {
        .clock_speed_hz = 4 * 1000 * 1000, // 4 MHz
        .mode = 0,
        .spics_io_num = -1, // Controle manual do CSN
        .queue_size = 7
    };
    spi_bus_add_device(SPI2_HOST, &devcfg, &spi);

    vTaskDelay(pdMS_TO_TICKS(100)); // Tempo de estabilização do módulo

    write_reg(REG_CONFIG, 0x00);     // Reset
    write_reg(REG_EN_AA, 0x3F);      // Auto-ACK em todos os pipes
    write_reg(REG_EN_RXADDR, 0x03);  // Habilita pipe 0 e 1
    write_reg(REG_SETUP_AW, 0x03);   // Endereço de 5 bytes
    write_reg(REG_SETUP_RETR, 0x5F); // Delay 1500us, 15 tentativas
    write_reg(REG_RF_SETUP, 0x06);   // 1Mbps, 0dBm (máxima potência)
    
    flush_tx();
    flush_rx();
}

void nrf24_set_tx_mode(const uint8_t *address, uint8_t channel) {
    ce_low();
    write_reg(REG_RF_CH, channel);
    write_reg_multi(REG_TX_ADDR, address, 5);
    write_reg_multi(REG_RX_ADDR_P0, address, 5); // Necessário para receber Auto-ACK

    // Power UP, CRC 16-bit, Modo TX (PRIM_RX = 0)
    write_reg(REG_CONFIG, 0x0E);
    vTaskDelay(pdMS_TO_TICKS(2));
}

void nrf24_set_rx_mode(const uint8_t *address, uint8_t channel) {
    ce_low();
    write_reg(REG_RF_CH, channel);
    write_reg_multi(REG_RX_ADDR_P0, address, 5);
    write_reg(REG_RX_PW_P0, 32); // Payload fixo de 32 bytes

    // Power UP, CRC 16-bit, Modo RX (PRIM_RX = 1)
    write_reg(REG_CONFIG, 0x0F);
    ce_high(); // Inicia escuta ativa
    vTaskDelay(pdMS_TO_TICKS(2));
}

bool nrf24_send(const uint8_t *data, uint8_t len) {
    if (len > 32) len = 32;

    // Limpa flags de interrupção anteriores
    write_reg(REG_STATUS, (1 << TX_DS) | (1 << MAX_RT));

    // Escreve payload no FIFO
    csn_low();
    spi_transfer(W_TX_PAYLOAD);
    for (uint8_t i = 0; i < 32; i++) {
        spi_transfer(i < len ? data[i] : 0x00); // Preenche até 32 bytes
    }
    csn_high();

    // Pulso de CE > 10us para disparar transmissão
    ce_high();
    esp_rom_delay_us(15);
    ce_low();

    // Aguarda conclusão ou falha (timeout de ~50ms)
    uint8_t status;
    int timeout = 500;
    while (timeout--) {
        status = read_reg(REG_STATUS);
        if (status & (1 << TX_DS)) {
            write_reg(REG_STATUS, (1 << TX_DS)); // Limpa flag de sucesso
            return true;
        }
        if (status & (1 << MAX_RT)) {
            write_reg(REG_STATUS, (1 << MAX_RT)); // Limpa flag de erro
            flush_tx();
            return false;
        }
        esp_rom_delay_us(100);
    }
    return false;
}

bool nrf24_available(void) {
    uint8_t status = read_reg(REG_STATUS);
    return (status & (1 << RX_DR)) != 0;
}

void nrf24_receive(uint8_t *data, uint8_t len) {
    if (len > 32) len = 32;

    csn_low();
    spi_transfer(R_RX_PAYLOAD);
    for (uint8_t i = 0; i < 32; i++) {
        uint8_t byte = spi_transfer(NOP);
        if (i < len) data[i] = byte;
    }
    csn_high();

    // Limpa flag de dado recebido
    write_reg(REG_STATUS, (1 << RX_DR));
}
// No nrf24.c (expondo a função read_reg):
uint8_t nrf24_read_register(uint8_t reg) {
    return read_reg(reg);
}