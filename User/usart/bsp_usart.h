/**
 ******************************************************************************
 * @file    bsp_usart.h
 * @brief   野火「指南者」STM32F103 串口驱动（USART1，中断回显）
 *
 * 硬件依据（原理图）:
 *   USART1_TX -> PA9 , USART1_RX -> PA10
 *   板载 CH340G USB 转串口，接到电脑的 USB 口
 *
 * 功能:
 *   电脑调试助手发一个字符 -> 单片机收到后原样发回一个字符（回显）
 *   使用接收中断，不轮询、不使用任何定时器
 ******************************************************************************
 */

#ifndef __BSP_USART_H
#define __BSP_USART_H

#include "stm32f10x.h"

/* 串口参数：野火串口调试助手默认 115200, 8 数据位, 1 停止位, 无校验 */
#define DEBUG_USART             USART1
#define DEBUG_USART_CLK         RCC_APB2Periph_USART1
#define DEBUG_USART_GPIO_CLK    RCC_APB2Periph_GPIOA
#define DEBUG_USART_GPIO_PORT   GPIOA
#define DEBUG_USART_TX_PIN      GPIO_Pin_9
#define DEBUG_USART_RX_PIN      GPIO_Pin_10
#define DEBUG_USART_IRQn        USART1_IRQn
#define DEBUG_USART_BAUDRATE    115200

void USART1_Init(void);                    /* 初始化 USART1，波特率 115200 */
void USART1_SendByte(uint8_t ch);          /* 发送一个字符 */
void USART1_SendString(const char *str);   /* 发送字符串（上电提示用） */

/* 串口命令队列：中断里逐字节入队，主循环逐个取出处理 */
#define USART_CMD_BUF_SIZE   16
extern volatile uint8_t  g_cmd_buf[USART_CMD_BUF_SIZE];
extern volatile uint16_t g_cmd_head;
extern volatile uint16_t g_cmd_tail;

uint8_t USART_GetCmd(uint8_t *cmd);   /* 取到一条命令返回 1，队列空返回 0 */

#endif /* __BSP_USART_H */
