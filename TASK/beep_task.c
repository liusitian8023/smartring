/* beep_task.c —— 原 bsp_beep.c 改造为独立 FreeRTOS 任务（队列阻塞式） */
#include "beep_task.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"

void Beep_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    RCC_APB2PeriphClockCmd(BEEP_GPIO_CLK, ENABLE);
    GPIO_InitStructure.GPIO_Pin   = BEEP_GPIO_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(BEEP_GPIO_PORT, &GPIO_InitStructure);
    BEEP_OFF();
}

void BEEP_On(void)  { BEEP_ON();  }
void BEEP_Off(void) { BEEP_OFF(); }

void BeepTask(void *pvParameters)
{
    BeepMsg_t msg;
    (void)pvParameters;

    BEEP_OFF();

    while (1)
    {
        /* 无消息时阻塞，不占用 CPU；有消息时由 KEY/UART 任务发来 */
        if (xQueueReceive(g_beep_queue, &msg, portMAX_DELAY) == pdTRUE)
        {
            if (msg.beep_on)
            {
                BEEP_ON();
                if (msg.beep_ms > 0)
                {
                    vTaskDelay(pdMS_TO_TICKS(msg.beep_ms));
                    BEEP_OFF();
                }
            }
            else
            {
                BEEP_OFF();
            }
        }
    }
}
