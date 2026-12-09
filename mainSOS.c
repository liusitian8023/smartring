/**
 ******************************************************************************
 * @file    main.c
 * @brief   蜂鸣器 SOS 演示: g_beep_enable = 1 时循环播放"三短 三长 三短"
 *
 * 硬件: 野火"指南者"STM32F103VET6, 板载蜂鸣器接 PA8 (高电平响)
 * 运行: 用 Keil uVision5 打开工程 Project/RVMDK（uv4）/iSO-STM32.uvprojx, Rebuild
 ******************************************************************************
 */

#include "stm32f10x.h"
#include "bsp_beep.h"
#include "bsp_delay.h"

/* SOS 节奏参数, 单位 ms */
#define BEEP_SHORT_MS       120    /* 短音（点） */
#define BEEP_GAP_MS         120    /* 音与音之间的停顿 */
#define BEEP_LONG_MS        360    /* 长音（划），3 倍短音 */
#define BEEP_LETTER_GAP_MS  360    /* 字母 S / O / S 之间的停顿 */
#define BEEP_LOOP_GAP_MS    1000   /* 一轮 SOS 结束后的停顿 */

/**
 * 蜂鸣器总开关
 * 1 = 循环播放 SOS（三短 三长 三短）
 * 0 = 静音（所有节拍输出低电平）
 */
volatile uint8_t g_beep_enable = 1;

/**
 * @brief 延时兼查询, 期间轮询 g_beep_enable, 变为 0 则立即退出
 */
static void beep_wait(uint16_t ms)
{
    while (ms-- > 0 && g_beep_enable)
    {
        delay_ms(1);
    }
}

/**
 * @brief 响一声
 */
static void beep_tone(uint16_t ms)
{
    BEEP_On();
    beep_wait(ms);
    BEEP_Off();
}

/**
 * @brief 播放一轮 SOS：S(三短) -> O(三长) -> S(三短)
 */
static void beep_play_sos(void)
{
    uint8_t i;

    /* S：三个短音 */
    for (i = 0; i < 3; i++)
    {
        beep_tone(BEEP_SHORT_MS);
        beep_wait(BEEP_GAP_MS);
    }
    beep_wait(BEEP_LETTER_GAP_MS);

    /* O：三个长音 */
    for (i = 0; i < 3; i++)
    {
        beep_tone(BEEP_LONG_MS);
        beep_wait(BEEP_GAP_MS);
    }
    beep_wait(BEEP_LETTER_GAP_MS);

    /* S：三个短音 */
    for (i = 0; i < 3; i++)
    {
        beep_tone(BEEP_SHORT_MS);
        beep_wait(BEEP_GAP_MS);
    }
}

int main(void)
{
    BEEP_Init();

    while (1)
    {
        if (!g_beep_enable)
        {
            BEEP_Off();
            continue;
        }

        beep_play_sos();                 /* 三短 - 三长 - 三短 */
        beep_wait(BEEP_LOOP_GAP_MS);     /* 一轮结束停顿后循环 */
    }
}
