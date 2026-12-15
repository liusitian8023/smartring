/**
 ******************************************************************************
 * @file    bsp_systick.h
 * @brief   SysTick 精准时钟：1ms 中断累加 tick，提供毫秒时基
 *
 * 说明: 用 SysTick 产生精准的 1ms 时基，红绿蓝 LED 的颜色切换
 *       由这个时钟驱动，不再靠软件空循环延时，时序更精准。
 ******************************************************************************
 */

#ifndef __BSP_SYSTICK_H
#define __BSP_SYSTICK_H

#include "stm32f10x.h"

void SysTick_Init(void);             /* 初始化 SysTick，1ms 中断一次 */
uint32_t SysTick_GetTick(void);      /* 返回上电以来经过的毫秒数 */

#endif /* __BSP_SYSTICK_H */
