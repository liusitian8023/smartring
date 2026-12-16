/*
 * LED_task.c —— 原 bsp_led.c 改造为独立 FreeRTOS 任务
 * 兼容原 bsp_led.h 的全部函数：LED_Init / LED_SetColor / LED_AllOff
 */
#include "LED_task.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"

/* ---- 底层驱动（与裸机版完全一致，上层表现不变） ---- */
void LED_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    RCC_APB2PeriphClockCmd(LED_RGB_GPIO_CLK, ENABLE);
    GPIO_InitStructure.GPIO_Pin   = LED_RGB_PINS;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(LED_RGB_GPIO_PORT, &GPIO_InitStructure);
    LED_AllOff();
}

void LED_SetColor(uint8_t color_mask)
{
    LED_R((color_mask & 0x01) ? LED_ON : LED_OFF);
    LED_G((color_mask & 0x02) ? LED_ON : LED_OFF);
    LED_B((color_mask & 0x04) ? LED_ON : LED_OFF);
}

void LED_AllOff(void)
{
    GPIO_SetBits(LED_RGB_GPIO_PORT, LED_RGB_PINS);
}

/* ---- FreeRTOS 任务：默认红灯周期闪烁；可收按键/串口命令改变模式 ---- */
void LEDTask(void *pvParameters)
{
    LedMsg_t msg;
    LedCmd_t mode = LED_CMD_OFF;   /* 与原裸机版一致：上电红灯灭 */
    uint8_t  led_state = 0;        /* 红灯逻辑状态：0=灭 1=亮 */
    uint16_t period_ms = 500;

    (void)pvParameters;

    while (1)
    {
        if (xQueueReceive(g_led_queue, &msg, 0) == pdTRUE)
        {
            if (msg.cmd == LED_CMD_TOGGLE)
            {
                /* KEY1 翻转一次：翻转后进入对应保持状态，避免下一轮被覆盖 */
                led_state = (uint8_t)!led_state;
                mode = led_state ? LED_CMD_ON : LED_CMD_OFF;
            }
            else
            {
                mode = msg.cmd;
                led_state = (mode == LED_CMD_ON) ? 1U : 0U;
            }
            if ((msg.period_ms > 0) && (msg.period_ms <= 10000))
                period_ms = msg.period_ms;
        }

        switch (mode)
        {
            case LED_CMD_BLINK:
                led_state = (uint8_t)!led_state;
                LED_R(led_state);
                vTaskDelay(pdMS_TO_TICKS(period_ms));
                break;
            case LED_CMD_ON:
                LED_SetColor(0x01);   /* 红灯亮，其余灭 */
                vTaskDelay(pdMS_TO_TICKS(100));
                break;
            case LED_CMD_OFF:
            default:
                LED_AllOff();
                vTaskDelay(pdMS_TO_TICKS(100));
                break;
        }
    }
}
