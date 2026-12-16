/*
 * main.c —— FreeRTOS 版本（野火「指南者」STM32F103VET6）
 * ----------------------------------------------------------------------------
 * 裸机版 Task08 的 while(1) 已删除。本文件只做：
 *   1) 初始化硬件（底层函数名与裸机版保持一致）
 *   2) 创建主任务 AppTaskCreate
 *   3) 启动 FreeRTOS 调度器
 * 业务逻辑全部移至 TASK/ 下的 5 个独立任务。
 * ----------------------------------------------------------------------------
 */
#include "stm32f10x.h"
#include "FreeRTOS.h"
#include "task.h"
#include "app_config.h"
#include "task.h"

#include "LED_task.h"
#include "beep_task.h"
#include "key_task.h"
#include "uart_task.h"
#include "dht11_task.h"

int main(void)
{
    /* FreeRTOS 要求 4 位抢占优先级（USART1 中断里调用了 xQueueSendFromISR） */
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_4);

    LED_Init();          /* PB5/PB0/PB1，默认全灭 */
    Beep_Init();         /* PA8，默认静音 */
    KEY_Init();          /* PA0/PC13，输入上拉（轮询方式，不占用 EXTI 中断） */
    USART1_Init(115200); /* PA9/PA10，中断入队 */
    DHT11_Init();        /* PE6 单总线 + DWT 微秒时基 */

    /* 只创建一个主任务，由它去创建 5 个业务子任务 */
    xTaskCreate( (TaskFunction_t)AppTaskCreate,
                 "AppTaskCreate",
                 TASK_STACK_APP_MAIN,
                 NULL,
                 TASK_PRIO_APP_MAIN,
                 NULL );

    vTaskStartScheduler();

    while (1);   /* 调度器启动失败（堆不足）才会执行到这里 */
}
