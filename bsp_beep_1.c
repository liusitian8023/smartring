#include "bsp_beep.h"
#include "bsp_delay.h"

/**
  * @brief  初始化蜂鸣器控制引脚 PA8（通用推挽输出，50MHz）
  * @note   上电默认输出低电平，蜂鸣器静音
  */
void BEEP_GPIO_Config(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_APB2PeriphClockCmd(BEEP_GPIO_CLK, ENABLE);

    GPIO_InitStructure.GPIO_Pin   = BEEP_GPIO_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(BEEP_GPIO_PORT, &GPIO_InitStructure);

    BEEP_Off();
}

/**
  * @brief  设置蜂鸣器状态
  * @param  state: BEEP_ON(1) = 响，BEEP_OFF(0) = 静音
  */
void BEEP_Set(uint8_t state)
{
    uint8_t on = (state == BEEP_ON) ? 1U : 0U;

#if BEEP_ACTIVE_HIGH
    if (on)
    {
        GPIO_SetBits(BEEP_GPIO_PORT, BEEP_GPIO_PIN);     /* PA8 = 1 -> 响 */
    }
    else
    {
        GPIO_ResetBits(BEEP_GPIO_PORT, BEEP_GPIO_PIN);   /* PA8 = 0 -> 静音 */
    }
#else
    if (on)
    {
        GPIO_ResetBits(BEEP_GPIO_PORT, BEEP_GPIO_PIN);   /* 反相板：低电平响 */
    }
    else
    {
        GPIO_SetBits(BEEP_GPIO_PORT, BEEP_GPIO_PIN);
    }
#endif
}

void BEEP_On(void)
{
    BEEP_Set(BEEP_ON);
}

void BEEP_Off(void)
{
    BEEP_Set(BEEP_OFF);
}

/**
  * @brief  播放一轮「短短长」提示音：
  *         短(120ms) - 停(120ms) - 短(120ms) - 停(120ms) - 长(400ms) - 停(1000ms)
  */
void BEEP_PlayShortShortLong(void)
{
    BEEP_On();
    Delay_ms(BEEP_SHORT_MS);

    BEEP_Off();
    Delay_ms(BEEP_GAP_MS);

    BEEP_On();
    Delay_ms(BEEP_SHORT_MS);

    BEEP_Off();
    Delay_ms(BEEP_GAP_MS);

    BEEP_On();
    Delay_ms(BEEP_LONG_MS);

    BEEP_Off();
    Delay_ms(BEEP_CYCLE_GAP_MS);
}
