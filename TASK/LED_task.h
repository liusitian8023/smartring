/* LED_task.h —— 野火指南者 RGB LED (PB5红/PB0绿/PB1蓝，低电平点亮) */
#ifndef __LED_TASK_H
#define __LED_TASK_H

#include "stm32f10x.h"
#include "app_config.h"

#define LED_RGB_GPIO_CLK   RCC_APB2Periph_GPIOB
#define LED_RGB_GPIO_PORT  GPIOB
#define LED_R_GPIO_PIN     GPIO_Pin_5
#define LED_G_GPIO_PIN     GPIO_Pin_0
#define LED_B_GPIO_PIN     GPIO_Pin_1
#define LED_RGB_PINS       (LED_R_GPIO_PIN | LED_G_GPIO_PIN | LED_B_GPIO_PIN)

#define LED_ON             1
#define LED_OFF            0

#define LED_R(a)  do { if (a) GPIO_ResetBits(LED_RGB_GPIO_PORT, LED_R_GPIO_PIN); \
                       else GPIO_SetBits(LED_RGB_GPIO_PORT, LED_R_GPIO_PIN); } while (0)
#define LED_G(a)  do { if (a) GPIO_ResetBits(LED_RGB_GPIO_PORT, LED_G_GPIO_PIN); \
                       else GPIO_SetBits(LED_RGB_GPIO_PORT, LED_G_GPIO_PIN); } while (0)
#define LED_B(a)  do { if (a) GPIO_ResetBits(LED_RGB_GPIO_PORT, LED_B_GPIO_PIN); \
                       else GPIO_SetBits(LED_RGB_GPIO_PORT, LED_B_GPIO_PIN); } while (0)

#define LED0_ON()      LED_R(LED_ON)     /* 红灯亮 */
#define LED0_OFF()     LED_R(LED_OFF)    /* 红灯灭 */
#define LED0_TOGGLE()  do { static uint8_t s = 0; s = (uint8_t)!s; LED_R(s); } while (0)

void LED_Init(void);
void LED_SetColor(uint8_t color_mask);  /* 1=红 2=绿 4=蓝，可组合 */
void LED_AllOff(void);
void LEDTask(void *pvParameters);

#endif
