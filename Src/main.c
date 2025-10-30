#include <stdint.h>
#include <stm32f446xx.h>
#include <string.h>
#include <stdio.h>

#define LED_PORT GPIOC
#define LED_PIN_START 4
#define LED_COUNT 8

#define PACKET_MAX_SIZE 16
#define HEADER_BYTE 0xAA
#define TERMINATOR_BYTE 0x55

volatile uint8_t rx_buffer[PACKET_MAX_SIZE];
volatile uint8_t rx_index = 0;
volatile uint8_t packet_ready = 0;

void usart_send_byte(uint8_t data) {
    while (!(USART2->SR & USART_SR_TXE));
    USART2->DR = data;
}

void usart_send_bytes(uint8_t *data, uint8_t len) {
    for (uint8_t i = 0; i < len; i++) usart_send_byte(data[i]);
}

void leds_on(void) {
    for (int i = 0; i < LED_COUNT; i++)
        LED_PORT->BSRR = (1 << (LED_PIN_START + i));
}

void leds_off(void) {
    for (int i = 0; i < LED_COUNT; i++)
        LED_PORT->BSRR = (1 << ((LED_PIN_START + i) + 16));
}

void led_set(uint8_t num, uint8_t state) {
    if (num >= LED_COUNT) return;
    if (state)
        LED_PORT->BSRR = (1 << (LED_PIN_START + num));
    else
        LED_PORT->BSRR = (1 << ((LED_PIN_START + num) + 16));
}

uint8_t leds_get_status(void) {
    uint32_t odr_value = LED_PORT->ODR;
    uint8_t status = (uint8_t)((odr_value >> LED_PIN_START) & 0xFF);
    return status;
}

void USART2_IRQHandler(void) {
    if (USART2->SR & USART_SR_RXNE) {
        uint8_t data = USART2->DR;

        // Первый байт должен быть заголовком
        if (rx_index == 0 && data != HEADER_BYTE)
            return;

        rx_buffer[rx_index++] = data;

        // Если известна длина и мы дошли до конца пакета
        if (rx_index >= 2) {
            uint8_t expected_length = rx_buffer[1];
            if (rx_index == expected_length) {
                if (rx_buffer[expected_length - 1] == TERMINATOR_BYTE) {
                    packet_ready = 1;
                }
                rx_index = 0;
            }
        }

        // Защита от переполнения
        if (rx_index >= PACKET_MAX_SIZE) {
            rx_index = 0;
        }
    }
}

int main(void) {
    // Тактирование портов и USART2
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN | RCC_AHB1ENR_GPIOCEN;
    RCC->APB1ENR |= RCC_APB1ENR_USART2EN;

    // Настройка PC4–PC11 на выход
    for (int i = LED_PIN_START; i < LED_PIN_START + LED_COUNT; i++)
        LED_PORT->MODER |= (1 << (i * 2));

    // Настройка USART2 (PA2=TX, PA3=RX)
    GPIOA->MODER |= (2 << GPIO_MODER_MODER2_Pos) | (2 << GPIO_MODER_MODER3_Pos);
    GPIOA->AFR[0] |= (7 << 8) | (7 << 12);
    USART2->BRR = 16000000 / 38400;
    USART2->CR1 |= USART_CR1_TE | USART_CR1_RE | USART_CR1_RXNEIE | USART_CR1_UE;
    NVIC_EnableIRQ(USART2_IRQn);

    while (1) {
        if (packet_ready) {
            packet_ready = 0;

            uint8_t *p = (uint8_t *)rx_buffer;
            uint8_t size = p[1];
            uint8_t id = p[2];
            uint8_t cmd = p[3];

            uint8_t response[PACKET_MAX_SIZE];
            memcpy(response, p, size);

            switch (cmd) {
                case 1: // Echo
                    break;

                case 2: // Включить все
                    leds_on();
                    break;

                case 3: // Выключить все
                    leds_off();
                    break;

                case 4: { // Установить LED по номеру
                    uint8_t num = p[4];
                    uint8_t state = p[5];
                    led_set(num, state);
                    break;
                }

                case 5: { // Отправить статус
                    response[0] = HEADER_BYTE;
                    response[1] = 6;
                    response[2] = id;
                    response[3] = 5;
                    response[4] = leds_get_status();
                    response[5] = TERMINATOR_BYTE;
                    size = 6;
                    break;
                }

                default:
                    break;
            }

            usart_send_bytes(response, size);
        }
    }
}
