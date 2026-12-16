/* uart_task.h —— 野火指南者 USART1 (PA9 TX / PA10 RX, 115200) */
#ifndef __UART_TASK_H
#define __UART_TASK_H

#include "stm32f10x.h"
#include "app_config.h"

#define DEBUG_USART             USART1
#define DEBUG_USART_CLK         RCC_APB2Periph_USART1
#define DEBUG_USART_GPIO_CLK    RCC_APB2Periph_GPIOA
#define DEBUG_USART_GPIO_PORT   GPIOA
#define DEBUG_USART_TX_PIN      GPIO_Pin_9
#define DEBUG_USART_RX_PIN      GPIO_Pin_10
#define DEBUG_USART_IRQn        USART1_IRQn

void USART1_Init(uint32_t baudrate);
void USART1_SendByte(uint8_t ch);
void USART1_SendString(const char *str);
void USART1_Printf(const char *fmt, ...);  /* 支持 %d %u %s %% */
void UartTask(void *pvParameters);

#endif
