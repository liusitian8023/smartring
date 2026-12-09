/**
 ******************************************************************************
 * @file    bsp_delay.h
 * @brief   系统滴答定时器 查询方式，不占用中断
 ******************************************************************************
 */

#ifndef __BSP_DELAY_H
#define __BSP_DELAY_H

#include "stm32f10x.h"

void delay_init(void);
void delay_ms(uint32_t ms);

#endif /* __BSP_DELAY_H */
