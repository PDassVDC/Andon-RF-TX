# Sistema Andon RF — Módulo Transmissor (TX)

Firmware em **C (ESP-IDF)** para o módulo transmissor de posto de trabalho do sistema **Andon RF**, responsável por capturar o acionamento do operador e enviar alertas via rádio **nRF24L01+ PA/LNA** para o painel central, fornecendo retorno visual imediato por fita de LED endereçável (**WS2812B**).

---

## Funcionalidades

* **Acionamento com filtro de segurança (Debounce longo):** Exige que o botão seja mantido pressionado por **2 segundos** para evitar disparos acidentais na linha de produção.
* **Comunicação com confirmação de entrega (Auto-ACK):** Utiliza o protocolo *Enhanced ShockBurst* do nRF24L01+ para confirmar automaticamente se o painel central recebeu o pacote.
* **Feedback visual por fita LED WS2812B (3 LEDs):**
  * **Standby (Aguardando):** LED 1 piscando em **azul** a cada 300 ms.
  * **Envio confirmado (ACK recebido):** Todos os LEDs piscam em **verde** por 5 segundos.
  * **Falha de comunicação (Sem ACK):** Todos os LEDs piscam em **vermelho** por 5 segundos.
* **Suporte a múltiplos postos:** Cada transmissor possui um identificador único (`posto_id`) e endereço exclusivo de pipe (`0xC1...` para Posto 1, `0xC2...` para Posto 2).

---

## Pinout e Conexões (ESP32)

### Módulo nRF24L01+ PA/LNA
> **Atenção:** Alimentar exclusivamente em **3.3V**. Recomenda-se soldar um capacitor eletrolítico de **47µF a 100µF** entre `VCC` e `GND` diretamente no módulo para evitar quedas de tensão nos picos de transmissão.

| Pino nRF24L01 | Pino ESP32 | Função |
| :--- | :--- | :--- |
| **GND** | GND | Terra comum |
| **VCC** | 3.3V | Alimentação 3.3V |
| **CE** | GPIO 4 | Chip Enable |
| **CSN** | GPIO 5 | SPI Chip Select |
| **SCK** | GPIO 18 | SPI Clock |
| **MOSI** | GPIO 23 | SPI MOSI |
| **MISO** | GPIO 19 | SPI MISO |
| **IRQ** | *Não conectado* | Interrupção (não utilizada) |

### Periféricos do Posto

| Componente | Pino ESP32 | Configuração |
| :--- | :--- | :--- |
| **Botão de Acionamento** | GPIO 25 | Entrada com `PULL-UP` interno (aciona em `GND`) |
| **Fita LED WS2812B (DIN)** | *Definido em `ws2812.h`* | Saída RMT (3 LEDs) — *não utilizar GPIO 25* |

---

## Configuração para Novos Postos

Para gravar o firmware em diferentes postos da linha, altere o endereço (byte `[0]`) e o `posto_id` no `main.c`:

```c
// Posto 1
const uint8_t address[5] = {0xC1, 0xE7, 0xE7, 0xE7, 0xE7};
andon_packet_t pkt = { .posto_id = 1, .status = 1 };

// Posto 2
const uint8_t address[5] = {0xC2, 0xE7, 0xE7, 0xE7, 0xE7};
andon_packet_t pkt = { .posto_id = 2, .status = 2 };