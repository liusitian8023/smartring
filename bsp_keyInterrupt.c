/**
 ******************************************************************************
 * @file    bsp_key.c
 * @brief   按键 EXTI 中断驱动实现
 *
 * 工作方式:
 *   按下按键 -> PA0/PC13 出现上升沿 -> 进入中断 -> 软件消抖 ->
 *   确认仍为高电平 -> 置事件标志 -> 主循环取走并翻转 LED / 蜂鸣器。
 *
 * 不使用任何定时器：消抖是 volatile 空循环，NVIC 只用 misc.c 的标准库函数。
 ******************************************************************************
 */

#include "bsp_key.h"

/* 事件标志：中断中置 1，主循环取走后清 0。必须 volatile 防止被优化掉。 */
static volatile uint8_t s_key1_event = 0;
static volatile uint8_t s_key2_event = 0;

/**
 * @brief 纯软件消抖空循环（不使用定时器）
 */
static void KEY_Delay(void)
{
    volatile uint32_t i = KEY_DEBOUNCE_CNT;
    while (i-- != 0UL)
    {
    }
}

/**
 * @brief 初始化按键：GPIO 输入 + EXTI 上升沿中断 + NVIC
 */
void KEY_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    EXTI_InitTypeDef EXTI_InitStructure;
    NVIC_InitTypeDef NVIC_InitStructure;

    /* 1. 使能 GPIOA/GPIOC 时钟，并使能 AFIO 时钟（EXTI 引脚映射必须） */
    RCC_APB2PeriphClockCmd(KEY1_GPIO_CLK | KEY2_GPIO_CLK | RCC_APB2Periph_AFIO, ENABLE);

    /* 2. PA0 / PC13 配置为浮空输入（外部已有 4.7K 下拉 + 104 滤波） */
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_IN_FLOATING;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;

    GPIO_InitStructure.GPIO_Pin = KEY1_GPIO_PIN;
    GPIO_Init(KEY1_GPIO_PORT, &GPIO_InitStructure);

    GPIO_InitStructure.GPIO_Pin = KEY2_GPIO_PIN;
    GPIO_Init(KEY2_GPIO_PORT, &GPIO_InitStructure);

    /* 3. 把 GPIO 引脚映射到对应的 EXTI 线 */
    GPIO_EXTILineConfig(KEY1_PORT_SOURCE, KEY1_PIN_SOURCE);   /* PA0 -> EXTI0  */
    GPIO_EXTILineConfig(KEY2_PORT_SOURCE, KEY2_PIN_SOURCE);   /* PC13 -> EXTI13 */

    /* 4. EXTI 配置：中断模式、上升沿触发（按下） */
    EXTI_InitStructure.EXTI_Mode    = EXTI_Mode_Interrupt;
    EXTI_InitStructure.EXTI_Trigger = EXTI_Trigger_Rising;
    EXTI_InitStructure.EXTI_LineCmd = ENABLE;

    EXTI_InitStructure.EXTI_Line = KEY1_EXTI_LINE;
    EXTI_Init(&EXTI_InitStructure);

    EXTI_InitStructure.EXTI_Line = KEY2_EXTI_LINE;
    EXTI_Init(&EXTI_InitStructure);

    /* 5. NVIC 配置：使能 EXTI0 与 EXTI15_10 两个中断通道 */
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);

    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 0x00;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority        = 0x00;
    NVIC_InitStructure.NVIC_IRQChannelCmd                = ENABLE;

    NVIC_InitStructure.NVIC_IRQChannel = KEY1_EXTI_IRQn;
    NVIC_Init(&NVIC_InitStructure);

    NVIC_InitStructure.NVIC_IRQChannel = KEY2_EXTI_IRQn;
    NVIC_Init(&NVIC_InitStructure);
}

/**
 * @brief  K1(PA0) 中断服务函数：EXTI Line 0
 */
void EXTI0_IRQHandler(void)
{
    if (EXTI_GetITStatus(KEY1_EXTI_LINE) != RESET)
    {
        KEY_Delay();    /* 软件消抖，未使用定时器 */

        /* 消抖后仍是高电平才认为是有效的一次按下 */
        if (GPIO_ReadInputDataBit(KEY1_GPIO_PORT, KEY1_GPIO_PIN) == KEY_ON)
        {
            s_key1_event = 1;
        }

        EXTI_ClearITPendingBit(KEY1_EXTI_LINE);
    }
}

/**
 * @brief  K2(PC13) 中断服务函数：EXTI Line 13（与 Line10~15 共用入口）
 */
void EXTI15_10_IRQHandler(void)
{
    if (EXTI_GetITStatus(KEY2_EXTI_LINE) != RESET)
    {
        KEY_Delay();

        if (GPIO_ReadInputDataBit(KEY2_GPIO_PORT, KEY2_GPIO_PIN) == KEY_ON)
        {
            s_key2_event = 1;
        }

        EXTI_ClearITPendingBit(KEY2_EXTI_LINE);
    }
}

/**
 * @brief  取走 K1 事件
 * @retval 1 = 这次扫描之间发生过一次有效按下；0 = 没有
 */
uint8_t KEY1_GetEvent(void)
{
    uint8_t event = s_key1_event;
    s_key1_event = 0;
    return event;
}

/**
 * @brief  取走 K2 事件
 * @retval 1 = 这次扫描之间发生过一次有效按下；0 = 没有
 */
uint8_t KEY2_GetEvent(void)
{
    uint8_t event = s_key2_event;
    s_key2_event = 0;
    return event;
}
