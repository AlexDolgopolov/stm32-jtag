#include "uart.h"


void UART2_Init(void) {
    // 1. Включение тактирования
    // GPIOA (AHB1) - бит 0
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN;
    // USART2 (APB1) - бит 17
    RCC->APB1ENR |= RCC_APB1ENR_USART2EN;

    // 2. Настройка пинов PA2 (TX) и PA3 (RX) в режим Alternate Function
    // Режим: Alternate Function (10b) для обоих пинов
    GPIOA->MODER &= ~(GPIO_MODER_MODER2_Msk | GPIO_MODER_MODER3_Msk);
    GPIOA->MODER |= (GPIO_MODER_MODER2_1 | GPIO_MODER_MODER3_1);  // AF режим

    // Output type: Push-pull для PA2 (TX)
    GPIOA->OTYPER &= ~GPIO_OTYPER_OT2;

    // Speed: High (11b) для PA2
    GPIOA->OSPEEDR &= ~GPIO_OSPEEDR_OSPEED2_Msk;
    GPIOA->OSPEEDR |= (GPIO_OSPEEDR_OSPEED2_1 | GPIO_OSPEEDR_OSPEED2_0);

    // Pull-up на PA3 (RX) для стабильности
    GPIOA->PUPDR &= ~GPIO_PUPDR_PUPD3_Msk;
    GPIOA->PUPDR |= GPIO_PUPDR_PUPD3_0;  // Pull-up

    // 3. Назначение Alternate Function
    // PA2 -> AF7 (USART2_TX), PA3 -> AF7 (USART2_RX)
    GPIOA->AFR[0] &= ~(GPIO_AFRL_AFSEL2_Msk | GPIO_AFRL_AFSEL3_Msk);
    GPIOA->AFR[0] |= (7 << GPIO_AFRL_AFSEL2_Pos) | (7 << GPIO_AFRL_AFSEL3_Pos);

    // 4. Сброс USART2 перед настройкой
    USART2->CR1 = 0;
    USART2->CR2 = 0;
    USART2->CR3 = 0;

    // 5. Настройка скорости (Baud rate) = 115200
    // Формула: USARTDIV = fCK / (16 * BaudRate)
    // fCK = 48 MHz (APB1 для USART2)
    // USARTDIV = 48000000 / (16 * 115200) = 48000000 / 1843200 = 26.041666...
    // Целая часть: 26 (0x1A)
    // Дробная часть: 0.041666 * 16 = 0.666 -> округляем до 1
    // BRR = (26 << 4) | 1 = 416 + 1 = 417 (0x1A1)
    USART2->BRR = 0x1A1;  // 115200 бод при 48 MHz

    // 6. Настройка формата кадра: 8 бит данных, 1 стоп-бит, без контроля четности
    // CR1: M=0 (8 бит), PCE=0 (без четности)
    // CR2: STOP=00 (1 стоп-бит)

    // 7. Включение передатчика (TE) и приемника (RE)
    USART2->CR1 |= USART_CR1_TE | USART_CR1_RE;

    // 8. Включение USART2 (UE)
    USART2->CR1 |= USART_CR1_UE;
}

// Пример функции отправки одного байта
void UART2_SendByte(uint8_t data) {
    // Ожидание, пока буфер передачи не опустеет (TC или TXE)
    while (!(USART2->SR & USART_SR_TXE)) {}
    USART2->DR = data;
}

// Пример функции отправки строки
void UART2_SendString(const char *str) {
    while (*str) {
        UART2_SendByte(*str++);
    }
}

// Пример функции приема байта (блокирующая)
uint8_t UART2_ReceiveByte(void) {
    while (!(USART2->SR & USART_SR_RXNE)) {}
    return USART2->DR;
}

int __io_putchar(int ch){
    UART2_SendByte((uint8_t)ch);
    return 0;
}

int __io_getchar(void){
    return((int)UART2_ReceiveByte());
}
