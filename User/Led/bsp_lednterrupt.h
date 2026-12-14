/**
 ******************************************************************************
 * @file    bsp_led.h
 * @brief   野火"指南者"STM32F103VET6 板载 RGB LED 驱动
 *
 * 硬件连接（见原理图）:
 *   LED_R -> PB5
 *   LED_G -> PB0
 *   LED_B -> PB1
 *   共阳极接 3V3，GPIO 输出低电平时点亮，输出高电平时熄灭。
 ******************************************************************************
 */

#ifndef __BSP_LED_H
#define __BSP_LED_H

#include "stm32f10x.h"

/* GPIO 时钟与引脚定义 */
#define LED_RGB_GPIO_CLK        RCC_APB2Periph_GPIOB
#define LED_RGB_GPIO_PORT       GPIOB

#define LED_R_GPIO_PIN          GPIO_Pin_5      /* 红 */
#define LED_G_GPIO_PIN          GPIO_Pin_0      /* 绿 */
#define LED_B_GPIO_PIN          GPIO_Pin_1      /* 蓝 */
#define LED_RGB_PINS            (LED_R_GPIO_PIN | LED_G_GPIO_PIN | LED_B_GPIO_PIN)

/* 逻辑状态：1 = 点亮，0 = 熄灭（硬件为低电平有效） */
#define LED_ON                  1
#define LED_OFF                 0

#define LED_R(a)    do { if (a) GPIO_ResetBits(LED_RGB_GPIO_PORT, LED_R_GPIO_PIN); \
                         else    GPIO_SetBits(LED_RGB_GPIO_PORT, LED_R_GPIO_PIN); } while (0)
#define LED_G(a)    do { if (a) GPIO_ResetBits(LED_RGB_GPIO_PORT, LED_G_GPIO_PIN); \
                         else    GPIO_SetBits(LED_RGB_GPIO_PORT, LED_G_GPIO_PIN); } while (0)
#define LED_B(a)    do { if (a) GPIO_ResetBits(LED_RGB_GPIO_PORT, LED_B_GPIO_PIN); \
                         else    GPIO_SetBits(LED_RGB_GPIO_PORT, LED_B_GPIO_PIN); } while (0)

/* 颜色掩码，可用 "|" 组合出混合色 */
#define LED_COLOR_OFF           0x00U
#define LED_COLOR_RED           0x01U
#define LED_COLOR_GREEN         0x02U
#define LED_COLOR_BLUE          0x04U
#define LED_COLOR_YELLOW        (LED_COLOR_RED  | LED_COLOR_GREEN)   /* 红 + 绿 */
#define LED_COLOR_MAGENTA       (LED_COLOR_RED  | LED_COLOR_BLUE)    /* 红 + 蓝 */
#define LED_COLOR_CYAN          (LED_COLOR_GREEN | LED_COLOR_BLUE)   /* 绿 + 蓝 */
#define LED_COLOR_WHITE         (LED_COLOR_RED  | LED_COLOR_GREEN | LED_COLOR_BLUE)

/* 函数声明 */
void LED_GPIO_Config(void);                 /* 初始化 PB5/PB0/PB1 为推挽输出并熄灭 */
void LED_Init(void);                        /* LED_GPIO_Config() 的别名 */
void LED_SetColor(uint8_t color_mask);      /* 按掩码点亮指定颜色 */
void LED_AllOff(void);                      /* 熄灭全部 LED */

#endif /* __BSP_LED_H */
