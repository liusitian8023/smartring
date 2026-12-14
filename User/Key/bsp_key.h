/**
 ******************************************************************************
 * @file    bsp_key.h
 * @brief   野火「指南者」STM32F103 按键驱动（EXTI 中断方式，不用任何定时器）
 *
 * 硬件依据（原理图第 2 页按键电路）:
 *   K1 -> PA0 , K2 -> PC13
 *   按键另一端接 3V3，松开时由 4.7K 电阻下拉到 GND，
 *   并并联 104 电容做硬件滤波 => 按下 = 高电平，松开 = 低电平。
 *
 * 中断映射:
 *   PA0  -> EXTI_Line0  -> EXTI0_IRQHandler
 *   PC13 -> EXTI_Line13 -> EXTI15_10_IRQHandler
 *   上升沿触发（按下瞬间），中断内用纯软件空循环消抖，不占用定时器。
 ******************************************************************************
 */

#ifndef __BSP_KEY_H
#define __BSP_KEY_H

#include "stm32f10x.h"

/* ---------------- K1 : PA0 / EXTI0 ---------------- */
#define KEY1_GPIO_PORT      GPIOA
#define KEY1_GPIO_CLK       RCC_APB2Periph_GPIOA
#define KEY1_GPIO_PIN       GPIO_Pin_0
#define KEY1_PORT_SOURCE    GPIO_PortSourceGPIOA
#define KEY1_PIN_SOURCE     GPIO_PinSource0
#define KEY1_EXTI_LINE      EXTI_Line0
#define KEY1_EXTI_IRQn      EXTI0_IRQn

/* ---------------- K2 : PC13 / EXTI13 --------------- */
#define KEY2_GPIO_PORT      GPIOC
#define KEY2_GPIO_CLK       RCC_APB2Periph_GPIOC
#define KEY2_GPIO_PIN       GPIO_Pin_13
#define KEY2_PORT_SOURCE    GPIO_PortSourceGPIOC
#define KEY2_PIN_SOURCE     GPIO_PinSource13
#define KEY2_EXTI_LINE      EXTI_Line13
#define KEY2_EXTI_IRQn      EXTI15_10_IRQn

/* 按键电平 */
#define KEY_ON              1       /* 按下，高电平 */
#define KEY_OFF             0       /* 松开，低电平 */

/* 软件消抖空循环次数：数值越大越稳但越"钝"，越小越灵敏。
   外部已有 4.7K + 104 硬件滤波，这里取较小值保证灵敏。 */
#define KEY_DEBOUNCE_CNT    50000UL

/* 接口 */
void   KEY_Init(void);       /* GPIO + AFIO + EXTI + NVIC 一次性初始化 */
uint8_t KEY1_GetEvent(void); /* 取走 K1 按下事件：返回 1 表示按了一次，随后自动清 0 */
uint8_t KEY2_GetEvent(void); /* 取走 K2 按下事件：返回 1 表示按了一次，随后自动清 0 */

#endif /* __BSP_KEY_H */
