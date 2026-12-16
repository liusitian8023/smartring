/* key_task.h —— 野火指南者按键 K1(PA0)/K2(PC13)，按下为高电平 */
#ifndef __KEY_TASK_H
#define __KEY_TASK_H

#include "stm32f10x.h"
#include "app_config.h"

#define KEY1_GPIO_PORT  GPIOA
#define KEY1_GPIO_CLK   RCC_APB2Periph_GPIOA
#define KEY1_GPIO_PIN   GPIO_Pin_0
#define KEY2_GPIO_PORT  GPIOC
#define KEY2_GPIO_CLK   RCC_APB2Periph_GPIOC
#define KEY2_GPIO_PIN   GPIO_Pin_13

#define KEY_ON          1
#define KEY_OFF         0

#define KEY1_READ()  GPIO_ReadInputDataBit(KEY1_GPIO_PORT, KEY1_GPIO_PIN)
#define KEY2_READ()  GPIO_ReadInputDataBit(KEY2_GPIO_PORT, KEY2_GPIO_PIN)

#define KEY1_PRES    1
#define KEY2_PRES    2

void KEY_Init(void);
void KeyTask(void *pvParameters);

#endif
