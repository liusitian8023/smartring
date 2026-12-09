/**
 ******************************************************************************
 * @file    main.c
 * @brief   RGB LED 演示：红 -> 绿 -> 蓝 -> 红绿 -> 红蓝 -> 绿蓝 -> 白，循环
 *
 * 硬件: 野火"指南者"STM32F103VET6
 *       LED_R = PB5, LED_G = PB0, LED_B = PB1，低电平点亮
 * 运行: 用 Keil uVision5 打开工程 Project/RVMDK（uv4）/iSO-STM32.uvprojx, Rebuild
 ******************************************************************************
 */

#include "stm32f10x.h"
#include "bsp_led.h"
#include "bsp_delay.h"
#include "bsp_beep.h"      /* 用于上电把 PA8 拉低，防止蜂鸣器误响 */

/* 每种颜色停留时间 / 切换之间的熄灭时间，单位 ms，可自行调整 */
#define LED_HOLD_MS         800
#define LED_GAP_MS          200

/* 调试开关：1 = 三色常亮（白），蜂鸣器强制静音；0 = 正常颜色循环 */
#define LED_TEST_ALL_ON     0

/* 演示顺序：三原色 -> 两两组合 -> 三色全亮（白） */
static const uint8_t color_sequence[] =
{
    LED_COLOR_RED,
    LED_COLOR_GREEN,
    LED_COLOR_BLUE,
    LED_COLOR_YELLOW,      /* 红 + 绿 */
    LED_COLOR_MAGENTA,     /* 红 + 蓝 */
    LED_COLOR_CYAN,        /* 绿 + 蓝 */
    LED_COLOR_WHITE        /* 红 + 绿 + 蓝 */
};

#define LED_COLOR_COUNT    (sizeof(color_sequence) / sizeof(color_sequence[0]))

int main(void)
{
    uint8_t i;

    BEEP_Init();    /* PA8 输出低电平，蜂鸣器强制静音 */
    LED_Init();

#if LED_TEST_ALL_ON
    /* 排查模式：三色一起常亮，用来确认 LED 和下载是否正常 */
    LED_SetColor(LED_COLOR_WHITE);
    while (1);
#else
    while (1)
    {
        for (i = 0; i < LED_COLOR_COUNT; i++)
        {
            LED_SetColor(color_sequence[i]);
            delay_ms(LED_HOLD_MS);

            LED_AllOff();
            delay_ms(LED_GAP_MS);
        }
    }
#endif
}
