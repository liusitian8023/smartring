/**
 ******************************************************************************
 * @file    main.c
 * @brief   串口命令控制：发1红灯亮 / 发2红灯灭 / 发3蜂鸣器响 / 发4蜂鸣器停
 *
 * 硬件: 野火"指南者" STM32F103VET6
 *   USART1: PA9(TX) / PA10(RX), 115200-8-N-1, 板载 CH340G 转 USB
 *   LED_R = PB5, LED_G = PB0, LED_B = PB1：低电平点亮
 *   BEEP = PA8：高电平响，低电平静音
 *
 * 用法: 在野火串口调试助手里（波特率 115200，不要勾十六进制发送）
 *       发送字符 1 → 红灯亮
 *       发送字符 2 → 红灯灭
 *       发送字符 3 → 蜂鸣器响
 *       发送字符 4 → 蜂鸣器停
 *       每发一个字符，串口会原样回显该字符。
 ******************************************************************************
 */

#include "stm32f10x.h"
#include "bsp_led.h"
#include "bsp_beep.h"
#include "bsp_usart.h"

int main(void)
{
    uint8_t cmd;

    LED_Init();                  /* PB5/PB0/PB1 推挽输出，默认全灭 */
    BEEP_Init();                 /* PA8 推挽输出，默认静音 */
    USART1_Init();               /* USART1 115200 + 接收中断 */

    /* 上电提示：在野火调试助手里先看到这一行，说明串口和程序都正常 */
    USART1_SendString("\r\nReady. 1=LED ON  2=LED OFF  3=BEEP ON  4=BEEP OFF\r\n");

    while (1)
    {
        if (USART_GetCmd(&cmd))  /* 从队列取出一条命令，\r\n 会在 default 中被忽略 */
        {
            switch (cmd)
            {
                case '1':        /* 发 1：红灯亮 */
                    LED_SetColor(LED_COLOR_RED);
                    break;

                case '2':        /* 发 2：红灯灭 */
                    LED_AllOff();
                    break;

                case '3':        /* 发 3：蜂鸣器响 */
                    BEEP_On();
                    break;

                case '4':        /* 发 4：蜂鸣器停 */
                    BEEP_Off();
                    break;

                default:         /* 其它字符忽略（仍然会回显） */
                    break;
            }
        }
    }
}
