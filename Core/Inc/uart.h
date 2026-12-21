#ifndef UART_H
#define UART_H

#include "stm32f411xe.h"

void UART2_Init(void);
// Пример функции отправки одного байта
void UART2_SendByte(uint8_t data);
// Пример функции отправки строки
void UART2_SendString(const char *str);
// Пример функции приема байта (блокирующая)
uint8_t UART2_ReceiveByte(void);
int __io_putchar(int ch);
int __io_getchar(void);


#endif