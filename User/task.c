/*
 * task.c —— 主任务：创建通信资源 + 创建 5 个业务子任务
 * FreeRTOS V10.4.3 / 抢占式 + 同优先级时间片轮转(10ms)
 */
#include "app_config.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "semphr.h"

#include "LED_task.h"
#include "beep_task.h"
#include "key_task.h"
#include "uart_task.h"
#include "dht11_task.h"

/* 全局资源定义 */
QueueHandle_t     g_beep_queue;
QueueHandle_t     g_led_queue;
QueueHandle_t     g_uart_rx_queue;
SemaphoreHandle_t g_uart_print_mutex;
Dht11Data_t       g_dht11_data = {0, 0, 0};

void AppTaskCreate(void *pvParameters)
{
    (void)pvParameters;

    g_beep_queue       = xQueueCreate( BEEP_QUEUE_LEN,     sizeof(BeepMsg_t) );
    g_led_queue        = xQueueCreate( LED_QUEUE_LEN,      sizeof(LedMsg_t)  );
    g_uart_rx_queue    = xQueueCreate( UART_RX_QUEUE_LEN,  sizeof(uint8_t)   );
    g_uart_print_mutex = xSemaphoreCreateMutex();

    configASSERT( g_beep_queue );
    configASSERT( g_led_queue );
    configASSERT( g_uart_rx_queue );
    configASSERT( g_uart_print_mutex );

    /* 5 个业务任务全部同优先级 -> 10ms 时间片轮转 */
    xTaskCreate( (TaskFunction_t)LEDTask,   "LEDTask",   TASK_STACK_LED,   NULL, TASK_PRIO_COMMON, NULL );
    xTaskCreate( (TaskFunction_t)BeepTask,  "BeepTask",  TASK_STACK_BEEP,  NULL, TASK_PRIO_COMMON, NULL );
    xTaskCreate( (TaskFunction_t)KeyTask,   "KeyTask",   TASK_STACK_KEY,   NULL, TASK_PRIO_COMMON, NULL );
    xTaskCreate( (TaskFunction_t)UartTask,  "UartTask",  TASK_STACK_UART,  NULL, TASK_PRIO_COMMON, NULL );
    xTaskCreate( (TaskFunction_t)DHT11Task, "DHT11Task", TASK_STACK_DHT11, NULL, TASK_PRIO_COMMON, NULL );

    vTaskDelete(NULL);   /* 主任务自删，释放栈内存 */
}

/* ---- FreeRTOS 钩子（config 中已开启，必须实现） ---- */
void vApplicationStackOverflowHook(TaskHandle_t xTask, char *pcTaskName)
{
    (void)xTask;
    (void)pcTaskName;
    taskDISABLE_INTERRUPTS();
    while (1);
}

void vApplicationMallocFailedHook(void)
{
    taskDISABLE_INTERRUPTS();
    while (1);
}
