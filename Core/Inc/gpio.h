#ifndef GPIO_H
#define GPIO_H

#include "stm32f411xe.h"

#define LED_SET GPIOC->BSRR = 1 << 13
#define LED_RESET GPIOC->BSRR = (1 << 13) << 16
#define LED_TOGGLE GPIOC->ODR ^= (1 << 13)

void GPIO_Init(void);

#endif