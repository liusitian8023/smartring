/**
 ******************************************************************************
 * @file    bsp_led.c
 * @brief   野火"指南者"板载 RGB LED 驱动实现
 *          低电平点亮，高电平熄灭
 ******************************************************************************
 */

#include "bsp_led.h"

/**
 * @brief  初始化 RGB LED 引脚：PB5(红) PB0(绿) PB1(蓝)，推挽输出，默认全灭
 */
void LED_GPIO_Config(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_APB2PeriphClockCmd(LED_RGB_GPIO_CLK, ENABLE);

    GPIO_InitStructure.GPIO_Pin   = LED_RGB_PINS;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(LED_RGB_GPIO_PORT, &GPIO_InitStructure);

    LED_AllOff();
}

/**
 * @brief  LED_GPIO_Config 的兼容别名
 */
void LED_Init(void)
{
    LED_GPIO_Config();
}

/**
 * @brief  按颜色掩码设置 RGB LED
 * @param  color_mask 颜色掩码，可用 LED_COLOR_RED / GREEN / BLUE 按位或组合
 * @example LED_SetColor(LED_COLOR_YELLOW);  // 红 + 绿 = 黄
 */
void LED_SetColor(uint8_t color_mask)
{
    LED_R((color_mask & LED_COLOR_RED)   ? LED_ON : LED_OFF);
    LED_G((color_mask & LED_COLOR_GREEN) ? LED_ON : LED_OFF);
    LED_B((color_mask & LED_COLOR_BLUE)  ? LED_ON : LED_OFF);
}

/**
 * @brief  熄灭全部 LED
 */
void LED_AllOff(void)
{
    GPIO_SetBits(LED_RGB_GPIO_PORT, LED_RGB_PINS);
}
