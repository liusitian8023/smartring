/* beep_task.h —— 野火指南者蜂鸣器 PA8（高电平响） */
#ifndef __BEEP_TASK_H
#define __BEEP_TASK_H

#include "stm32f10x.h"
#include "app_config.h"

#define BEEP_GPIO_PORT  GPIOA
#define BEEP_GPIO_CLK   RCC_APB2Periph_GPIOA
#define BEEP_GPIO_PIN   GPIO_Pin_8

#define BEEP_ON()       GPIO_SetBits(BEEP_GPIO_PORT, BEEP_GPIO_PIN)
#define BEEP_OFF()      GPIO_ResetBits(BEEP_GPIO_PORT, BEEP_GPIO_PIN)

void Beep_Init(void);
void BEEP_On(void);
void BEEP_Off(void);
void BeepTask(void *pvParameters);

#endif
