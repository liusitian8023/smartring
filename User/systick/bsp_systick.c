/**
 ******************************************************************************
 * @file    bsp_systick.c
 * @brief   SysTick 1ms 精准时基实现
 *
 * 硬件: SystemCoreClock = 72MHz，SysTick 时钟源 = HCLK
 *       每 1ms 产生一次中断，中断里 g_tick_ms 自增
 ******************************************************************************
 */

#include "bsp_systick.h"

/* 毫秒计数器，volatile 保证主循环与中断之间可见 */
static volatile uint32_t g_tick_ms = 0;

/**
 * @brief 初始化 SysTick，配置为 1ms 一次中断
 */
void SysTick_Init(void)
{
    /* 72000000 / 1000 = 72000 个时钟 = 1ms */
    SysTick_Config(SystemCoreClock / 1000UL);
}

/**
 * @brief 获取上电以来的毫秒数
 */
uint32_t SysTick_GetTick(void)
{
    return g_tick_ms;
}

/**
 * @brief SysTick 中断服务函数：每 1ms 调用一次，累加时基
 * @note  本工程 stm32f10x_it.c 未加入编译，SysTick_Handler 在此定义
 */
void SysTick_Handler(void)
{
    g_tick_ms++;
}
