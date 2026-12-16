/*
 * key_task.c —— 原 bsp_key.c 改造为独立 FreeRTOS 任务
 * 注意：原裸机版用 EXTI 中断 + NVIC Group2；FreeRTOS 要求 Group4，
 *      故这里改为任务内轮询 + 软件消抖，避免中断优先级冲突。
 *      K1(PA0)  -> 翻转红灯 ；K2(PC13) -> 翻转蜂鸣器
 */
#include "key_task.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"

static uint8_t s_beep_state = 0;   /* 蜂鸣器逻辑状态，供 K2 翻转使用 */

void KEY_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_APB2PeriphClockCmd(KEY1_GPIO_CLK | KEY2_GPIO_CLK, ENABLE);

    /* 板上外部已有 4.7K 下拉，配置为浮空输入即可（高电平=按下） */
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_IN_FLOATING;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;

    GPIO_InitStructure.GPIO_Pin = KEY1_GPIO_PIN;
    GPIO_Init(KEY1_GPIO_PORT, &GPIO_InitStructure);

    GPIO_InitStructure.GPIO_Pin = KEY2_GPIO_PIN;
    GPIO_Init(KEY2_GPIO_PORT, &GPIO_InitStructure);
}

/* 边沿检测 + 20ms 消抖 */
static uint8_t KEY_Scan(void)
{
    static uint8_t key1_up = 1, key2_up = 1;
    uint8_t key = 0;

    if (key1_up && (KEY1_READ() == KEY_ON))
    {
        vTaskDelay(pdMS_TO_TICKS(20));
        key1_up = 0;
        if (KEY1_READ() == KEY_ON) key = KEY1_PRES;
    }
    else if (KEY1_READ() == KEY_OFF) key1_up = 1;

    if (key2_up && (KEY2_READ() == KEY_ON))
    {
        vTaskDelay(pdMS_TO_TICKS(20));
        key2_up = 0;
        if (KEY2_READ() == KEY_ON) key = KEY2_PRES;
    }
    else if (KEY2_READ() == KEY_OFF) key2_up = 1;

    return key;
}

void KeyTask(void *pvParameters)
{
    uint8_t key;
    (void)pvParameters;

    while (1)
    {
        key = KEY_Scan();

        if (key == KEY1_PRES)
        {
            LedMsg_t msg = { LED_CMD_TOGGLE, 500 };
            xQueueSend(g_led_queue, &msg, 0);
        }
        else if (key == KEY2_PRES)
        {
            BeepMsg_t msg;
            s_beep_state = (uint8_t)!s_beep_state;   /* K2：翻转蜂鸣器（与原版一致） */
            msg.beep_on  = s_beep_state;
            msg.beep_ms  = 0;                        /* 0 = 一直保持，直到下一条消息 */
            xQueueSend(g_beep_queue, &msg, 0);
        }

        vTaskDelay(pdMS_TO_TICKS(10));   /* 10ms 扫描周期，主动让出 CPU */
    }
}
