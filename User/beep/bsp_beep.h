#ifndef __BSP_BEEP_H
#define __BSP_BEEP_H

#include "stm32f10x.h"

/*
 * 野火「指南者」开发板 (STM32F103VET6)
 * 蜂鸣器 BEEP1 由 PA8 通过三极管驱动：PA8 输出高电平 -> 响；
 *                                      PA8 输出低电平 -> 静音。
 */
#define BEEP_GPIO_PORT       GPIOA
#define BEEP_GPIO_CLK        RCC_APB2Periph_GPIOA
#define BEEP_GPIO_PIN        GPIO_Pin_8

/* 逻辑状态：1 = 响，0 = 静音 */
#define BEEP_ON              1
#define BEEP_OFF             0

/* 硬件极性：指南者为高电平响；若实测相反，改为 0，上层 1/0 语义不变 */
#define BEEP_ACTIVE_HIGH     1

/* BEEP(1) 响，BEEP(0) 静音 */
#define BEEP(state)          BEEP_Set((uint8_t)(state))

/* 「短短长」节奏参数，单位：毫秒 */
#define BEEP_SHORT_MS        120U
#define BEEP_LONG_MS         400U
#define BEEP_GAP_MS          120U
#define BEEP_CYCLE_GAP_MS    1000U

void BEEP_GPIO_Config(void);
void BEEP_Set(uint8_t state);
void BEEP_On(void);
void BEEP_Off(void);
void BEEP_PlayShortShortLong(void);

#endif /* __BSP_BEEP_H */
