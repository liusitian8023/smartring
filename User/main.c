/**
 ******************************************************************************
 * @file    main.c
 * @brief  按键控制：K1(PA0) 翻转 LED，K2(PC13) 翻转蜂鸣器
 *
 * 硬件: 野火"指南者" STM32F103VET6
 *   K1 = PA0，K2 = PC13：按下为高电平，松开为低电平
 *   LED_R = PB5, LED_G = PB0, LED_B = PB1：低电平点亮
 *   BEEP = PA8：高电平响，低电平静音
 *
 * 注意: 本程序不使用任何硬件定时器（包括 SysTick），
 *       按键消抖采用软件空循环，状态翻转采用边沿检测。
 ******************************************************************************
 */

#include "stm32f10x.h"
#include "bsp_led.h"
#include "bsp_beep.h"

/* ---------- 按键引脚定义 ---------- */
#define KEY1_GPIO_PORT      GPIOA
#define KEY1_GPIO_PIN       GPIO_Pin_0
#define KEY1_GPIO_CLK       RCC_APB2Periph_GPIOA

#define KEY2_GPIO_PORT      GPIOC
#define KEY2_GPIO_PIN       GPIO_Pin_13
#define KEY2_GPIO_CLK       RCC_APB2Periph_GPIOC

#define KEY_ON              1       /* 按下 = 高电平 */
#define KEY_OFF             0       /* 松开 = 低电平 */

/* 软件消抖空循环次数（数值越大消抖越久，不是定时器） */
#define KEY_DEBOUNCE_CNT    20000UL

/* K1 控制的 LED 颜色：可改成 LED_COLOR_GREEN / LED_COLOR_BLUE / LED_COLOR_WHITE */
#define LED_TOGGLE_COLOR    LED_COLOR_RED

/**
 * @brief 初始化 K1(PA0)、K2(PC13) 为浮空输入
 * @note  外部电路已有上/下拉电阻和 RC 滤波，所以选浮空输入
 */
static void KEY_GPIO_Config(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_APB2PeriphClockCmd(KEY1_GPIO_CLK | KEY2_GPIO_CLK, ENABLE);

    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_IN_FLOATING;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;

    GPIO_InitStructure.GPIO_Pin = KEY1_GPIO_PIN;
    GPIO_Init(KEY1_GPIO_PORT, &GPIO_InitStructure);

    GPIO_InitStructure.GPIO_Pin = KEY2_GPIO_PIN;
    GPIO_Init(KEY2_GPIO_PORT, &GPIO_InitStructure);
}

/**
 * @brief 软件延时消抖（纯软件空循环，未使用任何定时器）
 */
static void KEY_Delay(void)
{
    volatile uint32_t i = KEY_DEBOUNCE_CNT;
    while (i-- != 0UL)
    {
    }
}

/**
 * @brief 读取经过软件消抖后的按键状态
 */
static uint8_t KEY_Read(GPIO_TypeDef* GPIOx, uint16_t GPIO_Pin)
{
    KEY_Delay();
    return (uint8_t)GPIO_ReadInputDataBit(GPIOx, GPIO_Pin);
}

int main(void)
{
    uint8_t led_on  = 0;        /* 0 = 灯灭, 1 = 灯亮 */
    uint8_t beep_on = 0;        /* 0 = 静音, 1 = 响   */
    uint8_t k1_last = KEY_OFF;
    uint8_t k2_last = KEY_OFF;
    uint8_t k1_cur;
    uint8_t k2_cur;

    LED_Init();                 /* PB5/PB0/PB1 推挽输出，默认全灭 */
    BEEP_Init();                /* PA8 推挽输出，默认静音 */
    KEY_GPIO_Config();          /* PA0 / PC13 浮空输入 */

    /* 上电指示：白灯亮约 1 秒后熄灭（纯软件延时，未用定时器）
       如果你看到这个白色闪烁，就说明新程序已经运行了 */
    LED_SetColor(LED_COLOR_WHITE);
    {
        volatile uint32_t i;
        for (i = 0; i < 3000000UL; i++)
        {
        }
    }
    LED_AllOff();

    while (1)
    {
        /* ---- K1：按一次亮，再按一次灭 ---- */
        k1_cur = KEY_Read(KEY1_GPIO_PORT, KEY1_GPIO_PIN);
        if ((k1_cur == KEY_ON) && (k1_last == KEY_OFF))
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
        k1_last = k1_cur;

        /* ---- K2：按一次响，再按一次不响 ---- */
        k2_cur = KEY_Read(KEY2_GPIO_PORT, KEY2_GPIO_PIN);
        if ((k2_cur == KEY_ON) && (k2_last == KEY_OFF))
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
        k2_last = k2_cur;
    }
}
