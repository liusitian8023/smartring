/* dht11_task.h —— 野火指南者 DHT11 接口 PE6（内部上拉兜底） */
#ifndef __DHT11_TASK_H
#define __DHT11_TASK_H

#include "stm32f10x.h"
#include "app_config.h"

#define DHT11_GPIO_PORT  GPIOE
#define DHT11_GPIO_CLK   RCC_APB2Periph_GPIOE
#define DHT11_GPIO_PIN   GPIO_Pin_6

#define DHT11_READ()  GPIO_ReadInputDataBit(DHT11_GPIO_PORT, DHT11_GPIO_PIN)

void DHT11_Init(void);
uint8_t DHT11_Read(uint8_t *humi, uint8_t *temp);  /* 0=成功；1/2/3=无响应，4=校验错 */
void DHT11Task(void *pvParameters);

#endif
