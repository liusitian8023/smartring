/**
 ******************************************************************************
 * @file    main_systick.c
 * @brief   SysTick 精准时钟控制红绿蓝 LED：在昨天任务（串口回显 + 按键中断）
 *          基础上，用 SysTick 1ms 时基精准驱动 RGB LED 红绿蓝三色循环
 *
 * 硬件: 野火"指南者" STM32F103VET6
 *   LED_R = PB5, LED_G = PB0, LED_B = PB1：低电平点亮
 *   K1 = PA0，K2 = PC13：按下高电平（上升沿触发 EXTI 中断）
 *   BEEP = PA8：高电平响，低电平静音
 *   USART1: PA9(TX) / PA10(RX), 115200-8-N-1
 *
 * 功能:
 *   1. 上电后 RGB LED 按精准时钟循环：红 → 绿 → 蓝
 *   2. 每色停留时间由 SysTick_GetTick() 判断，精准不漂移、不阻塞
 *   3. K1：暂停 / 继续 颜色循环
 *   4. K2：蜂鸣器开 / 关
 *   5. 串口回显仍在中断中自动完成
 *
 * 注意: 这是新增文件，没有覆盖原来的 main.c。
 *       要用它时，把 Keil 工程 USER 组里的 main.c 换成 main_systick.c
 *       （或临时排除 main.c、加入本文件），避免两个 main 重复定义。
 ******************************************************************************
 */

#include "stm32f10x.h"
#include "bsp_led.h"
#include "bsp_beep.h"
#include "bsp_key.h"
#include "bsp_usart.h"
#include "bsp_systick.h"

/* 每种颜色停留时间（ms），由 SysTick 精准计时，可自行修改 */
#define COLOR_HOLD_MS       500
/* 切换颜色之间的熄灭时间（ms） */
#define COLOR_GAP_MS        100

/* 颜色循环表：红 → 绿 → 蓝 三色循环 */
static const uint8_t color_table[] = {
    LED_COLOR_RED,
    LED_COLOR_GREEN,
    LED_COLOR_BLUE
};
#define COLOR_TABLE_SIZE    (sizeof(color_table) / sizeof(color_table[0]))

int main(void)
{
    uint8_t color_index = 0;     /* 当前颜色序号 */
    uint8_t color_run   = 1;     /* 1 = 循环运行, 0 = 暂停 */
    uint8_t beep_on     = 0;     /* 0 = 静音, 1 = 响   */
    uint8_t gap_state   = 0;     /* 0 = 点灯阶段, 1 = 熄灭间隔阶段 */
    uint32_t t_start    = 0;     /* 当前阶段起始时刻 */

    LED_Init();                  /* PB5/PB0/PB1 推挽输出，默认全灭 */
    BEEP_Init();                 /* PA8 推挽输出，默认静音 */
    KEY_Init();                  /* PA0/PC13 + EXTI 上升沿中断 */
    USART1_Init();               /* USART1 115200 + 接收中断（回显） */
    SysTick_Init();              /* SysTick 1ms 精准时基 */

    /* 上电提示：串口输出一行，确认程序已运行 */
    USART1_SendString("\r\nSysTick RGB Clock Ready\r\n");

    /* 点亮第一种颜色，记录起始时刻 */
    LED_SetColor(color_table[color_index]);
    t_start = SysTick_GetTick();

    while (1)
    {
        /* ---- K1：暂停 / 继续 颜色循环 ---- */
        if (KEY1_GetEvent() == 1)
        {
            color_run = (uint8_t)!color_run;
            if (color_run)
            {
                /* 继续：从当前颜色重新开始计时 */
                gap_state = 0;
                LED_SetColor(color_table[color_index]);
                t_start = SysTick_GetTick();
            }
            else
            {
                /* 暂停：保持当前颜色不变 */
            }
        }

        /* ---- K2：蜂鸣器开 / 关 ---- */
        if (KEY2_GetEvent() == 1)
        {
            beep_on = (uint8_t)!beep_on;
            if (beep_on)
            {
                BEEP_On();
            }
            else
            {
                BEEP_Off();
            }
        }

        /* ---- SysTick 精准时钟：到时间才切换，主循环不阻塞 ---- */
        if (color_run)
        {
            if (gap_state == 0)
            {
                /* 点灯阶段：停留 COLOR_HOLD_MS 后熄灭 */
                if ((SysTick_GetTick() - t_start) >= COLOR_HOLD_MS)
                {
                    LED_AllOff();
                    gap_state = 1;
                    t_start = SysTick_GetTick();
                }
            }
            else
            {
                /* 熄灭间隔：COLOR_GAP_MS 后切换到下一种颜色 */
                if ((SysTick_GetTick() - t_start) >= COLOR_GAP_MS)
                {
                    color_index++;
                    if (color_index >= COLOR_TABLE_SIZE)
                    {
                        color_index = 0;
                    }
                    LED_SetColor(color_table[color_index]);
                    gap_state = 0;
                    t_start = SysTick_GetTick();
                }
            }
        }

        /* 串口回显在 USART1 中断中自动完成，这里无需处理 */
    }
}
