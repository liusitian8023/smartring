/**
 ******************************************************************************
 * @file    main.c
 * @brief   中断方式按键控制：K1(PA0) 翻转 LED，K2(PC13) 翻转蜂鸣器
 *
 * 硬件: 野火"指南者" STM32F103VET6
 *   K1 = PA0，K2 = PC13：按下高电平（上升沿触发 EXTI 中断）
 *   LED_R = PB5, LED_G = PB0, LED_B = PB1：低电平点亮
 *   BEEP = PA8：高电平响，低电平静音
 *
 * 说明: 本程序不使用任何硬件定时器（含 SysTick）。
 *       按键检测完全由 EXTI 中断完成，主循环只负责翻转输出，响应更快。
 ******************************************************************************
 */

#include "stm32f10x.h"
#include "bsp_led.h"
#include "bsp_beep.h"
#include "bsp_key.h"

/* K1 控制的 LED 颜色：可改成 LED_COLOR_GREEN / LED_COLOR_BLUE / LED_COLOR_WHITE */
#define LED_TOGGLE_COLOR    LED_COLOR_RED

int main(void)
{
    uint8_t led_on  = 0;        /* 0 = 灯灭, 1 = 灯亮 */
    uint8_t beep_on = 0;        /* 0 = 静音, 1 = 响   */

    LED_Init();                 /* PB5/PB0/PB1 推挽输出，默认全灭 */
    BEEP_Init();                /* PA8 推挽输出，默认静音 */
    KEY_Init();                 /* PA0/PC13 + EXTI 上升沿中断 + NVIC */

    /* 上电指示：白灯亮约 1 秒后熄灭（纯软件延时，未用定时器）。
       看到白色闪烁就说明板子里跑的是这份新程序。 */
    LED_SetColor(LED_COLOR_WHITE);
    {
        volatile uint32_t i;
        for (i = 0; i < 3000000UL; i++)
        {
        }
    }
    LED_AllOff();

    /* 主循环不再扫描按键，只处理中断留下的事件 */
    while (1)
    {
        /* ---- K1：按一次亮，再按一次灭 ---- */
        if (KEY1_GetEvent() == 1)
        {
            led_on = (uint8_t)!led_on;
            if (led_on)
            {
                LED_SetColor(LED_TOGGLE_COLOR);
            }
            else
            {
                LED_AllOff();
            }
        }

        /* ---- K2：按一次响，再按一次不响 ---- */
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
    }
}
