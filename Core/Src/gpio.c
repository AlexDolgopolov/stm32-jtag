#include "gpio.h"

void GPIO_Init(void) {
    // Включить тактирование порта C
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOCEN;
    
    // PC13 — выход (MODER = 01)
    GPIOC->MODER &= ~GPIO_MODER_MODER13;      // очистить биты [25:24]
    GPIOC->MODER |=  GPIO_MODER_MODER13_0;     // установить 01 (output)
    
    // Push-pull (по умолчанию, но для ясности)
    GPIOC->OTYPER &= ~GPIO_OTYPER_OT13;        // 0 = push-pull
    
    // Скорость — низкая (для светодиода хватит)
    GPIOC->OSPEEDR &= ~GPIO_OSPEEDR_OSPEED13;  // 00 = low speed
    
    // Без подтяжки
    GPIOC->PUPDR &= ~GPIO_PUPDR_PUPD13;        // 00 = no pull
}
