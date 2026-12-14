/**
 ******************************************************************************
 * @file    main.c
 * @brief   串口回显（发一个字符回一个字符）+ 中断按键控制 LED / 蜂鸣器
 *
 * 硬件: 野火"指南者" STM32F103VET6
 *   USART1: PA9(TX) / PA10(RX), 115200-8-N-1, 板载 CH340G 转 USB
 *   K1 = PA0，K2 = PC13：按下高电平（上升沿触发 EXTI 中断）
 *   LED_R = PB5, LED_G = PB0, LED_B = PB1：低电平点亮
 *   BEEP = PA8：高电平响，低电平静音
 *
 * 说明: 回显完全由 USART1 接收中断完成，主循环不参与，
 *       所以不影响原有的按键翻转功能。不使用任何定时器。
 ******************************************************************************
 */

#include "stm32f10x.h"
#include "bsp_led.h"
#include "bsp_beep.h"
#include "bsp_key.h"
#include "bsp_usart.h"

/* K1 控制的 LED 颜色 */
#define LED_TOGGLE_COLOR    LED_COLOR_RED

int main(void)
{
    uint8_t led_on  = 0;        /* 0 = 灯灭, 1 = 灯亮 */
    uint8_t beep_on = 0;        /* 0 = 静音, 1 = 响   */

    LED_Init();                 /* PB5/PB0/PB1 推挽输出，默认全灭 */
    BEEP_Init();                /* PA8 推挽输出，默认静音 */
    KEY_Init();                 /* PA0/PC13 + EXTI 上升沿中断 */
    USART1_Init();              /* USART1 115200 + 接收中断（回显） */

    /* 上电指示 */
    LED_SetColor(LED_COLOR_WHITE);
    {
        volatile uint32_t i;
        for (i = 0; i < 3000000UL; i++)
        {
        }
    }
    LED_AllOff();

    /* 在野火调试助手里先看到这一行，说明串口和程序都正常 */
    USART1_SendString("\r\nUSART1 Echo Ready, baud=115200\r\n");

    while (1)
    {
        /* 串口回显在中断中自动完成，这里只处理按键 */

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
